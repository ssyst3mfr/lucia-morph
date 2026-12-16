#pragma once
struct OutfitKey {uint32_t model, outfit;};
struct LayerKey {uint32_t model,look,id,state;};
constexpr LayerKey underlayers[]={
#include <MorphLayers.inc>
};
morph::Parts requiredLayers(const PedCatalogEntry& row,unsigned look){
    morph::Parts result;
    if(!look)return result;
    const auto modelId=morph::hash(row.name);
    for(auto& k:underlayers)
        if(k.model==modelId&&k.look==look)
            result.push_back(uint64_t(k.state)<<32|k.id);
    return result;
}
constexpr OutfitKey catalog[]={
#include <MorphVariants.inc>
};
struct Choices{
    const OutfitKey* first;
    int count;
    unsigned at(int i)const{return i>=0&&i<count?first[i].outfit:0;}
};
Choices variants(const PedCatalogEntry& row){
    auto key=morph::hash(row.name);
    auto first=std::lower_bound(std::begin(catalog),std::end(catalog),key,
        [](OutfitKey e,unsigned k){return e.model<k;});
    auto end=first;
    while(end!=std::end(catalog)&&end->model==key) ++end;
    return {first,int(end-first)};
}
// VISE 1.0.2.1 hooks.model_outfits. Model requests own a separate streaming reference.
constexpr uint64_t freeModelLook=0x73D9CF64D8561193ull;
bool streamLook(uint64_t modelKey,uint32_t look,Entity& result){
    static bool disabled=false;
    auto b=static_cast<unsigned char*>(getGameBase());
    if(!b||disabled||!look||getGameVersion()!=1794606036u) return false;
    __try{
        if(memcmp(b+0xfb4c70,"\x56\x57\x53\x48\x83\xec\x20\x48",8)||
           memcmp(b+0x27946f0,"\x56\x48\x83\xec\x20\x48\x89\xce",8)||
           memcmp(b+0x7a0e80,"\x56\x57\x48\x83\xec\x78\x4c\x89",8)) return false;
        using List=const unsigned char*(*)(uint64_t);
        auto list=reinterpret_cast<List>(b+0xfb4c70)(modelKey);
        if(!list){logLine("MorphMenu | outfit list unavailable");return false;}
        uint32_t n=0; const unsigned char* entries=nullptr;
        memcpy(&n,list+4,4);memcpy(&entries,list+8,8);
        if(!n||n>4096||!entries) return false;
        bool known=false;
        for(unsigned i=0;i<n;++i) if(!memcmp(entries+32*i,&look,4)){known=true;break;}
        if(!known){logLine("MorphMenu | outfit type absent from live list");return false;}
        using Key=void*(*)(void*,uint64_t,uint32_t);
        using Start=void(*)(void*,const void*,uint8_t,const void*,const void*,const void*);
        alignas(16) unsigned char id[16]{},out[16]{};
        alignas(32) unsigned char context[32]{},ok[32]{},fail[32]{};
        reinterpret_cast<Key>(b+0x27946f0)(id,modelKey,look);
        reinterpret_cast<Start>(b+0x7a0e80)(out,id,6,context,ok,fail);
        if(memcmp(id,out,12)||memcmp(out,&look,4)){logLine("MorphMenu | streaming rejected");return false;}
        result={};memcpy(&result,out,12);return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){disabled=true;return false;}
}
