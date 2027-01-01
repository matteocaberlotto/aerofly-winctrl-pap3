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
    r[4]=1; assert(k.read(r.data(),r.size())==1); assert(k.read(r.data(),r.size())==0);
    r[4]=0; assert(k.read(r.data(),r.size())==0);
    r[3]=0x80; assert(k.read(r.data(),r.size())==-1);
    assert(k.read(r.data(),r.size())==0);
    r[3]=0; assert(k.read(r.data(),r.size())==0);
    r[4]=2; assert(k.read(r.data(),r.size())==0); // adjacent CRS rotary bit
    r[4]=0; assert(k.read(r.data(),r.size())==0);
    r[3]=0x40; assert(k.read(r.data(),r.size())==0); // adjacent HDG bit
    r[3]=0; r[4]=1; assert(k.read(r.data(),r.size())==1);
    assert(af::to_feet(af::to_meters(12000))==12000);
    assert(af::to_feet(-1)==-1 && af::is737("b737_800") && !af::is737("a320"));
    std::array<tm_uint8,128> stream{}; tm_uint32 size=0,count=0;
    assert(!af::write_altitude(12000,stream.data(),64,size,count));
    assert(af::write_altitude(12000,stream.data(),stream.size(),size,count) && count==1);
    af::State s; s.receive(stream.data(),size,count);
    assert(s.altitude==12000 && s.new_altitude);
    s.receive(stream.data(),size-1,count); assert(!s.new_altitude);
    // Build a wire-format aircraft message independently of SDK string conversion.
    std::array<tm_uint8,512> rx{};
    tm_msg_header header(af::aircraft_id,tm_msg_data_type::String8,
                         tm_msg_flag_set{tm_msg_flag::Value},tm_msg_access::Read,tm_msg_unit::None);
    const char id[]="b737_800";
    header.MessageSize=sizeof(header)+sizeof(id);
    std::memcpy(rx.data(),&header,sizeof(header));
    std::memcpy(rx.data()+sizeof(header),id,sizeof(id));
    auto stats=s.receive(rx.data(),header.MessageSize,1);
    assert(stats.parsed==1 && stats.aircraft_messages==1 && !stats.error);
    assert(s.aircraft=="b737_800" && s.new_aircraft && s.altitude==-1);
    const tm_chartype wide[]={'b','7','3','7','9','0','0',0};
    header.DataType=tm_msg_data_type::String;
    header.MessageSize=sizeof(header)+sizeof(wide);
    std::memcpy(rx.data(),&header,sizeof(header));
    std::memcpy(rx.data()+sizeof(header),wide,sizeof(wide));
    stats=s.receive(rx.data(),header.MessageSize,1);
    assert(s.aircraft=="b737900" && stats.aircraft_type==static_cast<unsigned>(tm_msg_data_type::String));
    tm_msg_header unknown;
    unknown.MessageSize=sizeof(unknown)+100;
    std::memcpy(rx.data(),&unknown,sizeof(unknown));
    std::memcpy(rx.data()+unknown.MessageSize,stream.data(),size);
    stats=s.receive(rx.data(),unknown.MessageSize+size,2);
    assert(!stats.error && stats.parsed==2 && stats.altitude_decoded && s.altitude==12000);
    unknown.Magic=0;
    std::memcpy(rx.data(),&unknown,sizeof(unknown));
    stats=s.receive(rx.data(),unknown.MessageSize+size,2);
    assert(stats.error && stats.parsed==0);
    std::cout << "Protocol and SDK tests OK\n";
}
