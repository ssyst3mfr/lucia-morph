#pragma once
#include <cassert>

namespace morph {
// Run against the same category table as the plugin, with disposable collections.
struct Sample {
    Parts rows[2];
    bool reject=false;
    bool filter=true;
    bool read(unsigned h,Parts& data){data=rows[h];return true;}
    uint32_t category(uint32_t id){ return lookup(id); }
    bool removeTag(unsigned h,uint32_t tag){
        if(!filter) return false;
        auto& items=rows[h];
        auto it=std::find_if(items.begin(),items.end(),[&](Pair p){return category(uint32_t(p))==tag;});
        if(it==items.end()) return false;
        items.erase(it);
        return true;
    }
    void removeKit(unsigned h,uint32_t id){
        auto& v=rows[h];
        v.erase(std::remove_if(v.begin(),v.end(),[&](Pair p){return uint32_t(p)==id;}),v.end());
    }
    bool insert(unsigned h,Pair p){
        if(reject) return false;
        rows[h].push_back(p);
        return true;
    }
};
inline Pair sample(uint32_t cat,int index){
    for(auto& row:slots) if(row.category==cat && index--==0)
        return (uint64_t(hash("base"))<<32)|row.id;
    assert(false);
    return 0;
}
inline void checks(){
    for(bool story:{false,true}){
        Sample test{};
        Pair upper=0x44e21c900e906361ull,lower=0x44e21c90322b75c7ull;
        test.rows[0]={luciaHead,storySkin[0],storySkin[1],luciaTone};
        test.rows[1]={0x44e21c90e76ee9ccull,upper,lower};
        Plan p;
        assert(!assemble(test,0,1,p,{},story,true));
        assert(p.matches(test.rows[1],true)&&has(test.rows[1],luciaHead));
        assert(has(test.rows[1],upper)!=story&&has(test.rows[1],storySkin[0])==story);
        assert(!p.matches({upper,lower},true));
    }
    puts("PASS: preview, both skins, unchanged outfit and missing face");
    for(bool filter:{false,true}){
        Sample api{};
        api.filter=filter;
        const auto hair=sample(hash("hair"),0), brow=sample(hash("brows"),0);
        const auto upper=sample(hash("bodyuppers"),0), lower=sample(hash("bodylowers"),0);
        api.rows[0]={luciaHead,hair,brow,sample(hash("bodyuppers"),1)};
        api.rows[1]={sample(hash("heads"),0),upper,lower};
        auto normal=api;
        Plan applyPlan;
        assert(!assemble(normal,0,1,applyPlan));
        assert(has(normal.rows[1],hair));
        Plan previewPlan;
        assert(!assemble(api,0,1,previewPlan,{},false,true));
        assert(previewWithClearFace(api,1,previewPlan));
        assert(!has(api.rows[1],hair)&&includes(api.rows[1],{luciaHead,brow,upper,lower}));
        assert(api.insert(1,previewBun));
        const auto withBun=api.rows[1]; Parts onlyFace;
        assert(stripPreviewHair(api,1,withBun,onlyFace));
        assert(same(except(withBun,onlyFace),{previewBun}));
    }
    puts("PASS preview scalp hair removal preserves the face, outfit and applied hairstyle");
    {
        Sample test{};
        Pair upper=0x44e21c900e906361ull,lower=0x44e21c90322b75c7ull;
        Pair shape=0x44e21c90535c3858ull,shirt=0x44e21c90112b02ccull;
        test.rows[0]={luciaHead,storySkin[0],storySkin[1]};
        test.rows[1]={0x44e21c90e76ee9ccull,upper,lower,shape};
        Plan result;
        assert(!assemble(test,0,1,result,{upper,lower,shirt},true));
        assert(result.matches(test.rows[1]));
        assert(includes(test.rows[1],{luciaHead,storySkin[0],storySkin[1],shirt,shape}));
        assert(same(result.removedSkin,{upper,lower}));
        test.rows[1].push_back(upper);
        assert(!result.matches(test.rows[1]));
        puts("PASS: optional story skin, donor layers and presets, stale body rejected");
    }
    {
        Sample api{};
        const Pair upper=0x44e21c90806b7d17ull,lower=0x44e21c902d338191ull;
        api.rows[0]={luciaHead,storySkin[0],storySkin[1]};
        api.rows[1]={sample(hash("heads"),0),upper,lower};
        Plan result;
        assert(!assemble(api,0,1,result,{},true,true,true));
        assert(includes(api.rows[1],{luciaHead,upper,lower,luciaTone}));
        assert(!has(api.rows[1],storySkin[0])&&!has(api.rows[1],storySkin[1]));
        puts("PASS Mandy body meshes survive initial apply with Lucia tone");
    }
    assert(lookup(uint32_t(luciaTone))==hash("skintone"));
    for(bool existing:{false,true}){
        Sample test{};
        test.rows[0]={luciaHead,sample(hash("bodyuppers"),0)};
        const Pair custom=0x44e21c9010db4714ull;
        if(existing)test.rows[0].push_back(custom);
        const Pair vicki=0x44e21c903f39c350ull;
        test.rows[1]={0x44e21c90e76ee9ccull,vicki,sample(hash("bodyuppers"),1)};
        Plan result;
        assert(!assemble(test,0,1,result));
        assert(result.matches(test.rows[1])&&!has(test.rows[1],vicki));
        assert(has(test.rows[1],luciaTone)==!existing&&has(test.rows[1],custom)==existing);
        assert(result.extraTone==(existing?0:luciaTone));
        assert(result.matches(result.expected));
    }
    puts("PASS: Lucia tone fallback, existing tone retained, donor tone removed");
    constexpr uint32_t essential[]={hash("heads"),hash("eyes"),hash("teeth"),
        hash("eyecaps"),hash("hair"),hash("brows"),hash("lashes"),hash("haircolor")};
    Sample original{};
    Parts expected;
    for(int i=0;i<2;++i){
        for(auto tag:essential){
            Pair p=sample(tag,i);
            original.rows[i].push_back(p);
            if(!i) expected.push_back(p);
        }
        for(auto tag:{hash("bodyuppers"),hash("bodylowers"),hash("shoes")}){
            Pair p=sample(tag,i);
            original.rows[i].push_back(p);
            if(i) expected.push_back(p);
        }
    }
    // Two heads and a shared item id with a different state.
    original.rows[0].push_back(sample(hash("heads"),2));
    expected.push_back(original.rows[0].back());
    original.rows[1][1]=original.rows[0][1]^(1ull<<32);
    for(bool filter:{true,false}){
        auto api=original; api.filter=filter;
        Plan p;
        assert(!assemble(api,0,1,p));
        assert(same(api.rows[1],expected) && p.matches(expected));
        assert(!p.matches(original.rows[0])&&!p.matches(original.rows[1]));
        auto wrong=expected;
        wrong.push_back(original.rows[1][0]);
        assert(!p.matches(wrong));
        Sample next{};
        next.rows[0]=api.rows[1];
        next.rows[1]=original.rows[1];
        next.rows[1].back()=sample(hash("shoes"),2);
        Plan again;
        assert(!assemble(next,0,1,again));
        assert(again.matches(next.rows[1])&&includes(next.rows[1],p.original.face));
        auto missingShared=next.rows[1];
        missingShared.erase(missingShared.begin());
        assert(!again.matches(missingShared));
        wrong=expected; wrong[1]^=1ull<<32;
        assert(!p.matches(wrong));
        wrong=expected; wrong.pop_back();
        assert(!p.matches(wrong));
        wrong=expected; wrong.erase(wrong.begin()+8);
        assert(!p.matches(wrong));
    }
    for(int i=0;i<2;i++){
        auto api=original;
        api.removeTag(i,hash("heads"));api.removeTag(i,hash("heads"));
        Plan p;
        assert(assemble(api,0,1,p));
    }
    auto api=original;
    api.reject=true;
    Plan p;
    assert(assemble(api,0,1,p));
    puts("PASS: merge, multi-head, variants, tag fallback, missing parts, refusal and live mismatch");
}
}
