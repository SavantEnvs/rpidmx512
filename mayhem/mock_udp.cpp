// Mock of the Linux UDP socket layer (lib-network/src/linux/network.cpp, namespace network::udp):
// instead of opening sockets it remembers the (port -> receive callback) each node registers, so a
// harness can deliver bytes to that callback exactly as network::Run() does after recv(), and it
// swallows what the node sends. Linked first, together with -Wl,--allow-multiple-definition, so these
// definitions replace the socket versions in libnetwork.a.
#include <cstdint>
#include <sys/time.h>

#include "mock_udp.h"
#include "network_tcp.h"

namespace mock {
static network::udp::UdpCallbackFunctionPtr s_callbacks[65536];
bool g_record = false;
uint32_t g_millis_step = 0;

network::udp::UdpCallbackFunctionPtr Callback(uint16_t port) { return s_callbacks[port]; }

std::vector<std::vector<uint8_t>>& Sent() {
    static std::vector<std::vector<uint8_t>> sent;
    return sent;
}
} // namespace mock

namespace network::udp {
int32_t Begin(uint16_t port, UdpCallbackFunctionPtr callback) {
    mock::s_callbacks[port] = callback;
    return static_cast<int32_t>(port);
}

int32_t End(uint16_t port) {
    mock::s_callbacks[port] = nullptr;
    return 0;
}

uint32_t Recv(const int32_t, const uint8_t**, uint32_t*, uint16_t*) { return 0; }

void Send(int32_t, const uint8_t* data, uint32_t size, uint32_t, uint16_t) {
    if (mock::g_record) {
        mock::Sent().emplace_back(data, data + size);
        return;
    }
    // Read every byte the node sends, so a reply built from out-of-bounds data is seen by ASan.
    volatile uint8_t sink = 0;
    for (uint32_t i = 0; i < size; i++) sink = sink ^ data[i];
}

void SendWithTimestamp(int32_t h, const uint8_t* d, uint32_t s, uint32_t ip, uint16_t p) { Send(h, d, s, ip, p); }
} // namespace network::udp


// TCP: the HTTP daemon harness (fuzz_http.cpp) calls HttpDeamonHandleRequest::HandleRequest directly,
// the way HttpDaemon::Data does after the TCP layer reassembled a segment; what the handler sends back
// is swallowed (every byte read, so a reply built from out-of-bounds data is seen by ASan).
namespace network::tcp {
int32_t Send(ConnHandle, const uint8_t* buffer, uint32_t length) {
    volatile uint8_t sink = 0;
    for (uint32_t i = 0; i < length; i++) sink = sink ^ buffer[i];
    return static_cast<int32_t>(length);
}

void Abort(ConnHandle) {}
} // namespace network::tcp

// The clock of lib-linux (timing::Millis). Normally the real one; fuzz_showfile sets g_millis_step so
// that the delay a show file asks for between two lines has always elapsed by the next Run() call.
namespace timing {
uint32_t Millis() {
    static uint32_t s_fake = 0;
    if (mock::g_millis_step != 0) {
        s_fake += mock::g_millis_step;
        return s_fake;
    }
    struct timeval tv;
    gettimeofday(&tv, nullptr);
    return static_cast<uint32_t>(tv.tv_sec * static_cast<time_t>(1000) + (tv.tv_usec / static_cast<suseconds_t>(1000)));
}
} // namespace timing
