#include <cassert>
#include <memory>
#include <optional>
#include <functional>
#include <tuple>
#include <sstream>
#include <iomanip>
#include <locale>
#include <limits>
#include <cwctype>
#include <MinHook.h>
#include <objbase.h>
#include <shellapi.h>
#include "nativecaller.h"
#include "extendedshops_api.h"
#include "Collection.hpp"
#include "Repair.hpp"
#include "ShopCatalog.hpp"
#include "PreviewHair.hpp"
#include "ped_catalog_data.hpp"
#include <string>
#include <cstdio>
#include <cmath>
#include <atomic>
#include <intrin.h>
#include <cstdarg>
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
constexpr DWORD restoreLookAction=0x10000,supportAction=0x10004;
namespace bodyShape {
using Values=std::map<uint32_t,float>;
constexpr float tolerance=.002f;
Values read(Entity who);
Values settled(Entity who);
unsigned applyTo(Entity who,const Values& expected);
void logShape(const char* label,const char* donor,const Values& values);
// Controls whose live value differs from the wanted one. A control missing on
// the live rig cannot be represented there and is left untouched.
std::vector<std::pair<uint32_t,float>> pending(const Values& now,const Values& wanted){
    std::vector<std::pair<uint32_t,float>> writes;
    for(const auto& [id,value]:wanted)
        if(const auto actual=now.find(id);actual!=now.end()&&std::abs(actual->second-value)>tolerance)
            writes.emplace_back(id,value);
    return writes;
}
// "distinct" counts the donor controls whose value differs from Lucia's own,
// so values Lucia simply kept are never reported as transferred.
struct Check { size_t source=0,compatible=0,matched=0,distinct=0,distinctMatched=0; };
Check compare(const Values& original,const Values& donor,const Values& worn){
    Check result;
    result.source=donor.size();
    for(const auto& [id,value]:donor){
        const auto base=original.find(id);
        if(base==original.end())continue;
        ++result.compatible;
        const auto live=worn.find(id);
        const bool hit=live!=worn.end()&&std::abs(live->second-value)<=tolerance;
        result.matched+=hit;
        if(std::abs(base->second-value)>tolerance){++result.distinct;result.distinctMatched+=hit;}
    }
    return result;
}
}
constexpr unsigned invalid=0xffff;
const char* groups[]={"Recommended","Pedestrians","Jobs","Public Services","Groups","Missions","Favorites"};
constexpr int groupCount=int(std::size(groups));
std::vector<const PedCatalogEntry*> tabs[groupCount+1];
struct Favorite { const char* key; const char* label; };
constexpr Favorite favorites[]={{"cs_vicki","Vicki"},{"cs_mandy","Mandy"}};
#include "Labels.hpp"
#include "LastLook.hpp"
#include "FavoriteModels.hpp"
#include "ModelSearch.hpp"
void indexModels(){
    constexpr int cats[]={6,7,2,3,8};
    static_assert(std::size(cats)+1==favoriteTab);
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
        for(int i=1;i<favoriteTab;i++) if(row.category_idx==cats[i-1]) tabs[i].push_back(&row);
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
// Lucia not controlled by the player (after a switch to Jason) to dress; empty = the player.
Entity g_dressTarget{};
Entity subject(){return live(g_dressTarget)?g_dressTarget:current();}
#ifdef CHECK_MENU
void note(const char* line){puts(line);}
#else
void note(const char* line){logLine(line);showNotification(line);}
#endif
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
bool unchanged(Entity ped,const morph::Plan& plan,bool allowUnchanged=false){
    morph::Parts actual;
    auto deadline=GetTickCount64()+1250;
    uint64_t stable=0;
    do{
        if(!live(ped)||subject()!=ped) return false;
        if(readWorn(ped,actual)&&plan.matches(actual,allowUnchanged)){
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
    if(!beginLoad(collection)){note("MorphMenu | Could not load outfit");return false;}
    auto start=GetTickCount64();
    do {
        WAIT(0);
        if((current()!=target&&subject()!=target&&owner!=target) || !live(target) || vh::invoke<uint64_t>(model,target)!=ownerModel) return false;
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
    note("MorphMenu | Loading timed out");return false;
}
#ifndef CHECK_MENU
namespace wardrobe {
void reset();
void beforeMorph(Entity ped);
void restoreBodyShape(Entity ped);
void arm(Entity ped,const morph::Plan& plan,const bodyShape::Values& donorShape,const char* donorName);
}
#endif
void forget(){
#ifndef CHECK_MENU
    wardrobe::reset();
#endif
    Entity empty{};replaceLook(empty);
    if(valid(backup)) vh::invoke<void>(release,backup);
    backup=invalid;
}
bool restore(){
    if(!valid(backup)) return true;
    if(!live(owner)||vh::invoke<uint64_t>(model,owner)!=ownerModel){
        forget();note("MorphMenu | Original character unavailable");return false;
    }
    if(!loadAndApply(backup,owner) && (!live(owner)||vh::invoke<uint64_t>(model,owner)!=ownerModel||!vh::invoke<bool>(equip,backup,0ull,owner,0u))){
        note("MorphMenu | Restore failed • Retry from the menu");return false;
    }
    #ifndef CHECK_MENU
    wardrobe::restoreBodyShape(owner);
    #endif
    forget();note("MorphMenu | Restoring original appearance");return true;
}
bool covered(const morph::Parts& items);
bool storySkinMode=true;
// Last look applied this session: the keeper puts it back when Lucia loses it.
const PedCatalogEntry* g_appliedRow=nullptr;
unsigned g_appliedLook=0;
morph::Parts g_appliedParts;
constexpr uint64_t mandyModel=0x95460bfdb3907738ull;
void attempt(Entity donor,const morph::Parts& required,Entity& lease,const PedCatalogEntry& row,unsigned look,unsigned* source=nullptr,const bodyShape::Values* capturedShape=nullptr){
    auto p=subject();
    if(!eligible(p)){note("MorphMenu | Switch to Lucia and exit your vehicle");return;}
    if(valid(backup)&&!live(owner))forget();  // the original Lucia was replaced by the game
    if(valid(backup)&&(owner!=p||ownerModel!=vh::invoke<uint64_t>(model,p))){
        if(!restore()||subject()!=p)return;
    }
    unsigned src=invalid;
    bool copied=false;
    if(subject()==p && eligible(donor) && donor!=p){
        if(source&&valid(*source)){
            src=*source;*source=invalid;copied=true;
        }else{
            src=vh::invoke<unsigned>(alloc);
            copied=valid(src) && vh::invoke<bool>(outfit,donor,src);
        }
    }
    if(copied && subject()==p && eligible(p)){
        owner=p;ownerModel=vh::invoke<uint64_t>(model,p);
        const bool first=!valid(backup);
        if(first)backup=vh::invoke<unsigned>(alloc);
        if(!valid(backup)||(first&&!vh::invoke<bool>(appearance,p,backup))){
            forget();note("MorphMenu | Could not back up appearance • Change cancelled");
        }else {
            // Only work on copies. Never submit the donor's full appearance.
            unsigned own=vh::invoke<unsigned>(alloc);
            morph::Plan plan;
            const char* error="Could not read player appearance";
            if(valid(own)){
                if(vh::invoke<bool>(outfit,p,own)) error=morph::assemble(game,own,src,plan,required,storySkinMode,true,!storySkinMode);
                vh::invoke<void>(release,own);
            }
            if(!error&&!covered(plan.donor.rest))error="Missing clothing • Change cancelled";
            traceParts("required",required);
            traceParts("outfit",plan.donor.rest);
            traceParts("player head",plan.original.head);
            traceParts("donor head",plan.donor.head);
            traceParts("donor body",plan.donor.body);
            traceParts("selected body reference",plan.donor.body);
            traceParts("protected",plan.original.face);
            if(!error)logLine(plan.extraTone?"MorphMenu | tone: added Lucia 6E06857A:44E21C90":
                "MorphMenu | tone: no extra kit (existing, unsupported or declined)");
            traceParts("donor changes",plan.changed);
            if(error){
                note((std::string("MorphMenu | ")+error).c_str());
                if(first)forget();
            }else {
#ifndef CHECK_MENU
                wardrobe::beforeMorph(p);
                // A preview passes the profile it read on the exact donor (empty
                // when unavailable). Otherwise the donor here is the exact model.
                const bool exactDonor=vh::invoke<uint64_t>(model,donor)==row.model_hash64;
                const auto donorShape=capturedShape?*capturedShape:
                    exactDonor?bodyShape::settled(donor):bodyShape::Values{};
#endif
                if(loadAndApply(src,p)){
                if(unchanged(p,plan,true)){
                    replaceLook(lease);
#ifndef CHECK_MENU
                    bodyShape::logShape("donor",row.name,donorShape);
                    wardrobe::arm(p,plan,donorShape,row.name);
#endif
                    if(!writeLook(row,look,storySkinMode))note("Lucia Morph | Could not save your selection");
                    g_appliedRow=&row;g_appliedLook=look;g_appliedParts=plan.changed;
                    note("MorphMenu | Look applied • Restore Lucia is in F4");
                }else{
                    note("MorphMenu | Verification failed • Restoring original look");
                    restore();
                }
                }else {note("MorphMenu | Could not apply this look");if(first)forget();}
            }
        }
    }else note("MorphMenu | Incompatible model or outfit");
    if(valid(src)) vh::invoke<void>(release,src);
}
#ifndef CHECK_MENU
// Lucia (the player, or left to the game after a switch to Jason) and whether she still wears the applied look.
constexpr uint64_t luciaStory=0x6b13b6b43f959856ull,nearbyPeds=0x8173B594DC070A03ull;
bool readable(uint64_t p,size_t n){
    if(p<0x10000||p+n<p)return false;
    MEMORY_BASIC_INFORMATION mi;
    for(uint64_t q=p&~0xFFFull;q<p+n;q+=0x1000)
        if(!VirtualQuery(reinterpret_cast<void*>(q),&mi,sizeof mi)||mi.State!=MEM_COMMIT||
           (mi.Protect&(PAGE_GUARD|PAGE_NOACCESS))||!(mi.Protect&0xEE))return false;
    return true;
}
Entity findLucia(){
    const auto me=current();
    if(live(me)&&vh::invoke<uint64_t>(model,me)==luciaStory)return me;
    if(!live(me)||!nativeExists(nearbyPeds))return {};
    alignas(16) uint64_t buf[8]{};
    vh::invoke<void>(nearbyPeds,me,reinterpret_cast<uint64_t>(buf),-1);
    const uint64_t arr=buf[0];
    if(!readable(arr,0x30))return {};
    const auto q=reinterpret_cast<const uint64_t*>(arr);
    const uint64_t count=q[2];
    if(count>256||!readable(arr+0x28,size_t(count)*16))return {};
    for(uint64_t i=0;i<count;i++){
        Entity e;e.a=q[5+i*2];e.b=q[6+i*2];
        if(e.valid()&&e!=me&&live(e)&&vh::invoke<uint64_t>(model,e)==luciaStory)return e;
    }
    return {};
}
bool wearsApplied(Entity ped){
    morph::Parts worn;
    if(!readWorn(ped,worn))return true;  // unreadable: do not touch her
    for(auto p:g_appliedParts)if(morph::has(worn,p))return true;
    return false;
}
bool repairLucia(Entity ped);
#endif
DWORD action=0;
bool visible=false;
struct Layout {
    bool azerty;
    DWORD command(DWORD vk)const{
        if(vk=='R')return 0;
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
namespace previewPose { void stop(); bool start(Entity actor,const char*& reason); bool applied(); }
namespace outfitMaker { bool sceneStep(); }
#include "Preview.hpp"
#include "PreviewClock.hpp"
#include "CameraLock.hpp"
#include "PreviewLocation.hpp"
#include "Tone.hpp"
#include "PreviewPose.hpp"
#ifndef CHECK_MENU
#include "ShapeRuntime.hpp"
#endif
#include "DressObserver.hpp"
#ifdef CHECK_MENU
FILE* mock;
// The mock paints the real interface code into SVG at the 1440 x 880 design size.
void mockFill(unsigned c){fprintf(mock," fill='#%06x' fill-opacity='%.3f'",c>>8,(c&0xff)/255.0);}
void mockBox(float x,float y,float w,float h,unsigned c){
    fprintf(mock,"<rect x='%g' y='%g' width='%g' height='%g'",x*1440,y*880,w*1440,h*880);mockFill(c);fputs("/>",mock);
}
void mockText(const char* t,float x,float y,float size,unsigned c,int align,int font){
    const char* faces[]={"font-family=\"Segoe UI\"","font-family=\"Impact\"",
        "font-family=\"Bahnschrift\" font-weight=\"700\" font-stretch=\"condensed\"",
        "font-family=\"Bahnschrift\" font-weight=\"600\" font-stretch=\"semi-condensed\"",
        "font-family=\"Bahnschrift\" font-weight=\"300\""};
    fprintf(mock,"<text x='%g' y='%g' %s font-size='%g' text-anchor='%s'",x*1440,(y+.80*size)*880,
        faces[std::clamp(font,0,4)],size*880,align==1?"middle":align?"end":"start");
    mockFill(c);fputs(">",mock);
    for(;*t;++t)if(*t=='&')fputs("&amp;",mock);else if(*t=='<')fputs("&lt;",mock);else fputc(*t,mock);
    fputs("</text>",mock);
}
#define drawTextFont mockText
#define drawRect mockBox
void mockPoly(const float* xy,int n,unsigned color){
    fputs("<polygon",mock);mockFill(color);fputs(" points='",mock);
    for(int i=0;i<n;++i)fprintf(mock,"%g,%g ",xy[2*i]*1440,xy[2*i+1]*880);
    fputs("'/>",mock);
}
#define drawPoly mockPoly
#endif
#ifndef CHECK_MENU
#include "ShopWardrobe.hpp"
#endif
#include "OutfitMaker.hpp"
#include "OutfitPreview.hpp"
#include "Studio.hpp"
#ifndef CHECK_MENU
// Gives Lucia back the parts missing from her look, usually after a save made
// with a mod that is no longer installed. True only when they were read back.
bool repairLucia(Entity ped){
    if(!eligible(ped)||ped!=current()||vh::invoke<uint64_t>(model,ped)!=luciaStory)return false;
    morph::Parts before,check;
    // A look being applied can read as incomplete for a moment.
    const auto settled=GetTickCount64()+1000;
    do{
        if(!live(ped)||ped!=current()||!readWorn(ped,before)||!morph::broken(before))return false;
        WAIT(40);
    }while(GetTickCount64()<settled);
    const bool dressed=std::any_of(before.begin(),before.end(),[](morph::Pair item){
        const auto part=wardrobe::partSlot(item);
        return part!=wardrobe::Slot::none&&part!=wardrobe::Slot::feet;
    });
    const auto added=morph::missingParts(before,dressed);
    traceParts("repair, look found",before);
    traceParts("repair, parts added",added);
    ownerModel=luciaStory;
    // An item left by a removed mod may never load: the second pass leaves those out.
    for(const bool keepForeign:{true,false}){
        if(!keepForeign&&!morph::foreign(before))break;
        wardrobe::Collection fixed;
        if(!valid(fixed.id))break;
        for(auto item:keepForeign?before:morph::withoutForeign(before))
            if(!game.insert(fixed.id,item))logLine("Lucia Morph | repair: worn item refused by the game");
        for(auto item:added)if(!game.insert(fixed.id,item))logLine("Lucia Morph | repair: Lucia item refused by the game");
        if(!game.read(fixed.id,check)||!morph::repaired(check,before)||!loadAndApply(fixed.id,ped)){
            if(!eligible(ped)||ped!=current())return false;
            continue;
        }
        const auto until=GetTickCount64()+1250;
        do{
            if(!live(ped)||ped!=current())return false;
            if(readWorn(ped,check)&&morph::repaired(check,before)){
                note("Lucia Morph | Missing head or body restored • Save to a new slot");
                return true;
            }
            WAIT(40);
        }while(GetTickCount64()<until);
        traceParts("repair, look after apply",check);
    }
    note("Lucia Morph | Could not repair Lucia • Load an older save");
    return false;
}
#endif
void key(DWORD k,WORD,BYTE scan,BOOL extended,BOOL alt,BOOL repeat,BOOL up){
    if(k==VK_LBUTTON){studio::held=!up;if(!up)studio::pressed=true;return;}
    if(k==VK_RBUTTON){if(!up&&visible)studio::back=true;return;}
    if(up)return;
    if(visible && k=='F' && (GetAsyncKeyState(VK_CONTROL)&0x8000)){
        modelSearch::focused=true;
        return;
    }
    if(visible&&modelSearch::focused&&k!=VK_F4){
        if(k!=VK_UP&&k!=VK_DOWN&&k!=VK_PRIOR&&k!=VK_NEXT){
            if(!repeat||k==VK_BACK)modelSearch::input(k,scan,extended!=0,alt!=0);
            return;
        }
    }
    if((repeat&&!(tint::panel&&(k==VK_LEFT||k==VK_RIGHT)))||(k>=0xC3&&k!=VK_F4)) return;
    if(k==VK_F4||visible) action=keyboard().command(k);
}

void run(){
    indexModels();
    loadFavorites();
    bool ready=getGameVersion()==1794606036u;
    for(auto id:{player,exists,human,male,dead,vehicle,pos,heading,drop,model,alloc,release,outfit,appearance,equip,request,loaded,applyRequest,worn,morph::removeByTag,morph::insertPair,morph::removeById})
        ready=ready&&nativeExists(id);
    if(!ready){note("MorphMenu | Unsupported game or ViceHook version");for(;;)WAIT(1000);}
    else note("Lucia Morph 0.9.1 | F4 • LB + right stick click");
    for(auto id:{freeModelLook,ratio,moveTo,turn,show,freeze,collision,ignoreEvents,forwardVec})
        view.available=view.available&&nativeExists(id);
    if(!view.available)note("MorphMenu | Auto mode • Preview unavailable");
    
    framing::api.init();framing::api.recover();
    Selection saved;
    bool pending=readLook(saved);
    int tab=saved.tab,sel=saved.index,variant=saved.variant;
    tint::load(saved.skin);storySkinMode=saved.skin;
    uint64_t nextCheck=0,stableSince=0;
    uint64_t keepCheck=0,keepSince=0,keepRetry=0;
    Entity keepCandidate{},keepPlayer{};int keepTries=0;uint64_t switchedAt=0;
    Entity candidate{};
    morph::RepairWatch repairWatch;Entity repairPed{};uint64_t repairCheck=0;
    unsigned last=0;
    for(;;){
        WAIT(0);
        if(view.busy||view.commit){action=0;continue;}
        if(valid(backup) && (!live(owner)||vh::invoke<uint64_t>(model,owner)!=ownerModel)) forget();
#ifndef CHECK_MENU
        if(!visible&&!action)wardrobe::tick();
#endif
        tint::tick();DWORD k=action;action=0;
        VhPad pad{};getPadState(&pad);
        unsigned b=pad.buttons, edge=b&~last;
        last=b;
        if((b&0x180)==0x180 && (edge&0x180)) k=VK_F4;
        else if(visible){
            if(edge&0x40) k='C';else if(edge&1) k=VK_UP;else if(edge&2) k=VK_DOWN;
            else if(edge&4) k=VK_LEFT;else if(edge&8) k=VK_RIGHT;
            else if(edge&0x1000) k=VK_RETURN;else if(edge&0x2000) k=VK_ESCAPE;
            else if(edge&0x200) k='E';else if(edge&0x100) k='Q';
            else if(edge&0x4000) k='X';
        }
        if(visible){
            if(!studio::poll())k=VK_F4;
            else {studio::interact(tab,sel,variant,k);if(studio::hit)logLine("Lucia Morph | click dispatched");}
        }
        if(visible&&k==previewLocation::copyAction){
            previewLocation::copy(studio::game);
            k=0;
        }
        if(visible&&k==outfitMaker::openAction){
            if(tint::panel)tint::input(VK_ESCAPE);
            if(tab==modelSearch::tabIndex){tab=modelSearch::previousTab;sel=0;variant=0;}
            selectLook(nullptr,0);
            outfitMaker::enter();
            outfitMaker::beginScene();
            k=0;
        }
        if(visible&&!outfitMaker::open){
            modelSearch::rebuild(tab,sel,variant);
            if(modelSearch::focused&&(k==VK_RETURN||k==VK_ESCAPE||k==VK_BACK)){
                modelSearch::dismiss();k=0;
            }
        }
        if(outfitMaker::open){
            if(!visible||k==VK_F4||k==VK_BACK||k==VK_ESCAPE||k==outfitMaker::backAction){
                outfitMaker::endScene();
                outfitMaker::leave();
                if(k!=VK_F4)k=0;
            }else{
                framing::tick(true);
                blockGameInput(VH_BLOCK_KEYBOARD|VH_BLOCK_PAD_NAV);
                if(modelSearch::changed)outfitMaker::rebuild();
                if(k==VK_UP)outfitMaker::move(-1);
                if(k==VK_DOWN)outfitMaker::move(1);
                if(k==VK_PRIOR)outfitMaker::move(-outfitMaker::pageSize);
                if(k==VK_NEXT)outfitMaker::move(outfitMaker::pageSize);
                if(k==VK_LEFT||k==VK_RIGHT)outfitMaker::cycleVariant(k==VK_LEFT?-1:1);
                if(k==VK_RETURN&&outfitMaker::canApply())if(const auto item=outfitMaker::tryOnItem())outfitMaker::queue(*item);
                if(k=='Z'||k=='X')view.angle+=(k=='Z'?-1.f:1.f)*.78539816f;
                if(view.ready&&!frame()){discard();view.failed=true;}
                studio::renderOutfit();
                continue;
            }
        }
        if(visible&&(tint::panel||k=='C')){if(k!='X'&&k!='Z'){tint::input(k);if(k!=VK_F4)k=0;}}if(k==VK_F4){
            if(!visible)previewLocation::captureCamera();
            visible=!visible;pending=false;
        }
#ifndef CHECK_MENU
        if(k==supportAction&&visible){
            visible=false;
            note("Lucia Morph | Thank you! ko-fi.com/ssyst3m opens in your browser");
            AllowSetForegroundWindow(ASFW_ANY);
            // Off the script thread: opening a browser can take a moment.
            if(const HANDLE thread=CreateThread(nullptr,0,[](LPVOID)->DWORD{
                const HRESULT co=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED|COINIT_DISABLE_OLE1DDE);
                ShellExecuteW(nullptr,L"open",L"https://ko-fi.com/ssyst3m",nullptr,nullptr,SW_SHOWNORMAL);
                if(SUCCEEDED(co))CoUninitialize();
                return 0;
            },nullptr,0,nullptr))CloseHandle(thread);
        }
#endif
        if(k==restoreLookAction&&visible){
            pending=false;selectLook(nullptr,0);
            if(restore()){
                g_appliedRow=nullptr;g_appliedParts.clear();
                if(!clearLook())note("Lucia Morph | Could not clear the saved look");
                else note("Lucia Morph | Auto-resume disabled");
#ifndef CHECK_MENU
                repairLucia(current());  // no original look to restore when the save itself is broken
#endif
            }
        }
#ifndef CHECK_MENU
        // A save made with a removed mod can load Lucia without a head: give her own back.
        if(!visible&&!valid(backup)&&GetTickCount64()>=repairCheck){
            const auto now=GetTickCount64();repairCheck=now+1000;
            const auto me=current();
            morph::Parts wornNow;
            if(eligible(me)&&vh::invoke<uint64_t>(model,me)==luciaStory&&
               nativeExists(wardrobe::fadedIn)&&vh::invoke<bool>(wardrobe::fadedIn)&&
               nativeExists(wardrobe::cutscene)&&!vh::invoke<bool>(wardrobe::cutscene)&&readWorn(me,wornNow)){
                const bool known=me==repairPed;repairPed=me;
                if(repairWatch.due(now,known,wornNow)){
                    logLine("Lucia Morph | Lucia has no head in this save: repairing her");
                    repairLucia(me);
                    continue;
                }
                if(!morph::headless(wornNow))repairCheck=now+5000;
                else if(!known&&morph::foreign(wornNow))
                    note("Lucia Morph | Lucia has no head the mod knows • If she is invisible, press Restore Lucia in F4");
            }else repairWatch.since=0;
        }
#endif
        if(pending&&!visible&&GetTickCount64()>=nextCheck){
            auto now=GetTickCount64();nextCheck=now+750;
#ifndef CHECK_MENU
            auto p=findLucia();  // also when the game loads on Jason with Lucia nearby
#else
            auto p=current();
#endif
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
                g_dressTarget=p==current()?Entity{}:p;
                selectLook(row,look);view.clicked=now;view.commit=true;
                continue;
            }
        }
#ifndef CHECK_MENU
        // Put the last applied look back on Lucia when the game dressed her again (switch to Jason, call, mission).
        if(!pending&&!visible&&g_appliedRow&&!g_appliedParts.empty()&&GetTickCount64()>=keepCheck){
            const auto now=GetTickCount64();keepCheck=now+1000;
            const auto me=current();
            if(me!=keepPlayer){keepPlayer=me;switchedAt=now;}
            const auto lucia=findLucia();
            // The player may change the clothes of Lucia in shops: only act on her right after a switch back.
            const bool watched=lucia.valid()&&(lucia!=me||now-switchedAt<30000);
            const bool lost=watched&&eligible(lucia)&&!wearsApplied(lucia);
            if(!lost){keepSince=0;if(watched)keepTries=0;}
            else if(lucia!=keepCandidate){keepCandidate=lucia;keepSince=now;keepTries=0;}
            else if(!keepSince)keepSince=now;
            else if(now-keepSince>=3000&&now>=keepRetry&&keepTries<3){
                keepTries++;keepRetry=now+20000;keepSince=0;
                g_dressTarget=lucia==current()?Entity{}:lucia;
                logLine(lucia==current()?"Lucia Morph | Lucia lost her look: restoring it":
                    "Lucia Morph | Lucia (not controlled) lost her look: restoring it");
                selectLook(g_appliedRow,g_appliedLook);view.clicked=now;view.commit=true;
                continue;
            }
        }
#endif
        if(k==VK_ESCAPE||k==VK_BACK) visible=false;
        framing::tick(visible);
        if(!visible){if(studio::game)studio::end();selectLook(nullptr,0);continue;}
        blockGameInput(VH_BLOCK_KEYBOARD|VH_BLOCK_PAD_NAV);
        if(k=='T')storySkinMode=!storySkinMode;
        if(k=='Q'||k=='E'){
            if(tab==modelSearch::tabIndex)tab=modelSearch::previousTab;
            modelSearch::leaveTab();
            tab=(tab+(k=='Q'?groupCount-1:1))%groupCount;
            sel=0;variant=0;
        }
            int count=int(tabs[tab].size());
        if (!count) {
            selectLook(nullptr,0);
            studio::render(tab,0,0);
            continue;
        }
        int delta=k==VK_UP?-1:k==VK_DOWN?1:k==VK_NEXT?page:k==VK_PRIOR?-page:0;
        sel=((sel+delta)%count+count)%count;
        if(delta) variant=0;
        auto row=tabs[tab][sel];
        if (k=='F' && !tint::panel) {
            if (!toggleFavorite(row)) note("Lucia Morph | Could not save favorites");
            else if (tab==favoriteTab) {
                if (tabs[tab].empty()) {
                    sel=0;variant=0;
                    selectLook(nullptr,0);
                    studio::render(tab,sel,variant);
                    continue;
                }
                sel=std::min(sel,int(tabs[tab].size())-1);
                variant=0;
                row=tabs[tab][sel];
            }
        }
        auto list=variants(*row);
        if(!list.count||!view.available)variant=-1;
        if(view.available&&(k==VK_LEFT||k==VK_RIGHT)){
            variant+=k==VK_LEFT?-1:1;
            if(variant>=list.count)variant=-1;
            if(variant< -1)variant=list.count-1;
        }
        selectLook(row,list.at(variant));
        const auto next=tabs[tab][(sel+1)%count];
        previewNeighbors(next,variants(*next).at(0),variant+1<list.count?list.at(variant+1):0);
        if(k=='Z'||k=='X')view.angle+=(k=='Z'?-1.f:1.f)*.78539816f;
        if(view.ready&&!frame()){discard();view.failed=true;}
        if(k==VK_RETURN){
            view.clicked=GetTickCount64();
            if(!view.ready)note("MorphMenu | Loading selected outfit…");
            visible=false;framing::tick(false);studio::end();view.commit=true;continue;
        }
        studio::render(tab,sel,variant);
    }
}
}
#ifdef CHECK_MENU
#include "CheckMerge.hpp"
#include "CheckRepair.hpp"
#include "ShopWardrobe.hpp"
int main(){
    setvbuf(stdout,nullptr,_IONBF,0);
    framing::test(); previewClock::test(); previewLocation::test(); nativeStage::test(); dressObserver::test(); previewPose::test(); wardrobe::test(); tint::testSkinMatch();
    using tint::Mix;
    {
        tint::SkBlock tone{},heat{};
        tint::g_skb=&tone;tint::g_warm=&heat;
        for(int i=0;i<10;i++){tone.hash[i]=100+i;heat.hash[i]=200+i;}
        struct Entry{uintptr_t ptr;float strength;unsigned pad;};
        struct Layers{Entry rows[29];int count;} stacks[5]{};
        struct Appearance{char pad[0x220];uintptr_t layers[5];} app{};
        struct Record{char pad[0x48];uint32_t hash;} ids[10]{};
        for(int z:{0,1,2,4}){
            app.layers[z]=(uintptr_t)&stacks[z];stacks[z].count=2;
            ids[2*z].hash=tone.hash[2*z+1];ids[2*z+1].hash=heat.hash[2*z];
            stacks[z].rows[0]={(uintptr_t)&ids[2*z],.3f,0};stacks[z].rows[1]={(uintptr_t)&ids[2*z+1],.6f,0};
        }
        tint::SkAppRead a{};
        assert(tint::sk_read_app((uintptr_t)&app,a,tint::sk_pair(-30,60),0,0)&&a.dirty==0);
        int delta[]={0,10,0};
        assert(tint::sk_read_app((uintptr_t)&app,a,tint::sk_pair(-30,60),0,tint::sk_zpack(delta))&&a.dirty==18);
        assert(tint::sk_read_app((uintptr_t)&app,a,tint::sk_pair(-30,60),0,0,tint::sk_zpack(delta))&&a.dirty==18);
        assert(tint::sk_read_app((uintptr_t)&app,a,0,0,0)&&a.dirty==23);
        {
            Appearance native{};
            std::remove_reference_t<decltype(stacks[0])> full{};
            unsigned char preset[0x58]{},ref[0x80]{},layer[0x60]{};
            auto writePointer=[](unsigned char* at,const void* pointer){memcpy(at,&pointer,sizeof pointer);};
            memset(preset+0x18,0xff,29);
            preset[0x18+12]=preset[0x18+13]=preset[0x18+14]=0;
            writePointer(preset+0x40,ref);
            writePointer(ref+0x60,layer);
            writePointer(layer+0x40,preset);
            ref[0x75]=1;
            full.count=1;
            full.rows[0]={(uintptr_t)preset,1.f,0};
            native.layers[1]=(uintptr_t)&full;
            assert(tint::sk_read_app((uintptr_t)&native,a,0,0,tint::sk_zpack(delta),0,true));
            assert(a.tints[1]==3&&a.desired[1][0]==0&&!(a.dirty&(1<<1)));
            puts("PASS automatic matching leaves saturated native tint layers intact");
        }
        tint::g_skb=tint::g_warm=nullptr;
        puts("PASS simulated head, torso, legs, arms, warmth, neutral and hair exclusion");
    }
    Mix test{{-100,100,35,-5,90},true};
    assert(tint::sk_tone(test.pair())==-100&&tint::sk_warm(test.pair())==100);
    const tint::MatchOffsets offsets{35,35,0,0,true};
    assert(tint::sk_zof(test.zones(offsets),0)==35&&tint::sk_zof(test.zones(offsets),1)==30&&tint::sk_zof(test.zones(offsets),2)==100);
    assert(tint::save(test));tint::saved={};tint::load(false);assert(tint::saved.pair()==test.pair()&&tint::saved.zones()==test.zones());
    tint::input('C');tint::input(VK_LEFT);assert(tint::draft.v[0]==-100);
    tint::input('R');assert(!tint::draft.active());tint::input(VK_ESCAPE);assert(tint::saved.active());
    assert(DeleteFileW(tint::path().c_str()));tint::saved={};
    puts("PASS skin save, load, match, clamp, reset, cancel");
    Layout fr{true},us{false};
    assert(fr.command('A')==us.command('Q')&&fr.command('W')==us.command('Z'));
    assert(fr.command('E')=='E'&&fr.command('X')=='X'&&fr.command('Q')==0&&fr.command('Z')==0);
    puts("PASS: AZERTY and QWERTY bindings");
    assert(storySkinMode);
    morph::checks();
    morph::repairChecks();
    assert(covered({0x4A3A9B7Bull,0xD4EB5470ull}));
    indexModels();
    modelSearch::test();outfitMaker::test();
    assert(tabs[0].size()==2);
    assert(tabs[0][1]->model_hash64==mandyModel);
    auto modelToSave=tabs[0][0];
    assert(toggleFavorite(modelToSave) && isFavorite(modelToSave));
    loadFavorites();
    assert(tabs[favoriteTab].size()==1 && tabs[favoriteTab].front()==modelToSave);
    assert(toggleFavorite(modelToSave));
    loadFavorites();
    assert(tabs[favoriteTab].empty());
    DeleteFileW(favoritePath().c_str());
    puts("PASS favorite save, reload and removal");
    {
        int tab=0,sel=0,v=0;DWORD key=0;
        auto click=[&](float a,float b){studio::mx=a;studio::my=b;studio::hit=true;studio::drag=-1;key=0;studio::interact(tab,sel,v,key);};
        assert(studio::x(studio::split)==.5f&&studio::y(studio::height)==1.f);
        using studio::Rect;
        auto at=[&](Rect r){click(r.x+r.w*.5f,r.y+r.h*.5f);};
        at(studio::modelRow(1));assert(sel==1&&tab==0);
        at(studio::outfitNext);assert(v==1);
        at(studio::tabRect(2));assert(tab==2&&sel==0);
        at(studio::pageNext);assert(sel==9);
        const auto slider=studio::skinRow(0);
        click(slider.x,studio::skinRow(0).y+20);assert(tint::panel&&tint::draft.v[0]==-100);
        click(slider.x+slider.w*.5f,studio::skinRow(1).y+20);assert(tint::draft.v[1]==0);
        click(slider.x+slider.w-.01f,studio::skinRow(2).y+20);assert(tint::draft.v[2]==100);
        at(studio::automatic);assert(tint::draft.match);
        at(studio::skinCancel);assert(!tint::panel&&!tint::saved.active());
        click(studio::zoomBar.x+studio::zoomBar.w*.5f,studio::zoomBar.y+20);
        assert(studio::drag==studio::zoomDrag&&std::abs(nativeStage::zoom-2.f)<1e-4f);
        click(studio::zoomBar.x+1,studio::zoomBar.y+20);assert(nativeStage::zoom==1.f);
        view.ready=true;
        click(1080,410);assert(studio::drag==studio::panDrag);
        view.ready=false;
        at(studio::sourceNpc);assert(!storySkinMode);
        at(studio::sourceLucia);assert(storySkinMode);
        at(studio::restoreButton);assert(key==restoreLookAction);
        assert(!keyboard().command('R'));
        at(studio::applyButton);assert(key==VK_RETURN);
        at(studio::supportButton);assert(key==supportAction);
        at(studio::favoriteButton);assert(key=='F');
        at(studio::copySpot);assert(key==previewLocation::copyAction);
        at(studio::makerButton);assert(key==outfitMaker::openAction);
        outfitMaker::enter();
        using outfitMaker::Section;using outfitMaker::Category;
        at(studio::copySpot);assert(key==previewLocation::copyAction);
        at(studio::makerGroupRow(2));assert(outfitMaker::section==Section::Accessories);
        at(studio::sectionRect(1));assert(outfitMaker::section==Section::Clothing&&outfitMaker::group==Category::All);
        for(auto r:outfitMaker::results)assert(outfitMaker::sectionOf(outfitMaker::list[outfitMaker::garments[r].primary].kit.category)==Section::Clothing);
        at(studio::sectionRect(2));at(studio::makerGroupRow(1));assert(outfitMaker::group==Category::Hats);
        at(studio::makerItemRow(0));assert(outfitMaker::tryOnItem()&&key==0);
        at(studio::makerApply);assert(key==0);
        outfitMaker::tryOnReady=true;
        at(studio::makerApply);assert(key==VK_RETURN);
        // Colour swatches select a variant directly.
        for(int row=0;row<outfitMaker::pageSize&&row<int(outfitMaker::results.size());++row){
            at(studio::makerItemRow(row));
            if(outfitMaker::tryOnGarment()->variants.size()<3)continue;
            at(studio::swatch(2));assert(outfitMaker::variantIndex==2);
            at(studio::makerColorPrev);assert(outfitMaker::variantIndex==1);
            break;
        }
        at(studio::makerStrip);assert(outfitMaker::lastJob==outfitMaker::Job::Strip);
        outfitMaker::lastJob=outfitMaker::Job::None;
        at(studio::makerUndo);assert(outfitMaker::lastJob==outfitMaker::Job::None);
        outfitMaker::undoParts={morph::luciaHead};
        at(studio::makerUndo);assert(outfitMaker::lastJob==outfitMaker::Job::Undo);
        outfitMaker::undoParts.clear();
        at(studio::makerCurrent);assert(key==0&&!outfitMaker::tryOnItem());
        at(studio::makerBack);assert(key==outfitMaker::backAction);
        outfitMaker::leave();
        at(studio::closeButton);assert(key==VK_F4);
        // Visual check: every screen state rendered by the real drawing code.
        assert(!fopen_s(&mock,"preview.html","wb"));
        fputs("<meta charset=utf-8><body style='margin:0;background:#303238;display:flex;flex-direction:column;gap:16px'>",mock);
        auto scene=[&](const char* caption){
            fprintf(mock,"<div style='color:#ccc;font:14px Segoe UI;padding:4px 8px'>%s</div>"
                "<svg width='1440' height='880' viewBox='0 0 1440 880' style='white-space:pre'><defs><linearGradient id='g' x1='0' y1='0' x2='0' y2='1'>"
                "<stop offset='0' stop-color='#7d8fa3'/><stop offset='1' stop-color='#3b3f38'/></linearGradient></defs>"
                "<rect x='720' y='0' width='720' height='880' fill='url(#g)'/>"
                "<ellipse cx='1080' cy='250' rx='26' ry='32' fill='#c99b7c'/><rect x='1040' y='285' width='80' height='300' rx='30' fill='#2e3440'/>"
                "<rect x='1048' y='580' width='28' height='200' rx='12' fill='#262a33'/><rect x='1084' y='580' width='28' height='200' rx='12' fill='#262a33'/>",caption);
        };
        view.ready=true;
        scene("Models");studio::mx=studio::modelRow(3).x+20;studio::my=studio::modelRow(3).y+10;
        studio::render(0,1,2);fputs("</svg>",mock);
        scene("Models, editing skin, Pedestrians page 2");tint::input('C');tint::cursor=1;tint::draft.v[1]=35;
        studio::mx=studio::applyButton.x+40;studio::my=studio::applyButton.y+20;
        studio::render(1,11,-1);tint::input(VK_ESCAPE);fputs("</svg>",mock);
        outfitMaker::enter();
        scene("Outfit Maker, overview");studio::mx=studio::makerGroupRow(1).x+30;studio::my=studio::makerGroupRow(1).y+10;
        studio::renderOutfit();fputs("</svg>",mock);
        outfitMaker::setGroup(int(Category::Tops));
        for(int row=0;row<int(outfitMaker::results.size());++row){
            outfitMaker::choose(row);
            const auto garment=outfitMaker::tryOnGarment();
            if(garment->variants.size()>=6&&*outfitMaker::tryOnItem()->kit.color)break;
        }
        outfitMaker::cycleVariant(1);outfitMaker::cycleVariant(1);outfitMaker::tryOnReady=true;
        scene("Outfit Maker, item with colours");studio::mx=studio::makerApply.x+30;studio::my=studio::makerApply.y+20;
        studio::renderOutfit();fputs("</svg>",mock);
        outfitMaker::showCurrent();outfitMaker::status="Removed 9 pieces. Pick items to build a new outfit.";
        outfitMaker::undoParts={morph::luciaHead};
        scene("Outfit Maker, after Remove all clothes");studio::mx=studio::makerStrip.x+30;studio::my=studio::makerStrip.y+20;
        studio::renderOutfit();fputs("</svg>",mock);
        outfitMaker::undoParts.clear();outfitMaker::leave();view.ready=false;
        fclose(mock);
        puts("PASS mouse navigation, paging, variants, sliders, match, cancel, apply and close");
    }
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
    for(int i=0;i<favoriteTab;i++){
        auto& t=tabs[i];
        if(t.empty()) return 1;
        printf("%zu ",t.size());
        for(auto r:t){
            if(!r->model_hash64 || !r->name[0]) return 2;
            auto list=variants(*r);named+=list.count>0;
            assert(!list.at(-1)&&!list.at(list.count));
        }
    }
    printf("indexed=%d\n",named);
    size_t nativeLooks=0;
    for(int i=0;i<favoriteTab;i++)for(auto r:tabs[i]){
        const auto list=variants(*r);
        for(int v=-1;v<list.count;v++){
            const auto look=list.at(v);
            assert(previewSource(*r,look,false)==r->model_hash64);
            assert(previewSource(*r,look,true)==(look?0x05fe32fb3876d61dull:r->model_hash64));
            nativeLooks+=look!=0;
        }
    }
    printf("PASS every explicit variant (%zu) is read on its exact donor model\n",nativeLooks);
}
#else
BOOL APIENTRY DllMain(HMODULE m,DWORD why,LPVOID reserved){
    if(why==DLL_PROCESS_ATTACH){moduleHandle=m;keyboardHandlerRegister(key);scriptRegister(m,run);scriptRegister(m,worker);}
    else if(why==DLL_PROCESS_DETACH && !reserved){previewPose::stop();dressObserver::watch(0);keyboardHandlerUnregister(key);scriptUnregister(m);}
    return TRUE;
}
#endif
