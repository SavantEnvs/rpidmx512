#pragma once
// Brings up the Art-Net 4 node the way linux_artnet/src/main.cpp does (DMX monitor output + RDM
// responder), minus the pieces that need real hardware or sockets (Network, display, showfile).
#include "scratch.h"
#include "displayudf.h"
#include "artnetrdmresponder.h"
#include "json/dmxnodenode.h"
#include "dmxmonitor.h"
#include "json/dmxmonitorparams.h"
#include "rdmpersonality.h"
#include "configstore.h"
#include "firmware/firmwareversion.h"
#include "software_version.h"

namespace mayhem {
struct Node {
    DisplayUdf display;
    FirmwareVersion firmware_version{kSoftwareVersion, __DATE__, __TIME__};
    ConfigStore config_store;
    DmxMonitor monitor;
    RdmPersonality personality{"Real-time DMX Monitor", &monitor};
    RdmPersonality* personalities[1] = {&personality};
    ArtNetRdmResponder rdm_responder{personalities, 1};
    DmxNodeNode dmx_node_node;

    Node() {
        json::DmxMonitorParams monitor_params;
        monitor_params.Load();
        monitor_params.Set();
        dmx_node_node.SetOutput(&monitor);
        dmx_node_node.SetRdmResponder(&rdm_responder, true);
        dmx_node_node.SetRdm(0, true);
        dmx_node_node.Start();
    }
};

} // namespace mayhem
