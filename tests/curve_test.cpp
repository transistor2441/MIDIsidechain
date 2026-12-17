// Offline test: plays trigger notes into MIDIsidechain and records the CC values it would send.
// Build (from the SDK root):
//   g++ -std=c++17 -O1 -DMIDISC_TEST -Iframework -Iplugins/MIDIsidechain/src plugins/MIDIsidechain/tests/curve_test.cpp -ldl -lpthread -o /tmp/curve_test
//   /tmp/curve_test out_dir
// Writes one CSV per scenario (sample, value) and checks the basic behaviour.
#include "../src/MIDIsidechain.cpp"
#include <cstdio>
#include <vector>
#include <string>

static std::vector<std::pair<int64_t,int>> g_log;
static int g_ch = -1, g_cc = -1;
static void hook(int64_t s, int ch, int cc, int v) { g_log.push_back({s, v}); g_ch = ch; g_cc = cc; }

static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { std::printf("FAIL %s\n", msg); ++fails; } else std::printf("ok   %s\n", msg); } while (0)

struct Run { std::vector<std::pair<int64_t,int>> log; };

// notes: (sample, note, velocity, on?)
struct Ev { int64_t at; int note, vel, ch; bool on; };

static Run run(MIDIsidechain& p, const std::vector<Ev>& evs, int seconds, double bpm, int block = 128)
{
    g_log.clear();
    p.testHook = hook;
    p.testClock_ = 0;
    p.prepare(44100.0, block);
    const int64_t total = (int64_t)seconds * 44100;
    float L[512], R[512]; float* outs[2] = { L, R };
    size_t ei = 0;
    for (int64_t b = 0; b < total; b += block)
    {
        mpc::MidiEvent m[16]; int nm = 0;
        while (ei < evs.size() && evs[ei].at < b + block)
        {
            const Ev& e = evs[ei++];
            m[nm++] = e.on ? mpc::MidiEvent::noteOn(e.ch, e.note, e.vel, (int)(e.at - b)) : mpc::MidiEvent::noteOff(e.ch, e.note, (int)(e.at - b));
        }
        std::fill(L, L + block, 0.0f); std::fill(R, R + block, 0.0f);
        mpc::ProcessContext ctx;
        ctx.outputs = outs; ctx.numOutputs = 2; ctx.numFrames = block; ctx.midi = m; ctx.numMidiEvents = nm;
        ctx.transport.valid = true; ctx.transport.tempoValid = true; ctx.transport.bpm = bpm; ctx.transport.playing = true;
        p.process(ctx);
    }
    return Run{ g_log };
}

static int valueAt(const Run& r, int64_t s) { int v = -1; for (auto& e : r.log) { if (e.first <= s) v = e.second; else break; } return v; }

static void csv(const std::string& dir, const std::string& name, const Run& r)
{
    FILE* f = std::fopen((dir + "/" + name + ".csv").c_str(), "w");
    if (!f) return;
    std::fprintf(f, "sample,value\n");
    for (auto& e : r.log) std::fprintf(f, "%lld,%d\n", (long long)e.first, e.second);
    std::fclose(f);
}

int main(int argc, char** argv)
{
    std::string dir = argc > 1 ? argv[1] : ".";
    const char* names[] = { "Linear", "Exp", "Log", "S-Curve", "Sine", "Gate" };
    const int64_t q = 22050;   // a quarter at 120 BPM

    // 1. every curve, one-shot 1/4 at 120 BPM, kick on every beat
    for (int c = 0; c < 6; ++c)
    {
        MIDIsidechain p;
        p.set(kCurve, (float)c);
        std::vector<Ev> ev;
        for (int k = 0; k < 4; ++k) ev.push_back({ k * q + 100, 0, 127, 0, true });
        Run r = run(p, ev, 2, 120.0);
        csv(dir, std::string("curve_") + names[c], r);
        char msg[96];
        std::snprintf(msg, sizeof msg, "%s: rest value 100 before the first kick", names[c]);
        CHECK(valueAt(r, 90) == 100, msg);
        std::snprintf(msg, sizeof msg, "%s: ducked (<= 10) 5 ms after the kick (attack 2 ms)", names[c]);
        CHECK(valueAt(r, 100 + 220) <= 10, msg);
        std::snprintf(msg, sizeof msg, "%s: %s just before the next kick", names[c], c == 5 ? "still fully ducked (Gate lasts the whole 1/4)" : "back to rest");
        CHECK(valueAt(r, q + 99) == (c == 5 ? 0 : 100), msg);
        if (c == 1) CHECK(g_ch == 0 && g_cc == 20, "default output: channel 1, CC 20");
    }

    // 2. wrong note and wrong channel do nothing
    {
        MIDIsidechain p; p.set(kInChannel, 10.0f);   // channel 10 only
        Run r = run(p, { { 100, 1, 127, 9, true }, { 5000, 0, 127, 0, true } }, 1, 120.0);
        CHECK(r.log.size() == 1 && r.log[0].second == 100, "other note / other channel ignored (only the rest value is sent)");
        Run r2 = run(p, { { 100, 0, 127, 9, true } }, 1, 120.0);
        CHECK(valueAt(r2, 400) <= 10, "C-2 on channel 10 triggers with In Ch = 10");
    }

    // 3. velocity sensitivity
    {
        MIDIsidechain p; p.set(kVelSens, 100.0f);
        Run r = run(p, { { 100, 0, 64, 0, true } }, 1, 120.0);
        const int v = valueAt(r, 400);
        CHECK(v >= 45 && v <= 55, "Vel Sens 100 %, velocity 64: ducks halfway (~50)");
    }

    // 4. Held mode: ducked while the note is held, released after note-off
    {
        MIDIsidechain p; p.set(kTrigMode, 1.0f); p.set(kLenMode, 0.0f); p.set(kLenMs, 100.0f);
        Run r = run(p, { { 100, 0, 127, 0, true }, { 30000, 0, 0, 0, false } }, 1, 120.0);
        csv(dir, "held", r);
        CHECK(valueAt(r, 25000) == 0, "Held: still ducked while the note is held");
        CHECK(valueAt(r, 30000 + 4410 + 200) == 100, "Held: back to rest 100 ms after the note-off");
    }

    // 5. ms length and custom duck / rest values, other CC and channel
    {
        MIDIsidechain p; p.set(kLenMode, 0.0f); p.set(kLenMs, 500.0f); p.set(kDuckVal, 30.0f); p.set(kRestVal, 110.0f);
        p.set(kOutChannel, 5.0f); p.set(kOutCC, 7.0f); p.set(kCurve, (float)cLinear);
        Run r = run(p, { { 100, 0, 127, 0, true } }, 1, 120.0);
        CHECK(valueAt(r, 90) == 110 && valueAt(r, 300) == 30, "Rest 110 / Duck 30");
        const int mid = valueAt(r, 100 + 88 + 11025);   // half of the release
        CHECK(mid >= 67 && mid <= 73, "Linear 500 ms: about halfway (70) at 250 ms");
        CHECK(valueAt(r, 100 + 22050 + 200) == 110, "Linear 500 ms: at rest after 500 ms");
        CHECK(g_ch == 4 && g_cc == 7, "Out Ch 5, CC 7");
    }

    // 6. block sizes do not change the result (32 vs 512)
    {
        MIDIsidechain a, b;
        Run ra = run(a, { { 1000, 0, 127, 0, true } }, 1, 120.0, 32);
        Run rb = run(b, { { 1000, 0, 127, 0, true } }, 1, 120.0, 512);
        int maxDiff = 0;
        for (int64_t s = 0; s < 44100; s += 441) maxDiff = std::max(maxDiff, std::abs(valueAt(ra, s) - valueAt(rb, s)));
        char msg[80]; std::snprintf(msg, sizeof msg, "block 32 vs 512: max difference %d (<= 2)", maxDiff);
        CHECK(maxDiff <= 2, msg);
    }

    // 7. Gate 1/16 opens again after a sixteenth
    {
        MIDIsidechain p; p.set(kCurve, (float)cGate); p.set(kLenSync, 3.0f);
        Run r = run(p, { { 100, 0, 127, 0, true } }, 1, 120.0);
        CHECK(valueAt(r, 100 + q / 4 - 300) == 0 && valueAt(r, 100 + q / 4 + 200) == 100, "Gate 1/16: closed for a sixteenth, then open");
    }

    // 8. the graph (worker thread) matches what the engine sends, for several settings
    {
        struct Case { const char* name; int curve; float tension; int lenMode; float lenMs; int sync; float lo, hi, depth, hold; };
        const Case cases[] = {
            { "Exp 1/4",            cExp,    0, 1, 250,  8,  0, 100, 100, 0 },
            { "S-Curve 1/2 Min 40", cSCurve, 0, 1, 250, 10, 40, 110, 100, 0 },
            { "Log 700 ms t+50",    cLog,   50, 0, 700,  8,  0, 127,  80, 0 },
            { "Linear 1 Bar hold",  cLinear, 0, 1, 250, 11, 10,  90, 100, 200 },
            { "Gate 1/8",           cGate,   0, 1, 250,  5,  0, 100, 100, 0 },
        };
        for (const Case& k : cases)
        {
            MIDIsidechain p;
            p.set(kCurve, (float)k.curve); p.set(kTension, k.tension); p.set(kLenMode, (float)k.lenMode); p.set(kLenMs, k.lenMs);
            p.set(kLenSync, (float)k.sync); p.set(kDuckVal, k.lo); p.set(kRestVal, k.hi); p.set(kDepth, k.depth); p.set(kHold, k.hold);
            p.parameterChanged(kCurve, (float)k.curve);
            Run r = run(p, { { 0, 0, 127, 0, true } }, 3, 120.0, 128);
            std::this_thread::sleep_for(std::chrono::milliseconds(120));   // let the worker redraw
            int worst = 0;
            std::string levels;
            for (int i = 0; i < kGraphCols; ++i)
            {
                const int64_t s = (int64_t)((i + 0.5) / kGraphCols * 88200.0);   // one bar at 120 BPM = 2 s
                const int eng = (int)std::lround(valueAt(r, s) / 127.0 * kGraphLevels);
                worst = std::max(worst, std::abs(eng - p.graphLevel(i)));
                levels += (i ? "," : "") + std::to_string(p.graphLevel(i));
            }
            char msg[120]; std::snprintf(msg, sizeof msg, "graph matches the engine, %s (worst column off by %d of 24)", k.name, worst);
            CHECK(worst <= 1, msg);
            std::printf("     levels %s: %s\n", k.name, levels.c_str());
        }
    }

    // 9. note names
    CHECK(noteName(0) == "C-2" && noteName(60) == "C3" && noteName(127) == "G8", "note names: 0 = C-2, 60 = C3");

    std::printf("%s (%d failures)\n", fails ? "FAILED" : "PASSED", fails);
    return fails ? 1 : 0;
}
