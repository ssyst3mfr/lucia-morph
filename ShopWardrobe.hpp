#pragma once

namespace wardrobe {
// Every donor keeps Lucia's own archetype scale: a donor scale bends her
// knees at rest. An unknown scale (0) is never replaced by a guess.
constexpr float playerScaleFor(float playerScale){
    return playerScale>=.85f&&playerScale<=1.18f?playerScale:0.f;
}
enum class Slot { none, top, upperLayer, baseTop, legs, baseBottom, feet, whole };

Slot slot(uint32_t category){
    using morph::hash;
    switch(category){
    case hash("shirts"):case hash("tshirts"):case hash("tanktops"):case hash("sweatshirts"):case hash("hoodies"):
        return Slot::top;
    case hash("jackets"):case hash("coats"):case hash("vests"):case hash("gilets"):
        return Slot::upperLayer;
    case hash("basetops"):case hash("bras"):
        return Slot::baseTop;
    case 0x768bc00au:case hash("pants"):case hash("shorts"):case hash("skirts"):
        return Slot::legs;
    case hash("basebottoms"):return Slot::baseBottom;
    case hash("shoes"):case hash("boots"):return Slot::feet;
    case 0xb26e035du:case 0x908852afu:case hash("dress"):case hash("fullbody"):case hash("swimsuit"):case hash("costume"):
        return Slot::whole;
    default:return Slot::none;
    }
}
Slot partSlot(morph::Pair item){return slot(retail::category(item));}

morph::Parts piecesIn(const morph::Parts& items,Slot group){
    morph::Parts pieces;
    for(auto item:items)if(partSlot(item)==group)pieces.push_back(item);
    return pieces;
}

// The native outfit is used to identify changed garments. Protected items
// come exclusively from the existing morph, never from the shop's actor.
bool merge(const morph::Parts& morphOutfit,const morph::Parts& nativeBefore,
    const morph::Parts& incoming,morph::Parts& wanted,morph::Parts& added){
    constexpr Slot slots[]={Slot::top,Slot::upperLayer,Slot::baseTop,Slot::legs,Slot::baseBottom,Slot::feet,Slot::whole};
    wanted=morphOutfit;added.clear();
    const auto newWhole=piecesIn(incoming,Slot::whole);
    const bool replacingWhole=!newWhole.empty()&&!morph::same(newWhole,piecesIn(nativeBefore,Slot::whole));
    for(auto group:slots){
        if(replacingWhole&&(group==Slot::top||group==Slot::legs))continue;
        const auto pieces=piecesIn(incoming,group);
        if(pieces.empty()||pieces.size()>3||morph::same(pieces,piecesIn(nativeBefore,group))||
           morph::same(pieces,piecesIn(wanted,group)))continue;
        wanted.erase(std::remove_if(wanted.begin(),wanted.end(),[&](morph::Pair item){
            const auto older=partSlot(item);
            return older==group||(group==Slot::whole&&(older==Slot::top||older==Slot::legs))||
                ((group==Slot::top||group==Slot::legs)&&older==Slot::whole);
        }),wanted.end());
        for(auto item:pieces)if(!morph::has(wanted,item)){wanted.push_back(item);added.push_back(item);}
    }
    return !added.empty()&&morph::has(wanted,morph::luciaHead)&&covered(wanted);
}

bool replaceBodyMeshes(morph::Parts& wanted,const morph::Parts& donor){
    using morph::hash;
    for(auto category:{hash("bodyuppers"),hash("bodylowers")}){
        auto isPart=[&](morph::Pair item){return morph::lookup(uint32_t(item))==category;};
        if(std::count_if(donor.begin(),donor.end(),isPart)!=1)return false;
        const auto replacement=*std::find_if(donor.begin(),donor.end(),isPart);
        if(std::count_if(wanted.begin(),wanted.end(),isPart)!=1)return false;
        *std::find_if(wanted.begin(),wanted.end(),isPart)=replacement;
    }
    return true;
}

bodyShape::Values fitProfile(bodyShape::Values player,const bodyShape::Values& donor){
    for(const auto& [id,value]:donor)
        if(auto item=player.find(id);item!=player.end())item->second=value;
    return player;
}

// Lucia's unmorphed profile is kept in the game process so Insert reloads,
// which find the player already morphed, still restore her own proportions.
constexpr char originalKey[]="LUCIA_MORPH_ORIGINAL_BODY_V1";
std::string encodeOriginal(uint64_t model,float size,const bodyShape::Values& shape){
    char head[48];
    sprintf_s(head,"%016llx %.6f",static_cast<unsigned long long>(model),size);
    std::string text=head;
    for(const auto& [id,value]:shape){
        char item[32];
        sprintf_s(item," %08x=%.6f",id,value);
        text+=item;
    }
    return text;
}
bool decodeOriginal(const std::string& text,uint64_t model,float& size,bodyShape::Values& shape){
    std::istringstream in(text);
    std::string key;
    float value=0;
    if(!(in>>key>>value)||strtoull(key.c_str(),nullptr,16)!=model||key.size()!=16)return false;
    bodyShape::Values parsed;
    std::string item;
    while(in>>item){
        unsigned id=0;float control=0;
        if(sscanf_s(item.c_str(),"%8x=%f",&id,&control)!=2||!std::isfinite(control))return false;
        parsed[id]=control;
    }
    if(parsed.empty())return false;
    size=value;shape=std::move(parsed);
    return true;
}

#ifndef CHECK_MENU
constexpr uintptr_t addLookRva=0x02775560;
constexpr uint64_t playerId=0xBE0F39BFDF49C015ull, controlOn=0xBF3072E0CFFAE89Eull;
constexpr uint64_t fadedIn=0x0430B50DC8065BD9ull, cutscene=0x5729033625EDA6F2ull;
const tint::Site addLookSite{addLookRva,{0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0xb8}};
const tint::Site lockEnter{0x4b40,{0x41,0x57,0x41,0x56,0x56,0x57,0x55,0x53}};
const tint::Site lockLeave{0x4d9dab0,{0x48,0x8b,0x01,0xff,0x49,0x10,0x75,0x2a}};

struct Collection {
    unsigned id=vh::invoke<unsigned>(alloc);
    ~Collection(){if(valid(id))vh::invoke<void>(release,id);}
};
struct State {
    Entity player{};
    uintptr_t actor=0;
    LONG sequence=0;
    uint64_t nextCheck=0, arrived=0;
    float originalSize=0, appliedSize=0;
    morph::Parts nativeBefore, wornMorph, request, donorBody;
    bodyShape::Values originalShape,fittedShape,donorShape;
    const char* donorName="";
    bool syncShape=false;
    bool enabled=false,observing=false,checkShape=false;
} state;

bool nativePartsRaw(unsigned collection,const unsigned char* look){
    auto base=tint::g_base;
    using Lock=void(*)(uintptr_t);
    using Add=uint8_t(*)(unsigned,const unsigned char*,uint8_t,uint8_t);
    const auto lock=base+0x7895ab8;
    bool locked=false;
    __try{
        reinterpret_cast<Lock>(base+lockEnter.rva)(lock);
        locked=true;
        __try {
            return reinterpret_cast<Add>(base+addLookRva)(collection,look,0,0)!=0;
        } __finally {
            if(locked)reinterpret_cast<Lock>(base+lockLeave.rva)(lock);
        }
    } __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
bool nativeParts(const unsigned char (&look)[12],morph::Parts& pieces){
    Collection copy;
    if(!valid(copy.id))return false;
    // Some successful game paths return zero. The contents of the
    // disposable collection determine whether a look was recovered.
    nativePartsRaw(copy.id,look);
    return game.read(copy.id,pieces)&&!pieces.empty();
}

void reset(){dressObserver::watch(0);state={};}
void beforeMorph(Entity ped){
    dressObserver::watch(0);
    if(state.player!=ped){
        state={};
        state.player=ped;
        readWorn(ped,state.nativeBefore);
        const auto key=vh::invoke<uint64_t>(model,ped);
        char saved[2048]{};
        const auto length=GetEnvironmentVariableA(originalKey,saved,DWORD(sizeof saved));
        if(length&&length<sizeof saved&&decodeOriginal(saved,key,state.originalSize,state.originalShape)){
            logLine("Lucia Morph | Lucia original body profile recovered for this game session");
        }else{
            state.originalShape=bodyShape::read(ped);
            state.originalSize=bodyShape::modelSize(key);
            if(!state.originalShape.empty())
                SetEnvironmentVariableA(originalKey,encodeOriginal(key,state.originalSize,state.originalShape).c_str());
        }
    }
}
void restoreBodyShape(Entity ped){
    if(state.player!=ped||!bodyShape::ready())return;
    if(const auto actor=tint::ped_ptr_by_handle(ped)){
        bodyShape::apply(actor,state.originalShape);
        bodyShape::holdSize(actor,state.originalSize);
    }
}
void arm(Entity ped,const morph::Plan& plan,const bodyShape::Values& donorShape,const char* donorName){
    tint::g_base=reinterpret_cast<uintptr_t>(getGameBase());
    if(!tint::site_ok(tint::S_ENTITY_TO_GUID)||state.player!=ped||!morph::has(plan.expected,morph::luciaHead)){
        logLine("Lucia Morph | body transfer skipped: player identity could not be verified");
        return;
    }
    const auto actor=tint::ped_ptr_by_handle(ped);
    if(!actor){logLine("Lucia Morph | body transfer skipped: player pointer unavailable");return;}
    state.actor=actor;
    state.donorName=donorName;
    state.appliedSize=playerScaleFor(state.originalSize);
    bodyShape::holdSize(actor,state.appliedSize);
    tint::logf("Lucia Morph | body scale: player %.3f, applied %.3f, live root %.3f (%s)",
        state.originalSize,state.appliedSize,bodyShape::liveRootSize(actor),donorName);
    // Start from Lucia's own profile so an earlier donor never leaks into this one.
    const auto base=state.originalShape.empty()?bodyShape::read(ped):state.originalShape;
    bodyShape::logShape("player before transfer",donorName,bodyShape::read(ped));
    state.donorShape=donorShape;
    state.fittedShape=fitProfile(base,donorShape);
    const auto changed=bodyShape::apply(actor,state.fittedShape);
    const auto planned=bodyShape::compare(base,donorShape,state.fittedShape);
    if(donorShape.empty())
        tint::logf("Lucia Morph | %s body profile unavailable; Lucia proportions kept",donorName);
    tint::logf("Lucia Morph | body profile %s: %zu source, %zu compatible, %zu differ from Lucia, %u written",
        donorName,planned.source,planned.compatible,planned.distinct,changed);
    state.wornMorph=plan.expected;
    state.donorBody.clear();
    for(auto item:plan.expected){
        const auto category=morph::lookup(uint32_t(item));
        if(category==morph::hash("bodyuppers")||category==morph::hash("bodylowers"))state.donorBody.push_back(item);
    }
    traceParts("shop locked skin meshes",state.donorBody);
    if(plan.extraTone)state.wornMorph.push_back(plan.extraTone);
    state.request.clear();
    state.sequence=dressObserver::latest();
    state.enabled=true;
    bodyShape::logShape("player after transfer",donorName,bodyShape::read(ped));
    state.checkShape=true;
    state.syncShape=true;
    state.arrived=GetTickCount64();
    // The body profile above never depends on the shop observer.
    state.observing=!state.nativeBefore.empty()&&tint::site_ok(addLookSite)&&
        tint::site_ok(lockEnter)&&tint::site_ok(lockLeave)&&dressObserver::install();
    if(state.observing){
        state.sequence=dressObserver::latest();
        dressObserver::watch(actor);
        logLine("Lucia Morph | shop wardrobe active for Lucia");
    }else logLine("Lucia Morph | shop observation unavailable; player profile remains active");
}
bool stillCurrent(LONG sequence){
    return state.enabled&&current()==state.player&&live(state.player)&&
        vh::invoke<uint64_t>(model,state.player)==ownerModel&&dressObserver::latest()==sequence;
}

bool equipMerged(const morph::Parts& wanted,const morph::Parts& added,LONG sequence){
    Collection merged;
    if(!valid(merged.id))return false;
    for(auto item:wanted)if(!game.insert(merged.id,item))return false;
    Collection rollback;
    if(!valid(rollback.id)||!vh::invoke<bool>(appearance,state.player,rollback.id))return false;
    morph::Parts check;
    if(!game.read(merged.id,check)||!morph::same(check,wanted)||!beginLoad(merged.id))return false;
    const auto deadline=GetTickCount64()+3500;
    while(GetTickCount64()<deadline&&stillCurrent(sequence)){
        auto req=vh::invoke<Entity>(request,merged.id);req.b=uint32_t(req.b);
        if(req.valid()&&vh::invoke<bool>(loaded,req)){
            // Do not turn the mod's own dressing call into another shop event.
            dressObserver::watch(0);
            const bool applied=vh::invoke<bool>(applyRequest,state.player,req,false);
            dressObserver::watch(state.actor);
            if(!applied)return false;
            for(int i=0;i<10&&stillCurrent(sequence);++i){
                WAIT(0);
                if(!stillCurrent(sequence))break;
                morph::Parts actual;
                if(!readWorn(state.player,actual)||!morph::has(actual,morph::luciaHead)||!morph::includes(actual,added))continue;
                bool bodyOk=true;
                for(auto item:wanted){
                    auto tag=morph::lookup(uint32_t(item));
                    if((tag==morph::hash("bodyuppers")||tag==morph::hash("bodylowers")||tag==0x9d283797u||
                       tag==morph::hash("bodyshape")||tag==morph::hash("bodyshapes"))&&!morph::has(actual,item))bodyOk=false;
                }
                if(bodyOk){
                    bodyShape::holdSize(state.actor,state.appliedSize);
                    const auto changed=bodyShape::apply(state.actor,state.fittedShape);
                    state.syncShape=true;state.arrived=GetTickCount64();
                    tint::logf("Lucia Morph | shop body verified, %u body controls reapplied",changed);
                    return true;
                }
            }
            if(stillCurrent(sequence)){
                dressObserver::watch(0);
                loadAndApply(rollback.id,state.player);
                bodyShape::apply(state.actor,state.fittedShape);
                dressObserver::watch(state.actor);
            }
            return false;
        }
        WAIT(0);
    }
    return false;
}
void tick(){
    if(!state.enabled)return;
    const auto now=GetTickCount64();
    if(now<state.nextCheck)return;
    state.nextCheck=now+90;
    if(!live(state.player)||vh::invoke<uint64_t>(model,state.player)!=ownerModel){reset();return;}
    if(current()!=state.player){  // Lucia left to the game after a switch: keep only her body size
        if(state.actor&&eligible(state.player))bodyShape::holdSize(state.actor,state.appliedSize);
        return;
    }
    if(eligible(state.player))bodyShape::holdSize(state.actor,state.appliedSize);
    unsigned char look[12]{};
    if(state.observing&&dressObserver::receive(state.sequence,look)){
        state.syncShape=true;
        state.arrived=now;
        morph::Parts incoming;
        if(nativeParts(look,incoming)){
            state.request=std::move(incoming);
            state.arrived=now;
            traceParts("shop game request",state.request);
        }
    }
    if(state.syncShape&&now-state.arrived>=550&&eligible(state.player)){
        state.syncShape=false;
        const auto count=bodyShape::apply(state.actor,state.fittedShape);
        if(count)tint::logf("Lucia Morph | restored %u body controls after game dressing",count);
        if(state.checkShape){
            state.checkShape=false;
            const auto wornProfile=bodyShape::read(state.player);
            const auto base=state.originalShape.empty()?state.fittedShape:state.originalShape;
            const auto check=bodyShape::compare(base,state.donorShape,wornProfile);
            const auto whole=bodyShape::compare(state.fittedShape,state.fittedShape,wornProfile);
            tint::logf("Lucia Morph | %s player shape verification: source %zu, compatible %zu, found %zu/%zu, "
                "donor-specific %zu/%zu, all controls %zu/%zu, scale %.3f (target %.3f)",
                state.donorName,check.source,check.compatible,check.matched,check.compatible,
                check.distinctMatched,check.distinct,whole.matched,whole.compatible,
                bodyShape::liveRootSize(state.actor),state.appliedSize);
            bodyShape::logShape("player verified",state.donorName,wornProfile);
        }
    }
    if(!state.observing||state.request.empty())return;
    if(now-state.arrived>45000){state.request.clear();return;}
    if(now-state.arrived<550||!eligible(state.player))return;
    const auto incoming=state.request;
    morph::Parts nativeWorn;
    if(!readWorn(state.player,nativeWorn))return;
    morph::Parts wornGarments;
    for(const auto item:incoming)if(partSlot(item)!=Slot::none&&morph::has(nativeWorn,item))wornGarments.push_back(item);
    morph::Parts wanted,added;
    const auto sequence=state.sequence;
    bool merged=merge(state.wornMorph,state.nativeBefore,wornGarments,wanted,added);
    if(!merged){
        morph::Parts novel;
        for(auto item:wornGarments)if(!morph::has(state.wornMorph,item))novel.push_back(item);
        // A re-equip can match the pre-morph wardrobe. Only accept that
        // fallback when a single worn garment explains the event.
        if(novel.size()==1)
            merged=merge(state.wornMorph,state.wornMorph,novel,wanted,added);
    }
    if(!merged){
        if(now-state.arrived>3500){
            traceParts("shop no committed garment; worn candidates",wornGarments);
            state.request.clear();
        }
        return;
    }
    state.request.clear();
    if(!replaceBodyMeshes(wanted,state.donorBody)){
        logLine("Lucia Morph | shop purchase kept by game: could not isolate both donor body meshes");
        return;
    }
    traceParts("shop preserved selected skin meshes",state.donorBody);
    traceParts("shop candidate garment",added);
    if(equipMerged(wanted,added,sequence)){
        state.wornMorph=std::move(wanted);
        for(auto group:{Slot::top,Slot::upperLayer,Slot::baseTop,Slot::legs,Slot::baseBottom,Slot::feet,Slot::whole}){
            const auto pieces=piecesIn(incoming,group);
            if(pieces.empty())continue;
            state.nativeBefore.erase(std::remove_if(state.nativeBefore.begin(),state.nativeBefore.end(),
                [&](morph::Pair item){return partSlot(item)==group;}),state.nativeBefore.end());
            state.nativeBefore.insert(state.nativeBefore.end(),pieces.begin(),pieces.end());
        }
        note("Lucia Morph | Shop garment equipped");
    }else{
        logLine("Lucia Morph | shop garment verification failed or a newer game outfit took priority");
    }
}
#endif

#ifdef CHECK_MENU
void test(){
    // Lucia's scale for every donor, whatever the donor archetype reports.
    assert(playerScaleFor(.942f)==.942f);
    assert(playerScaleFor(0.f)==0.f&&playerScaleFor(1.4f)==0.f);
    puts("PASS every donor keeps Lucia's scale; an unknown scale is never replaced by 1.0");
    // Lucia has a control (0x9b89a2b0) that a donor lacks; the donor has one
    // (0x525a6395) that Lucia cannot represent.
    const bodyShape::Values lucia{{0x377b0101u,0.f},{0x6c83d62bu,0.f},{0xb65f7951u,0.f},{0x9b89a2b0u,.3f}};
    const bodyShape::Values mandyShape{{0x377b0101u,.4f},{0x6c83d62bu,.6f},{0xb65f7951u,.2f},{0x525a6395u,.4f}};
    const bodyShape::Values street{{0x377b0101u,.1f},{0x6c83d62bu,0.f},{0xb65f7951u,.7f},{0x9b89a2b0u,.3f}};
    const auto fitted=fitProfile(lucia,mandyShape);
    assert(fitted.size()==4&&fitted.at(0x377b0101u)==.4f&&fitted.at(0x6c83d62bu)==.6f&&
        fitted.at(0xb65f7951u)==.2f&&fitted.at(0x9b89a2b0u)==.3f);
    // Donor A then donor B: B is fitted on Lucia's original, so A never leaks.
    const auto second=fitProfile(lucia,street);
    assert(second.at(0x377b0101u)==.1f&&second.at(0x6c83d62bu)==0.f&&second.at(0xb65f7951u)==.7f);
    assert(fitProfile(lucia,{})==lucia);
    puts("PASS donor profiles fit on Lucia's original; A then B keeps nothing from A");
    // Verification counts only donor values, and separately those that differ from Lucia.
    auto check=bodyShape::compare(lucia,street,second);
    assert(check.source==4&&check.compatible==4&&check.matched==4&&check.distinct==2&&check.distinctMatched==2);
    check=bodyShape::compare(lucia,street,lucia);
    assert(check.matched==2&&check.distinct==2&&check.distinctMatched==0);
    puts("PASS verification never counts Lucia's own values as transferred");
    // A game dressing resets controls to Lucia's; only donor-specific ones are rewritten.
    auto writes=bodyShape::pending(lucia,fitted);
    assert(writes.size()==3);
    auto live=lucia;
    for(const auto& [id,value]:writes)live[id]=value;
    assert(bodyShape::pending(live,fitted).empty()&&bodyShape::compare(lucia,mandyShape,live).distinctMatched==3);
    puts("PASS donor values return after an outfit change resets the body controls");
    float size=0;bodyShape::Values restored;
    const auto saved=encodeOriginal(0x6b13b6b43f959856ull,.942f,lucia);
    assert(decodeOriginal(saved,0x6b13b6b43f959856ull,size,restored)&&std::abs(size-.942f)<1e-5f);
    assert(restored.size()==lucia.size()&&bodyShape::pending(restored,lucia).empty());
    assert(!decodeOriginal(saved,0x95460bfdb3907738ull,size,restored)&&!decodeOriginal("",1,size,restored));
    puts("PASS Lucia's original profile survives a reload for the same model only");
    auto oldTop=morph::sample(morph::hash("shirts"),0);
    auto shopTop=morph::sample(morph::hash("tshirts"),0);
    auto defaultTop=morph::sample(morph::hash("shirts"),1);
    auto newHead=morph::sample(morph::hash("heads"),0);
    auto legs=morph::sample(morph::hash("pants"),0);
    auto oldLegs=morph::sample(morph::hash("pants"),1);
    const auto& skin=morph::storySkin;
    morph::Parts wanted,added;
    const morph::Parts donor={morph::luciaHead,skin[0],skin[1],oldTop,legs};
    const morph::Parts stock={morph::luciaHead,defaultTop,oldLegs};
    assert(merge(donor,stock,{newHead,shopTop,oldLegs},wanted,added));
    assert(morph::same(added,{shopTop}));
    assert(morph::same(wanted,{morph::luciaHead,skin[0],skin[1],shopTop,legs}));
    assert(!merge(donor,stock,stock,wanted,added));
    assert(partSlot(0x44e21c901dba9c94ull)==Slot::top);
    assert(merge(donor,stock,{newHead,0x44e21c901dba9c94ull,oldLegs},wanted,added));
    assert(morph::same(added,{0x44e21c901dba9c94ull}));
    const morph::Parts mandy={0x44e21c90806b7d17ull,0x44e21c902d338191ull};
    assert(replaceBodyMeshes(wanted,mandy));
    assert(morph::includes(wanted,mandy)&&morph::has(wanted,morph::luciaHead)&&morph::includes(wanted,added));
    assert(!morph::has(wanted,skin[0])&&!morph::has(wanted,skin[1]));
    assert(!merge({skin[0],skin[1],oldTop,legs},stock,{shopTop},wanted,added));
    puts("PASS shop garment merge keeps the head, body meshes and unchanged clothing");
}
#endif
}
