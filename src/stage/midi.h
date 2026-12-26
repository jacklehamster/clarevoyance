// midi.h — reads the notes of a standard MIDI file, nothing else: no tempo changes, no bends.
#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>
namespace st {
struct MidiNote { int at, key, len, track; };   // ticks; key 60 is middle C; track 0 holds the tempo
inline bool readMidi(const unsigned char* d, size_t size, std::vector<MidiNote>& out, int& ticksPerQuarter) {
    auto be = [&](size_t p, int n) { unsigned v = 0; for (int i = 0; i < n; i++) v = v << 8 | (p + i < size ? d[p + i] : 0); return v; };
    if (size < 14 || be(0, 4) != 0x4d546864u) return false;                       // "MThd"
    out.clear(); const int tracks = (int)be(10, 2); ticksPerQuarter = (int)be(12, 2); size_t p = 14;
    for (int t = 0; t < tracks; t++) {
        if (p + 8 > size || be(p, 4) != 0x4d54726bu) return false;                // "MTrk"
        const size_t end = p + 8 + be(p + 4, 4); p += 8; if (end > size) return false;
        auto varlen = [&] { unsigned v = 0; while (p < end) { unsigned char b = d[p++]; v = v << 7 | (b & 127); if (b < 128) break; } return v; };
        int now = 0, status = 0; std::vector<int> open(128, -1);   // open: the note still held on each key
        while (p < end) {
            now += (int)varlen(); if (p >= end) return false; if (d[p] >= 128) status = d[p++];
            if (status == 0xff) { p++; size_t n = varlen(); p += n; continue; }
            if (status == 0xf0 || status == 0xf7) { size_t n = varlen(); p += n; continue; }
            const int kind = status >> 4; if (kind < 8) return false; if (kind == 12 || kind == 13) { p++; continue; }
            if (p + 2 > end) return false; const int key = d[p] & 127, value = d[p + 1]; p += 2; if (kind != 8 && kind != 9) continue;
            if (open[key] >= 0) { out[open[key]].len = now - out[open[key]].at; open[key] = -1; }
            if (kind == 9 && value) { open[key] = (int)out.size(); out.push_back({now, key, 0, t}); } }
        p = end; for (int k = 0; k < 128; k++) if (open[k] >= 0) out[open[k]].len = now - out[open[k]].at; }
    std::stable_sort(out.begin(), out.end(), [](const MidiNote& a, const MidiNote& b) { return a.at < b.at; });
    return !out.empty(); }
}  // namespace st
