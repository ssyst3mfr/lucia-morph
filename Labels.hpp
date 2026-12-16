#pragma once
// Longest matching descriptor wins. Codes without an unambiguous translation
// get a scene label and a unique index, never a guessed character identity.
struct Caption {const char* token;const char* text;};
constexpr Caption captions[]={
{"corporate","Business suit"},{"touristhigh","Luxury tourist"},{"activewear","Activewear"},{"tennis","Tennis player"},{"cyclist","Cyclist"},{"cuban","Cuban neighborhood"},{"retiree","Retiree"},{"golfer","Golfer"},{"plasticsurgery","Glamour"},{"tourist","Tourist"},{"international","International traveler"},{"snowbird","Winter visitor"},{"beach","Beachgoer"},{"genpop","Resident"},{"artbuyer","Art collector"},{"camper","Camper"},{"cellerica","Cellerica"},{"criminalcity","City outlaw"},{"criminalrural","Rural outlaw"},{"daywear","Daywear"},{"countryclub","Country club"},{"elegant","Elegant style"},{"bohemian","Bohemian"},{"protestors","Protester"},{"fitness","Fitness"},{"rural","Countryside"},{"fishing","Angler"},{"patriots","Patriot"},{"shabby","Worn clothes"},{"hiker","Hiker"},{"hiphop","Hip-hop"},{"hospital","Hospital patient"},{"junkie","Street life"},{"local","Local"},{"motocross","Motocross"},{"motorcycle","Motorcyclist"},{"mountainbiker","Mountain biker"},{"mudpark","Mud park"},{"newager","New age"},{"party","Partygoer"},{"pilot","Pilot"},{"promotergirl","Promoter"},{"hunters","Hunter"},{"hippie","Hippie"},{"rydeme","Rideshare driver"},{"scuba","Scuba diver"},{"shopping","Shopper"},{"speedwaycrowd","Speedway spectator"},{"sportsfan","Sports fan"},{"swampfolk","Swamp resident"},{"touristbeach","Beach tourist"},{"towners","Town resident"},{"trailerpark","Trailer park resident"},{"tweaker","Street life"},{"unstable","Pedestrian"},{"redneck","Country style"},{"vagrant","Drifter"},{"watersports","Water sports"},{"wealthy","High society"},{"yacht","Yachting"},{"yoga","Yoga"},{"boatowner","Boat owner"},{"shopkeeper","Shopkeeper"},{"leisure","Leisure"},{"basketball","Basketball player"},{"raver","Raver"},{"hipster","Hipster"},{"hypebeast","Urban fashion"},{"nightlife","Nightlife"},{"skate","Skater"},{"streetartist","Street artist"},{"streetwear","Streetwear"},{"sugarbaby","Glamour"},{"glam","Glamour"},{"sexy","Evening wear"},
{"prison","Prison staff"},{"prisoner","Inmate"},{"airline","Flight attendant"},{"alderney","Restaurant staff"},{"ammunation","Ammu-Nation clerk"},{"museum","Museum staff"},{"zookeeper","Zookeeper"},{"bankteller","Bank teller"},{"barhipster","Trendy bar staff"},{"barista","Barista"},{"barstaff","Bar staff"},{"bartender","Bartender"},{"burgershot","Burger Shot staff"},{"carrental","Car rental agent"},{"chaceys","Chacey's staff"},{"cleaner","Cleaner"},{"clothing","Clothing store"},{"clubdj","Club DJ"},{"coastguard","Coast Guard"},{"concession","Concession stand"},{"countryclubstaff","Country club staff"},{"deli","Deli staff"},{"djbeach","Beach DJ"},{"djhiphop","Hip-hop DJ"},{"djtechno","Techno DJ"},{"dockworker","Dockworker"},{"driverbus","Bus driver"},{"_emt","Paramedic"},{"equestrian","Riding school staff"},{"factory","Factory worker"},{"farmworker","Farmworker"},{"fastfood","Fast food staff"},{"foodtruck","Food truck staff"},{"waffles","Waffle shop staff"},{"funeral","Funeral home staff"},{"gasstation","Gas station clerk"},{"genmech","Mechanic"},{"gymstaff","Fitness instructor"},{"homeslice","Pizzeria staff"},{"hotelstaff","Hotel staff"},{"frontdesk","Receptionist"},{"housekeeper","Housekeeper"},{"jewelry","Jewelry store"},{"kitchen","Cook"},{"marina","Marina staff"},{"medical","Healthcare worker"},{"migrantworker","Seasonal worker"},{"milkking","Milk King staff"},{"oceanarium","Aquarium staff"},{"officeworker","Office worker"},{"parking","Parking attendant"},{"pawnshop","Pawnbroker"},{"peewees","Peewee's staff"},{"pollodiablo","Pollo Diablo staff"},{"postal","Mail carrier"},{"security","Security guard"},{"restaurant","Server"},{"icecream","Ice cream vendor"},{"sanitation","Sanitation worker"},{"scooter","Scooter rental"},{"electronics","Electronics store"},{"shopkeeperclothing","Clothing store clerk"},{"shopkeeperjewelry","Jeweler"},{"shopkeepercarsales","Car dealer"},{"shopkeepershoe","Shoe store clerk"},{"shopkeeperthrift","Thrift shop clerk"},{"shopliquor","Liquor store clerk"},{"spastaff","Spa staff"},{"speedwaystaff","Speedway staff"},{"tacobomb","Taco Bomb staff"},{"tollbooth","Toll booth attendant"},{"warehouse","Warehouse worker"},{"winery","Winery staff"},{"yachtcaptain","Yacht captain"},{"yachtcrew","Yacht crew"},{"tattooparlour","Tattoo artist"},{"tattoopatron","Tattoo client"},{"cutz","Hair stylist"},{"barber","Barber"},{"salon","Beauty salon"},{"firefighter","Firefighter"},{"psychic","Psychic"},{"wait","Waitress"},{"stripclubdancers","Club dancer"},{"concierge","Concierge"},{"attractions","Theme park staff"},{"carwash","Car wash staff"},{"dancer","Dancer"},{"flightschool","Flight school"},{"starlet","Actress"},
{"dirtycops","Plainclothes officer"},{"parkranger","Park ranger"},{"policeboat","Marine patrol"},{"dispatch","Dispatcher"},{"policebeach","Beach patrol"},{"policebike","Motorcycle officer"},{"policeairport","Airport police"},{"cashcity","Cash City"},{"fap","Local crew"},{"finalchapter","Final Chapter"},{"guardia","Guardia"},{"kingfishers","Kingfishers"},{"koltandassoc","Kolt and Associates"},{"m7mara","Mara"},{"polillanegra","Polilla Negra"},{"san4san","San 4 San"},
{"_bank_","Bank"},{"_date_","Date"},{"_drone_","Drone flight"},{"_chase_","Chase"},{"_party_","Private party"},{"_club","Nightclub"},{"_boat","Boat"},{"_hotel","Hotel"},{"_train_","Train station"},{"_truck_","Truck"},{"_gang_","Gang"},{"_house_","House"},{"_heli_","Helicopter"},{"_tower_","Tower"},{"_raid_","Raid"},{"_taxi","Taxi"},{"_race","Race"},{"_intro_","Introduction"},{"_final_","Finale"},{"_priso","Prison"},{"_ambul","Ambulance"},{"_car_","Car"},{"_mannequin","Store mannequin"},{"_dog_","Dog walk"},{"_search_","Search"},{"_safe_","Safe"},{"_aprt_","Apartment"},{"_drive_","Drive"},{"_meet_","Meeting"},{"_video_","Video shoot"},{"_mud_","Mud"},{"_hack_","Hacking"},{"_escrt_","Escort"},{"_setup_","Setup"},{"_deal_","Deal"}
};
std::map<uint64_t,std::string> labels;
std::string describe(const PedCatalogEntry& row,int tab){
    if(!tab)for(auto& f:favorites)if(!strcmp(row.name,f.key))return f.label;
    const char* defaults[]={"Featured","Pedestrian","Employee","Police officer","Group member","Extra"};
    std::string n=row.name,title=defaults[tab];
    size_t best=0;
    for(auto& c:captions)if(strlen(c.token)>best&&n.find(c.token)!=n.npos){
        best=strlen(c.token);title=c.text;
    }
    if(tab==5&&!best){
        if(n.rfind("ie_",0)==0)title="City encounter";
        if(n.rfind("sws_",0)==0)title="Street scene";
        if(n.rfind("cmp_",0)==0)title="Side activity";
        if(n.rfind("m_",0)==0)title="Story mission";
        if(n.rfind("ag_",0)==0)title="Minigame";
        if(n.rfind("ci_",0)==0)title="Local event";
    }
    if(tab==1){
        if(n.find("_swim_")!=n.npos)title+=" • Swimwear";
        else if(n.find("_nightlife_")!=n.npos)title+=" • Night";
        else if(n.find("_casual_")!=n.npos)title+=" • Casual";
        if(n.find("_xxl_")!=n.npos)title+=" XL";
    }
    return title;
}
void makeLabels(){
    for(int t=0;t<groupCount;t++){
        std::map<std::string,int> counts,used;
        for(auto row:tabs[t])counts[describe(*row,t)]++;
        for(auto row:tabs[t]){
            auto s=describe(*row,t);
            if(counts[s]>1){char suffix[16];sprintf_s(suffix," %02d",++used[s]);s+=suffix;}
            labels[row->model_hash64]=s;
        }
    }
}
const char* label(const PedCatalogEntry& row){return labels.at(row.model_hash64).c_str();}
