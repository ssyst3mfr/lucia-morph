#pragma once
#include "Collection.hpp"

// A save can keep a mod's look after that mod was removed. The game then loads
// Lucia without the parts it no longer finds: no head, no body, sometimes nothing.
namespace morph {
// Kit group 3A30A5F3 of player_story000_00 in packs.rpf, shared by 256 of her
// 272 outfits: head, eyes, teeth, skin meshes, brows, lashes and skin layers.
constexpr Pair luciaBase[]={
    luciaHead,
    0x44e21c90adb206b7ull,0x44e21c909b098d4eull,0x44e21c909a20772dull,  // eyecaps, eyes, teeth
    storySkin[0],storySkin[1],storySkin[2],
    0x44e21c902e50b2e8ull,0x44e21c90776b20b8ull,                      // brows and their colour
    0x44e21c905305781bull,0x44e21c9072c83830ull,                      // lashes and their colour
    0x44e21c9020b0fcc8ull,0x44e21c90117d2b10ull,0x44e21c9009ee558bull,
    0x44e21c903556a951ull,0x44e21c90c59b1098ull,0x44e21c909d40f390ull,
    0x44e21c909df06b83ull,0x44e21c90c4a50ff5ull,0x44e21c901058a252ull,
    0x44e21c905ba5864bull,0x44e21c9049400ca6ull,0x44e21c90446b58a5ull
};
// Her first story outfit (D67ACC2D): hair with its colour, then tank top, shorts and shoes.
constexpr Pair luciaHair[]={0x44e21c90c3705dc9ull,0x44e21c90afa8b4c2ull};
constexpr Pair luciaClothes[]={0x44e21c9018cd978dull,0x44e21c90daf6ac13ull,0x1e2f0834dc09f658ull};

inline bool hasSlot(const Parts& items,uint32_t slot){
    return std::any_of(items.begin(),items.end(),[&](Pair p){return lookup(uint32_t(p))==slot;});
}
inline bool headless(const Parts& worn){
    return std::none_of(worn.begin(),worn.end(),[](Pair p){return tagged(lookup(uint32_t(p)),headTags);});
}
inline bool bodiless(const Parts& worn){
    return !hasSlot(worn,hash("bodyuppers"))&&!hasSlot(worn,hash("bodylowers"));
}
// Every story outfit has a head and a body, so either one missing means a broken look.
inline bool broken(const Parts& worn){return headless(worn)||bodiless(worn);}
// An item absent from the game's own tables belongs to another mod and could be
// a head or a body. Groups (state 0) are containers, not items.
inline bool foreign(const Parts& worn){
    return std::any_of(worn.begin(),worn.end(),[](Pair p){return uint32_t(p>>32)&&!lookup(uint32_t(p));});
}
inline Parts withoutForeign(const Parts& worn){
    Parts kept;
    for(auto p:worn)if(!foreign({p}))kept.push_back(p);
    return kept;
}
// Fills the empty slots with Lucia's own parts. Nothing she wears is replaced.
inline Parts missingParts(const Parts& worn,bool dressed){
    Parts added;
    const auto fill=[&](Pair p){if(!hasSlot(worn,lookup(uint32_t(p))))added.push_back(p);};
    if(!broken(worn))return added;
    for(auto p:luciaBase)if(p!=luciaHead)fill(p);
    if(headless(worn))added.insert(added.begin(),luciaHead);
    if(!hasSlot(worn,hash("hair"))&&headless(worn))for(auto p:luciaHair)fill(p);
    if(!dressed)for(auto p:luciaClothes)fill(p);
    return added;
}
// The parts that must be back before the repair is reported as done.
inline bool repaired(const Parts& worn,const Parts& before){
    return !broken(worn)&&(!headless(before)||has(worn,luciaHead));
}
// Automatic repair: only after the same broken look was read for six seconds on
// the same character, so a look still loading is never touched. Two tries at most.
struct RepairWatch {
    static constexpr uint64_t settle=6000;
    uint64_t since=0;
    int tries=0;
    Parts seen;
    bool due(uint64_t now,bool sameCharacter,const Parts& worn){
        if(!sameCharacter){since=0;tries=0;}
        if(!headless(worn)||foreign(worn)){since=0;return false;}
        if(!since||!same(seen,worn)){since=now;seen=worn;return false;}
        if(now-since<settle||tries>=2)return false;
        ++tries;since=0;
        return true;
    }
};
}
