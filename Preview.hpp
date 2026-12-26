#pragma once
constexpr uint64_t ratio=0xF9F0FE6C20641BA6ull,
 moveTo=0x53E25C7ADC65CCAEull,turn=0xBA3B9AE430D463F9ull,show=0x37B27ED0E86B4B03ull,
 freeze=0x294E68AB82610485ull,collision=0xF6BAC47309907DF6ull,
 ignoreEvents=0x9268240B607556B2ull,forwardVec=0xA44F6468DBED263Full;
constexpr float degree=.01745329252f; float centerX=.75f,previewScale=.86f/.35f;
struct Preview {
    Entity actor{},viewer{};
    Entity lease{};
    unsigned source=invalid;
    bool skin=true;
    morph::Parts required;
    bodyShape::Values sourceShape;
    // Set only when sourceShape was read on the exact donor model.
    bool nativeShape=false;
    const PedCatalogEntry* row=nullptr;
    unsigned serial=0,look=0;
    uint64_t due=0,clicked=0,selectedAt=0;
    bool reusable=false,positioned=false,hasBun=false,poseHeld=false;
    Vector3 cameraPosition{};
    float lastYaw=0;
    bool ready=false,failed=false,commit=false,busy=false,available=true;
    float angle=0;
} view;
bool dummy(){return live(view.actor)&&view.actor!=current();}
struct WarmLook { const PedCatalogEntry* row=nullptr; unsigned look=0; Entity lease{}; };
constexpr size_t warmLimit=4;
std::vector<WarmLook> warmLooks;
WarmLook primedNeighbors[2]{};
unsigned primedSerial=0;

void clearWarmLooks(){
    for(auto& item:warmLooks)if(item.lease.valid())vh::invoke<void>(freeModelLook,item.lease);
    warmLooks.clear();
}
Entity takeWarmLook(const PedCatalogEntry& row,unsigned look){
    auto it=std::find_if(warmLooks.begin(),warmLooks.end(),[&](const WarmLook& item){
        return item.row==&row&&item.look==look;
    });
    if(it==warmLooks.end())return {};
    const auto lease=it->lease;
    warmLooks.erase(it);
    return lease;
}
void primeLook(const WarmLook& next){
    if(!next.row||!next.look||(next.row==view.row&&next.look==view.look))return;
    if(std::any_of(warmLooks.begin(),warmLooks.end(),[&](const WarmLook& item){
        return item.row==next.row&&item.look==next.look;
    }))return;
    Entity lease{};
    if(!streamLook(next.row->model_hash64,next.look,lease)||!lease.valid())return;
    if(warmLooks.size()==warmLimit){
        vh::invoke<void>(freeModelLook,warmLooks.front().lease);
        warmLooks.erase(warmLooks.begin());
    }
    warmLooks.push_back({next.row,next.look,lease});
}
void previewNeighbors(const PedCatalogEntry* next,unsigned nextLook,unsigned nextOutfit){
    if(primedSerial==view.serial)return;
    primedSerial=view.serial;
    primedNeighbors[0]={next,nextLook,{}};
    primedNeighbors[1]={view.row,nextOutfit,{}};
}
void clearSelection(){
    if(valid(view.source))vh::invoke<void>(release,view.source);
    view.source=invalid;
    if(view.lease.valid())vh::invoke<void>(freeModelLook,view.lease);
    view.lease={};view.required.clear();view.sourceShape.clear();view.nativeShape=false;
}
void discard(){
    previewPose::stop();
    view.poseHeld=false;
    clearSelection();
    if(dummy()){
        vh::invoke<void>(show,view.actor,false);
        vh::invoke<void>(drop,reinterpret_cast<uint64_t>(&view.actor));
    }
    view.actor={};view.ready=view.reusable=view.positioned=view.hasBun=false;
}
void pin(Entity d){
    constexpr uint64_t gravity=0x5EF7C058F31248D7ull,pedGravity=0x495269F5600BB849ull,
        ragdoll=0xA95AB1D54ED7C88Full,headIK=0xD3AACF233EE3E7F6ull,
        legIK=0x900601423C690A47ull,stand=0x126CE6A66E641EC1ull,
        velocity=0x91692E90E3664484ull;
    vh::invoke<void>(ignoreEvents,d,true);
    vh::invoke<void>(collision,d,false,false,false);
    for(auto id:{gravity,pedGravity,ragdoll,headIK}) if(nativeExists(id))vh::invoke<void>(id,d,false);
    if(nativeExists(legIK))vh::invoke<void>(legIK,d,0);
    if(nativeExists(stand))vh::invoke<void>(stand,d,600000);
    if(nativeExists(velocity))vh::invoke<void>(velocity,d,Vector3{});
    vh::invoke<void>(freeze,d,true);
}
void calmPreviewFace(Entity d){
    if(!dummy()||d!=view.actor)return;
    constexpr uint64_t ambient=0x66DA58F19C8C2ECBull,ambientBase=0xEADAB8BFF14FA7A2ull,
        gestures=0xCDFA7FDB450DF3ABull,
        autoLook=0xF9BCB98713B97913ull,clearLook=0x4E646976F07FB0E2ull,
        clearIdle=0xE114E7D08D9DA933ull,clearMood=0xCFD4D778F92C407Cull;
    if(nativeExists(ambient))vh::invoke<void>(ambient,d,false);
    if(nativeExists(ambientBase))vh::invoke<void>(ambientBase,d,false);
    if(nativeExists(gestures))vh::invoke<void>(gestures,d,false,0);
    if(nativeExists(autoLook))vh::invoke<void>(autoLook,d,false);
    for(const auto native:{clearLook,clearIdle,clearMood})
        if(nativeExists(native))vh::invoke<void>(native,d);
}
void selectLook(const PedCatalogEntry* row,unsigned look){
    if(view.row==row&&view.look==look&&view.skin==storySkinMode) return;
    previewPose::stop();
    view.poseHeld=false;
    view.skin=storySkinMode;
    if(view.ready&&dummy()) vh::invoke<void>(show,view.actor,false);
    ++view.serial;view.row=row;view.look=look;view.ready=false;view.failed=false;
    view.failed=!view.available;
    view.selectedAt=GetTickCount64();view.due=view.selectedAt+35;view.angle=0;
    if(!row){clearWarmLooks();primedNeighbors[0]={};primedNeighbors[1]={};}
}
bool covered(const morph::Parts& items){
    bool top=false,bottom=false;
    for(auto p:items){
        using morph::hash;
        switch(retail::category(p)){
        case 0xb26e035du:case 0x908852afu:
        case hash("dress"):case hash("fullbody"):case hash("swimsuit"):case hash("costume"):return true;
        case hash("shirts"):case hash("tshirts"):case hash("tanktops"):case hash("sweatshirts"):
        case hash("hoodies"):case hash("jackets"):case hash("coats"):case hash("vests"):
        case hash("gilets"):case hash("basetops"):case hash("bras"):top=true;break;
        case 0x768bc00au:case hash("pants"):case hash("shorts"):case hash("skirts"):case hash("basebottoms"):bottom=true;break;
        }
    }
    return top&&bottom;
}
namespace nativeStage {
constexpr uint64_t farClip=0x09CFDEEEA1CD7E84ull,pointAt=0xE3C5BF3D6B74C6CBull,
    setCameraCoord=0x611B6219061182BEull;
constexpr Vector3 anchor{-1236.02649f,-3001.45117f,4.25124f};
constexpr Vector3 referenceCamera{-1237.63379f,-2999.67358f,4.52361f};
constexpr float facing=.73211f;
constexpr float fieldOfView=49.55028f,maxDepth=22.f;
const float tangent=std::tan(fieldOfView*degree*.5f);
int cameraId=-1;
bool active=false;
float zoom=1.f,panX=0.f,panY=0.f;
void resetFraming(){zoom=1.f;panX=0.f;panY=0.f;}
float aspect(){
    const float value=vh::invoke<float>(ratio);
    return value>=1.f&&value<5.f?value:1.77778f;
}
struct StageView{Vector3 camera,aim;};
StageView position(float aspect,float magnification=1.f,float offsetX=0.f,float offsetY=0.f){
    const float baseDepth=1.82f/(.35f*previewScale*2.f*tangent);
    const float vertical=.015f*tangent;
    const float lateral=(2.f*centerX-1.f)*aspect*tangent;
    const float pitch=std::asin((anchor.z-referenceCamera.z)/(baseDepth*std::hypot(1.f,vertical)))-std::atan(vertical);
    const float horizontal=std::cos(pitch)-vertical*std::sin(pitch);
    // Keep the original camera bearing. Yaw offsets the framed actor to the right.
    const float yaw=std::atan2(referenceCamera.x-anchor.x,anchor.y-referenceCamera.y)
        +std::atan2(lateral,horizontal);
    const float sx=std::sin(yaw),cy=std::cos(yaw),sp=std::sin(pitch),cp=std::cos(pitch);
    const Vector3 right{cy,sx,0.f},forward{-sx*cp,cy*cp,sp},up{sx*sp,-cy*sp,cp};
    const float depth=baseDepth/magnification;
    const float side=(lateral+offsetX*aspect*tangent)*depth;
    const float rise=(vertical-offsetY*tangent)*depth;
    const Vector3 camera{
        anchor.x-forward.x*depth-right.x*side-up.x*rise,
        anchor.y-forward.y*depth-right.y*side-up.y*rise,
        anchor.z-forward.z*depth-up.z*rise
    };
    return {camera,{camera.x+forward.x*10.f,camera.y+forward.y*10.f,camera.z+forward.z*10.f}};
}

#ifdef CHECK_MENU
void test(){
    auto project=[](const StageView& view,float ratio){
        const Vector3 f{(view.aim.x-view.camera.x)/10.f,(view.aim.y-view.camera.y)/10.f,(view.aim.z-view.camera.z)/10.f};
        const float h=std::hypot(f.x,f.y);
        const Vector3 r{f.y/h,-f.x/h,0.f},u{-f.x*f.z/h,-f.y*f.z/h,h};
        const Vector3 d{anchor.x-view.camera.x,anchor.y-view.camera.y,anchor.z-view.camera.z};
        auto dot=[&](Vector3 axis){return axis.x*d.x+axis.y*d.y+axis.z*d.z;};
        const float z=dot(f);
        assert(z>0&&z+2<maxDepth);
        return Vector3{.5f+dot(r)/(2.f*ratio*tangent*z),.5f-dot(u)/(2.f*tangent*z),z};
    };
    for(float ratio:{1.25f,16.f/9.f,21.f/9.f}){
        const auto initial=position(ratio);
        const auto screen=project(initial,ratio);
        assert(std::abs(screen.x-centerX)<.001f&&std::abs(screen.y-.4925f)<.001f);
        assert(std::abs(initial.camera.z-referenceCamera.z)<.001f);
        assert(std::abs(1.82f/(2.f*tangent*screen.z)-.35f*previewScale)<.001f);
        const auto portrait=project(position(ratio,2.35f,.1f,.2f),ratio);
        assert(std::abs(portrait.z*2.35f-screen.z)<.002f);
        assert(std::abs(portrait.x-(centerX+.05f))<.001f&&std::abs(portrait.y-.5925f)<.001f);
    }
    puts("PASS fixed ground anchor, right-side framing, zoom and pan on three screen ratios");
}
#endif
}

bool frame(){
    if(!nativeStage::active||!dummy()||current()!=view.viewer||!live(view.viewer))return false;
    const auto placement=nativeStage::position(nativeStage::aspect(),nativeStage::zoom,nativeStage::panX,nativeStage::panY);
    const auto& camera=placement.camera;
    if(!std::isfinite(camera.x+camera.y+camera.z))return false;
    const auto f=vh::invoke<Vector3>(forwardVec,view.viewer);
    const auto h=vh::invoke<float>(heading,view.viewer);
    float face=nativeStage::facing+view.angle;
    const auto currentBearing=std::atan2(-f.x,f.y);
    if(std::abs(h)>6.29f||std::cos(h*degree-currentBearing)>std::cos(h-currentBearing))face/=degree;
    if(!view.positioned){
        vh::invoke<void>(moveTo,view.actor,nativeStage::anchor,true,true,false,0.f);
        logLine("Lucia Morph | preview actor anchored at fixed ground location");
    }
    const auto& last=view.cameraPosition;
    if(!view.positioned||std::abs(camera.x-last.x)+std::abs(camera.y-last.y)+std::abs(camera.z-last.z)>.002f){
        vh::invoke<void>(nativeStage::setCameraCoord,nativeStage::cameraId,camera,true);
        vh::invoke<void>(nativeStage::pointAt,nativeStage::cameraId,placement.aim);
        view.cameraPosition=camera;
    }
    if(!view.positioned||std::abs(view.lastYaw-face)>.002f){
        vh::invoke<void>(turn,view.actor,face);
        view.lastYaw=face;
    }
    view.positioned=true;
    return true;
}
// Model that wears the selected variant before the profile is read.
uint64_t previewSource(const PedCatalogEntry& row,unsigned look,bool fallback){
    constexpr uint64_t neutral=0x05fe32fb3876d61dull;
    return fallback&&look?neutral:row.model_hash64;
}
bool prepare(const PedCatalogEntry& row,unsigned look,unsigned serial){
    clearSelection();
    view.viewer=current();
    if(!eligible(view.viewer))return false;
    auto active=[&]{return view.serial==serial&&current()==view.viewer&&dummy();};
    auto at=vh::invoke<Vector3>(pos,view.viewer,false);
    at.z-=5;
    struct Lease {
        Entity id{};
        ~Lease(){if(id.valid()) vh::invoke<void>(freeModelLook,id);}
    } lease;
    if(look){
        lease.id=takeWarmLook(row,look);
        if(lease.id.valid())logLine("Lucia Morph | preview uses preloaded look");
        else if(!streamLook(row.model_hash64,look,lease.id)){
            logLine("MorphMenu | model request refused");return false;
        }
    }
    // Start the outfit stream before spawning the mannequin. The exact donor
    // model wears the chosen variant so its own body profile can be read.
    // The generic mannequin only displays the outfit when the donor model
    // cannot load, and its body profile is never reported as the donor's.
    bool reuse=view.reusable&&look&&dummy()&&vh::invoke<uint64_t>(model,view.actor)==row.model_hash64;
    view.reusable=false;
    bool nativeDonor=true;
    if(!reuse){
        discard();
        const auto first=previewSource(row,look,false);
        if(!spawnPed(first,at,0.f,&view.actor)||!dummy()){
            view.actor={};
            const auto fallback=previewSource(row,look,true);
            if(fallback==first||!spawnPed(fallback,at,0.f,&view.actor)||!dummy())return false;
            nativeDonor=false;
            char line[200];
            sprintf_s(line,"Lucia Morph | %s did not load; preview shows its outfit without a body profile",row.name);
            logLine(line);
        }
    }
    auto d=view.actor;
    vh::invoke<void>(show,d,false);
    if(!reuse)pin(d);
    if(!active()||!frame())return false;
    struct Copy {
        unsigned id=invalid;
        ~Copy(){if(valid(id))vh::invoke<void>(release,id);}
        bool take(Entity e){id=vh::invoke<unsigned>(alloc);return valid(id)&&vh::invoke<bool>(outfit,e,id);}
    };
    morph::Split face,parts;
    auto capture=[&](morph::Split& result,unsigned& kept,const char* error){
        auto deadline=GetTickCount64()+950;
        do {
            if(!active())return false;
            {
                Copy c;
                morph::Split tmp;
                if(c.take(d)&&morph::split(game,c.id,tmp)&&
                   (!look||face.head.empty()||!morph::same(tmp.face,face.face)||!morph::same(tmp.rest,face.rest)||GetTickCount64()+400>=deadline)){
                    result=std::move(tmp);kept=c.id;c.id=invalid;return true;
                }
            }
            WAIT(0);
        }while(GetTickCount64()<deadline);
        logLine(error);return false;
    };
    if(look){
        unsigned temp=invalid;
        if(!capture(face,temp,"MorphMenu | neutral head unavailable"))return false;
        vh::invoke<void>(release,temp);
        auto until=GetTickCount64()+8000;
        while(active()&&!vh::invoke<bool>(loaded,lease.id)){
            if(GetTickCount64()>until)return false;
            WAIT(0);
        }
        if(!active())return false;
        if(!vh::invoke<bool>(applyRequest,d,lease.id,false)){logLine("MorphMenu | mannequin rejected outfit");return false;}
    }
    for(int i=0;i<3&&active();i++)WAIT(0);
    Copy stripped,selected,original,playerCopy;
    if(!capture(parts,stripped.id,"MorphMenu | selected head unavailable"))return false;
    if(!active()||!original.take(d)||!selected.take(d)||!playerCopy.take(view.viewer))return false;
    auto required=requiredLayers(row,look);
    morph::Plan plan;
    bodyShape::Values donorShape;
#ifndef CHECK_MENU
    if(nativeDonor){
        if(vh::invoke<uint64_t>(model,d)!=row.model_hash64){
            char line[200];
            sprintf_s(line,"Lucia Morph | %s body profile rejected: source model mismatch",row.name);
            logLine(line);
            return false;
        }
        donorShape=bodyShape::settled(d);
        if(!active())return false;
        bodyShape::logShape("native capture",row.name,donorShape);
    }
#endif
    const bool nativeShape=nativeDonor&&!donorShape.empty();
    auto error=morph::assemble(game,playerCopy.id,selected.id,plan,required,view.skin,true,!view.skin);
    if(error){logLine(error);return false;}
    if(!covered(plan.donor.rest)){logLine("MorphMenu | clothing not confirmed");return false;}
    auto retain=[&]{
        view.source=original.id;original.id=invalid;
        view.required=required;
        view.sourceShape=std::move(donorShape);
        view.nativeShape=nativeShape;
        view.lease=lease.id;lease.id={};
    };
    if(view.commit&&active()){retain();return true;}
    bool luciaRig=false;
    // Keep the donor collection and body settings captured above. The screen
    // actor uses Lucia's base rig so her facial kits have their native context.
    constexpr uint64_t luciaModel=0x6b13b6b43f959856ull;
    if(morph::has(plan.original.head,morph::luciaHead)){
        Entity mannequin{};
        const bool spawned=spawnPed(luciaModel,at,0.f,&mannequin);
        if(spawned&&live(mannequin)&&mannequin!=current()){
            vh::invoke<void>(show,mannequin,false);
            if(active()&&!view.commit&&vh::invoke<uint64_t>(model,mannequin)==luciaModel){
                vh::invoke<void>(drop,reinterpret_cast<uint64_t>(&view.actor));
                view.actor=d=mannequin;
                view.positioned=false;
                pin(d);
                if(!frame())return false;
                luciaRig=true;
                logLine("Lucia Morph | preview uses Lucia face rig");
            }else{
                vh::invoke<void>(drop,reinterpret_cast<uint64_t>(&mannequin));
            }
        }
        if(!active())return false;
        if(view.commit){retain();return true;}
        if(!luciaRig)logLine("Lucia Morph | Lucia face rig unavailable, keeping donor rig");
    }
    if(!morph::previewWithClearFace(game,selected.id,plan)){
        logLine("Lucia Morph | could not safely isolate preview hair");
        return false;
    }
    // The short tied style is only added to the screen model's collection.
    // The original donor collection retained for Apply is never edited here.
    const auto barePlan=plan;
    const auto readyPreview=[&](unsigned collection,const morph::Plan& wanted,morph::Pair haircut,uint64_t maxWait){
        if(!beginLoad(collection))return false;
        const auto limit=GetTickCount64()+maxWait;
        while(active()&&!view.commit&&GetTickCount64()<limit){
            WAIT(0);
            if(!active()||view.commit)return false;
            auto req=vh::invoke<Entity>(request,collection);req.b=uint32_t(req.b);
            if(!req.valid()||!vh::invoke<bool>(loaded,req))continue;
            if(!vh::invoke<bool>(applyRequest,d,req,false))return false;
            const auto deadline=GetTickCount64()+1100;
            do{
                WAIT(0);
                if(!active()||view.commit)return false;
                morph::Parts actual,withoutHair;
                Copy verification;
                if(!verification.take(d)||!game.read(verification.id,actual)||!wanted.matches(actual,true))continue;
                if(!morph::stripPreviewHair(game,verification.id,actual,withoutHair))return false;
                const auto scalp=morph::except(actual,withoutHair);
                if(haircut ? !morph::same(scalp,{haircut}) : !scalp.empty())return false;
                return true;
            }while(GetTickCount64()<deadline);
            return false;
        }
        return false;
    };
    bool accepted=false,withBun=false;
    for(const auto haircut:{morph::previewBun,morph::previewKnot}){
        if(!active()||view.commit)break;
        if(!game.insert(selected.id,haircut))continue;
        morph::Parts cut;
        if(game.read(selected.id,cut)&&morph::has(cut,haircut)){
            plan=barePlan;
            plan.expected.push_back(haircut);
            plan.original.face.push_back(haircut);
            accepted=readyPreview(selected.id,plan,haircut,1800);
        }
        if(accepted){withBun=true;break;}
        game.removeKit(selected.id,uint32_t(haircut));
    }
    if(view.commit&&active()){retain();return true;}
    if(!accepted&&active()){
        morph::Parts actual;
        if(!game.read(selected.id,actual)||!barePlan.matches(actual,true)||
           std::any_of(actual.begin(),actual.end(),morph::isPreviewCut))return false;
        accepted=readyPreview(selected.id,barePlan,0,8000);
    }
    if(view.commit&&active()){retain();return true;}
    if(!accepted){logLine("MorphMenu | preview verification failed");return false;}
    view.hasBun=withBun;
    logLine(withBun?"Lucia Morph | tied preview hair verified":"Lucia Morph | preview hair fallback");
    pin(d);
    if(!frame())return false;
    calmPreviewFace(d);
    for(int tick=0;tick<5&&active()&&!view.commit;++tick)WAIT(0);
    if(!active())return false;
    if(view.commit){retain();return true;}
#ifndef CHECK_MENU
    if(nativeShape&&luciaRig){
        bodyShape::applyTo(d,donorShape);
        bodyShape::logShape("preview after transfer",row.name,bodyShape::read(d));
    }else if(!nativeShape){
        char line[200];
        sprintf_s(line,"Lucia Morph | %s body profile unavailable; preview keeps the mannequin profile",row.name);
        logLine(line);
    }
    const char* reason=nullptr;
    auto retryUntil=GetTickCount64()+220;
    bool captured=false;
    do{
        captured=previewPose::start(d,reason);
        if(captured||!strcmp(reason,"engine hook"))break;
        WAIT(0);
    }while(active()&&!view.commit&&GetTickCount64()<retryUntil);
    if(!active())return false;
    if(view.commit){previewPose::stop();retain();return true;}
    if(!captured){
        char message[112];
        sprintf_s(message,"Lucia Morph | preview pose unavailable at %s",reason);
        logLine(message);
    }
#endif
    vh::invoke<void>(show,d,true);
    view.reusable=look!=0&&!luciaRig&&nativeDonor;
    retain();
    return true;
}
// Keep the tested automatic path if a model does not support a preview.
void directApply(const PedCatalogEntry& row,unsigned look){
    auto p=subject();
    if(!eligible(p)){note("MorphMenu | Switch to Lucia and exit your vehicle");return;}
    auto q=vh::invoke<Vector3>(pos,p,false); q.z-=3;
    Entity e{};
    if(!spawnPed(row.model_hash64,q,0.f,&e)||!live(e)||e==current()||e==p){
        note("MorphMenu | Model unavailable");return;
    }
    if(nativeExists(show)) vh::invoke<void>(show,e,false);
    if(nativeExists(freeze)) vh::invoke<void>(freeze,e,true);
    for(int i=0;i<(look?1:6);i++) WAIT(0);
    bool ok=subject()==p&&live(e)&&e!=p&&vh::invoke<uint64_t>(model,e)==row.model_hash64;
    Entity lease{};
    if(ok&&look){
        ok=streamLook(row.model_hash64,look,lease);
        auto until=GetTickCount64()+8000;
        while(ok&&!vh::invoke<bool>(loaded,lease)){
            WAIT(0);
            ok=GetTickCount64()<until&&subject()==p&&live(e);
        }
        if(ok)ok=vh::invoke<bool>(applyRequest,e,lease,false);
        if(ok)for(int i=0;i<3;i++)WAIT(0);
    }
    if(ok&&subject()==p&&live(e)&&e!=p) attempt(e,requiredLayers(row,look),lease,row,look);
    else note("MorphMenu | Outfit unavailable • Press ← on outfit 01 to try Auto");
    if(lease.valid())vh::invoke<void>(freeModelLook,lease);
    if(live(e)&&e!=current()&&e!=p) vh::invoke<void>(drop,reinterpret_cast<uint64_t>(&e));
}
void worker(){
    for(;;){
        WAIT(0);
        if(view.commit){
            previewPose::stop();
            view.busy=true;view.commit=false;
            if(view.ready&&dummy()&&current()==view.viewer&&!live(g_dressTarget)){
                vh::invoke<void>(show,view.actor,false);
                attempt(view.actor,view.required,view.lease,*view.row,view.look,&view.source,&view.sourceShape);
            }else if(view.row){
                discard();
                logLine("MorphMenu | direct apply");
                directApply(*view.row,view.look);
            }
            char msg[100];sprintf_s(msg,"MorphMenu | validation to completion %llu ms",GetTickCount64()-view.clicked);logLine(msg);
            g_dressTarget={};discard();selectLook(nullptr,0);view.busy=false;continue;
        }
        if(outfitMaker::sceneStep())continue;
        if(!view.ready&&view.actor.valid()&&(!visible||!view.row||!view.reusable)) discard();
        if(!visible||!nativeStage::active||!view.row)continue;
        if(view.ready){
#ifndef CHECK_MENU
            if(!view.poseHeld&&previewPose::applied()){
                view.poseHeld=true;
                logLine("Lucia Morph | preview skeleton held in live pose pass");
            }
#endif
            for(auto& next:primedNeighbors)if(next.row){
                primeLook(next);next={};break;
            }
            continue;
        }
        if(view.failed||GetTickCount64()<view.due) continue;
        const auto token=view.serial;
        char line[160];sprintf_s(line,"MorphMenu | preview %s %08X",view.row->name,view.look);logLine(line);
        bool ok=prepare(*view.row,view.look,token);
        if(token!=view.serial||!ok)discard();
        if(token==view.serial){
            view.ready=ok;view.failed=!ok;
            if(ok){
                char timing[108];
                sprintf_s(timing,"MorphMenu | preview ready in %llu ms",GetTickCount64()-view.selectedAt);
                logLine(timing);
            }else logLine("MorphMenu | preview failed");
        }
    }
}
