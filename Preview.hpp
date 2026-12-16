#pragma once
constexpr uint64_t camPos=0x13D4BE90ACAD1FDAull,camRot=0x7A22D9359FD97A42ull,
 camFov=0xE1AF7095FB508868ull,ratio=0xF9F0FE6C20641BA6ull,
 moveTo=0x53E25C7ADC65CCAEull,turn=0xBA3B9AE430D463F9ull,show=0x37B27ED0E86B4B03ull,
 freeze=0x294E68AB82610485ull,collision=0xF6BAC47309907DF6ull,
 ignoreEvents=0x9268240B607556B2ull,forwardVec=0xA44F6468DBED263Full;
constexpr float degree=.01745329252f,centerX=.615f;
struct Preview {
    Entity actor{},viewer{};
    Entity lease{};
    unsigned source=invalid;
    bool skin=true;
    morph::Parts required;
    const PedCatalogEntry* row=nullptr;
    unsigned serial=0,look=0;
    uint64_t due=0,clicked=0;
    bool reusable=false,positioned=false;
    Vector3 last{};
    float lastYaw=0;
    bool ready=false,failed=false,commit=false,busy=false,available=true;
    float angle=0;
} view;
bool dummy(){return live(view.actor)&&view.actor!=current();}
void clearSelection(){
    if(valid(view.source))vh::invoke<void>(release,view.source);
    view.source=invalid;
    if(view.lease.valid())vh::invoke<void>(freeModelLook,view.lease);
    view.lease={};view.required.clear();
}
void discard(){
    clearSelection();
    if(dummy()){
        vh::invoke<void>(show,view.actor,false);
        vh::invoke<void>(drop,reinterpret_cast<uint64_t>(&view.actor));
    }
    view.actor={};view.ready=view.reusable=view.positioned=false;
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
    view.positioned=false;
}
void selectLook(const PedCatalogEntry* row,unsigned look){
    if(view.row==row&&view.look==look&&view.skin==storySkinMode) return;
    view.skin=storySkinMode;
    if(view.ready&&dummy()) vh::invoke<void>(show,view.actor,false);
    ++view.serial;view.row=row;view.look=look;view.ready=false;view.failed=false;
    view.failed=!view.available;
    view.due=GetTickCount64()+110;view.angle=0;
}
bool covered(const morph::Parts& items){
    bool top=false,bottom=false;
    for(auto p:items){
        using morph::hash;
        switch(morph::lookup(uint32_t(p))){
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
bool frame(){
    if(!dummy()||current()!=view.viewer||!live(view.viewer)) return false;
    auto c=vh::invoke<Vector3>(camPos),r=vh::invoke<Vector3>(camRot,2);
    auto pc=vh::invoke<Vector3>(pos,view.viewer,false);
    float aspect=vh::invoke<float>(ratio),v=vh::invoke<float>(camFov);
    if(!(aspect>=1&&aspect<5)) aspect=1.77778f;
    if(v>3.2f) v*=degree;
    if(!(v>.35f&&v<2.6f)) v=.94f;
    float yaw=std::atan2(c.x-pc.x,pc.y-c.y);
    bool degrees=std::abs(r.z)>6.29f||std::abs(r.x)>1.65f||std::cos(r.z*degree-yaw)>std::cos(r.z-yaw);
    float a=r.z*(degrees?degree:1.f),pitch=r.x*(degrees?degree:1.f);
    // NO_OFFSET uses the root near the pelvis. The clear window runs from
    // y=.206 to .640. Reserve margin for heels, hair and taller silhouettes.
    float t=std::tan(v*.5f),depth=1.82f/(.35f*2*t);
    float side=(2*centerX-1)*aspect*t*depth,up=.154f*t*depth;
    float along=depth*std::cos(pitch)-up*std::sin(pitch);
    Vector3 q{c.x-std::sin(a)*along+std::cos(a)*side,c.y+std::cos(a)*along+std::sin(a)*side,
        c.z+std::sin(pitch)*depth+std::cos(pitch)*up+.035f};
    if(!std::isfinite(q.x+q.y+q.z)) return false;
    auto f=vh::invoke<Vector3>(forwardVec,view.viewer);
    auto h=vh::invoke<float>(heading,view.viewer);
    float face=std::atan2(q.x-c.x,c.y-q.y)+view.angle;
    if(std::abs(h)>6.29f||std::cos(h*degree-std::atan2(-f.x,f.y))>std::cos(h-std::atan2(-f.x,f.y))) face/=degree;
    // Avoid restarting the pose with a teleport every frame at rest.
    auto distance=[](Vector3 x,Vector3 y){return std::abs(x.x-y.x)+std::abs(x.y-y.y)+std::abs(x.z-y.z);};
    if(!view.positioned||distance(q,view.last)>.006f||distance(q,vh::invoke<Vector3>(pos,view.actor,false))>.04f){
        vh::invoke<void>(moveTo,view.actor,q,true,true,false,0.f);
        view.last=q;
    }
    if(!view.positioned||std::abs(view.lastYaw-face)>.002f){
        vh::invoke<void>(turn,view.actor,face);view.lastYaw=face;
    }
    view.positioned=true;
    return true;
}
bool prepare(const PedCatalogEntry& row,unsigned look,unsigned serial){
    clearSelection();
    view.viewer=current();
    if(!eligible(view.viewer))return false;
    auto active=[&]{return view.serial==serial&&current()==view.viewer&&dummy();};
    auto at=vh::invoke<Vector3>(pos,view.viewer,false);
    at.z-=5;
    // Keep the staging actor hidden until the combined outfit is verified.
    constexpr uint64_t neutral=0x05fe32fb3876d61dull;
    bool reuse=view.reusable&&look&&dummy();
    view.reusable=false;
    if(!reuse){
        discard();
        if(!spawnPed(neutral,at,0.f,&view.actor)||!dummy())return false;
    }
    auto d=view.actor;
    vh::invoke<void>(show,d,false);
    if(!reuse)pin(d);
    if(!active())return false;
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
            WAIT(55);
        }while(GetTickCount64()<deadline);
        logLine(error);return false;
    };
    unsigned temp=invalid;
    if(!capture(face,temp,"MorphMenu | neutral head unavailable"))return false;
    vh::invoke<void>(release,temp);
    struct Lease {
        Entity id{};
        ~Lease(){if(id.valid()) vh::invoke<void>(freeModelLook,id);}
    } lease;
    if(look){
        if(!streamLook(row.model_hash64,look,lease.id)){logLine("MorphMenu | model request refused");return false;}
        auto until=GetTickCount64()+8000;
        while(active()&&!vh::invoke<bool>(loaded,lease.id)){
            if(GetTickCount64()>until)return false;
            WAIT(0);
        }
        if(!active())return false;
        if(!vh::invoke<bool>(applyRequest,d,lease.id,false)){logLine("MorphMenu | mannequin rejected outfit");return false;}
    }else{
        discard();
        if(!spawnPed(row.model_hash64,at,0.f,&view.actor)||!dummy())return false;
        d=view.actor;
        vh::invoke<void>(show,d,false);pin(d);
    }
    for(int i=0;i<3&&active();i++)WAIT(0);
    Copy stripped,selected,original,playerCopy;
    if(!capture(parts,stripped.id,"MorphMenu | selected head unavailable"))return false;
    if(!active()||!original.take(d)||!selected.take(d)||!playerCopy.take(view.viewer))return false;
    auto required=requiredLayers(row,look);
    morph::Plan plan;
    auto error=morph::assemble(game,playerCopy.id,selected.id,plan,required,view.skin,true);
    if(error){logLine(error);return false;}
    if(!covered(plan.donor.rest)){logLine("MorphMenu | clothing not confirmed");return false;}
    auto retain=[&]{
        view.source=original.id;original.id=invalid;
        view.required=required;
        view.lease=lease.id;lease.id={};
    };
    if(view.commit&&active()){retain();return true;}
    if(!beginLoad(selected.id)){logLine("MorphMenu | preview load failed");return false;}
    auto until=GetTickCount64()+8000;
    while(active()&&GetTickCount64()<until){
        WAIT(0);
        if(!active())return false;
        auto req=vh::invoke<Entity>(request,selected.id);req.b=uint32_t(req.b);
        if(!req.valid()||!vh::invoke<bool>(loaded,req))continue;
        if(!vh::invoke<bool>(applyRequest,d,req,false))return false;
        auto deadline=GetTickCount64()+1100;
        do{
            WAIT(0);
            if(!active())return false;
            morph::Parts actual;
            if(readWorn(d,actual)&&plan.matches(actual,true)){
                logLine(view.skin?"Lucia Morph | preview verified: player face + story skin":"Lucia Morph | preview verified: player face + donor skin");
                pin(d);
                if(!frame())return false;
                if(!view.commit)vh::invoke<void>(show,d,true);
                view.reusable=look!=0;
                retain();
                return true;
            }
        }while(GetTickCount64()<deadline);
        logLine("MorphMenu | preview verification failed");return false;
    }
    return false;
}
// Keep the tested automatic path if a model does not support a preview.
void directApply(const PedCatalogEntry& row,unsigned look){
    auto p=current();
    if(!eligible(p)){note("MorphMenu | Switch to Lucia and exit your vehicle");return;}
    auto q=vh::invoke<Vector3>(pos,p,false); q.z-=3;
    Entity e{};
    if(!spawnPed(row.model_hash64,q,0.f,&e)||!live(e)||e==current()){
        note("MorphMenu | Model unavailable");return;
    }
    if(nativeExists(show)) vh::invoke<void>(show,e,false);
    if(nativeExists(freeze)) vh::invoke<void>(freeze,e,true);
    for(int i=0;i<(look?1:6);i++) WAIT(0);
    bool ok=current()==p&&live(e)&&e!=p&&vh::invoke<uint64_t>(model,e)==row.model_hash64;
    Entity lease{};
    if(ok&&look){
        ok=streamLook(row.model_hash64,look,lease);
        auto until=GetTickCount64()+8000;
        while(ok&&!vh::invoke<bool>(loaded,lease)){
            WAIT(0);
            ok=GetTickCount64()<until&&current()==p&&live(e);
        }
        if(ok)ok=vh::invoke<bool>(applyRequest,e,lease,false);
        if(ok)for(int i=0;i<3;i++)WAIT(0);
    }
    if(ok&&current()==p&&live(e)&&e!=p) attempt(e,requiredLayers(row,look),lease,row,look);
    else note("MorphMenu | Outfit unavailable • Press ← on outfit 01 to try Auto");
    if(lease.valid())vh::invoke<void>(freeModelLook,lease);
    if(live(e)&&e!=current()) vh::invoke<void>(drop,reinterpret_cast<uint64_t>(&e));
}
void worker(){
    for(;;){
        WAIT(0);
        if(view.commit){
            view.busy=true;view.commit=false;
            if(view.ready&&dummy()&&current()==view.viewer){
                vh::invoke<void>(show,view.actor,false);
                attempt(view.actor,view.required,view.lease,*view.row,view.look,&view.source);
            }else if(view.row){
                discard();
                logLine("MorphMenu | direct apply");
                directApply(*view.row,view.look);
            }
            char msg[100];sprintf_s(msg,"MorphMenu | validation to completion %llu ms",GetTickCount64()-view.clicked);logLine(msg);
            discard();selectLook(nullptr,0);view.busy=false;continue;
        }
        if(!view.ready&&view.actor.valid()&&(!visible||!view.row||!view.reusable)) discard();
        if(!visible||!view.row||view.ready||view.failed||GetTickCount64()<view.due) continue;
        const auto token=view.serial;
        char line[160];sprintf_s(line,"MorphMenu | preview %s %08X",view.row->name,view.look);logLine(line);
        bool ok=prepare(*view.row,view.look,token);
        if(token!=view.serial||!ok)discard();
        if(token==view.serial){view.ready=ok;view.failed=!ok;logLine(ok?"MorphMenu | preview ready":"MorphMenu | preview failed");}
    }
}
