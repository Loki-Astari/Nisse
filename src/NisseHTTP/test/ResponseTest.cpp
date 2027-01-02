#include "gtest/gtest.h"
#include "Response.h"
#include "Util.h"
#include <sstream>
#include <ThorsLogging/ThorsLogging.h>

using namespace ThorsAnvil::Nisse::HTTP;

TEST(ResponseTest, Construct)
{
    std::stringstream   ss;
    {
        Response            response(ss, Version::HTTP1_1);
    }

    EXPECT_EQ("HTTP/1.1 200 OK\r\n"
              "content-length: 0\r\n"
              "\r\n", ss.str());
}

TEST(ResponseTest, ConstructNotStandard)
{
    std::stringstream   ss;
    {
        Response            response(ss, Version::HTTP1_1, 404);
    }

    EXPECT_EQ("HTTP/1.1 404 Not Found\r\n"
              "content-length: 0\r\n"
              "\r\n", ss.str());
}

TEST(ResponseTest, SetStateAfter)
{
    std::stringstream   ss;
    {
        Response            response(ss, Version::HTTP1_1);
        response.setStatus(511);
    }

    EXPECT_EQ("HTTP/1.1 511 Network Authentication Required\r\n"
              "content-length: 0\r\n"
              "\r\n", ss.str());
}

TEST(ResponseTest, AddLength)
{
    std::stringstream   ss;
    {
        Response            response(ss, Version::HTTP1_1);
    }

    EXPECT_EQ("HTTP/1.1 200 OK\r\n"
              "content-length: 0\r\n"
              "\r\n", ss.str());
}

TEST(ResponseTest, AddChunked)
{
    std::stringstream   ss;
    {
        Response            response(ss, Version::HTTP1_1);

        response.body(Encoding::Chunked);
    }

    EXPECT_EQ("HTTP/1.1 200 OK\r\n"
              "transfer-encoding: chunked\r\n"
              "\r\n"
              "0\r\n\r\n",
              ss.str());
}

TEST(ResponseTest, ZeroLengthWithHeader)
{
    std::stringstream   ss;
    {
        Response            response(ss, Version::HTTP1_1);

        response.addHeader("twist", "drive");
    }

    EXPECT_EQ("HTTP/1.1 200 OK\r\n"
              "twist: drive\r\n"
              "content-length: 0\r\n"
              "\r\n",
              ss.str());
}

TEST(ResponseTest, ZeroLengthWithHeaderContent)
{
    std::stringstream   ss;
    {
        Response            response(ss, Version::HTTP1_1);

        response.addHeader("twist", "drive")
                .addHeader("content-length", "45");
    }

    EXPECT_EQ("HTTP/1.1 200 OK\r\n"
              "twist: drive\r\n"
              "content-length: 0\r\n"
              "\r\n",
              ss.str());
}

TEST(ResponseTest, ZeroLengthWithHeaderChunked)
{
    std::stringstream   ss;
    {
        Response            response(ss, Version::HTTP1_1);

        response.addHeader("twist", "drive")
                .addHeader("transfer-encoding", "chunked");
    }

    EXPECT_EQ("HTTP/1.1 200 OK\r\n"
              "twist: drive\r\n"
              "content-length: 0\r\n"
              "\r\n",
              ss.str());
}

TEST(ResponseTest, FiveLengthWithHeader)
{
    std::stringstream   ss;
    {
        Response            response(ss, Version::HTTP1_1);

        response.addHeader("twist", "drive")
                .body(5) << "abcde";
    }

    EXPECT_EQ("HTTP/1.1 200 OK\r\n"
              "twist: drive\r\n"
              "content-length: 5\r\n"
              "\r\n"
              "abcde",
              ss.str());
}

TEST(ResponseTest, FiveLengthWithHeaderContent)
{
    std::stringstream   ss;
    {
        Response            response(ss, Version::HTTP1_1);

        response.addHeader("twist", "drive")
                .addHeader("content-length", "45")
                .body(5) << "abcde";
    }

    EXPECT_EQ("HTTP/1.1 200 OK\r\n"
              "twist: drive\r\n"
              "content-length: 5\r\n"
              "\r\n"
              "abcde",
              ss.str());
}

TEST(ResponseTest, FiveLengthWithHeaderChunked)
{
    std::stringstream   ss;
    {
        Response            response(ss, Version::HTTP1_1);

        response.addHeader("twist", "drive")
                .addHeader("transfer-encoding", "chunked")
                .body(5) << "abcde";
    }

    EXPECT_EQ("HTTP/1.1 200 OK\r\n"
              "twist: drive\r\n"
              "content-length: 5\r\n"
              "\r\n"
              "abcde",
              ss.str());
}
/// ###
TEST(ResponseTest, ZeroChunkedWithHeader)
{
    std::stringstream   ss;
    {
        Response            response(ss, Version::HTTP1_1);

        response.addHeader("twist", "drive")
                .body(Encoding::Chunked);
    }

    EXPECT_EQ("HTTP/1.1 200 OK\r\n"
              "twist: drive\r\n"
              "transfer-encoding: chunked\r\n"
              "\r\n"
              "0\r\n\r\n",
              ss.str());
}

TEST(ResponseTest, ZeroChunkedWithHeaderContent)
{
    std::stringstream   ss;
    {
        Response            response(ss, Version::HTTP1_1);

        response.addHeader("twist", "drive")
                .addHeader("content-length", "45")
                .body(Encoding::Chunked);
    }

    EXPECT_EQ("HTTP/1.1 200 OK\r\n"
              "twist: drive\r\n"
              "transfer-encoding: chunked\r\n"
              "\r\n"
              "0\r\n\r\n",
              ss.str());
}

TEST(ResponseTest, ZeroChunkedWithHeaderChunked)
{
    std::stringstream   ss;
    {
        Response            response(ss, Version::HTTP1_1);

        response.addHeader("twist", "drive")
                .addHeader("transfer-encoding", "chunked")
                .body(Encoding::Chunked);
    }

    EXPECT_EQ("HTTP/1.1 200 OK\r\n"
              "twist: drive\r\n"
              "transfer-encoding: chunked\r\n"
              "\r\n"
              "0\r\n\r\n",
              ss.str());
}

TEST(ResponseTest, FiveChunkedWithHeader)
{
    std::stringstream   ss;
    {
        Response            response(ss, Version::HTTP1_1);

        response.addHeader("twist", "drive")
                .body(Encoding::Chunked) << "abcde";
    }

    EXPECT_EQ("HTTP/1.1 200 OK\r\n"
              "twist: drive\r\n"
              "transfer-encoding: chunked\r\n"
              "\r\n"
              "5\r\nabcde\r\n"
              "0\r\n\r\n",
              ss.str());
}

TEST(ResponseTest, FiveChunkedWithHeaderContent)
{
    std::stringstream   ss;
    {
        Response            response(ss, Version::HTTP1_1);

        response.addHeader("twist", "drive")
                .addHeader("content-length", "45")
                .body(Encoding::Chunked) << "abcde";
    }

    EXPECT_EQ("HTTP/1.1 200 OK\r\n"
              "twist: drive\r\n"
              "transfer-encoding: chunked\r\n"
              "\r\n"
              "5\r\nabcde\r\n"
              "0\r\n\r\n",
              ss.str());
}

TEST(ResponseTest, FiveChunkedWithHeaderChunked)
{
    std::stringstream   ss;
    {
        Response            response(ss, Version::HTTP1_1);

        response.addHeader("twist", "drive")
                .addHeader("transfer-encoding", "chunked")
                .body(Encoding::Chunked) << "abcde";
    }

    EXPECT_EQ("HTTP/1.1 200 OK\r\n"
              "twist: drive\r\n"
              "transfer-encoding: chunked\r\n"
              "\r\n"
              "5\r\nabcde\r\n"
              "0\r\n\r\n",
              ss.str());
}

TEST(ResponseTest, BodyNoHeaders)
{
    std::stringstream   ss;
    {
        Response            response(ss, Version::HTTP1_1);
        response.body(Encoding::Chunked) << "abcde";
    }

    EXPECT_EQ("HTTP/1.1 200 OK\r\n"
              "transfer-encoding: chunked\r\n"
              "\r\n"
              "5\r\nabcde\r\n"
              "0\r\n\r\n",
              ss.str());
}

TEST(ResponseTest, HeadersAfterBody)
{
    auto action = []()
    {
        std::stringstream   ss;
        {
            Response            response(ss, Version::HTTP1_1);

            response.addHeader("OK", "stuff");
            response.body(Encoding::Chunked);
            response.addHeader("Bad", "stuff");
        }
    };

    EXPECT_THROW(
        action(),
        std::runtime_error
    );
}

TEST(ResponseTest, MultiperHeadersOK)
{
    auto action = []()
    {
        std::stringstream   ss;
        {
            Response            response(ss, Version::HTTP1_1);

            response.addHeader("OK", "stuff");
            response.addHeader("Bad", "stuff");
            response.body(Encoding::Chunked);
        }
    };

    EXPECT_NO_THROW(
        action()
    );
}

TEST(ResponseTest, SetStatusAfterHeader)
{
    std::stringstream   ss;
    {
        Response            response(ss, Version::HTTP1_1);
        response.addHeader("connection", "close");
        response.setStatus(404);
    }

    EXPECT_EQ("HTTP/1.1 404 Not Found\r\n"
              "connection: close\r\n"
              "content-length: 0\r\n"
              "\r\n", ss.str());
}

TEST(ResponseTest, SetStatusAfterBody)
{
    std::stringstream   ss;
    Response            response(ss, Version::HTTP1_1);
    response.body(0);

    EXPECT_THROW(response.setStatus(404), std::runtime_error);
}

// Reading the request failed before the response is sent.
std::string responseWhenRequestBodyInvalid(int status)
{
    std::stringstream   ss;
    {
        Response            response(ss, Version::HTTP1_1, status);
        ss.setstate(std::ios_base::failbit);
        response.addHeader("x-foo", "bar");
        response.body(5) << "hello";
    }
    EXPECT_TRUE(ss.fail());
    return ss.str();
}

TEST(ResponseTest, RequestBodyInvalid)
{
    EXPECT_EQ("HTTP/1.1 400 Bad Request\r\n"
              "x-foo: bar\r\n"
              "content-length: 5\r\n"
              "\r\n"
              "hello", responseWhenRequestBodyInvalid(200));
}

TEST(ResponseTest, RequestBodyInvalidKeepsError)
{
    EXPECT_EQ("HTTP/1.1 501 Not Implemented\r\n"
              "x-foo: bar\r\n"
              "content-length: 5\r\n"
              "\r\n"
              "hello", responseWhenRequestBodyInvalid(501));
}
