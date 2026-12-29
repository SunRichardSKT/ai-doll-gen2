// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include "os_model.h"
#include "os_store.h"
#include "os_heart.h"

namespace Empathy {
static_assert(MAX_CHANNELS==Channels,"Update action masks with channel count");
static uint64_t inspectionUntil=0;
static bool wasPaused=false;
static uint32_t longestLoop=0;
static uint32_t historyRevision=0;
static uint64_t lastTick=0;

static bool apiReady(uint64_t now){
    return config.api && WiFi.status()==WL_CONNECTED && systemWallTime() && now>=retryAt;
}
static String idOf(const Event& e){return touchBoot+"-"+String(e.id);}
static void detach(uint64_t now){
    session="";
    inbox.detach(apiReady(now));
}
static void expire(uint64_t now){
    if(inbox.lease && !inbox.connected(now)) detach(now);
    while(inbox.count && now-inbox.jobs[0].at>=120000){inbox.pop();++inbox.dropped;}
}
static void restartInputs(){
    detector.reset();inbox.count=0;inspectionUntil=touchNow()+300;
}
static void resetFor(const String& name){
    if(name=="set_gen2_pose_reference" || name=="set_gen2_pressure_banks" ||
       name=="set_channel_state" || name=="set_channel_config" || name=="set_input_enabled" ||
       name=="set_operating_mode" || name=="set_sensor_config" || name=="apply_pressure_calibration" ||
       name=="set_gen2_inspection" || name=="capture_pressure_calibration") restartInputs();
}
static bool enabled(int i){
    const ChannelConfig& c=channels[i];
    return sensorEnabled && physicalChannel(c) && c.kind==DeviceKind::PRESSURE && c.mux>=0 && c.mux<8;
}
static bool fresh(int i,uint64_t now){
    const auto& v=readings[i];
    return enabled(i) && !Gen2::powerFault() && v.valid && v.source=="sensor" && now-v.at<=500;
}
static void moodView(JsonObject out,uint64_t now){
    uint8_t strength=mood.strength(now);
    out["mood"]=strength?mood.kind:0;
    out["level"]=strength;out["seconds"]=strength?(mood.remaining(now)+999)/1000:0;
}
static void details(JsonObject out,const Summary& row,uint64_t now){
    out["label"]=row.label;out["mask"]=row.mask;out["pose"]=row.pose;
    out["age"]=(stamp(now)-row.at)/1000;
}
static void context(JsonObject out,uint64_t now){
    trim(now);
    const Event& e=inbox.jobs[0];
    out["id"]=idOf(e);out["name"]=config.name;out["character"]=config.character;
    moodView(out["state"].to<JsonObject>(),now);
    out["minMinutes"]=config.low;out["maxMinutes"]=config.high;
    auto action=out["current"].to<JsonObject>();
    writeRule(action,e.rule);
    action["source"]=e.source?"virtual":"physical";
    action["beat"]=e.rule.beat && config.mode==Interaction && !heart.fault;
    auto parts=action["parts"].to<JsonArray>();
    for(int i=0;i<Channels;i++) if(e.rule.mask&(1<<i)) parts.add(channels[i].name);
    auto recent=out["recent"].to<JsonArray>();
    if(book&&!restorePending) for(unsigned i=0;i<book->ai.count;i++)
        details(recent.add<JsonObject>(),book->ai.items[i],now);
}
static void complete(uint64_t now,const Decision& decision){
    const Event& e=inbox.jobs[0];
    Entry item;
    item.at=stamp(e.at);item.source=e.source;item.owner=e.owner;
    strcpy(item.label,e.rule.label);item.mask=e.rule.mask;item.pose=e.rule.pose;
    item.mood=decision.mood;
    if(decision.mood!=Keep){
        item.level=decision.level;item.minutes=config.duration(decision.minutes);
        mood.set(now,item.mood,item.level,item.minutes);
    }
    item.beat=e.rule.beat && decision.beat && heart.request();
    if(book){
        book->phone.push(item,config.phoneMinutes,config.phoneCount);
        if(!e.source) book->ai.push(item,config.aiMinutes,config.aiCount);
        ++historyRevision;
        if(!flushAt) flushAt=now+2500;
    }
    inbox.pop();
}
static bool enqueue(uint64_t now,const Rule& r,uint8_t source){
    restore(now,true);expire(now);
    return inbox.push(now,r,source,apiReady(now));
}
static void sense(uint64_t now){
    if(now<inspectionUntil) return;
    bool noise=now<heart.quietUntil || Gen2::heartBusy();
    for(int i=0;i<Channels;i++){
        const auto& v=readings[i];const auto& t=touches[i];
        detector.inputs[i].read(v.at,fresh(i,now) && !(t.active&&t.simulated),
            v.raw<=channels[i].off,t.active,t.id,t.started,noise);
    }
    int angle=-1;
    bool valid=Gen2::osPose(angle);
    int winner=detector.match(config,now,valid,angle,noise);
    if(winner>=0) enqueue(now,config.rules[winner],Physical);
}
static void pollModel(uint64_t now,bool paused){
    Exchange* x=nullptr;
    if(!exchanging || xQueueReceive(finished,&x,0)!=pdTRUE) return;
    exchanging=false;
    // A stop changes the profile revision without cancelling the mood decision.
    // Other configuration edits invalidate the whole inbox.
    if(x->revision==config.revision || (x->id && inbox.accepts(now,Model,x->id))){
        apiState=x->ok?"ok":x->status==200?"invalid":x->status?"http_error":"network_error";
        retryAt=x->ok?0:now+30000;
        if(!paused && inbox.accepts(now,Model,x->id)){
            if(x->ok) complete(now,x->decision);
            else inbox.jobs[0].owner=Local;
        }
    }
    delete x;
}
static void process(uint64_t now){
    if(!inbox.count) return;
    Event& e=inbox.jobs[0];
    if(e.owner==External) return;
    if(e.owner==Model){
        if(exchanging || remotePending) return;
        if(apiReady(now)){
            JsonDocument doc;
            context(doc.to<JsonObject>(),now);
            String payload=encode(doc);
            if(!doc.overflowed() && payload.length()==measureJson(doc) && dispatch(config,e.id,payload)) return;
            retryAt=now+30000;
        }
        e.owner=Local;
    }
    Decision d;
    d.mood=e.rule.mood;d.level=e.rule.level;d.minutes=e.rule.minutes;d.beat=e.rule.beat;
    complete(now,d);
}
static void begin(){
    beginStore();heart.begin();
}
static void tick(){
    uint64_t now=touchNow();
    if(lastTick && now-lastTick>longestLoop) longestLoop=now-lastTick;
    lastTick=now;
    bool paused=maintenance();
    heart.tick(now);
    expire(now);pollModel(now,paused);
    if(paused!=wasPaused){restartInputs();wasPaused=paused;}
    if(paused) return;
    restore(now);
    sense(now);
    process(now);
    if(flushAt && now>=flushAt && !Gen2::heartBusy() && !exchanging) flush(now);
}
}
