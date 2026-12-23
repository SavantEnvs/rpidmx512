#pragma once
#include <cstdint>
#include <vector>

#include "network_udp.h"

namespace mock {
// The receive callback a node registered for a UDP port with network::udp::Begin (or nullptr).
network::udp::UdpCallbackFunctionPtr Callback(uint16_t port);
// When true, every network::udp::Send is copied into Sent() (only the functional test turns this on).
extern bool g_record;
// When non-zero, timing::Millis() returns a counter that advances by this much on every call.
extern uint32_t g_millis_step;
std::vector<std::vector<uint8_t>>& Sent();
} // namespace mock
