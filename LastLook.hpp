#pragma once
HMODULE moduleHandle{};
struct Selection {
    int tab=0, index=0, variant=0;
    bool skin=true;
};
std::wstring moduleFolder(){
    wchar_t file[32768];
    DWORD n=GetModuleFileNameW(moduleHandle,file,DWORD(std::size(file)));
    if(!n||n>=std::size(file))return {};
    std::wstring name(file,n);
    return name.substr(0,name.find_last_of(L"\\/")+1);
}
std::wstring savePath(){
#ifdef CHECK_MENU
    return moduleFolder()+L"LuciaMorph-test-"+std::to_wstring(GetCurrentProcessId())+L".last";
#else
    return moduleFolder()+L"LuciaMorph.last";
#endif
}
bool resolveLook(uint64_t key,unsigned look,int skin,Selection& out){
    if(skin!=0&&skin!=1)return false;
    for(int t=0;t<groupCount;t++)for(int i=0;i<int(tabs[t].size());i++){
        auto row=tabs[t][i];
        if(row->model_hash64!=key)continue;
        auto list=variants(*row);
        for(int v=-1;v<list.count;v++)if(list.at(v)==look){
            out={t,i,v,skin!=0};return true;
        }
    }
    return false;
}
bool readLook(Selection& out){
    FILE* f=nullptr;
    if(_wfopen_s(&f,savePath().c_str(),L"rb"))return false;
    unsigned long long modelKey=0;unsigned look=0;int skin=0;
    int n=fscanf_s(f,"LM1 %16llx %8x %1d",&modelKey,&look,&skin);
    int end=fgetc(f);fclose(f);
    return n==3&&end==EOF&&resolveLook(modelKey,look,skin,out);
}
bool writeLook(const PedCatalogEntry& row,unsigned look,bool skin){
    auto path=savePath(),tmp=path+L".tmp";
    FILE* f=nullptr;
    if(_wfopen_s(&f,tmp.c_str(),L"wb"))return false;
    bool ok=fprintf(f,"LM1 %016llX %08X %d",row.model_hash64,look,int(skin))>0;
    if(fclose(f)||!ok||!MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
        DeleteFileW(tmp.c_str());return false;
    }
    return true;
}
bool clearLook(){
    return DeleteFileW(savePath().c_str())||GetLastError()==ERROR_FILE_NOT_FOUND;
}
