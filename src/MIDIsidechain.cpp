// MIDIsidechain - a MIDI-triggered "sidechain" curve generator for MPC standalone, by transistor2441.
//
// SPDX-License-Identifier: MIT
//
// WHAT IT DOES
//   A trigger note (C-2 by default, on any channel or on one channel) starts a curve. While the curve
//   runs, the plugin sends a MIDI Control Change whose value follows it, on its own MIDI port
//   "MIDIsidechain". On the MPC that port appears as a MIDI input; map the CC with MIDI Learn to a
//   track volume (or any other parameter MIDI Learn can reach) and every kick ducks it.
//
// SIGNAL FLOW
//   track MIDI ──► note filter (In Ch, In Note) ──► envelope (Attack, Hold, release curve) ──► value
//   value = Rest + (Duck - Rest) × curve × Depth × velocity amount
//   value ──► audio thread pushes "CC changed" into a lock-free queue ──► worker thread ──► ALSA port
//   The CURVE and LEVEL pages draw the curve over one bar: 48 read-only parameters (G01..G48) hold the column
//   heights, worked out by the worker thread whenever a setting or the tempo changes; each column of the
//   picture is a film strip that follows one of them.
//   Optional: the curve as a 55 Hz tone on the plugin's audio output (Aud Out = Key Tone), to drive
//   the MPC's Mother Ducker if MIDI Learn cannot use the port.
//
// WHY A WORKER THREAD
//   The MPC host throws away MIDI that a plugin sends through the VST interface (SDK host contract).
//   The port is an ALSA sequencer client opened at run time (alsa_seq_lite.h). Writing to it is a system
//   call, which the SDK forbids in process(); so process() only fills a queue, and a worker thread that
//   wakes every 0.5 ms does the writing. Added delay: about 0.5 ms on top of the audio block.
//
// TIMING
//   The value is computed every 32 samples (0.7 ms) and sent only when its 7-bit value changes. The
//   trigger is sample-accurate inside the block; what reaches the MPC is one audio block late at most
//   (MIDI Learn applies it when it arrives). Shift the trigger notes a little earlier if needed.

#include "mpc_plugin.h"
#include "alsa_seq_lite.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <thread>

namespace {

// ---------------------------------------------------------------------------------------------
// Parameters. ORDER AND IDS ARE PERMANENT once projects exist: append new ones at the end.
// Built-in programs set only the first kNumProgramParams (the sound of the curve), never the
// MIDI routing and calibration that follow.
// ---------------------------------------------------------------------------------------------
enum ParamIndex
{
    kDepth = 0,     // 0..100 %   how far towards Duck Val the curve goes. Param 0: read only at a trigger.
    kCurve,         // choice     shape of the return from ducked to rest
    kTension,       // -100..100  bends the curve's time: < 0 returns sooner, > 0 stays ducked longer
    kAttack,        // ms         ramp from the current value to fully ducked
    kHold,          // ms         stays fully ducked before the return starts
    kLenMode,       // ms / Sync  how Length is given
    kLenMs,         // ms         total length (attack + hold + return), in ms
    kLenSync,       // division   total length, in note values at the MPC's tempo
    kVelSens,       // 0..100 %   0 = every hit full depth; 100 = depth follows velocity
    kTrigMode,      // One Shot (the length decides) / Held (ducked while the note is held)
    kNumProgramParams,
    kDuckVal = kNumProgramParams,   // "Min": 0..127  CC value when fully ducked (the low threshold)
    kRestVal,       // "Max": 0..127  CC value at rest (the high threshold)
    kInChannel,     // Omni / 1..16
    kInNote,        // 0..127  trigger note (0 = C-2)
    kLearn,         // On: the next note played becomes In Note
    kOutChannel,    // 1..16
    kOutCC,         // 0..119  CC number sent
    kTest,          // On: fires the curve once (also handy for MIDI Learn), then switches itself off
    kAudioOut,      // Off / Key Tone
    kPortStatus,    // read only: shows whether the MIDI port is open
    kGraph0,        // 48 read-only parameters G01..G48: the curve over one bar, drawn by the CURVE and LEVEL pages
    kNumParams = kGraph0 + 48
};

constexpr int kGraphCols   = 48;    // one column per 1/48 bar
constexpr int kGraphLevels = 24;    // column height 0..24 (frames of assets/graph_bar.png)

const char* const kCurveNames[] = { "Linear", "Exp", "Log", "S-Curve", "Sine", "Gate" };
enum Curve { cLinear, cExp, cLog, cSCurve, cSine, cGate };

// Note values for Sync, in quarter notes (1 Bar is worked out from the time signature).
const char* const kSyncNames[] = { "1/64", "1/32", "1/16T", "1/16", "1/8T", "1/8", "1/8D",
                                   "1/4T", "1/4", "1/4D", "1/2", "1 Bar" };
const double kSyncQuarters[]   = { 1.0/16, 1.0/8, 1.0/6, 1.0/4, 1.0/3, 1.0/2, 3.0/4,
                                   2.0/3, 1.0, 1.5, 2.0, -1.0 };
constexpr int kSyncDefault = 8;   // 1/4

constexpr int   kStep   = 32;          // samples between two evaluations of the curve
constexpr float kTwoPi  = 6.28318530718f;
constexpr float kToneHz = 55.0f;

// The release curve: goes from 1 (fully ducked) at u = 0 to 0 (rest) at u = 1.
float releaseShape(int curve, float u, float tension)
{
    u = mpc::clamp(u, 0.0f, 1.0f);
    if (curve == cGate) return u < 1.0f ? 1.0f : 0.0f;
    // Tension warps time: exponent 1/8 .. 8 across -100 .. +100.
    if (tension != 0.0f) u = std::pow(u, std::exp2(tension * 0.03f));
    switch (curve)
    {
        case cLinear:  return 1.0f - u;
        case cExp:     { const float k = 5.0f, e = std::exp(-k); return (std::exp(-k * u) - e) / (1.0f - e); }   // fast return, long tail
        case cLog:     { const float k = 5.0f; return 1.0f - (std::exp(k * u) - 1.0f) / (std::exp(k) - 1.0f); }   // stays down, returns late
        case cSCurve:  return 1.0f - u * u * (3.0f - 2.0f * u);
        case cSine:    return std::cos(u * 1.57079632679f);
        default:       return 1.0f - u;
    }
}

std::string noteName(int n)
{
    static const char* const names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    n = mpc::clamp(n, 0, 127);
    char buf[16];
    std::snprintf(buf, sizeof buf, "%s%d", names[n % 12], n / 12 - 2);   // MPC naming: 0 = C-2, 60 = C3
    return buf;
}

// Single-producer (audio thread) single-consumer (worker) queue of CC messages.
class CcQueue
{
public:
    bool push(uint32_t v)
    {
        const unsigned w = write_.load(std::memory_order_relaxed);
        const unsigned next = (w + 1) & kMask;
        if (next == read_.load(std::memory_order_acquire)) return false;   // full: drop (next change resends)
        buf_[w] = v;
        write_.store(next, std::memory_order_release);
        return true;
    }
    bool pop(uint32_t& v)
    {
        const unsigned r = read_.load(std::memory_order_relaxed);
        if (r == write_.load(std::memory_order_acquire)) return false;
        v = buf_[r];
        read_.store((r + 1) & kMask, std::memory_order_release);
        return true;
    }
private:
    static constexpr unsigned kSize = 1024, kMask = kSize - 1;
    uint32_t buf_[kSize] = {};
    std::atomic<unsigned> write_{0}, read_{0};
};

inline uint32_t packCC(int ch, int cc, int val) { return (uint32_t)((ch & 15) << 16 | (cc & 127) << 8 | (val & 127)); }

// One slot per live instance so ports are named "MIDIsidechain", "MIDIsidechain 2"... and keep
// their names (and the MPC's routing to them) when an instance is removed and added again.
std::atomic<unsigned> g_slots{0};

} // namespace

class MIDIsidechain : public mpc::Plugin
{
public:
    MIDIsidechain() : mpc::Plugin(makeInfo())
    {
        std::vector<std::string> curves(std::begin(kCurveNames), std::end(kCurveNames));
        std::vector<std::string> syncs(std::begin(kSyncNames), std::end(kSyncNames));
        std::vector<std::string> inCh { "Omni" };
        for (int c = 1; c <= 16; ++c) inCh.push_back(std::to_string(c));

        addParam(mpc::floatParam ("depth",    "Depth",     0.0f, 100.0f, 100.0f, "%", 0));
        addParam(mpc::choiceParam("curve",    "Curve",     curves, cExp));
        addParam(mpc::floatParam ("tension",  "Tension",   -100.0f, 100.0f, 0.0f, "", 0));
        addParam(mpc::floatParam ("attack",   "Attack",    0.0f, 200.0f, 2.0f, "ms", 1, 0.4f));
        addParam(mpc::floatParam ("hold",     "Hold",      0.0f, 1000.0f, 0.0f, "ms", 0, 0.4f));
        addParam(mpc::choiceParam("lenmode",  "Len Mode",  { "ms", "Sync" }, 1));
        addParam(mpc::logParam   ("lenms",    "Length",    10.0f, 4000.0f, 250.0f, "ms", 0));
        addParam(mpc::choiceParam("lensync",  "Len Sync",  syncs, kSyncDefault));
        addParam(mpc::floatParam ("velsens",  "Vel Sens",  0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::choiceParam("trigmode", "Trig Mode", { "One Shot", "Held" }, 0));

        addParam(mpc::intParam   ("duckval",  "Min",       0, 127, 0));     // ids kept from 0.1
        addParam(mpc::intParam   ("restval",  "Max",       0, 127, 100));
        addParam(mpc::choiceParam("inch",     "In Ch",     inCh, 0));
        addParam(mpc::intParam   ("innote",   "In Note",   0, 127, 0));
        addParam(mpc::boolParam  ("learn",    "Learn",     false));
        addParam(mpc::intParam   ("outch",    "Out Ch",    1, 16, 1));
        addParam(mpc::intParam   ("outcc",    "Out CC",    0, 119, 20));
        addParam(mpc::boolParam  ("test",     "Test",      false));
        addParam(mpc::choiceParam("audout",   "Aud Out",   { "Off", "Key Tone" }, 0));
        mpc::Param port = mpc::intParam("port", "Port", 0, 0, 0);
        port.automatable = false;
        addParam(port);
        for (int i = 0; i < kGraphCols; ++i)
        {
            char id[8], name[8];
            std::snprintf(id, sizeof id, "g%02d", i + 1);
            std::snprintf(name, sizeof name, "G%02d", i + 1);
            mpc::Param g = mpc::intParam(id, name, 0, kGraphLevels, 0);
            g.automatable = false;
            addParam(g);
        }

        //                 Depth Curve    Tens  Att  Hold LenMode Len  Sync Vel Trig
        addProgram("Pump 1/4",    {100, cExp,     0,   2,   0,  1,  250,  8,   0, 0});
        addProgram("Tight 1/8",   {100, cExp,   -30,   1,   0,  1,  250,  5,   0, 0});
        addProgram("Smooth 1/4",  { 90, cSCurve,  0,  10,   0,  1,  250,  8,   0, 0});
        addProgram("Late 1/2",    {100, cLog,     0,   2,  20,  1,  500, 10,   0, 0});
        addProgram("Gate 1/16",   {100, cGate,    0,   1,   0,  1,  100,  3,   0, 0});
        addProgram("Vel Duck",    {100, cLinear,  0,   2,   0,  1,  250,  8, 100, 0});
        addProgram("Held Duck",   {100, cExp,     0,   5,   0,  0,  150,  8,   0, 1});

        unsigned cur = g_slots.load();
        for (;;)
        {
            slot_ = 0;
            while (slot_ < 31 && (cur & (1u << slot_))) ++slot_;
            if (g_slots.compare_exchange_weak(cur, cur | (1u << slot_))) break;
        }
        running_.store(true);
        worker_ = std::thread([this] { workerMain(); });
    }

    ~MIDIsidechain() override
    {
        running_.store(false);
        if (worker_.joinable()) worker_.join();
        g_slots.fetch_and(~(1u << slot_));
    }

    void prepare(double sampleRate, int) override { sampleRate_ = (float)sampleRate; reset(); }

    void reset() override
    {
        stage_ = Idle; d_ = 0.0f; t_ = 0; held_ = false; heldNote_ = -1;
        lastSent_ = -1;                       // resend the rest value
        toneC_ = 1.0f; toneS_ = 0.0f;
    }

    void process(mpc::ProcessContext& ctx) override
    {
        const int n = ctx.numFrames;
        float* outL = ctx.outputs[0];
        float* outR = ctx.numOutputs > 1 ? ctx.outputs[1] : nullptr;

        if (resendRequest_.exchange(false, std::memory_order_acq_rel)) lastSent_ = -1;
        if (ctx.transport.valid && ctx.transport.tempoValid && ctx.transport.bpm > 1.0)
        {
            graphBpm_.store((float)ctx.transport.bpm, std::memory_order_relaxed);
            graphSig_.store(std::max(1, ctx.transport.timeSigNumerator) * 100 + std::max(1, ctx.transport.timeSigDenominator), std::memory_order_relaxed);
        }
        if (testRequest_.exchange(false, std::memory_order_acq_rel)) trigger(127, ctx.transport, /*fromTest*/ true);

        const int  inChoice = getInt(kInChannel);          // 0 = Omni
        const int  inNote   = getInt(kInNote);
        const bool learning = getBool(kLearn);
        const int  outCh    = getInt(kOutChannel) - 1;
        const int  outCC    = getInt(kOutCC);
        const bool tone     = getInt(kAudioOut) == 1;

        if (outCh != lastOutCh_ || outCC != lastOutCC_) { lastOutCh_ = outCh; lastOutCC_ = outCC; lastSent_ = -1; }

        // Key tone: rotate a unit phasor (no sin() per sample).
        const float w = kTwoPi * kToneHz / sampleRate_;
        const float rc = std::cos(w), rs = std::sin(w);

        int pos = 0, mi = 0;
        float dPrev = currentAmount();
        while (pos < n)
        {
            while (mi < ctx.numMidiEvents && ctx.midi[mi].sampleOffset <= pos)
            {
                const mpc::MidiEvent& e = ctx.midi[mi++];
                const bool chOk = inChoice == 0 || e.channel() == inChoice - 1;
                if (e.isNoteOn() && chOk)
                {
                    if (learning) { learnedNote_.store(e.note(), std::memory_order_release); continue; }
                    if (e.note() == inNote) { heldNote_ = e.note(); trigger(e.velocity(), ctx.transport, false); }
                }
                else if (e.isNoteOff() && chOk && e.note() == heldNote_)
                {
                    heldNote_ = -1;
                    noteReleased();
                }
                else if (e.isAllNotesOff()) { heldNote_ = -1; noteReleased(); }
            }
            int next = pos + kStep;
            if (mi < ctx.numMidiEvents) next = std::min(next, ctx.midi[mi].sampleOffset);
            next = mpc::clamp(next, pos + 1, n);
            const int len = next - pos;

            advance(len);
            const float dNow = currentAmount();

            if (tone)
            {
                const float inc = (dNow - dPrev) / (float)len;
                float g = dPrev;
                for (int i = pos; i < next; ++i)
                {
                    const float c = toneC_ * rc - toneS_ * rs;
                    toneS_ = toneC_ * rs + toneS_ * rc;
                    toneC_ = c;
                    g += inc;
                    const float s = toneS_ * g * 0.5f;
                    outL[i] = s;
                    if (outR) outR[i] = s;
                }
            }
            dPrev = dNow;
#ifdef MIDISC_TEST
            testClock_ += len;
#endif
            sendIfChanged(dNow, outCh, outCC);
            pos = next;
        }
        if (tone)   // keep the phasor on the unit circle
        {
            const float m = 1.0f / std::sqrt(toneC_ * toneC_ + toneS_ * toneS_);
            toneC_ *= m; toneS_ *= m;
        }
    }

    void parameterChanged(int index, float plain) override
    {
        if (index < kNumProgramParams || index == kDuckVal || index == kRestVal) graphDirty_.store(true, std::memory_order_release);
        if (index == kTest)
        {
            const bool on = plain >= 0.5f;
            if (on && !testWasOn_) { testRequest_.store(true, std::memory_order_release); testOffAt_.store(nowMs() + 300, std::memory_order_release); }
            testWasOn_ = on;
        }
    }

    bool formatValue(int index, float plain, std::string& out) override
    {
        if (index == kInNote) { out = noteName((int)std::lround(plain)); return true; }
        if (index == kOutCC)  { out = "CC " + std::to_string((int)std::lround(plain)); return true; }
        if (index == kTension && std::lround(plain) == 0) { out = "0"; return true; }
        if (index == kPortStatus)
        {
            const int c = portClient_.load(), p = portPort_.load();
            if (c == -2) out = "Opening";
            else if (c < 0) out = "No port";
            else { char b[24]; std::snprintf(b, sizeof b, "OK %d:%d", c, p); out = b; }
            return true;
        }
        return false;
    }

private:
    enum Stage { Idle, Attack, Hold, Release, Sustain };

    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo info;
        info.name         = "MIDIsidechain";
        info.vendor       = "transistor2441";      // must match plugin.json "manufacturer"
        info.uniqueId     = MPC_FOURCC('T', 'Z', 'j', 'J');   // must match plugin.json "uid"
        info.version      = 200;      // 0.2.0
        info.isInstrument = true;                 // instruments are the only plugins that receive MIDI
        info.numInputs    = 0;
        info.numOutputs   = 2;
        info.tailSamples  = 1;
        return info;
    }

    static int64_t nowMs()
    {
        using namespace std::chrono;
        return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
    }

    // ---- envelope (audio thread) ----
    int msToSamples(float ms) const { return (int)std::lround(std::fmax(0.0f, ms) * 0.001f * sampleRate_); }

    void trigger(int velocity, const mpc::Transport& tr, bool fromTest)
    {
        // Latch the trigger-time settings (parameter 0 is nudged by the host, so it is read only here).
        depthL_   = get(kDepth) * 0.01f;
        const float vs = get(kVelSens) * 0.01f;
        velAmt_   = 1.0f - vs * (1.0f - (float)mpc::clamp(velocity, 1, 127) / 127.0f);
        duckL_    = (float)getInt(kDuckVal);
        heldMode_ = !fromTest && getInt(kTrigMode) == 1;

        int total;
        if (getInt(kLenMode) == 1)
        {
            const double bpm = (tr.valid && tr.tempoValid && tr.bpm > 1.0) ? tr.bpm : 120.0;
            const int idx = mpc::clamp(getInt(kLenSync), 0, (int)(sizeof kSyncQuarters / sizeof kSyncQuarters[0]) - 1);
            double q = kSyncQuarters[idx];
            if (q < 0.0) q = 4.0 * (double)std::max(1, tr.timeSigNumerator) / (double)std::max(1, tr.timeSigDenominator);
            total = (int)std::lround(q * 60.0 / bpm * sampleRate_);
        }
        else total = msToSamples(get(kLenMs));

        attackLen_ = msToSamples(get(kAttack));
        holdLen_   = heldMode_ ? 0 : msToSamples(get(kHold));
        relLen_    = heldMode_ ? std::max(1, total) : std::max(1, total - attackLen_ - holdLen_);
        attackFrom_ = d_;
        held_ = heldMode_;
        t_ = 0;
        stage_ = attackLen_ > 0 ? Attack : (heldMode_ ? Sustain : (holdLen_ > 0 ? Hold : Release));
        if (stage_ != Attack) d_ = 1.0f;
        relFrom_ = 1.0f;
    }

    void noteReleased()
    {
        if (!heldMode_ || !held_) return;
        held_ = false;
        if (stage_ == Attack || stage_ == Sustain) { relFrom_ = d_; stage_ = Release; t_ = 0; }
    }

    // Moves the envelope on by len samples and updates d_.
    void advance(int len)
    {
        t_ += len;
        for (;;)
        {
            switch (stage_)
            {
                case Idle:    d_ = 0.0f; return;
                case Attack:
                    if (t_ < attackLen_) { d_ = attackFrom_ + (1.0f - attackFrom_) * (float)t_ / (float)attackLen_; return; }
                    t_ -= attackLen_; d_ = 1.0f;
                    stage_ = held_ ? Sustain : (holdLen_ > 0 ? Hold : Release);
                    relFrom_ = 1.0f;
                    continue;
                case Sustain: d_ = 1.0f; t_ = 0; return;
                case Hold:
                    if (t_ < holdLen_) { d_ = 1.0f; return; }
                    t_ -= holdLen_; stage_ = Release; relFrom_ = 1.0f;
                    continue;
                case Release:
                    if (t_ < relLen_)
                    {
                        d_ = relFrom_ * releaseShape(getInt(kCurve), (float)t_ / (float)relLen_, get(kTension));
                        return;
                    }
                    stage_ = Idle; d_ = 0.0f; t_ = 0;
                    return;
            }
        }
    }

    float currentAmount() const { return stage_ == Idle ? 0.0f : d_ * depthL_ * velAmt_; }

    void sendIfChanged(float amount, int ch, int cc)
    {
        const float rest = (float)getInt(kRestVal);
        const float target = stage_ == Idle ? rest : rest + (duckL_ - rest) * amount;
        const int v = mpc::clamp((int)std::lround(target), 0, 127);
        if (v == lastSent_) return;
        if (queue_.push(packCC(ch, cc, v))) lastSent_ = v;
#ifdef MIDISC_TEST
        if (testHook) testHook(testClock_, ch, cc, v);
#endif
    }
#ifdef MIDISC_TEST
public:
    int graphLevel(int i) const { return getInt(kGraph0 + i); }
    void (*testHook)(int64_t sample, int ch, int cc, int value) = nullptr;
    int64_t testClock_ = 0;
private:
#endif

    // ---- worker thread: owns the ALSA port, applies Learn and Test ----
    void workerMain()
    {
        char client[32];
        if (slot_ == 0) std::snprintf(client, sizeof client, "MIDIsidechain");
        else            std::snprintf(client, sizeof client, "MIDIsidechain %d", slot_ + 1);
        portClient_.store(-2);
        if (port_.open(client, "MIDIsidechain")) { portClient_.store(port_.client()); portPort_.store(port_.port()); }
        else portClient_.store(-1);
        resendRequest_.store(true, std::memory_order_release);

        while (running_.load(std::memory_order_acquire))
        {
            uint32_t m;
            while (queue_.pop(m)) port_.sendCC((int)(m >> 16) & 15, (int)(m >> 8) & 127, (int)m & 127);

            const int ln = learnedNote_.exchange(-1, std::memory_order_acq_rel);
            if (ln >= 0)
            {
                set(kInNote, (float)ln); notifyHostParameterChanged(kInNote);
                set(kLearn, 0.0f);       notifyHostParameterChanged(kLearn);
            }
            updateGraph();

            const int64_t off = testOffAt_.load(std::memory_order_acquire);
            if (off != 0 && nowMs() >= off)
            {
                testOffAt_.store(0, std::memory_order_release);
                set(kTest, 0.0f); notifyHostParameterChanged(kTest);
            }
            std::this_thread::sleep_for(std::chrono::microseconds(500));
        }
        port_.close();
    }

    // ---- the graph: the curve over one bar, as 48 read-only parameters (worker thread) ----
public:
    // Value of the curve (as a CC value 0..127) at tSec after a trigger with velocity 127, from the current
    // parameters. The same stages as the audio engine (advance()), written as a function of time.
    float curveValueAt(double tSec, double bpm, int sigNum, int sigDen) const
    {
        const float depth = get(kDepth) * 0.01f;
        const float lo = (float)getInt(kDuckVal), hi = (float)getInt(kRestVal);
        double total;
        if (getInt(kLenMode) == 1)
        {
            const int idx = mpc::clamp(getInt(kLenSync), 0, (int)(sizeof kSyncQuarters / sizeof kSyncQuarters[0]) - 1);
            double q = kSyncQuarters[idx];
            if (q < 0.0) q = 4.0 * (double)sigNum / (double)sigDen;
            total = q * 60.0 / bpm;
        }
        else total = get(kLenMs) * 0.001;
        const bool held = getInt(kTrigMode) == 1;          // shown as a note released at once
        const double att = std::max(0.0f, get(kAttack)) * 0.001;
        const double hold = held ? 0.0 : std::max(0.0f, get(kHold)) * 0.001;
        const double rel = held ? total : std::max(1e-4, total - att - hold);
        float d;
        if (tSec < att)                 d = (float)(tSec / att);
        else if (tSec < att + hold)     d = 1.0f;
        else if (tSec < att + hold + rel) d = releaseShape(getInt(kCurve), (float)((tSec - att - hold) / rel), get(kTension));
        else                            d = 0.0f;
        return hi + (lo - hi) * d * depth;
    }
private:
    void updateGraph()
    {
        const float bpm = graphBpm_.load(std::memory_order_relaxed);
        const int sig = graphSig_.load(std::memory_order_relaxed);
        if (bpm != shownBpm_ || sig != shownSig_) { shownBpm_ = bpm; shownSig_ = sig; graphDirty_.store(true); }
        if (!graphDirty_.load(std::memory_order_acquire)) return;
        const int64_t now = nowMs();
        if (now - lastGraphMs_ < 30) return;               // at most ~33 redraws a second while a knob turns
        lastGraphMs_ = now;
        graphDirty_.store(false, std::memory_order_release);

        const int num = std::max(1, sig / 100), den = std::max(1, sig % 100);
        const double bar = 4.0 * num / den * 60.0 / bpm;
        for (int i = 0; i < kGraphCols; ++i)
        {
            const double t = (i + 0.5) / kGraphCols * bar;
            const float v = curveValueAt(t, bpm, num, den);
            const int level = mpc::clamp((int)std::lround(v / 127.0f * kGraphLevels), 0, kGraphLevels);
            if (getInt(kGraph0 + i) != level)
            {
                set(kGraph0 + i, (float)level);
                notifyHostParameterChanged(kGraph0 + i);
            }
        }
    }

    // audio-thread state
    float sampleRate_ = 44100.0f;
    Stage stage_ = Idle;
    int   t_ = 0, attackLen_ = 0, holdLen_ = 0, relLen_ = 1;
    float d_ = 0.0f, attackFrom_ = 0.0f, relFrom_ = 1.0f;
    float depthL_ = 1.0f, velAmt_ = 1.0f, duckL_ = 0.0f;
    bool  heldMode_ = false, held_ = false;
    int   heldNote_ = -1;
    int   lastSent_ = -1, lastOutCh_ = -1, lastOutCC_ = -1;
    float toneC_ = 1.0f, toneS_ = 0.0f;

    // shared between threads
    CcQueue queue_;
    std::atomic<bool>    running_{false}, resendRequest_{false}, testRequest_{false};
    std::atomic<int>     learnedNote_{-1};
    std::atomic<int64_t> testOffAt_{0};
    std::atomic<int>     portClient_{-2}, portPort_{-1};
    bool testWasOn_ = false;
    std::atomic<bool>    graphDirty_{true};
    std::atomic<float>   graphBpm_{120.0f};
    std::atomic<int>     graphSig_{404};
    float   shownBpm_ = 0.0f;
    int     shownSig_ = 0;
    int64_t lastGraphMs_ = 0;

    // worker-thread state
    alsalite::OutPort port_;
    std::thread worker_;
    int slot_ = 0;
};

MPC_PLUGIN_ENTRY(MIDIsidechain)
