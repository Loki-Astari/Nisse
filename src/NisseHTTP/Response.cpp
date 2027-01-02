#include "Response.h"
#include <sstream>
#include "ThorsLogging/ThorsLogging.h"
#include <algorithm>
#include <limits>
#include <stdexcept>


using namespace ThorsAnvil::Nisse::HTTP;

NISSE_HEADER_ONLY_INCLUDE
Response::Response(std::ostream& stream, Version version, int responseCode)
    : version{version}
    , statusCode{StandardStatusCodeMap::getStandardStatusCodeMap()[responseCode]}
    , baseStream{stream}
    , checkPoint(std::chrono::high_resolution_clock::now())
{}

NISSE_HEADER_ONLY_INCLUDE
Response::~Response()
{
    if (!bodyStarted())
    {
        ThorsLogTrack("ThorsAnvil::Nisse::HTTP::Response", "~Response", "Setting content length to zero and flushing");
        sendHeaders("content-length: 0\r\n");
    }
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - checkPoint;
    ThorsLogInfo("ThorsAnvil::Nisse::HTTP::Response", "~Response", "Response Time: ", std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count(), "ms");
}

NISSE_HEADER_ONLY_INCLUDE
void Response::sendHeaders(std::string_view bodyHeader)
{
    // If the stream has failed then the body of the request was invalid (i.e. a bad chunk size).
    // We can't read any more requests, but should still tell the client.
    if (baseStream.fail() && statusCode.code < 400) {
        statusCode = StandardStatusCodeMap::getStandardStatusCodeMap()[400];
    }

    ThorsLogTrack("ThorsAnvil::Nisse::HTTP::Response", "sendHeaders", "Sending header: ", version, " ", statusCode);
    std::ostringstream  output;
    output << version << " " << statusCode << "\r\n" << headers << bodyHeader << "\r\n";
    std::string const   message = output.str();

    // Use the buffer directly (the same as StreamBufOutput).
    // baseStream will not write anything if reading the request failed.
    bool    sent = false;
    try
    {
        std::streambuf*     buffer = baseStream.rdbuf();
        std::streamsize     size   = message.size();
        // TODO:  Do I really want to force a flush here.
        //        Could be more efficient to add body first before flushing.
        //        But, I think the StreamOutput depends on it.
        sent = buffer->sputn(message.data(), size) == size && buffer->pubsync() != -1;
    }
    catch (std::exception const& e)
    {
        // Only catch normal errors. When a co-routine is being terminated that exception must escape.
        ThorsLogInfo("ThorsAnvil::Nisse::HTTP::Response", "sendHeaders", "Failed to send: ", e.what());
    }
    if (!sent) {
        baseStream.setstate(std::ios_base::badbit);
    }
}

struct IgnoreLine
{
    friend std::istream& operator>>(std::istream& stream, IgnoreLine const&)
    {
        return stream.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
};

NISSE_HEADER_ONLY_INCLUDE
void Response::read(std::istream& stream)
{
    int code;
    if (stream >> version >> code >> IgnoreLine{})
    {
        statusCode = StandardStatusCodeMap::getStandardStatusCodeMap()[code];
    }
}

NISSE_HEADER_ONLY_INCLUDE
Response& Response::setStatus(int newStatusCode)
{
    if (bodyStarted()) {
        ThorsLogAndThrowError(std::runtime_error, "ThorsAnvil::Nisse::HTTP::Response", "setStatus", "Status can not be set after the body has been started");
    }
    statusCode = StandardStatusCodeMap::getStandardStatusCodeMap()[newStatusCode];
    return *this;
}

NISSE_HEADER_ONLY_INCLUDE
Response& Response::addHeader(std::string_view head, std::string_view value)
{
    if (bodyStarted()) {
        ThorsLogAndThrowWarning(std::runtime_error, "ThorsAnvil::Nisse::HTTP::Response", "addHeaders", "Headers can not be sent after the body has been started");
    }

    using namespace std::string_view_literals;

    /*
     * Ignore content Length and transfer encoding.
     * These are set when you call body
     */
    if (std::ranges::equal(head, "content-length"sv, ichar_equals)) {
        return *this;
    }
    if (std::ranges::equal(head, "transfer-encoding"sv, ichar_equals)) {
        return *this;
    }
    headers.append(head).append(": ").append(value).append("\r\n");
    return *this;
}

NISSE_HEADER_ONLY_INCLUDE
std::ostream& Response::body(BodyEncoding bodyEncoding)
{
    ThorsLogTrack("ThorsAnvil::Nisse::HTTP::Response", "body", "adding body");
    std::ostringstream  bodyHeader;
    bodyHeader << bodyEncoding;
    sendHeaders(bodyHeader.str());

    stream.addBuffer(StreamBufOutput{baseStream, bodyEncoding});
    return stream;
}

NISSE_HEADER_ONLY_INCLUDE
void Response::error(int code, std::string_view errorMessage)
{
    setStatus(code).addHeader("Error", errorMessage);
}
