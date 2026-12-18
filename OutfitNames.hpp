#pragma once

// Called inside outfitMaker once per catalog entry.
struct NameRule {const char* code;const char* title;};
constexpr NameRule nameRules[]={
    {"pantscargo","Cargo Pants"},{"pantstrack","Track Pants"},{"pantsdress","Dress Pants"},
    {"pantschino","Chinos"},{"pantsleather","Leather Pants"},{"pantsjean","Jeans"},
    {"pantssweat","Sweatpants"},{"pantslegging","Leggings"},{"pantsjogger","Joggers"},
    {"jeansskinny","Skinny Jeans"},{"jeansstraight","Straight-Leg Jeans"},
    {"jeansbootcut","Bootcut Jeans"},{"jeansbaggy","Baggy Jeans"},
    {"shortsdenim","Denim Shorts"},{"shortscargo","Cargo Shorts"},{"shortssports","Athletic Shorts"},
    {"skirtpencil","Pencil Skirt"},{"skirtboho","Boho Skirt"},{"skirtmini","Mini Skirt"},
    {"dressblouson","Blouson Dress"},{"shirtdress","Shirt Dress"},{"dressslip","Slip Dress"},
    {"dressbodycon","Bodycon Dress"},{"dresswrap","Wrap Dress"},{"fullbodyromper","Romper"},
    {"fullbodybodysuit","Bodysuit"},{"bodysuitsport","Athletic Bodysuit"},
    {"tanktopcasual","Casual Tank Top"},{"tanktopcrop","Cropped Tank Top"},{"tanktopsport","Athletic Tank Top"},
    {"shirtcasual","Casual Shirt"},{"shirtformal","Dress Shirt"},
    {"tshirtgraphic","Graphic Tee"},{"tshirtcrop","Cropped Tee"},{"tshirtoversize","Oversized Tee"},
    {"tshirt","T-Shirt"},{"hoodiepullover","Pullover Hoodie"},{"hoodiezip","Zip-Up Hoodie"},
    {"sweatshirtcrewneck","Crewneck Sweatshirt"},{"sweatshirt","Sweatshirt"},
    {"jacketbomber","Bomber Jacket"},{"jacketdenim","Denim Jacket"},{"jacketleather","Leather Jacket"},
    {"jacketfur","Fur Jacket"},{"jacket","Jacket"},{"giletbiker","Biker Vest"},{"gilethivis","Hi-Vis Vest"},
    {"hatcapcasual","Baseball Cap"},{"hatbucket","Bucket Hat"},{"hatbeanie","Beanie"},
    {"helmetcycle","Cycling Helmet"},{"helmetmotor","Motorcycle Helmet"},
    {"masksdiving","Diving Mask"},{"wrapbalaclava","Balaclava"},{"bandanaheadband","Bandana Headband"},
    {"shadeswrap","Wraparound Sunglasses"},{"specsrectangle","Rectangular Glasses"},
    {"bootslogger","Logger Boots"},{"bootsankle","Ankle Boots"},{"shoescanvas","Canvas Sneakers"},
    {"shoessport","Athletic Sneakers"},{"sockssports","Athletic Socks"},
    {"swimsuithalter","Halter Swimsuit"},{"swimsuit","Swimsuit"},{"bikini","Bikini"},
    {"brabalcony","Balconette Bra"},{"basetopscrew","Crewneck Base Layer"},{"undiesthong","Thong"},
    {"necklacebead","Beaded Necklace"},{"braceletbangle","Bangle Bracelet"},
    {"piercingsdangle","Dangle Earrings"},{"piercingsdrop","Drop Earrings"},
    {"ringsassort","Ring Set"},{"neckweartie","Tie"},{"gloveschemical","Protective Gloves"},
    {"backpacktank","Tank Backpack"},{"fingernailsnatural","Natural Fingernails"},
    {"toenailsnatural","Natural Toenails"},{"browsangle","Angled Brows"},{"browsflat","Straight Brows"},
    {"lashescat","Cat-Eye Lashes"},{"lashesdoll","Doll Lashes"},{"wigsbob","Bob Wig"},
    {"tanktop","Tank Top"},{"shirt","Shirt"},{"dress","Dress"},{"skirt","Skirt"},
    {"shorts","Shorts"},{"pants","Pants"},{"boots","Boots"},{"shoes","Shoes"},
    {"gloves","Gloves"},{"hatcap","Cap"},{"lipstick","Lipstick"},{"eyeliner","Eyeliner"},
    {"eyeshadow","Eyeshadow"},{"blush","Blush"},{"nails","Nails"}
};
const char* defaultItemName(Category category,uint32_t slot){
    switch(slot){
    case 0xb7174333u:return "T-Shirt";
    case 0x1b3e549cu:return "Shirt";
    case 0x70d4be6au:return "Hoodie";
    case 0x690ffee0u:return "Sweatshirt";
    case 0x777ec6efu:return "Boots";
    case 0xa0e3ab7fu:return "Skirt";
    case 0x7fe84e9eu:return "Watch";
    case 0x284f1925u:return "Necklace";
    case 0xe42fa6f7u:case 0x192e2c0bu:return "Bracelet";
    case 0x7939aa29u:return "Ring";
    case 0xe067789fu:return "Dress";
    case 0xaa762282u:return "Glasses";
    case 0xd45cc3ceu:return "Face Tattoo";
    case 0x980c20e1u:return "Body Tattoo";
    default:break;
    }
    const char* singular[]={"Item","Hat","Helmet","Mask","Glasses","Bandana","Top","Jacket","Jeans","Pants",
        "Shorts","Skirt","Dress","One-Piece Outfit","Swimwear","Underwear","Shoes","Socks","Gloves","Bag",
        "Neckwear","Jewelry","Piercing","Accessory","Hairstyle","Hair Color","Brows","Lashes","Makeup",
        "Nail Style","Tattoo","Grillz","Facial Hair","Body Hair"};
    static_assert(std::size(singular)==size_t(Category::Count));
    return singular[size_t(category)];
}
std::string readableName(const Kit& kit,const std::string& raw){
    const auto normalized=modelSearch::normalized(raw.c_str());
    const auto space=normalized.find(' ');
    const auto prefix=normalized.substr(0,space);
    const NameRule* best=nullptr;
    for(const auto& rule:nameRules){
        const auto length=strlen(rule.code);
        if(prefix.rfind(rule.code,0)==0&&(!best||length>strlen(best->code)))best=&rule;
    }
    const auto suffix=space==normalized.npos?std::string{}:normalized.substr(space+1);
    const bool internalSuffix=!suffix.empty()&&suffix.front()>='0'&&suffix.front()<='9';
    const bool simpleWord=best&&modelSearch::normalized(best->title)==best->code;
    if(best&&(!simpleWord||suffix.empty()||internalSuffix))return best->title;
    if(kit.category==Category::Tattoos){
        if(normalized.rfind("head tattoo",0)==0)return "Head Tattoo";
        if(normalized.rfind("upper tattoo",0)==0)return "Upper Body Tattoo";
        if(normalized.rfind("lower tattoo",0)==0)return "Lower Body Tattoo";
    }
    if(raw.empty()||prefix=="cs"||prefix=="ig"||prefix=="player"||prefix.size()>16)
        return defaultItemName(kit.category,kit.slot);
    // Keep retail display names with their words and colors. Strip fit codes
    // and numeric asset suffixes found at the end of internal catalog names.
    size_t end=raw.size();
    while(end){
        const auto space=raw.rfind(' ',end-1);
        if(space==raw.npos)break;
        const auto word=modelSearch::normalized(raw.substr(space+1,end-space-1).c_str());
        const bool numbered=!word.empty()&&std::all_of(word.begin(),word.end(),[](char c){return c>='0'&&c<='9';});
        if(!numbered&&word!="ws00"&&word!="ws01"&&word!="ws02"&&word!="mw"&&word!="hw"
            &&word!="lw"&&word!="cc"&&word!="ud"&&word!="un"&&word!="c"&&word!="o")break;
        end=space;
    }
    if(end<raw.size()&&prefix.size()>10&&raw.find(' ')==end)
        return defaultItemName(kit.category,kit.slot);
    return end?raw.substr(0,end):defaultItemName(kit.category,kit.slot);
}

