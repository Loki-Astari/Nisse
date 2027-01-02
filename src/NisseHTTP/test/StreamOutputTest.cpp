#include <gtest/gtest.h>
#include "StreamOutput.h"
#include "Util.h"
#include <string>

using namespace ThorsAnvil::Nisse::HTTP;

TEST(StreamOutputTest, ConstructBuf)
{
    StreamBufOutput     streamOutput;
}
TEST(StreamOutputTest, ConstrucBuftLength)
{
    std::stringstream   ss;
    StreamBufOutput     streamOutput(ss, 12);
}
TEST(StreamOutputTest, ConstructBufChunked)
{
    std::stringstream   ss;
    StreamBufOutput     streamOutput(ss, Encoding::Chunked);
}
TEST(StreamOutputTest, ConstructBufMove)
{
    std::stringstream   ss;
    StreamBufOutput     streamOutput(ss, Encoding::Chunked);
    StreamBufOutput     move(std::move(streamOutput));
}
TEST(StreamOutputTest, ConstructBufMoveAssign)
{
    std::stringstream   ss;
    StreamBufOutput     streamOutput(ss, Encoding::Chunked);
    StreamBufOutput     move;

    move = std::move(streamOutput);
}

TEST(StreamOutputTest, Construct)
{
    StreamOutput        streamOutput;
    EXPECT_FALSE(static_cast<bool>(streamOutput));
}
TEST(StreamOutputTest, ConstructLength)
{
    std::stringstream   ss;
    StreamOutput        streamOutput(ss, 12);
    EXPECT_TRUE(static_cast<bool>(streamOutput));
}
TEST(StreamOutputTest, ConstructChunked)
{
    std::stringstream   ss;
    StreamOutput        streamOutput(ss, Encoding::Chunked);
    EXPECT_TRUE(static_cast<bool>(streamOutput));
}
TEST(StreamOutputTest, ConstructAssignedLength)
{
    std::stringstream   ss;
    StreamOutput        streamOutput;
    EXPECT_FALSE(static_cast<bool>(streamOutput));

    streamOutput.addBuffer(StreamBufOutput(ss, 12));
    EXPECT_TRUE(static_cast<bool>(streamOutput));
}
TEST(StreamOutputTest, ConstructAssignedChunked)
{
    std::stringstream   ss;
    StreamOutput        streamOutput;
    EXPECT_FALSE(static_cast<bool>(streamOutput));

    streamOutput.addBuffer(StreamBufOutput(ss, Encoding::Chunked));
    EXPECT_TRUE(static_cast<bool>(streamOutput));
}
TEST(StreamOutputTest, WriteLengthStream)
{
    std::string         data = "This is sime test\n"
                               "One more line XXX\n"
                               "Should not be able to read this";
    std::stringstream   ss;
    StreamOutput        streamOutput(ss, 36);
    streamOutput << data;

    EXPECT_EQ(data.substr(0, 36), ss.str());
}
TEST(StreamOutputTest, WriteChunkedStream)
{
    std::string         data = "This is sime test\n"
                               "One more line XXX\n";
    std::stringstream   ss;
    {
        StreamOutput        streamOutput(ss, Encoding::Chunked);
        streamOutput << data;
    }

    EXPECT_EQ("24\r\nThis is sime test\nOne more line XXX\n\r\n0\r\n\r\n", ss.str());
}

TEST(StreamOutputTest, WriteChunkedStreamWithFlush)
{
    std::string         data1 = "This is sime test\n";
    std::string         data2 = "One more line XXX\n";
    std::stringstream   ss;
    {
        StreamOutput        streamOutput(ss, Encoding::Chunked);
        streamOutput << data1 << std::flush << data2;
    }

    EXPECT_EQ("12\r\nThis is sime test\n\r\n12\r\nOne more line XXX\n\r\n0\r\n\r\n", ss.str());
}

TEST(StreamOutputTest, WriteChunkedStreamWithFlushFlush)
{
    std::string         data1 = "This is sime test\n";
    std::string         data2 = "One more line XXX\n";
    std::stringstream   ss;
    {
        StreamOutput        streamOutput(ss, Encoding::Chunked);
        streamOutput << data1 << std::flush << data2 << std::flush;
    }

    EXPECT_EQ("12\r\nThis is sime test\n\r\n12\r\nOne more line XXX\n\r\n0\r\n\r\n", ss.str());
}

TEST(StreamOutputTest, WriteChunkedWithBufferFill)
{
    std::string         block100 = "1234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890";
    std::string         block1000= block100 + block100 + block100 + block100 + block100
                                 + block100 + block100 + block100 + block100 + block100;
    std::string         data1 = "This is sime test\n";
    std::string         data2 = "One more line XXX\n";
    std::stringstream   ss;
    {
        StreamOutput        streamOutput(ss, Encoding::Chunked);
        streamOutput << block1000 << data1 << data2;
    }

    using std::literals::string_literals::operator""s;
    EXPECT_EQ("40C\r\n"s + block1000 + data1 + data2 + "\r\n0\r\n\r\n", ss.str());
}

TEST(StreamOutputTest, LengthWithPut)
{
    std::stringstream   ss;
    {
        StreamOutput        streamOutput(ss, 5);
        streamOutput.put('a').put('b').put('c').put('d').put('e');
    }

    EXPECT_EQ("abcde", ss.str());
}

TEST(StreamOutputTest, LengthWithPutWithMore)
{
    std::stringstream   ss;
    {
        StreamOutput        streamOutput(ss, 5);
        streamOutput.put('a').put('b').put('c').put('d').put('e').put('f');
    }

    EXPECT_EQ("abcde", ss.str());
}

TEST(StreamOutputTest, ChunkedWithPut)
{
    std::stringstream   ss;
    {
        StreamOutput        streamOutput(ss, Encoding::Chunked);
        streamOutput.put('a').put('b').put('c').put('d').put('e');
    }

    EXPECT_EQ("5\r\nabcde\r\n0\r\n\r\n", ss.str());
}

TEST(StreamOutputTest, ChunkedWithPutWithMore)
{
    std::stringstream   ss;
    {
        StreamOutput        streamOutput(ss, Encoding::Chunked);
        streamOutput.put('a').put('b').put('c').put('d').put('e');
        streamOutput << 15;
    }

    EXPECT_EQ("7\r\nabcde15\r\n0\r\n\r\n", ss.str());
}

namespace
{
// The client has closed the connection: No data can be written.
struct ClosedBuffer: public std::streambuf
{
    virtual std::streamsize xsputn(char const*, std::streamsize) override   {return 0;}
    virtual int_type        overflow(int_type) override                     {return traits_type::eof();}
};

// The client has closed the connection: Writing throws (See: FileDescriptor::writeToStream() EPIPE).
struct ThrowingBuffer: public std::streambuf
{
    virtual std::streamsize xsputn(char const*, std::streamsize) override   {throw std::runtime_error("Broken pipe");}
    virtual int_type        overflow(int_type) override                     {throw std::runtime_error("Broken pipe");}
};
}

TEST(StreamOutputTest, LengthWriteToClosedStreamFails)
{
    ClosedBuffer        closed;
    std::ostream        base(&closed);
    StreamOutput        streamOutput(base, 5000);

    streamOutput << std::string(5000, 'x');
    EXPECT_TRUE(streamOutput.bad());
}

TEST(StreamOutputTest, ChunkedWriteToClosedStreamFails)
{
    ClosedBuffer        closed;
    std::ostream        base(&closed);
    StreamOutput        streamOutput(base, Encoding::Chunked);

    streamOutput << std::string(5000, 'x');
    EXPECT_TRUE(streamOutput.bad());
}

TEST(StreamOutputTest, ChunkedPutToClosedStreamFails)
{
    ClosedBuffer        closed;
    std::ostream        base(&closed);
    StreamOutput        streamOutput(base, Encoding::Chunked);

    // The failure is not seen until the chunk buffer is full.
    for (int loop = 0; loop < 5000 && streamOutput; ++loop) {
        streamOutput.put('x');
    }
    EXPECT_TRUE(streamOutput.bad());
}

TEST(StreamOutputTest, LengthDestructorDoesNotThrow)
{
    ThrowingBuffer      throwing;
    std::ostream        base(&throwing);
    {
        // Not all the data is written, so the destructor will try and pad the output.
        StreamOutput        streamOutput(base, 10);
    }
    SUCCEED();
}

TEST(StreamOutputTest, ChunkedDestructorDoesNotThrow)
{
    ThrowingBuffer      throwing;
    std::ostream        base(&throwing);
    {
        // The data is still in the chunk buffer, so it is written by the destructor.
        StreamOutput        streamOutput(base, Encoding::Chunked);
        streamOutput << "Data";
        EXPECT_TRUE(streamOutput.good());
    }
    SUCCEED();
}
