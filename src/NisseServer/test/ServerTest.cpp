#include "gtest/gtest.h"
#include <latch>
#include <thread>
#include "Server.h"
#include "Pynt.h"
#ifndef __WINNT__
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

using ThorsAnvil::Nisse::Server::Server;
using ThorsAnvil::Nisse::Server::Pynt;
using ThorsAnvil::Nisse::Server::PyntResult;
using ThorsAnvil::Nisse::Server::Context;

class SocketSetUp
{
#ifdef __WINNT__
    public:
        SocketSetUp()
        {
            WSADATA wsaData;
            WORD wVersionRequested = MAKEWORD(2, 2);
            int err = WSAStartup(wVersionRequested, &wsaData);
            if (err != 0) {
                printf("WSAStartup failed with error: %d\n", err);
                throw std::runtime_error("Failed to set up Sockets");
            }
        }
        ~SocketSetUp()
        {
            WSACleanup();
        }
#endif
};


/*
 * Some locations were we build do not currently support std::jthread.
 * This is a simplified version just for testing purposes.
 */
//    std::jthread
class LocalJthread: public std::thread
{
    public:
        using std::thread::thread;
        ~LocalJthread()
        {
            join();
        }
};

namespace TASock = ThorsAnvil::ThorsSocket;

class PyntTest: public Pynt
{
    public:
        virtual PyntResult handleRequest(TASock::SocketStream& /*stream*/, Context& /*context*/) override
        {
            using namespace std::chrono_literals;
            std::this_thread::sleep_for(2s);
            return PyntResult::Done;
        }
};
PyntTest    testerPynt;


TEST(ServerTest, stopSoft)
{
    SocketSetUp     socketSetup;
    ((void)socketSetup);
    ThorsAnvil::Nisse::Server::UnitTest::ServerRunner<Server>   server;
    server.listen(TASock::ServerInfo{8070}, testerPynt);

    server.stopSoft();
}

TEST(ServerTest, stopHard)
{
#ifdef __WINNT__
    GTEST_SKIP();
#endif
    SocketSetUp     socketSetup;
    ((void)socketSetup);
    ThorsAnvil::Nisse::Server::UnitTest::ServerRunner<Server>   server;
    server.listen(TASock::ServerInfo{8070}, testerPynt);

    server.stopHard();
}

TEST(ServerTest, stopSoftWithWork)
{
#ifdef __WINNT__
    GTEST_SKIP();
#endif
    SocketSetUp     socketSetup;
    ((void)socketSetup);
    ThorsAnvil::Nisse::Server::UnitTest::ServerRunner<Server>   server;
    server.listen(TASock::ServerInfo{8070}, testerPynt);

    auto action = [&](){
        TASock::SocketStream socketData({"localhost", 8070});
        socketData << "Check" << std::flush;
    };

    LocalJthread    work2(action);

    server.stopSoft();
}


TEST(ServerTest, stopHardWithWork)
{
#ifdef __WINNT__
    GTEST_SKIP();
#endif
    SocketSetUp     socketSetup;
    ((void)socketSetup);
    ThorsAnvil::Nisse::Server::UnitTest::ServerRunner<Server>   server;
    server.listen(TASock::ServerInfo{8070}, testerPynt);

    auto action = [&](){
        TASock::SocketStream socketData({"localhost", 8070});
        // I am getting an issue with the LSP telling me the line below is an error.
        // But it compiles fine. If you can explain to me why so I can resolve that would be great.
        // TODO: Understand the LSP error.
        socketData << "Check" << std::flush;
    };
    LocalJthread    work2(action);

    server.stopHard();
}

#ifndef __WINNT__
// While this object is alive the process can not open any more file descriptors.
// Those that are already open can still be used.
class NoFileDescriptors
{
    rlimit  original;
    public:
        NoFileDescriptors()
        {
            ::getrlimit(RLIMIT_NOFILE, &original);
            rlimit  none = original;
            none.rlim_cur = 3;
            ::setrlimit(RLIMIT_NOFILE, &none);
        }
        ~NoFileDescriptors()
        {
            ::setrlimit(RLIMIT_NOFILE, &original);
        }
        NoFileDescriptors(NoFileDescriptors const&)             = delete;
        NoFileDescriptors& operator=(NoFileDescriptors const&)  = delete;
};

class PyntReply: public Pynt
{
    public:
        virtual PyntResult handleRequest(TASock::SocketStream& stream, Context& /*context*/) override
        {
            stream << "Reply" << std::flush;
            return PyntResult::Done;
        }
};

TEST(ServerTest, AcceptRecoversWhenFileDescriptorsAreReleased)
{
    using namespace std::chrono_literals;

    PyntReply   replyPynt;
    ThorsAnvil::Nisse::Server::UnitTest::ServerRunner<Server>   server;
    server.listen(TASock::ServerInfo{8071}, replyPynt);
    std::this_thread::sleep_for(100ms);

    // Create the file descriptor now, as it can't be done when there are none available.
    int         blocked = ::socket(AF_INET, SOCK_STREAM, 0);
    ASSERT_NE(-1, blocked);
    sockaddr_in address{};
    address.sin_family      = AF_INET;
    address.sin_port        = htons(8071);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    {
        NoFileDescriptors   noFileDescriptors;
        ASSERT_EQ(0, ::connect(blocked, reinterpret_cast<sockaddr*>(&address), sizeof(address)));
        // Give the server time to fail to accept the connection.
        std::this_thread::sleep_for(200ms);
    }

    // The server should now accept connections.
    // Note: Depending on the OS the first client may have been dropped. So use another one.
    int         fd = ::socket(AF_INET, SOCK_STREAM, 0);
    ASSERT_NE(-1, fd);
    timeval     timeout{5, 0};      // Fail rather than hang.
    ::setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

    char        buffer[5];
    ssize_t     size = -1;
    if (::connect(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0 && ::send(fd, "X", 1, 0) == 1) {
        size = ::recv(fd, buffer, sizeof(buffer), MSG_WAITALL);
    }
    ::close(fd);
    ::close(blocked);
    EXPECT_EQ("Reply", std::string(buffer, size > 0 ? size : 0));
}
#endif
