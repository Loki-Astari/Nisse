#include "Server.h"
#include "Context.h"
#include "Pynt.h"

namespace TASock   = ThorsAnvil::ThorsSocket;

using namespace ThorsAnvil::Nisse::Server;

/*
 * Common functionality for the jobs created by listen(StdIOInfo).
 * The lifetime of this object is the lifetime of the job.
 */
class BaseServer::StdIOJob
{
    static constexpr int    maxRetry = 100;

    BaseServer&             server;
    StreamData&             info;
    Yield&                  yield;
    int                     id;
    Context                 context;

    public:
        StdIOJob(IOServer& server, StreamData& info, Yield& yield, int id)
            : server{server}
            , info{info}
            , yield{yield}
            , id{id}
            , context{server, yield, id}
        {
            info.stream.getSocket().setWriteYield([this]()
            {
                // Either the output is full or another job is part way through writing a line.
                TASock::SharedOutput&   output = *this->server.sharedOutput;
                bool                    full   = output.isOwner(this->id);

                // Normally a line is written by a single call to write(), so the output is about to be released.
                // So briefly retry, as yielding is relatively slow.
                for (int loop = 0; !full && loop < maxRetry; ++loop)
                {
                    if (output.tryAcquire(this->id)) {
                        return true;
                    }
                    std::this_thread::yield();
                }
                if (full) {
                    pause({TaskYieldState::RestoreWrite, output.getFD()});
                }
                else {
                    pause({TaskYieldState::WaitForOutput, this->id});
                }
                this->server.store.decActive();     // See createStreamJob()
                return true;
            });
        }
        ~StdIOJob()
        {
            // The yield functions use this object, so the stream can't be used after this point.
            // This also releases the output, if the job failed while writing a line.
            TASock::Socket& socket = info.stream.getSocket();
            if (socket.isConnected()) {
                socket.close();
            }
        }
        StdIOJob(StdIOJob const&)               = delete;
        StdIOJob& operator=(StdIOJob const&)    = delete;

        Context& getContext()   {return context;}

        void pause(TaskYieldAction action)
        {
            // See createStreamJob() for why the exception mask is changed.
            std::ios_base::iostate e = info.stream.exceptions();
            info.stream.exceptions(std::ios::badbit);
            {
                ContextThreadNotifyYield    contextYield(context);
                yield(action);
            }
            if (info.finished) {
                throw Terminated{};
            }
            info.stream.exceptions(e);
        }
};

NISSE_HEADER_ONLY_INCLUDE
BaseServer::BaseServer(std::size_t workerCount)
    : jobQueue{workerCount}
    , store{}
    , eventHandler{jobQueue, store}
{}

NISSE_HEADER_ONLY_INCLUDE
BaseServer::~BaseServer()
{
    // The worker threads use store and eventHandler.
    // So make sure they have finished before these are destroyed.
    jobQueue.stop();
    if (sharedOutput) {
        // The user may keep the output alive longer than this object.
        sharedOutput->setReleaseNotify({});
    }
}

NISSE_HEADER_ONLY_INCLUDE
void BaseServer::run(std::function<void()>&& notice)
{
    eventHandler.run(std::move(notice));
}

NISSE_HEADER_ONLY_INCLUDE
void BaseServer::stopSoft()
{
    eventHandler.stopSoft();
}

NISSE_HEADER_ONLY_INCLUDE
void BaseServer::stopHard()
{
    eventHandler.stopHard();
}

NISSE_HEADER_ONLY_INCLUDE
CoRoutine Server::createStreamJob(StreamData& info)
{
    // Exceptions here will be caught
    // By the `EventHandler::addJob()` function.
    return CoRoutine
    {
        [&info, &server = *this](Yield& yield)
        {
            int socketId = info.stream.getSocket().socketId();
            Context     context{server, yield, socketId};
            // Set the socket to work asynchronously.
            TASock::Socket& streamSocket = info.stream.getSocket();

            streamSocket.setReadYield([&yield, &server, &info, &context, socketId]()
            {
                // If yield() throws we are unwinding the stack.
                // This lambda is being called from deep inside the iostream but we want the
                // exception to propagate out of the stream, thus we set the exception bit here,
                // but if yield() does not throw put the exception mask back.
                std::ios_base::iostate e = info.stream.exceptions();
                info.stream.exceptions(std::ios::badbit);
                {
                    ContextThreadNotifyYield    contextYield(context);
                    yield({TaskYieldState::RestoreRead, socketId});
                }
                /*
                 * Entry at this point means that we have continued an existing calling that was waiting
                 * for data from the client. If you look at EventHandler::addJob() you will see that
                 * store.incActive() is called when this job is added, but the decrement was not called
                 * after the above yield() returned. So we need to compensate by calling decrement here.
                 */
                server.store.decActive();
                info.stream.exceptions(e);
                return true;
            });
            streamSocket.setWriteYield([&yield, &server, &info, &context, socketId]()
            {
                // If yield() throws we are unwinding the stack.
                // This lambda is being called from deep inside the iostream but we want the
                // exception to propagate out of the stream, thus we set the exception bit here,
                // but if yield() does not throw put the exception mask back.
                std::ios_base::iostate e = info.stream.exceptions();
                info.stream.exceptions(std::ios::badbit);
                {
                    ContextThreadNotifyYield    contextYield(context);
                    yield({TaskYieldState::RestoreWrite, socketId});
                }
                /*
                 * Entry at this point means that we have continued an existing calling that was waiting
                 * to send data to the client. If you look at EventHandler::addJob() you will see that
                 * store.incActive() is called when this job is added, but the decrement was not called
                 * after the above yield() returned. So we need to compensate by calling decrement here.
                 */
                server.store.decActive();
                info.stream.exceptions(e);
                return true;
            });

            // Return control to the creator.
            // The next call will happen when there is data available on the file descriptor.
            // We do this as the co-routine is created outside a JobQueue context.
            // once we return a Job will be added to correctly continue the Job.
            // See Store: StateUpdateCreateStream and StateUpdateCreateServer
            yield({TaskYieldState::WaitForMore, socketId});

            // If we are tidying up the exit immediately.
            if (info.finished) {
                return;
            }

            // On normal sockets this does nothing.
            // ON SSL we do the SSL handshake.
            streamSocket.deferInit();

            PyntResult result = info.pynt->handleRequest(info.stream, context);
            while (result == PyntResult::More)
            {
                // This is a co-operative multi tasking environment.
                // Yield here to give other requests an opportunity.
                // See Store Restore Read request. This will re=shedule this task if there
                // is still more data available on socketId automatically.
                //
                // Note: We are deliberately not using "ContextThreadNotifyYield" here.
                // This is because a client may use "ContextThreadNotify" in the `handleRequest()`
                // but it should be destroyed by the time we get back here so there is no
                // need to yield in the context here.
                yield({TaskYieldState::RestoreRead, socketId});

                // If we are tidying up the exit immediately.
                if (info.finished) {
                    break;
                }
                result = info.pynt->handleRequest(info.stream, context);
            }
            // We are all done
            // So indicate that we should tidy up state.
            yield({TaskYieldState::Remove, socketId});
        }
    };
}

NISSE_HEADER_ONLY_INCLUDE
CoRoutine Server::createAcceptJob(ServerData& info)
{
    // Exceptions here will be caught
    // By the `EventHandler::addJob()` function.
    return CoRoutine
    {
        [&](Yield& yield)
        {
            int socketId = info.server.socketId();
            // Set the socket to work asynchronously.
            info.server.setYield([&yield, socketId](){yield({TaskYieldState::WaitForMore, socketId});return true;});

            // Return control to the creator.
            // The next call will happen when there is data available on the file descriptor.
            yield({TaskYieldState::WaitForMore, socketId});

            // If we are tidying up the exit immediately.
            if (info.finished) {
                return;
            }

            bool    full = false;
            while (true)
            {
                TASock::Socket     accept = info.server.accept(TASock::Blocking::No, TASock::DeferAccept::Yes);
                if (accept.isConnected())
                {
                    // If everything worked then create a stream connection (see above)
                    // Passing the "Pynt" as the object that will handle the request.
                    // Note: The "Pynt" functionality is not run yet. The socket must be available to use.
                    eventHandler.add(TASock::SocketStream{std::move(accept)}, [&](StreamData& info){return createStreamJob(info);}, *info.pynt);
                    full = false;
                }
                else if (!full)
                {
                    // There are no resources (file descriptors) for another connection.
                    // The yield below retries the next time the Store is updated (10ms).
                    // Only log the first failure, as this may be retried many times.
                    ThorsLogError("ThorsAnvil::Nisse::Server::Server", "createAcceptJob", "No resources to accept a connection. Will retry");
                    full = true;
                }
                yield({TaskYieldState::WaitForMore, socketId});

                // If we are tidying up the exit immediately.
                if (info.finished) {
                    break;
                }
            }
            // We are all done
            // So indicate that we should tidy up state.
            yield({TaskYieldState::Remove, socketId});
        }
    };
}

NISSE_HEADER_ONLY_INCLUDE
void Server::listen(TASock::ServerInit&& listenerInit, Pynt& pynt)
{
    TASock::Server  server{std::move(listenerInit), TASock::Blocking::No};

    eventHandler.add(std::move(server), [&](ServerData& info){return createAcceptJob(info);}, pynt);
}

NISSE_HEADER_ONLY_INCLUDE
CoRoutine IOServer::createLineReaderJob(StreamData& info, int id)
{
    return CoRoutine
    {
        [&info, id, this](Yield& yield)
        {
            // The first call simply creates the co-routine. See createStreamJob()
            yield({TaskYieldState::WaitForMore, id});
            if (info.finished) {
                return;
            }
            // Balances the increment in EventHandler::addActive()
            store.decActive();

            try
            {
                StdIOJob    job{*this, info, yield, id};
                info.stream.getSocket().setReadYield([&job, id]()
                {
                    // Use WaitForMore (not RestoreRead) as waiting for the next request does not count as active.
                    // Otherwise stopSoft() would wait for the next line of input.
                    job.pause({TaskYieldState::WaitForMore, id});
                    return true;
                });

                std::string line;
                while (std::getline(info.stream, line))
                {
                    line += '\n';
                    int             id = eventHandler.getUniqueId();
                    TASock::Socket  socket{TASock::MessageInfo{std::move(line), sharedOutput, id}, TASock::Blocking::No};

                    eventHandler.addActive(id, TASock::SocketStream{std::move(socket)}, [this, id](StreamData& info){return createMessageJob(info, id);}, *info.pynt);
                    line.clear();
                }
                stopSoft();
            }
            catch (Terminated const&)
            {
                return;
            }
            yield({TaskYieldState::Remove, id});
        }
    };
}

NISSE_HEADER_ONLY_INCLUDE
CoRoutine IOServer::createMessageJob(StreamData& info, int id)
{
    return CoRoutine
    {
        [&info, id, this](Yield& yield)
        {
            // The first call simply creates the co-routine. See createStreamJob()
            yield({TaskYieldState::WaitForMore, id});
            if (info.finished) {
                return;
            }
            // Balances the increment in EventHandler::addActive()
            store.decActive();

            try
            {
                StdIOJob    job{*this, info, yield, id};
                // There is only one request in the stream so PyntResult::More has no meaning.
                info.pynt->handleRequest(info.stream, job.getContext());
                if (!info.stream.bad())
                {
                    // flush() does nothing if the handler has read up to the EOF.
                    info.stream.clear();
                    info.stream.flush();
                }
            }
            catch (Terminated const&)
            {
                return;
            }
            yield({TaskYieldState::Remove, id});
        }
    };
}

NISSE_HEADER_ONLY_INCLUDE
void IOServer::listen(TASock::StdIOInfo const& stdIO, Pynt& pynt)
{
    if (sharedOutput) {
        ThorsLogAndThrowDebug(std::runtime_error, "ThorsAnvil::Nisse::Server::IOServer", "listen", "Already listening to StdIO");
    }
    TASock::Socket  socket{stdIO, TASock::Blocking::No};
    if (stdIO.in == stdIO.output->getFD()) {
        ThorsLogAndThrowDebug(std::runtime_error, "ThorsAnvil::Nisse::Server::IOServer", "listen", "Input and output must be different file descriptors");
    }

    sharedOutput = stdIO.output;
    eventHandler.setSharedOutput(sharedOutput);

    int id = stdIO.in;
    eventHandler.addSharedFD(sharedOutput->getFD());
    eventHandler.addActive(id, TASock::SocketStream{std::move(socket)}, [this, id](StreamData& info){return createLineReaderJob(info, id);}, pynt);
}
