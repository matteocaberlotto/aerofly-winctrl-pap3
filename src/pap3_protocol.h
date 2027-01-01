#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstddef>
#include <cstdlib>

namespace pap3 {
using Frame = std::array<std::uint8_t, 64>;
inline constexpr std::uint16_t vid = 0x4098, pid = 0xbf0f;
inline constexpr int blank = -1;
inline constexpr int unavailable = -1000000;
inline constexpr int managed = -1000001; // three dashes, not a numeric target
enum Field : std::size_t { ALT, HDG, IAS, VS, CRS_L, CRS_R, field_count };
using Values = std::array<int,field_count>;
inline constexpr Values empty_values() { return {unavailable,unavailable,unavailable,unavailable,unavailable,unavailable}; }
inline constexpr const char *names[]={"ALT","HDG","IAS","VS","CRS L","CRS R"};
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
inline void segment_digit(Frame &b,int top,int weight,int digit) {
    constexpr int masks[]={63,6,91,79,102,109,125,7,127,111};
    for(int row=0;row<7;++row)
        if(masks[digit]&(1<<row)) b[top-row*4]|=static_cast<std::uint8_t>(weight);
}
inline void three_digits(Frame &b,int value,int top,int weight,bool suppress_hundreds=false) {
    if(value==managed) {
        // Segment G is row 6; each weight selects one digit.
        b[top-24]|=static_cast<std::uint8_t>(weight|weight*2|weight*4);
        return;
    }
    if(value<0 || value>999) return;
    for(int i=0;i<3;++i) {
        if(i==2 && suppress_hundreds && value==0) break;
        segment_digit(b,top,weight,value%10);
        value/=10; weight*=2;
    }
}
inline Frame panel_frame(std::uint8_t seq,const Values &v) {
    auto b=altitude_frame(seq,v[ALT]);
    three_digits(b,v[HDG],54,16);
    three_digits(b,v[IAS],53,1,true);
    three_digits(b,v[CRS_L],53,32);
    three_digits(b,v[CRS_R],56,16);
    if(v[VS]!=unavailable && v[VS]>=-9999 && v[VS]<=9999) {
        const int vs=v[VS];
        if(vs!=0) b[31]|=16;
        if(vs>0) { b[40]|=128; b[44]|=128; }
        int n=std::abs(vs);
        for(int i=0;i<4;++i) {
            if(i>0 && n==0 && (i!=1 || vs!=0)) break;
            segment_digit(b,55,1<<i,n%10);
            n/=10;
        }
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
struct Encoders {
    std::array<std::uint8_t,field_count> previous{};
    bool seeded=false;
    Values read(const std::uint8_t *b,std::size_t n) {
        Values delta{};
        if(!b || n<32 || b[0]!=1) return delta;
        // Zero-based hardware indices from the existing X-Plane PAP3 profiles.
        constexpr int down[]={23,21,19,38,17,25};
        constexpr int up[]  ={24,22,20,39,18,26};
        const auto pressed=[&](int bit){return (b[1+bit/8]>>(bit%8))&1u;};
        for(std::size_t i=0;i<field_count;++i) {
            const auto now=static_cast<std::uint8_t>(pressed(down[i])|(pressed(up[i])<<1));
            const auto rise=now&~previous[i];
            if(seeded) delta[i]=((rise&2)?1:0)-((rise&1)?1:0);
            previous[i]=now;
        }
        seeded=true;
        return delta;
    }
};

}
