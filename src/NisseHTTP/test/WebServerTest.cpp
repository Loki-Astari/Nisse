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
