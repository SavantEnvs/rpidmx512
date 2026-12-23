// Delivers the fuzz bytes to DdpDisplay::Input (DDP header, push/query/write handling) through the
// callback the display registers with network::udp::Begin (mock_udp.cpp) on the DDP port 4048.
// Set-up follows linux_ddp/src/main.cpp (256 pixels, 3 channels each, 2 active ports).
#include <cstdint>
#include <cstdlib>
#include <cstring>

// DdpDisplay::Input hands the packet to HandleData()/HandleQuery() through the private member
// receive_buffer_, which upstream's refactor (0e7f2a5a9) stopped assigning, so those handlers read a null
// pointer on every valid packet and no input ever gets past the header check. The harness restores the
// intended contract (receive_buffer_ = the received datagram) through this access override; the bytes
// delivered are still exactly the fuzz input.
#include <string>
#include <vector>
#include <algorithm>
#include <array>
#include <cstdio>
#define private public
#include "dmxnode_nodetype.h"
#include "ddpdisplay.h"
#undef private
#include "displayudf.h"
#include "ddp.h"
#include "dmxmonitor.h"
#include "json/dmxmonitorparams.h"
#include "configstore.h"
#include "firmware/firmwareversion.h"
#include "software_version.h"
#include "mock_udp.h"
#include "scratch.h"

static network::udp::UdpCallbackFunctionPtr s_callback;
static DdpDisplay* s_display;

extern "C" int LLVMFuzzerInitialize(int*, char***) {
    mayhem::EnterDir();
    mayhem::WriteFile("monitor.json", "{\"dmx_start_address\":1,\"dmx_max_channels\":32,\"format\":\"hex\"}");
    static DisplayUdf display;
    static ConfigStore config_store;
    static FirmwareVersion fw(kSoftwareVersion, __DATE__, __TIME__);
    static DdpDisplay ddp_display;
    s_display = &ddp_display;
    ddp_display.SetCount(256, 3, 2);
    static DmxMonitor monitor;
    json::DmxMonitorParams monitor_params;
    monitor_params.Load();
    monitor_params.Set();
    ddp_display.SetOutput(&monitor);
    ddp_display.Start();
    s_callback = mock::Callback(ddp::kUdpPort);
    if (s_callback == nullptr) abort();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    // 1500 = Ethernet MTU, the largest datagram the network layer hands over; the buffer is writable.
    static uint8_t buffer[1500];
    if (size > sizeof(buffer)) return -1;
    memcpy(buffer, data, size);
    s_display->receive_buffer_ = buffer;
    s_callback(buffer, static_cast<uint32_t>(size), mayhem::kPeerIp, ddp::kUdpPort);
    return 0;
}
