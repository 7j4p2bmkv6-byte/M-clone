// Offline tests for the M-1010 engine (no JUCE needed): g++ -O2 -std=c++17 -I../Source engine_test.cpp
#include "m1/M1Engine.h"
#include "m1/M1SysEx.h"
#include "m1/M1Factory.h"
#include <cstdio>
#include <random>
#include <chrono>

using namespace m1;
static int fails = 0;
#define CHECK(c, msg) do { if (! (c)) { std::printf ("FAIL: %s\n", msg); ++fails; } } while (0)

static void renderSec (Engine& e, double secs, std::vector<float>* L = nullptr, std::vector<float>* R = nullptr, float* peak = nullptr, bool* finite = nullptr)
{
    const int n = (int) (secs * 44100); float l[256], r[256];
    for (int i = 0; i < n; i += 256)
    {
        int m = std::min (256, n - i); e.render (l, r, m);
        for (int k = 0; k < m; ++k)
        {
            if (finite && (! std::isfinite (l[k]) || ! std::isfinite (r[k]))) *finite = false;
            if (peak) *peak = std::max (*peak, std::max (std::fabs (l[k]), std::fabs (r[k])));
            if (L) { L->push_back (l[k]); R->push_back (r[k]); }
        }
    }
}

int main()
{
    auto t0 = std::chrono::steady_clock::now();
    Engine e; e.prepare (44100);
    auto t1 = std::chrono::steady_clock::now();
    std::printf ("Wavebank build: %.0f ms, %d multisounds, %d drum sounds\n", std::chrono::duration<double, std::milli> (t1 - t0).count(), numMultisounds(), numDrumSounds());
    loadFactory (e.progs[0], e.combis[0]);

    // 1. every program: play chord / drum hits, check level and silence after release
    int quiet = 0, loud = 0;
    for (int p = 0; p < 50; ++p)
    {
        e.setMode (Engine::PROG); e.selectProgram (0, p);
        const auto& pr = e.currentProgram();
        float peak = 0; bool fin = true;
        if (pr.oscMode == 2) { for (int k : { 36, 38, 42, 46, 49, 39, 45, 56 }) { e.noteOn (0, k, 110); renderSec (e, 0.15, nullptr, nullptr, &peak, &fin); } }
        else { for (int k : { 48, 55, 60, 64 }) e.noteOn (0, k, 100); renderSec (e, 1.2, nullptr, nullptr, &peak, &fin); for (int k : { 48, 55, 60, 64 }) e.noteOff (0, k); }
        for (int w = 0; w < 50 && e.activeVoices() > 0; ++w) renderSec (e, 0.5, nullptr, nullptr, nullptr, &fin);
        CHECK (fin, "non-finite output");
        int act = e.activeVoices();
        if (act) std::printf ("  prog %02d %-10s leaves %d voices\n", p, getName (pr.name).c_str(), act);
        CHECK (act == 0, "voices left after release");
        if (peak < 0.08f) { ++quiet; std::printf ("  quiet: %02d %s peak %.3f\n", p, getName (pr.name).c_str(), peak); }
        if (peak > 1.2f)  { ++loud;  std::printf ("  loud:  %02d %s peak %.3f\n", p, getName (pr.name).c_str(), peak); }
    }
    std::printf ("Programs: 50 rendered, %d quiet, %d loud\n", quiet, loud);

    // 2. combis
    for (int c = 0; c < 20; ++c)
    {
        e.setMode (Engine::COMBI); e.selectCombi (0, c);
        float peak = 0; bool fin = true;
        for (int k : { 36, 43, 60, 67, 72 }) for (int ch = 0; ch < 16; ++ch) e.noteOn (ch, k, 100);
        renderSec (e, 1.0, nullptr, nullptr, &peak, &fin);
        for (int k : { 36, 43, 60, 67, 72 }) for (int ch = 0; ch < 16; ++ch) e.noteOff (ch, k);
        for (int w = 0; w < 50 && e.activeVoices() > 0; ++w) renderSec (e, 0.5, nullptr, nullptr, nullptr, &fin);
        CHECK (fin, "combi non-finite"); CHECK (e.activeVoices() == 0, "combi voices left");
        if (peak < 0.05f || peak > 1.3f) std::printf ("  combi %02d %s peak %.3f\n", c, getName (e.currentCombi().name).c_str(), peak);
    }
    std::printf ("Combis: 20 rendered\n");

    // 3. effects: every type with noise burst, finite + decays
    for (int t = 0; t < numFxTypes(); ++t)
    {
        e.setMode (Engine::PROG); e.selectProgram (0, 26);
        auto& p = e.currentProgram(); int keep = p.fx.type1; p.fx.type1 = t; p.fx.type2 = 0; p.fx.bal1 = 60;
        bool fin = true; float peak = 0;
        e.noteOn (0, 60, 127); renderSec (e, 0.5, nullptr, nullptr, &peak, &fin); e.noteOff (0, 60); renderSec (e, 12, nullptr, nullptr, nullptr, &fin);
        float tail = 0; renderSec (e, 0.5, nullptr, nullptr, &tail, &fin);
        CHECK (fin, "fx non-finite");
        if (tail > 0.01f) std::printf ("  fx %-16s tail %.4f\n", fxTypeNames()[(size_t) t].c_str(), tail);
        p.fx.type1 = keep;
    }
    std::printf ("Effects: %d types checked\n", numFxTypes());

    // 4. sysex round trip
    {
        auto all = sysex::exportAllPrograms (e.progs[0]);
        auto allc = sysex::exportAllCombis (e.combis[0]);
        std::vector<uint8_t> file = all; file.insert (file.end(), allc.begin(), allc.end());
        bool b7 = true; for (size_t i = 1; i + 1 < file.size(); ++i) if (file[i] > 0x7F && file[i] != 0xF7 && file[i] != 0xF0) b7 = false;
        CHECK (b7, "sysex contains 8-bit bytes");
        auto r = sysex::parse (file);
        std::printf ("SysEx: all-prog %zu bytes, all-combi %zu bytes -> %s\n", all.size(), allc.size(), r.log.c_str());
        CHECK (r.programs.size() == 100 && r.combis.size() == 100, "round trip counts");
        int same = 0;
        for (int i = 0; i < 100 && i < (int) r.programs.size(); ++i) same += sysex::packProgram (r.programs[(size_t) i]) == sysex::packProgram (e.progs[0][i]) ? 1 : 0;
        int sameC = 0;
        for (int i = 0; i < 100 && i < (int) r.combis.size(); ++i) sameC += sysex::packCombi (r.combis[(size_t) i]) == sysex::packCombi (e.combis[0][i]) ? 1 : 0;
        std::printf ("  identical after round trip: %d/100 programs, %d/100 combis\n", same, sameC);
        CHECK (same == 100 && sameC == 100, "round trip mismatch");
        auto one = sysex::exportProgram (e.progs[0][7]); auto r1 = sysex::parse (one);
        CHECK (r1.programs.size() == 1 && getName (r1.programs[0].name) == "SynthBass", "single program");
        // truncated
        std::vector<uint8_t> tr (all.begin(), all.begin() + 3000); auto r2 = sysex::parse (tr);
        CHECK (r2.programs.empty(), "truncated accepted");
        // 0x50-style all data with a header and offset: global junk + programs + combis in one message
        std::vector<uint8_t> raw (237, 3);
        for (int i = 0; i < 100; ++i) { auto b = sysex::packProgram (e.progs[0][i]); raw.insert (raw.end(), b.begin(), b.end()); }
        for (int i = 0; i < 100; ++i) { auto b = sysex::packCombi (e.combis[0][i]); raw.insert (raw.end(), b.begin(), b.end()); }
        auto m50 = sysex::message (0x50, raw, true); auto r3 = sysex::parse (m50);
        std::printf ("  0x50 test: %s\n", r3.log.c_str());
        CHECK (r3.programs.size() == 100 && getName (r3.programs[1].name) == "HousePiano", "0x50 alignment");
    }

    // 5. random sysex fuzz -> safe programs that play
    {
        std::mt19937 rng (7); int ok = 0;
        for (int it = 0; it < 300; ++it)
        {
            std::vector<uint8_t> raw (kProgBytes); for (auto& b : raw) b = (uint8_t) (rng() & 0xFF);
            for (int i = 0; i < 10; ++i) raw[(size_t) i] = (uint8_t) ('A' + (rng() % 26));
            auto r = sysex::parse (sysex::message (0x40, raw, false));
            if (r.programs.size() != 1) continue;
            e.setMode (Engine::PROG); e.progs[1][0] = r.programs[0]; e.selectProgram (1, 0);
            bool fin = true; float pk = 0;
            e.noteOn (0, 60, 100); e.noteOn (0, 72, 60); renderSec (e, 0.3, nullptr, nullptr, &pk, &fin); e.noteOff (0, 60); e.noteOff (0, 72); renderSec (e, 0.2, nullptr, nullptr, &pk, &fin);
            e.allNotesOff (true);
            if (fin && pk < 4.0f) ++ok;
        }
        std::printf ("Fuzz: %d/300 random programs played safely\n", ok);
        CHECK (ok == 300, "fuzz");
    }

    // 6. stress: random notes on combi multi
    {
        e.setMode (Engine::COMBI); e.selectCombi (0, 5);
        std::mt19937 rng (3); bool fin = true; float pk = 0;
        std::vector<std::pair<int,int>> on;
        for (int i = 0; i < 4000; ++i)
        {
            int ch = rng() % 16, k = 24 + rng() % 80;
            e.noteOn (ch, k, 1 + rng() % 127); on.push_back ({ ch, k });
            if (on.size() > 6) { auto x = on.front(); on.erase (on.begin()); e.noteOff (x.first, x.second); }
            float l[64], r[64]; e.render (l, r, 64); for (int s = 0; s < 64; ++s) { if (! std::isfinite (l[s])) fin = false; pk = std::max (pk, std::fabs (l[s])); }
        }
        for (auto& x : on) e.noteOff (x.first, x.second);
        for (int w = 0; w < 50 && e.activeVoices() > 0; ++w) renderSec (e, 0.5, nullptr, nullptr, nullptr, &fin);
        std::printf ("Stress: 4000 notes, peak %.2f, voices left %d\n", pk, e.activeVoices());
        CHECK (fin && e.activeVoices() == 0, "stress");
    }

    // 7. sequencer collect with loop wrap
    {
        Sequencer s; s.bars = 1; s.tracks[0].ev = { { 0, 0x90, 60, 100 }, { 96, 0x80, 60, 0 }, { 380, 0x90, 62, 90 } };
        int cnt = 0; s.collect (370, 400, [&] (double off, int, uint8_t, uint8_t d1, uint8_t) { ++cnt; if (d1 == 62) CHECK (std::fabs (off - 10) < 1e-9, "offset"); if (d1 == 60) CHECK (std::fabs (off - 14) < 1e-9, "wrap offset"); });
        CHECK (cnt == 2, "seq wrap count");
        s.playing = true; s.pos = 191; s.record (0x90, 64, 100); CHECK (s.tracks[0].ev.size() == 4, "rec");
        std::printf ("Sequencer: loop wrap + record OK\n");
    }

    // 8. CPU estimate
    {
        e.setMode (Engine::PROG); e.selectProgram (0, 0);
        for (int k = 0; k < 8; ++k) e.noteOn (0, 48 + k * 3, 100);
        auto a = std::chrono::steady_clock::now(); renderSec (e, 10.0); auto b = std::chrono::steady_clock::now();
        std::printf ("CPU: 16 osc (8 double notes) + 2 FX: %.1f%% of real time\n", std::chrono::duration<double> (b - a).count() / 10.0 * 100);
    }

    std::printf (fails ? "\n%d FAILURES\n" : "\nALL TESTS PASSED\n", fails);
    return fails ? 1 : 0;
}
