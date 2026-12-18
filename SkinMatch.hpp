#pragma once

// RGB medians are used as starting estimates for the game's tint shader.
// Measurements from ModMee (GPL-3.0-or-later), with credit to KLVS and Z-ROX.
struct PaletteEntry {uint32_t id,state; int zone,r,g,b;};
constexpr PaletteEntry palette[]={
#include "SkinPalette.inc"
};
struct MatchOffsets {
    int upperTone=0,lowerTone=0,upperWarmth=0,lowerWarmth=0;
    bool known=false;
    bool operator!=(const MatchOffsets& b)const{
        return upperTone!=b.upperTone||lowerTone!=b.lowerTone||
            upperWarmth!=b.upperWarmth||lowerWarmth!=b.lowerWarmth||known!=b.known;
    }
};
const PaletteEntry* skinSample(morph::Pair item,int zone){
    const auto id=uint32_t(item), variant=uint32_t(item>>32);
    auto it=std::lower_bound(std::begin(palette),std::end(palette),id,
        [](const PaletteEntry& e,uint32_t key){return e.id<key;});
    const PaletteEntry* match=nullptr;
    for(;it!=std::end(palette)&&it->id==id;++it){
        if(it->state!=variant||it->zone!=zone)continue;
        if(match&&(match->r!=it->r||match->g!=it->g||match->b!=it->b))return nullptr;
        match=it;
    }
    return match;
}
MatchOffsets skinOffsets(const morph::Parts& items){
    if(!morph::has(items,morph::luciaHead))return {};
    const auto target=skinSample(morph::storySkin[0],1);
    if(!target)return {};
    morph::Pair upper=0,lower=0;
    for(auto item:items){
        const auto category=morph::lookup(uint32_t(item));
        if(category==morph::hash("bodyuppers")){
            if(upper)return {};
            upper=item;
        }else if(category==morph::hash("bodylowers")){
            if(lower)return {};
            lower=item;
        }
    }
    if(upper==morph::storySkin[0]&&lower==morph::storySkin[1])return {0,0,0,0,true};
    const auto calculate=[&](const PaletteEntry* sample,int& tone){
        if(!sample)return;
        // A restrained brightness estimate. Positive tone darkens.
        const float gap=.25f*(sample->r-target->r)+.60f*(sample->g-target->g)+.15f*(sample->b-target->b);
        tone=std::abs(gap)<5.f?0:std::clamp(int(std::lround(gap/3.f)),-12,12);
        // A colour sample does not predict the shader's red/blue response.
        // Leave warmth at the player's manual setting.
    };
    MatchOffsets result;
    const auto up=skinSample(upper,1),down=skinSample(lower,0);
    calculate(up,result.upperTone);
    calculate(down,result.lowerTone);
    result.known=up&&down;
    return result;
}
#ifdef CHECK_MENU
void testSkinMatch(){
    const auto mandy=skinOffsets({morph::luciaHead,0x44e21c90806b7d17ull,0x44e21c902d338191ull});
    assert(mandy.known&&mandy.upperTone>0&&mandy.lowerTone>0&&mandy.upperTone<=12&&mandy.lowerTone<=12);
    assert(mandy.upperWarmth==0&&mandy.lowerWarmth==0);
    const auto shared=skinOffsets({morph::luciaHead,morph::storySkin[0],morph::storySkin[1]});
    assert(shared.known&&!shared.upperTone&&!shared.lowerTone);
    assert(!skinOffsets({0x44e21c90806b7d17ull,0x44e21c902d338191ull}).known);
    assert(!skinOffsets({morph::luciaHead,0x44e21c90806b7d17ull,0x44e21c902d338191ull,morph::storySkin[0]}).known);
    assert(!skinSample(0x00000000806b7d17ull,1));
    puts("PASS separate automatic body tones from the verified Mandy and Lucia skin samples");
}
#endif
