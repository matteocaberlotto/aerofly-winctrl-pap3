#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shlobj.h>
#include <hidapi.h>
#include "pap3_protocol.h"
#include "aerofly_messages.h"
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
std::atomic<int> selected{-1}, steps{0};
std::atomic<std::int64_t> last_update_ms{0};
std::atomic<unsigned> generation{0};
std::thread hid_thread;
af::State sim;
std::mutex log_mutex;
std::ofstream log_file;
int pending=-1;
Clock::time_point sent_at{};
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
bool lcd_brightness(hid_device *d,std::uint8_t value) {
    const std::uint8_t report[]={2,15,191,0,0,3,73,1,value,0,0,0,0,0};
    return write_report(d,report,sizeof report);
}
bool display(hid_device *d,std::uint8_t &seq,int ft) {
    auto next=[&](){return pap3::next_sequence(seq);};
    if(!write_frame(d,pap3::altitude_frame(next(),ft))) return false;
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
        pap3::Knob knob;
        int previous=-2;
        unsigned gen=generation.load();
        steps=0;
        bool ok=lcd_brightness(d,255);
        log(ok?"HID brightness OK":"HID brightness FAILED");
        std::this_thread::sleep_for(10ms);
        ok=ok && write_frame(d,pap3::init_frame(pap3::next_sequence(seq)));
        std::this_thread::sleep_for(20ms);
        // Deliberately independent from simulator messages, never sent to the MCP in the sim.
        if(ok) {
            ok=display(d,seq,12345);
            log(ok?"LCD self-test 12345: reports accepted":"LCD self-test FAILED");
            if(ok) previous=12345;
        }
        const auto self_test_end=Clock::now()+2s;
        bool first_input=false;
        while(running && ok) {
            const auto current_gen=generation.load();
            if(current_gen!=gen) { gen=current_gen; knob={}; steps=0; }
            const bool fresh=now_ms()-last_update_ms.load()<1000;
            const bool testing=Clock::now()<self_test_end;
            const int value=testing?12345:(fresh?selected.load():-1);
            if(value<0) steps=0;
            // Drain HID input before refreshing LCD; no simulator callback blocks on USB.
            std::uint8_t input[128]{};
            int n=hid_read_timeout(d,input,sizeof input,10);
            if(n<0) { log("HID read FAILED: "+hid_error_text(d)); ok=false; break; }
            for(int i=0;n>0 && i<128;++i) {
                if(!first_input) {
                    first_input=true;
                    log("HID first input: report="+std::to_string(input[0])+" bytes="+std::to_string(n));
                }
                const int delta=knob.read(input,static_cast<std::size_t>(n));
                if(delta) {
                    log("HID ALT detent: "+std::to_string(delta));
                    if(!testing && value>=0 && generation.load()==gen) steps.fetch_add(delta);
                }
                n=hid_read_timeout(d,input,sizeof input,0);
                if(n<0) { log("HID read FAILED: "+hid_error_text(d)); ok=false; break; }
            }
            if(ok && value!=previous) {
                ok=display(d,seq,value);
                if(ok) { previous=value; log("LCD written: "+std::to_string(value)); }
            }
        }
        if(ok) { display(d,seq,-1); lcd_brightness(d,0); }
        hid_close(d);
        steps=0;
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
        log("WinCtrl PAP3 0.1.0-alpha2 | ALT-only diagnostic");
        sim={}; selected=-1; pending=-1; steps=0; last_update_ms=0;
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
            sim={}; pending=-1; steps=0; selected=-1; ++generation;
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
                "' alt_ft="+std::to_string(sim.altitude));
        }
        if(sim.new_aircraft) {
            ++generation; pending=-1; steps=0;
            log("Aircraft: "+sim.aircraft);
        }
        const int confirmed=af::is737(sim.aircraft)?sim.altitude:-1;
        const int prior=selected.exchange(confirmed);
        if(confirmed<0) { pending=-1; steps=0; return; }
        if(prior!=confirmed) log("ALT RX: "+std::to_string(confirmed)+" ft");
        if(pending==confirmed || (pending>=0 && now-sent_at>350ms)) pending=-1;
        const int delta=steps.exchange(0);
        if(!delta) return;
        const int base=pending>=0?pending:confirmed;
        // Experimental Boeing altitude range/100 ft step.
        const int target=static_cast<int>(std::clamp<long long>(static_cast<long long>(base)+static_cast<long long>(delta)*100,0,50000));
        if(target!=base && af::write_altitude(target,output,output_cap,output_size,output_count)) {
            pending=target; sent_at=now;
            log("ALT TX: "+std::to_string(target)+" ft");
        }
    } catch(...) {
        log("SDK update exception");
        output_size=output_count=0;
        steps=0; selected=-1; pending=-1;
    }
}
}
