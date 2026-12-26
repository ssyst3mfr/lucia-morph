#pragma once
#include <cassert>

namespace morph {
inline void repairChecks(){
    // Each constant must still be the slot it claims to be in the local game data.
    const auto slotOf=[](Pair p){return lookup(uint32_t(p));};
    for(auto p:luciaBase)assert(slotOf(p));
    assert(slotOf(luciaBase[0])==hash("heads")&&slotOf(luciaBase[1])==hash("eyecaps"));
    assert(slotOf(luciaBase[2])==hash("eyes")&&slotOf(luciaBase[3])==hash("teeth"));
    assert(slotOf(luciaBase[4])==hash("bodyuppers")&&slotOf(luciaBase[5])==hash("bodylowers"));
    assert(slotOf(luciaBase[7])==hash("brows")&&slotOf(luciaBase[8])==hash("browscolor"));
    assert(slotOf(luciaBase[9])==hash("lashes")&&slotOf(luciaBase[10])==hash("lashescolor"));
    assert(slotOf(luciaHair[0])==hash("hair")&&slotOf(luciaHair[1])==hash("haircolor"));
    assert(slotOf(luciaClothes[0])==hash("tanktops")&&slotOf(luciaClothes[1])==hash("shorts")&&slotOf(luciaClothes[2])==hash("shoes"));
    std::vector<uint32_t> once;
    for(auto p:luciaBase){assert(std::find(once.begin(),once.end(),slotOf(p))==once.end());once.push_back(slotOf(p));}

    const auto join=[](Parts a,const Parts& b){a.insert(a.end(),b.begin(),b.end());return a;};
    const Parts full(std::begin(luciaBase),std::end(luciaBase));
    // Nothing left: she comes back complete and dressed.
    const auto fromNothing=missingParts({},false);
    assert(includes(fromNothing,full)&&has(fromNothing,luciaClothes[0])&&has(fromNothing,luciaHair[0]));
    assert(repaired(fromNothing,{})&&missingParts(fromNothing,true).empty());
    // Clothes, hair and an NPC body still worn: they stay, only the empty slots are filled.
    const Pair shirt=sample(hash("shirts"),0),hair=sample(hash("hair"),0);
    const Pair upper=sample(hash("bodyuppers"),0),lower=sample(hash("bodylowers"),0);
    const Parts noHead={shirt,hair,upper,lower};
    const auto head=missingParts(noHead,true);
    assert(has(head,luciaHead)&&!has(head,storySkin[0])&&!has(head,storySkin[1]));
    assert(!has(head,luciaHair[0])&&!has(head,luciaHair[1])&&!has(head,luciaClothes[0]));
    assert(repaired(join(noHead,head),noHead)&&!repaired(noHead,noHead));
    // Head present, body gone: her head is never doubled.
    const Parts noBody={luciaHead,shirt};
    const auto body=missingParts(noBody,true);
    assert(!has(body,luciaHead)&&has(body,storySkin[0])&&has(body,storySkin[1])&&repaired(join(noBody,body),noBody));
    // A complete look, hers or a morph, is left alone, bald or naked included.
    const Parts healthy={luciaHead,upper,lower};
    assert(missingParts(healthy,false).empty()&&missingParts({sample(hash("heads"),1),upper,lower},true).empty());
    puts("PASS repair fills only Lucia's missing parts and leaves a complete look alone");

    RepairWatch watch;
    assert(!watch.due(1000,true,noHead)&&!watch.due(6900,true,noHead)&&watch.due(7000,true,noHead));
    assert(!watch.due(8000,true,noHead)&&watch.due(14000,true,noHead));
    assert(!watch.due(15000,true,noHead)&&!watch.due(60000,true,noHead));
    assert(!watch.due(61000,false,noHead)&&watch.due(67000,true,noHead));
    RepairWatch loading;
    assert(!loading.due(1000,true,{})&&!loading.due(5000,true,noHead)&&!loading.due(8000,true,noHead));
    assert(!loading.due(9000,true,healthy)&&!loading.due(12000,true,noHead)&&!loading.due(17000,true,noHead));
    const Pair modded=0x44e21c9000000001ull;
    assert(!lookup(uint32_t(modded)));
    RepairWatch other;
    assert(foreign({modded})&&!foreign({0x000000000bf1ad68ull})&&!other.due(1000,true,{modded})&&!other.due(9000,true,{modded}));
    assert(same(withoutForeign({modded,shirt,hair}),{shirt,hair})&&same(withoutForeign(noHead),noHead));
    puts("PASS automatic repair waits for a stable look, stops after two tries and never touches another mod's items");
}
}
