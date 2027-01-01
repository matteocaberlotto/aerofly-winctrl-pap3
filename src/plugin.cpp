#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shlobj.h>
#include <hidapi.h>
#include "pap3_protocol.h"
#include "aerofly_messages.h"
#include "mcp_buttons.h"
#include <deque>
#include <atomic>
#include <chrono>
#include <thread>
#include <fstream>
#include <filesystem>
#include <mutex>
#include <sstream>
#include <exception>

namespace {
using namespace std::chrono_literals;
using Clock=std::chrono::steady_clock;
std::atomic<bool> running{false};
std::array<std::atomic<int>,pap3::field_count> selected,steps;
void clear_steps() { for(auto &v:steps) v.store(0); }
void blank_selected() { for(auto &v:selected) v.store(pap3::unavailable); }
pap3::Values selected_snapshot() {
    auto values=pap3::empty_values();
    for(std::size_t i=0;i<values.size();++i) values[i]=selected[i].load();
    return values;
}
std::string describe(const pap3::Values &values) {
    std::string result;
    for(std::size_t i=0;i<values.size();++i) {
        if(i) result+=" ";
        result+=std::string(pap3::names[i])+"="+
             (values[i]==pap3::unavailable?"--":values[i]==pap3::managed?"---":std::to_string(values[i]));
    }
    return result;
}
std::atomic<std::int64_t> last_update_ms{0};
std::atomic<unsigned> generation{0};
std::thread hid_thread;
std::atomic<mcp::LedMask> led_mask{0};
std::atomic<bool> mcp_enabled{false};
std::atomic<unsigned> relative_fields{0};
std::mutex action_mutex;
std::deque<mcp::Action> actions;
void clear_actions() {
    std::lock_guard<std::mutex> guard(action_mutex);
    actions.clear();
}
void reset_mcp() {
    mcp_enabled=false; relative_fields=0; led_mask=0; clear_actions();
}
af::State sim;
std::mutex log_mutex;
std::ofstream log_file;
pap3::Values pending=pap3::empty_values();
std::array<Clock::time_point,pap3::field_count> sent_at{};
std::array<bool,pap3::field_count> first_field{};
std::string last_vertical_mode;
int last_mach=-1;
std::array<std::string,5> last_ap_modes{};
std::array<bool,5> last_ap_mode_seen{};
std::array<int,3> last_ap_flags{{-1,-1,-1}};
std::uint64_t callbacks=0, parsed_total=0, aircraft_total=0, alt_total=0;
std::uint64_t parse_errors=0;
Clock::time_point last_summary{};
bool first_header_logged=false, first_aircraft_logged=false, first_alt_logged=false;

std::int64_t now_ms() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count();
}
void log(const std::string &line) {
    std::lock_guard<std::mutex> guard(log_mutex);
    if(log_file) log_file << line << std::endl;
}
void open_log() {
    PWSTR docs=nullptr;
    if(SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents,0,nullptr,&docs))) {
        log_file.open(std::filesystem::path(docs)/L"Aerofly FS 4"/L"external_dll"/L"winctrl-pap3.log", std::ios::trunc);
    }
    if(docs) CoTaskMemFree(docs);
}
std::string hid_error_text(hid_device *d) {
    const auto *e=hid_error(d);
    std::string result;
    if(e) for(;*e;++e) result+=*e<128?static_cast<char>(*e):'?';
    return result;
}
bool write_report(hid_device *d,const std::uint8_t *b,std::size_t n) {
    const auto result=hid_write(d,b,n);
    if(result<0) {
        log("HID write FAILED: report="+std::to_string(b[0])+
            " opcode="+std::to_string(n>=4?b[3]:0)+" error="+hid_error_text(d));
        return false;
    }
    if(static_cast<std::size_t>(result)<n) {
        log("HID short write: sent="+std::to_string(result)+" expected="+std::to_string(n));
        return false;
    }
    return true;
}
bool write_frame(hid_device *d,const pap3::Frame &b) {
    return write_report(d,b.data(),b.size());
}
bool light(hid_device *d,unsigned channel,std::uint8_t value) {
    const auto report=mcp::led_report(channel,value);
    return write_report(d,report.data(),report.size());
}
bool lcd_brightness(hid_device *d,std::uint8_t value) { return light(d,1,value); }
bool refresh_leds(hid_device *d,mcp::LedMask mask,mcp::LedMask &prev,bool force=false) {
    for(unsigned i=mcp::first_led;i<=mcp::last_led;++i) {
        const auto bit=mcp::led(i);
        if((force || ((mask^prev)&bit)) && !light(d,i,(mask&bit)?1:0)) return false;
    }
    prev=mask;
    return true;
}
bool display(hid_device *d,std::uint8_t &seq,const pap3::Values &values) {
    auto next=[&](){return pap3::next_sequence(seq);};
    if(!write_frame(d,pap3::panel_frame(next(),values))) return false;
    std::this_thread::sleep_for(10ms);
    for(int i=0;i<2;++i) {
        if(!write_frame(d,pap3::make_frame(next(),0x38))) return false;
        std::this_thread::sleep_for(10ms);
    }
    return write_frame(d,pap3::commit_frame(next()));
}
hid_device *open_panel() {
    auto *list=hid_enumerate(pap3::vid,pap3::pid);
    hid_device *d=nullptr;
    // Prefer joystick/gamepad collection; if unavailable use the first openable path.
    for(int pass=0;pass<2 && !d;++pass) {
        for(auto *it=list;it;it=it->next) {
            const bool joystick=it->usage_page==1 && (it->usage==4 || it->usage==5);
            if(joystick!=(pass==0)) continue;
            d=hid_open_path(it->path);
            if(d) {
                std::ostringstream line;
                line << "HID selected: usage_page=0x" << std::hex << it->usage_page
                     << " usage=0x" << it->usage << std::dec << " interface=" << it->interface_number;
                log(line.str());
                break;
            }
        }
    }
    hid_free_enumeration(list);
    return d;
}
void hid_loop() {
    if(hid_init()!=0) { log("hid_init failed"); return; }
    while(running) {
        auto *d=open_panel();
        if(!d) {
            for(int i=0;i<20 && running;++i) std::this_thread::sleep_for(50ms);
            continue;
        }
        log("PAP3 connected");
        std::uint8_t seq=1;
        pap3::Encoders knob;
        mcp::Buttons button;
        mcp::LedMask prev_leds=0;
        auto previous=pap3::empty_values();
        bool displayed=false;
        auto self_test=pap3::empty_values(); self_test[pap3::ALT]=12345;
        unsigned gen=generation.load();
        clear_steps(); clear_actions();
        bool ok=lcd_brightness(d,255);
        log(ok?"HID brightness OK":"HID brightness FAILED");
        std::this_thread::sleep_for(10ms);
        ok=ok && write_frame(d,pap3::init_frame(pap3::next_sequence(seq)));
        std::this_thread::sleep_for(20ms);
        // Deliberately independent from simulator messages, never sent to the MCP in the sim.
        if(ok) {
            ok=display(d,seq,self_test);
            log(ok?"LCD self-test 12345: reports accepted":"LCD self-test FAILED");
            if(ok) { previous=self_test; displayed=true; }
        }
        if(ok) {
            // LED I/O is independent of the validated LCD path.
            if(!light(d,2,255) || !refresh_leds(d,0,prev_leds,true))
                log("LED initialization failed; continuing with LCD");
        }
        const auto self_test_end=Clock::now()+2s;
        bool first_input=false;
        while(running && ok) {
            const auto current_gen=generation.load();
            if(current_gen!=gen) { gen=current_gen; knob={}; button={}; clear_steps(); }
            const bool fresh=now_ms()-last_update_ms.load()<1000;
            const bool testing=Clock::now()<self_test_end;
            const auto values=testing?self_test:(fresh?selected_snapshot():pap3::empty_values());
            const unsigned relative=relative_fields.load();
            const auto accepts=[&](std::size_t f) {
                return (relative&(1u<<f)) || values[f]!=pap3::unavailable;
            };
            for(std::size_t f=0;f<pap3::field_count;++f)
                if(!fresh || !accepts(f)) steps[f]=0;
            // Drain HID input before refreshing LCD; no simulator callback blocks on USB.
            std::uint8_t input[128]{};
            int n=hid_read_timeout(d,input,sizeof input,10);
            if(n<0) { log("HID read FAILED: "+hid_error_text(d)); ok=false; break; }
            for(int i=0;n>0 && i<128;++i) {
                if(!first_input) {
                    first_input=true;
                    log("HID first input: report="+std::to_string(input[0])+" bytes="+std::to_string(n));
                }
                for(auto event:button.read(input,static_cast<std::size_t>(n))) {
                    log("HID button raw="+std::to_string(event.raw)+(event.pressed?" ON":" OFF"));
                    if(!testing && fresh && mcp_enabled.load()) {
                        std::lock_guard<std::mutex> guard(action_mutex);
                        if(generation.load()==gen && mcp_enabled.load() && actions.size()<64)
                            actions.push_back(event);
                    }
                }
                const auto deltas=knob.read(input,static_cast<std::size_t>(n));
                for(std::size_t f=0;f<pap3::field_count;++f) {
                    const int delta=deltas[f];
                    if(!delta) continue;
                    log(std::string("HID ")+pap3::names[f]+" detent: "+std::to_string(delta));
                    if(!testing && fresh && accepts(f) && generation.load()==gen)
                        steps[f].fetch_add(delta);
                }
                n=hid_read_timeout(d,input,sizeof input,0);
                if(n<0) { log("HID read FAILED: "+hid_error_text(d)); ok=false; break; }
            }
            if(ok && (!displayed || values!=previous)) {
                ok=display(d,seq,values);
                if(ok) { previous=values; displayed=true; log("LCD written: "+describe(values)); }
            }
            const auto target_leds=(!testing && fresh && mcp_enabled.load())?led_mask.load():0u;
            if(ok && target_leds!=prev_leds) {
                if(refresh_leds(d,target_leds,prev_leds)) log("LED mask: "+std::to_string(target_leds));
                else { log("LED update failed"); prev_leds=target_leds; }
            }
        }
        if(ok) { refresh_leds(d,0,prev_leds,true); light(d,2,0); display(d,seq,pap3::empty_values()); lcd_brightness(d,0); }
        hid_close(d);
        clear_steps(); clear_actions();
        log(running?"PAP3 disconnected (I/O failure)":"PAP3 disconnected (shutdown)");
        if(running) std::this_thread::sleep_for(250ms);
    }
    hid_exit();
}
}

extern "C" {
__declspec(dllexport) int Aerofly_FS_4_External_DLL_GetInterfaceVersion() {
    return TM_DLL_INTERFACE_VERSION;
}
__declspec(dllexport) bool Aerofly_FS_4_External_DLL_Init(HINSTANCE) {
    if(running.exchange(true)) return true;
    try {
        open_log();
        log("WinCtrl PAP3 0.10.0-alpha3 | 737, Airbus, 747, 777, 787, CRJ-900, C172, B58 and C90 GTX profiles");
        sim={}; blank_selected(); pending=pap3::empty_values(); clear_steps(); reset_mcp(); last_update_ms=0;
        first_field.fill(false); last_vertical_mode.clear(); last_mach=-1;
        last_ap_modes={}; last_ap_mode_seen={}; last_ap_flags={{-1,-1,-1}};
        callbacks=parsed_total=aircraft_total=alt_total=parse_errors=0;
        first_header_logged=first_aircraft_logged=first_alt_logged=false;
        last_summary=Clock::now();
        hid_thread=std::thread(hid_loop);
        return true;
    } catch(...) { running=false; return false; }
}
__declspec(dllexport) void Aerofly_FS_4_External_DLL_Shutdown() {
    running=false;
    if(hid_thread.joinable()) hid_thread.join();
    log("Shutdown: callbacks="+std::to_string(callbacks)+" parsed="+std::to_string(parsed_total)+
        " aircraft_messages="+std::to_string(aircraft_total)+" altitude_messages="+std::to_string(alt_total)+
        " parse_errors="+std::to_string(parse_errors));
    log_file.close();
}
__declspec(dllexport) void Aerofly_FS_4_External_DLL_Update(
    const tm_double, const tm_uint8 * const input, const tm_uint32 input_size,
    const tm_uint32 input_count, tm_uint8 *output, tm_uint32 &output_size,
    tm_uint32 &output_count, const tm_uint32 output_cap) {
    output_size=output_count=0;
    if(!running) return;
    try {
        const auto now=Clock::now();
        ++callbacks;
        if(callbacks==1) log("SDK first UPDATE: count="+std::to_string(input_count)+
                             " bytes="+std::to_string(input_size)+" output_capacity="+std::to_string(output_cap));
        if(now_ms()-last_update_ms.exchange(now_ms())>=1000) {
            sim={}; pending=pap3::empty_values(); clear_steps(); blank_selected(); reset_mcp(); ++generation;
        }
        const auto stats=sim.receive(input,input_size,input_count);
        parsed_total+=stats.parsed; aircraft_total+=stats.aircraft_messages; alt_total+=stats.altitude_messages;
        if(stats.has_first && !first_header_logged) {
            first_header_logged=true;
            const auto &h=stats.first_header;
            std::ostringstream line;
            line << "SDK first header: magic=0x" << std::hex << h.Magic << " id=0x" << h.MessageID
                 << std::dec << " size=" << h.MessageSize << " type=" << static_cast<int>(h.DataType);
            log(line.str());
        }
        if(stats.error) {
            ++parse_errors;
            if(parse_errors<=3) {
                std::ostringstream line;
                line << "SDK parse error: " << stats.error << " offset=" << stats.error_offset
                     << " magic=0x" << std::hex << stats.problem_header.Magic << std::dec
                     << " message_size=" << stats.problem_header.MessageSize << " buffer_size=" << input_size;
                log(line.str());
            }
        }
        if(stats.aircraft_messages && !first_aircraft_logged) {
            first_aircraft_logged=true;
            log("SDK Aircraft.Name: type="+std::to_string(stats.aircraft_type)+" payload="+
                std::to_string(stats.aircraft_bytes)+" decoded='"+sim.aircraft+"'");
        }
        if(stats.altitude_messages && !first_alt_logged) {
            first_alt_logged=true;
            log("SDK SelectedAltitude: type="+std::to_string(stats.altitude_type)+" payload="+
                std::to_string(stats.altitude_bytes)+" raw_m="+
                (stats.altitude_decoded?std::to_string(stats.altitude_raw):"not decoded"));
        }
        if(now-last_summary>=5s) {
            last_summary=now;
            log("SDK summary: callbacks="+std::to_string(callbacks)+" parsed="+std::to_string(parsed_total)+
                " aircraft_messages="+std::to_string(aircraft_total)+" altitude_messages="+std::to_string(alt_total)+
                " parse_errors="+std::to_string(parse_errors)+" aircraft='"+sim.aircraft+
                "' "+describe(sim.values));
        }
        if(sim.new_aircraft) {
            reset_mcp(); ++generation; pending=pap3::empty_values(); clear_steps();
            log("Aircraft: "+sim.aircraft);
            log(std::string("MCP profile: ")+mcp::profile_name(mcp::profile(sim.aircraft)));
            last_ap_modes={}; last_ap_mode_seen={}; last_ap_flags={{-1,-1,-1}};
        }
        for(std::size_t f=0;f<pap3::field_count;++f) {
            if(stats.field_messages[f] && !first_field[f]) {
                first_field[f]=true;
                log(std::string("SDK first ")+pap3::names[f]+": raw="+
                    (stats.decoded[f]?std::to_string(stats.raw[f]):"not decoded"));
            }
        }
        if(sim.mach_known && last_mach!=static_cast<int>(sim.mach)) {
            last_mach=static_cast<int>(sim.mach);
            log(sim.mach?(mcp::relative_mask(mcp::profile(sim.aircraft))?"Speed mode: MACH (numeric display unavailable; relative steps enabled)":"Speed mode: MACH (IAS disabled)"):"Speed mode: IAS");
        }
        if(last_vertical_mode!=sim.vertical_mode) {
            last_vertical_mode=sim.vertical_mode; log("Vertical mode: "+last_vertical_mode);
        }
        if(af::is737(sim.aircraft) || mcp::is_supported(sim.aircraft)) {
            for(std::size_t m=0;m<5;++m) {
                if(sim.ap_mode_seen[m] && (!last_ap_mode_seen[m] || sim.ap_modes[m]!=last_ap_modes[m])) {
                    last_ap_mode_seen[m]=true; last_ap_modes[m]=sim.ap_modes[m];
                    log(std::string("AP ")+af::mode_names[m]+"='"+sim.ap_modes[m]+"'");
                }
            }
            for(std::size_t m=0;m<3;++m) {
                if(sim.ap_flags[m]>=0 && sim.ap_flags[m]!=last_ap_flags[m]) {
                    last_ap_flags[m]=sim.ap_flags[m];
                    log(std::string("AP ")+af::flag_names[m]+"="+std::to_string(sim.ap_flags[m]));
                }
            }
        }
        // Only explicitly surveyed profiles get button commands; preserve 737-family LCDs.
        const auto active_profile=mcp::profile(sim.aircraft);
        const bool active=active_profile!=mcp::Profile::Unsupported;
        led_mask=mcp::feedback(sim);
        relative_fields=mcp::relative_mask(active_profile);
        mcp_enabled=active;
        if(active) {
            std::lock_guard<std::mutex> guard(action_mutex);
            // Bound input per callback; preserve the order of queued press edges.
            // A/T toggles use the current simulator mode, one per callback.
            bool at_sent=false;
            for(int i=0;i<16 && !actions.empty();++i) {
                const auto event=actions.front();
                if(event.raw==40 && at_sent) break;
                const auto cmd=mcp::command(event,sim);
                if(cmd.binding && !mcp::write_command(cmd,output,output_cap,output_size,output_count)) break;
                actions.pop_front();
                if(event.raw==40) at_sent=true;
                if(cmd.binding) log(std::string("MCP TX ")+cmd.binding->label+" raw="+
                    std::to_string(event.raw)+" value="+std::to_string(cmd.value));
                else log("MCP unmapped or state unknown: raw="+std::to_string(event.raw));
            }
        }
        const auto confirmed=mcp::display_values(sim);
        for(std::size_t f=0;f<pap3::field_count;++f) {
            const int prior=selected[f].exchange(confirmed[f]);
            if(mcp::relative_mask(active_profile)&(1u<<f)) {
                // FCU/MCP relative step controls must work even in managed/Mach mode
                // or when a particular numeric window is unavailable.
                pending[f]=pap3::unavailable;
                if(prior!=confirmed[f])
                    log(std::string(pap3::names[f])+" RX: "+(confirmed[f]==pap3::managed?"---":
                        confirmed[f]==pap3::unavailable?"--":std::to_string(confirmed[f])));
                int delta=std::clamp(steps[f].exchange(0),-64,64);
                const auto cmd=mcp::relative_step(active_profile,static_cast<pap3::Field>(f),delta);
                int sent=0,sign=delta>0?1:-1;
                // Send individual step events, not an assumed multi-detent
                // magnitude. Keep a bounded backlog if SDK capacity is small.
                for(int i=0;delta && i<16;++i) {
                    if(!mcp::write_command(cmd,output,output_cap,output_size,output_count)) break;
                    delta-=sign; sent+=sign;
                }
                if(delta) steps[f].fetch_add(delta);
                if(sent) log(std::string(pap3::names[f])+" STEP TX: "+std::to_string(sent));
                continue;
            }
            if(confirmed[f]==pap3::unavailable) {
                pending[f]=pap3::unavailable; steps[f]=0; continue;
            }
            if(prior!=confirmed[f])
                log(std::string(pap3::names[f])+" RX: "+std::to_string(confirmed[f]));
            if(pending[f]==confirmed[f] || (pending[f]!=pap3::unavailable && now-sent_at[f]>350ms))
                pending[f]=pap3::unavailable;
            const int delta=steps[f].exchange(0);
            if(!delta) continue;
            const auto field=static_cast<pap3::Field>(f);
            const int base=pending[f]!=pap3::unavailable?pending[f]:confirmed[f];
            const int target=af::target_for(field,base,delta);
            if(target!=base && af::write_value(field,target,output,output_cap,output_size,output_count)) {
                pending[f]=target; sent_at[f]=now;
                log(std::string(pap3::names[f])+" TX: "+std::to_string(target));
            }
        }
    } catch(...) {
        log("SDK update exception");
        output_size=output_count=0;
        clear_steps(); blank_selected(); reset_mcp(); pending=pap3::empty_values();
    }
}
}
