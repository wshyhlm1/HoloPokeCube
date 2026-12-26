#pragma once
#include <stdint.h>
#include "habitat_index.h"

// Shared by the ESP32 and the deterministic desktop preview. Times are scene seconds.
enum Gesture { Quiet, Tap, DoubleTap, Shake, Blow, ClapTwice };
struct Life {
    enum Act {
        Idle, Chase, Power, Blackout, Windmill,
        Wait, Fish, Escape, Splash, Sneeze,
        Jelly, Mimic, Roulette, Roll, Deflate,
        Ferry, Aria, Freeze, Sail,
        Ache, Psychic, Orbit, Calm,
        Hide, Boo, Shadow, Wisps,
        Cuddle, Evolve, Hunt, Petals,
        Shades, Water, Spin, Bubbles,
        Song, Doodle, Encore, Puff,
        Feast, Snore, Stomp, Pop,
        Chomp, Jet, Skip, Torrent, Reeds
    };
    struct Role { Act daily[3], hand[4]; };
    static const Role& role(int p){
        static const Role roles[]={
            {{Chase,Blackout,Windmill},{Chase,Power,Blackout,Windmill}},
            {{Fish,Wait,Sneeze},{Wait,Fish,Splash,Sneeze}},
            {{Mimic,Jelly,Roll},{Jelly,Mimic,Roulette,Deflate}},
            {{Ferry,Aria,Freeze},{Aria,Ferry,Freeze,Sail}},
            {{Ache,Orbit,Psychic},{Ache,Psychic,Orbit,Calm}},
            {{Hide,Wisps,Boo},{Hide,Shadow,Wisps,Boo}},
            {{Hunt,Petals,Evolve},{Cuddle,Evolve,Hunt,Petals}},
            {{Water,Shades,Spin},{Shades,Water,Spin,Bubbles}},
            {{Song,Doodle,Puff},{Song,Doodle,Encore,Puff}},
            {{Snore,Feast,Stomp},{Feast,Snore,Stomp,Pop}},
            {{Reeds,Jet,Skip},{Chomp,Jet,Skip,Torrent}}
        };
        static_assert(sizeof(roles)/sizeof(*roles)==HD_PET_COUNT,"Missing role");
        return roles[p];
    }
    uint32_t seed=24137;
    unsigned pick(unsigned n){
        seed^=seed<<13; seed^=seed>>17; seed^=seed<<5;
        return seed%n;
    }
    Act act=Idle, ended=Idle, last[HD_PET_COUNT]={};
    // Resolve a tap against the story at the sample time. The animation
    // itself starts at confirmation, so its opening frames are never skipped.
    struct Hit {
        Act single=Idle, twice=Idle;
        bool reveal=false, valid=false;
    };
    Hit hitAt(float t)const{
        Hit hit;
        hit.valid=true;
        float age=t-since;
        if(age<0)return hit;
        Act context=act==Idle?ended:act;
        float late=age-duration;
        hit.reveal=impostor || (revealed && act==Deflate && automatic && age<=.40f);
        if(context==Fish && age>=2 && age<=7.30f)hit.single=Escape;
        if(context==Blackout && late<=.25f)hit.single=Power;
        if(context==Hide && late<=.25f)hit.single=Boo;
        if(context==Ache && late<=.25f)hit.single=Psychic;
        if(context==Song && late<=.25f)hit.single=Encore;
        if(context==Snore && late<=.25f)hit.single=Pop;
        if((context==Mimic || context==Roulette) && late<=.40f)hit.single=hit.twice=Deflate;
        return hit;
    }
    float since=0, duration=0, due=0;
    int variant=0, owner=-1, blooms=0;
    float evolvedAt=-100, burstAt=-100;
    int form=0;
    bool evolved(float t)const{return t>=evolvedAt && t<evolvedAt+15.f;}
    Gesture notice=Quiet;
    float noticeAt=-100;
    bool showNotice(float t)const{return notice!=Quiet && t>=noticeAt && t-noticeAt<1.26f;}
    bool automatic=false, impostor=false, revealed=false;
    bool busy(float t)const{return act!=Idle && t-since<duration;}
    void reset(int pet,float t,bool fake=false){
        notice=Quiet;revealed=false;ended=Idle;
        evolvedAt=burstAt=-100;owner=pet; act=Idle; automatic=false; impostor=fake && pet!=2 && pet!=10;
        since=t; due=t+2+pick(19)*.1f; blooms=0;
    }
    void start(Act a,float t,bool autonomous=false){
        since=t; act=a; ended=Idle; automatic=autonomous;
        variant=pick(30);
        if(autonomous) last[owner]=a;
        switch(a){
            case Chomp: duration=4.8f;break;
            case Evolve: duration=autonomous?8:15; break;
            case Fish: case Snore: case Song: duration=8; break;
            case Freeze: case Blackout: duration=6; break;
            case Wait: case Sneeze: duration=4.3f; break;
            case Escape: case Pop: case Boo: case Deflate: duration=2.6f; break;
            case Power: case Jelly: case Cuddle: case Splash: case Calm: duration=3.2f; break;
            default: duration=5.4f;
        }
    }
    void tick(int p,float t,Gesture input,bool sleep,const Hit& first,bool waiting){
        if(owner!=p || t<since)reset(p,t);
        if(revealed)p=2;
        if(sleep){notice=Quiet;evolvedAt=-100;act=ended=Idle;due=t+2;return;}
        if(input>=Tap && input<=ClapTwice){notice=input;noticeAt=t;}
        if(act!=Idle && !busy(t)){ended=act;act=Idle;due=t+2.4f+pick(32)*.1f;}
        if(input>=Tap && input<=Blow){
            if(input==Blow){
                impostor=false;
                form=(form+1+pick(2))%3;
                evolvedAt=burstAt=t;
            }else if(evolved(t)) burstAt=t;
            Hit hit=first.valid?first:hitAt(t);
            if(hit.reveal && input==DoubleTap){impostor=false;revealed=true;start(Deflate,t);return;}
            Act a=role(p).hand[input-Tap];
            if(input==Tap && hit.single!=Idle)a=hit.single;
            if(input==DoubleTap && hit.twice!=Idle)a=hit.twice;
            if(input==Shake && hit.single==Escape)a=Escape;
            if(a==Evolve && evolved(t))form=(form+1)%3;
            start(a,t);
        } else if(act==Idle && t>=due && !waiting){
            if(impostor){impostor=false;revealed=true;start(Deflate,t,true);return;}
            const Act* pool=role(p).daily;
            int i=pick(10);
            int j=i<4?0:i<8?1:2;
            if(pool[j]==last[p]) j=(j+1+pick(2))%3;
            if(evolved(t) && pool[j]==Evolve)j=0;
            start(pool[j],t,true);
        }
    }
};
