// Delivers the fuzz bytes to ArtNetNode::InputUdp (FUZZ_PORT 6454), or to the sACN E1.31 bridge the
// Art-Net 4 node embeds, E131Bridge::InputUdp (FUZZ_PORT 5568, see fuzz_e131.cpp). Both are reached
// through the callback the node registers with network::udp::Begin (mock_udp.cpp), the way
// network::Run() hands over a received datagram.
#include <cstdint>
#include <cstdlib>
#include <cstring>

#include "mock_udp.h"
#include "node_setup.h"

#ifndef FUZZ_PORT
#define FUZZ_PORT 6454
#endif

static network::udp::UdpCallbackFunctionPtr s_callback;

extern "C" int LLVMFuzzerInitialize(int*, char***) {
    mayhem::EnterScratchDir();
    static mayhem::Node node;
    s_callback = mock::Callback(FUZZ_PORT);
    if (s_callback == nullptr) abort();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    // 1500 = Ethernet MTU: the largest datagram the network layer hands to a node. The buffer is
    // writable because the nodes keep pointers into it while handling a packet.
    static uint8_t buffer[1500];
    if (size > sizeof(buffer)) return -1;
    memcpy(buffer, data, size);
    s_callback(buffer, static_cast<uint32_t>(size), mayhem::kPeerIp, 6454);
    return 0;
}
