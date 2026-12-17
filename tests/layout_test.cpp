// Checks alsa_seq_lite.h against the real ALSA headers (needs libasound2-dev; not part of the plugin build).
//   g++ -std=c++17 -Iplugins/MIDIsidechain/src plugins/MIDIsidechain/tests/layout_test.cpp -o /tmp/layout_test && /tmp/layout_test
#include <alsa/asoundlib.h>
#include <cstddef>
#include <cstdio>
#include "../src/alsa_seq_lite.h"
using alsalite::Event;
static_assert(sizeof(Event) == sizeof(snd_seq_event_t), "size");
static_assert(offsetof(Event, type)   == offsetof(snd_seq_event_t, type), "type");
static_assert(offsetof(Event, queue)  == offsetof(snd_seq_event_t, queue), "queue");
static_assert(offsetof(Event, source) == offsetof(snd_seq_event_t, source), "source");
static_assert(offsetof(Event, dest)   == offsetof(snd_seq_event_t, dest), "dest");
static_assert(offsetof(Event, data)   == offsetof(snd_seq_event_t, data), "data");
static_assert((int)alsalite::kEventController == (int)SND_SEQ_EVENT_CONTROLLER, "controller");
static_assert(alsalite::kQueueDirect == SND_SEQ_QUEUE_DIRECT, "direct");
static_assert(alsalite::kAddrSubscribers == SND_SEQ_ADDRESS_SUBSCRIBERS, "subs");
static_assert(alsalite::kAddrUnknown == SND_SEQ_ADDRESS_UNKNOWN, "unknown");
static_assert(alsalite::kOpenOutput == SND_SEQ_OPEN_OUTPUT, "open output");
static_assert(alsalite::kCapRead == SND_SEQ_PORT_CAP_READ && alsalite::kCapSubsRead == SND_SEQ_PORT_CAP_SUBS_READ, "caps");
static_assert(alsalite::kTypeMidiGen == SND_SEQ_PORT_TYPE_MIDI_GENERIC && alsalite::kTypeApp == SND_SEQ_PORT_TYPE_APPLICATION
              && alsalite::kTypeSoftware == SND_SEQ_PORT_TYPE_SOFTWARE, "types");
int main()
{
    // the controller fields, filled like snd_seq_ev_set_controller would
    snd_seq_event_t a; snd_seq_ev_clear(&a); snd_seq_ev_set_controller(&a, 4, 20, 99);
    snd_seq_ev_set_source(&a, 3); snd_seq_ev_set_subs(&a); snd_seq_ev_set_direct(&a);
    Event b; std::memset(&b, 0, sizeof b);
    b.type = alsalite::kEventController; b.data.control.channel = 4; b.data.control.param = 20; b.data.control.value = 99;
    b.source.port = 3; b.dest.client = alsalite::kAddrSubscribers; b.dest.port = alsalite::kAddrUnknown; b.queue = alsalite::kQueueDirect;
    const bool same = std::memcmp(&a, &b, sizeof b) == 0;
    std::printf("%s: alsa_seq_lite event matches snd_seq_ev_set_controller byte for byte\n", same ? "PASSED" : "FAILED");
    return same ? 0 : 1;
}
