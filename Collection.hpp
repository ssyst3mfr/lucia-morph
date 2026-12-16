#pragma once
#include "HeadMerge.hpp"
// Collection read protocol from VISE's 1.0.2.1 outfit_items profile and
// core/src/outfit_items.cpp. Never hold a game lock across a native or WAIT.
namespace morph {
struct Record {
    uint32_t count;
    Pair pairs[limit];
};
inline bool snapshot(unsigned id,Record& out){
    static bool disabled=false;
    if(disabled || getGameVersion()!=1794606036u || (id&65535u)==65535u) return false;
    auto base=static_cast<unsigned char*>(getGameBase());
    if(!base) return false;
    using Lock=void(*)(void*);
    using Lookup=const unsigned char*(*)(unsigned);
    auto mutex=base+0x7895ab8;
    auto enter=reinterpret_cast<Lock>(base+0x4b40);
    auto leave=reinterpret_cast<Lock>(base+0x4d9dab0);
    auto lookup=reinterpret_cast<Lookup>(base+0x2772490);
    bool ok=false;
    __try {
        const unsigned char a[]={0x41,0x57,0x41,0x56,0x56,0x57,0x55,0x53};
        const unsigned char b[]={0x48,0x8b,0x01,0xff,0x49,0x10,0x75,0x2a};
        const unsigned char c[]={0x0f,0xb7,0xc1,0x3b,0x05,0x3b,0x10,0x13};
        if(memcmp(base+0x4b40,a,sizeof a)||memcmp(base+0x4d9dab0,b,sizeof b)||
           memcmp(base+0x2772490,c,sizeof c)) return false;
        enter(mutex);
        __try {
            const auto r=lookup(id);
            if(r && r[0x7b]==1){
                const Pair* pairs=nullptr;
                memcpy(&out.count,r+0x4c,4);
                memcpy(&pairs,r+0x50,sizeof pairs);
                if(out.count<=limit && (!out.count || pairs)){
                    if(out.count) memcpy(out.pairs,pairs,out.count*sizeof(Pair));
                    ok=true;
                }
            }
        } __finally { leave(mutex); }
    } __except(EXCEPTION_EXECUTE_HANDLER){disabled=true;return false;}
    return ok;
}
constexpr uint64_t removeByTag=0xE046A2B252AF148Full,insertPair=0x702229C7017811F7ull;
constexpr uint64_t removeById=0x015459341C6A1F83ull;
struct Slot { uint32_t id,category; };
inline constexpr Slot slots[]={
#include <MorphKitSlots.inc>
};
inline uint32_t lookup(uint32_t id){
    auto result=std::lower_bound(std::begin(slots),std::end(slots),id,
        [](const Slot& s,uint32_t value){ return s.id<value; });
    return result!=std::end(slots)&&result->id==id ? result->category : 0u;
}
struct Game {
    uint32_t category(uint32_t id) const {return lookup(id);}
    void removeKit(unsigned handle,uint32_t id) const {vh::invoke<bool>(removeById,handle,id);}
    bool read(unsigned handle,Parts& data) const {
        Record record;
        if(!snapshot(handle,record)) {logLine("MorphMenu | snapshot unavailable");return false;}
        data.assign(record.pairs,record.pairs+record.count);
        for(auto p:data) if(!uint32_t(p)) return false;
        return true;
    }
    bool removeTag(unsigned handle,uint32_t tag) const {
        return vh::invoke<bool>(removeByTag,handle,tag);
    }
    bool insert(unsigned handle,Pair pair) const {
        return vh::invoke<bool>(insertPair,handle,pair);
    }
};
}
