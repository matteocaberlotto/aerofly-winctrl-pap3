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
struct ReceiveStats {
    tm_uint32 parsed=0, aircraft_messages=0, altitude_messages=0;
    tm_uint32 aircraft_type=0, altitude_type=0;
    tm_uint32 aircraft_bytes=0, altitude_bytes=0;
    tm_uint32 error_offset=0;
    const char *error=nullptr;
    tm_msg_header problem_header{};
    double altitude_raw=0;
    bool altitude_decoded=false;
    tm_msg_header first_header{};
    bool has_first=false;
};
inline std::string aircraft_name(const tm_uint8 *data, tm_uint32 n, tm_msg_data_type type) {
    std::string name;
    if(type==tm_msg_data_type::String8) {
        for(tm_uint32 i=0;i<n && i<255 && data[i];++i) name+=static_cast<char>(data[i]);
    } else if(type==tm_msg_data_type::String) {
        for(tm_uint32 i=0;i+sizeof(tm_chartype)<=n && name.size()<255;i+=sizeof(tm_chartype)) {
            tm_chartype c=0; std::memcpy(&c,data+i,sizeof c);
            if(!c) break;
            name+=c<128?static_cast<char>(c):'?';
        }
    }
    return name;
}
struct State {
    std::string aircraft;
    int altitude=-1;
    bool new_altitude=false;
    bool new_aircraft=false;
    ReceiveStats receive(const tm_uint8 *data, tm_uint32 size, tm_uint32 count) {
        new_altitude=new_aircraft=false;
        ReceiveStats stats;
        if(!data) { if(size || count) stats.error="null buffer"; return stats; }
        tm_uint32 p=0; int found=-1; bool have_alt=false;
        for(tm_uint32 i=0;i<count;++i) {
            if(p>size || size-p<sizeof(tm_msg_header)) {
                stats.error="truncated header"; stats.error_offset=p; break;
            }
            auto hpos=p;
            const auto h=tm_external_message::GetHeaderFromByteStream(data,hpos);
            if(!stats.has_first) { stats.has_first=true; stats.first_header=h; }
            if(h.Magic!=tm_msg_header::TM_MSG_HEADER_MAGIC_COOKIE ||
               h.MessageSize<sizeof(tm_msg_header) || h.MessageSize>size-p) {
                stats.error="invalid header"; stats.problem_header=h; stats.error_offset=p; break;
            }
            // Read only relevant payloads; skip unknown messages using the advertised
            // message size even if their payload is larger than SDK's fixed buffer.
            const auto n=static_cast<tm_uint32>(h.MessageSize-sizeof(tm_msg_header));
            const auto *payload=data+hpos;
            ++stats.parsed;
            if(h.MessageID==aircraft_id.GetHash()) {
                ++stats.aircraft_messages; stats.aircraft_type=static_cast<tm_uint32>(h.DataType); stats.aircraft_bytes=n;
                if((h.DataType==tm_msg_data_type::String && n>=sizeof(tm_chartype)) ||
                   (h.DataType==tm_msg_data_type::String8 && n>=1)) {
                    auto next=aircraft_name(payload,n,h.DataType);
                    if(next!=aircraft) { aircraft=next; altitude=-1; new_aircraft=true; }
                }
            } else if(h.MessageID==alt_id.GetHash()) {
                ++stats.altitude_messages; stats.altitude_type=static_cast<tm_uint32>(h.DataType); stats.altitude_bytes=n;
                if(h.DataType==tm_msg_data_type::Double && n==sizeof(double)) {
                    double value=0; std::memcpy(&value,payload,sizeof value);
                    stats.altitude_raw=value; stats.altitude_decoded=true;
                    found=to_feet(value); have_alt=true;
                }
            }
            p+=h.MessageSize;
        }
        if(have_alt) { altitude=found; new_altitude=true; }
        return stats;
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
