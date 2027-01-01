#pragma once
#include "tm_external_message.h"
#include <cmath>
#include <cstring>
#include <algorithm>
#include <string>

namespace af {
inline constexpr double meters_per_foot=0.3048;
inline int to_feet(double m) {
    if(!std::isfinite(m) || m<0 || m>99999*meters_per_foot) return -1;
    return static_cast<int>(std::lround(m/meters_per_foot));
}
inline constexpr double to_meters(int ft) { return ft*meters_per_foot; }
inline bool is737(std::string name) { return name.find("737")!=std::string::npos; }
inline constexpr tm_string_hash aircraft_id("Aircraft.Name");
inline constexpr tm_string_hash alt_id("Autopilot.SelectedAltitude");
struct State {
    std::string aircraft;
    int altitude=-1;
    bool new_altitude=false;
    bool new_aircraft=false;
    void receive(const tm_uint8 *data, tm_uint32 size, tm_uint32 count) {
        new_altitude=new_aircraft=false;
        if(!data) return;
        // Parse and validate message boundaries before using SDK parser.
        tm_uint32 p=0; int found=-1; bool have_alt=false;
        for(tm_uint32 i=0;i<count && p<=size && size-p>=sizeof(tm_msg_header);++i) {
            auto hpos=p;
            const auto h=tm_external_message::GetHeaderFromByteStream(data,hpos);
            if(h.Magic!=tm_msg_header::TM_MSG_HEADER_MAGIC_COOKIE ||
               h.MessageSize<sizeof(tm_msg_header) || h.MessageSize>tm_external_message::GetMaxSize() ||
               h.MessageSize>size-p) break;
            auto msg=tm_external_message::GetFromByteStream(data,p);
            if(msg.GetID()==aircraft_id.GetHash() && msg.GetDataType()==tm_msg_data_type::String &&
               msg.GetDataSize()>=sizeof(tm_chartype)) {
                std::string next=msg.GetString().c_str();
                if(next!=aircraft) { aircraft=next; altitude=-1; new_aircraft=true; }
            } else if(msg.GetID()==alt_id.GetHash() && msg.GetDataType()==tm_msg_data_type::Double &&
                      msg.GetDataSize()==sizeof(double)) {
                found=to_feet(msg.GetDouble()); have_alt=true;
            }
        }
        if(have_alt) { altitude=found; new_altitude=true; }
    }
};
inline bool write_altitude(int ft, tm_uint8 *out, tm_uint32 cap, tm_uint32 &size, tm_uint32 &count) {
    if(!out || ft<0 || ft>99999) return false;
    tm_external_message m(alt_id, tm_msg_data_type::Double, tm_msg_flag::Value,
                          tm_msg_access::ReadWrite, tm_msg_unit::Meter);
    m.SetValue(to_meters(ft));
    if(size>cap || m.GetSize()>cap-size) return false;
    m.AddToByteStream(out,size,count); return true;
}
}
