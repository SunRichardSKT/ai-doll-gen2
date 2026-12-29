// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cmath>
#include <stdint.h>
#include <string.h>

// No Arduino dependencies. All times are milliseconds on one monotonic clock.
namespace Empathy {
constexpr int Channels = 16, MaxRules = 16, MaxPhone = 100, MaxAI = 20;
enum Owner : uint8_t { Local, External, Model };
enum Mode : uint8_t { Off, Interaction, Continuous };
enum Pose : uint8_t { Any, Flat, Upright, Inverted };
enum Action : uint8_t { Physical, Head, Hand, Hug };
enum Emotion : uint8_t { Neutral, Happy, Calm, Curious, Excited, Shy, Keep };
struct Rule {
    char label[37] = {};
    uint16_t mask = 0, hold = 0, cooldown = 1200;
    uint8_t pose = Any, mood = Happy, level = 65, minutes = 10;
    bool beat = true;
};
struct Settings {
    char name[37] = "小芽", character[385] = "温柔，好奇，喜欢被轻轻抱着。";
    uint16_t phoneMinutes = 1440, aiMinutes = 10;
    uint8_t phoneCount = 50, aiCount = 5, low = 3, high = 30;
    uint8_t bpm = 70, mode = Off, count = 0;
    bool external = false, api = false;
    Rule rules[MaxRules], virtuals[3];
    char url[257] = {}, model[81] = {}, key[257] = {}, client[33] = {};
    uint32_t revision = 1;

    void defaults() {
        const char* labels[] = {"摸头","握手","拥抱"};
        for(int i=0;i<3;i++){
            strcpy(virtuals[i].label,labels[i]);
            virtuals[i].mood = i==2 ? Calm : i==1 ? Curious : Happy;
        }
        for (int i=0;i<8;i++){
            Rule& r=rules[count++];
            strcpy(r.label,"触摸");
            r.mask=1U<<i;
        }
    }
    int duration(int value) const { return value<low ? low : value>high ? high : value; }
};
struct Mood {
    uint64_t start=0, carried=0;
    uint8_t kind=Neutral, level=0, minutes=0;
    uint64_t length() const { return minutes*60000ULL; }
    uint64_t remaining(uint64_t now) const {
        if (now<start || carried>=length() || now-start>=length()-carried) return 0;
        return length()-carried-(now-start);
    }
    uint8_t strength(uint64_t now) const {
        uint64_t left=remaining(now);
        if (!left) return 0;
        // Two half-lives followed by a smooth return to zero at the chosen limit.
        return uint8_t(roundf(level*(exp2f(2.0f*left/length())-1.0f)/3.0f));
    }
    void set(uint64_t now, uint8_t emotion, uint8_t power, uint8_t duration) {
        if(emotion==Keep) return;
        start=now; carried=0; kind=emotion; level=power; minutes=emotion==Neutral?0:duration;
    }
    bool resume(uint64_t now,uint64_t wall,uint64_t saved) {
        if(!saved || wall<saved || wall-saved>=length()){ *this=Mood(); return false; }
        start=now; carried=wall-saved; return true;
    }
};
struct Sensor {
    uint64_t sample=0, start=0, end=0;
    uint32_t touch=0;
    uint8_t lowSamples=0;
    bool down=false, used=false;
    void read(uint64_t at,bool valid,bool released,bool active,uint32_t id,uint64_t since,bool noise){
        if(!valid){ *this=Sensor();return; }
        if(sample==at) return;
        sample=at;
        if(!active && down){end=at;down=false;lowSamples=0;}
        if(!active){
            if(released && !noise){if(lowSamples<3) ++lowSamples;}
            else if(lowSamples<3) lowSamples=0;
        } else if(id!=touch){
            touch=id; down=lowSamples==3 && !noise; start=since;
            used=false; end=0; lowSamples=0;
        }
    }
};
struct Detector {
    Sensor inputs[Channels];
    uint64_t next[MaxRules]={}, lastStable=0, motion=0;
    uint8_t prior=Any;
    void reset(){ *this=Detector(); }
    // A pose needs a valid saved reference. A moving reading is not a fault.
    int match(const Settings& s,uint64_t now,bool valid,int angle,bool noise){
        uint8_t changed=Any;
        uint64_t from=lastStable;
        if(!valid){prior=Any;lastStable=motion=0;}
        else if(angle<0){
            if(!motion) motion=now;
            if(now-motion>8000){prior=Any;lastStable=0;}
        } else {
            uint8_t p=angle<=25?Flat:angle>=155?Inverted:angle>=65&&angle<=115?Upright:Any;
            if(p){
                if(!noise && prior && prior!=p) changed=p;
                prior=p; lastStable=now; motion=0;
            }
        }
        if(noise) return -1;
        int chosen=-1, rank=-1;
        for(int i=0;i<s.count;i++){
            const Rule& r=s.rules[i];
            if((r.pose && r.pose!=changed) || (!r.mask && !r.pose)) continue;
            bool fits=true,allDown=true;
            uint64_t latestStart=0,earliestEnd=now;
            for(int j=0;j<Channels;j++) if(r.mask & (1U<<j)){
                const Sensor& v=inputs[j];
                bool overlap=v.end && (r.pose ? v.end>=from && now-v.end<=1300 : now-v.end<=300);
                if((!v.down&&!overlap) || (!r.pose && v.used)){fits=false;break;}
                if(v.start>latestStart) latestStart=v.start;
                if(!v.down){allDown=false;if(v.end<earliestEnd) earliestEnd=v.end;}
            }
            if(!fits || earliestEnd<latestStart+r.hold) continue;
            // A short press sharing a mask with a hold must wait for release.
            // Give other parts of a chord a short window to join the first press.
            if(allDown && !r.pose){
                for(int k=0;k<s.count;k++){
                    const Rule& other=s.rules[k];
                    if(other.pose || (other.mask&r.mask)!=r.mask) continue;
                    if((other.mask==r.mask && other.hold>r.hold) ||
                       (other.mask!=r.mask && now-latestStart<180)){fits=false;break;}
                }
            }
            int score=(r.pose?1000000:0)+__builtin_popcount(r.mask)*40000+r.hold;
            if(fits && score>rank){rank=score;chosen=i;}
        }
        if(chosen>=0){
            const Rule& r=s.rules[chosen];
            for(int j=0;j<Channels;j++) if(r.mask & (1U<<j)) inputs[j].used=true;
            if(now<next[chosen]) return -1;
            next[chosen]=now+r.cooldown;
        }
        return chosen;
    }
};
struct Event {
    uint32_t id=0;
    uint64_t at=0;
    uint8_t source=Physical, owner=Local;
    Rule rule;
};
struct Inbox {
    static constexpr unsigned Capacity=8;
    Event jobs[Capacity];
    unsigned count=0;
    uint64_t lease=0;
    uint32_t seq=0, dropped=0;
    bool connected(uint64_t now) const { return now<lease; }
    void detach(bool api){
        lease=0;
        for(unsigned i=0;i<count;i++) if(jobs[i].owner==External)
            jobs[i].owner=api?Model:Local;
    }
    bool push(uint64_t now,const Rule& rule,uint8_t source,bool api){
        if(count>=Capacity){++dropped;return false;}
        Event& e=jobs[count++];
        e.id=++seq; e.at=now; e.source=source; e.rule=rule;
        e.owner=connected(now)?External:api?Model:Local;
        return true;
    }
    bool accepts(uint64_t now,uint8_t who,uint32_t id) const {
        return count && jobs[0].id==id && jobs[0].owner==who &&
            (who!=External || connected(now)) && now-jobs[0].at<120000;
    }
    void pop(){
        if(!count) return;
        for(unsigned i=1;i<count;i++) jobs[i-1]=jobs[i];
        --count;
    }
};
struct Summary {
    uint64_t at=0;
    char label[37]={};
    uint16_t mask=0;
    uint8_t pose=0;
};
struct Entry : Summary {
    uint8_t source=0, owner=0, mood=Keep, level=0, minutes=0;
    bool beat=false;
};
template<class Item,int N> struct Recent {
    Item items[N];
    unsigned count=0;
    void trim(uint64_t now,uint16_t minutes,unsigned limit){
        if(limit>N) limit=N;
        while(count && (count>limit || now<items[count-1].at ||
              now-items[count-1].at>=minutes*60000ULL)) --count;
    }
    void push(const Item& item,uint16_t minutes,unsigned limit){
        if(!limit) return;
        if(count<N) ++count;
        for(unsigned i=count-1;i>0;i--) items[i]=items[i-1];
        items[0]=item;
        trim(item.at,minutes,limit);
    }
};
}
