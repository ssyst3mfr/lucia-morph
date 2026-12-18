#pragma once

// Runtime layout for GTA VI 1.0.2.1, cross-checked against the local game.
// Thanks to KLVS and Z-ROX for the body-control layout, and ModMee for
// documenting the tested torso and limb control IDs.
namespace bodyShape {
constexpr uintptr_t entityFromId=0x04d9fa40, setControl=0x04f95310;
const tint::Site entitySite{entityFromId,{0x48,0x83,0xec,0x28,0xe8,0x17,0,0,0,0x48,0x85,0xc0,0x74,0x09}};
const tint::Site setterSite{setControl,{0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x58}};
constexpr uint32_t typeBodyControl=0x2deefadd;
constexpr uint32_t controls[]={
    0x722b3991,0xe79422cf,0xefc858c0,0x74a5940e,0xb65f7951,0x1d70bfc2,
    0x4c92b04a,0xb3925c52,0xfbc18785,0x47164eb7,0x7e5f130b,0x49c5ac98,
    0x0978bf99,0x596b89f1,0xb0c81e7f,0x9ffec641,0x6d8264ca,0xfb039566,
    0x525a6395,0x7636ca63,0xc8a41369,0x5a7029e5,0x083e8443,0x860a629a,
    0x2267feeb,0x798aa11f,0xf8ca1901,0x33c4e1ea,0xfc1aaed3,0x3f088cd7,
    0xab82da7b,0x9e37dc2e,0x37657a6b,0x5a502ae2,0x377b0101,0x48f90678,
    0xf9bc636e,0x12b6dd5f,0xb3e7142f,0x36c800c8,0xa064c82b,0x9b89a2b0,
    0x8a7d0c78,0xb2efcb7f,0xf9dc7b4c,0xc7717edf,0xa1aede2a,0x6c83d62b,
    0xa64a2b22,0xee16a69c,0xc0fd5915,0xa981e727
};
bool ready(){
    tint::g_base=reinterpret_cast<uintptr_t>(getGameBase());
    return getGameVersion()==1794606036u&&tint::site_ok(entitySite)&&tint::site_ok(setterSite)&&
        tint::site_ok(tint::S_ENTITY_TO_GUID);
}
constexpr uintptr_t modelLookup=0x000bf810;
const tint::Site modelSite{modelLookup,{0x56,0x57,0x55,0x53,0x48,0x85,0xc9,0x74,0x4b,0x44,0x8b,0x15,0xb4,0x64,0x61,0x07}};
uintptr_t lookupArchetype(uint64_t modelKey){
    uint32_t id=0x3fffff;
    __try{
        const auto address=reinterpret_cast<uintptr_t(*)(uint64_t,uint32_t*,uint8_t)>(tint::g_base+modelLookup)(modelKey,&id,0);
        return (id&0x3fffff)!=0x3fffff?address:0;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
float modelSize(uint64_t modelKey){
    if(!ready()||!tint::site_ok(modelSite))return 0;
    const auto arch=lookupArchetype(modelKey);
    float size=0;
    return arch&&tint::rd(arch+0x1cc,size)&&std::isfinite(size)&&size>=.85f&&size<=1.18f?size:0;
}
struct PoseMatrix { float e[16]; };
float liveRootSize(uintptr_t actor){
    PoseMatrix root{};
    if(!actor||!tint::rd(actor+0x40,root))return 0.f;
    const auto a=root.e[7],b=root.e[11];
    return std::isfinite(a)&&std::isfinite(b)&&std::abs(a-b)<=.0005f&&std::abs(a)<=.31f?1.f+a:0.f;
}
bool sameWorldPosition(const PoseMatrix& reference,const PoseMatrix& target){
    for(auto axis:{12,13,14})
        if(!std::isfinite(reference.e[axis])||!std::isfinite(target.e[axis])||
           std::abs(reference.e[axis]-target.e[axis])>.75f)return false;
    return true;
}
bool writeLiveSize(uintptr_t matrix,float scale){
    __try{
        auto fields=reinterpret_cast<volatile float*>(matrix);
        fields[7]=scale;fields[11]=scale;
        return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
void holdSize(uintptr_t actor,float size){
    if(actor<0x10000||!std::isfinite(size)||size<.85f||size>1.18f)return;
    const auto root=actor+0x40;
    PoseMatrix reference{};
    if(!tint::rd(root,reference))return;
    uintptr_t motion=0,render=0;
    tint::rd(actor+0x28,motion);tint::rd(actor+0x38,render);
    const uintptr_t matrices[]={root,motion?motion+0x160:0,motion?motion+0x1e0:0,render?render+0x50:0};
    for(auto address:matrices){
        PoseMatrix candidate{};
        if(address<0x10000||!tint::rd(address,candidate)||!sameWorldPosition(reference,candidate))continue;
        const float a=candidate.e[7],b=candidate.e[11];
        if(!std::isfinite(a)||!std::isfinite(b)||std::abs(a)>.31f||std::abs(a-b)>.0005f)continue;
        if(std::abs(a-(size-1.f))>.0005f)writeLiveSize(address,size-1.f);
    }
}
uintptr_t entityOf(uint32_t id){
    __try {return reinterpret_cast<uintptr_t(*)(uint32_t)>(tint::g_base+entityFromId)(id);}
    __except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
uintptr_t component(uintptr_t object,uint8_t type){
    if(object<0x10000||type>=22)return 0;
    uint8_t slots[6]{};
    if(!tint::safe_read(object+0x18+6u*type,slots,sizeof slots))return 0;
    for(uint8_t slot:slots){
        if(slot==0x1e)continue;
        uintptr_t component=0;
        if(slot<0x1e&&tint::rd(object+0xa0+8u*slot,component))return component;
        break;
    }
    return 0;
}
uintptr_t store(uintptr_t actor){
    if(actor<0x10000)return 0;
    uint32_t id=0;
    uint8_t outer=0,inner=0,indexType=0;
    if(!tint::rd(actor+0x9c,id)||!tint::rd(tint::g_base+0x0abc3b18,outer)||
       !tint::rd(tint::g_base+0x099a9fe8,inner)||!tint::rd(tint::g_base+0x0a95df30,indexType))return 0;
    uintptr_t owner=0,entries=0,result=0;
    const auto first=component(entityOf(id),outer);
    if(!first||!tint::rd(first+8,owner))return 0;
    const auto second=component(owner,inner);
    uint8_t index=0xff;
    if(!second||!tint::rd(second+0x18,entries)||entries<0x10000||
       !tint::rd(entries+0xc0+indexType,index)||index==0xff)return 0;
    return tint::rd(entries+0x10+8u*index,result)?result:0;
}
struct Record {uint32_t id,type;uint16_t reserved,slot;};
static_assert(sizeof(Record)==12);
Values readStore(uintptr_t model){
    Values result;
    uintptr_t entries=0,values=0;
    uint32_t count=0;
    if(model<0x10000||!tint::rd(model+0x20,entries)||!tint::rd(model+0x50,count)||
       !tint::rd(model+0x68,values)||!count||count>12000||entries<0x10000||values<0x10000)return result;
    std::vector<Record> list(count);
    if(!tint::safe_read(entries,list.data(),sizeof(Record)*list.size()))return result;
    for(const auto& item:list){
        if(item.type!=typeBodyControl||item.slot>=16384||
           std::find(std::begin(controls),std::end(controls),item.id)==std::end(controls))continue;
        float value=0;
        if(tint::rd(values+sizeof(float)*item.slot,value)&&std::isfinite(value)&&std::abs(value)<=8.f)
            result.emplace(item.id,value);
    }
    return result;
}
Values read(Entity who){
    if(!ready()||!live(who))return {};
    return readStore(store(tint::ped_ptr_by_handle(who)));
}
bool setValue(uintptr_t model,uint32_t id,float value){
    __try {
        reinterpret_cast<void(*)(uintptr_t,uint32_t,float)>(tint::g_base+setControl)(model,id,value);
        return true;
    } __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
unsigned apply(uintptr_t actor,const Values& expected){
    if(expected.empty()||!ready())return 0;
    const auto model=store(actor);
    unsigned changed=0;
    for(const auto& [id,value]:pending(readStore(model),expected)){
        if(!setValue(model,id,value))break;
        ++changed;
    }
    return changed;
}
unsigned applyTo(Entity who,const Values& expected){
    if(expected.empty()||!live(who)||!ready())return 0;
    return apply(tint::ped_ptr_by_handle(who),expected);
}
// A freshly dressed ped can publish its profile a few frames late. Keep
// reading until consecutive samples agree, within a short bound.
Values settled(Entity who){
    auto last=read(who);
    unsigned agreed=0;
    const auto deadline=GetTickCount64()+500;
    while(agreed<2&&GetTickCount64()<deadline&&live(who)){
        WAIT(0);WAIT(0);
        auto next=read(who);
        const bool same=!next.empty()&&next.size()==last.size()&&
            std::all_of(next.begin(),next.end(),[&](const auto& item){return last.count(item.first);})&&
            pending(last,next).empty();
        agreed=same?agreed+1:0;
        last=std::move(next);
    }
    return last;
}
void logShape(const char* label,const char* donor,const Values& values){
    const auto value=[&](uint32_t key){
        const auto it=values.find(key);
        return it==values.end()?std::numeric_limits<float>::quiet_NaN():it->second;
    };
    tint::logf("Lucia Morph | shape %s %s (%zu): bust %.3f / %.3f, hips %.3f, seat %.3f / %.3f, thigh %.3f",
        donor,label,values.size(),value(0x377b0101),value(0x48f90678),value(0x6c83d62b),
        value(0x5a502ae2),value(0xb65f7951),value(0x525a6395));
}
}
