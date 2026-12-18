#pragma once

namespace outfitMaker {
enum class Category : uint8_t {
    All, Hats, Helmets, Masks, Eyewear, Bandanas, Tops, Outerwear, Jeans, Pants, Shorts,
    Skirts, Dresses, OnePiece, Swimwear, Underwear, Footwear, Socks, Gloves, Bags,
    Neckwear, Jewelry, Piercings, Accessories, Hair, HairColor, Brows, Lashes, Makeup,
    Nails, Tattoos, Grillz, FacialHair, BodyHair, Count
};
struct Group { const char* name; const char* keywords; };
constexpr Group groups[] = {
    {"All items",""}, {"Hats","hat chapeau casquette bonnet cap beanie"},
    {"Helmets","helmet casque protection"}, {"Masks","mask masque cagoule balaclava"},
    {"Eyewear","glasses lunettes sunglasses soleil goggles"},
    {"Bandanas & headbands","bandana bandeau serre tete headband"},
    {"Tops","top haut tshirt t shirt chemise shirt debardeur tank blouse hoodie pull"},
    {"Jackets & coats","jacket veste manteau coat gilet blazer"},
    {"Jeans","jean jeans denim pantalon"}, {"Pants","pantalon pants trousers leggings legging"},
    {"Shorts","short bermuda"}, {"Skirts","skirt jupe"},
    {"Dresses","dress robe"}, {"One-piece outfits","tenue combinaison costume suit jumpsuit bodysuit"},
    {"Swimwear","swimwear swimsuit maillot de bain plage beach bikini"},
    {"Underwear","underwear sous vetement lingerie soutien gorge bra culotte corset"},
    {"Footwear","shoes chaussures bottes boots basket sneaker heel talon sandale"},
    {"Socks","socks chaussettes bas"}, {"Gloves","gloves gants"},
    {"Bags","bag sac backpack sac a dos"}, {"Neckwear","scarf echarpe foulard tie cravate"},
    {"Jewelry","jewelry bijoux collier necklace bracelet bague ring montre watch boucles"},
    {"Piercings","piercing boucles oreilles nose ear nez"},
    {"Accessories","accessoires accessory ceinture belt casque audio apron tablier"},
    {"Hairstyles","hair cheveux coiffure coupe hairstyle bun chignon perruque"},
    {"Hair colors","hair color couleur cheveux coloration teinture"},
    {"Brows","eyebrow brows sourcils"}, {"Lashes","eyelashes lashes cils"},
    {"Makeup","makeup maquillage lipstick rouge a levres blush fard eyeliner mascara"},
    {"Nails","nails ongles vernis manucure pedicure"},
    {"Tattoos","tattoo tatouage encre"}, {"Grillz","grillz grille dents dentaire"},
    {"Facial hair","beard barbe moustache pilosite"}, {"Body hair","body hair poils pilosite"}
};
static_assert(std::size(groups)==size_t(Category::Count));
constexpr uint16_t noDonor=0xffffu;
constexpr uint32_t baseState=0x44e21c90u;
struct Kit {
    uint32_t id,state,slot,look;
    uint16_t donor;
    Category category;
    bool shop;
    const char* name;
    uint64_t drawable=0;
    uint32_t paint=0;
    const char* color="";
    morph::Pair pair() const { return (morph::Pair(state)<<32)|id; }
};
constexpr Kit stock[] = {
#include <OutfitItems.inc>
};
struct Donor {uint32_t id,look;uint16_t model;};
constexpr Donor sources[]={
#include <OutfitSources.inc>
};
constexpr const char* groupName(Category category){return groups[size_t(category)].name;}
const Kit* firstKit(uint32_t id){
    auto it=std::lower_bound(std::begin(stock),std::end(stock),id,[](const Kit& kit,uint32_t key){return kit.id<key;});
    return it!=std::end(stock)&&it->id==id ? it : nullptr;
}
Kit styleKit(uint32_t id,Category category){
    const auto first=firstKit(id);
    Kit kit=first?*first:Kit{id,baseState,morph::lookup(id),0,noDonor,category,false,""};
    for(auto at=first;at&&at!=std::end(stock)&&at->id==id;++at)
        if(at->state==baseState){kit=*at;break;}
    if(!kit.look){
        auto at=std::lower_bound(std::begin(sources),std::end(sources),id,
            [](const Donor& source,uint32_t key){return source.id<key;});
        if(at!=std::end(sources)&&at->id==id){kit.look=at->look;kit.donor=at->model;}
    }
    kit.category=category;
    return kit;
}
Category styleGroup(const ES_StyleInfo& style){
    switch(style.kind){
    case ES_KIND_HAIR:return style.page==1?Category::HairColor:Category::Hair;
    case ES_KIND_FACIAL_HAIR:return Category::FacialHair;
    case ES_KIND_BROWS:return style.page==9?Category::Lashes:Category::Brows;
    case ES_KIND_MAKEUP:return Category::Makeup;
    case ES_KIND_NAILS:return Category::Nails;
    case ES_KIND_TATTOO:return Category::Tattoos;
    case ES_KIND_GRILLZ:return Category::Grillz;
    case ES_KIND_PIERCING:return Category::Piercings;
    default:return Category::All;
    }
}
enum class Source { Game, NPC, Extended };
struct Entry {
    Kit kit;
    std::string name, search;
    std::string detail;
    Source source;
};
std::vector<Entry> list;
struct Garment {size_t primary;std::string title;std::vector<size_t> variants;};
std::vector<Garment> garments;
std::vector<size_t> results;
size_t counts[size_t(Category::Count)]{};
bool open=false,working=false,tryOnReady=false;
unsigned previewRevision=0;
std::optional<size_t> previewChoice,previewGarment;
size_t variantIndex=0;
std::string status;
int selected=0;
Category group=Category::All;
constexpr int pageSize=10;
constexpr DWORD openAction=0x10001, backAction=0x10002;
// Categories are browsed by section so every list fits without paging.
enum class Section : uint8_t { All, Clothing, Accessories, Beauty, Count };
constexpr const char* sectionNames[]={"All","Clothing","Accessories","Body & beauty"};
constexpr Category clothing[]={Category::Tops,Category::Outerwear,Category::Jeans,Category::Pants,
    Category::Shorts,Category::Skirts,Category::Dresses,Category::OnePiece,Category::Swimwear,
    Category::Underwear,Category::Socks,Category::Footwear};
constexpr Category accessories[]={Category::Hats,Category::Helmets,Category::Masks,Category::Eyewear,
    Category::Bandanas,Category::Gloves,Category::Bags,Category::Neckwear,Category::Jewelry,Category::Accessories};
constexpr Category beauty[]={Category::Hair,Category::HairColor,Category::Brows,Category::Lashes,
    Category::Makeup,Category::Nails,Category::Tattoos,Category::Piercings,Category::Grillz,
    Category::FacialHair,Category::BodyHair};
Section section=Section::All;
struct CategoryList { const Category* items; size_t count; };
CategoryList categoriesOf(Section part){
    switch(part){
    case Section::Clothing:return {clothing,std::size(clothing)};
    case Section::Accessories:return {accessories,std::size(accessories)};
    case Section::Beauty:return {beauty,std::size(beauty)};
    default:return {nullptr,0};
    }
}
Section sectionOf(Category category){
    for(auto part:{Section::Clothing,Section::Accessories,Section::Beauty}){
        const auto list=categoriesOf(part);
        if(std::find(list.items,list.items+list.count,category)!=list.items+list.count)return part;
    }
    return Section::All;
}
// Clothing and worn accessories; the body, face, hair and body art are not clothing.
bool wearable(Category category){
    const auto part=sectionOf(category);
    return part==Section::Clothing||part==Section::Accessories;
}
const ES_Api* extended(){
    __try {const auto api=es_api_get();return api&&api->is_ready()?api:nullptr;}
    __except(EXCEPTION_EXECUTE_HANDLER){return nullptr;}
}
bool extendedSlots(const ES_Api* api){
    return api&&api->version_minor>=1&&api->size>=ES_API_SIZE_1_1;
}
const char* sourceName(Source type){
    switch(type){
    case Source::Game:return "Game";
    case Source::NPC:return "NPC";
    case Source::Extended:return "ExtendedShops";
    }
    return "";
}
#include "OutfitNames.hpp"
const char* frenchColor(const char* name){
    const NameRule colors[]={{"black","noir noire"},{"white","blanc blanche"},{"grey","gris grise"},
        {"gray","gris grise"},{"red","rouge"},{"blue","bleu bleue"},{"navy","bleu marine"},
        {"green","vert verte"},{"yellow","jaune"},{"orange","orange"},{"pink","rose"},{"purple","violet violette"},
        {"brown","marron brun brune"},{"khaki","kaki"},{"beige","beige"},{"cream","creme"},{"gold","or dore"},
        {"silver","argent argente"},{"olive","olive vert"},{"tan","beige brun"},{"teal","bleu canard turquoise"}};
    for(const auto& color:colors)if(!strcmp(color.code,name))return color.title;
    return "";
}
void add(Kit kit,std::string name,Source source,const char* extra=""){
    std::string donor;
    if(kit.donor<std::size(kPedCatalog)){
        const auto& model=kPedCatalog[kit.donor];
        const auto known=labels.find(model.model_hash64);
        if(known!=labels.end())donor=known->second;
        else if(!strcmp(model.name,"player_story000_00"))donor="Lucia";
        else donor=describe(model,5);
    }
    const auto raw=name;
    if(source!=Source::Extended||name.empty())name=readableName(kit,raw);
    std::string search=modelSearch::normalized(name.c_str());
    search+=" ";search+=modelSearch::normalized(raw.c_str());
    search+=" ";search+=groups[size_t(kit.category)].keywords;
    search+=" ";search+=modelSearch::normalized(donor.c_str());
    search+=" ";search+=modelSearch::normalized(extra);
    search+=" ";search+=modelSearch::normalized(sourceName(source));
    search+=" ";search+=modelSearch::normalized(kit.color);
    search+=" ";search+=frenchColor(kit.color);
    std::string detail=sourceName(source);
    if(!donor.empty()&&source==Source::NPC)detail+="  /  "+donor;
    list.push_back({kit,std::move(name),std::move(search),std::move(detail),source});

}
void index(){
    list.clear();std::fill(std::begin(counts),std::end(counts),0);
    const auto api=extended();
    const auto extendedCount=api?std::min(api->style_count(),20000u):0u;
    list.reserve(std::size(stock)+extendedCount);
    std::set<uint32_t> offered;
    for(uint32_t i=0;i<extendedCount;++i){
        ES_StyleInfo style{};
        style.size=sizeof(style);
        if(!api->style_at(i,&style)||!style.kit||!(style.flags&(ES_STYLE_IN_SHOPS|ES_STYLE_VARIANT)))continue;
        const auto category=styleGroup(style);
        if(category==Category::All||!offered.insert(style.kit).second)continue;
        Kit kit=styleKit(style.kit,category);
        style.name[sizeof(style.name)-1]=0;
        style.kind_name[sizeof(style.kind_name)-1]=0;
        add(kit,style.name,Source::Extended,style.kind_name);
    }
    for(const auto& kit:stock)
        if(!offered.count(kit.id))add(kit,kit.name,kit.shop?Source::Game:Source::NPC);
    std::stable_sort(list.begin(),list.end(),[](const Entry& a,const Entry& b){
        if(a.source!=b.source)return a.source<b.source;
        if(a.name!=b.name)return a.name<b.name;
        return a.kit.pair()<b.kit.pair();
    });
    garments.clear();
    std::map<std::tuple<Category,bool,uint64_t>,size_t> byShape;
    for(size_t at=0;at<list.size();++at){
        const auto& item=list[at];
        const auto category=item.kit.category;
        // A shared face mesh is not evidence that two makeup or tattoo layers
        // are the same item. Use mesh identity only for clothing/accessories.
        const bool sharedDrawable=category>=Category::Hats&&category<=Category::Accessories&&item.kit.drawable;
        const auto shape=std::make_tuple(category,sharedDrawable,
            sharedDrawable?item.kit.drawable:uint64_t(item.kit.id));
        const auto inserted=byShape.emplace(shape,garments.size());
        if(inserted.second)garments.push_back({at,item.name,{}});
        auto& options=garments[inserted.first->second].variants;
        const auto sameColor=[&](size_t option){
            return item.kit.paint&&item.kit.paint==list[option].kit.paint;
        };
        if(!std::any_of(options.begin(),options.end(),sameColor))options.push_back(at);
    }
    std::map<std::pair<Category,std::string>,size_t> totals,used;
    for(const auto& garment:garments)++totals[{list[garment.primary].kit.category,garment.title}];
    for(auto& garment:garments){
        const auto category=list[garment.primary].kit.category;
        const auto key=std::make_pair(category,garment.title);
        ++counts[size_t(category)];++counts[0];
        if(totals[key]<=1)continue;
        char suffix[24]{};
        sprintf_s(suffix," %02zu",++used[key]);
        garment.title+=suffix;
    }
}
bool matches(const std::string& search,const std::string& query){
    for(size_t begin=0;begin<query.size();){
        const auto end=query.find(' ',begin);
        if(search.find(query.substr(begin,end==query.npos?query.npos:end-begin))==search.npos)return false;
        if(end==query.npos)break;
        begin=end+1;
    }
    return true;
}
void showCurrent(){
    previewChoice.reset();
    previewGarment.reset();
    variantIndex=0;
    tryOnReady=false;
    ++previewRevision;
}
const Entry* tryOnItem(){
    return previewChoice&&*previewChoice<list.size()?&list[*previewChoice]:nullptr;
}
const Garment* tryOnGarment(){
    return previewGarment&&*previewGarment<garments.size()?&garments[*previewGarment]:nullptr;
}
bool canApply(){return !working&&tryOnReady&&tryOnItem();}
void setVariant(size_t index){
    const auto garment=tryOnGarment();
    if(working||!garment||index>=garment->variants.size())return;
    const auto choice=garment->variants[index];
    if(previewChoice==choice&&tryOnReady)return;
    variantIndex=index;
    previewChoice=choice;
    tryOnReady=false;
    status.clear();
    ++previewRevision;
}
void cycleVariant(int step){
    const auto garment=tryOnGarment();
    if(!garment||garment->variants.size()<2)return;
    const auto count=garment->variants.size();
    setVariant((variantIndex+(step<0?count-1:1))%count);
}
void choose(int row){
    if(working||row<0||size_t(row)>=results.size())return;
    selected=row;
    const auto choice=results[row];
    if(previewGarment==choice){setVariant(variantIndex);return;}
    previewGarment=choice;
    const auto& garment=garments[choice];
    const auto term=modelSearch::normalized(modelSearch::query);
    const auto it=std::find_if(garment.variants.begin(),garment.variants.end(),
        [&term](size_t item){return matches(list[item].search,term);});
    setVariant(it==garment.variants.end()?0:size_t(it-garment.variants.begin()));
}
void rebuild(){
    showCurrent();
    const auto term=modelSearch::normalized(modelSearch::query);
    results.clear();
    for(size_t i=0;i<garments.size();++i){
        const auto& garment=garments[i];
        const auto category=list[garment.primary].kit.category;
        if(group!=Category::All&&category!=group)continue;
        if(group==Category::All&&section!=Section::All&&sectionOf(category)!=section)continue;
        const auto found=[&term](size_t at){return matches(list[at].search,term);};
        if(matches(modelSearch::normalized(garment.title.c_str()),term)||
           std::any_of(garment.variants.begin(),garment.variants.end(),found))results.push_back(i);
    }
    selected=0;
    modelSearch::changed=false;
}
void enter(){
    open=true;status.clear();group=Category::All;section=Section::All;
    modelSearch::leaveTab();index();rebuild();
}
void leave(){
    open=false;showCurrent();status.clear();modelSearch::leaveTab();results.clear();garments.clear();list.clear();
}
void setGroup(int number){
    if(number<0||number>=int(Category::Count))return;
    group=Category(number);
    if(group!=Category::All)section=sectionOf(group);
    rebuild();
}
void setSection(Section part){
    if(part>=Section::Count)return;
    section=part;group=Category::All;rebuild();
}
size_t sectionCount(Section part){
    if(part==Section::All)return counts[0];
    const auto list=categoriesOf(part);
    size_t total=0;
    for(size_t i=0;i<list.count;++i)total+=counts[size_t(list.items[i])];
    return total;
}
void move(int delta){
    if(!results.empty())choose(std::clamp(selected+delta,0,int(results.size())-1));
}
bool protectedPart(morph::Pair pair){
    const auto slot=morph::lookup(uint32_t(pair));
    return pair==morph::luciaHead||morph::tagged(slot,morph::headTags)
        ||slot==morph::hash("bodyuppers")||slot==morph::hash("bodylowers")||slot==0x9d283797u
        ||slot==morph::hash("bodyshape")||slot==morph::hash("bodyshapes")
        ||slot==morph::hash("eyes")||slot==morph::hash("teeth")||slot==morph::hash("skintone");
}
constexpr uint32_t clothingSlots[]={
#include "ClothingSlots.inc"
};
// True for a garment or worn accessory, including the donor's own clothes.
// The head, face details, skin, body meshes, body shape, hair, makeup,
// tattoos and piercings are never clothing.
bool clothingPart(morph::Pair pair){
    if(protectedPart(pair)||morph::tagged(morph::lookup(uint32_t(pair)),morph::detailTags))return false;
    if(const auto kit=firstKit(uint32_t(pair)))return wearable(kit->category);
    const auto slot=retail::category(pair);
    return slot&&std::binary_search(std::begin(clothingSlots),std::end(clothingSlots),slot);
}
morph::Parts undressed(const morph::Parts& worn,morph::Parts& removed){
    morph::Parts kept;
    removed.clear();
    for(auto part:worn)(clothingPart(part)?removed:kept).push_back(part);
    return kept;
}
// One level of undo for the last look Outfit Maker applied.
morph::Parts undoParts;
Entity undoOwner{};
enum class Job { None, Item, Strip, Undo };
enum class Layer { Exact, Top, Outer, Legs, OnePiece, Hat, Hair, Brows, Lashes, Shoes, Stack };
Layer layer(Category category){
    switch(category){
    case Category::Hats:case Category::Helmets:return Layer::Hat;
    case Category::Tops:return Layer::Top;
    case Category::Outerwear:return Layer::Outer;
    case Category::Jeans:case Category::Pants:case Category::Shorts:case Category::Skirts:return Layer::Legs;
    case Category::Dresses:case Category::OnePiece:return Layer::OnePiece;
    case Category::Hair:return Layer::Hair;
    case Category::Lashes:return Layer::Lashes;
    case Category::Footwear:return Layer::Shoes;
    case Category::Tattoos:case Category::Piercings:return Layer::Stack;
    default:return Layer::Exact;
    }
}
bool conflict(const Kit& incoming,morph::Pair worn){
    const auto id=uint32_t(worn);
    if(id==incoming.id)return true;
    if(layer(incoming.category)==Layer::Stack)return false;
    const auto old=firstKit(id);
    const auto wanted=layer(incoming.category);
    if(wanted!=Layer::Exact&&old&&wanted==layer(old->category))return true;
    const auto slot=old&&old->slot?old->slot:morph::lookup(id);
    return incoming.slot&&slot==incoming.slot;
}
bool merge(const morph::Parts& before,const Entry& item,const ES_Api* api,
           morph::Parts& wanted,morph::Parts& removed){
    if(!morph::has(before,morph::luciaHead)||protectedPart(item.kit.pair()))return false;
    for(auto worn:before){
        if(worn==item.kit.pair())continue;
        const bool same=conflict(item.kit,worn)||
            (extendedSlots(api)&&api->same_slot(item.kit.id,uint32_t(worn)));
        if(same&&!protectedPart(worn))removed.push_back(worn);
        else wanted.push_back(worn);
    }
    wanted.push_back(item.kit.pair());
    return wanted.size()<=morph::limit;
}
bool verified(const morph::Parts& actual,const morph::Parts& wanted,const morph::Parts& removed){
    return morph::includes(actual,wanted)&&std::none_of(removed.begin(),removed.end(),
        [&actual](morph::Pair piece){return morph::has(actual,piece);});
}
bool verifiedEquip(const morph::Parts& actual,const morph::Parts& wanted,const morph::Parts& removed,const Kit& item){
    const auto containsKit=[&actual](morph::Pair part){
        return std::any_of(actual.begin(),actual.end(),[part](morph::Pair actualPart){
            return uint32_t(actualPart)==uint32_t(part);
        });
    };
    return std::all_of(wanted.begin(),wanted.end(),[&](morph::Pair part){
        if(uint32_t(part)!=item.id||morph::has(actual,part))return morph::has(actual,part);
        const auto first=firstKit(item.id);
        for(auto kit=first;kit&&kit!=std::end(stock)&&kit->id==item.id;++kit)
            if(kit->pair()!=part&&morph::has(actual,kit->pair()))return false;
        return containsKit(part);
    })&&std::none_of(removed.begin(),removed.end(),[&](morph::Pair part){
        return uint32_t(part)!=item.id&&containsKit(part);
    });
}

#ifndef CHECK_MENU
struct Lease{
    Entity id{};
    Lease()=default;
    Lease(const Lease&)=delete;
    Lease& operator=(const Lease&)=delete;
    Lease(Lease&& other) noexcept:id(other.id){other.id={};}
    Lease& operator=(Lease&& other) noexcept {
        if(this!=&other){releaseNow();id=other.id;other.id={};}
        return *this;
    }
    void releaseNow(){if(id.valid())vh::invoke<void>(freeModelLook,id);id={};}
    ~Lease(){ releaseNow(); }
};
struct WornLease{ morph::Pair pair; Lease ref; };
std::vector<WornLease> leases;
Entity leaseOwner{};
void releaseLooks(){leases.clear();leaseOwner={};}

// Applies a complete look to the player through a disposable collection,
// verifies it, keeps the body profile and scale, and rolls back on failure.
bool dress(Entity ped,uint64_t key,const morph::Parts& before,const morph::Parts& wanted,
           const std::function<bool(const morph::Parts&)>& accepted,morph::Parts& check){
    const auto active=[&]{return eligible(ped)&&ped==current()&&vh::invoke<uint64_t>(model,ped)==key;};
    wardrobe::Collection original, edited;
    if(!valid(original.id)||!valid(edited.id)||!vh::invoke<bool>(appearance,ped,original.id))return false;
    for(auto pair:wanted)if(!game.insert(edited.id,pair))return false;
    if(!game.read(edited.id,check)||!morph::same(check,wanted))return false;
    const bool managed=wardrobe::state.enabled&&wardrobe::state.player==ped;
    // The morph's own profile, not a snapshot taken while the game may be redressing.
    const auto fitted=managed&&!wardrobe::state.fittedShape.empty()?wardrobe::state.fittedShape:bodyShape::read(ped);
    const auto address=managed?wardrobe::state.actor:
        (bodyShape::ready()?tint::ped_ptr_by_handle(ped):0);
    ownerModel=key;
    if(managed)dressObserver::watch(0);
    bool done=false;
    const bool applied=loadAndApply(edited.id,ped);
    if(applied)for(int i=0;i<22&&active();++i){
        if(readWorn(ped,check)&&accepted(check)){done=true;break;}
        WAIT(0);
    }
    if(!done&&active()&&(!readWorn(ped,check)||!morph::same(check,before))){
        if(!loadAndApply(original.id,ped))note("Outfit Maker | Could not restore previous look");
    }
    if(address&&active()){
        bodyShape::apply(address,fitted);
        if(managed)bodyShape::holdSize(address,wardrobe::state.appliedSize);
    }
    if(managed){
        dressObserver::watch(address);
        wardrobe::state.sequence=dressObserver::latest();
        wardrobe::state.request.clear();
    }
    if(!done)return false;
    if(!valid(backup)){
        backup=original.id;original.id=invalid;owner=ped;
    }
    if(managed){
        wardrobe::state.wornMorph=check;
        wardrobe::state.syncShape=true;
        wardrobe::state.arrived=GetTickCount64();
    }
    undoParts=before;undoOwner=ped;
    return true;
}
bool ready(Entity ped,const ES_Api* api){
    if(!eligible(ped)){status="Switch to Lucia outside a vehicle.";return false;}
    if(api&&api->is_shop_open()){status="Close the style shop first.";return false;}
    if(valid(backup)&&(owner!=ped||ownerModel!=vh::invoke<uint64_t>(model,ped))){status="Reopen Outfit Maker on Lucia.";return false;}
    return true;
}
void releaseExtended(const ES_Api* api,uint64_t key,const morph::Parts& removed){
    if(extendedSlots(api))for(auto old:removed)
        if(api->style_state(uint32_t(key),uint32_t(old))&ES_STATE_ACTIVE)
            api->release_slot(uint32_t(key),uint32_t(old));
}
bool equip(const Entry& item){
    const auto ped=current();
    const auto api=extended();
    if(!ready(ped,api))return false;
    const auto key=vh::invoke<uint64_t>(model,ped);
    const auto active=[&]{return eligible(ped)&&ped==current()&&vh::invoke<uint64_t>(model,ped)==key;};
    morph::Parts before,wanted,removed;
    if(!readWorn(ped,before)||!merge(before,item,api,wanted,removed)){
        status="This item cannot be fitted to the current model.";return false;
    }
    if(morph::same(before,wanted)){status="Already equipped.";return false;}
    if(ped!=leaseOwner)releaseLooks();
    Lease local;
    if(item.kit.look&&item.kit.donor<std::size(kPedCatalog)){
        const auto source=kPedCatalog[item.kit.donor].model_hash64;
        if(streamLook(source,item.kit.look,local.id)){
            const auto deadline=GetTickCount64()+3500;
            while(active()&&!vh::invoke<bool>(loaded,local.id)&&GetTickCount64()<deadline)WAIT(0);
        }
    }
    morph::Parts check;
    if(!active()||!readWorn(ped,check)||!morph::same(check,before)){status="The current look changed. Try again.";return false;}
    if(!dress(ped,key,before,wanted,[&](const morph::Parts& actual){
        return verifiedEquip(actual,wanted,removed,item.kit);
    },check)){status="This item could not be equipped.";return false;}
    releaseExtended(api,key,removed);
    leases.erase(std::remove_if(leases.begin(),leases.end(),[&](const WornLease& took){
        return !morph::has(check,took.pair);
    }),leases.end());
    if(local.id.valid()){leaseOwner=ped;leases.push_back({item.kit.pair(),std::move(local)});}
    status="Equipped: "+item.name;
    tint::logf("Lucia Morph | Outfit Maker equipped %08X:%08X",item.kit.id,item.kit.state);
    return true;
}
bool strip(){
    const auto ped=current();
    const auto api=extended();
    if(!ready(ped,api))return false;
    const auto key=vh::invoke<uint64_t>(model,ped);
    morph::Parts before,removed,check;
    if(!readWorn(ped,before)||!morph::has(before,morph::luciaHead)){status="Could not read the current look.";return false;}
    const auto wanted=undressed(before,removed);
    if(removed.empty()){status="Nothing left to remove.";return false;}
    if(!dress(ped,key,before,wanted,[&](const morph::Parts& actual){
        return verified(actual,wanted,removed);
    },check)){status="Clothes could not be removed. The previous look was kept.";return false;}
    releaseExtended(api,key,removed);
    leases.erase(std::remove_if(leases.begin(),leases.end(),[&](const WornLease& took){
        return !morph::has(check,took.pair);
    }),leases.end());
    char line[96];
    sprintf_s(line,"Removed %zu pieces. Pick items to build a new outfit.",removed.size());
    status=line;
    tint::logf("Lucia Morph | Outfit Maker removed %zu clothing pieces, kept %zu",removed.size(),wanted.size());
    return true;
}
bool undo(){
    const auto ped=current();
    if(undoParts.empty()||undoOwner!=ped){status="Nothing to undo.";return false;}
    const auto api=extended();
    if(!ready(ped,api))return false;
    const auto key=vh::invoke<uint64_t>(model,ped);
    morph::Parts before,check;
    if(!readWorn(ped,before)){status="Could not read the current look.";return false;}
    const auto wanted=undoParts;
    const auto removed=morph::except(before,wanted);
    if(!dress(ped,key,before,wanted,[&](const morph::Parts& actual){
        return verified(actual,wanted,removed);
    },check)){status="The previous look could not be restored.";return false;}
    status="Previous look restored.";
    logLine("Lucia Morph | Outfit Maker undo restored the previous look");
    return true;
}
#else
void test(){
    assert(std::size(stock)>10000&&std::size(sources)>10000);
    assert(readableName(stock[0],"Pantscargo 016 hw")=="Cargo Pants");
    assert(readableName(stock[0],"Tanktopcasual 000 un")=="Casual Tank Top");
    assert(readableName(stock[0],"Deep Blue Straight Jeans")=="Deep Blue Straight Jeans");
    assert(readableName(stock[0],"Shirt with Flowers")=="Shirt with Flowers");
    for(const auto& item:sources)assert(item.id&&item.look&&item.model<std::size(kPedCatalog));
    for(const auto& kit:stock)assert(kit.donor==noDonor||kit.donor<std::size(kPedCatalog));
    assert(std::is_sorted(std::begin(stock),std::end(stock),[](const Kit& a,const Kit& b){return a.id<b.id;}));
    enter();
    for(auto words:{L"chapeau",L"masque",L"maquillage",L"jean",L"short",L"chaussures",L"tatouage"}){
        modelSearch::query=words;rebuild();assert(!results.empty());
    }
    modelSearch::query=L"lunettes";setGroup(int(Category::Eyewear));assert(!results.empty());
    for(const auto at:results)assert(list[garments[at].primary].kit.category==Category::Eyewear);
    assert(!tryOnItem()&&!canApply());
    choose(0);assert(tryOnItem()&&!canApply());
    tryOnReady=true;assert(canApply());
    showCurrent();assert(!tryOnItem()&&!canApply());
    modelSearch::query.clear();setGroup(int(Category::All));
    assert(garments.size()<list.size()*3/4);
    printf("PASS grouping %zu wardrobe entries into %zu items\n",list.size(),garments.size());
    const auto multicolor=std::find_if(results.begin(),results.end(),[](size_t i){
        const auto& garment=garments[i];return garment.variants.size()>2&&list[garment.primary].kit.drawable!=0;
    });
    assert(multicolor!=results.end());
    choose(int(multicolor-results.begin()));
    const auto baseItem=tryOnItem()->kit.pair();
    const auto sharedMesh=tryOnItem()->kit.drawable;
    cycleVariant(1);assert(tryOnItem()->kit.pair()!=baseItem&&tryOnItem()->kit.drawable==sharedMesh);
    cycleVariant(-1);assert(tryOnItem()->kit.pair()==baseItem);
    const auto head=morph::luciaHead;
    const auto body=morph::storySkin[0];
    const auto pants=std::find_if(std::begin(stock),std::end(stock),[](const Kit& k){return k.category==Category::Pants;});
    const auto jeans=std::find_if(std::begin(stock),std::end(stock),[](const Kit& k){return k.category==Category::Jeans;});
    morph::Parts wanted,removed;
    assert(merge({head,body,pants->pair()},Entry{*jeans,"","","",Source::NPC},nullptr,wanted,removed));
    assert(morph::has(wanted,head)&&morph::has(wanted,body)&&verified(wanted,wanted,removed));
    assert(!morph::has(wanted,pants->pair())&&morph::has(removed,pants->pair()));
    const auto canonical=jeans->pair()^(1ull<<44);
    assert(!verified({head,body,canonical},wanted,removed));
    assert(verifiedEquip({head,body,canonical},wanted,removed,*jeans));
    assert(!verifiedEquip({head,canonical},wanted,removed,*jeans));
    assert(!verifiedEquip({head,body,canonical,pants->pair()},wanted,removed,*jeans));
    {
        const auto kitOf=[](Category category){
            return std::find_if(std::begin(stock),std::end(stock),[&](const Kit& k){return k.category==category;})->pair();
        };
        const morph::Parts clothes={kitOf(Category::Tops),kitOf(Category::Footwear),kitOf(Category::Underwear),
            kitOf(Category::Jewelry),kitOf(Category::Hats),kitOf(Category::Swimwear),pants->pair()};
        const morph::Parts body={head,morph::storySkin[0],morph::storySkin[1],morph::luciaTone,
            kitOf(Category::Hair),kitOf(Category::Makeup),kitOf(Category::Tattoos),kitOf(Category::Piercings),kitOf(Category::Nails)};
        morph::Parts worn=body,gone;
        worn.insert(worn.end(),clothes.begin(),clothes.end());
        const auto bare=undressed(worn,gone);
        assert(morph::same(gone,clothes)&&morph::same(bare,body));
        // Donor clothes that are only known by their slot are removed too.
        assert(clothingPart(0x44e21c9000000000ull|0x0099F1EFu)&&clothingPart(0x44e21c9000000000ull|0x00233EB5u));
        for(auto part:body)assert(!clothingPart(part));
        // Sections cover every category except All exactly once.
        size_t covered=0;
        for(auto part:{Section::Clothing,Section::Accessories,Section::Beauty})covered+=categoriesOf(part).count;
        assert(covered==size_t(Category::Count)-1);
        setSection(Section::Beauty);
        for(const auto at:results)assert(!wearable(list[garments[at].primary].kit.category));
        setSection(Section::All);
        puts("PASS Remove all clothes keeps the head, skin, body shape, hair, makeup and body art");
    }
    ES_StyleInfo example{};example.kind=ES_KIND_MAKEUP;assert(styleGroup(example)==Category::Makeup);
    example.kind=ES_KIND_BROWS;example.page=9;assert(styleGroup(example)==Category::Lashes);
    leave();
    puts("PASS Outfit Maker category and French search, protected head and body, slot replacement and optional styles");
}
#endif
}

