// Plays the fuzz bytes as an OLA show file (ShowFileFormat::Run -> GetNextLine/ParseLine/ParseDmxData),
// the way linux_artnet's main loop does: the bytes become show01.txt, ShowFile opens it as player show
// 1 and Run() is called until the file has ended. The show is sent to the Art-Net node that
// node_setup.h brings up. The clock is mocked (mock_udp.cpp) so the delays a show file asks for elapse.
// Set-up follows linux_artnet/src/main.cpp (ShowFile created after the node).
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "mock_udp.h"
#include "node_setup.h"
#include "showfile.h"

static ShowFile* s_showfile;

extern "C" int LLVMFuzzerInitialize(int*, char***) {
    mayhem::EnterScratchDir();
    static mayhem::Node node;
    static ShowFile showfile;
    s_showfile = &showfile;
    mock::g_millis_step = 1000;
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    // A show file is a text file the player reads line by line; ShowFile::Run only parses one line per call.
    if (size == 0 || size > 8192) return -1;
    FILE* f = fopen("show01.txt", "w");
    if (f == nullptr) abort();
    fwrite(data, 1, size, f);
    fclose(f);

    s_showfile->SetStatus(showfile::Status::kIdle); // Idle is the state SetPlayerShowFileCurrent needs
    s_showfile->SetPlayerShowFileCurrent(1);
    s_showfile->Play();
    // One line per Run() and one extra call for each delay line: bounded by the size of the file.
    for (size_t i = 0; i < size + 2 && s_showfile->GetStatus() == showfile::Status::kPlaying; i++) {
        s_showfile->Run();
    }
    s_showfile->Stop();
    return 0;
}
