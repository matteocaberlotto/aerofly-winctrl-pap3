#pragma once
#include "aerofly_messages.h"
#include <vector>
#include <initializer_list>

namespace mcp {
using Flag=tm_msg_flag;
struct Binding { const char *label; tm_string_hash id; Flag flag; };
inline constexpr Binding momentary[]={
    {"N1",tm_string_hash("Autopilot.Thrust"),Flag::Toggle},
    {"SPEED",tm_string_hash("Autopilot.Speed"),Flag::Toggle},
    {"VNAV",tm_string_hash("Autopilot.VerticalNavigation"),Flag::Toggle},
    {"LVL CHG",tm_string_hash("Autopilot.FlightLevelChange"),Flag::Toggle},
    {"HDG SEL",tm_string_hash("Autopilot.Heading"),Flag::Toggle},
    {"LNAV",tm_string_hash("Autopilot.ManagedHeading"),Flag::Toggle},
    {"VOR LOC",tm_string_hash("Autopilot.Localizer"),Flag::Toggle},
    {"APP",tm_string_hash("Autopilot.Approach"),Flag::Toggle},
    {"ALT HOLD",tm_string_hash("Autopilot.AltitudeHold"),Flag::Toggle},
    {"V/S",tm_string_hash("Autopilot.VerticalSpeed"),Flag::Toggle},
    {"CMD A",tm_string_hash("Autopilot.Master0"),Flag::Toggle},
    {"CWS A",tm_string_hash("Autopilot.ControlWheelSteering0"),Flag::Toggle},
    {"CMD B",tm_string_hash("Autopilot.Master1"),Flag::Toggle},
    {"CWS B",tm_string_hash("Autopilot.ControlWheelSteering1"),Flag::Toggle},
    {"C/O",tm_string_hash("Autopilot.UseMachNumber"),Flag::Toggle},
    {"SPD INTV",tm_string_hash("Autopilot.SpeedIntervention"),Flag::Toggle},
    {"ALT INTV",tm_string_hash("Autopilot.AltitudeIntervention"),Flag::Event}
};
inline constexpr Binding fd_l{"FD L",tm_string_hash("Autopilot.FlightDirector0"),Flag::Step};
inline constexpr Binding fd_r{"FD R",tm_string_hash("Autopilot.FlightDirector1"),Flag::Step};
inline constexpr Binding disconnect{"DISENGAGE",tm_string_hash("Autopilot.Disengage"),Flag::Event};
inline constexpr Binding at_arm{"A/T ARM",tm_string_hash("Autopilot.ThrottleArm"),Flag::Step};
// Classic has step-operated A/B selectors, unlike the MAX pushbuttons.
inline constexpr Binding classic_cmd_a{"CMD A",tm_string_hash("Autopilot.Master0"),Flag::Step};
inline constexpr Binding classic_cmd_b{"CMD B",tm_string_hash("Autopilot.Master1"),Flag::Step};
enum class Profile { Unsupported, Classic, Ng800, Ng900, Max9 };
inline Profile profile(const std::string &name) {
    if(name=="b737") return Profile::Classic;
    if(name=="b737_800") return Profile::Ng800;
    if(name=="b737_900") return Profile::Ng900;
    if(name=="b737_max9") return Profile::Max9;
    return Profile::Unsupported;
}
inline bool is_supported(const std::string &name) { return profile(name)!=Profile::Unsupported; }
inline const char *profile_name(Profile p) {
    switch(p) {
        case Profile::Classic: return "737 Classic";
        case Profile::Ng800: return "737-800 NG";
        case Profile::Ng900: return "737-900 NG";
        case Profile::Max9: return "737 MAX 9";
        default: return "unmapped";
    }
}
struct Action { int raw; bool pressed; };
struct Buttons {
    std::uint64_t prev=0;
    bool seeded=false;
    std::vector<Action> read(const std::uint8_t *b,std::size_t n) {
        std::vector<Action> actions;
        if(!b || n<32 || b[0]!=1) return actions;
        std::uint64_t now=0;
        for(int i=0;i<6;++i) now|=std::uint64_t(b[i+1])<<(8*i);
        const auto changed=now^prev;
        if(seeded) for(int bit=0;bit<48;++bit) {
            const auto mask=std::uint64_t(1)<<bit;
            if(!(changed&mask)) continue;
            const bool on=(now&mask)!=0;
            // Do not generate actions from rotary pulses or spring-back.
            if((bit<=16 && on) || bit==27 || bit==29 ||
                (bit>=31 && bit<=37 && on) || (bit==40 && on))
                actions.push_back({bit,on});
        }
        seeded=true; prev=now; return actions;
    }
};
inline bool one_of(const std::string &v,std::initializer_list<const char*> names) {
    for(auto name:names) if(v==name) return true;
    return false;
}
// -1 unknown, 0 disarmed, 1 armed/engaged. Mode strings are telemetry,
// never inferred from button presses. The standard A/T switch is momentary.
inline int throttle_armed(const af::State &s) {
    if(s.ap_flags[1]==1) return 1;
    if(!s.ap_mode_seen[4]) return -1;
    const auto &v=s.ap_modes[4];
    if(one_of(v,{"","OFF","DISARM","DISARMED"})) return 0;
    if(one_of(v,{"ARM","SPD","SPEED","MCP SPD","FMC SPD","N1","THR","THR HLD","THR HOLD","RETARD","IDLE","HOLD"})) return 1;
    return -1;
}
struct Command { const Binding *binding=nullptr; double value=1.0; };
inline Command command(Action a,const af::State &s) {
    const auto p=profile(s.aircraft);
    if(p==Profile::Unsupported) return {};
    if(a.raw>=0 && a.raw<17 && a.pressed) {
        if(p==Profile::Classic) {
            // The Classic inventory exposes EPR/FMS through the same Thrust/
            // VerticalNavigation identifiers used by N1/VNAV. Master A/B are
            // signed-step controls: +1 is the actual virtual-control direction.
            // Use the disconnect bar to disengage; no per-channel state exists.
            if(a.raw==10) return {&classic_cmd_a,1};
            if(a.raw==12) return {&classic_cmd_b,1};
            // No separate CWS or intervention commands in the Classic inventory.
            if(a.raw==11 || a.raw==13 || a.raw==15 || a.raw==16) return {};
        }
        return {&momentary[a.raw],1};
    }
    // Same physical polarity as our validated FlightGear profile (raw high = ON).
    if(a.raw==27) return {&fd_l,a.pressed?1.0:-1.0};
    if(a.raw==29) return {&fd_r,a.pressed?1.0:-1.0};
    if(a.raw==32 && a.pressed) return {&disconnect,1};
    if(a.raw==40 && a.pressed) {
        const auto armed=throttle_armed(s);
        if(armed>=0) return {&at_arm,armed?-1.0:1.0};
    }
    return {};
}
inline bool write_command(Command c,tm_uint8 *out,tm_uint32 cap,tm_uint32 &size,tm_uint32 &count) {
    if(!c.binding || !out) return false;
    tm_external_message msg(c.binding->id,tm_msg_data_type::Double,c.binding->flag,
        tm_msg_access::ReadWrite,tm_msg_unit::None);
    msg.SetValue(c.value);
    if(size>cap || msg.GetSize()>cap-size) return false;
    msg.AddToByteStream(out,size,count);
    return true;
}
inline constexpr unsigned first_led=3,last_led=19;
using LedMask=std::uint32_t;
inline constexpr LedMask led(unsigned n) { return LedMask(1)<<n; }
inline LedMask feedback(const af::State &s) {
    if(!is_supported(s.aircraft)) return 0;
    LedMask mask=0;
    const auto &lat=s.ap_modes[0], &armedlat=s.ap_modes[1], &armedvert=s.ap_modes[2],
        &armedapp=s.ap_modes[3], &at=s.ap_modes[4], &vert=s.vertical_mode;
    auto lateral=[&](std::initializer_list<const char*> labels) {
        return one_of(lat,labels)||one_of(armedlat,labels);
    };
    auto vertical=[&](std::initializer_list<const char*> labels) {
        return one_of(vert,labels)||one_of(armedvert,labels);
    };
    if(one_of(at,{"N1","THR","THR HLD","THR HOLD"})) mask|=led(3);
    if(one_of(at,{"SPD","SPEED","MCP SPD","FMC SPD"})) mask|=led(4);
    if(vertical({"VNAV","VNAV SPD","VNAV PTH","VNAV ALT"})) mask|=led(5);
    if(vertical({"FLCH","LVL CHG","LEVEL CHANGE"})) mask|=led(6);
    if(lateral({"HDG","HDG SEL"})) mask|=led(7);
    if(lateral({"LNAV"})) mask|=led(8);
    const bool approach=one_of(armedapp,{"APP","APPROACH","LOC","GS","G/S"}) ||
        vertical({"GS","G/S","GLIDESLOPE","FLARE"}) || lateral({"APP","APPROACH"});
    if(!approach && lateral({"VOR","LOC","VOR LOC","VOR/LOC"})) mask|=led(9);
    if(approach) mask|=led(10);
    if(vert=="HOLD" || vertical({"ALT","ALT HOLD","ALT HLD"})) mask|=led(11);
    if(vertical({"VS","V/S"})) mask|=led(12);
    if(throttle_armed(s)==1) mask|=led(17);
    // The exposed SDK flag is aggregate AP engagement, not a channel state.
    // Use CMD A as the provisional generic AP indicator. It clears with
    // simulator disengagement (including disconnection from the virtual MCP).
    if(s.ap_flags[0]==1) mask|=led(13);
    // CMD B, CWS and FD have no independently verified feedback yet.
    return mask;
}
inline std::array<std::uint8_t,14> led_report(unsigned channel,std::uint8_t value) {
    return {2,15,191,0,0,3,73,static_cast<std::uint8_t>(channel),
        static_cast<std::uint8_t>(channel>=3?value!=0:value),0,0,0,0,0};
}
}
