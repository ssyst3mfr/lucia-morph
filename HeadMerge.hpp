#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

namespace morph {
// A kit and its state form one value. Never merge by kit name alone.
using Pair = uint64_t;
using Parts = std::vector<Pair>;
constexpr size_t limit = 1024;
constexpr uint32_t hash(const char* s) {
    uint32_t h=0;
    for(;*s;++s) { h+=uint8_t(*s); h+=h<<10; h^=h>>6; }
    h+=h<<3; h^=h>>11; return h+(h<<15);
}
static_assert(hash("heads")==0x378ad10c && hash("hair")==0x864b03ae);
static_assert(hash("bodyuppers")==0x3817131d && hash("bodylowers")==0x44925bfd);
// Start with the head itself. An eye, haircut or head accessory alone
// must never count as a successful match. "skin" would remove body parts.
constexpr uint32_t headTags[]={hash("heads"),0x4bfd27dd};
constexpr uint32_t detailTags[]={
    hash("head"),hash("eyes"),hash("teeth"),hash("eyecaps"),
    hash("proxyeyes"),hash("alteyes"),hash("proxyeyecaps"),hash("alteyecaps"),
    hash("proxyteeth"),hash("altteeth"),hash("proxyeyelashes"),hash("alteyelashes"),
    0xc9469a2bu,0x670e0ae9u,  // game eyebrow strands and eyebrow colour
    hash("hair"),hash("hairstyles"),hash("haircolor"),hash("haircolour"),
    hash("brows"),hash("eyebrows"),hash("lashes"),hash("eyelashes"),
    hash("browscolor"),hash("lashescolor"),hash("beardcolor"),
    hash("beard"),hash("stubble"),hash("facialhair"),hash("makeup"),
    hash("facepaint"),hash("eyeliner"),hash("lipstick"),hash("mascara"),
    hash("blush"),hash("skintone"),hash("makeuplipstick"),hash("makeupblush"),
    hash("makeupeyeshadow"),hash("makeupeyeliner"),hash("makeuplashes"),
    hash("makeupbrows"),hash("tattooface"),hash("wigs"),hash("chops"),
    hash("chopscolor"),hash("mustache"),hash("mustachecolor")
};
inline bool has(const Parts& set,Pair p){return std::find(set.begin(),set.end(),p)!=set.end();}
inline bool includes(const Parts& all,const Parts& subset){
    return std::all_of(subset.begin(),subset.end(),[&](Pair p){return has(all,p);});
}
inline Parts except(const Parts& all,const Parts& omit){
    Parts out;
    for(auto p:all) if(!has(omit,p)) out.push_back(p);
    return out;
}
inline bool same(const Parts& a,const Parts& b){
    return a.size()==b.size() && std::is_permutation(a.begin(),a.end(),b.begin());
}
struct Split { Parts head,face,rest,body; };
template<size_t N> bool tagged(uint32_t slot,const uint32_t (&tags)[N]){
    return std::find(tags,tags+N,slot)!=tags+N;
}
// Only operate on disposable collections. The saved appearance is separate.
template<class Game>
bool split(Game& game,unsigned handle,Split& out) {
    Parts all,withoutHead;
    if(!game.read(handle,all)||all.empty()||all.size()>limit) return false;
    for(auto p:all){
        auto slot=game.category(uint32_t(p));
        if(slot==hash("bodyuppers")||slot==hash("bodylowers")) out.body.push_back(p);
    }
    auto remove=[&](const auto& tags,const Parts& before,Parts& after){
        size_t remaining=all.size();
        for(auto tag:tags)
            while(game.removeTag(handle,tag)) {
                if(!remaining) return false;
                --remaining;
            }
        if(!game.read(handle,after)||!includes(before,after)) return false;
        // Some items inherit a category but do not expose it as a filter tag.
        // Remove those by their exact kit id, never by a generic skin tag.
        bool modified=false;
        for(auto p:after) if(tagged(game.category(uint32_t(p)),tags)){
            game.removeKit(handle,uint32_t(p));
            modified=true;
        }
        if(modified && (!game.read(handle,after)||!includes(before,after))) return false;
        for(auto p:after) if(tagged(game.category(uint32_t(p)),tags)) return false;
        return includes(after,out.body);
    };
    if(!remove(headTags,all,withoutHead)) return false;
    out.head=except(all,withoutHead);
    if(out.head.empty()) return false;
    if(!remove(detailTags,withoutHead,out.rest)||out.rest.empty()) return false;
    out.face=except(all,out.rest);
    return out.rest.size()+out.face.size()==all.size();
}
// player_story000_00: outfit 8F649793 includes head group 0BF1AD68
// and the skin kit below (tone tag B061EE76). Use the kit, not the colour hash.
constexpr Pair luciaHead=0x44e21c90144e6ee3ull, luciaTone=0x44e21c906e06857aull;
// Body group EE5BA3E6 in the same story outfit. Only replace matching slots.
constexpr Pair storySkin[]={0x44e21c90492eee75ull,0x44e21c9007d27af3ull,0x44e21c90343c3d48ull};
struct Plan {
    Parts removedSkin;
    Pair extraTone=0;
    Split original,donor;
    Parts expected,changed;
    bool matches(const Parts& live,bool preview=false) const {
        for(auto p:removedSkin)if(has(live,p))return false;
        if(original.head.empty() || !includes(live,original.face) || (!preview&&changed.empty())) return false;
        for(auto p:donor.face) if(p!=extraTone&&!has(original.face,p)&&has(live,p)) return false;
        return includes(live,donor.rest) && includes(live,expected);
    }
};
template<class Game>
bool completeLayers(Game& game,unsigned handle,Split& donor,const Parts& required){
    for(auto pair:required){
        if(has(donor.rest,pair))continue;
        if(!game.insert(handle,pair))return false;
        donor.rest.push_back(pair);
    }
    Parts actual;
    return game.read(handle,actual)&&same(actual,donor.rest);
}
template<class Game>
const char* assemble(Game& game,unsigned playerCopy,unsigned donorCopy,Plan& plan,const Parts& required={},bool story=false,bool preview=false,bool keepBody=false){
    if(playerCopy==donorCopy) return "Duplicate outfit collections";
    if(!split(game,playerCopy,plan.original)) return "Could not isolate the player's head";
    if(!split(game,donorCopy,plan.donor)) return "Could not isolate the NPC's head";
    if(!completeLayers(game,donorCopy,plan.donor,required))return "Incomplete outfit • Change cancelled";
    // This donor-only overlay is documented as corrupt outside Darner.
    // The donor meshes and the rest of the costume remain unchanged.
    constexpr uint32_t badDonorOverlay=0xbdee046eu;
    const auto overlay=std::find_if(plan.donor.rest.begin(),plan.donor.rest.end(),
        [&](Pair item){return uint32_t(item)==badDonorOverlay;});
    if(overlay!=plan.donor.rest.end()){
        plan.removedSkin.push_back(*overlay);
        game.removeKit(donorCopy,badDonorOverlay);
        plan.donor.rest.erase(overlay);
        Parts check;
        if(!game.read(donorCopy,check)||!same(check,plan.donor.rest))return "Could not remove donor color overlay";
    }
    if(story&&!keepBody){
        if(plan.original.head.size()!=1||plan.original.head.front()!=luciaHead)
            return "Switch to Lucia to use this skin";
        auto& rest=plan.donor.rest;
        const uint32_t cats[]={hash("bodyuppers"),hash("bodylowers"),0x9d283797};
        for(size_t i=0;i<3;i++){
            auto slot=[&](Pair p){return game.category(uint32_t(p))==cats[i];};
            auto it=std::find_if(rest.begin(),rest.end(),slot);
            if(it==rest.end()&&i==2)continue;
            if(!slot(storySkin[i])||std::count_if(rest.begin(),rest.end(),slot)!=1)
                return "Incompatible skin • Press T to use NPC skin";
            if(*it==storySkin[i])continue;
            plan.removedSkin.push_back(*it);
            game.removeKit(donorCopy,uint32_t(*it));
            if(!game.insert(donorCopy,storySkin[i]))return "Could not apply Lucia's skin";
            *it=storySkin[i];
        }
        Parts check;
        if(!game.read(donorCopy,check)||!same(check,rest))return "Outfit incompatible with this skin";
    }
    plan.changed=except(plan.donor.rest,plan.original.rest);
    if(plan.changed.empty()&&story&&!same(plan.original.rest,plan.donor.rest))
        plan.changed=except(plan.original.rest,plan.donor.rest);
    if(plan.changed.empty()&&!preview) return "Already wearing this outfit";
    plan.expected=plan.donor.rest;
    for(auto p:plan.original.face) {
        if(!game.insert(donorCopy,p)) return "Could not apply a player item";
        plan.expected.push_back(p);
    }
    Parts actual;
    if(!game.read(donorCopy,actual)||!same(actual,plan.expected)||!plan.matches(actual,preview))
        return "Outfit assembly incomplete";
    // The worn outfit may omit the skin kit. Keep all normal checks mandatory
    // and separately track the optional kit for post-apply diagnostics.
    if((!keepBody||story) && plan.original.head.size()==1 && plan.original.head.front()==luciaHead &&
       game.category(uint32_t(luciaTone))==hash("skintone") &&
       std::none_of(actual.begin(),actual.end(),[&](Pair p){
           return game.category(uint32_t(p))==hash("skintone");
       })){
        game.insert(donorCopy,luciaTone);
        if(!game.read(donorCopy,actual))return "Could not read skin tone";
        if(has(actual,luciaTone)){
            plan.extraTone=luciaTone;
            auto tinted=plan.expected;
            tinted.push_back(luciaTone);
            if(!same(actual,tinted))return "Skin tone changed the outfit";
        }else if(!same(actual,plan.expected))return "Skin tone changed the outfit";
    }
    return nullptr;
}
}
