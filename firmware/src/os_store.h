// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include "os_engine.h"
#include <memory>
#include <esp32s3/rom/crc.h>

namespace Empathy {
static Settings config;
static Mood mood;
static Detector detector;
static Inbox inbox;
static String session;
static uint64_t nextVirtual[3]={};
static bool restorePending=false, storageError=false;
static uint64_t flushAt=0;
static const char* const ProfilePath="/os-profile";
static const char* const JournalPath="/os-recent";
static const char* const Temporary="/os-write";
// Keep monotonic timestamps positive even for a week of restored items.
static uint64_t stamp(uint64_t now){return now+8*86400000ULL;}
static uint64_t wallTime(){
    uint64_t t=systemWallTime();
    if(!validDeviceTime(t)) t=deviceWallTime();
    return validDeviceTime(t)?t:0;
}
struct Journal {
    Recent<Entry,MaxPhone> phone;
    Recent<Summary,MaxAI> ai;
    Mood saved;
    uint64_t wall=0,when=0;
    uint32_t revision=0;
};
static Journal* book=nullptr;

// One versioned image per store. LittleFS rename commits the complete new file.
template<class T> bool saveImage(const char* path,const T& data){
    if(!eventStorageReady) return false;
    auto file=LittleFS.open(Temporary,"w");
    if(!file) return false;
    auto bytes=reinterpret_cast<const uint8_t*>(&data);
    uint32_t header[3]={0x4f530301,sizeof(T),crc32_le(0,bytes,sizeof(T))};
    bool ok=file.write(reinterpret_cast<uint8_t*>(header),sizeof(header))==sizeof(header)
        && file.write(bytes,sizeof(T))==sizeof(T);
    file.flush();
    ok=ok && !file.getWriteError() && file.size()==sizeof(T)+sizeof(header);
    file.close();
    if(ok && LittleFS.rename(Temporary,path)) return true;
    LittleFS.remove(Temporary);return false;
}
template<class T> bool loadImage(const char* path,T& data){
    auto file=LittleFS.open(path,"r");uint32_t header[3];
    auto bytes=reinterpret_cast<uint8_t*>(&data);
    return file && file.size()==sizeof(T)+sizeof(header)
        && file.read(reinterpret_cast<uint8_t*>(header),sizeof(header))==sizeof(header)
        && header[0]==0x4f530301 && header[1]==sizeof(T) &&
        file.read(bytes,sizeof(T))==sizeof(T) && crc32_le(0,bytes,sizeof(T))==header[2];
}
static void trim(uint64_t now){
    if(!book || restorePending) return;
    book->phone.trim(stamp(now),config.phoneMinutes,config.phoneCount);
    book->ai.trim(stamp(now),config.aiMinutes,config.aiCount);
}
template<class T,int N> void rebase(Recent<T,N>& log,uint64_t now,uint64_t old,uint64_t elapsed){
    unsigned kept=0;
    for(unsigned i=0;i<log.count && i<N;i++){
        uint64_t at=log.items[i].at;
        if(old<at || old-at>7*86400000ULL || elapsed>7*86400000ULL-(old-at)) continue;
        log.items[kept]=log.items[i];
        log.items[kept++].at=stamp(now)-(old-at)-elapsed;
    }
    log.count=kept;
}
static void restore(uint64_t now,bool force=false){
    if(!restorePending || !book) return;
    uint64_t wall=wallTime();
    if(!wall && !force && now<10000) return;
    restorePending=false;
    if(book->wall && wall>=book->wall && book->revision==config.revision){
        rebase(book->phone,now,book->when,wall-book->wall);
        rebase(book->ai,now,book->when,wall-book->wall);
        mood=book->saved;
        mood.resume(now,wall,mood.start);
        trim(now);
    }else{
        book->phone.count=book->ai.count=0;
        if(eventStorageReady && LittleFS.exists(JournalPath)) LittleFS.remove(JournalPath);
    }
}
static void flush(uint64_t now){
    if(!book || restorePending) return;
    uint64_t wall=wallTime();
    if(!wall){flushAt=now+10000;return;}
    trim(now);book->wall=wall;book->when=stamp(now);book->revision=config.revision;
    book->saved=mood;
    uint64_t age=now-mood.start+mood.carried;
    book->saved.start=wall>age?wall-age:0;
    // Remove discarded data from the next snapshot as well as from the live views.
    for(unsigned i=book->phone.count;i<MaxPhone;i++) book->phone.items[i]=Entry();
    for(unsigned i=book->ai.count;i<MaxAI;i++) book->ai.items[i]=Summary();
    bool ok=saveImage(JournalPath,*book);
    if(!ok) storageError=true;
    flushAt=ok?0:now+30000;
}
static void beginStore(){
    config.defaults();
    if(eventStorageReady && LittleFS.exists(ProfilePath)){
        std::unique_ptr<Settings> saved(new(std::nothrow) Settings());
        if(saved && loadImage(ProfilePath,*saved) && saved->count<=MaxRules && saved->mode<=Continuous)
            config=*saved;
        else storageError=true;
    }
    void* memory=heap_caps_malloc(sizeof(Journal),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    if(!memory){ storageError=true;return; }
    book=new(memory) Journal();
    if(eventStorageReady && LittleFS.exists(JournalPath)){
        restorePending=loadImage(JournalPath,*book) && book->phone.count<=MaxPhone && book->ai.count<=MaxAI;
        if(!restorePending){book->phone.count=book->ai.count=0;storageError=true;}
    }
}
}
