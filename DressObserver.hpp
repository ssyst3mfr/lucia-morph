#pragma once

// The detour records the dress request and forwards the original call byte for byte.
// The small thunk and its data belong to the game process so Insert can reload
// the ASI without leaving a callback into an unloaded module.
namespace dressObserver {
constexpr uintptr_t dressRva=0x02778520;
constexpr unsigned char signature[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,
    0x48,0x81,0xec,0x08,0x01,0x00,0x00};
constexpr char key[]="LUCIA_MORPH_SHOP_OBSERVER_V1";
constexpr uint64_t magic=0x4C4D53484F503031ull;
struct Shared {
    volatile LONG64 actor;
    volatile LONG lock;
    volatile LONG sequence;
    unsigned char look[12];
    uint64_t stamp;
    uintptr_t target;
};
static_assert(offsetof(Shared,actor)==0&&offsetof(Shared,lock)==8&&offsetof(Shared,sequence)==12&&offsetof(Shared,look)==16);
Shared* channel=nullptr;
bool hookLibraryReady(MH_STATUS status){
    return status==MH_OK||status==MH_ERROR_ALREADY_INITIALIZED;
}

void makeThunk(void* output,Shared* data,void* original){
    // Preserve flags, RAX, R10 and R11. If RCX matches the watched actor,
    // copy the 12-byte look in RDX under a nonblocking lock, then tail jump.
    unsigned char bytes[]={
        0x9c,0x50,0x41,0x52,0x41,0x53,0x49,0xba,0x00,0x00,0x00,0x00,
        0x00,0x00,0x00,0x00,0x49,0x3b,0x0a,0x75,0x2c,0x48,0x81,0xfa,
        0x00,0x00,0x01,0x00,0x72,0x23,0xf0,0x41,0x0f,0xba,0x6a,0x08,
        0x00,0x72,0x1a,0x48,0x8b,0x02,0x44,0x8b,0x5a,0x08,0x49,0x89,
        0x42,0x10,0x45,0x89,0x5a,0x18,0x41,0xff,0x42,0x0c,0xf0,0x41,
        0x0f,0xba,0x72,0x08,0x00,0x41,0x5b,0x41,0x5a,0x58,0x9d,0xff,
        0x25,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
        0x00
    };
    memcpy(bytes+8,&data,sizeof data);
    memcpy(bytes+77,&original,sizeof original);
    memcpy(output,bytes,sizeof bytes);
}

#ifndef CHECK_MENU
bool install(){
    if(channel)return true;
    const auto base=reinterpret_cast<uintptr_t>(getGameBase());
    if(!base||getGameVersion()!=1794606036u)return false;
    const auto target=base+dressRva;
    char location[64]{};
    unsigned long pid=0;
    unsigned long long address=0;
    const auto length=GetEnvironmentVariableA(key,location,DWORD(sizeof location));
    if(length&&length<sizeof location&&sscanf_s(location,"%lu %llx",&pid,&address)==2&&pid==GetCurrentProcessId()){
        MEMORY_BASIC_INFORMATION region{};
        auto saved=reinterpret_cast<Shared*>(address);
        if(VirtualQuery(saved,&region,sizeof region)&&region.State==MEM_COMMIT&&region.Protect==PAGE_READWRITE&&
           address>=reinterpret_cast<uintptr_t>(region.BaseAddress)&&
           region.RegionSize>=sizeof(Shared)&&address-reinterpret_cast<uintptr_t>(region.BaseAddress)<=region.RegionSize-sizeof(Shared)&&
           saved->stamp==magic&&saved->target==target){
            channel=saved;
            return true;
        }
    }
    unsigned char actual[sizeof signature]{};
    if(!tint::safe_read(target,actual,sizeof actual)||memcmp(actual,signature,sizeof signature))return false;
    const auto init=MH_Initialize();
    if(!hookLibraryReady(init))return false;
    auto pages=static_cast<unsigned char*>(VirtualAlloc(nullptr,8192,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
    if(!pages){return false;}
    auto data=reinterpret_cast<Shared*>(pages+4096);
    data->stamp=magic;data->target=target;
    auto site=reinterpret_cast<void*>(target);
    void* original=nullptr;
    DWORD old=0;
    // MinHook validates the destination before it creates the trampoline.
    if(!VirtualProtect(pages,4096,PAGE_EXECUTE_READWRITE,&old)){
        logLine("Lucia Morph | shop hook could not make the destination executable");
        VirtualFree(pages,0,MEM_RELEASE);return false;
    }
    const auto created=MH_CreateHook(site,pages,&original);
    if(created!=MH_OK){
        char line[180];
        sprintf_s(line,"Lucia Morph | shop hook creation failed: %s",MH_StatusToString(created));
        logLine(line);
        VirtualFree(pages,0,MEM_RELEASE);return false;
    }
    makeThunk(pages,data,original);
    sprintf_s(location,"%lu %llx",GetCurrentProcessId(),reinterpret_cast<unsigned long long>(data));
    const bool ready=VirtualProtect(pages,4096,PAGE_EXECUTE_READ,&old)&&FlushInstructionCache(GetCurrentProcess(),pages,4096)&&
        SetEnvironmentVariableA(key,location);
    const auto enabled=ready?MH_EnableHook(site):MH_UNKNOWN;
    if(enabled!=MH_OK){
        char line[180];sprintf_s(line,"Lucia Morph | shop hook activation failed: %s",MH_StatusToString(enabled));logLine(line);
        SetEnvironmentVariableA(key,nullptr);
        MH_RemoveHook(site);VirtualFree(pages,0,MEM_RELEASE);return false;
    }
    channel=data;
    logLine("Lucia Morph | shop dress observer installed");
    return true;
}
#endif
void watch(uintptr_t actor){
    if(channel)InterlockedExchange64(&channel->actor,static_cast<LONG64>(actor));
}
LONG latest(){
    return channel?InterlockedCompareExchange(&channel->sequence,0,0):0;
}
bool receive(LONG& last,unsigned char (&look)[12]){
    if(!channel||InterlockedCompareExchange(&channel->lock,1,0)!=0)return false;
    const LONG next=channel->sequence;
    if(next!=last)memcpy(look,channel->look,sizeof look);
    InterlockedExchange(&channel->lock,0);
    if(next==last)return false;
    last=next;
    return true;
}
#ifdef CHECK_MENU
uint64_t sampleDress(uintptr_t actor,const void* look,uint64_t other){
    return actor+reinterpret_cast<uintptr_t>(look)+other;
}
void test(){
    auto page=VirtualAlloc(nullptr,4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    assert(page);
    Shared data{};
    makeThunk(page,&data,reinterpret_cast<void*>(sampleDress));
    DWORD old=0;
    assert(VirtualProtect(page,4096,PAGE_EXECUTE_READ,&old)&&FlushInstructionCache(GetCurrentProcess(),page,4096));
    auto call=reinterpret_cast<decltype(&sampleDress)>(page);
    const unsigned char in[12]={1,2,3,4,0,0,0,0,7,8,9,10};
    data.actor=0x45678;
    assert(call(0x98765,in,13)==sampleDress(0x98765,in,13)&&data.sequence==0);
    assert(call(0x45678,in,17)==sampleDress(0x45678,in,17)&&data.sequence==1&&!memcmp(in,data.look,12));
    data.lock=1;
    assert(call(0x45678,in,11)==sampleDress(0x45678,in,11)&&data.sequence==1&&data.lock==1);
    VirtualFree(page,0,MEM_RELEASE);
    puts("PASS dress observer forwards calls and observes only the watched PC actor");
    // Exercise the real MinHook path with the same prologue as the game.
    auto synthetic=static_cast<unsigned char*>(VirtualAlloc(nullptr,8192,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE));
    assert(synthetic&&MH_Initialize()==MH_OK);
    assert(hookLibraryReady(MH_Initialize()));
    const unsigned char tail[]={0x4c,0x89,0xc0,0x48,0x81,0xc4,0x08,0x01,0,0,0x5b,0x5d,0x5f,0x5e,
        0x41,0x5c,0x41,0x5d,0x41,0x5e,0x41,0x5f,0xc3};
    memcpy(synthetic,signature,sizeof signature);
    memcpy(synthetic+sizeof signature,tail,sizeof tail);
    void* original=nullptr;
    auto destination=synthetic+4096;
    assert(MH_CreateHook(synthetic,destination,&original)==MH_OK);
    data.lock=0;data.sequence=0;
    makeThunk(destination,&data,original);
    assert(VirtualProtect(destination,4096,PAGE_EXECUTE_READ,&old));
    assert(FlushInstructionCache(GetCurrentProcess(),synthetic,8192));
    assert(MH_EnableHook(synthetic)==MH_OK);
    auto attached=reinterpret_cast<decltype(&sampleDress)>(synthetic);
    assert(attached(0x45678,in,37)==37&&data.sequence==1&&!memcmp(in,data.look,12));
    assert(attached(0x98765,in,41)==41&&data.sequence==1);
    assert(MH_DisableHook(synthetic)==MH_OK&&MH_RemoveHook(synthetic)==MH_OK&&MH_Uninitialize()==MH_OK);
    VirtualFree(synthetic,0,MEM_RELEASE);
    puts("PASS MinHook attaches to the exact game prologue and forwards the original call");
}
#endif
}
