#pragma once

namespace previewClock {
constexpr uint64_t hours=0x3D4E6E6637D30DF7ull,minutes=0x47DC2440B1E9DDCEull,
    seconds=0x9D4A0F7F49EFE541ull,day=0x3ABB7F5A20D02869ull,month=0x86154E53D2BB1703ull,
    year=0x73B5B7451EC9235Dull,paused=0xE140157F368C1995ull,pause=0x6D40C881B2E5A6F3ull,
    setTime=0x04D21127C5AD3A60ull,setDate=0xA9D6BE1DFD52CF6Dull;
constexpr char recoveryKey[]="LUCIA_MORPH_PREVIEW_CLOCK";
struct Clock {
    int hour=-1,minute=-1,second=-1,dayOfMonth=0,monthOfYear=-1,fullYear=0;
    bool stopped=false;
    bool valid()const{
        return hour>=0&&hour<24&&minute>=0&&minute<60&&second>=0&&second<60&&
            dayOfMonth>=1&&dayOfMonth<=31&&monthOfYear>=0&&monthOfYear<=12&&fullYear>=1;
    }
};
Clock saved;
bool supported(){
    for(const auto id:{hours,minutes,seconds,day,month,year,paused,pause,setTime,setDate})
        if(!nativeExists(id))return false;
    return true;
}
bool remember(const Clock& clock){
    char state[128]{};
    sprintf_s(state,"%lu %d %d %d %d %d %d %d",GetCurrentProcessId(),clock.hour,clock.minute,clock.second,
        clock.dayOfMonth,clock.monthOfYear,clock.fullYear,int(clock.stopped));
    return SetEnvironmentVariableA(recoveryKey,state)!=0;
}
Clock previous(){
    char state[128]{};
    const auto length=GetEnvironmentVariableA(recoveryKey,state,DWORD(sizeof state));
    Clock result;
    unsigned long pid=0;int stopped=0;
    if(!length||length>=sizeof state||
       sscanf_s(state,"%lu %d %d %d %d %d %d %d",&pid,&result.hour,&result.minute,&result.second,
           &result.dayOfMonth,&result.monthOfYear,&result.fullYear,&stopped)!=8||
       pid!=GetCurrentProcessId()||(stopped!=0&&stopped!=1))return {};
    result.stopped=stopped!=0;
    return result;
}
void begin(){
    if(saved.valid()||!supported())return;
    const Clock before{vh::invoke<int>(hours),vh::invoke<int>(minutes),vh::invoke<int>(seconds),
        vh::invoke<int>(day),vh::invoke<int>(month),vh::invoke<int>(year),vh::invoke<bool>(paused)};
    if(!before.valid()||!remember(before))return;
    saved=before;
    if(!saved.stopped)vh::invoke<void>(pause,true);
    vh::invoke<void>(setTime,12,0,0,false);
    logLine("Lucia Morph | preview clock set to noon");
}
void restore(){
    const Clock before=saved.valid()?saved:previous();
    if(!before.valid()||!supported())return;
    if(vh::invoke<int>(day)!=before.dayOfMonth||vh::invoke<int>(month)!=before.monthOfYear||
       vh::invoke<int>(year)!=before.fullYear)
        vh::invoke<void>(setDate,before.dayOfMonth,before.monthOfYear,before.fullYear);
    vh::invoke<void>(setTime,before.hour,before.minute,before.second,false);
    if(vh::invoke<bool>(paused)!=before.stopped)vh::invoke<void>(pause,before.stopped);
    saved={};
    SetEnvironmentVariableA(recoveryKey,nullptr);
    logLine("Lucia Morph | preview clock restored");
}
#ifdef CHECK_MENU
void test(){
    assert(!Clock{}.valid());
    const Clock original{23,42,19,17,11,2026,true};
    assert(original.valid()&&remember(original));
    const auto state=previous();
    assert(state.hour==23&&state.minute==42&&state.second==19&&state.dayOfMonth==17&&
        state.monthOfYear==11&&state.fullYear==2026&&state.stopped);
    SetEnvironmentVariableA(recoveryKey,nullptr);
    assert(!previous().valid());
    puts("PASS preview clock keeps the original time, date and pause state through reload");
}
#endif
}

