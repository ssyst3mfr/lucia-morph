#pragma once

namespace morph {
// The game's Sleek Bun, catalogue category Hairstyles (VISE / Kerosene data).
constexpr Pair previewBun=0x44e21c90bf6ff707ull, previewKnot=0x44e21c9096aa2f0dull;
constexpr uint32_t scalpTags[]={hash("hair"),hash("hairstyles"),hash("wigs")};
inline bool isPreviewCut(Pair item){
    const auto id=uint32_t(item);
    return id==uint32_t(previewBun)||id==uint32_t(previewKnot);
}

template<class Game>
bool stripPreviewHair(Game& game,unsigned handle,const Parts& before,Parts& remaining) {
    size_t removals=0;
    for(const auto tag:scalpTags) {
        while(game.removeTag(handle,tag)) {
            if(++removals>before.size())return false;
        }
    }
    if(!game.read(handle,remaining)||!includes(before,remaining))return false;
    bool removedById=false;
    for(const auto item:remaining) {
        if(isPreviewCut(item)||tagged(game.category(uint32_t(item)),scalpTags)){
            game.removeKit(handle,uint32_t(item));
            removedById=true;
        }
    }
    if(removedById&&(!game.read(handle,remaining)||!includes(before,remaining)))return false;
    return std::none_of(remaining.begin(),remaining.end(),[&](Pair item){
        return isPreviewCut(item)||tagged(game.category(uint32_t(item)),scalpTags);
    });
}

template<class Game>
bool previewWithClearFace(Game& game,unsigned handle,Plan& plan) {
    Parts before,remaining;
    if(!game.read(handle,before)||!stripPreviewHair(game,handle,before,remaining))return false;
    const auto removed=except(before,remaining);
    // Outfit pieces and the head itself must survive even if a game tag is broad.
    if(!includes(plan.original.face,removed)||!includes(remaining,plan.original.head)
       ||!includes(remaining,plan.donor.rest))return false;
    plan.original.face=except(plan.original.face,removed);
    plan.expected=except(plan.expected,removed);
    return plan.matches(remaining,true);
}
}
