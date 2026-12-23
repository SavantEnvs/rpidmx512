// Feeds the fuzz bytes to the JSON settings parsers (json::ParseJsonWithTable behind every *Params::Store),
// the function JsonParamsBase::Load hands the content of a settings file to, and which RemoteConfig/HTTP
// POST hands a received JSON document to: Art-Net, E1.31, DMX node, DMX monitor and RDM device params.
// The settings files are limited to json::kMaxBufferSize bytes (JsonParamsBase::Load reads at most that).
// Store() only parses and writes the ConfigStore image, which every call overwrites for the keys it sets.
#include <cstdint>
#include <cstdlib>
#include <string_view>

#include "json/artnetparams.h"
#include "json/e131params.h"
#include "json/dmxnodeparams.h"
#include "json/dmxmonitorparams.h"
#include "json/rdmdeviceparams.h"
#include "json/json_params_base.h"
#include "node_setup.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) {
    mayhem::EnterScratchDir();
    static ConfigStore config_store;
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    if (size == 0 || size > json::kMaxBufferSize) return -1; // JsonParamsBase::Load: size > 0, at most one buffer
    const std::string_view input(reinterpret_cast<const char*>(data), size);
    json::ArtNetParams().Store(input);
    json::E131Params().Store(input);
    json::DmxNodeParams().Store(input);
    json::DmxMonitorParams().Store(input);
    json::RdmDeviceParams().Store(input);
    return 0;
}
