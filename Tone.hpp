namespace tint {
struct Site{uintptr_t rva; std::vector<unsigned char> bytes;};
uintptr_t g_base=0;
double g_now;
bool safe_read(uintptr_t p,void* out,size_t n){
    if(p<65536)return false;
    __try{memcpy(out,(void*)p,n);return true;}__except(1){return false;}
}
template<class T>bool rd(uintptr_t p,T& v){return safe_read(p,&v,sizeof v);}
bool readable(uintptr_t p,size_t n){
    MEMORY_BASIC_INFORMATION q{};
    return p>=65536&&VirtualQuery((void*)p,&q,sizeof q)&&q.State==MEM_COMMIT&&
      !(q.Protect&(PAGE_NOACCESS|PAGE_GUARD))&&n<=q.RegionSize-(p-(uintptr_t)q.BaseAddress);
}
bool site_ok(const Site& s){
    unsigned char b[32];
    return g_base&&s.bytes.size()<=sizeof b&&safe_read(g_base+s.rva,b,s.bytes.size())&&!memcmp(b,s.bytes.data(),s.bytes.size());
}
void logf(const char* fmt,...){
    char b[512];va_list args;va_start(args,fmt);vsnprintf(b,sizeof b,fmt,args);va_end(args);logLine(b);
}
constexpr uintptr_t RVA_PED_POOL=0xABB6918;
const Site S_ENTITY_TO_GUID{0x2A6520,{0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xec,0x38,0xc5,0xf8,0x57,0xc0,0x48,0x89,0xd6}};
#include "Engine.inc"
#include "SkinMatch.hpp"
struct Mix {
    int v[5]={};
    bool match=false;
    int zones(const MatchOffsets& offsets={})const{
        int z[]={v[2],v[3]+offsets.upperTone,v[4]+offsets.lowerTone};
        for(int& i:z)i=std::clamp(i,-100,100);
        return sk_zpack(z);
    }
    int pair()const{return sk_pair(v[0],v[1]);}
    bool active()const{return pair()||zones();}
} saved,draft;
std::wstring path(){return savePath()+L".tone";}
bool save(Mix x){
    auto f=path(),tmp=f+L".tmp";
    FILE* fp=nullptr;
    if(_wfopen_s(&fp,tmp.c_str(),L"wb"))return false;
    bool ok=fprintf(fp,"Tone2 %d %d %d %d %d %d",x.v[0],x.v[1],x.v[2],x.v[3],x.v[4],int(x.match))>0;
    if(fclose(fp)||!ok||!MoveFileExW(tmp.c_str(),f.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){DeleteFileW(tmp.c_str());return false;}
    saved=x;return true;
}
void load(bool luciaTone){
    saved.match=luciaTone;
    FILE* fp=nullptr;if(_wfopen_s(&fp,path().c_str(),L"rb"))return;
    Mix m;int match=0,version=0;
    int n=fscanf_s(fp,"Tone%1d %4d %4d %4d %4d %4d %1d",&version,&m.v[0],&m.v[1],&m.v[2],&m.v[3],&m.v[4],&match);
    bool ok=n==7&&(version==1||version==2)&&fgetc(fp)==EOF&&(match==0||match==1);fclose(fp);
    for(auto i:m.v)if(abs(i)>100)return;
    if(ok){m.match=match!=0||(version==1&&luciaTone);saved=m;}
}
bool panel=false,prior=true,disabled=false;
int cursor=0,preset=0;
const char* names[]={"Neutral","Golden","Bronze","Deep","Cool","Rose"};
constexpr Mix samples[]={ {},{{-8,20}},{{25,16}},{{55,8}},{{-10,-24}},{{0,28}} };
const char* state="Original";
uint64_t nextView=0,nextPlayer=0;
void input(DWORD k){
    if(!panel){panel=true;prior=storySkinMode;draft=saved;cursor=0;preset=-1;return;}
    if(k==VK_ESCAPE||k==VK_BACK||k=='C'||k==VK_F4){panel=false;storySkinMode=prior;return;}
    if(k==VK_RETURN){
        if(!save(draft)){note("Lucia Morph | Cannot save tone");return;}
        panel=false;nextPlayer=0;note("Skin saved • Enter to apply outfit");return;
    }
    if(k==VK_UP||k==VK_DOWN)cursor=(cursor+(k==VK_UP?7:1))%8;
    int d=k==VK_LEFT?-1:k==VK_RIGHT?1:k=='Q'?-10:k=='E'?10:0;
    if(k=='R'||(cursor==7&&d)){draft={};storySkinMode=prior;preset=0;}
    else if(d&&cursor<5){draft.v[cursor]=std::clamp(draft.v[cursor]+d,-100,100);preset=-1;}
    else if(d&&cursor==5)draft.match=!draft.match;
    else if(d&&cursor==6){preset=(std::max(0,preset)+(d<0?5:1))%6;bool keep=draft.match;draft=samples[preset];draft.match=keep;}
}
int apply(Entity who,Mix x,const MatchOffsets& offsets={}){
    if(disabled)return SK_FAULT;
    const int zones=x.zones(offsets);
    int warmth[3]={0,offsets.upperWarmth,offsets.lowerWarmth};
    const int warmZones=sk_zpack(warmth);
    if(!g_skb&&!x.pair()&&!zones&&!warmZones)return SK_OK;
    g_base=(uintptr_t)getGameBase();
    if(!site_ok(S_SK_SORT)||!site_ok(S_SK_ALLOC16)||!site_ok(S_SK_FIND)||!site_ok(S_ENTITY_TO_GUID)){
        disabled=true;note("Skin • Unsupported game build or conflicting mod");return SK_FAULT;
    }
    auto m=vh::invoke<uint64_t>(model,who);
    uintptr_t e=ped_ptr_by_handle(who);
    if(!e||!m||sk_model_of(e)!=m)return SK_NOAPP;
    if(!g_skb||!g_warm||sk_find(g_skb->hash[0])!=g_skb->pre[0]||sk_find(g_warm->hash[0])!=g_warm->pre[0]){
        auto err=sk_register();
        if(!err.empty()){disabled=true;logLine(err.c_str());note("Skin • Presets unavailable");return SK_FAULT;}
    }
    if(!g_skb||!g_warm||!g_skb->placed||!g_warm->placed)return SK_BUSY;
    if(entity_guid(e)!=who)return SK_MOVED;
    g_now=GetTickCount64()*.001;
    int result=sk_apply(e,m,x.pair(),0,zones,warmZones,x.match);
    if(result==SK_FAULT){disabled=true;note("Skin • Renderer unavailable");}
    return result;
}
void tick(){
    auto now=GetTickCount64();
    if(view.ready&&visible&&now>=nextView&&dummy()){
        nextView=now+145;
        Mix x=panel?draft:saved;
        morph::Parts actual;
        const auto offsets=x.match&&readWorn(view.actor,actual)?skinOffsets(actual):MatchOffsets{};
        int r=apply(view.actor,x,offsets);
        state=r<=SK_DONE?(x.match?(offsets.known?"Auto match":"Manual fit"):x.active()?"Active":"Original"):r==SK_FAULT?"Unavailable":r==SK_NOTEX?"Missing textures":"Waiting";
        static int prev=-1;if(prev!=r){logf("LM tone preview status %d",r);prev=r;}
    }
    if((saved.match||saved.active()||g_skb)&&valid(backup)&&now>=nextPlayer&&owner==current()&&live(owner)&&vh::invoke<uint64_t>(model,owner)==ownerModel){
        nextPlayer=now+500;
        morph::Parts parts;
        if(!readWorn(owner,parts)||!morph::has(parts,morph::luciaHead))return;
        const auto offsets=saved.match?skinOffsets(parts):MatchOffsets{};
        int r=apply(owner,saved,offsets);
        static MatchOffsets last;
        if(offsets!=last){
            logf("LM skin match | upper tone %+d warmth %+d | lower tone %+d warmth %+d",offsets.upperTone,offsets.upperWarmth,offsets.lowerTone,offsets.lowerWarmth);
            last=offsets;
        }
        static int prev=-1;if(prev!=r){logf("LM tone player status %d",r);prev=r;}
    }
}
}
