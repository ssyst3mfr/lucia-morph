#pragma once

namespace modelSearch {
constexpr int tabIndex=groupCount;
constexpr size_t limit=48;
std::wstring query;
bool focused=false,changed=false;
int previousTab=0;

std::string normalized(std::wstring text){
    std::string result;
    result.reserve(text.size());
    for(wchar_t c:text){
        c=static_cast<wchar_t>(towlower(c));
        switch(c){
        case L'À':case L'Â':case L'Ä':case L'Á':case L'à':case L'â':case L'ä':case L'á':c=L'a';break;
        case L'É':case L'È':case L'Ê':case L'Ë':case L'é':case L'è':case L'ê':case L'ë':c=L'e';break;
        case L'Î':case L'Ï':case L'Í':case L'î':case L'ï':case L'í':c=L'i';break;
        case L'Ô':case L'Ö':case L'Ó':case L'ô':case L'ö':case L'ó':c=L'o';break;
        case L'Ù':case L'Û':case L'Ü':case L'Ú':case L'ù':case L'û':case L'ü':case L'ú':c=L'u';break;
        case L'Ç':case L'ç':c=L'c';break;
        }
        if((c>=L'a'&&c<=L'z')||(c>=L'0'&&c<=L'9'))result.push_back(char(c));
        else if(!result.empty()&&result.back()!=' ')result.push_back(' ');
    }
    if(!result.empty()&&result.back()==' ')result.pop_back();
    return result;
}
std::string normalized(const char* text){
    wchar_t buffer[256]{};
    const int count=MultiByteToWideChar(CP_UTF8,0,text,-1,buffer,int(std::size(buffer)));
    return count>0?normalized(std::wstring(buffer,count-1)):std::string{};
}
std::string display(){
    char utf8[limit*4+1]{};
    WideCharToMultiByte(CP_UTF8,0,query.c_str(),-1,utf8,int(std::size(utf8)),nullptr,nullptr);
    return utf8;
}
bool containsAny(const std::string& value,std::initializer_list<const char*> terms){
    return std::any_of(terms.begin(),terms.end(),[&](const char* term){return value.find(term)!=value.npos;});
}

enum class Subject { none, beach, tourist, dancers, nightlife, police, gym, shop, swim };
Subject subject(const std::string& words){
    if(containsAny(words,{"strip","sexe","sex ","danse","dancer","pole dance","exotic dance"})||words=="sex")return Subject::dancers;
    if(containsAny(words,{"plage","beach","seaside","bord de mer"}))return Subject::beach;
    if(containsAny(words,{"tourist","voyageur","vacancier","vacanciere","traveler","traveller"}))return Subject::tourist;
    if(containsAny(words,{"bikini","maillot","baignade","swimwear","swimsuit"}))return Subject::swim;
    if(containsAny(words,{"boite de nuit","discotheque","nightclub","nightlife","vie nocturne","soiree"}))return Subject::nightlife;
    if(containsAny(words,{"police","polici","flic","cop"}))return Subject::police;
    if(containsAny(words,{"muscu","fitness","gym","salle de sport"}))return Subject::gym;
    if(containsAny(words,{"magasin","boutique","vendeuse","store","shop"}))return Subject::shop;
    return Subject::none;
}

int score(Subject key,const std::string& words,const std::string& title,const std::string& model){
    if(words==title)return 100;
    if(!words.empty()&&title.find(words)!=title.npos)return 85;
    const auto texts=title+" "+model;
    switch(key){
    case Subject::beach:
        if(containsAny(texts,{"beach","plage","swim","bikini","surf","watersport"}))return 70;
        return containsAny(texts,{"tourist","traveler","snowbird","vacation"} )?55:0;
    case Subject::tourist:
        return containsAny(texts,{"tourist","traveler","snowbird","vacation","beachgoer"})?65:0;
    case Subject::dancers:
        if(containsAny(texts,{"stripclub","dancer","dancing","dance","nightclub"}))return 74;
        return containsAny(texts,{"nightlife","promoter","sugarbaby","glamour","clubdj"})?43:0;
    case Subject::nightlife:
        return containsAny(texts,{"nightlife","club","party","raver","dancer","promoter","barstaff","bartender"})?65:0;
    case Subject::swim:
        return containsAny(texts,{"swim","beachwear","bikini","watersport"})?65:0;
    case Subject::police:
        return containsAny(texts,{"police","officer","policebeach","sheriff"})?65:0;
    case Subject::gym:
        return containsAny(texts,{"fitness","gym","activewear","yoga","sport"})?65:0;
    case Subject::shop:
        return containsAny(texts,{"shop","clerk","store","vendor"})?65:0;
    default:break;
    }
    // Split a free-form query into words. All words must be present in either
    // the English display label or the underlying catalogue name.
    for(size_t begin=0;begin<words.size();){
        const auto end=words.find(' ',begin);
        if(texts.find(words.substr(begin,end==words.npos?words.npos:end-begin))==texts.npos)return 0;
        if(end==words.npos)break;
        begin=end+1;
    }
    return words.empty()?0:50;
}

void rebuild(int& tab,int& selected,int& variant){
    if(!changed)return;
    changed=false;
    const auto terms=normalized(query);
    auto& found=tabs[tabIndex];
    found.clear();
    if(terms.empty()){
        if(tab==tabIndex){tab=previousTab;selected=0;variant=0;}
        return;
    }
    if(tab!=tabIndex)previousTab=tab;
    tab=tabIndex;selected=0;variant=0;
    const auto topic=subject(terms);
    struct Result {int rank;const PedCatalogEntry* row;};
    std::vector<Result> results;
    std::set<uint64_t> seen;
    for(int i=0;i<groupCount;++i)for(const auto* row:tabs[i]){
        if(!seen.insert(row->model_hash64).second)continue;
        int rank=score(topic,terms,normalized(label(*row)),normalized(row->name));
        if(rank)results.push_back({rank,row});
    }
    std::stable_sort(results.begin(),results.end(),[](const Result& a,const Result& b){return a.rank>b.rank;});
    for(const auto& item:results)found.push_back(item.row);
}
void dismiss(){focused=false;}
void clear(){query.clear();changed=true;}
void leaveTab(){query.clear();changed=false;focused=false;}
void input(DWORD vk,BYTE scan,bool extended,bool alt){
    const bool ctrl=(GetAsyncKeyState(VK_CONTROL)&0x8000)!=0;
    if(vk==VK_RETURN){focused=false;return;}
    if(vk==VK_ESCAPE){focused=false;return;}
    if(vk==VK_BACK){
        if(ctrl)query.clear();else if(!query.empty())query.pop_back();
        changed=true;return;
    }
    if(alt||ctrl||vk==VK_UP||vk==VK_DOWN||vk==VK_PRIOR||vk==VK_NEXT)return;
    const HKL layout=GetKeyboardLayout(GetWindowThreadProcessId(GetForegroundWindow(),nullptr));
    BYTE keys[256]{};
    GetKeyboardState(keys);
    if(GetAsyncKeyState(VK_SHIFT)&0x8000)keys[VK_SHIFT]|=0x80;
    const UINT code=scan?UINT(scan)|(extended?0xe000u:0u):MapVirtualKeyExW(vk,MAPVK_VK_TO_VSC,layout);
    wchar_t letters[8]{};
    const int count=ToUnicodeEx(vk,code,keys,letters,int(std::size(letters)),4,layout);
    for(int i=0;i<count&&query.size()<limit;++i){
        if(letters[i]<32||letters[i]==127||(letters[i]>=0xd800&&letters[i]<=0xdfff))continue;
        query.push_back(letters[i]);changed=true;
    }
}

#ifdef CHECK_MENU
void test(){
    assert(normalized(L"Été, Plage")=="ete plage");
    int tab=0,selected=0,variant=0;
    int beachCount=0;
    for(const auto* text:{L"plage",L"beach",L"sexe",L"strip tise",L"strip club",L"Vicki"}){
        query=text;changed=true;rebuild(tab,selected,variant);
        assert(tab==tabIndex&&!tabs[tab].empty());
        auto includesModel=[&](const char* name){return std::any_of(tabs[tab].begin(),tabs[tab].end(),
            [&](const PedCatalogEntry* row){return strstr(row->name,name)!=nullptr;});};
        if(query==L"plage"){beachCount=int(tabs[tab].size());assert(includesModel("tourist"));}
        else if(query==L"beach")assert(int(tabs[tab].size())==beachCount&&includesModel("tourist"));
        else if(query==L"Vicki")assert(!strcmp(tabs[tab].front()->name,"cs_vicki"));
        else assert(includesModel("stripclubdancers"));
    }
    clear();rebuild(tab,selected,variant);assert(tab==0&&tabs[tabIndex].empty());
    puts("PASS English and French keyword search for beach, tourists and dancers");
}
#endif
}
