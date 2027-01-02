#ifndef THORSANVIL_NISSE_SERVER_H
#define THORSANVIL_NISSE_SERVER_H

/*
 * Server:
 *  Holds
 *      JobQueue:       This is a set of background thread to do any work set by the user.
 *      Store:          All stage information needed by the server.
 *                      Storage is thread safe assuming:
 *                          Only main thread adds new data.
 *                          Each thread only reads the object that it is acting on.
 *      EventHandler:   LibEvent wrapper.
 *                      It hold's all the information needed to processes a connection.
 *  The server puts appropriate "lambdas" into the Event Handler to processes a socket.
 */

#include "NisseServerConfig.h"
#include "JobQueue.h"
#include "Store.h"
#include "EventHandler.h"
#include <ThorsSocket/SocketStream.h>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

namespace TASock = ThorsAnvil::ThorsSocket;

namespace ThorsAnvil::Nisse::Server
{

class Context;

class BaseServer
{
    friend class Context;

    using SharedOutput = std::shared_ptr<TASock::SharedOutput>;

    protected:
        class StdIOJob;
        // Thrown to unwind the job when the server is being destroyed.
        struct Terminated {};

        JobQueue                        jobQueue;
        Store                           store;
        EventHandler                    eventHandler;
        SharedOutput                    sharedOutput;

        ~BaseServer();

    public:
        BaseServer(std::size_t workerCount = 1);

        void run(std::function<void()>&& notice = [](){});
        void stopSoft();
        void stopHard();
        bool isFeatureEnabled(Feature feature) const {return eventHandler.isFeatureEnabled(feature);}

        template<typename T, typename rep>
        int  addTimer(std::chrono::duration<T, rep> time, TimerAction& action)
        {
            return eventHandler.addTimer(std::chrono::microseconds(time).count(), action);
        }
};

class Server: public BaseServer
{
    public:
        using BaseServer::BaseServer;

        void listen(TASock::ServerInit&& listenerInit, Pynt& pynt);
    private:
        CoRoutine  createStreamJob(StreamData& info);
        CoRoutine  createAcceptJob(ServerData& info);
};

class IOServer: public BaseServer
{
    public:
        using BaseServer::BaseServer;

        /*
         * Treat each line of input (std::cin) as a separate request.
         *
         * A main job reads the lines and creates a worker job for each one. So requests run concurrently,
         * and may complete in any order. Each calls pynt.handleRequest() with a stream that:
         *      Reads:  The single line (including the '\n') followed by EOF.
         *      Writes: To the shared output (std::cout). All output must be '\n' terminated.
         *              Lines from different requests are never mixed together.
         *
         * At the end of input the server does a stopSoft(): i.e. run() returns when all requests are complete.
         * A server can only listen to one StdIOInfo.
         *
         * Note: If handleRequest() blocks (rather than yields) it uses a thread, so consider increasing workerCount.
         */
        void listen(TASock::StdIOInfo const& stdIO, Pynt& pynt);

    private:
        CoRoutine  createLineReaderJob(StreamData& info, int id);   // The main job.
        CoRoutine  createMessageJob(StreamData& info, int id);      // The worker jobs.
};

namespace UnitTest
{
    // Run a server inside a thread.
    // When we hit the destructor
    //      1: ask the server to stop
    //      2: wait for the thread to exit.
    template<typename T>
    class ServerRunner
    {
        T*                      activeServer;
        std::mutex              mutex;
        std::condition_variable condvar;
        std::thread             runner;
        public:
            template<typename... Args>
            ServerRunner(Args&&... args)
                : activeServer{nullptr}
                , runner([&]()
                {
                    ThorsLogInfo("ThorsAnvil::Nisse::Server::UnitTest::ServerRunner::ServerRunner", "<Thread:runner>", "Server Starting");
                    T   server{std::forward<Args>(args)...};
                    server.run([&]()
                               {
                                    std::unique_lock<std::mutex>  lock{mutex};
                                    activeServer = &server;
                                    condvar.notify_one();
                               });
                    std::unique_lock<std::mutex>    lock{mutex};
                    activeServer = nullptr;
                    ThorsLogInfo("ThorsAnvil::Nisse::Server::UnitTest::ServerRunner::ServerRunner", "<Thread:runner>", "Server Exiting");
                })
            {
                std::unique_lock<std::mutex>     lock{mutex};
                condvar.wait(lock, [&](){return activeServer != nullptr;});
            }
            ~ServerRunner()
            {
                {
                    std::unique_lock<std::mutex>     lock{mutex};
                    if (activeServer) {
                        activeServer->stopHard();
                    }
                }
                runner.join();
            }
            template<typename R>
            R callServer(std::function<R(T&)>&& action)
            {
                std::unique_lock<std::mutex>     lock{mutex};
                if (activeServer) {
                    return std::forward<std::function<R(T&)>>(action)(*activeServer);
                }
                return R();
            }
            void stopHard()
            {
                callServer<void>([](T& server) {server.stopHard();});
            }
            void stopSoft()
            {
                callServer<void>([](T& server) {server.stopSoft();});
            }
            void listen(TASock::ServerInit&& listenerInit, Pynt& pynt)
            {
                callServer<void>([&](T& server) {server.listen(std::forward<TASock::ServerInit>(listenerInit), pynt);});
            }
    };
};

}

#if defined(NISSE_HEADER_ONLY) && NISSE_HEADER_ONLY == 1
#include "Context.h"
#include "Context.source"
#include "PyntControl.h"
#include "PyntControl.source"
#include "Server.source"
#endif

#endif
