#include <gtest/gtest.h>
#include <iterator>
#include <sstream>
#include <string_view>
#include "StreamInput.h"
#include "Util.h"

using namespace ThorsAnvil::Nisse::HTTP;

TEST(StreamInputTest, ConstrucBuftLength)
{
    std::stringstream   ss;
    StreamBufInput      streamInput(ss, 12, [](std::ios_base::iostate){});
}
TEST(StreamInputTest, ConstructBufChunked)
{
    std::stringstream   ss;
    StreamBufInput      streamInput(ss, Encoding::Chunked, [](std::ios_base::iostate){});
}
TEST(StreamInputTest, ConstructBufMove)
{
    std::stringstream   ss;
    StreamBufInput      streamInput(ss, Encoding::Chunked, [](std::ios_base::iostate){});
    StreamBufInput      move(std::move(streamInput));
}
TEST(StreamInputTest, ConstructBufMoveAssign)
{
    std::stringstream   ss;
    StreamBufInput      streamInput(ss, Encoding::Chunked, [](std::ios_base::iostate){});
    StreamBufInput      move(ss, 0, [](std::ios_base::iostate){});

    move = std::move(streamInput);
}

TEST(StreamInputTest, Construct)
{
    StreamInput     streamInput;
    EXPECT_FALSE(static_cast<bool>(streamInput));
}
TEST(StreamInputTest, ConstructLength)
{
    std::stringstream   ss;
    StreamInput     streamInput(ss, 12);
    EXPECT_TRUE(static_cast<bool>(streamInput));
}
TEST(StreamInputTest, ConstructChunked)
{
    std::stringstream   ss;
    StreamInput     streamInput(ss, Encoding::Chunked);
    EXPECT_TRUE(static_cast<bool>(streamInput));
}
TEST(StreamInputTest, ConstructAssignedLength)
{
    StreamInput     streamInput;
    EXPECT_FALSE(static_cast<bool>(streamInput));

    std::stringstream   ss;
    streamInput.addBuffer(StreamBufInput(ss, 12, [](std::ios_base::iostate){}));
    EXPECT_TRUE(static_cast<bool>(streamInput));
}
TEST(StreamInputTest, ConstructAssignedChunked)
{
    StreamInput     streamInput;
    EXPECT_FALSE(static_cast<bool>(streamInput));

    std::stringstream   ss;
    streamInput.addBuffer(StreamBufInput(ss, Encoding::Chunked, [](std::ios_base::iostate){}));
    EXPECT_TRUE(static_cast<bool>(streamInput));
}
TEST(StreamInputTest, ReadLengthStream)
{
    std::stringstream   stream{"This is sime test\n"
                               "One more line XXX\n"
                               "Should not be able to read this"
                              };
    StreamInput     streamInput(stream, 36);

    std::string line;
    std::string expected[3] = {"This is sime test", "One more line XXX", "Protection"};
    int count = 0;

    while (std::getline(streamInput, line))
    {
        ASSERT_LT(count, 2);
        EXPECT_EQ(line, expected[count]);
        ++count;
    }
    EXPECT_EQ(2, count);
    EXPECT_TRUE(std::ios::eofbit & streamInput.rdstate());
}
TEST(StreamInputTest, ReadChunkedStream)
{
    std::stringstream   stream{"12\r\nThis is sime test\n\r\n"
                               "12\r\nOne more line XXX\n\r\n"
                               "0\r\n"
                               "Should not be able to read this"
                              };
    StreamInput     streamInput(stream, Encoding::Chunked);

    std::string line;
    std::string expected[3] = {"This is sime test", "One more line XXX", "Protection"};
    int count = 0;

    while (std::getline(streamInput, line))
    {
        ASSERT_LT(count, 2);
        EXPECT_EQ(line, expected[count]);
        ++count;
    }
    EXPECT_EQ(2, count);
    EXPECT_TRUE(std::ios::eofbit & streamInput.rdstate());
}
TEST(StreamInputTest, ReadBulkLengthStream)
{
    std::stringstream   stream{"This is sime test\n"
                               "One more line XXX\n"
                               "Should not be able to read this"
                              };
    StreamInput     streamInput(stream, 36);

    char buffer[100] = {0};
    streamInput.read(buffer, 99);
    std::string_view    bufferView{buffer};
    EXPECT_EQ(bufferView, "This is sime test\nOne more line XXX\n");
}
TEST(StreamInputTest, ReadBulkChunkedStream)
{
    std::stringstream   stream{"12\r\nThis is sime test\n\r\n"
                               "12\r\nOne more line XXX\n\r\n"
                               "0\r\n"
                               "Should not be able to read this"
                              };
    StreamInput     streamInput(stream, Encoding::Chunked);

    char buffer[100] = {0};
    streamInput.read(buffer, 99);
    std::string_view    bufferView{buffer};
    EXPECT_EQ(bufferView, "This is sime test\nOne more line XXX\n");
}

TEST(StreamInputTest, BufSeekBegInShouldFail)
{
    std::stringstream   stream{"12\r\nThis is sime test\n\r\n"
                               "12\r\nOne more line XXX\n\r\n"
                               "0\r\n"
                               "Should not be able to read this"
                              };
    StreamInput     streamInput(stream, Encoding::Chunked);

    char buffer[100] = {0};
    streamInput.read(buffer, 5);
    StreamInput::pos_type newPos = streamInput.rdbuf()->pubseekoff(3, std::ios_base::beg, std::ios_base::in);
    EXPECT_EQ(5, newPos);
}

TEST(StreamInputTest, BufSeekBegOutShouldFail)
{
    std::stringstream   stream{"12\r\nThis is sime test\n\r\n"
                               "12\r\nOne more line XXX\n\r\n"
                               "0\r\n"
                               "Should not be able to read this"
                              };
    StreamInput     streamInput(stream, Encoding::Chunked);

    char buffer[100] = {0};
    streamInput.read(buffer, 5);
    StreamInput::pos_type newPos = streamInput.rdbuf()->pubseekoff(3, std::ios_base::beg, std::ios_base::out);
    EXPECT_EQ(0, newPos);
}

TEST(StreamInputTest, BufSeekEndInShouldFail)
{
    std::stringstream   stream{"12\r\nThis is sime test\n\r\n"
                               "12\r\nOne more line XXX\n\r\n"
                               "0\r\n"
                               "Should not be able to read this"
                              };
    StreamInput     streamInput(stream, Encoding::Chunked);

    char buffer[100] = {0};
    streamInput.read(buffer, 5);
    StreamInput::pos_type newPos = streamInput.rdbuf()->pubseekoff(3, std::ios_base::end, std::ios_base::in);
    EXPECT_EQ(5, newPos);
}

TEST(StreamInputTest, BufSeekEndOutShouldFail)
{
    std::stringstream   stream{"12\r\nThis is sime test\n\r\n"
                               "12\r\nOne more line XXX\n\r\n"
                               "0\r\n"
                               "Should not be able to read this"
                              };
    StreamInput     streamInput(stream, Encoding::Chunked);

    char buffer[100] = {0};
    streamInput.read(buffer, 5);
    StreamInput::pos_type newPos = streamInput.rdbuf()->pubseekoff(3, std::ios_base::end, std::ios_base::out);
    EXPECT_EQ(0, newPos);
}

TEST(StreamInputTest, BufSeekCurOutShouldFail)
{
    std::stringstream   stream{"12\r\nThis is sime test\n\r\n"
                               "12\r\nOne more line XXX\n\r\n"
                               "0\r\n"
                               "Should not be able to read this"
                              };
    StreamInput     streamInput(stream, Encoding::Chunked);

    char buffer[100] = {0};
    streamInput.read(buffer, 5);
    StreamInput::pos_type newPos = streamInput.rdbuf()->pubseekoff(3, std::ios_base::cur, std::ios_base::out);
    EXPECT_EQ(0, newPos);
}

// Seek forward inside current chunk
TEST(StreamInputTest, BufSeekCurIn)
{
    std::stringstream   stream{"12\r\nThis is sime test\n\r\n"
                               "12\r\nOne more line XXX\n\r\n"
                               "0\r\n"
                               "Should not be able to read this"
                              };
    StreamInput     streamInput(stream, Encoding::Chunked);
    // Force an underflow.
    streamInput.peek();

    char buffer[100] = {0};
    streamInput.read(buffer, 5);
    StreamInput::pos_type newPos = streamInput.rdbuf()->pubseekoff(3, std::ios_base::cur, std::ios_base::in);
    EXPECT_EQ(8, newPos);
}

// Seek forward to next chunk
TEST(StreamInputTest, BufSeekCurInNextChunk)
{
    std::stringstream   stream{"12\r\nThis is sime test\n\r\n"
                               "12\r\nOne more line XXX\n\r\n"
                               "0\r\n"
                               "Should not be able to read this"
                              };
    StreamInput     streamInput(stream, Encoding::Chunked);

    char buffer[100] = {0};
    streamInput.read(buffer, 5);
    StreamInput::pos_type newPos = streamInput.rdbuf()->pubseekoff(18, std::ios_base::cur, std::ios_base::in);
    EXPECT_EQ(23, newPos);
    EXPECT_EQ('o', streamInput.peek());
}

TEST(StreamInputTest, BufSeekCurInPastEnd)
{
    std::stringstream   stream{"12\r\nThis is sime test\n\r\n"
                               "12\r\nOne more line XXX\n\r\n"
                               "0\r\n"
                               "Should not be able to read this"
                              };
    StreamInput     streamInput(stream, Encoding::Chunked);

    char buffer[100] = {0};
    streamInput.read(buffer, 5);
    StreamInput::pos_type newPos = streamInput.rdbuf()->pubseekoff(36, std::ios_base::cur, std::ios_base::in);
    EXPECT_EQ(36, newPos);
}

TEST(StreamInputTest, BufSeekAbsoluteOutShouldFail)
{
    std::stringstream   stream{"12\r\nThis is sime test\n\r\n"
                               "12\r\nOne more line XXX\n\r\n"
                               "0\r\n"
                               "Should not be able to read this"
                              };
    StreamInput     streamInput(stream, Encoding::Chunked);

    char buffer[100] = {0};
    streamInput.read(buffer, 5);
    StreamInput::pos_type newPos = streamInput.rdbuf()->pubseekpos(36, std::ios_base::out);
    EXPECT_EQ(0, newPos);
}

TEST(StreamInputTest, BufSeekAbsoluteIn)
{
    std::stringstream   stream{"12\r\nThis is sime test\n\r\n"
                               "12\r\nOne more line XXX\n\r\n"
                               "0\r\n"
                               "Should not be able to read this"
                              };
    StreamInput     streamInput(stream, Encoding::Chunked);

    char buffer[100] = {0};
    streamInput.read(buffer, 5);
    StreamInput::pos_type newPos = streamInput.rdbuf()->pubseekpos(12, std::ios_base::in);
    EXPECT_EQ(12, newPos);
    EXPECT_EQ(' ', streamInput.peek());
}

TEST(StreamInputTest, BufSeekAbsoluteInBackFromCurrentFail)
{
    std::stringstream   stream{"12\r\nThis is sime test\n\r\n"
                               "12\r\nOne more line XXX\n\r\n"
                               "0\r\n"
                               "Should not be able to read this"
                              };
    StreamInput     streamInput(stream, Encoding::Chunked);

    char buffer[100] = {0};
    streamInput.read(buffer, 5);
    StreamInput::pos_type newPos = streamInput.rdbuf()->pubseekpos(3, std::ios_base::in);
    EXPECT_EQ(5, newPos);
}

TEST(StreamInputTest, ReadingUptoEndShouldEnterWhile)
{
    std::stringstream   stream("1234567890MoreToIgnore");
    StreamInput         streamInput(stream, 10);

    bool readDone = false;
    char buffer[1000];
    while (streamInput.read(buffer, 10)) {
        auto size = streamInput.gcount();
        EXPECT_EQ(10, size);
        readDone = true;
    }
    EXPECT_TRUE(readDone);
}

TEST(StreamInputTest, ReadingPastEndShoulNotEnterWhile)
{
    std::stringstream   stream("1234567890MoreToIgnore");
    StreamInput         streamInput(stream, 10);

    bool readDone = false;
    char buffer[1000];
    while (streamInput.read(buffer, 100)) {
        readDone = true;
    }
    EXPECT_FALSE(readDone);
    EXPECT_EQ(10, streamInput.gcount());
}

TEST(StreamInputTest, PreloadStreamIntoBuffer)
{
    std::stringstream   stream("1234567890MoreToIgnore");
    StreamInput         streamInput(stream, 10);

    std::string_view    view = streamInput.preloadStreamIntoBuffer(true);
    EXPECT_EQ("1234567890", view);

    bool                ok = false;
    char                buffer[10];
    std::string_view    bufferView{buffer, buffer + 10};
    if (streamInput.read(buffer, 10)) {
        ok = true;
    }
    EXPECT_TRUE(ok);
    EXPECT_EQ(10, streamInput.gcount());
    EXPECT_EQ("1234567890", bufferView);
}

namespace
{
struct ChunkResult
{
    std::string     data;
    bool            bad;
};

// Read the first 5 bytes of a chunked stream, where the first chunk has the specified size.
ChunkResult readChunkWithSize(std::string const& size)
{
    std::stringstream   ss{size + "\r\nabcde\r\n0\r\n\r\n"};
    ChunkResult         result{"", false};
    StreamBufInput      buffer{ss, Encoding::Chunked, [&result](std::ios_base::iostate state){result.bad = result.bad || (state & std::ios_base::badbit);}};

    char                data[5];
    std::streamsize     count = buffer.sgetn(data, 5);
    if (count > 0) {
        result.data.assign(data, count);
    }
    return result;
}
}

TEST(StreamInputTest, ChunkSizeValid)
{
    // The last one is the largest size supported. All the available data is read.
    for (std::string const size: {"5", "0005", "FFFFFFFF", "ffffffff", "100000005", "FFFFFFFFFFFFFFF"})
    {
        SCOPED_TRACE("Size: >" + size + "<");
        ChunkResult     result = readChunkWithSize(size);
        EXPECT_EQ("abcde", result.data);
        EXPECT_FALSE(result.bad);
    }
}

TEST(StreamInputTest, ChunkSizeTooLarge)
{
    // These don't fit in a std::streamsize. They must not become negative or wrap around to a small value.
    for (std::string const size: {"8000000000000000", "FFFFFFFFFFFFFFFF", "10000000000000005", "100000000000000000000000000000005"})
    {
        SCOPED_TRACE("Size: >" + size + "<");
        ChunkResult     result = readChunkWithSize(size);
        EXPECT_EQ("", result.data);
        EXPECT_TRUE(result.bad);
    }
}

TEST(StreamInputTest, ChunkSizeEmpty)
{
    ChunkResult     result = readChunkWithSize("");
    EXPECT_EQ("", result.data);
    EXPECT_TRUE(result.bad);
}

TEST(StreamInputTest, ChunkSizeMissing)
{
    // The stream ends before there is a chunk size.
    std::stringstream   ss;
    bool                bad = false;
    StreamBufInput      buffer{ss, Encoding::Chunked, [&bad](std::ios_base::iostate state){bad = bad || (state & std::ios_base::badbit);}};

    char                data[5];
    EXPECT_EQ(0, buffer.sgetn(data, 5));
    EXPECT_TRUE(bad);
}

TEST(StreamInputTest, Read0xFF)
{
    // All byte values. Starting with 0xFF so that it is the first character in the buffer.
    std::string         data;
    for (int loop = 0; loop < 256; ++loop) {
        data += static_cast<char>(255 - loop);
    }

    std::stringstream   lengthStream{data};
    StreamInput         lengthInput(lengthStream, data.size());
    EXPECT_EQ(data, std::string(std::istreambuf_iterator<char>{lengthInput}, std::istreambuf_iterator<char>{}));

    std::stringstream   chunkStream{"100\r\n" + data + "\r\n0\r\n"};
    StreamInput         chunkInput(chunkStream, Encoding::Chunked);
    EXPECT_EQ(data, std::string(std::istreambuf_iterator<char>{chunkInput}, std::istreambuf_iterator<char>{}));
}
