// Prints the 48 graph columns (0..24) the plugin computes for the settings given on the command line.
// Used by docs/make_images.py to draw the documentation pictures from the plugin's own code.
//   g++ -std=c++17 -O1 -DMIDISC_TEST -Iframework -Iplugins/MIDIsidechain/src plugins/MIDIsidechain/tests/graph_dump.cpp -ldl -lpthread -o /tmp/graph_dump
//   /tmp/graph_dump Curve=1 "Len Sync=8" Min=0 Max=100        (plain values; names as on the pages)
#include "../src/MIDIsidechain.cpp"
#include <cstdio>
#include <cstring>
#include <cstdlib>

int main(int argc, char** argv)
{
    MIDIsidechain p;
    const struct { const char* name; int index; } names[] = {
        { "Depth", kDepth }, { "Curve", kCurve }, { "Tension", kTension }, { "Attack", kAttack }, { "Hold", kHold },
        { "Len Mode", kLenMode }, { "Length", kLenMs }, { "Len Sync", kLenSync }, { "Vel Sens", kVelSens },
        { "Trig Mode", kTrigMode }, { "Min", kDuckVal }, { "Max", kRestVal } };
    for (int a = 1; a < argc; ++a)
    {
        const char* eq = std::strchr(argv[a], '=');
        if (!eq) continue;
        const std::string key(argv[a], eq - argv[a]);
        for (auto& n : names)
            if (key == n.name) { p.set(n.index, (float)std::atof(eq + 1)); p.parameterChanged(n.index, (float)std::atof(eq + 1)); }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(150));   // let the worker thread draw
    for (int i = 0; i < kGraphCols; ++i) std::printf("%s%d", i ? "," : "", p.graphLevel(i));
    std::printf("\n");
    return 0;
}
