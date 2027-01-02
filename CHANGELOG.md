# Changelog

All notable changes to this project will be documented in this file.

This component is part of [ThorsAnvil](https://github.com/Loki-Astari/ThorsAnvil). See the [parent changelog](https://github.com/Loki-Astari/ThorsAnvil/blob/master/CHANGELOG.md) for full release history.

The format is based on [Keep a Changelog](https://keepachangelog.com/).

## [12.0.0]

### Breaking Changes
- Renamed `Nisse::Server::NisseServer` to `Nisse::Server::Server` (header `NisseServer/NisseServer.h` is now `NisseServer/Server.h`)
- Removed `ClientResponse`, `ClientStream` and the old `ClientRequest` class (use `ClientHTTP`)
- Removed `HeaderResponse` and `HeaderPassThrough`: `Response::addHeaders()` replaced by `Response::addHeader(name, value)`

### Added
- `IOServer::listen(StdIOInfo)`: each line of `std::cin` is handled as a separate concurrent request, with replies written to `std::cout`
- `ClientHTTP`: HTTP client with persistent connections
  - `get()`, `put()` and `post()` serialize the request and de-serialize the response
  - `get_async()`, `put_async()` and `post_async()` pass the response to a callback
  - Automatically reconnects if the server closes the connection
  - Movable
- `Nisse::HTTP::Server`: simple HTTP server with a built-in control port
- `ContextThreadNotify`: notifies client code when a coroutine is suspended and resumed, as it may be resumed on a different thread
- `ServerRunner`: standard way to run a server in unit tests
- `URL` can be written to a stream as the request path

### Changed
- `Response::setStatus()` and `Response::addHeader()` can be chained
- `Response::setStatus()` can be called at any point before the body is started (previously it had to be before the first header)
- If the body of a request is invalid, `Request::body()` is marked as bad
- Access to header fields is case insensitive
- The server sends `connection: close` when it is about to close the connection
- Logging macros updated to the RFC-5424 naming convention

### Fixed
- The length of the HTTP request line is limited to 8K (the same as a header line)
- The response to an invalid request line includes the HTTP version
- Errors are no longer sent as `200 OK` when the connection is about to be closed
- If the body of a request is invalid the client gets a 400 response (previously the response had no status line or headers)
- The connection is closed after invalid trailers, so that what follows is not read as another request
- A body containing the byte 0xFF is no longer cut short, which could also cause the rest of it to be read as another request
- A request with headers that are too long gets a 400 response (previously the connection was closed without one)
- A long query string no longer takes seconds to parse
- Query parameters without an `=` have an empty value (previously they were ignored or became part of the next name)
- A server that runs out of file descriptors starts accepting connections again when some are released
- A coroutine that blocks several times in a row on a shared socket (`AsyncSharedSocket`) is now always resumed
- Multiple requests already buffered on the same connection are all processed
- Any part of the request body not read by the handler is discarded, so it does not corrupt the next request
- Fixed handling of the end of chunked streams
- Coroutines are cleanly terminated when their socket is closed or the server shuts down
- `addTimer()` supports timers longer than 35 minutes and correctly handles timers longer than a second

## [11.1.0] - 2026-07-06

### Changed
- Improved event handler logging

## [11.0.0] - 2026-06-24

### Changed
- Ensure URL paths have leading slash
- Support viewing buffer content or forcing download
- Changed behavior of `preloadStreamIntoBuffer()`
- Improved stream handling
- Fixed `getContentSize()`

### Fixed
- Removed bad check on stream state

## [9.2.0] - 2026-04-10

### Security
- Limited header size to prevent header-based attacks
- Used `std::atomic` for values accessed by multiple threads

## [0.05.001] - 2026-03-22

### Changed
- Updated build tools
- Updated logging to be consistent
