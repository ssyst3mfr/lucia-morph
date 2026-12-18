#pragma once

namespace previewLocation {
constexpr DWORD copyAction=0x10003;
constexpr uint64_t gameplayCoord=0xF467A691A6ACDFDFull, gameplayFov=0x311391AF095691A5ull,
    entityRotation=0x3CD34B701F635079ull;
constexpr int rotationOrder=2;
struct CameraPose{Vector3 position,rotation;float fov=0;};
struct Location{
    Vector3 position,rotation,forward;
    float heading=0;
    bool hasRotation=false,hasCamera=false;
    CameraPose camera{};
};
CameraPose cameraBeforeMenu{};
bool cameraCaptured=false;
uint64_t copiedUntil=0;

bool finite(Vector3 a){return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z);}
bool valid(const CameraPose& pose){
    return finite(pose.position)&&finite(pose.rotation)&&framing::degrees(pose.fov)>0;
}
float headingDegrees(Vector3 forward){
    float angle=std::atan2(-forward.x,forward.y)/degree;
    if(angle<0.f)angle+=360.f;
    return angle==0.f?0.f:angle;
}
std::string report(const Location& spot){
    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    stream<<std::fixed<<std::setprecision(5)<<"Lucia Morph preview location\r\n";
    const auto vector=[&](const char* name,Vector3 value){
        stream<<name<<" x="<<value.x<<" y="<<value.y<<" z="<<value.z<<"\r\n";
    };
    vector("Player position",spot.position);
    stream<<"Player heading (native)="<<spot.heading
        <<"\r\nPlayer heading (degrees, from forward)="<<headingDegrees(spot.forward)<<"\r\n";
    vector("Player forward",spot.forward);
    if(spot.hasRotation||spot.hasCamera)stream<<"Euler rotation order="<<rotationOrder<<"\r\n";
    if(spot.hasRotation)vector("Player rotation (native)",spot.rotation);
    if(spot.hasCamera){
        vector("Gameplay camera position",spot.camera.position);
        vector("Gameplay camera rotation (native)",spot.camera.rotation);
        stream<<"Gameplay camera FOV (degrees)="<<framing::degrees(spot.camera.fov)<<"\r\n";
    }
    return stream.str();
}
#ifndef CHECK_MENU
void captureCamera(){
    cameraCaptured=false;
    if(!nativeExists(gameplayCoord)||!nativeExists(gameplayFov)||!nativeExists(framing::gameplayRot))return;
    cameraBeforeMenu={vh::invoke<Vector3>(gameplayCoord),vh::invoke<Vector3>(framing::gameplayRot,rotationOrder),
        vh::invoke<float>(gameplayFov)};
    cameraCaptured=valid(cameraBeforeMenu);
}
bool clipboard(HWND owner,const std::string& value){
    if(!owner||GetForegroundWindow()!=owner)return false;
    const std::wstring wide(value.begin(),value.end());
    const size_t bytes=(wide.size()+1)*sizeof(wchar_t);
    auto storage=GlobalAlloc(GMEM_MOVEABLE,bytes);
    if(!storage)return false;
    auto destination=GlobalLock(storage);
    if(!destination){GlobalFree(storage);return false;}
    memcpy(destination,wide.c_str(),bytes);
    GlobalUnlock(storage);
    if(!OpenClipboard(owner)){GlobalFree(storage);return false;}
    const bool success=EmptyClipboard()&&SetClipboardData(CF_UNICODETEXT,storage);
    CloseClipboard();
    if(!success)GlobalFree(storage);
    return success;
}
void copy(HWND window){
    const auto controlled=current();
    if(!live(controlled)||!nativeExists(forwardVec)){note("Lucia Morph | Player coordinates unavailable");return;}
    Location spot{};
    spot.position=vh::invoke<Vector3>(pos,controlled,false);
    spot.heading=vh::invoke<float>(heading,controlled);
    spot.forward=vh::invoke<Vector3>(forwardVec,controlled);
    if(current()!=controlled||!finite(spot.position)||!std::isfinite(spot.heading)||!finite(spot.forward)||
       std::hypot(spot.forward.x,spot.forward.y)<.01f){
        note("Lucia Morph | Player coordinates unavailable");return;
    }
    if(nativeExists(entityRotation)){
        spot.rotation=vh::invoke<Vector3>(entityRotation,controlled,rotationOrder);
        spot.hasRotation=finite(spot.rotation);
    }
    spot.hasCamera=cameraCaptured;
    spot.camera=cameraBeforeMenu;
    if(!clipboard(window,report(spot))){note("Lucia Morph | Clipboard unavailable, try again");return;}
    copiedUntil=GetTickCount64()+2400;
    note("Lucia Morph | Preview coordinates copied");
}
#else
void captureCamera(){}
void copy(HWND){}
void test(){
    Location spot{};
    spot.position={-123.25f,40.5f,11.75f};
    spot.forward={1.f,0.f,0.f};
    spot.heading=4.712389f;
    spot.hasRotation=true;
    spot.rotation={0.f,0.f,4.712389f};
    spot.hasCamera=true;
    spot.camera={{-120.f,40.f,13.f},{-.12f,0.f,1.f},.785398f};
    const auto exported=report(spot);
    assert(exported.find("Player position x=-123.25000 y=40.50000 z=11.75000")!=exported.npos);
    assert(exported.find("Player heading (degrees, from forward)=270.00000")!=exported.npos);
    assert(exported.find("Player rotation (native)")!=exported.npos&&exported.find("Gameplay camera FOV (degrees)=44.99999")!=exported.npos);
    spot.hasCamera=false;
    assert(report(spot).find("Gameplay camera")==std::string::npos);
    puts("PASS preview location export, player heading and optional gameplay camera");
}
#endif
}

