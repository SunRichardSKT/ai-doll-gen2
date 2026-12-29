// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
namespace Empathy {
static bool maintenance(){return otaActive||otaCommitted||calibration.engaged||Gen2::inspecting();}
struct Heart {
    const char* fault=nullptr;
    bool checked=false,requested=false,released=false,automatic=false;
    uint64_t next=0,quietUntil=0;
    uint32_t resets=0;
    void begin(){
        resets=Gen2::busResets();
        int lock=prefs.getUChar("os_stop",0);
        if(lock) fault=lock==2?"stop_unconfirmed":"locked";
    }
    void lock(const char* why){
        if(fault && !strcmp(fault,"stop_unconfirmed")) return;
        if(!fault || strcmp(why,"stop_unconfirmed")==0){
            fault=why;
            if(!prefs.putUChar("os_stop",!strcmp(why,"stop_unconfirmed")?2:1)) storageError=true;
        }
        checked=requested=automatic=false;
    }
    void pause(){
        Gen2::stopHeart();
        checked=requested=automatic=false;
        if(!strcmp(Gen2::heartState(),"stop_unconfirmed")) lock("stop_unconfirmed");
    }
    bool retry(){
        if(maintenance() || Gen2::powerFault() || Gen2::heartBusy() || !Gen2::checkHeart()) return false;
        if(!prefs.putUChar("os_stop",0)) return false;
        fault=nullptr;checked=true;resets=Gen2::busResets();return true;
    }
    bool request(){
        if(config.mode!=Interaction || !checked || fault || maintenance() || Gen2::heartBusy() ||
           Gen2::powerFault() || touchNow()<next) return false;
        requested=true;return true;
    }
    int bpm(uint64_t now) const {
        int intensity=mood.strength(now);
        int delta=(mood.kind==Calm?-8:mood.kind==Excited?18:10)*intensity/100;
        return constrain(int(config.bpm)+delta,55,90);
    }
    const char* state() const {
        if(fault) return fault;
        if(maintenance()) return "paused";
        if(Gen2::heartBusy()) return automatic?"playing":"bench";
        if(!config.mode) return "off";
        if(!checked) return "checking";
        return config.mode==Continuous?"running":"ready";
    }
    void tick(uint64_t now){
        bool down=digitalRead(Gen2::BootButton)==LOW;
        if(!down) released=true;
        if(Gen2::powerFault() || resets!=Gen2::busResets()){
            resets=Gen2::busResets();
            bool engaged=config.mode || Gen2::heartBusy();
            pause();
            if(engaged) lock(Gen2::powerFault()?"power_fault":"bus_reset");
            return;
        }
        if(maintenance()){pause();return;}
        if(fault) return;
        if(!config.mode){
            Gen2::tickHeartbeatBench(true);
            if(Gen2::heartBusy()) quietUntil=now+250;
            if(!strcmp(Gen2::heartState(),"stop_unconfirmed")) lock("stop_unconfirmed");
            return;
        }
        if(down){
            if(released){pause();lock("local_stop");}
            return;
        }
        if(now<1500) return;
        if(!checked){
            if(!Gen2::checkHeart()){
                const char* reason=Gen2::heartState();
                lock(!strcmp(reason,"idle")?"i2c":reason);
                return;
            }
            checked=true;
        }
        Gen2::serviceHeart();
        if(Gen2::heartBusy()){quietUntil=now+160;return;}
        if(automatic){
            automatic=false;
            if(strcmp(Gen2::heartState(),"done")){lock(Gen2::heartState());return;}
        }
        if(now<next || (config.mode!=Continuous && !requested)) return;
        requested=false;
        if(!Gen2::pulse(mood.kind==Calm || mood.strength(now)<55)){lock(Gen2::heartState());return;}
        automatic=true; quietUntil=now+160;next=now+60000/bpm(now);
    }
};
static Heart heart;
}
