// Functional oracle: known Art-Net packets in -> known replies out, through the real node code.
// Prints "TEST-PASS <name>" / "TEST-FAIL <name>" lines that mayhem/test.sh counts.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <unistd.h>

#include "artnet.h"
#include "mock_udp.h"
#include "node_setup.h"
#include "timing.h"

static mayhem::Node* s_node;
static int s_fail = 0;

static void Report(const char* name, bool ok) {
    printf("%s %s\n", ok ? "TEST-PASS" : "TEST-FAIL", name);
    if (!ok) s_fail++;
}

static void Deliver(const std::vector<uint8_t>& packet) {
    auto cb = mock::Callback(artnet::kUdpPort);
    std::vector<uint8_t> copy(packet);
    cb(copy.data(), static_cast<uint32_t>(copy.size()), mayhem::kPeerIp, artnet::kUdpPort);
}

// ArtPollReply is queued and sent from Run() after a random delay of up to 1 s.
static const artnet::ArtPollReply* WaitForPollReply(int max_ms) {
    for (int i = 0; i < max_ms; i += 10) {
        s_node->dmx_node_node.Run();
        for (auto& p : mock::Sent()) {
            if (p.size() == sizeof(artnet::ArtPollReply) && memcmp(p.data(), artnet::kNodeId, 8) == 0 && p[8] == 0x00 && p[9] == 0x21) {
                return reinterpret_cast<const artnet::ArtPollReply*>(p.data());
            }
        }
        usleep(10 * 1000);
    }
    return nullptr;
}

static void Pump(int ms) {
    for (int i = 0; i < ms; i += 10) {
        s_node->dmx_node_node.Run();
        usleep(10 * 1000);
    }
}

static std::vector<uint8_t> ArtPoll(bool valid_id = true) {
    std::vector<uint8_t> p = {'A', 'r', 't', '-', 'N', 'e', 't', 0, 0x00, 0x20, 0, 14, 0x00, 0x00};
    if (!valid_id) p[6] = 'x';
    return p;
}

int main() {
    mayhem::EnterScratchDir();
    mock::g_record = true;
    static mayhem::Node node;
    s_node = &node;

    // 1. ArtPoll -> ArtPollReply with the Art-Net UDP port 0x1936 and our node's identity.
    Deliver(ArtPoll());
    auto reply = WaitForPollReply(3000);
    Report("artpoll-gets-artpollreply", reply != nullptr);
    if (reply != nullptr) {
        Report("artpollreply-port-0x1936", reply->port == 0x1936);
        Report("artpollreply-reports-power-on-ok", memcmp(reply->node_report, "#0001", 5) == 0);
    } else {
        Report("artpollreply-port-0x1936", false);
        Report("artpollreply-reports-power-on-ok", false);
    }

    // 2. ArtAddress programs the long name; the next ArtPollReply must carry it.
    mock::Sent().clear();
    artnet::ArtAddress address;
    memset(&address, 0, sizeof(address));
    memcpy(address.id, artnet::kNodeId, 8);
    address.op_code = static_cast<uint16_t>(artnet::OpCodes::kOpAddress);
    address.prot_ver_lo = artnet::kProtocolRevision;
    address.net_switch = 0x7f;
    address.sub_switch = 0x7f;
    address.acn_priority = 0xff;
    strcpy(reinterpret_cast<char*>(address.long_name), "mayhem-oracle-node");
    Deliver(std::vector<uint8_t>(reinterpret_cast<uint8_t*>(&address), reinterpret_cast<uint8_t*>(&address) + sizeof(address)));
    mock::Sent().clear();
    Deliver(ArtPoll());
    reply = WaitForPollReply(3000);
    Report("artaddress-sets-long-name", reply != nullptr && strcmp(reinterpret_cast<const char*>(reply->long_name), "mayhem-oracle-node") == 0);

    // 3. An ArtPoll with a bad packet id must be ignored: no reply at all.
    Pump(2500); // let the replies of the previous polls (one per port) go out first
    mock::Sent().clear();
    Deliver(ArtPoll(false));
    Report("bad-id-gets-no-reply", WaitForPollReply(1500) == nullptr);

    printf("DONE\n");
    return s_fail == 0 ? 0 : 1;
}
