#include "pap3_protocol.h"
#include "aerofly_messages.h"
#include <cassert>
#include <iostream>
int main() {
    using namespace pap3;
    auto b=init_frame(1);
    assert(b[0]==240 && b[3]==18 && b[4]==15 && b[5]==191);
    b=altitude_frame(2,12000);
    assert(b[3]==56 && b[55]==0xc0 && b[54]==0x03); // all three low digits zero, 2 and 1 lack segment a for 1
    assert((b[50]&4)!=0); // 1 has b segment
    auto blanked=altitude_frame(3,blank);
    for(int i=25;i<64;++i) assert(blanked[i]==0);
    assert(commit_frame(5)[39]==80);
    std::uint8_t seq=255; assert(next_sequence(seq)==255 && seq==1);
    Knob k; std::array<std::uint8_t,32> r{}; r[0]=1;
    assert(k.read(r.data(),r.size())==0);
    r[4]=2; assert(k.read(r.data(),r.size())==1); assert(k.read(r.data(),r.size())==0);
    r[4]=0; assert(k.read(r.data(),r.size())==0);
    r[4]=1; assert(k.read(r.data(),r.size())==-1);
    assert(af::to_feet(af::to_meters(12000))==12000);
    assert(af::to_feet(-1)==-1 && af::is737("b737_800") && !af::is737("a320"));
    std::array<tm_uint8,128> stream{}; tm_uint32 size=0,count=0;
    assert(!af::write_altitude(12000,stream.data(),64,size,count));
    assert(af::write_altitude(12000,stream.data(),stream.size(),size,count) && count==1);
    af::State s; s.receive(stream.data(),size,count);
    assert(s.altitude==12000 && s.new_altitude);
    s.receive(stream.data(),size-1,count); assert(!s.new_altitude);
    std::cout << "Protocol and SDK tests OK\n";
}
