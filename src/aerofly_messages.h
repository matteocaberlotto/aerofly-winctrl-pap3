#pragma once
#include "tm_external_message.h"
#include "pap3_protocol.h"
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
inline constexpr double pi=3.14159265358979323846;
inline constexpr double meters_per_knot_second=1852.0/3600.0;
inline constexpr double meters_per_fpm_second=0.3048/60.0;
struct Binding { tm_string_hash id; tm_msg_unit unit; };
inline constexpr Binding bindings[]={
    {alt_id,tm_msg_unit::Meter},
    {tm_string_hash("Autopilot.SelectedHeading"),tm_msg_unit::Radiant},
    {tm_string_hash("Autopilot.SelectedAirspeed"),tm_msg_unit::MeterPerSecond},
    {tm_string_hash("Autopilot.SelectedVerticalSpeed"),tm_msg_unit::MeterPerSecond},
    {tm_string_hash("Navigation.SelectedCourse1"),tm_msg_unit::Radiant},
    {tm_string_hash("Navigation.SelectedCourse2"),tm_msg_unit::Radiant}
};
inline constexpr tm_string_hash mach_id("Autopilot.UseMachNumber");
inline constexpr tm_string_hash vertical_mode_id("Autopilot.ActiveVerticalMode");
inline int angle360(long long value) { return static_cast<int>((value%360+360)%360); }
inline int decode(pap3::Field field,double raw) {
    if(!std::isfinite(raw)) return pap3::unavailable;
    switch(field) {
        case pap3::ALT: {int v=to_feet(raw); return v<0?pap3::unavailable:v;}
        case pap3::HDG: case pap3::CRS_L: case pap3::CRS_R:
            // Aerofly uses east zero and counterclockwise positive; MCP uses north and clockwise.
            return angle360(90-std::llround(std::fmod(raw,2*pi)*180/pi));
        case pap3::IAS:
            return raw>=0 && raw<=999*meters_per_knot_second ?
                static_cast<int>(std::lround(raw/meters_per_knot_second)):pap3::unavailable;
        case pap3::VS:
            return std::abs(raw)<=9999*meters_per_fpm_second ?
                static_cast<int>(std::lround(raw/meters_per_fpm_second)):pap3::unavailable;
        default: return pap3::unavailable;
    }
}
inline double encode(pap3::Field field,int value) {
    switch(field) {
        case pap3::ALT: return to_meters(value);
        case pap3::HDG: case pap3::CRS_L: case pap3::CRS_R:
            // Inverse of decode. Keep the same [0,2pi) outgoing range used in alpha1.
            return angle360(90-static_cast<long long>(value))*pi/180;
        case pap3::IAS: return value*meters_per_knot_second;
        case pap3::VS: return value*meters_per_fpm_second;
        default: return 0;
    }
}
inline int target_for(pap3::Field field,int base,int delta) {
    if(base==pap3::unavailable) return base;
    const auto sum=static_cast<long long>(base)+static_cast<long long>(delta)*
        ((field==pap3::ALT || field==pap3::VS)?100:1);
    switch(field) {
        case pap3::ALT: return static_cast<int>(std::clamp<long long>(sum,0,50000));
        case pap3::VS: return static_cast<int>(std::clamp<long long>(sum,-9900,9900));
        case pap3::IAS: return static_cast<int>(std::clamp<long long>(sum,0,999));
        case pap3::HDG: case pap3::CRS_L: case pap3::CRS_R: return angle360(sum);
        default: return base;
    }
}
// SDK read-only mode telemetry for the 0.3.0 binding survey.
inline constexpr const char *mode_names[]={"ActiveLateralMode","ArmedLateralMode","ArmedVerticalMode","ArmedApproachMode","ActiveAutoThrottleMode"};
inline constexpr tm_string_hash mode_ids[]={
    tm_string_hash("Autopilot.ActiveLateralMode"),tm_string_hash("Autopilot.ArmedLateralMode"),
    tm_string_hash("Autopilot.ArmedVerticalMode"),tm_string_hash("Autopilot.ArmedApproachMode"),
    tm_string_hash("Autopilot.ActiveAutoThrottleMode")};
inline constexpr const char *flag_names[]={"Engaged","ThrottleEngaged","SpeedManaged"};
inline constexpr tm_string_hash flag_ids[]={
    tm_string_hash("Autopilot.Engaged"),tm_string_hash("Autopilot.ThrottleEngaged"),
    tm_string_hash("Autopilot.SpeedManaged")};
struct ReceiveStats {
    tm_uint32 parsed=0, aircraft_messages=0, altitude_messages=0;
    std::array<tm_uint32,pap3::field_count> field_messages{};
    std::array<double,pap3::field_count> raw{};
    std::array<bool,pap3::field_count> decoded{};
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
    pap3::Values values=pap3::empty_values();
    bool mach=false;
    bool mach_known=false;
    std::string vertical_mode;
    std::array<std::string,5> ap_modes{};
    std::array<bool,5> ap_mode_seen{};
    std::array<int,3> ap_flags{{-1,-1,-1}};
    bool new_altitude=false;
    bool new_aircraft=false;
    ReceiveStats receive(const tm_uint8 *data, tm_uint32 size, tm_uint32 count) {
        new_altitude=new_aircraft=false;
        ReceiveStats stats;
        if(!data) { if(size || count) stats.error="null buffer"; return stats; }
        tm_uint32 p=0;
        pap3::Values found=pap3::empty_values();
        std::array<bool,pap3::field_count> have{};
        bool have_mach=false, found_mach=false;
        bool have_mode=false; std::string found_mode;
        std::array<std::string,5> found_modes{};
        std::array<bool,5> have_modes{};
        std::array<int,3> found_flags{{-1,-1,-1}};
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
                    if(next!=aircraft) { aircraft=next; values=pap3::empty_values(); mach=false; mach_known=false; vertical_mode.clear(); ap_modes={}; ap_mode_seen={}; ap_flags={{-1,-1,-1}}; new_aircraft=true; }
                }
            } else if(h.MessageID==mach_id.GetHash() && h.DataType==tm_msg_data_type::Double && n==sizeof(double)) {
                double value=0; std::memcpy(&value,payload,sizeof value);
                if(std::isfinite(value)) { found_mach=value>0.5; have_mach=true; }
            } else if(h.MessageID==vertical_mode_id.GetHash()) {
                if(h.DataType==tm_msg_data_type::String || h.DataType==tm_msg_data_type::String8) {
                    found_mode=aircraft_name(payload,n,h.DataType); have_mode=true;
                }
            } else {
                for(std::size_t m=0;m<5;++m) {
                    if(h.MessageID==mode_ids[m].GetHash() &&
                      (h.DataType==tm_msg_data_type::String || h.DataType==tm_msg_data_type::String8)) {
                        found_modes[m]=aircraft_name(payload,n,h.DataType); have_modes[m]=true;
                    }
                }
                for(std::size_t m=0;m<3;++m) {
                    if(h.MessageID==flag_ids[m].GetHash() && h.DataType==tm_msg_data_type::Double && n==sizeof(double)) {
                        double value=0; std::memcpy(&value,payload,sizeof value);
                        if(std::isfinite(value)) found_flags[m]=value>0.5?1:0;
                    }
                }
                for(std::size_t f=0;f<pap3::field_count;++f) {
                    if(h.MessageID!=bindings[f].id.GetHash()) continue;
                    ++stats.field_messages[f];
                    if(f==pap3::ALT) {
                        ++stats.altitude_messages; stats.altitude_type=static_cast<tm_uint32>(h.DataType); stats.altitude_bytes=n;
                    }
                    if(h.DataType==tm_msg_data_type::Double && n==sizeof(double)) {
                        double value=0; std::memcpy(&value,payload,sizeof value);
                        stats.raw[f]=value; stats.decoded[f]=true;
                        found[f]=decode(static_cast<pap3::Field>(f),value); have[f]=true;
                        if(f==pap3::ALT) {stats.altitude_raw=value; stats.altitude_decoded=true;}
                    }
                    break;
                }
            }
            p+=h.MessageSize;
        }
        for(std::size_t f=0;f<pap3::field_count;++f)
            if(have[f]) values[f]=found[f];
        new_altitude=have[pap3::ALT];
        if(have_mach) { mach=found_mach; mach_known=true; }
        if(have_mode) vertical_mode=found_mode;
        for(std::size_t m=0;m<5;++m) if(have_modes[m]) {ap_modes[m]=found_modes[m]; ap_mode_seen[m]=true;}
        for(std::size_t m=0;m<3;++m) if(found_flags[m]>=0) ap_flags[m]=found_flags[m];
        return stats;
    }
};
inline bool write_value(pap3::Field field,int value,tm_uint8 *out,tm_uint32 cap,tm_uint32 &size,tm_uint32 &count) {
    if(!out || field>=pap3::field_count || value==pap3::unavailable) return false;
    tm_external_message m(bindings[field].id,tm_msg_data_type::Double,tm_msg_flag::Value,
                          tm_msg_access::ReadWrite,bindings[field].unit);
    m.SetValue(encode(field,value));
    if(size>cap || m.GetSize()>cap-size) return false;
    m.AddToByteStream(out,size,count); return true;
}
inline bool write_altitude(int ft,tm_uint8 *out,tm_uint32 cap,tm_uint32 &size,tm_uint32 &count) {
    return ft>=0 && ft<=99999 && write_value(pap3::ALT,ft,out,cap,size,count);
}
}
