#pragma once
namespace framing {
constexpr uint64_t disable=0xF863094301664992ull, gameplay=0xB7CB1BED799F158Eull,
    create=0xD81D29F467466460ull,validCamera=0x89B028FBEAC52BA8ull,
    active=0x9EC7FF3778D6A435ull,renderCams=0x1B6BD1B0CCD7EE98ull,
    destroy=0x2802AEBAB1981F49ull,rendering=0x3AC92C60BBEA0759ull,
    gameplayRot=0xA7D6A859FDAD2D4Aull,focusCoord=0x99BABF1DDA091077ull,
    clearFocus=0x1B6C104179335083ull,entityVisible=0x805BFB3500369134ull;
constexpr uint32_t lr=morph::hash("input_look_lr"),ud=morph::hash("input_look_ud");
static_assert(lr==0xA987235Fu&&ud==0xD2047988u);
float degrees(float f){
    if(!std::isfinite(f)||f<=0)return 0;
    if(f<3.15f)f/=degree;
    return f>=5&&f<=130?f:0;
}
struct Game {
    bool axes=false,ready=false,focusHeld=false;
    Entity hiddenViewer{};
    void init(){
        axes=nativeExists(disable);
        ready=true;
        for(auto id:{gameplay,create,validCamera,active,renderCams,destroy,rendering,ratio,nativeStage::farClip,nativeStage::setCameraCoord,nativeStage::pointAt})
            ready=ready&&nativeExists(id);
    }
    void block(){
        if(axes)for(auto axis:{lr,ud})vh::invoke<void>(disable,0,axis,true);
    }
    static void render(bool on){vh::invoke<void>(renderCams,on,false,0,true,false,0);}
    int open(){
        if(!ready||!vh::invoke<bool>(gameplay))return -1;
        nativeStage::resetFraming();
        const auto stage=nativeStage::position(nativeStage::aspect());
        const int id=vh::invoke<int>(create,0x019286A9u,stage.camera,Vector3{},nativeStage::fieldOfView,true,2);
        if(id<0||!vh::invoke<bool>(validCamera,id))return -1;
        vh::invoke<void>(nativeStage::farClip,id,nativeStage::maxDepth);
        vh::invoke<void>(nativeStage::pointAt,id,stage.aim);
        const auto viewer=current();
        if(live(viewer)){
            const auto p=vh::invoke<Vector3>(pos,viewer,false);
            const float distance=std::hypot(std::hypot(p.x-nativeStage::anchor.x,p.y-nativeStage::anchor.y),
                p.z-nativeStage::anchor.z);
            if(distance>65.f&&nativeExists(focusCoord)&&nativeExists(clearFocus)){
                vh::invoke<void>(focusCoord,nativeStage::anchor,Vector3{});
                focusHeld=true;
            }
            // Avoid drawing the real player through the mannequin if the menu
            // was opened at the capture spot. Restore only a pose we hid.
            if(distance<=12.f&&nativeExists(show)&&nativeExists(entityVisible)&&vh::invoke<bool>(entityVisible,viewer)){
                vh::invoke<void>(show,viewer,false);
                hiddenViewer=viewer;
            }
        }
        nativeStage::cameraId=id;
        char key[128];
        sprintf_s(key,"%lu %d %d %llx %llx",GetCurrentProcessId(),id,int(focusHeld),
            static_cast<unsigned long long>(hiddenViewer.a),static_cast<unsigned long long>(hiddenViewer.b));
        SetEnvironmentVariableA("LUCIA_MORPH_MENU_CAMERA",key);
        previewClock::begin();
        render(true);
        return id;
    }
    void close(int id){
        nativeStage::cameraId=-1;
        if(ready&&vh::invoke<bool>(validCamera,id)){
            bool ours=vh::invoke<bool>(rendering,id);
            vh::invoke<void>(active,id,false);
            if(ours)render(false);
            vh::invoke<void>(destroy,id,false);
        }
        if(hiddenViewer.valid()&&live(hiddenViewer)&&nativeExists(show))
            vh::invoke<void>(show,hiddenViewer,true);
        hiddenViewer={};
        if(focusHeld&&nativeExists(clearFocus))vh::invoke<void>(clearFocus);
        focusHeld=false;
        SetEnvironmentVariableA("LUCIA_MORPH_MENU_CAMERA",nullptr);
        previewClock::restore();
        logLine("Lucia Morph | menu camera released");
    }
    void recover(){
        char key[128]{};DWORD pid=0;int id=-1,focus=0;
        unsigned long long a=0,b=0;
        DWORD n=GetEnvironmentVariableA("LUCIA_MORPH_MENU_CAMERA",key,sizeof key);
        if(n&&n<sizeof key&&sscanf_s(key,"%lu %d %d %llx %llx",&pid,&id,&focus,&a,&b)>=2&&pid==GetCurrentProcessId()&&id>=0){
            focusHeld=focus==1;
            hiddenViewer={a,b};
            close(id);
        }else previewClock::restore();
    }
};
struct Lock {
    int id=-1;
    bool started=false;
    template<class Api> void update(Api& api,bool show){
        if(!show){
            if(id>=0)api.close(id);
            started=false;id=-1;return;
        }
        api.block();
        if(!started){started=true;id=api.open();}
    }
};
Game api;
Lock lock;
void tick(bool show){
    bool first=show&&!lock.started;
    lock.update(api,show);
    nativeStage::active=show && lock.id>=0 && vh::invoke<bool>(rendering,lock.id);
    if(first)logLine(lock.id>=0?"Lucia Morph | ground preview camera started":"Lucia Morph | camera input block only");
}
#ifdef CHECK_MENU
#include <cassert>
void test(){
    struct Fake {
        int blocks=0,opens=0,closes=0;int handle=42;
        void block(){blocks++;}
        int open(){++opens;return handle;}
        void close(int id){
        nativeStage::cameraId=-1;assert(id==42);closes++;}
    } sim;
    Lock session;
    for(bool open:{false,true,true,true,false,false,true,false})session.update(sim,open);
    assert(sim.blocks==4&&sim.opens==2&&sim.closes==2&&session.id==-1);
    sim.handle=-1;
    for(bool open:{true,true,false})session.update(sim,open);
    assert(sim.blocks==6&&sim.opens==3&&sim.closes==2);
    assert(degrees(60)==60&&fabs(degrees(1.04719755f)-60)<.01f&&!degrees(0));
    puts("PASS camera open, hold, release, reopen, unavailable camera, FOV units");
}
#endif
}
