#pragma once
namespace retail {
struct Category {uint32_t id,slot;};
constexpr Category garments[]={
#include "ShopCatalog.inc"
};
uint32_t category(morph::Pair item){
    const auto id=uint32_t(item);
    const auto entry=std::lower_bound(std::begin(garments),std::end(garments),id,
        [](const Category& row,uint32_t key){return row.id<key;});
    if(entry!=std::end(garments)&&entry->id==id)return entry->slot;
    return morph::lookup(id);
}
}