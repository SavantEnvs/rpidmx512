// Delivers the fuzz bytes to OscServer::Input (OSC message / path parsing, DMX blob handling) through the
// callback the server registers with network::udp::Begin (mock_udp.cpp) on its incoming port.
// Set-up follows linux_osc/src/main.cpp.
#include <cstdint>
#include <cstdlib>
#include <cstring>

#include "displayudf.h"
#include "handler.h"
#include "oscserver.h"
#include "osc.h"
#include "json/oscserverparams.h"
#include "dmxmonitor.h"
#include "json/dmxmonitorparams.h"
#include "configstore.h"
#include "firmware/firmwareversion.h"
#include "software_version.h"
#include "mock_udp.h"
#include "scratch.h"

static network::udp::UdpCallbackFunctionPtr s_callback;

extern "C" int LLVMFuzzerInitialize(int*, char***) {
    mayhem::EnterDir();
    mayhem::WriteFile("monitor.json", "{\"dmx_start_address\":1,\"dmx_max_channels\":32,\"format\":\"hex\"}");
    static DisplayUdf display;
    static ConfigStore config_store;
    static FirmwareVersion fw(kSoftwareVersion, __DATE__, __TIME__);
    static OscServer server;
    json::OscServerParams oscparms;
    oscparms.Load();
    oscparms.Set();
    static DmxMonitor monitor;
    json::DmxMonitorParams monitor_params;
    monitor_params.Load();
    monitor_params.Set();
    server.SetOscServerHandler(new Handler);
    server.SetOutput(&monitor);
    server.Start();
    s_callback = mock::Callback(osc::port::kDefaultIncoming);
    if (s_callback == nullptr) abort();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    // 1500 = Ethernet MTU, the largest datagram the network layer hands over; the buffer is writable
    // because OscSimpleMessage/osc::GetPath work in place.
    static uint8_t buffer[1500];
    if (size > sizeof(buffer)) return -1;
    memcpy(buffer, data, size);
    s_callback(buffer, static_cast<uint32_t>(size), mayhem::kPeerIp, osc::port::kDefaultIncoming);
    return 0;
}
