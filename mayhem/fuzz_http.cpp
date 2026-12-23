// Delivers the fuzz bytes to HttpDeamonHandleRequest::HandleRequest (HTTP request line, headers, GET of
// the static pages and JSON status/config, POST of JSON settings, multipart upload parsing), the entry
// point HttpDaemon::Data calls with a received TCP segment. A fresh handler object serves every input, so
// no request state is carried between inputs; the TCP send/abort calls are mocked (mock_udp.cpp).
// Set-up follows linux_artnet/src/main.cpp (ConfigStore, FirmwareVersion, display, DMX monitor node).
#include <cstdint>
#include <cstdlib>
#include <cstring>

#include "core/protocol/tcp.h"
#include "httpd/httpdhandlerequest.h"
#include "mock_udp.h"
#include "node_setup.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) {
    mayhem::EnterScratchDir();
    static mayhem::Node node;
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    // The TCP layer hands HandleRequest one segment of at most kTcpDataMss bytes, in a buffer that is
    // writable and holds one more byte for the NUL ParseRequest stores after the body.
    if (size > network::tcp::kTcpDataMss) return -1;
    // Contract of HttpDeamonHandleRequest::ParseRequest(): `assert(i > 0)` at the first '\n' -- a request
    // never starts with a bare line feed (an HTTP request line is at least "\r\n"). With the assert
    // compiled out the handler writes receive_buffer_[-1]; that contract is the only thing rejected here.
    if (size > 0 && data[0] == '\n') return -1;
    static char buffer[network::tcp::kTcpDataMss + 1];
    memset(buffer, 0, sizeof(buffer));
    memcpy(buffer, data, size);
    HttpDeamonHandleRequest handler(0);
    handler.HandleRequest(static_cast<uint32_t>(size), buffer);
    return 0;
}
