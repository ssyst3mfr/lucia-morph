#pragma once

// The two skeleton routines and layout are documented by ModMee / Z-ROX.
// The process-owned relay never calls into this ASI, including after Insert.
namespace previewPose {
constexpr uintptr_t poseRva=0x04da5740, updateRva=0x04da4db0, skeletonRva=0x04e258a0;
constexpr uint64_t magic=0x4c4d504f53453132ull;
constexpr char envKey[]="LUCIA_MORPH_PREVIEW_POSE_V2";
constexpr size_t maxSlots=2048, floatsPerSlot=12;
constexpr uint8_t poseSignature[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0x28,1,0,0};
constexpr uint8_t updateSignature[]={0x56,0x57,0x48,0x83,0xec,0x28,0x8b,0x81,0xd4,1,0,0,0x85,0xc0,0x7e,0x4a};
constexpr uint8_t skeletonSignature[]={0x56,0x48,0x83,0xec,0x20,0x48,0x89,0xce,0xe8,0x43,0,0,0,0x48,0x85,0xc0,0x74,0x1e};
struct Shared {
    volatile LONG64 skeleton=0;
    volatile LONG gate=0;
    LONG pad=0;
    uintptr_t part=0;
    int slots=0,bones=0;
    unsigned qwords=0;
    volatile LONG applied=0;
    uint64_t marker=0;
    uintptr_t target=0;
    uint64_t pad2=0;
    float locals[maxSlots*floatsPerSlot]{};
};
static_assert(offsetof(Shared,locals)==0x40&&offsetof(Shared,qwords)==0x20);
Shared* livePose=nullptr;

size_t emit(void* code, Shared* data, void* original, void* update){
    // Save the normal result; only the designated preview rig is eligible.
    // After the original poses it, replay its local matrices and rebuild globals.
    unsigned char stub[]={
        0x53,0x56,0x57,0x41,0x54,0x48,0x83,0xec,0x28,0x48,0x89,0xcb,
        0x48,0xb8,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0xd0,
        0x49,0x89,0xc4,0x49,0xba,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
        0x00,0x49,0x3b,0x1a,0x75,0x6d,0xf0,0x41,0x0f,0xba,0x6a,0x08,
        0x00,0x72,0x64,0x49,0x3b,0x1a,0x75,0x58,0x48,0x8b,0x43,0x18,
        0x49,0x3b,0x42,0x10,0x75,0x4e,0x8b,0x83,0xd8,0x01,0x00,0x00,
        0x41,0x3b,0x42,0x18,0x75,0x42,0x8b,0x83,0xd4,0x01,0x00,0x00,
        0x41,0x3b,0x42,0x1c,0x75,0x36,0x48,0x8b,0x3b,0x48,0x81,0xff,
        0x00,0x00,0x01,0x00,0x72,0x2a,0x49,0x8d,0x72,0x40,0x41,0x8b,
        0x4a,0x20,0xfc,0xf3,0x48,0xa5,0x48,0x89,0xd9,0x48,0xb8,0x00,
        0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0xd0,0x49,0xba,0x00,
        0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xf0,0x41,0xff,0x42,0x24,0xf0,0x41,0x0f,0xba,0x72,
        0x08,0x00,0x4c,0x89,0xe0,0x48,0x83,0xc4,0x28,0x41,0x5c,0x5f,
        0x5e,0x5b,0xc3
    };
    memcpy(stub+14,&original,8);
    memcpy(stub+29,&data,8);
    memcpy(stub+119,&update,8);
    memcpy(stub+131,&data,8);
    memcpy(code,stub,sizeof stub);
    return sizeof stub;
}
void stop(){
    if(livePose)InterlockedExchange64(&livePose->skeleton,0);
}

#ifndef CHECK_MENU
uintptr_t knownBase=0;
bool sig(uintptr_t addr,const uint8_t* expected,size_t n){
    uint8_t bytes[24]{};
    return n<=sizeof bytes&&tint::safe_read(addr,bytes,n)&&!memcmp(bytes,expected,n);
}
bool install(){
    if(livePose)return true;
    knownBase=reinterpret_cast<uintptr_t>(getGameBase());
    if(!knownBase||getGameVersion()!=1794606036u)return false;
    const auto target=knownBase+poseRva,update=knownBase+updateRva;
    char location[64]{};
    unsigned long pid=0;unsigned long long saved=0;
    const auto count=GetEnvironmentVariableA(envKey,location,DWORD(sizeof location));
    if(count&&count<sizeof location&&sscanf_s(location,"%lu %llx",&pid,&saved)==2&&pid==GetCurrentProcessId()){
        uint64_t tag=0;uintptr_t oldTarget=0;
        if(tint::rd(saved+offsetof(Shared,marker),tag)&&tag==magic&&
           tint::rd(saved+offsetof(Shared,target),oldTarget)&&oldTarget==target){
            livePose=reinterpret_cast<Shared*>(saved);
            return true;
        }
    }
    if(!sig(target,poseSignature,sizeof poseSignature)||!sig(update,updateSignature,sizeof updateSignature)||
       !sig(knownBase+skeletonRva,skeletonSignature,sizeof skeletonSignature)){
        logLine("Lucia Morph | preview pose engine signature mismatch");return false;
    }
    const auto status=MH_Initialize();
    if(status!=MH_OK&&status!=MH_ERROR_ALREADY_INITIALIZED)return false;
    auto page=static_cast<unsigned char*>(VirtualAlloc(nullptr,4096+sizeof(Shared),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    DWORD old=0;
    if(!page)return false;
    if(!VirtualProtect(page,4096,PAGE_EXECUTE_READWRITE,&old)){VirtualFree(page,0,MEM_RELEASE);return false;}
    auto data=reinterpret_cast<Shared*>(page+4096);
    data->marker=magic;data->target=target;
    void* original=nullptr;
    auto gameEntry=reinterpret_cast<void*>(target);
    const auto hookStatus=MH_CreateHook(gameEntry,page,&original);
    if(hookStatus!=MH_OK){
        tint::logf("Lucia Morph | preview pose hook creation failed (%d)",int(hookStatus));
        VirtualFree(page,0,MEM_RELEASE);return false;
    }
    const size_t codeSize=emit(page,data,original,reinterpret_cast<void*>(update));
    auto record=reinterpret_cast<RUNTIME_FUNCTION*>(page+512);
    record->BeginAddress=0;record->EndAddress=DWORD(codeSize);record->UnwindData=528;
    // push RBX, RSI, RDI, R12; sub RSP, 40. Entries listed backwards.
    constexpr uint8_t unwind[]={1,9,5,0,9,0x42,5,0xc0,3,0x70,2,0x60,1,0x30,0,0};
    memcpy(page+528,unwind,sizeof unwind);
    bool registered=RtlAddFunctionTable(record,1,reinterpret_cast<DWORD64>(page))!=0;
    sprintf_s(location,"%lu %llx",GetCurrentProcessId(),reinterpret_cast<unsigned long long>(data));
    if(!registered||!VirtualProtect(page,4096,PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),page,4096)||
       !SetEnvironmentVariableA(envKey,location)||MH_EnableHook(gameEntry)!=MH_OK){
        if(registered)RtlDeleteFunctionTable(record);
        SetEnvironmentVariableA(envKey,nullptr);
        MH_RemoveHook(gameEntry);VirtualFree(page,0,MEM_RELEASE);return false;
    }
    livePose=data;
    return true;
}
uintptr_t getSkeleton(uintptr_t actor){
    if(!actor)return 0;
    __try {return reinterpret_cast<uintptr_t(*)(uintptr_t)>(knownBase+skeletonRva)(actor);}
    __except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
bool applied(){return livePose&&InterlockedCompareExchange64(&livePose->skeleton,0,0)&&InterlockedCompareExchange(&livePose->applied,0,0)>0;}
bool start(Entity actor,const char*& reason){
    reason="engine hook";
    if(!dummy()||actor!=view.actor||!install())return false;
    reason="actor lookup";
    tint::g_base=knownBase;
    if(!tint::site_ok(tint::S_ENTITY_TO_GUID))return false;
    const auto address=tint::ped_ptr_by_handle(actor);
    if(!address||tint::sk_model_of(address)!=vh::invoke<uint64_t>(model,actor))return false;
    reason="skeleton resolution";
    const auto skeleton=getSkeleton(address);
    uintptr_t locals=0,part=0;
    int slots=0,bones=0;
    if(!skeleton||!tint::rd(skeleton,locals)||locals<0x10000||(locals&15)||
       !tint::rd(skeleton+0x18,part)||!part||
       !tint::rd(skeleton+0x1d8,slots)||slots<1||slots>int(maxSlots)||
       !tint::rd(skeleton+0x1d4,bones)||bones<1||bones>4096)return false;
    reason="pose buffer";
    const size_t bytes=size_t(slots)*floatsPerSlot*sizeof(float);
    if(InterlockedCompareExchange(&livePose->gate,1,0)!=0)return false;
    const bool copied=tint::safe_read(locals,livePose->locals,bytes);
    const bool finite=copied&&std::all_of(livePose->locals,livePose->locals+slots*floatsPerSlot,
        [](float value){return std::isfinite(value);});
    if(finite){
        livePose->part=part;livePose->slots=slots;livePose->bones=bones;livePose->qwords=unsigned(bytes/8);
        InterlockedExchange(&livePose->applied,0);
        InterlockedExchange64(&livePose->skeleton,skeleton);
    }
    InterlockedExchange(&livePose->gate,0);
    if(finite)tint::logf("Lucia Morph | preview skeleton captured (%d slots)",slots);
    return finite;
}
#else
uintptr_t poseOriginal(void* skeleton){return reinterpret_cast<uintptr_t>(skeleton)+6;}
unsigned checkedUpdates=0;
void poseUpdate(void*){++checkedUpdates;}
void test(){
    auto page=VirtualAlloc(nullptr,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    assert(page);
    auto s=std::make_unique<Shared>();
    alignas(16) float pose[24]{};
    alignas(16) uint8_t skeleton[0x1e0]{};
    uintptr_t address=reinterpret_cast<uintptr_t>(pose),part=reinterpret_cast<uintptr_t>(skeleton);
    const int slots=2,bones=3;
    memcpy(skeleton,&address,sizeof address);
    memcpy(skeleton+0x18,&part,sizeof part);
    memcpy(skeleton+0x1d8,&slots,sizeof slots);
    memcpy(skeleton+0x1d4,&bones,sizeof bones);
    s->part=part;s->slots=slots;s->bones=bones;s->qwords=sizeof pose/8;
    s->locals[0]=.31f;s->locals[23]=1.25f;
    emit(page,s.get(),reinterpret_cast<void*>(poseOriginal),reinterpret_cast<void*>(poseUpdate));
    DWORD old=0;
    assert(VirtualProtect(page,4096,PAGE_EXECUTE_READ,&old)&&FlushInstructionCache(GetCurrentProcess(),page,4096));
    auto fn=reinterpret_cast<decltype(&poseOriginal)>(page);
    assert(fn(skeleton)==poseOriginal(skeleton)&&pose[0]==0&&checkedUpdates==0);
    s->skeleton=reinterpret_cast<LONG64>(skeleton);
    assert(fn(skeleton)==poseOriginal(skeleton)&&pose[0]==.31f&&pose[23]==1.25f&&checkedUpdates==1&&s->gate==0&&s->applied==1);
    s->part=0;
    pose[0]=0;
    assert(fn(skeleton)==poseOriginal(skeleton)&&pose[0]==0&&checkedUpdates==1&&s->applied==1);
    VirtualFree(page,0,MEM_RELEASE);
    puts("PASS static pose relay holds only the validated preview skeleton");
}
#endif
}
