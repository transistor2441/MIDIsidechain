// alsa_seq_lite.h - the few ALSA sequencer calls MIDIsidechain needs, loaded at run time.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 transistor2441
//
// Why: the MPC host discards MIDI that a plugin sends through the VST interface. A plugin can still
// publish its own ALSA sequencer port; the MPC lists that port as a MIDI input, like a USB keyboard.
// The SDK's validator only allows libc/libm/libpthread/libdl/librt as link dependencies, so libasound
// is not linked: it is opened with dlopen() (the MPC ships /usr/lib/libasound.so.2) and the five
// functions used are looked up with dlsym(). If any of that fails the plugin still loads and runs; it
// just has no port (MIDIsidechain shows "No port" on its PORT field).
//
// The snd_seq_event_t layout below is the one in <alsa/seq_event.h> (28 bytes on 32- and 64-bit ARM).
// tests/layout_test.cpp checks it against the real header with static_assert.
// The snd_seq_ev_set_* helpers are macros/inline functions in ALSA, not exported symbols, so the
// three we need are written out here.

#pragma once

#include <cstdint>
#include <cstring>
#include <dlfcn.h>

namespace alsalite {

struct Addr { unsigned char client, port; };

struct Event
{
    unsigned char type;      // SND_SEQ_EVENT_CONTROLLER = 10
    unsigned char flags;     // 0 = fixed length, tick time stamp, absolute
    unsigned char tag;
    unsigned char queue;     // 253 = SND_SEQ_QUEUE_DIRECT
    uint32_t      time[2];   // snd_seq_timestamp_t (union of tick / real time)
    Addr          source;
    Addr          dest;
    union
    {
        struct { unsigned char channel, unused[3]; uint32_t param; int32_t value; } control;  // snd_seq_ev_ctrl_t
        unsigned char raw8[12];
    } data;
};
static_assert(sizeof(Event) == 28, "snd_seq_event_t is 28 bytes");

enum : int
{
    kOpenOutput        = 1,        // SND_SEQ_OPEN_OUTPUT
    kEventController   = 10,       // SND_SEQ_EVENT_CONTROLLER
    kQueueDirect       = 253,      // SND_SEQ_QUEUE_DIRECT
    kAddrSubscribers   = 254,      // SND_SEQ_ADDRESS_SUBSCRIBERS
    kAddrUnknown       = 253,      // SND_SEQ_ADDRESS_UNKNOWN
};
constexpr unsigned kCapRead       = 1u << 0;    // SND_SEQ_PORT_CAP_READ
constexpr unsigned kCapSubsRead   = 1u << 5;    // SND_SEQ_PORT_CAP_SUBS_READ
constexpr unsigned kTypeMidiGen   = 1u << 1;    // SND_SEQ_PORT_TYPE_MIDI_GENERIC
constexpr unsigned kTypeSoftware  = 1u << 17;   // SND_SEQ_PORT_TYPE_SOFTWARE
constexpr unsigned kTypeApp       = 1u << 20;   // SND_SEQ_PORT_TYPE_APPLICATION

// One output port. Not thread-safe: open/close/send from one thread (MIDIsidechain's worker).
class OutPort
{
public:
    ~OutPort() { close(); }

    // Returns true when the port exists. clientName is what the MPC shows in its MIDI input list.
    bool open(const char* clientName, const char* portName)
    {
        close();
        lib_ = dlopen("libasound.so.2", RTLD_NOW | RTLD_LOCAL);
        if (!lib_) lib_ = dlopen("libasound.so", RTLD_NOW | RTLD_LOCAL);
        if (!lib_) return false;
        open_      = reinterpret_cast<int (*)(void**, const char*, int, int)>(dlsym(lib_, "snd_seq_open"));
        close_     = reinterpret_cast<int (*)(void*)>(dlsym(lib_, "snd_seq_close"));
        nonblock_  = reinterpret_cast<int (*)(void*, int)>(dlsym(lib_, "snd_seq_nonblock"));
        setName_   = reinterpret_cast<int (*)(void*, const char*)>(dlsym(lib_, "snd_seq_set_client_name"));
        clientId_  = reinterpret_cast<int (*)(void*)>(dlsym(lib_, "snd_seq_client_id"));
        mkPort_    = reinterpret_cast<int (*)(void*, const char*, unsigned, unsigned)>(dlsym(lib_, "snd_seq_create_simple_port"));
        output_    = reinterpret_cast<int (*)(void*, Event*)>(dlsym(lib_, "snd_seq_event_output_direct"));
        if (!open_ || !close_ || !mkPort_ || !output_) { unload(); return false; }

        if (open_(&seq_, "default", kOpenOutput, 0) < 0) { seq_ = nullptr; unload(); return false; }
        if (nonblock_) nonblock_(seq_, 1);           // never let a full kernel buffer block the worker
        if (setName_) setName_(seq_, clientName);
        port_ = mkPort_(seq_, portName, kCapRead | kCapSubsRead, kTypeMidiGen | kTypeSoftware | kTypeApp);
        if (port_ < 0) { close(); return false; }
        client_ = clientId_ ? clientId_(seq_) : -1;
        return true;
    }

    void close()
    {
        if (seq_ && close_) close_(seq_);
        seq_ = nullptr; port_ = -1; client_ = -1;
        unload();
    }

    bool isOpen() const { return seq_ != nullptr && port_ >= 0; }
    int  client() const { return client_; }
    int  port()   const { return port_; }

    // Sends a Control Change now to every subscriber of the port. channel 0..15, cc 0..127, value 0..127.
    bool sendCC(int channel, int cc, int value)
    {
        if (!isOpen()) return false;
        Event ev;
        std::memset(&ev, 0, sizeof ev);                       // snd_seq_ev_clear
        ev.type = kEventController;                           // snd_seq_ev_set_controller
        ev.data.control.channel = (unsigned char)(channel & 15);
        ev.data.control.param   = (uint32_t)(cc & 127);
        ev.data.control.value   = value < 0 ? 0 : (value > 127 ? 127 : value);
        ev.source.port = (unsigned char)port_;                // snd_seq_ev_set_source
        ev.dest.client = kAddrSubscribers;                    // snd_seq_ev_set_subs
        ev.dest.port   = kAddrUnknown;
        ev.queue       = kQueueDirect;                        // snd_seq_ev_set_direct
        return output_(seq_, &ev) >= 0;
    }

private:
    void unload()
    {
        if (lib_) dlclose(lib_);
        lib_ = nullptr;
    }

    void* lib_ = nullptr;
    void* seq_ = nullptr;
    int   port_ = -1, client_ = -1;
    int (*open_)(void**, const char*, int, int) = nullptr;
    int (*close_)(void*) = nullptr;
    int (*nonblock_)(void*, int) = nullptr;
    int (*setName_)(void*, const char*) = nullptr;
    int (*clientId_)(void*) = nullptr;
    int (*mkPort_)(void*, const char*, unsigned, unsigned) = nullptr;
    int (*output_)(void*, Event*) = nullptr;
};

} // namespace alsalite
