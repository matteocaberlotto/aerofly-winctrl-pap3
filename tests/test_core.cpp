#include "pap3_protocol.h"
#include "aerofly_messages.h"
#include "mcp_buttons.h"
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
    assert(s.values[pap3::ALT]==12000 && s.new_altitude);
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
    assert(s.aircraft=="b737_800" && s.new_aircraft && s.values[pap3::ALT]==pap3::unavailable);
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
    assert(!stats.error && stats.parsed==2 && stats.altitude_decoded && s.values[pap3::ALT]==12000);
    unknown.Magic=0;
    std::memcpy(rx.data(),&unknown,sizeof(unknown));
    stats=s.receive(rx.data(),unknown.MessageSize+size,2);
    assert(stats.error && stats.parsed==0);
    // Each encoder uses its two known raw HID bits; held reports are not repeated.
    Encoders enc;
    r.fill(0); r[0]=1;
    assert(enc.read(r.data(),r.size())==Values{});
    constexpr int down[]={23,21,19,38,17,25};
    constexpr int up[]={24,22,20,39,18,26};
    for(std::size_t f=0;f<field_count;++f) {
        for(int direction:{-1,1}) {
            r.fill(0); r[0]=1;
            assert(enc.read(r.data(),r.size())==Values{});
            const int bit=direction<0?down[f]:up[f];
            r[1+bit/8]=static_cast<std::uint8_t>(1u<<(bit%8));
            Values expected{}; expected[f]=direction;
            assert(enc.read(r.data(),r.size())==expected);
            assert(enc.read(r.data(),r.size())==Values{});
        }
    }
    // A composite packet preserves the tested ALT bits and combines all other LCD cells.
    Values combined={12000,270,250,-1200,123,345};
    auto full=panel_frame(2,combined);
    auto only_alt=altitude_frame(2,12000);
    for(int row=0;row<7;++row) {
        assert((full[54-4*row]&7)==(only_alt[54-4*row]&7));
        assert((full[55-4*row]&192)==(only_alt[55-4*row]&192));
    }
    assert(panel_frame(2,empty_values())==altitude_frame(2,blank));
    auto vs=empty_values(); vs[VS]=1500;
    auto positive=panel_frame(2,vs);
    assert((positive[31]&16) && (positive[40]&128) && (positive[44]&128));
    vs[VS]=-1500;
    auto negative=panel_frame(2,vs);
    assert((negative[31]&16) && !(negative[40]&128) && !(negative[44]&128));
    // SDK selected values round-trip in their own SI units, including negative V/S.
    std::array<tm_uint8,1024> tx{};
    size=0; count=0;
    for(std::size_t f=0;f<field_count;++f) {
        auto field=static_cast<Field>(f);
        assert(af::decode(field,af::encode(field,combined[f]))==combined[f]);
        assert(af::write_value(field,combined[f],tx.data(),tx.size(),size,count));
    }
    assert(count==6 && size==6*(sizeof(tm_msg_header)+sizeof(double)));
    s={}; auto received=s.receive(tx.data(),size,count);
    assert(!received.error && received.parsed==6 && s.values==combined);
    assert(af::target_for(HDG,359,1)==0 && af::target_for(CRS_L,0,-1)==359);
    assert(af::target_for(ALT,12000,1)==12100 && af::target_for(VS,-100,-1)==-200);
    assert(af::target_for(IAS,250,1)==251 && af::target_for(VS,-100,1)==0);
    // Real-world calibration: cockpit 090 corresponds to SDK 0; cockpit 180
    // corresponded to old PAP3 270. Verify cardinal points and signed raw values.
    for(auto field:{HDG,CRS_L,CRS_R}) {
        assert(af::decode(field,af::pi/2)==0);
        assert(af::decode(field,0)==90);
        assert(af::decode(field,-af::pi/2)==180);
        assert(af::decode(field,3*af::pi/2)==180);
        assert(af::decode(field,af::pi)==270);
        assert(std::abs(af::encode(field,90))<1e-12);
        assert(std::abs(af::encode(field,180)-3*af::pi/2)<1e-12);
        for(int heading=0;heading<360;++heading)
            assert(af::decode(field,af::encode(field,heading))==heading);
    }
    assert(af::decode(VS,NAN)==unavailable);
    // Mach flag is read only; IAS can be blanked in Mach mode.
    tm_external_message mach(af::mach_id,tm_msg_data_type::Double,tm_msg_flag::Value,
        tm_msg_access::Read,tm_msg_unit::None);
    mach.SetValue(1.0); size=0; count=0;
    mach.AddToByteStream(tx.data(),size,count);
    s.receive(tx.data(),size,count);
    assert(s.mach_known && s.mach);
    // Preflight mode telemetry: preserve empty/absent distinction, support String8 and boolean doubles.
    tm_msg_header mode(af::mode_ids[0],tm_msg_data_type::String8,
        tm_msg_flag_set{tm_msg_flag::Value},tm_msg_access::Read,tm_msg_unit::None);
    const char lateral[]="TEST_HDG";
    mode.MessageSize=sizeof(mode)+sizeof(lateral);
    std::memcpy(tx.data(),&mode,sizeof(mode));
    std::memcpy(tx.data()+sizeof(mode),lateral,sizeof(lateral));
    size=mode.MessageSize; count=1;
    tm_external_message engaged(af::flag_ids[0],tm_msg_data_type::Double,tm_msg_flag::Value,
        tm_msg_access::Read,tm_msg_unit::None);
    engaged.SetValue(1.0); engaged.AddToByteStream(tx.data(),size,count);
    s.receive(tx.data(),size,count);
    assert(s.ap_mode_seen[0] && s.ap_modes[0]=="TEST_HDG" && !s.ap_mode_seen[1]);
    assert(s.ap_flags[0]==1 && s.ap_flags[1]==-1);
    // Button decoder: first report only seeds, hold/release cannot repeat a push.
    mcp::Buttons buttons;
    r.fill(0); r[0]=1; r[4]=8;
    assert(buttons.read(r.data(),r.size()).empty());
    auto setbit=[&](int bit,bool on) {
        auto &byte=r[1+bit/8];
        if(on) byte|=1u<<(bit%8); else byte&=~(1u<<(bit%8));
        return buttons.read(r.data(),r.size());
    };
    for(int bit=0;bit<=16;++bit) {
        auto events=setbit(bit,true);
        assert(events.size()==1 && events[0].raw==bit && events[0].pressed);
        assert(buttons.read(r.data(),r.size()).empty());
        assert(setbit(bit,false).empty());
    }
    assert(setbit(23,true).empty()); assert(setbit(23,false).empty());
    auto ev=setbit(27,false);
    assert(ev.size()==1 && !ev[0].pressed);
    assert(setbit(27,true).size()==1);
    assert(setbit(32,true).size()==1); assert(setbit(32,false).empty());
    assert(setbit(40,true).size()==1); assert(setbit(40,false).empty());
    assert(setbit(41,true).empty());
    s={}; s.aircraft="b737_max9";
    for(int raw=0;raw<17;++raw) {
        auto c=mcp::command({raw,true},s);
        assert(c.binding==&mcp::momentary[raw] && c.value==1.0);
        size=count=0;
        assert(!mcp::write_command(c,tx.data(),1,size,count) && size==0 && count==0);
        assert(mcp::write_command(c,tx.data(),tx.size(),size,count) && count==1);
        tm_uint32 pos=0;
        const auto h=tm_external_message::GetHeaderFromByteStream(tx.data(),pos);
        assert(h.MessageID==c.binding->id.GetHash() && h.DataType==tm_msg_data_type::Double);
        double value{}; std::memcpy(&value,tx.data()+pos,sizeof value);
        assert(value==1.0);
        assert(!mcp::command({raw,false},s).binding);
    }
    assert(mcp::command({16,true},s).binding->flag==tm_msg_flag::Event);
    assert(mcp::command({27,true},s).value==1);
    auto fdOff=mcp::command({27,false},s);
    assert(fdOff.binding==&mcp::fd_l && fdOff.value==-1);
    assert(mcp::command({29,true},s).binding==&mcp::fd_r);
    assert(mcp::command({32,true},s).binding==&mcp::disconnect);
    assert(!mcp::command({31,true},s).binding);
    assert(!mcp::command({40,true},s).binding); // no observed A/T state
    s.ap_mode_seen[4]=true; s.ap_modes[4]="";
    assert(mcp::command({40,true},s).value==1);
    s.ap_modes[0]="HDG"; s.ap_modes[4]="SPD"; s.vertical_mode="VS";
    s.ap_flags[1]=1;
    assert(mcp::command({40,true},s).value==-1);
    assert(mcp::feedback(s)==(mcp::led(4)|mcp::led(7)|mcp::led(12)|mcp::led(17)));
    // MAX 9 reports "HOLD" when ALT HLD is active.
    s.vertical_mode="HOLD";
    assert(mcp::feedback(s)==(mcp::led(4)|mcp::led(7)|mcp::led(11)|mcp::led(17)));
    s.vertical_mode="VS";
    assert(!(mcp::feedback(s)&mcp::led(11)));
    s.ap_modes[4]="ARM"; s.ap_flags[1]=0;
    assert(mcp::feedback(s)==(mcp::led(7)|mcp::led(12)|mcp::led(17)));
    s.ap_flags[0]=-1; // missing AP state must never light CMD A
    assert(!(mcp::feedback(s)&mcp::led(13)));
    s.ap_flags[0]=1; // generic AP engagement displayed provisionally on CMD A only
    assert(mcp::feedback(s)&mcp::led(13));
    assert(!(mcp::feedback(s)&(mcp::led(14)|mcp::led(15)|mcp::led(16))));
    s.ap_flags[0]=0;
    assert(!(mcp::feedback(s)&mcp::led(13)));
    auto light=mcp::led_report(7,255);
    assert(light[0]==2 && light[6]==73 && light[7]==7 && light[8]==1);
    assert(mcp::led_report(2,255)[8]==255);
    // Classic and MAX are selected by exact Aircraft.Name, and share only
    // controls verified in both inventories.
    s.aircraft="b737";
    assert(mcp::profile(s.aircraft)==mcp::Profile::Classic);
    for(int raw=0;raw<17;++raw) {
        const auto cmd=mcp::command({raw,true},s);
        assert(!mcp::command({raw,false},s).binding);
        if(raw==11 || raw==13 || raw==15 || raw==16) {
            assert(!cmd.binding);
        } else if(raw==10 || raw==12) {
            assert(cmd.binding && cmd.binding->flag==tm_msg_flag::Step && cmd.value==1);
            assert(cmd.binding->id.GetHash()==mcp::momentary[raw].id.GetHash());
            size=count=0;
            assert(mcp::write_command(cmd,tx.data(),tx.size(),size,count));
            tm_uint32 pos=0;
            const auto h=tm_external_message::GetHeaderFromByteStream(tx.data(),pos);
            assert(h.Flags.IsSet(tm_msg_flag::Step));
            assert(!h.Flags.IsSet(tm_msg_flag::Toggle));
        } else {
            assert(cmd.binding==&mcp::momentary[raw]);
        }
    }
    assert(mcp::command({27,true},s).binding==&mcp::fd_l);
    assert(mcp::command({29,false},s).value==-1.0);
    assert(mcp::command({32,true},s).binding==&mcp::disconnect);
    assert(mcp::command({40,true},s).binding==&mcp::at_arm);
    s.vertical_mode="HOLD";
    s.ap_flags[0]=1;
    assert(mcp::feedback(s)&mcp::led(11));
    assert(mcp::feedback(s)&mcp::led(13));
    // Switching back to MAX restores Toggle and its additional controls.
    s.aircraft="b737_max9";
    assert(mcp::command({10,true},s).binding->flag==tm_msg_flag::Toggle);
    assert(mcp::command({12,true},s).binding->flag==tm_msg_flag::Toggle);
    assert(mcp::command({11,true},s).binding);
    assert(mcp::command({16,true},s).binding);
    // The NG inventories match every AP/course control qualifier, sender,
    // and AP input of the MAX 9. Compare all raw actions and telemetry masks.
    const auto max=s;
    for(const char *aircraft:{"b737_800","b737_900"}) {
        s=max;
        s.aircraft=aircraft;
        assert(mcp::profile(s.aircraft)==(s.aircraft=="b737_800"?mcp::Profile::Ng800:mcp::Profile::Ng900));
        for(int raw=0; raw<48; ++raw) for(bool pressed:{false,true}) {
            const auto expected=mcp::command({raw,pressed},max);
            const auto actual=mcp::command({raw,pressed},s);
            assert(actual.binding==expected.binding && actual.value==expected.value);
        }
        assert(mcp::feedback(s)==mcp::feedback(max));
        assert(mcp::feedback(s)&mcp::led(11)); // HOLD
        assert(mcp::feedback(s)&mcp::led(13)); // AP engaged
        s.ap_flags[0]=0;
        s.vertical_mode="VS";
        assert(!(mcp::feedback(s)&(mcp::led(11)|mcp::led(13))));
        assert(mcp::feedback(s)&mcp::led(12));
        // Unknown/changed state must not illuminate an unsupported aircraft.
    }
    // Every surveyed Airbus uses the same primary FCU relative-step controls.
    // Narrowbody and A330 use Event for AP/ATHR, A350/A380 use Toggle and common FD.
    for(const char *aircraft:{"a319","a320","a320_neo","a321","a321_xlr","a330_300","a350_1000","a380"}) {
        s={}; s.aircraft=aircraft;
        const auto p=mcp::profile(s.aircraft);
        assert(mcp::is_airbus(p) && mcp::relative_mask(p)==15);
        const bool shared=s.aircraft=="a350_1000" || s.aircraft=="a380";
        const bool hold=shared || s.aircraft=="a330_300";
        assert(mcp::shared_fd(p)==shared && mcp::native_hold(p)==hold);
        const int raw_map[]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,32,40};
        for(int raw:raw_map) {
            const auto cmd=mcp::command({raw,true},s);
            if(raw==13 && shared) { assert(!cmd.binding); continue; }
            assert(cmd.binding && cmd.value==1 && !mcp::command({raw,false},s).binding);
            size=count=0;
            assert(mcp::write_command(cmd,tx.data(),tx.size(),size,count) && count==1);
            tm_uint32 pos=0;
            const auto h=tm_external_message::GetHeaderFromByteStream(tx.data(),pos);
            assert(h.MessageID==cmd.binding->id.GetHash() && h.Flags.IsSet(cmd.binding->flag));
        }
        assert(mcp::command({0,true},s).binding==&mcp::airbus::managed_speed);
        assert(mcp::command({1,true},s).binding==&mcp::airbus::selected_speed);
        assert(mcp::command({2,true},s).binding==&mcp::airbus::managed_alt);
        assert(mcp::command({3,true},s).binding==&mcp::airbus::selected_alt);
        assert(mcp::command({4,true},s).binding==&mcp::airbus::selected_hdg);
        assert(mcp::command({5,true},s).binding==&mcp::airbus::managed_hdg);
        assert(mcp::command({8,true},s).binding==(hold?&mcp::airbus::hold:&mcp::airbus::managed_alt));
        for(auto raw:{10,12,40}) assert(mcp::command({raw,true},s).binding->flag==(shared?tm_msg_flag::Toggle:tm_msg_flag::Event));
        for(bool pressed:{false,true}) {
            assert(mcp::command({27,pressed},s).binding==(shared?&mcp::airbus::fd_common:&mcp::airbus::fd1));
            assert(mcp::command({29,pressed},s).binding==(shared?nullptr:&mcp::airbus::fd2));
        }
        assert(!mcp::command({15,true},s).binding && !mcp::command({16,true},s).binding);
        for(auto field:{ALT,HDG,IAS,VS}) for(auto direction:{-1,1}) {
            const auto cmd=mcp::relative_step(p,field,direction);
            assert(cmd.binding==&mcp::airbus::rotary[field] && cmd.binding->flag==tm_msg_flag::Step);
            assert(cmd.value==direction*(field==HDG?-1:1));
            size=count=0;
            assert(mcp::write_command(cmd,tx.data(),tx.size(),size,count));
            tm_uint32 pos=0;
            const auto h=tm_external_message::GetHeaderFromByteStream(tx.data(),pos);
            double raw{}; std::memcpy(&raw,tx.data()+pos,sizeof raw);
            assert(h.Flags.IsSet(tm_msg_flag::Step) && raw==cmd.value);
        }
        assert(!mcp::relative_step(p,CRS_L,1).binding);
        s.values={12000,270,240,-1500,45,180};
        s.ap_flags[2]=0;
        assert(mcp::display_values(s)==s.values);
        s.ap_flags[2]=1;
        auto managed=mcp::display_values(s);
        assert(managed[IAS]==pap3::managed && managed[ALT]==12000);
        const auto dashed=panel_frame(1,managed);
        assert((dashed[29]&7)==7); // only segment G on each IAS digit
        for(int row=0;row<6;++row) assert((dashed[53-row*4]&7)==0);
        s.mach=true; s.ap_flags[2]=0;
        assert(mcp::display_values(s)[IAS]==unavailable);
        assert(mcp::relative_step(p,IAS,1).binding); // Mach knob still functional
        s.mach=false; s.ap_flags[0]=1; s.ap_flags[1]=1; s.ap_flags[2]=1;
        s.ap_modes[0]="NAV"; s.vertical_mode="OP CLB";
        assert(mcp::feedback(s)==(mcp::led(3)|mcp::led(6)|mcp::led(8)|mcp::led(13)|mcp::led(17)));
        s.ap_flags[2]=0; s.ap_modes[0]="HDG"; s.vertical_mode="HOLD";
        assert(mcp::feedback(s)==(mcp::led(4)|mcp::led(7)|mcp::led(11)|mcp::led(13)|mcp::led(17)));
        assert(!(mcp::feedback(s)&(mcp::led(14)|mcp::led(15)|mcp::led(18)|mcp::led(19))));
    }
    // Boeing retains absolute-target encoders and existing values.
    s.aircraft="b737_max9"; s.mach=false;
    assert(mcp::relative_mask(mcp::Profile::Max9)==0);
    assert(!mcp::relative_step(mcp::Profile::Max9,IAS,1).binding);
    s.ap_flags[2]=1;
    assert(mcp::display_values(s)==s.values);
    // Widebody: the 777 and 787 inventories use one Master event with
    // distinct payloads, and native Event qualifiers for six MCP buttons.
    for(const char *aircraft:{"b777_300er","b777f","b787","b787_9"}) {
        s={}; s.aircraft=aircraft;
        const auto p=mcp::profile(s.aircraft);
        assert(mcp::is_boeing_widebody(p) && mcp::relative_mask(p)==15 && !mcp::is_airbus(p));
        for(auto raw:{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,32}) {
            const auto c=mcp::command({raw,true},s);
            assert(c.binding && c.value==(raw==12?2:1));
            assert(!mcp::command({raw,false},s).binding);
            size=count=0;
            assert(mcp::write_command(c,tx.data(),tx.size(),size,count));
            tm_uint32 pos=0;
            const auto h=tm_external_message::GetHeaderFromByteStream(tx.data(),pos);
            double raw_value{}; std::memcpy(&raw_value,tx.data()+pos,sizeof raw_value);
            assert(h.MessageID==c.binding->id.GetHash() && h.Flags.IsSet(c.binding->flag));
            assert(raw_value==c.value);
            if(raw==0||raw==1||raw==3||raw==4||raw==8||raw==9||raw==10||raw==11||raw==12||raw==16||raw==32)
                assert(c.binding->flag==tm_msg_flag::Event);
            else assert(c.binding->flag==tm_msg_flag::Toggle);
        }
        const auto ap1=mcp::command({10,true},s),ap2=mcp::command({12,true},s);
        assert(ap1.binding->id.GetHash()==tm_string_hash("Autopilot.Master").GetHash());
        assert(ap2.binding->id.GetHash()==ap1.binding->id.GetHash() && ap2.value==2);
        assert(mcp::command({11,true},s).binding==&mcp::widebody::heading_hold);
        assert(mcp::command({13,true},s).binding==&mcp::widebody::fpa);
        assert(mcp::command({27,true},s).binding==&mcp::fd_l && mcp::command({27,false},s).value==-1);
        assert(mcp::command({29,true},s).binding==&mcp::fd_r && mcp::command({29,false},s).value==-1);
        assert(!mcp::command({40,true},s).binding);
        s.ap_mode_seen[4]=true; s.ap_modes[4]="";
        assert(mcp::command({40,true},s).value==1);
        s.ap_modes[4]="THR REF";
        assert(mcp::command({40,true},s).value==-1);
        for(auto f:{ALT,HDG,IAS,VS}) for(int sign:{-1,1}) {
            auto c=mcp::relative_step(p,f,sign);
            assert(c.binding==&mcp::airbus::rotary[f] && c.binding->flag==tm_msg_flag::Step);
            assert(c.value==sign*(f==HDG?-1:1)); // corrected widebody V/S UP polarity
        }
        assert(!mcp::relative_step(p,CRS_L,1).binding);
        s.values={12000,270,240,-1500,45,180};
        s.ap_flags[2]=1;
        assert(mcp::display_values(s)==s.values); // no Airbus managed dashes
        s.mach=true; assert(mcp::display_values(s)[IAS]==unavailable);
        assert(mcp::relative_step(p,IAS,1).binding);
        s.ap_flags[0]=1; s.ap_flags[1]=1; s.ap_modes[0]="TRK SEL"; s.vertical_mode="FLCH SPD";
        assert(mcp::feedback(s)==(mcp::led(3)|mcp::led(6)|mcp::led(7)|mcp::led(13)|mcp::led(17)));
        s.ap_modes[0]="HDG HOLD"; s.vertical_mode="FPA";
        assert(mcp::feedback(s)&mcp::led(14));
        assert(mcp::feedback(s)&mcp::led(12));
        assert(mcp::feedback(s)&mcp::led(16));
        assert(!(mcp::feedback(s)&(mcp::led(15)|mcp::led(18)|mcp::led(19))));
    }
    // 747 reuses the widebody controls but has L/C/R AP Event keys.
    // CMD A/B map outer channels, CWS B the central AP. No FPA toggle.
    s={}; s.aircraft="b747";
    const auto jumbo=mcp::profile(s.aircraft);
    assert(jumbo==mcp::Profile::B747 && mcp::is_boeing_widebody(jumbo) && mcp::relative_mask(jumbo)==15);
    assert(mcp::command({10,true},s).binding==&mcp::widebody::ap_left);
    assert(mcp::command({12,true},s).binding==&mcp::widebody::ap_right);
    assert(mcp::command({13,true},s).binding==&mcp::widebody::ap_center);
    for(int raw:{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,32}) {
        const auto c=mcp::command({raw,true},s);
        assert(c.binding && c.value==1 && !mcp::command({raw,false},s).binding);
        size=count=0;
        assert(mcp::write_command(c,tx.data(),tx.size(),size,count));
        tm_uint32 pos=0;
        const auto h=tm_external_message::GetHeaderFromByteStream(tx.data(),pos);
        assert(h.MessageID==c.binding->id.GetHash() && h.Flags.IsSet(c.binding->flag));
    }
    for(int raw:{10,12,13}) assert(mcp::command({raw,true},s).binding->flag==tm_msg_flag::Event);
    for(auto f:{ALT,HDG,IAS,VS}) for(int sign:{-1,1}) {
        const auto c=mcp::relative_step(jumbo,f,sign);
        assert(c.binding==&mcp::airbus::rotary[f] && c.value==sign*(f==HDG?-1:1));
    }
    assert(mcp::command({27,true},s).binding==&mcp::fd_l);
    assert(mcp::command({29,false},s).value==-1);
    s.ap_mode_seen[4]=true; s.ap_modes[4]="";
    assert(mcp::command({40,true},s).value==1);
    s.values={12000,270,240,-1500,45,180};
    assert(mcp::display_values(s)==s.values);
    s.ap_flags[0]=1; s.ap_modes[0]="HDG HOLD"; s.vertical_mode="HOLD";
    assert(mcp::feedback(s)&mcp::led(13));
    assert(mcp::feedback(s)&mcp::led(14));
    assert(mcp::feedback(s)&mcp::led(11));
    s.vertical_mode="FPA";
    assert(!(mcp::feedback(s)&mcp::led(16))); // no spurious center AP feedback
    // CRJ: native pitch-speed mode, one AP, two course knobs, no A/T.
    s={}; s.aircraft="crj900";
    auto crj=mcp::profile(s.aircraft);
    assert(crj==mcp::Profile::Crj900 && mcp::relative_mask(crj)==15);
    for(int raw:{0,2,12,15,40}) assert(!mcp::command({raw,true},s).binding);
    for(int raw:{1,3,4,5,6,7,8,9,10,11,13,14,16,32}) {
        const auto c=mcp::command({raw,true},s);
        assert(c.binding && c.value==1 && !mcp::command({raw,false},s).binding);
        size=count=0;
        assert(mcp::write_command(c,tx.data(),tx.size(),size,count));
        tm_uint32 pos=0;
        const auto h=tm_external_message::GetHeaderFromByteStream(tx.data(),pos);
        assert(h.MessageID==c.binding->id.GetHash() && h.Flags.IsSet(c.binding->flag));
    }
    assert(mcp::command({1,true},s).binding==&mcp::crj::speed);
    assert(mcp::command({3,true},s).binding==&mcp::crj::speed);
    assert(mcp::command({5,true},s).binding==&mcp::crj::nav);
    assert(mcp::command({6,true},s).binding==&mcp::crj::nav);
    assert(mcp::command({10,true},s).binding==&mcp::crj::master);
    assert(mcp::command({11,true},s).binding==&mcp::crj::cpl);
    assert(mcp::command({13,true},s).binding==&mcp::crj::bc);
    assert(mcp::command({16,true},s).binding==&mcp::crj::cancel_alt);
    for(bool pressed:{false,true}) {
        assert(mcp::command({27,pressed},s).binding==&mcp::crj::fd1);
        assert(mcp::command({29,pressed},s).binding==&mcp::crj::fd2);
        assert(mcp::command({27,pressed},s).binding->flag==tm_msg_flag::Event);
    }
    for(auto f:{ALT,HDG,IAS,VS}) for(int sign:{-1,1}) {
        const auto c=mcp::relative_step(crj,f,sign);
        assert(c.binding && c.binding->flag==tm_msg_flag::Step);
        assert(c.value==sign*((f==HDG||f==VS)?-1:1));
        if(f==VS) assert(c.binding==&mcp::crj::pitch_wheel);
    }
    for(auto f:{CRS_L,CRS_R}) for(int sign:{-1,1}) {
        assert(!mcp::relative_step(crj,f,sign).binding);
        const int expected=89+sign;
        assert(af::target_for(f,89,sign)==expected);
        assert(af::decode(f,af::encode(f,expected))==expected);
        size=count=0;
        assert(af::write_value(f,expected,tx.data(),tx.size(),size,count));
        tm_uint32 pos=0;
        const auto h=tm_external_message::GetHeaderFromByteStream(tx.data(),pos);
        assert(h.MessageID==af::bindings[f].id.GetHash());
    }
    s.values={12000,270,240,-1500,45,180};
    assert(mcp::display_values(s)==s.values);
    s.mach=true; assert(mcp::display_values(s)[IAS]==unavailable);
    assert(mcp::relative_step(crj,IAS,1).binding);
    s.ap_flags[0]=1; s.ap_flags[1]=1; s.ap_modes[0]="NAV";
    for(auto mode:{"SPD","CLB","DES"}) {
        s.vertical_mode=mode;
        assert(mcp::feedback(s)==(mcp::led(4)|mcp::led(6)|mcp::led(8)|mcp::led(13)));
    }
    s.vertical_mode="ATT";
    assert(mcp::feedback(s)==(mcp::led(8)|mcp::led(13)));
    s.ap_modes[0]="BC"; s.vertical_mode="VS";
    assert(mcp::feedback(s)==(mcp::led(12)|mcp::led(13)|mcp::led(16)));
    s.ap_modes[0]="HDG";
    for(auto mode:{"HOLD","ALT","ALT_CRZ"}) {
        s.vertical_mode=mode;
        assert(mcp::feedback(s)==(mcp::led(7)|mcp::led(11)|mcp::led(13)));
    }
    // C172: native classic-panel AP buttons and OBS steps; no selected IAS.
    s={}; s.aircraft="c172";
    const auto c172=mcp::profile(s.aircraft);
    assert(c172==mcp::Profile::C172 && mcp::is_supported(s.aircraft));
    assert(mcp::relative_mask(c172)==((1u<<ALT)|(1u<<HDG)|(1u<<VS)|(1u<<CRS_L)|(1u<<CRS_R)));
    const std::array<std::pair<int,const mcp::Binding*>,10> c172_keys{{
        {3,&mcp::c172::arm},{4,&mcp::c172::heading},{5,&mcp::c172::nav},
        {6,&mcp::c172::nav},{7,&mcp::c172::approach},{8,&mcp::c172::hold},
        {9,&mcp::c172::vs},{10,&mcp::c172::master},{13,&mcp::c172::rev},{16,&mcp::c172::arm}
    }};
    for(const auto &[raw,binding]:c172_keys) {
        const auto cmd=mcp::command({raw,true},s);
        assert(cmd.binding==binding && cmd.value==1);
        assert(binding->flag==tm_msg_flag::Event);
        assert(!mcp::command({raw,false},s).binding);
        size=count=0;
        assert(mcp::write_command(cmd,tx.data(),tx.size(),size,count));
        tm_uint32 pos=0;
        const auto h=tm_external_message::GetHeaderFromByteStream(tx.data(),pos);
        assert(h.MessageID==binding->id.GetHash() && h.Flags.IsSet(binding->flag));
    }
    for(int raw:{0,1,2,11,12,14,15,27,29,31,33,34,35,36,37,40})
        for(bool pressed:{false,true}) assert(!mcp::command({raw,pressed},s).binding);
    for(int ap:{-1,0,1}) {
        s.ap_flags[0]=ap;
        const auto cmd=mcp::command({32,true},s);
        assert(cmd.binding==&mcp::disconnect && cmd.value==1);
        assert(cmd.binding->flag==tm_msg_flag::Event);
        assert(cmd.binding->id.GetHash()==tm_string_hash("Autopilot.Disengage").GetHash());
        assert(mcp::command({10,true},s).binding==&mcp::c172::master);
        size=count=0;
        assert(mcp::write_command(cmd,tx.data(),tx.size(),size,count));
        tm_uint32 pos=0;
        const auto h=tm_external_message::GetHeaderFromByteStream(tx.data(),pos);
        assert(h.MessageID==cmd.binding->id.GetHash() && h.Flags.IsSet(tm_msg_flag::Event));
        assert(!mcp::command({32,false},s).binding);
    }
    const std::array<tm_string_hash,field_count> c172_rotary_ids{{
        tm_string_hash("Autopilot.SelectedAltitude"),tm_string_hash("Autopilot.SelectedHeading"),
        tm_string_hash(""),tm_string_hash("Autopilot.Vertical"),
        tm_string_hash("Navigation.SelectedCourse1"),tm_string_hash("Navigation.SelectedCourse2")
    }};
    for(auto f:{ALT,HDG,VS,CRS_L,CRS_R}) {
        assert(!mcp::relative_step(c172,f,0).binding);
        for(int sign:{-1,1}) {
            const auto cmd=mcp::relative_step(c172,f,sign);
            assert(cmd.binding && cmd.binding->flag==tm_msg_flag::Step);
            assert(cmd.binding->id.GetHash()==c172_rotary_ids[f].GetHash());
            assert(cmd.value==sign*((f==HDG||f==CRS_L||f==CRS_R)?-1:1));
            size=count=0;
            assert(mcp::write_command(cmd,tx.data(),tx.size(),size,count));
            tm_uint32 pos=0;
            const auto h=tm_external_message::GetHeaderFromByteStream(tx.data(),pos);
            assert(h.MessageID==c172_rotary_ids[f].GetHash() && h.Flags.IsSet(tm_msg_flag::Step));
        }
    }
    for(int sign:{-1,1}) assert(!mcp::relative_step(c172,IAS,sign).binding);
    s.values={3500,180,123,500,91,272};
    auto c172_display=s.values; c172_display[IAS]=unavailable;
    assert(mcp::display_values(s)==c172_display);
    s.values[CRS_R]=unavailable;
    assert(mcp::display_values(s)[CRS_R]==unavailable && mcp::relative_step(c172,CRS_R,1).binding);
    s.ap_modes={}; s.vertical_mode=""; s.ap_flags={{-1,1,1}};
    assert(mcp::feedback(s)==0); // unsupported airliner flags never light A/T or SPEED
    s.ap_flags[0]=1; s.ap_modes[0]="HDG"; s.ap_modes[2]="ALT_CAPT"; s.vertical_mode="VS";
    assert(mcp::feedback(s)==(mcp::led(6)|mcp::led(7)|mcp::led(12)|mcp::led(13)));
    s.ap_modes[2]=""; s.ap_modes[0]="NAV"; s.vertical_mode="HOLD";
    assert(mcp::feedback(s)==(mcp::led(8)|mcp::led(11)|mcp::led(13)));
    s.ap_modes[0]="LOC"; s.ap_modes[3]="";
    assert(mcp::feedback(s)==(mcp::led(9)|mcp::led(11)|mcp::led(13)));
    s.ap_modes[3]="APR";
    assert(mcp::feedback(s)==(mcp::led(10)|mcp::led(11)|mcp::led(13)));
    s.ap_modes[0]="REV"; s.ap_modes[3]="";
    assert(mcp::feedback(s)==(mcp::led(16)|mcp::led(11)|mcp::led(13)));
    s.ap_flags[0]=0;
    assert(!(mcp::feedback(s)&mcp::led(13)));
    // Two new GA aircraft. Verify the whole allowed button set, all
    // serialized rotary identifiers/polarities, and aircraft-local LEDs.
    for(const auto model:{mcp::Profile::B58,mcp::Profile::C90Gtx}) {
        const bool king=model==mcp::Profile::C90Gtx;
        s={}; s.aircraft=king?"c90gtx":"b58";
        assert(mcp::profile(s.aircraft)==model && mcp::is_supported(s.aircraft));
        assert(mcp::relative_mask(model)==(king?63u:59u));
        for(int raw=0;raw<48;++raw) {
            const mcp::Binding *expected=nullptr;
            switch(raw) {
                case 1: expected=king?&mcp::c90::flc:nullptr; break;
                case 2: expected=king?&mcp::momentary[2]:nullptr; break;
                case 3: expected=king?&mcp::c90::flc:&mcp::b58::arm; break;
                case 4: expected=king?&mcp::momentary[4]:&mcp::c172::heading; break;
                case 7: case 8: expected=&mcp::momentary[raw]; break;
                case 9: expected=king?&mcp::momentary[9]:&mcp::c172::vs; break;
                case 5: case 6: expected=king?&mcp::c90::nav:&mcp::b58::nav; break;
                case 10: expected=&mcp::c172::master; break;
                case 11: expected=king?&mcp::c90::cpl:&mcp::b58::yd; break;
                case 13: expected=king?&mcp::c90::yd:&mcp::b58::rev; break;
                case 14: expected=king?&mcp::momentary[14]:nullptr; break;
                case 16: expected=king?&mcp::c90::arm:&mcp::b58::arm; break;
                case 27: expected=king?&mcp::crj::fd1:&mcp::b58::fd; break;
                case 29: expected=king?&mcp::crj::fd2:nullptr; break;
                case 32: expected=&mcp::disconnect; break;
            }
            const auto cmd=mcp::command({raw,true},s);
            assert(cmd.binding==expected);
            const auto release=mcp::command({raw,false},s);
            assert(release.binding==((raw==27 || (king && raw==29))?expected:nullptr));
            if(!expected) continue;
            assert(cmd.value==1);
            assert(expected->flag==((raw==10 || raw==32 || (!king && (raw==4 || raw==9)) || (king && (raw==27 || raw==29)))?
                tm_msg_flag::Event:tm_msg_flag::Toggle));
            size=count=0;
            assert(mcp::write_command(cmd,tx.data(),tx.size(),size,count));
            tm_uint32 pos=0;
            const auto h=tm_external_message::GetHeaderFromByteStream(tx.data(),pos);
            assert(h.MessageID==expected->id.GetHash() && h.Flags.IsSet(expected->flag));
        }
        const std::array<tm_string_hash,field_count> king_rotary_ids{{
            tm_string_hash("Autopilot.SelectedAltitude"),tm_string_hash("Autopilot.SelectedHeading"),
            tm_string_hash("Autopilot.SelectedSpeed"),tm_string_hash("Autopilot.SelectedChange"),
            tm_string_hash("Navigation.SelectedCoursePilot"),tm_string_hash("Navigation.SelectedCourseCopilot")
        }};
        for(auto f:{ALT,HDG,IAS,VS,CRS_L,CRS_R}) {
            assert(!mcp::relative_step(model,f,0).binding);
            for(int sign:{-1,1}) {
                const auto cmd=mcp::relative_step(model,f,sign);
                if(!king && f==IAS) { assert(!cmd.binding); continue; }
                assert(cmd.binding && cmd.binding->flag==tm_msg_flag::Step);
                const auto expected=(king?king_rotary_ids:c172_rotary_ids)[f].GetHash();
                assert(cmd.binding->id.GetHash()==expected);
                assert(cmd.value==sign*((f==HDG || f==CRS_L || f==CRS_R || (king && f==VS))?-1:1));
                size=count=0;
                assert(mcp::write_command(cmd,tx.data(),tx.size(),size,count));
                tm_uint32 pos=0;
                const auto h=tm_external_message::GetHeaderFromByteStream(tx.data(),pos);
                assert(h.MessageID==expected && h.Flags.IsSet(tm_msg_flag::Step));
            }
        }
        s.values={8000,270,150,-500,42,123};
        auto expected=s.values; if(!king) expected[IAS]=unavailable;
        assert(mcp::display_values(s)==expected);
        s.mach=true; assert(mcp::display_values(s)[IAS]==unavailable);
        s.ap_flags={{1,1,1}};
        assert(mcp::feedback(s)==mcp::led(13)); // no A/T/managed speed lamp
        s.ap_modes[0]="HDG"; s.vertical_mode="VS";
        assert(mcp::feedback(s)==(mcp::led(7)|mcp::led(12)|mcp::led(13)));
        s.ap_modes[2]="ALT_CAPT";
        assert(mcp::feedback(s)==(mcp::led(7)|mcp::led(12)|mcp::led(13)|(king?0:mcp::led(6))));
        s.ap_modes[2]=""; s.ap_modes[0]="NAV"; s.vertical_mode="ALT";
        assert(mcp::feedback(s)==(mcp::led(8)|mcp::led(11)|mcp::led(13)));
        s.ap_modes[0]="LOC"; s.ap_modes[3]="APR";
        assert(mcp::feedback(s)==(mcp::led(10)|mcp::led(11)|mcp::led(13)));
        s.ap_modes={}; s.vertical_mode="FLC";
        assert(mcp::feedback(s)==(mcp::led(13)|(king?(mcp::led(4)|mcp::led(6)):0)));
        s.vertical_mode="VNAV";
        assert(mcp::feedback(s)==(mcp::led(13)|(king?mcp::led(5):0)));
        s.vertical_mode=""; s.ap_modes[0]="REV";
        assert(mcp::feedback(s)==(mcp::led(13)|(king?0:mcp::led(16))));
    }
    // The surveyed Extra 330 has no MCP/autopilot. Never expose stale
    // numeric targets or commands from a previously selected aircraft.
    s.aircraft="extra330";
    assert(mcp::profile(s.aircraft)==mcp::Profile::Unsupported);
    assert(mcp::display_values(s)==empty_values() && mcp::feedback(s)==0);
    for(int raw=0;raw<48;++raw) for(bool pressed:{false,true})
        assert(!mcp::command({raw,pressed},s).binding);
    for(auto f:{ALT,HDG,IAS,VS,CRS_L,CRS_R})
        assert(!mcp::relative_step(mcp::profile(s.aircraft),f,1).binding);
    for(const char *aircraft:{"b737_unknown","b747_unknown","b777_unknown","b787_unknown","a320_unknown","crj_unknown","c172_unknown","b58_unknown","c90gtx_unknown",""}) {
        s.aircraft=aircraft;
        assert(!mcp::is_supported(s.aircraft));
        assert(!mcp::command({10,true},s).binding && mcp::feedback(s)==0);
    }
    std::cout << "Protocol, SDK and MCP button/LED tests OK\n";
}
