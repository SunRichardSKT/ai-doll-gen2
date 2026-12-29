// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include "os_runtime.h"
#include "os_page_asset.h"
namespace Empathy {
static void state(JsonObject o,uint64_t now){
    trim(now);
    o["device"]=apName;o["version"]=VERSION;o["revision"]=config.revision;
    o["name"]=config.name;o["clock"]=wallTime();o["restoring"]=restorePending;
    o["storage"]=eventStorageReady && book && !storageError;
    o["mode"]=config.mode;o["heart"]=heart.state();o["bpm"]=heart.bpm(now);
    o["fault"]=bool(heart.fault);o["paused"]=maintenance();
    o["ai"]=inbox.connected(now)?External:apiReady(now)?Model:Local;
    o["api"]=!config.api?"off":WiFi.status()!=WL_CONNECTED?"wifi":!systemWallTime()?"clock":apiState;
    o["waiting"]=inbox.count;
    if(inbox.count){o["owner"]=inbox.jobs[0].owner;o["action"]=inbox.jobs[0].rule.label;}
    o["dropped"]=inbox.dropped;
    o["recentVersion"]=historyRevision;
    o["recentCount"]=book&&!restorePending?book->phone.count:0;
    o["freeRam"]=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    o["minRam"]=heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    o["psram"]=ESP.getFreePsram();o["maxLoopMs"]=longestLoop;
    moodView(o,now);
    int angle=-1;
    o["reference"]=Gen2::osPose(angle);o["angle"]=angle;
    o["orientation"]=Gen2::currentOrientation();
    auto inputs=o["inputs"].to<JsonArray>();
    for(int i=0;i<Channels;i++) if(channels[i].configured&&channels[i].kind==DeviceKind::PRESSURE){
        auto c=inputs.add<JsonObject>();c["id"]=i;c["name"]=channels[i].name;
        c["enabled"]=enabled(i);c["on"]=channels[i].on;
        if(fresh(i,now)){c["raw"]=readings[i].raw;c["pressed"]=touches[i].active&&!touches[i].simulated;}
    }
}
static void historyPage(JsonObject o,uint64_t now,unsigned offset){
    trim(now);
    auto logs=o["items"].to<JsonArray>();
    unsigned count=book&&!restorePending?book->phone.count:0;
    o["total"]=count;
    for(unsigned i=offset;i<count && i<offset+12;i++){
        const Entry& e=book->phone.items[i];auto item=logs.add<JsonObject>();
        details(item,e,now);
        item["source"]=e.source;item["owner"]=e.owner;item["mood"]=e.mood;
        item["level"]=e.level;item["minutes"]=e.minutes;item["beat"]=e.beat;
    }
}
static void fail(const char* msg,int code=400){
    JsonDocument out;out["error"]=msg;sendJson(code,out);
}
static const char* commit(JsonVariantConst v,JsonObject out,uint64_t now,bool rotate){
    if(v["revision"]!=config.revision) return "设置已更新，请重新读取";
    std::unique_ptr<Settings> next(new(std::nothrow) Settings(config));
    if(!next) return "内存不足";
    if(!rotate){
        const char* error=parseSettings(v,*next);
        if(error) return error;
    }else if(!next->external) return "请先开启外部 AI 并保存";
    bool issue=next->external && (!config.external || rotate);
    if(issue) randomHex().toCharArray(next->client,sizeof(next->client));
    if(!next->external) memset(next->client,0,sizeof(next->client));
    if(next->external && strlen(next->client)!=32) return "生成授权码失败";
    next->revision++;
    restore(now,true);
    if(!saveImage(ProfilePath,*next)) return "无法写入角色设置，请检查存储";
    if(next->mode!=config.mode) heart.pause();
    if(!next->external || issue){inbox.lease=0;session="";}
    config=*next;
    restartInputs();
    for(auto& t:nextVirtual) t=0;
    retryAt=0;apiState="idle";
    if(issue) out["clientKey"]=String(config.client);
    trim(now);flush(now);
    return nullptr;
}
static bool readBody(JsonDocument& doc,unsigned maxBytes){
    const String& body=web.arg("plain");
    if(!body.length()||body.length()>maxBytes||deserializeJson(doc,body,DeserializationOption::NestingLimit(6))
       || !doc.is<JsonObject>()){fail("请求格式或大小错误");return false;}
    return true;
}
static void phone(){
    if(!originOK() || web.header("X-Setup-Token")!=token){fail("需要设备配对令牌",403);return;}
    JsonDocument out;
    auto result=out.to<JsonObject>();
    uint64_t now=touchNow();
    if(web.method()==HTTP_POST){
        JsonDocument in;
        if(!readBody(in,12288)) return;
        String op=in["op"]|"";
        if(op=="stop"){
            heart.pause();
            // An in-flight decision may still change mood. Never carry its
            // permission to pulse across an explicit stop.
            for(unsigned i=0;i<inbox.count;i++) inbox.jobs[i].rule.beat=false;
            if(config.mode!=Off){
                config.mode=Off;++config.revision;
                if(!saveImage(ProfilePath,config)){storageError=true;heart.lock("storage");fail("已暂停，关闭模式写入失败",503);return;}
                flush(now);
            }
        }else if(maintenance()){fail("试读、校准或升级期间暂停互动",409);return;}
        else if(op=="touch"){
            int i;
            if(!number(in["index"],i,0,2)){fail("未知动作");return;}
            if(now<nextVirtual[i]){fail("动作冷却中",429);return;}
            if(!enqueue(now,config.virtuals[i],i+1)){fail("正在处理其他动作，稍后重试",429);return;}
            nextVirtual[i]=now+config.virtuals[i].cooldown;
            process(now);
        }else if(op=="save"||op=="rotate"){
            const char* error=commit(in["config"],result,now,op=="rotate");
            if(error){fail(error,409);return;}
        }else if(op=="retry"){
            if(!heart.retry()){fail("驱动检查未通过，请检查 J3、电源和接线",409);return;}
        }else if(op=="test"){
            if(!config.api || WiFi.status()!=WL_CONNECTED || !systemWallTime()){fail("请先保存 API 配置，连接 Wi-Fi 并等待校时");return;}
            if(inbox.count||!dispatch(config,0,"Connection test only. Return neutral, level 1, minutes 3, beat false.")){
                fail("网络任务繁忙或内存不足，稍后重试",409);return;
            }
        }else{fail("未知操作");return;}
    }else if(web.arg("view")=="config"){
        settingsView(result["config"].to<JsonObject>(),config);
    }else if(web.arg("view")=="history"){
        historyPage(result,now,web.arg("offset").toInt());sendJson(200,out);return;
    }
    state(result,touchNow());
    if(out.overflowed()){fail("内存不足",503);return;}
    sendJson(200,out);
}
// A dedicated capability. Device administrators and archive clients never
// receive this bearer on a status read, and this bearer cannot edit settings.
static void client(){
    if(!originOK()||!config.external||!*config.client||web.header("Authorization")!=String("Bearer ")+config.client){
        fail("Unauthorized",401);return;
    }
    JsonDocument in,out;
    if(!readBody(in,1024)) return;
    uint64_t now=touchNow();expire(now);
    String op=in["op"]|"", key=in["session"]|"";
    if(op=="open"){
        if(inbox.connected(now)){fail("Session occupied",409);return;}
        session=randomHex();
        if(session.length()!=32){fail("Session unavailable",503);return;}
        out["session"]=session;
    }else if(!inbox.connected(now)||session!=key){fail("Expired session",409);return;}
    else if(op=="close"){
        detach(now);out["closed"]=true;sendJson(200,out);return;
    }else if(op=="decide"){
        Decision d;
        if(maintenance() || !inbox.count || !inbox.accepts(now,External,inbox.jobs[0].id) ||
           idOf(inbox.jobs[0])!=(in["id"]|"")){fail("Stale decision",409);return;}
        if(!d.parse(in["decision"])){fail("Invalid decision");return;}
        complete(now,d);out["accepted"]=true;
    }else if(op!="poll"){fail("Unknown operation");return;}
    inbox.lease=now+15000;
    out["leaseMs"]=15000;
    if(!maintenance() && inbox.count && inbox.jobs[0].owner==External)
        context(out["pending"].to<JsonObject>(),now);
    else out["pending"]=nullptr;
    sendJson(200,out);
}
static void routes(){
    web.on("/os",HTTP_GET,[]{
        web.sendHeader("Content-Encoding","gzip");web.sendHeader("Cache-Control","no-store");
        web.send_P(200,"text/html; charset=utf-8",(const char*)OS_PAGE_GZIP,sizeof(OS_PAGE_GZIP));
    });
    web.on("/api/os",HTTP_GET,phone);
    web.on("/api/os",HTTP_POST,phone);
    web.on("/api/os/ai",HTTP_POST,client);
}
}
