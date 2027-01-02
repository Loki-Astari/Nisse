#include "gtest/gtest.h"
#include "Server.h"
#include "Pynt.h"
#include "Context.h"

#include <algorithm>
#include <chrono>
#include <latch>
#include <set>
#include <string>
#include <thread>
#include <vector>

#ifndef __WINNT__
// Windows does not support non blocking pipes.
#include <fcntl.h>
#include <unistd.h>

using ThorsAnvil::Nisse::Server::IOServer;
using ThorsAnvil::Nisse::Server::Pynt;
using ThorsAnvil::Nisse::Server::PyntResult;
using ThorsAnvil::Nisse::Server::Context;

namespace TASock = ThorsAnvil::ThorsSocket;

namespace
{

using Action = std::function<void(std::string const&, std::iostream&)>;

class LinePynt: public Pynt
{
    Action action;
    public:
        LinePynt(Action&& action) : action{std::move(action)} {}
        virtual PyntResult handleRequest(TASock::SocketStream& stream, Context&) override
        {
            std::string line;
            std::getline(stream, line);
            action(line, stream);
            return PyntResult::More;
        }
};

struct StdIOPipes
{
    int in[2];
    int out[2];
    StdIOPipes()
    {
        if (::pipe(in) != 0 || ::pipe(out) != 0) {
            throw std::runtime_error("pipe failed");
        }
    }
    ~StdIOPipes()
    {
        closeInput();
        closeOutput();
        ::close(in[0]);
        ::close(out[0]);
    }
    void closeInput()   {if (in[1] != -1)  {::close(in[1]);in[1] = -1;}}
    void closeOutput()  {if (out[1] != -1) {::close(out[1]);out[1] = -1;}}
    void send(std::string const& data)
    {
        ASSERT_EQ(static_cast<ssize_t>(data.size()), ::write(in[1], data.data(), data.size()));
    }
    TASock::StdIOInfo info()    {return {in[0], std::make_shared<TASock::SharedOutput>(out[1])};}
    std::vector<std::string> readLines()
    {
        std::vector<std::string>    result(1);
        char    buffer[4096];
        ssize_t size;
        while ((size = ::read(out[0], buffer, sizeof(buffer))) > 0)
        {
            for (char c: std::string_view(buffer, size))
            {
                if (c == '\n') {
                    result.emplace_back();
                }
                else {
                    result.back() += c;
                }
            }
        }
        EXPECT_EQ("", result.back());       // All output is '\n' terminated.
        result.pop_back();
        return result;
    }
};

// Run the server until the end of the input. Returns all the lines of output.
std::vector<std::string> runServer(StdIOPipes& pipes, Pynt& pynt, std::size_t workers, std::chrono::milliseconds readDelay = {})
{
    std::thread     runner([&]()
    {
        {
            IOServer  server{workers};
            server.listen(pipes.info(), pynt);
            server.run();
        }
        pipes.closeOutput();
    });
    std::this_thread::sleep_for(readDelay);
    std::vector<std::string>    result = pipes.readLines();
    runner.join();
    return result;
}

}

TEST(ServerStdIOTest, EveryLineIsARequest)
{
    StdIOPipes      pipes;
    LinePynt        pynt{[](std::string const& line, std::iostream& stream) {stream << "Reply " << line << "\n";}};
    std::set<std::string>   expected;
    for (int loop = 0; loop < 200; ++loop)
    {
        pipes.send(std::to_string(loop) + "\n");
        expected.insert("Reply " + std::to_string(loop));
    }
    pipes.closeInput();

    std::vector<std::string>    result = runServer(pipes, pynt, 4);
    EXPECT_EQ(200u, result.size());
    EXPECT_EQ(expected, std::set<std::string>(result.begin(), result.end()));
}

TEST(ServerStdIOTest, LastRequestBeforeEOFIsNotLost)
{
    LinePynt        pynt{[](std::string const& line, std::iostream& stream) {stream << line << std::endl;}};
    for (int loop = 0; loop < 20; ++loop)
    {
        StdIOPipes      pipes;
        pipes.send("Request\n");
        pipes.closeInput();
        EXPECT_EQ(std::vector<std::string>{"Request"}, runServer(pipes, pynt, 1));
    }
}

TEST(ServerStdIOTest, NoInput)
{
    StdIOPipes      pipes;
    LinePynt        pynt{[](std::string const&, std::iostream&) {FAIL();}};
    pipes.closeInput();
    EXPECT_TRUE(runServer(pipes, pynt, 1).empty());
}

TEST(ServerStdIOTest, InputFromDevNull)
{
    // Event libraries don't generate read events for this.
    StdIOPipes      pipes;
    LinePynt        pynt{[](std::string const&, std::iostream&) {FAIL();}};
    int             devNull = ::open("/dev/null", O_RDONLY);
    ASSERT_NE(-1, devNull);
    ASSERT_NE(-1, ::dup2(devNull, pipes.in[0]));
    ::close(devNull);
    EXPECT_TRUE(runServer(pipes, pynt, 1).empty());
}

TEST(ServerStdIOTest, RequestsAreConcurrent)
{
    // The first request can't complete until the second request has been handled.
    StdIOPipes      pipes;
    std::latch      second{1};
    LinePynt        pynt{[&](std::string const& line, std::iostream& stream)
    {
        if (line == "First") {
            second.wait();
        }
        stream << line << std::endl;
        if (line == "Second") {
            second.count_down();
        }
    }};
    pipes.send("First\nSecond\n");
    pipes.closeInput();
    EXPECT_EQ((std::vector<std::string>{"Second", "First"}), runServer(pipes, pynt, 3));
}

// The lines are much larger than the pipe. So each job blocks many times while writing a line.
// The client does not read until all the jobs have had time to block.
void checkLargeOutput(std::size_t workers)
{
    static constexpr std::size_t    lineSize = 300'000;
    StdIOPipes          pipes;
    std::atomic<int>    started{0};
    LinePynt            pynt{[&](std::string const& line, std::iostream& stream)
    {
        ++started;
        for (int loop = 0; loop < 3; ++loop)
        {
            // Write in small pieces, so that a line is made from several writes.
            for (std::size_t size = 0; size < lineSize; size += 1000) {
                stream << std::string(1000, line[0]);
            }
            stream << std::endl;
        }
    }};
    pipes.send("A\nB\nC\nD\nE\n");
    pipes.closeInput();

    std::vector<std::string>    result;
    std::thread     runner([&](){result = runServer(pipes, pynt, workers, std::chrono::milliseconds(500));});
    std::this_thread::sleep_for(std::chrono::milliseconds(400));
    // Nothing has been read, yet all the jobs have started.
    // So jobs that can't write have yielded rather than blocking the thread.
    EXPECT_EQ(5, started);
    runner.join();

    ASSERT_EQ(15u, result.size());
    std::multiset<char>     count;
    for (auto const& line: result)
    {
        EXPECT_EQ(lineSize, line.size());
        EXPECT_EQ(std::string::npos, line.find_first_not_of(line[0]));
        count.insert(line[0]);
    }
    for (char c: {'A', 'B', 'C', 'D', 'E'}) {
        EXPECT_EQ(3u, count.count(c));
    }
}

TEST(ServerStdIOTest, LargeOutputOneThread)     {checkLargeOutput(1);}
TEST(ServerStdIOTest, LargeOutputManyThreads)   {checkLargeOutput(4);}

TEST(ServerStdIOTest, HandlerThrowingWhileWritingReleasesOutput)
{
    StdIOPipes      pipes;
    LinePynt        pynt{[](std::string const& line, std::iostream& stream)
    {
        if (line == "Bad")
        {
            stream << "Part" << std::flush;
            throw std::runtime_error("Handler failed");
        }
        stream << line << std::endl;
    }};
    pipes.send("Bad\nGood\n");
    pipes.closeInput();
    // The unterminated output is followed by the next line.
    EXPECT_EQ(std::vector<std::string>{"PartGood"}, runServer(pipes, pynt, 1));
}

TEST(ServerStdIOTest, StopHardWithBlockedOutput)
{
    StdIOPipes          pipes;
    std::atomic<int>    started{0};
    LinePynt            pynt{[&](std::string const&, std::iostream& stream)
    {
        ++started;
        stream << std::string(1'000'000, 'X') << std::endl;
    }};
    pipes.send("A\nB\n");

    IOServer        server{2};
    server.listen(pipes.info(), pynt);
    std::thread     stopper([&]()
    {
        while (started != 2) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        server.stopHard();
    });
    server.run();
    stopper.join();
    // The destructor of server must unwind both jobs: one owns the output, the other is waiting for it.
}

TEST(ServerStdIOTest, ListenTwice)
{
    StdIOPipes      pipes;
    LinePynt        pynt{[](std::string const&, std::iostream&) {}};
    IOServer        server;
    server.listen(pipes.info(), pynt);
    EXPECT_THROW(server.listen(pipes.info(), pynt), std::runtime_error);
}
#endif
