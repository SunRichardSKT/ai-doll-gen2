// SPDX-License-Identifier: AGPL-3.0-only
#include <cassert>
#include <cstdio>
#include <string>
#include "os_codec.h"
#include "heartbeat_bench.h"
using namespace Empathy;
static void arm(Sensor& v,uint64_t base=100){
    for(int i=0;i<3;i++) v.read(base+10*i,true,true,false,0,0,false);
}
static void hold(Sensor& v,uint64_t t,int id=1){ v.read(t,true,false,true,id,t,false); }
static void release(Sensor& v,uint64_t t){ v.read(t,true,true,false,0,0,false); }
static void actions(){
    Settings c;c.defaults();
    Detector d;Sensor& a=d.inputs[0];
    hold(a,100);assert(d.match(c,200,false,-1,false)==-1);
    release(a,201);arm(a,205);hold(a,330,2);
    assert(d.match(c,330,false,-1,false)==0);
    assert(d.match(c,5000,false,-1,false)==-1);
    a.read(5001,false,false,false,0,0,false);hold(a,5010,3);
    assert(d.match(c,5050,false,-1,false)==-1);
    release(a,5100);arm(a,5200);a.read(5300,true,false,true,4,5300,true);
    assert(d.match(c,5500,false,-1,false)==-1);
    d.reset();arm(a);hold(a,270);
    c.rules[8]=c.rules[0];c.rules[8].hold=1500;c.count=9;
    assert(d.match(c,300,false,-1,false)==-1);
    assert(d.match(c,1770,false,-1,false)==8);
    assert(d.match(c,2000,false,-1,false)==-1);
    d.reset();arm(a);hold(a,260);release(a,400);
    assert(d.match(c,402,false,-1,false)==0);
    c.count=2;c.rules[0].mask=0;c.rules[0].pose=Upright;
    c.rules[1].pose=Upright;c.rules[1].hold=2000;
    for(int mode=0;mode<3;mode++){
        d.reset();auto& hand=d.inputs[1];
        assert(d.match(c,150,true,0,false)==-1);
        if(mode) {arm(hand,200);hold(hand,300);}
        if(mode==1)release(hand,510);
        assert(d.match(c,1900,true,0,false)==-1);
        assert(d.match(c,2000,true,-1,false)==-1);
        if(mode==2)release(hand,2350);
        assert(d.match(c,2800,true,90,false)==(mode==2?1:0));
        assert(d.match(c,3100,true,90,false)==-1);
        d.match(c,3200,false,-1,false);
        assert(d.match(c,3300,true,90,false)==-1);
    }
    d.reset();c.rules[1].pose=Any;c.rules[1].mask=3;
    arm(a);arm(d.inputs[1]);hold(a,400);hold(d.inputs[1],900);
    assert(d.match(c,2400,false,-1,false)==-1);
    assert(d.match(c,2900,false,-1,false)==1);
}
static void authority(){
    Settings s;s.defaults();Inbox q;q.lease=15001;
    assert(q.push(100,s.virtuals[2],Hug,true));
    uint32_t id=q.jobs[0].id;
    assert(!q.accepts(300,Model,id) && q.accepts(14000,External,id));
    q.lease=27000;assert(q.accepts(16000,External,id));
    assert(!q.accepts(27000,External,id));q.detach(true);q.lease=44000;
    assert(q.push(28000,s.rules[0],Physical,true));
    assert(!q.accepts(28001,External,id) && q.accepts(28001,Model,id));
    q.pop();assert(!q.accepts(28002,Model,id)&&!q.accepts(28002,External,id));
    assert(q.jobs[0].owner==External);q.detach(false);assert(q.jobs[0].owner==Local);
    q.pop();assert(!q.count);
    for(unsigned i=0;i<Inbox::Capacity;++i)assert(q.push(29000,s.rules[0],0,true));
    assert(!q.push(29000,s.rules[0],0,true) && q.dropped==1);
    assert(!q.accepts(149000,Model,q.jobs[0].id));
}
static void recovery(){
    Settings s;assert(s.duration(1)==3&&s.duration(12)==12&&s.duration(45)==30);
    Mood m;m.set(100,Calm,80,12);
    auto saved=m;assert(saved.resume(300,1000000+7*60000,1000000));
    assert(m.strength(100+7*60000)==saved.strength(300));
    assert(saved.remaining(300)==5*60000);
    saved.set(400,Keep,80,18);assert(saved.remaining(400)==5*60000-100);
    assert(!saved.resume(500,0,1000000)&&saved.strength(500)==0);
    assert(!m.resume(1,1000000+13*60000,1000000));
    Recent<Entry,MaxPhone> phone;Recent<Summary,MaxAI> ai;
    for(int i=1;i<=7;i++){
        Entry row;row.at=i*1000;row.source=i==7?Hug:Physical;
        phone.push(row,s.phoneMinutes,s.phoneCount);
        if(!row.source)ai.push(row,s.aiMinutes,s.aiCount);
    }
    assert(phone.count==7&&ai.count==5&&ai.items[0].at==6000);
    phone.trim(7001,1440,2);phone.trim(7100,1440,50);
    assert(phone.count==2&&ai.count==5);
    ai.trim(606000,10,5);assert(ai.count==0);
}
static void codec(){
    Settings s;s.defaults();strcpy(s.key,"fake-key");strcpy(s.client,"fake-token");
    JsonDocument d;settingsView(d.to<JsonObject>(),s);
    std::string output;serializeJson(d,output);
    assert(output.find("fake-")==std::string::npos);
    assert(!parseSettings(d.as<JsonVariantConst>(),s));
    d["url"]="https://sample.invalid/chat";d["api"]=true;d["model"]="m";
    assert(parseSettings(d.as<JsonVariantConst>(),s) && !*s.key);
    d["key"]="new";assert(!parseSettings(d.as<JsonVariantConst>(),s));
    d["rules"][1]["mask"]=1;assert(parseSettings(d.as<JsonVariantConst>(),s));
    assert(!endpoint("http://test/x")&&!endpoint("https://evil@test/x")&&!endpoint("https://test/x?key=x"));
    Decision result;d.clear();
    d["mood"]=3;d["level"]=54;d["minutes"]=1;d["beat"]=true;
    assert(result.parse(d.as<JsonVariantConst>()));
    d["level"]=101;assert(!result.parse(d.as<JsonVariantConst>()));
    d["level"]=70;d["motor"]=1;assert(!result.parse(d.as<JsonVariantConst>()));
}
struct IO {
    static uint8_t regs[256];
    static bool failStop;
    static bool read(uint8_t r,uint8_t& v){v=regs[r];return true;}
    static bool write(uint8_t r,uint8_t v){if(r==1 && v==0x40 && failStop)return false;regs[r]=v;return true;}
};
uint8_t IO::regs[256]={0xE0};bool IO::failStop=false;
static void motor(){
    Gen2::HeartbeatBench<IO> b;
    assert(b.probe()&&b.pair(200,true)&&IO::regs[4]==8);
    IO::regs[12]=0;b.tick(250,false,true);
    assert(!b.active()&&!strcmp(b.state(),"done"));
    assert(b.pair(1000,false)&&IO::regs[4]==7);
    IO::failStop=true;b.cancel();assert(!strcmp(b.state(),"stop_unconfirmed"));
    IO::regs[0]=0;assert(!b.probe()&&!strcmp(b.state(),"wrong_chip"));
}
int main(){
    actions();authority();recovery();codec();motor();
    printf("PASS: OS sensor/pose/hold, lease handover, stale/duplicate replies, bounded history, mood decay, settings, key redaction and motor guard\n");
}
