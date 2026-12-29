// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include "os_engine.h"
#include <ArduinoJson.h>

namespace Empathy {
template<size_t N> bool field(JsonVariantConst value,char (&target)[N],bool optional=false){
    if(!value.is<const char*>()) return false;
    JsonString text=value.as<JsonString>();
    if((!optional&&!text.size()) || text.size()>=N || strlen(text.c_str())!=text.size()) return false;
    memmove(target,text.c_str(),text.size());
    memset(target+text.size(),0,N-text.size());
    return true;
}
template<typename T> bool number(JsonVariantConst v,T& dest,int low,int high){
    if(!v.is<int>()||v.as<int>()<low||v.as<int>()>high) return false;
    dest=v.as<int>();return true;
}
bool readRule(JsonVariantConst v,Rule& r,bool physical){
    if(!v["beat"].is<bool>()) return false;
    r.beat=v["beat"].as<bool>();
    return field(v["label"],r.label) && number(v["mask"],r.mask,0,65535)
        && number(v["pose"],r.pose,0,3) && (physical==bool(r.mask||r.pose))
        && number(v["hold"],r.hold,0,30000) && (!r.hold||r.mask)
        && number(v["cooldown"],r.cooldown,0,60000)
        && number(v["mood"],r.mood,0,Keep) && number(v["level"],r.level,1,100)
        && number(v["minutes"],r.minutes,1,180);
}
void writeRule(JsonObject out,const Rule& r){
    out["label"]=r.label;out["mask"]=r.mask;out["pose"]=r.pose;
    out["hold"]=r.hold;out["cooldown"]=r.cooldown;out["mood"]=r.mood;
    out["level"]=r.level;out["minutes"]=r.minutes;out["beat"]=r.beat;
}
bool endpoint(const char* url){
    if(strncmp(url,"https://",8)) return false;
    const char* path=strchr(url+8,'/');
    if(!path||path==url+8||!path[1]) return false;
    for(const char* p=url+8;*p;p++){
        if(*p<=32||*p>=127||strchr("@#?\\",*p)) return false;
        if(p<path && !isalnum(*p) && !strchr(".-:",*p)) return false;
    }
    return true;
}
const char* parseSettings(JsonVariantConst v,Settings& s){
    if(!field(v["name"],s.name)||!field(v["character"],s.character,true)
       || !number(v["low"],s.low,1,180)||!number(v["high"],s.high,s.low,180)
       || !number(v["phoneMinutes"],s.phoneMinutes,1,10080)
       || !number(v["aiMinutes"],s.aiMinutes,1,1440)
       || !number(v["phoneCount"],s.phoneCount,0,MaxPhone)
       || !number(v["aiCount"],s.aiCount,0,MaxAI)
       || !number(v["bpm"],s.bpm,55,90)||!number(v["mode"],s.mode,0,2))
        return "请检查角色名称、时间上下限、记录条数或心率";
    if(!v["rules"].is<JsonArrayConst>()||v["rules"].size()>MaxRules||
       !v["virtuals"].is<JsonArrayConst>()||v["virtuals"].size()!=3) return "实体规则最多 16 条，手机动作固定三项";
    s.count=0;
    for(auto item:v["rules"].as<JsonArrayConst>()){
        Rule& r=s.rules[s.count];
        if(!readRule(item,r,true)) return "请检查动作名称、触发条件和反馈参数";
        for(int j=0;j<s.count;j++){
            const Rule& other=s.rules[j];
            if(r.mask==other.mask && r.pose==other.pose && r.hold==other.hold) return "存在完全重复的触发条件";
        }
        ++s.count;
    }
    for(int i=0;i<3;i++) if(!readRule(v["virtuals"][i],s.virtuals[i],false)) return "请检查手机动作参数";
    if(!v["api"].is<bool>() || !v["external"].is<bool>()) return "请确认 AI 开关";
    s.api=v["api"].as<bool>();s.external=v["external"].as<bool>();
    const bool changed=!v["url"].is<const char*>() || strcmp(s.url,v["url"].as<const char*>());
    if(!field(v["url"],s.url,true)||!field(v["model"],s.model,true)
       || (*s.url && !endpoint(s.url))) return "请填写完整 HTTPS 接口路径，不含查询参数或账号";
    if(changed || (v["forget"]|false)) memset(s.key,0,sizeof(s.key));
    if(!v["key"].isNull() && !field(v["key"],s.key,true)) return "密钥长度不合适";
    for(const char* p=s.key;*p;p++) if(*p<=32||*p>=127) return "密钥不能含空格或控制字符";
    if(s.api && (!*s.key || !*s.model || !*s.url)) return "开启 API 需要地址、模型和密钥。更换地址需重新输入密钥";
    return nullptr;
}
void settingsView(JsonObject o,const Settings& s){
    o["revision"]=s.revision;o["name"]=s.name;o["character"]=s.character;
    o["mode"]=s.mode;o["bpm"]=s.bpm;o["low"]=s.low;o["high"]=s.high;
    o["phoneMinutes"]=s.phoneMinutes;o["phoneCount"]=s.phoneCount;
    o["aiMinutes"]=s.aiMinutes;o["aiCount"]=s.aiCount;
    o["external"]=s.external;o["api"]=s.api;o["url"]=s.url;o["model"]=s.model;
    o["hasKey"]=bool(*s.key);
    auto rules=o["rules"].to<JsonArray>(),virt=o["virtuals"].to<JsonArray>();
    for(int i=0;i<s.count;i++) writeRule(rules.add<JsonObject>(),s.rules[i]);
    for(const Rule& r:s.virtuals) writeRule(virt.add<JsonObject>(),r);
}
struct Decision {
    uint8_t mood=Keep,level=0;
    int minutes=0;
    bool beat=false;
    bool parse(JsonVariantConst v){
        if(!v.is<JsonObjectConst>()||v.size()!=4||!v["beat"].is<bool>()) return false;
        beat=v["beat"].as<bool>();
        return number(v["mood"],mood,0,Keep) && number(v["level"],level,1,100)
            && number(v["minutes"],minutes,1,10080);
    }
};
}
