#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstddef>

namespace pap3 {
using Frame = std::array<std::uint8_t, 64>;
inline constexpr std::uint16_t vid = 0x4098, pid = 0xbf0f;
inline constexpr int blank = -1;
inline Frame make_frame(std::uint8_t sequence, std::uint8_t opcode) {
    Frame b{}; b[0]=0xf0; b[2]=sequence; b[3]=opcode; return b;
}
inline Frame init_frame(std::uint8_t seq) {
    auto b=make_frame(seq,0x12);
    constexpr std::uint8_t tail[]={15,191,0,0,4,1,0,0,38,204,0,0,0,1,0,0,0,3,0,0};
    std::copy(std::begin(tail),std::end(tail),b.begin()+4); return b;
}
inline Frame altitude_frame(std::uint8_t seq, int feet) {
    auto b=make_frame(seq,0x38);
    constexpr std::uint8_t preamble[]={15,191,0,0,2,1,0,0,223,162,80,0,0,176};
    std::copy(std::begin(preamble),std::end(preamble),b.begin()+4);
    constexpr int digit[]={63,6,91,79,102,109,125,7,127,111};
    constexpr int bit[]={64,128,1,2,4};
    if(feet<0) return b;
    feet=std::min(feet,99999);
    for(int i=0;i<5;++i) {
        if(i==4 && feet==0) break;
        const int mask=digit[feet%10]; feet/=10;
        for(int j=0;j<7;++j)
            if(mask & (1<<j)) b[(i<2?55:54)-4*j] |= bit[i];
    }
    return b;
}
inline Frame commit_frame(std::uint8_t seq) {
    auto b=make_frame(seq,0x2a);
    constexpr std::uint8_t tail[]={15,191,0,0,3,1,0,0,223,162,80};
    std::copy(std::begin(tail),std::end(tail),b.begin()+29); return b;
}
inline std::uint8_t next_sequence(std::uint8_t &s) {
    const auto n=s; if(++s==0) s=1; return n;
}
struct Knob {
    std::uint8_t prev=0;
    bool seeded=false;
    int read(const std::uint8_t *b, std::size_t n) {
        // Report ID 1: raw index 23 = ALT DEC, index 24 = ALT INC.
        // FlightGear's button names are one-based; X-Plane's raw hardware indices are zero-based.
        // The two directions straddle the byte boundary.
        if(!b || n<32 || b[0]!=1) return 0;
        const auto now=static_cast<std::uint8_t>(((b[3] >> 7) & 1u) | ((b[4] & 1u) << 1));
        if(!seeded) { prev=now; seeded=true; return 0; }
        const auto rise=now&~prev; prev=now;
        return ((rise&2)?1:0)-((rise&1)?1:0);
    }
};
}
