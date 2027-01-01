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
enum class Profile { Unsupported, Classic, Ng800, Ng900, Max9, A319, A320, A320Neo, A321, A321Xlr, A330, A350, A380, B777ER, B777F, B787, B7879, B747, Crj900, C172, B58, C90Gtx };
inline Profile profile(const std::string &name) {
    if(name=="b737") return Profile::Classic;
    if(name=="b737_800") return Profile::Ng800;
    if(name=="b737_900") return Profile::Ng900;
    if(name=="b737_max9") return Profile::Max9;
    if(name=="a319") return Profile::A319;
    if(name=="a320") return Profile::A320;
    if(name=="a320_neo") return Profile::A320Neo;
    if(name=="a321") return Profile::A321;
    if(name=="a321_xlr") return Profile::A321Xlr;
    if(name=="a330_300") return Profile::A330;
    if(name=="a350_1000") return Profile::A350;
    if(name=="a380") return Profile::A380;
    if(name=="b777_300er") return Profile::B777ER;
    if(name=="b777f") return Profile::B777F;
    if(name=="b787") return Profile::B787;
    if(name=="b787_9") return Profile::B7879;
    if(name=="b747") return Profile::B747;
    if(name=="crj900") return Profile::Crj900;
    if(name=="c172") return Profile::C172;
    if(name=="b58") return Profile::B58;
    if(name=="c90gtx") return Profile::C90Gtx;
    return Profile::Unsupported;
}
inline bool is_supported(const std::string &name) { return profile(name)!=Profile::Unsupported; }
inline const char *profile_name(Profile p) {
    switch(p) {
        case Profile::Classic: return "737 Classic";
        case Profile::Ng800: return "737-800 NG";
        case Profile::Ng900: return "737-900 NG";
        case Profile::Max9: return "737 MAX 9";
        case Profile::A319: return "A319";
        case Profile::A320: return "A320";
        case Profile::A320Neo: return "A320neo";
        case Profile::A321: return "A321";
        case Profile::A321Xlr: return "A321XLR";
        case Profile::A330: return "A330-300";
        case Profile::A350: return "A350-1000";
        case Profile::A380: return "A380";
        case Profile::B777ER: return "777-300ER";
        case Profile::B777F: return "777F";
        case Profile::B787: return "787";
        case Profile::B7879: return "787-9";
        case Profile::B747: return "747";
        case Profile::Crj900: return "CRJ-900";
        case Profile::C172: return "Cessna 172";
        case Profile::B58: return "Baron B58";
        case Profile::C90Gtx: return "King Air C90 GTX";
        default: return "unmapped";
    }
}
inline bool is_airbus(Profile p) {
    return p==Profile::A319 || p==Profile::A320 || p==Profile::A320Neo ||
        p==Profile::A321 || p==Profile::A321Xlr || p==Profile::A330 || p==Profile::A350 || p==Profile::A380;
}
inline bool is_boeing_widebody(Profile p) {
    return p==Profile::B777ER || p==Profile::B777F || p==Profile::B787 || p==Profile::B7879 || p==Profile::B747;
}
inline bool shared_fd(Profile p) { return p==Profile::A350 || p==Profile::A380; }
inline bool native_hold(Profile p) { return p==Profile::A330 || shared_fd(p); }

namespace airbus {
inline constexpr Binding managed_speed{"N1 / SPD push",tm_string_hash("Autopilot.ManagedSpeed"),Flag::Event};
inline constexpr Binding selected_speed{"SPEED / SPD pull",tm_string_hash("Autopilot.Speed"),Flag::Event};
inline constexpr Binding managed_alt{"ALT push",tm_string_hash("Autopilot.ManagedAltitude"),Flag::Event};
inline constexpr Binding selected_alt{"LVL CHG / ALT pull",tm_string_hash("Autopilot.Altitude"),Flag::Event};
inline constexpr Binding selected_hdg{"HDG SEL / HDG pull",tm_string_hash("Autopilot.Heading"),Flag::Event};
inline constexpr Binding managed_hdg{"LNAV / HDG push",tm_string_hash("Autopilot.ManagedHeading"),Flag::Event};
inline constexpr Binding hold{"ALT HOLD",tm_string_hash("Autopilot.AltitudeHold"),Flag::Event};
inline constexpr Binding selected_vs{"V/S pull",tm_string_hash("Autopilot.VerticalSpeed"),Flag::Event};
inline constexpr Binding zero_vs{"CWS B / V/S push",tm_string_hash("Autopilot.SelectedVerticalSpeedZero"),Flag::Event};
inline constexpr Binding track{"CWS A / HDG TRK",tm_string_hash("Autopilot.UseTrackFlightPathAngle"),Flag::Toggle};
inline constexpr Binding ap1{"CMD A / AP1",tm_string_hash("Autopilot.Master0"),Flag::Event};
inline constexpr Binding ap2{"CMD B / AP2",tm_string_hash("Autopilot.Master1"),Flag::Event};
inline constexpr Binding ap1_toggle{"CMD A / AP1",tm_string_hash("Autopilot.Master0"),Flag::Toggle};
inline constexpr Binding ap2_toggle{"CMD B / AP2",tm_string_hash("Autopilot.Master1"),Flag::Toggle};
inline constexpr Binding fd1{"FD L",tm_string_hash("Autopilot.FlightDirector0"),Flag::Toggle};
inline constexpr Binding fd2{"FD R",tm_string_hash("Autopilot.FlightDirector1"),Flag::Toggle};
inline constexpr Binding fd_common{"FD (common)",tm_string_hash("Autopilot.FlightDirector"),Flag::Toggle};
inline constexpr Binding athr{"A/T ARM / A/THR",tm_string_hash("Autopilot.ThrottleArm"),Flag::Event};
inline constexpr Binding athr_toggle{"A/T ARM / A/THR",tm_string_hash("Autopilot.ThrottleArm"),Flag::Toggle};
inline constexpr Binding rotary[]={
    {"ALT step",tm_string_hash("Autopilot.SelectedAltitude"),Flag::Step},
    {"HDG step",tm_string_hash("Autopilot.SelectedHeading"),Flag::Step},
    {"SPD step",tm_string_hash("Autopilot.SelectedSpeed"),Flag::Step},
    {"V/S step",tm_string_hash("Autopilot.SelectedVerticalSpeed"),Flag::Step}
};
}
namespace widebody {
inline constexpr Binding thrust{"N1 / THR",tm_string_hash("Autopilot.Thrust"),Flag::Event};
inline constexpr Binding speed{"SPEED",tm_string_hash("Autopilot.Speed"),Flag::Event};
inline constexpr Binding flch{"LVL CHG / FLCH",tm_string_hash("Autopilot.FlightLevelChange"),Flag::Event};
inline constexpr Binding hdg{"HDG SEL",tm_string_hash("Autopilot.Heading"),Flag::Event};
inline constexpr Binding hold{"ALT HOLD",tm_string_hash("Autopilot.AltitudeHold"),Flag::Event};
inline constexpr Binding vs{"V/S",tm_string_hash("Autopilot.VerticalSpeed"),Flag::Event};
inline constexpr Binding ap1{"CMD A / AP1",tm_string_hash("Autopilot.Master"),Flag::Event};
inline constexpr Binding ap2{"CMD B / AP2",tm_string_hash("Autopilot.Master"),Flag::Event};
inline constexpr Binding heading_hold{"CWS A / HDG HOLD",tm_string_hash("Autopilot.HeadingHold"),Flag::Event};
inline constexpr Binding fpa{"CWS B / V/S FPA",tm_string_hash("Autopilot.UseFlightPathAngle"),Flag::Toggle};
// 747 has three independent native AP keys, not Master Event 1/2.
inline constexpr Binding ap_left{"CMD A / AP L",tm_string_hash("Autopilot.Master0"),Flag::Event};
inline constexpr Binding ap_center{"CWS B / AP C",tm_string_hash("Autopilot.Master1"),Flag::Event};
inline constexpr Binding ap_right{"CMD B / AP R",tm_string_hash("Autopilot.Master2"),Flag::Event};
}
namespace crj {
inline constexpr Binding speed{"SPEED / LVL CHG",tm_string_hash("Autopilot.FlightLevelChange"),Flag::Toggle};
inline constexpr Binding nav{"NAV",tm_string_hash("Autopilot.Navigation"),Flag::Toggle};
inline constexpr Binding master{"CMD A / AP",tm_string_hash("Autopilot.Master"),Flag::Toggle};
inline constexpr Binding fd1{"FD L",tm_string_hash("Autopilot.FlightDirector0"),Flag::Event};
inline constexpr Binding fd2{"FD R",tm_string_hash("Autopilot.FlightDirector1"),Flag::Event};
inline constexpr Binding cpl{"CWS A / CPL",tm_string_hash("Autopilot.NavigationSourceTransfer"),Flag::Toggle};
inline constexpr Binding bc{"CWS B / BC",tm_string_hash("Autopilot.BackCourse"),Flag::Toggle};
inline constexpr Binding cancel_alt{"ALT INTV / altitude alert cancel",tm_string_hash("Autopilot.CancelAltitudeAlert"),Flag::Event};
inline constexpr Binding pitch_wheel{"V/S / pitch wheel",tm_string_hash("Autopilot.SelectedChange"),Flag::Step};
}
namespace c172 {
inline constexpr Binding master{"CMD A / AP",tm_string_hash("Autopilot.Master"),Flag::Event};
inline constexpr Binding arm{"LVL CHG / ALT INTV / ARM",tm_string_hash("Autopilot.ARM"),Flag::Event};
inline constexpr Binding heading{"HDG SEL / HDG",tm_string_hash("Autopilot.Heading"),Flag::Event};
inline constexpr Binding nav{"NAV",tm_string_hash("Autopilot.Navigation"),Flag::Event};
inline constexpr Binding approach{"APP / APR",tm_string_hash("Autopilot.Approach"),Flag::Event};
inline constexpr Binding hold{"ALT HOLD / ALT",tm_string_hash("Autopilot.AltitudeHold"),Flag::Event};
inline constexpr Binding vs{"V/S",tm_string_hash("Autopilot.VerticalSpeed"),Flag::Event};
inline constexpr Binding rev{"CWS B / REV",tm_string_hash("Autopilot.REV"),Flag::Event};
inline constexpr Binding vertical{"V/S UP/DN",tm_string_hash("Autopilot.Vertical"),Flag::Step};
inline constexpr Binding course1{"CRS L / NAV1 OBS",tm_string_hash("Navigation.SelectedCourse1"),Flag::Step};
inline constexpr Binding course2{"CRS R / NAV2 OBS",tm_string_hash("Navigation.SelectedCourse2"),Flag::Step};
inline constexpr unsigned rotary_mask=(1u<<pap3::ALT)|(1u<<pap3::HDG)|(1u<<pap3::VS)|
    (1u<<pap3::CRS_L)|(1u<<pap3::CRS_R);
}
namespace b58 {
inline constexpr Binding arm{"LVL CHG / ALT INTV / ARM",tm_string_hash("Autopilot.ARM"),Flag::Toggle};
inline constexpr Binding nav{"NAV",tm_string_hash("Autopilot.Navigation"),Flag::Toggle};
inline constexpr Binding rev{"CWS B / REV",tm_string_hash("Autopilot.REV"),Flag::Toggle};
inline constexpr Binding fd{"FD L / FD",tm_string_hash("Autopilot.FlightDirector"),Flag::Toggle};
inline constexpr Binding yd{"CWS A / YD",tm_string_hash("Autopilot.YawDamper"),Flag::Toggle};
}
namespace c90 {
inline constexpr Binding flc{"SPEED / LVL CHG / FLC",tm_string_hash("Autopilot.FlightLevelChange"),Flag::Toggle};
inline constexpr Binding nav{"NAV",tm_string_hash("Autopilot.Navigation"),Flag::Toggle};
inline constexpr Binding cpl{"CWS A / CPL",tm_string_hash("Autopilot.NavigationSourceTransfer"),Flag::Toggle};
inline constexpr Binding yd{"CWS B / YD",tm_string_hash("Autopilot.YawDamper"),Flag::Toggle};
inline constexpr Binding arm{"ALT INTV / ARM",tm_string_hash("Autopilot.AltitudeArm"),Flag::Toggle};
inline constexpr Binding pitch_wheel{"V/S / pitch wheel",tm_string_hash("Autopilot.SelectedChange"),Flag::Step};
inline constexpr Binding course1{"CRS L / pilot OBS",tm_string_hash("Navigation.SelectedCoursePilot"),Flag::Step};
inline constexpr Binding course2{"CRS R / copilot OBS",tm_string_hash("Navigation.SelectedCourseCopilot"),Flag::Step};
}
inline unsigned relative_mask(Profile p) {
    if(p==Profile::B58) return c172::rotary_mask;
    if(p==Profile::C90Gtx) return (1u<<pap3::field_count)-1u;
    if(p==Profile::C172) return c172::rotary_mask;
    // CRJ native per-side course steps were not reflected in SDK readback.
    // Try the same absolute course messages as the other profiles.
    if(p==Profile::Crj900) return 0x0fu;
    return (is_airbus(p)||is_boeing_widebody(p))?0x0fu:0u;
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
    if(is_boeing_widebody(profile(s.aircraft)) && one_of(v,{"THR REF","THR REF MODE","MACH","MCP MACH","FMC MACH"})) return 1;
    return -1;
}
struct Command { const Binding *binding=nullptr; double value=1.0; };
inline Command airbus_command(Action a,Profile p) {
    // Match the FlightGear PAP3-to-FCU layout; use the actual TMD qualifiers.
    using namespace airbus;
    if(a.raw==27) return {shared_fd(p)?&fd_common:&fd1,1};
    if(a.raw==29) return {shared_fd(p)?nullptr:&fd2,1};
    if(!a.pressed) return {};
    switch(a.raw) {
        case 0: return {&managed_speed,1};
        case 1: return {&selected_speed,1};
        case 2: return {&managed_alt,1};
        case 3: return {&selected_alt,1};
        case 4: return {&selected_hdg,1};
        case 5: return {&managed_hdg,1};
        case 6: return {&momentary[6],1};  // LOC toggle
        case 7: return {&momentary[7],1};  // APPR toggle
        case 8: return {native_hold(p)?&hold:&managed_alt,1};
        case 9: return {&selected_vs,1};
        case 10: return {shared_fd(p)?&ap1_toggle:&ap1,1};
        case 11: return {&track,1};
        case 12: return {shared_fd(p)?&ap2_toggle:&ap2,1};
        case 13: return {shared_fd(p)?nullptr:&zero_vs,1};
        case 14: return {&momentary[14],1};
        case 32: return {&disconnect,1};
        case 40: return {shared_fd(p)?&athr_toggle:&athr,1};
        default: return {};
    }
}
inline Command widebody_command(Action a,const af::State &s) {
    using namespace widebody;
    // 747/777/787 share FD/AT signed steps and normal Boeing mode names,
    // but several MCP keys specify Event rather than Toggle.
    const bool jumbo=profile(s.aircraft)==Profile::B747;
    if(a.raw==27) return {&fd_l,a.pressed?1.0:-1.0};
    if(a.raw==29) return {&fd_r,a.pressed?1.0:-1.0};
    if(!a.pressed) return {};
    switch(a.raw) {
        case 0: return {&thrust,1};
        case 1: return {&speed,1};
        case 3: return {&flch,1};
        case 4: return {&hdg,1};
        case 8: return {&hold,1};
        case 9: return {&vs,1};
        case 10: return {jumbo?&ap_left:&ap1,1};
        case 11: return {&heading_hold,1};
        case 12: return {jumbo?&ap_right:&ap2,jumbo?1.0:2.0};
        case 13: return {jumbo?&ap_center:&fpa,1};
        case 32: return {&disconnect,1};
        case 40: {
            const auto armed=throttle_armed(s);
            return armed>=0?Command{&at_arm,armed?-1.0:1.0}:Command{};
        }
        // Unchanged Toggle/Event qualifiers were checked in all inventories:
        // VNAV, LNAV, LOC, APP, C/O, SPD INTV and ALT INTV.
        case 2: case 5: case 6: case 7: case 14: case 15: case 16:
            return {&momentary[a.raw],1};
        default: return {};
    }
}
inline Command crj_command(Action a) {
    // The CRJ uses a single AP and native FD pushbuttons. The maintained
    // switches toggle on movement only; no initial FD state is assumed.
    if(a.raw==27) return {&crj::fd1,1};
    if(a.raw==29) return {&crj::fd2,1};
    if(!a.pressed) return {};
    switch(a.raw) {
        case 1: case 3: return {&crj::speed,1}; // both select the native SPEED mode
        case 4: case 7: case 8: case 9: case 14: return {&momentary[a.raw],1};
        case 5: case 6: return {&crj::nav,1}; // NAV uses the aircraft's selected source
        case 10: return {&crj::master,1};
        case 11: return {&crj::cpl,1};
        case 13: return {&crj::bc,1};
        case 16: return {&crj::cancel_alt,1};
        case 32: return {&disconnect,1};
        // N1/VNAV/CMD B/SPD INTV/A/T have no equivalent control.
        default: return {};
    }
}
inline Command c172_command(Action a) {
    if(!a.pressed) return {};
    switch(a.raw) {
        case 3: case 16: return {&c172::arm,1};
        case 4: return {&c172::heading,1};
        case 5: case 6: return {&c172::nav,1};
        case 7: return {&c172::approach,1};
        case 8: return {&c172::hold,1};
        case 9: return {&c172::vs,1};
        case 10: return {&c172::master,1};
        case 13: return {&c172::rev,1};
        // SDK-wide explicit disconnect event; does not depend on AP readback.
        case 32: return {&disconnect,1};
        default: return {}; // no FD, selected speed, second AP or autothrottle
    }
}
inline Command b58_command(Action a) {
    // One common FD, operated on changes of the physical left switch.
    if(a.raw==27) return {&b58::fd,1};
    if(!a.pressed) return {};
    switch(a.raw) {
        case 3: case 16: return {&b58::arm,1};
        case 4: return {&c172::heading,1}; // SDK Event, as on C172
        case 7: case 8: return {&momentary[a.raw],1};
        case 9: return {&c172::vs,1}; // SDK Event, as on the validated C172
        case 5: case 6: return {&b58::nav,1};
        case 10: return {&c172::master,1}; // SDK Event, validated on C172
        case 11: return {&b58::yd,1};
        case 13: return {&b58::rev,1};
        case 32: return {&disconnect,1};
        default: return {};
    }
}
inline Command c90_command(Action a) {
    if(a.raw==27) return {&crj::fd1,1};
    if(a.raw==29) return {&crj::fd2,1};
    if(!a.pressed) return {};
    switch(a.raw) {
        case 1: case 3: return {&c90::flc,1};
        case 2: case 4: case 7: case 8: case 9: case 14: return {&momentary[a.raw],1};
        case 5: case 6: return {&c90::nav,1};
        case 10: return {&c172::master,1}; // SDK Event, validated on C172
        case 11: return {&c90::cpl,1};
        case 13: return {&c90::yd,1};
        case 16: return {&c90::arm,1};
        case 32: return {&disconnect,1};
        default: return {};
    }
}
inline Command relative_step(Profile p,pap3::Field f,int sign) {
    if(f>=pap3::field_count || !(relative_mask(p)&(1u<<f)) || sign==0) return {};
    if(p==Profile::C172 || p==Profile::B58) {
        const double value=sign>0?1.0:-1.0;
        switch(f) {
            case pap3::ALT: return {&airbus::rotary[pap3::ALT],value};
            case pap3::HDG: return {&airbus::rotary[pap3::HDG],-value};
            case pap3::VS: return {&c172::vertical,value}; // native UP/DN buttons
            case pap3::CRS_L: return {&c172::course1,-value};
            case pap3::CRS_R: return {&c172::course2,-value};
            default: return {};
        }
    }
    if(p==Profile::C90Gtx) {
        const double value=sign>0?1.0:-1.0;
        switch(f) {
            case pap3::VS: return {&c90::pitch_wheel,-value}; // same native wheel as CRJ
            case pap3::CRS_L: return {&c90::course1,-value};
            case pap3::CRS_R: return {&c90::course2,-value};
            default: break; // ALT, HDG and IAS use the common native steps
        }
    }
    if(p==Profile::Crj900) {
        const double value=sign>0?1.0:-1.0;
        if(f==pap3::VS) return {&crj::pitch_wheel,-value}; // validated CRJ-specific polarity
    }
    // Hardware feedback indicates that both Airbus and Boeing widebody V/S need
    // positive Step for the PAP3 UP direction. Keep Airbus unchanged.
    const bool reverse=f==pap3::HDG;
    const double value=(sign>0?1.0:-1.0)*(reverse?-1.0:1.0);
    return {&airbus::rotary[f],value};
}
inline pap3::Values display_values(const af::State &s) {
    const auto p=profile(s.aircraft);
    auto v=(af::is737(s.aircraft)||is_supported(s.aircraft))?s.values:pap3::empty_values();
    if(s.mach || p==Profile::C172 || p==Profile::B58) v[pap3::IAS]=pap3::unavailable;
    // Explicit SDK managed-speed flag only; heading/VS window visibility
    // and numeric Mach/FPA are not exposed by the documented interface.
    if(is_airbus(p) && s.ap_flags[2]==1) v[pap3::IAS]=pap3::managed;
    return v;
}
inline Command command(Action a,const af::State &s) {
    const auto p=profile(s.aircraft);
    if(p==Profile::Unsupported) return {};
    if(is_airbus(p)) return airbus_command(a,p);
    if(is_boeing_widebody(p)) return widebody_command(a,s);
    if(p==Profile::Crj900) return crj_command(a);
    if(p==Profile::C172) return c172_command(a);
    if(p==Profile::B58) return b58_command(a);
    if(p==Profile::C90Gtx) return c90_command(a);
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
inline LedMask airbus_feedback(const af::State &s) {
    LedMask mask=0;
    const auto &lat=s.ap_modes[0], &armedlat=s.ap_modes[1], &armedvert=s.ap_modes[2],
        &armedapp=s.ap_modes[3], &at=s.ap_modes[4], &vert=s.vertical_mode;
    auto lateral=[&](std::initializer_list<const char*> names) {
        return one_of(lat,names)||one_of(armedlat,names);
    };
    auto vertical=[&](std::initializer_list<const char*> names) {
        return one_of(vert,names)||one_of(armedvert,names);
    };
    if(s.ap_flags[2]==1) mask|=led(3); // managed speed
    if(s.ap_flags[2]==0) mask|=led(4); // selected speed
    if(vertical({"CLB","DES","CLIMB","DESCENT","VNAV","VNAV SPD","VNAV PTH"})) mask|=led(5);
    if(vertical({"OP CLB","OP DES","OPEN CLIMB","OPEN DESCENT","FLCH","LVL CHG"})) mask|=led(6);
    if(lateral({"HDG","HDG SEL","TRK","TRACK"})) mask|=led(7);
    if(lateral({"NAV","LNAV"})) mask|=led(8);
    const bool app=one_of(armedapp,{"APP","APPR","APPROACH","LOC","GS","G/S","FINAL APP"}) ||
        vertical({"GS","G/S","GLIDESLOPE","FLARE","FINAL","FINAL APP"}) ||
        lateral({"APP","APPR","APPROACH"});
    if(!app && lateral({"LOC","VOR LOC","VOR/LOC"})) mask|=led(9);
    if(app) mask|=led(10);
    if(vertical({"HOLD","ALT","ALT*","ALT HOLD","ALT HLD","ALT CRZ"})) mask|=led(11);
    if(vertical({"VS","V/S","FPA"})) mask|=led(12);
    if(s.ap_flags[0]==1) mask|=led(13); // aggregate AP, not individual channel
    if(throttle_armed(s)==1 || one_of(at,{"MACH","THR CLB","THR IDLE","THR MCT","A/THR"})) mask|=led(17);
    return mask;
}
inline LedMask crj_feedback(const af::State &s) {
    LedMask mask=0;
    const auto &lat=s.ap_modes[0], &armedlat=s.ap_modes[1], &armedvert=s.ap_modes[2],
        &armedapp=s.ap_modes[3], &vert=s.vertical_mode;
    auto lateral=[&](std::initializer_list<const char*> names) {
        return one_of(lat,names)||one_of(armedlat,names);
    };
    auto vertical=[&](std::initializer_list<const char*> names) {
        return one_of(vert,names)||one_of(armedvert,names);
    };
    // SPEED on the CRJ is a vertical pitch mode, not autothrottle.
    if(vertical({"SPD","SPEED","IAS","MACH","FLC","FLCH","FLCH SPD","LVL CHG","CLB","DES"})) mask|=led(4)|led(6);
    if(lateral({"HDG","HDG SEL"})) mask|=led(7);
    if(lateral({"NAV","LNAV","FMS","GPS"})) mask|=led(8);
    const bool app=one_of(armedapp,{"APP","APPR","APPROACH","LOC","GS","G/S"}) ||
        vertical({"GS","G/S","GLIDESLOPE"}) || lateral({"APP","APPR","APPROACH"});
    if(!app && lateral({"LOC","VOR","VOR LOC","VOR/LOC"})) mask|=led(9);
    if(app) mask|=led(10);
    if(vertical({"HOLD","ALT","ALT HOLD","ALT HLD","ALT_CRZ"})) mask|=led(11);
    if(vertical({"VS","V/S"})) mask|=led(12);
    if(s.ap_flags[0]==1) mask|=led(13);
    if(lateral({"BC","B/C","BACK COURSE"})) mask|=led(16);
    return mask; // no autothrottle, second AP, or independently confirmed FD/CPL feedback
}
inline LedMask c172_feedback(const af::State &s) {
    LedMask mask=0;
    const auto &lat=s.ap_modes[0], &armedlat=s.ap_modes[1], &armedvert=s.ap_modes[2],
        &armedapp=s.ap_modes[3], &vert=s.vertical_mode;
    auto lateral=[&](std::initializer_list<const char*> names) {
        return one_of(lat,names)||one_of(armedlat,names);
    };
    // These are candidate SDK aliases, to be verified against runtime telemetry.
    if(lateral({"HDG","HDG SEL"})) mask|=led(7);
    if(lateral({"NAV","LNAV","GPS","FMS"})) mask|=led(8);
    const bool app=one_of(armedapp,{"APP","APR","APPR","APPROACH","LOC","GS","G/S"}) ||
        one_of(vert,{"GS","G/S","GLIDESLOPE"}) || lateral({"APP","APR","APPR","APPROACH"});
    const bool rev=lateral({"REV","BC","B/C","BACK COURSE","LOC BC"});
    if(!app && !rev && lateral({"LOC","VOR","VOR LOC","VOR/LOC"})) mask|=led(9);
    if(app && !rev) mask|=led(10);
    if(rev) mask|=led(16);
    if(one_of(armedvert,{"ALT","ALT_ARM","ALT ARM","ALT_CAPT","ALT CAPT","ARM"})) mask|=led(6);
    if(one_of(vert,{"HOLD","ALT","ALT HOLD","ALT HLD","ALT_CRZ"})) mask|=led(11);
    if(one_of(vert,{"VS","V/S"})) mask|=led(12);
    if(s.ap_flags[0]==1) mask|=led(13);
    return mask;
}
inline LedMask c90_feedback(const af::State &s) {
    LedMask mask=0;
    const auto &lat=s.ap_modes[0], &armedlat=s.ap_modes[1], &armedvert=s.ap_modes[2],
        &armedapp=s.ap_modes[3], &vert=s.vertical_mode;
    auto lateral=[&](std::initializer_list<const char*> names) {
        return one_of(lat,names)||one_of(armedlat,names);
    };
    auto vertical=[&](std::initializer_list<const char*> names) {
        return one_of(vert,names)||one_of(armedvert,names);
    };
    // These are candidate SDK aliases. FLC is pitch-based speed control.
    if(vertical({"VNAV","VNAV SPD","VNAV PTH","VNAV ALT","VPTH","VPATH"})) mask|=led(5);
    if(one_of(vert,{"FLC","FLCH","FLCH SPD","LVL CHG","SPD","SPEED","IAS","MACH","CLB","DES"})) mask|=led(4)|led(6);
    if(lateral({"HDG","HDG SEL"})) mask|=led(7);
    if(lateral({"NAV","LNAV","GPS","FMS"})) mask|=led(8);
    const bool app=one_of(armedapp,{"APP","APR","APPR","APPROACH","LOC","GS","G/S"}) ||
        one_of(vert,{"GS","G/S","GLIDESLOPE","GP","GLIDEPATH"}) || lateral({"APP","APR","APPR","APPROACH"});
    if(!app && lateral({"LOC","VOR","VOR LOC","VOR/LOC"})) mask|=led(9);
    if(app) mask|=led(10);
    if(one_of(vert,{"HOLD","ALT","ALT HOLD","ALT HLD","ALT_CRZ"})) mask|=led(11);
    if(one_of(vert,{"VS","V/S"})) mask|=led(12);
    if(s.ap_flags[0]==1) mask|=led(13);
    return mask; // no independent YD, CPL, FD or autothrottle feedback
}
inline LedMask feedback(const af::State &s) {
    const auto p=profile(s.aircraft);
    if(p==Profile::Unsupported) return 0;
    if(is_airbus(p)) return airbus_feedback(s);
    if(p==Profile::Crj900) return crj_feedback(s);
    if(p==Profile::C172 || p==Profile::B58) return c172_feedback(s);
    if(p==Profile::C90Gtx) return c90_feedback(s);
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
    // Extra FMA aliases are scoped to the new widebody profiles. They are
    // active mode indications, not inferred hardware selector/servo states.
    if(is_boeing_widebody(p)) {
        if(one_of(at,{"THR REF","THR REF MODE"})) mask|=led(3);
        if(one_of(at,{"MACH","MCP MACH","FMC MACH"})) mask|=led(4);
        if(vertical({"FLCH SPD","FLCH SPEED"})) mask|=led(6);
        if(lateral({"TRK","TRK SEL"})) mask|=led(7);
        if(one_of(lat,{"HDG HOLD","TRK HOLD"})) mask|=led(14); // CWS A = HDG HOLD
        if(p!=Profile::B747 && vert=="FPA") mask|=led(12)|led(16); // CWS B = FPA only on 777/787
    }
    // CMD B and FD have no independently verified feedback yet.
    return mask;
}
inline std::array<std::uint8_t,14> led_report(unsigned channel,std::uint8_t value) {
    return {2,15,191,0,0,3,73,static_cast<std::uint8_t>(channel),
        static_cast<std::uint8_t>(channel>=3?value!=0:value),0,0,0,0,0};
}
}
