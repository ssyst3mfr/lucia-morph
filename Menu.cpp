#include "nativecaller.h"
#include "Collection.hpp"
#include "ped_catalog_data.hpp"
#include <string>
#include <cstdio>
#include <cmath>
#include <map>
#include <set>
using namespace vise_menu::ped_catalog;
namespace {
#include "Variants.hpp"
constexpr uint64_t player=0x6471F11FF69D8A77ull,exists=0xD1F0E9882BD42914ull,
 human=0x566D8862467FF9E2ull,male=0x8B7745B99260A055ull,dead=0x18AFB44582A4E077ull,
 vehicle=0xE2DA35F466854298ull,pos=0x6C660BB25792A0F9ull,heading=0x91D0AAF83DCF226Aull,
 drop=0x066C9A3A33F10EBFull,model=0x6DEF2C9A2589560Cull,
 alloc=0xF3C87E2F9F2FF6B1ull,release=0x8D7FC24751107432ull,
 outfit=0xB50C7619AE6B8700ull,appearance=0xC4A66B60B1AB2291ull,
 equip=0x445E49C55E96BD9Eull, request=0xAFA09F8BEEEE7FB7ull,
 loaded=0xFCB8DFE9665755DBull,applyRequest=0x33E80177B03DA5B6ull,
 worn=0xC876053467457493ull;
constexpr int page=9;
constexpr unsigned invalid=0xffff;
const char* groups[]={"Recommandé","Passantes","Métiers","Services publics","Groupes","Missions"};
constexpr int groupCount=int(std::size(groups));
std::vector<const PedCatalogEntry*> tabs[groupCount];
struct Favorite { const char* key; const char* label; };
constexpr Favorite favorites[]={{"cs_vicki","Vicki"},{"cs_mandy","Mandy"}};
#include "Labels.hpp"
#include "LastLook.hpp"
void indexModels(){
    constexpr int cats[]={6,7,2,3,8};
    static_assert(std::size(cats)+1==groupCount);
    for(auto& f:favorites)
        for(auto& row:kPedCatalog) if(!strcmp(row.name,f.key)){
            tabs[0].push_back(&row);
            break;
        }
    for(auto& row:kPedCatalog){
        std::string n=row.name;
        if(n.find("_f_")==std::string::npos && row.category_idx!=6) continue;
        if(n.find("nud")!=n.npos || n.find("naked")!=n.npos || n.find("child")!=n.npos ||
           n.find("teen")!=n.npos || n.find("player")!=n.npos) continue;
        for(int i=1;i<groupCount;i++) if(row.category_idx==cats[i-1]) tabs[i].push_back(&row);
    }
    makeLabels();
}
bool valid(unsigned h){return (h&0xffff)!=invalid;}
bool live(Entity e){return e.valid() && vh::invoke<bool>(exists,e);}
Entity current(){return vh::invoke<Entity>(player);}
bool eligible(Entity e){
    return live(e) && vh::invoke<bool>(human,e) && !vh::invoke<bool>(male,e)
        && !vh::invoke<bool>(dead,e) && !vh::invoke<bool>(vehicle,e,false,false,false);
}
void note(const char* line){logLine(line);showNotification(line);}
void traceParts(const char* label,const morph::Parts& parts){
    std::string msg="MorphMenu | ";
    msg+=label;
    for(auto p:parts){
        char text[24];
        sprintf_s(text," %08X:%08X",uint32_t(p),uint32_t(p>>32));
        msg+=text;
    }
    logLine(msg.c_str());
}
morph::Game game;
bool readWorn(Entity ped,morph::Parts& parts){
    unsigned c=vh::invoke<unsigned>(alloc);
    if(!valid(c)) return false;
    bool ok=vh::invoke<bool>(outfit,ped,c)&&game.read(c,parts);
    vh::invoke<void>(release,c);
    return ok;
}
bool unchanged(Entity ped,const morph::Plan& plan){
    morph::Parts actual;
    auto deadline=GetTickCount64()+1250;
    uint64_t stable=0;
    do{
        if(!live(ped)||current()!=ped) return false;
        if(readWorn(ped,actual)&&plan.matches(actual)){
            if(!stable)stable=GetTickCount64();
            if(GetTickCount64()-stable>=120){
                if(plan.extraTone)logLine(morph::has(actual,plan.extraTone)
                    ?"MorphMenu | tone: Lucia kit present after apply"
                    :"MorphMenu | tone: Lucia kit not reported after apply");
                logLine("MorphMenu | verification: full outfit + face OK");
                return true;
            }
        }else stable=0;
        WAIT(40);
    }while(GetTickCount64()<deadline);
    traceParts("missing player face",morph::except(plan.original.face,actual));
    traceParts("missing donor parts",morph::except(plan.donor.rest,actual));
    traceParts("unexpected items",morph::except(actual,plan.expected));
    return false;
}
unsigned backup=invalid;
Entity owner{};
Entity activeLook{};
void replaceLook(Entity& incoming){
    if(activeLook.valid())vh::invoke<void>(freeModelLook,activeLook);
    activeLook=incoming;incoming={};
}
uint64_t ownerModel=0;
// VISE 1.0.2.1, hooks.outfit_collections.request, verified against the local build.
bool beginLoad(unsigned collection){
    static bool disabled=false;
    if(disabled || getGameVersion()!=1794606036u || !getGameBase()) return false;
    __try {
        auto fn=static_cast<unsigned char*>(getGameBase())+0x27993D0;
        const unsigned char expected[]={0x41,0x56,0x56,0x57,0x53,0x48,0x81,0xec,0x98,0,0,0,0x89,0xce,0x48,0x8d};
        if(memcmp(fn,expected,sizeof expected)) return false;
        alignas(32) unsigned char ok[32]{},fail[32]{};
        using Load=bool(*)(unsigned,uint8_t,const void*,const void*);
        return reinterpret_cast<Load>(fn)(collection,6,ok,fail);
    } __except(EXCEPTION_EXECUTE_HANDLER){disabled=true;return false;}
}
bool loadAndApply(unsigned collection,Entity target){
    if(!beginLoad(collection)){note("MorphMenu | Chargement refusé");return false;}
    auto start=GetTickCount64();
    do {
        WAIT(0);
        if(current()!=target || !live(target) || vh::invoke<uint64_t>(model,target)!=ownerModel) return false;
        auto req=vh::invoke<Entity>(request,collection);
        req.b=uint32_t(req.b);
        if(!req.valid() || !vh::invoke<bool>(loaded,req)) continue;
        auto before=vh::invoke<unsigned>(worn,target);
        bool result=vh::invoke<bool>(applyRequest,target,req,false);
        char line[180];
        sprintf_s(line,"MorphMenu | loaded in %llu ms, apply=%d before=%08X",GetTickCount64()-start,int(result),before);
        logLine(line);
        if(result) WAIT(0);
        return result;
    } while(GetTickCount64()-start<8000);
    note("MorphMenu | Délai de chargement dépassé");return false;
}
void forget(){
    Entity empty{};replaceLook(empty);
    if(valid(backup)) vh::invoke<void>(release,backup);
    backup=invalid;
}
bool restore(){
    if(!valid(backup)) return true;
    if(!live(owner)||vh::invoke<uint64_t>(model,owner)!=ownerModel){
        forget();note("MorphMenu | Personnage initial indisponible");return false;
    }
    if(!loadAndApply(backup,owner) && (!live(owner)||vh::invoke<uint64_t>(model,owner)!=ownerModel||!vh::invoke<bool>(equip,backup,0ull,owner,0u))){
        note("MorphMenu | Restauration refusée : réessayer avec R");return false;
    }
    forget();note("MorphMenu | Retour demandé au jeu");return true;
}
bool covered(const morph::Parts& items);
bool storySkinMode=true;
void attempt(Entity donor,const morph::Parts& required,Entity& lease,const PedCatalogEntry& row,unsigned look,unsigned* source=nullptr){
    auto p=current();
    if(!eligible(p)){note("MorphMenu | Personnage féminin à pied requis");return;}
    if(valid(backup)&&(owner!=p||ownerModel!=vh::invoke<uint64_t>(model,p))){
        if(!restore()||current()!=p)return;
    }
    unsigned src=invalid;
    bool copied=false;
    if(current()==p && eligible(donor) && donor!=p){
        if(source&&valid(*source)){
            src=*source;*source=invalid;copied=true;
        }else{
            src=vh::invoke<unsigned>(alloc);
            copied=valid(src) && vh::invoke<bool>(outfit,donor,src);
        }
    }
    if(copied && current()==p && eligible(p)){
        owner=p;ownerModel=vh::invoke<uint64_t>(model,p);
        const bool first=!valid(backup);
        if(first)backup=vh::invoke<unsigned>(alloc);
        if(!valid(backup)||(first&&!vh::invoke<bool>(appearance,p,backup))){
            forget();note("MorphMenu | Sauvegarde impossible, essai annulé");
        }else {
            // Only work on copies. Never submit the donor's full appearance.
            unsigned own=vh::invoke<unsigned>(alloc);
            morph::Plan plan;
            const char* error="Copie du joueur indisponible";
            if(valid(own)){
                if(vh::invoke<bool>(outfit,p,own)) error=morph::assemble(game,own,src,plan,required,storySkinMode);
                vh::invoke<void>(release,own);
            }
            if(!error&&!covered(plan.donor.rest))error="Vêtements incomplets • changement annulé";
            traceParts("required",required);
            traceParts("outfit",plan.donor.rest);
            traceParts("player head",plan.original.head);
            traceParts("donor head",plan.donor.head);
            traceParts("donor body",plan.donor.body);
            if(storySkinMode)traceParts("Lucia skin replaces",plan.removedSkin);
            traceParts("protected",plan.original.face);
            if(!error)logLine(plan.extraTone?"MorphMenu | tone: added Lucia 6E06857A:44E21C90":
                "MorphMenu | tone: no extra kit (existing, unsupported or declined)");
            traceParts("donor changes",plan.changed);
            if(error){
                note((std::string("MorphMenu | ")+error).c_str());
                if(first)forget();
            }else if(loadAndApply(src,p)){
                if(unchanged(p,plan)){
                    replaceLook(lease);
                    if(!writeLook(row,look,storySkinMode))note("Lucia Morph | Sauvegarde de la sélection impossible");
                    note("MorphMenu | Apparence appliquée • R pour restaurer");
                }else{
                    note("MorphMenu | Contrôle échoué, retour à l'original");
                    restore();
                }
            }else {note("MorphMenu | Essai refusé");if(first)forget();}
        }
    }else note("MorphMenu | Modèle ou tenue incompatible");
    if(valid(src)) vh::invoke<void>(release,src);
}
DWORD action=0;
bool visible=false;
struct Layout {
    bool azerty;
    DWORD command(DWORD vk)const{
        if(!azerty)return vk;
        if(vk=='A')return 'Q';
        if(vk=='W')return 'Z';
        return vk=='Q'||vk=='Z'?0:vk;
    }
};
Layout keyboard(){
    auto layout=GetKeyboardLayout(GetWindowThreadProcessId(GetForegroundWindow(),nullptr));
    return {MapVirtualKeyExW(0x10,MAPVK_VSC_TO_VK_EX,layout)=='A'&&
            MapVirtualKeyExW(0x2c,MAPVK_VSC_TO_VK_EX,layout)=='W'};
}
#include "Preview.hpp"
void key(DWORD k,WORD,BYTE,BOOL,BOOL,BOOL repeat,BOOL up){
    if(up||repeat||k>=0xC3) return;
    if(k==VK_F4||visible||(k=='R'&&valid(backup))) action=keyboard().command(k);
}
#include "Studio.hpp"
void run(){
    indexModels();
    bool ready=getGameVersion()==1794606036u;
    for(auto id:{player,exists,human,male,dead,vehicle,pos,heading,drop,model,alloc,release,outfit,appearance,equip,request,loaded,applyRequest,worn,morph::removeByTag,morph::insertPair,morph::removeById})
        ready=ready&&nativeExists(id);
    if(!ready){note("MorphMenu | Essai indisponible sur cette version");for(;;)WAIT(1000);}
    else note("Lucia Morph 0.8.0 | F4 • LB + clic stick droit");
    for(auto id:{freeModelLook,camPos,camRot,camFov,ratio,moveTo,turn,show,freeze,collision,ignoreEvents,forwardVec})
        view.available=view.available&&nativeExists(id);
    if(!view.available)note("MorphMenu | Mode automatique sans aperçu");
    loadBanner();
    Selection saved;
    bool pending=readLook(saved);
    int tab=saved.tab,sel=saved.index,variant=saved.variant;
    storySkinMode=saved.skin;
    uint64_t nextCheck=0,stableSince=0;
    Entity candidate{};
    unsigned last=0;
    for(;;){
        WAIT(0);
        if(view.busy||view.commit){action=0;continue;}
        if(valid(backup) && (!live(owner)||vh::invoke<uint64_t>(model,owner)!=ownerModel)) forget();
        DWORD k=action;action=0;
        VhPad pad{};getPadState(&pad);
        unsigned b=pad.buttons, edge=b&~last;
        last=b;
        if((b&0x180)==0x180 && (edge&0x180)) k=VK_F4;
        else if(visible){
            if(edge&1) k=VK_UP;else if(edge&2) k=VK_DOWN;
            else if(edge&4) k=VK_LEFT;else if(edge&8) k=VK_RIGHT;
            else if(edge&0x1000) k=VK_RETURN;else if(edge&0x2000) k=VK_ESCAPE;
            else if(edge&0x8000) k='R';else if(edge&0x200) k='E';else if(edge&0x100) k='Q';
            else if(edge&0x4000) k='X';
        }
        if(k==VK_F4){visible=!visible;pending=false;}
        if(k=='R'&&(visible||valid(backup))){
            pending=false;selectLook(nullptr,0);
            if(restore()){
                if(!clearLook())note("Lucia Morph | Impossible d’effacer la sélection");
                else note("Lucia Morph | Reprise automatique désactivée");
            }
        }
        if(pending&&!visible&&GetTickCount64()>=nextCheck){
            auto now=GetTickCount64();nextCheck=now+750;
            auto p=current();
            morph::Parts wornNow;
            if(!eligible(p)||!readWorn(p,wornNow)||!morph::has(wornNow,morph::luciaHead)){
                stableSince=0;
            }else if(!stableSince||candidate!=p){
                candidate=p;stableSince=now;
            }else if(now-stableSince>=4000){
                pending=false;
                auto row=tabs[tab][sel];
                auto look=variants(*row).at(variant);
                logLine("Lucia Morph | restoring last selection");
                selectLook(row,look);view.clicked=now;view.commit=true;
                continue;
            }
        }
        if(k==VK_ESCAPE||k==VK_BACK) visible=false;
        if(!visible){selectLook(nullptr,0);continue;}
        blockGameInput(VH_BLOCK_KEYBOARD|VH_BLOCK_PAD_NAV);
        if(k=='T')storySkinMode=!storySkinMode;
        if(k=='Q'||k=='E'){
            do {tab=(tab+(k=='Q'?groupCount-1:1))%groupCount;}while(tabs[tab].empty());
            sel=0;variant=0;
        }
        int count=int(tabs[tab].size());
        int delta=k==VK_UP?-1:k==VK_DOWN?1:k==VK_NEXT?page:k==VK_PRIOR?-page:0;
        sel=((sel+delta)%count+count)%count;
        if(delta) variant=0;
        auto row=tabs[tab][sel];
        auto list=variants(*row);
        if(!list.count||!view.available)variant=-1;
        if(view.available&&(k==VK_LEFT||k==VK_RIGHT)){
            variant+=k==VK_LEFT?-1:1;
            if(variant>=list.count)variant=-1;
            if(variant< -1)variant=list.count-1;
        }
        selectLook(row,list.at(variant));
        if(k=='Z'||k=='X')view.angle+=(k=='Z'?-1.f:1.f)*.78539816f;
        if(view.ready&&!frame()){discard();view.failed=true;}
        if(k==VK_RETURN){
            view.clicked=GetTickCount64();
            if(!view.ready)note("MorphMenu | Chargement de la tenue sélectionnée…");
            visible=false;view.commit=true;continue;
        }
        render(tab,sel,variant);
    }
}
}
#ifdef CHECK_MENU
#include "CheckMerge.hpp"
int main(){
    Layout fr{true},us{false};
    assert(fr.command('A')==us.command('Q')&&fr.command('W')==us.command('Z'));
    assert(fr.command('E')=='E'&&fr.command('X')=='X'&&fr.command('Q')==0&&fr.command('Z')==0);
    puts("PASS: AZERTY and QWERTY bindings");
    assert(storySkinMode);
    morph::checks();
    assert(covered({0x4A3A9B7Bull,0xD4EB5470ull}));
    indexModels();
    assert(tabs[0].size()==2);
    assert(!strcmp(label(*tabs[0][0]),"Vicki") && !strcmp(label(*tabs[0][1]),"Mandy"));
    assert(tabs[0][0]->model_hash64!=tabs[0][1]->model_hash64);
    assert(variants(*tabs[0][0]).count==15 && variants(*tabs[0][1]).count==9);
    assert(variants(*tabs[0][0]).at(2)==0x79468438u);
    Selection check;
    assert(writeLook(*tabs[0][0],0x79468438u,true)&&readLook(check));
    assert(check.tab==0&&check.index==0&&check.variant==2&&check.skin);
    assert(writeLook(*tabs[0][1],0,false)&&readLook(check));
    assert(check.index==1&&check.variant==-1&&!check.skin);
    assert(clearLook()&&!readLook(check));
    assert(!resolveLook(0,0,1,check));
    for(auto& group:tabs){
        std::set<std::string> unique;
        for(auto r:group){
            std::string name=label(*r);
            assert(!name.empty()&&name.find('_')==name.npos&&unique.insert(name).second);
        }
    }
    puts("PASS: unique labels, save, reload, automatic variant, reset and unknown model");
    auto layers=requiredLayers(*tabs[0][0],variants(*tabs[0][0]).at(12));
    assert(layers.size()==4 && covered(layers));
    auto layered=morph::Sample{};
    morph::Split outfit13;
    for(auto p:layers)if(uint32_t(p)==0x11a1bdcfu)layered.rows[1].push_back(p);
    outfit13.rest=layered.rows[1];
    assert(outfit13.rest.size()==1&&!covered(outfit13.rest));
    assert(morph::completeLayers(layered,1,outfit13,layers)&&morph::same(layered.rows[1],layers));
    puts("PASS: variant 13 restores 3 missing layers");
    assert(variants(*tabs[0][1]).at(0)==0xefe7506bu);
    for(auto& row:kPedCatalog) if(!strcmp(row.name,"s_m_x_pg_policeambient_00"))
        assert(variants(row).at(1)==0xdc7e739bu);
    int named=0;
    for(auto& t:tabs){
        if(t.empty()) return 1;
        printf("%zu ",t.size());
        for(auto r:t){
            if(!r->model_hash64 || !r->name[0]) return 2;
            auto list=variants(*r);named+=list.count>0;
            assert(!list.at(-1)&&!list.at(list.count));
        }
    }
    printf("indexed=%d\n",named);
}
#else
BOOL APIENTRY DllMain(HMODULE m,DWORD why,LPVOID reserved){
    if(why==DLL_PROCESS_ATTACH){moduleHandle=m;keyboardHandlerRegister(key);scriptRegister(m,run);scriptRegister(m,worker);}
    else if(why==DLL_PROCESS_DETACH && !reserved){keyboardHandlerUnregister(key);scriptUnregister(m);}
    return TRUE;
}
#endif
