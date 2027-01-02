#include "gtest/gtest.h"

#include "Server.h"
#include "ClientHTTP.h"


using WebServerRunner = ThorsAnvil::Nisse::Server::UnitTest::ServerRunner<ThorsAnvil::Nisse::HTTP::UnitTest::WebServer>;

TEST(MugServerTest, ServiceRunAddServerWithFileValidateWorks)
{
#ifdef  __WINNT__
    GTEST_SKIP();
#endif

    WebServerRunner     server;

    ThorsAnvil::Nisse::HTTP::ClientHTTP         client({"localhost", 8070});
    ThorsAnvil::Nisse::HTTP::HeaderRequest      headers;
    headers.add("accept", "application/json");
    std::string result = client.get<std::string>({.path = "/files/page1", .headers = headers});

    ASSERT_EQ("Data for page 1\n", result);
}

// Send raw data to the server and return the first line of the response.
std::string getStatusLine(std::string const& message)
{
    ThorsAnvil::ThorsSocket::SocketStream   stream{{"localhost", 8070}};
    stream << message << std::flush;

    std::string     line;
    std::getline(stream, line);
    return line;
}

TEST(MugServerTest, InvalidRequestLineResponseHasVersion)
{
#ifdef  __WINNT__
    GTEST_SKIP();
#endif

    WebServerRunner     server;
    EXPECT_EQ("HTTP/1.1 400 Bad Request\r", getStatusLine("GARBAGE\r\n"));
}

TEST(MugServerTest, RequestLineTooLongGetsResponse)
{
#ifdef  __WINNT__
    GTEST_SKIP();
#endif

    WebServerRunner     server;
    // Exactly what the server will read before giving up.
    // If there was unread data the close could discard the response before we read it.
    std::string         start = "GET /";
    EXPECT_EQ("HTTP/1.1 400 Bad Request\r", getStatusLine(start + std::string(8192 - start.size(), 'a')));
}

TEST(MugServerTest, HeaderLineTooLongGetsResponse)
{
#ifdef  __WINNT__
    GTEST_SKIP();
#endif

    WebServerRunner     server;
    // Exactly what the server will read before giving up (see RequestLineTooLongGetsResponse).
    std::string         start = "GET /files/page1 HTTP/1.1\r\nx-long: ";
    EXPECT_EQ("HTTP/1.1 400 Bad Request\r", getStatusLine(start + std::string(4096 * 3 - start.size(), 'a')));
}

// Send raw data to the server, and return everything it sends before closing the connection.
std::string getAllResponses(std::string const& message)
{
    ThorsAnvil::ThorsSocket::SocketStream   stream{{"localhost", 8070}};
    stream << message << std::flush;
    return std::string(std::istreambuf_iterator<char>{stream}, std::istreambuf_iterator<char>{});
}

TEST(MugServerTest, ErrorStatusWhenConnectionCloses)
{
#ifdef  __WINNT__
    GTEST_SKIP();
#endif

    WebServerRunner     server;
    std::string const   expected = " 404 Not Found\r\nconnection: close\r\ncontent-length: 0\r\n\r\n";
    EXPECT_EQ("HTTP/1.1" + expected, getAllResponses("GET /missing HTTP/1.1\r\nhost: localhost\r\nconnection: close\r\n\r\n"));
    EXPECT_EQ("HTTP/1.0" + expected, getAllResponses("GET /missing HTTP/1.0\r\nhost: localhost\r\n\r\n"));
}

// Sends the body of the request back to the client.
class EchoServer: public ThorsAnvil::Nisse::HTTP::UnitTest::WebServer
{
    public:
        EchoServer()
        {
            using ThorsAnvil::Nisse::HTTP::Request;
            using ThorsAnvil::Nisse::HTTP::Response;
            addPath(ThorsAnvil::Nisse::HTTP::Method::POST, "/read", [](Request const& request, Response& response)
            {
                std::string  body(std::istreambuf_iterator<char>{request.body()}, std::istreambuf_iterator<char>{});
                response.body(body.size()) << body;
                return true;
            });
        }
};

TEST(MugServerTest, InvalidBodyGetsOneResponse)
{
#ifdef  __WINNT__
    GTEST_SKIP();
#endif

    ThorsAnvil::Nisse::Server::UnitTest::ServerRunner<EchoServer>   server;
    EXPECT_EQ("HTTP/1.1 400 Bad Request\r\ncontent-length: 5\r\n\r\nhello",
              getAllResponses("POST /read HTTP/1.1\r\nhost: localhost\r\ntransfer-encoding: chunked\r\n\r\n5\r\nhello\r\nZZ\r\n"));
}
