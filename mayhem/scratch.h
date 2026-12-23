#pragma once
// Per-process scratch directory: ConfigStore keeps its flash image in ./spiflash.bin and the nodes read
// their *.json settings from the cwd, so every process starts in a fresh private directory.
#include <cstdio>
#include <cstdlib>
#include <string>
#include <unistd.h>

#include "core/netif.h"

namespace mayhem {
static inline void WriteFile(const char* name, const char* content) {
    FILE* f = fopen(name, "w");
    if (f == nullptr) abort();
    fputs(content, f);
    fclose(f);
}

static inline void EnterDir() {
    const char* tmp = getenv("TMPDIR");
    std::string dir = std::string(tmp != nullptr ? tmp : "/tmp") + "/rpidmx512-XXXXXX";
    if (mkdtemp(dir.data()) == nullptr || chdir(dir.c_str()) != 0) abort();

    // The harnesses do not construct the Network class (it opens the real interface): give the node
    // the address a configured one would have, 192.168.1.10/24 (little-endian in_addr values).
    auto& netif = netif::global::netif_default;
    netif.ip.addr = 0x0A01A8C0;
    netif.netmask.addr = 0x00FFFFFF;
    netif.broadcast_ip.addr = 0xFF01A8C0;
}

// A peer on the same subnet: 192.168.1.100.
inline constexpr uint32_t kPeerIp = 0x6401A8C0;

// Art-Net / sACN node: four output ports -- A, B on Art-Net universes 1, 2 and C, D on sACN
// universes 3, 4 (RDM on) -- so every packet handler is live.
inline void EnterScratchDir() {
    EnterDir();
    WriteFile("dmxnode.json",
              "{\"universe_port_a\":1,\"direction_port_a\":\"output\",\"universe_port_b\":2,\"direction_port_b\":\"output\","
              "\"universe_port_c\":3,\"direction_port_c\":\"output\",\"universe_port_d\":4,\"direction_port_d\":\"output\"}");
    WriteFile("artnet.json", "{\"enable_rdm\":true,\"rdm_enable_port_a\":true,\"protocol_port_c\":\"sacn\",\"protocol_port_d\":\"sacn\"}");
    WriteFile("monitor.json", "{\"dmx_start_address\":1,\"dmx_max_channels\":32,\"format\":\"hex\"}");
}
} // namespace mayhem
