#pragma once
// Longest matching descriptor wins. Codes without an unambiguous translation
// get a scene label and a unique index, never a guessed character identity.
struct Caption {const char* token;const char* text;};
constexpr Caption captions[]={
{"corporate","Cadre en tailleur"},{"touristhigh","Vacances de luxe"},{"activewear","Sport en ville"},{"tennis","Joueuse de tennis"},{"cyclist","Cycliste"},{"cuban","Quartier cubain"},{"retiree","Retraitée"},{"golfer","Golfeuse"},{"plasticsurgery","Style glamour"},{"tourist","Touriste"},{"international","Voyageuse"},{"snowbird","Vacances d’hiver"},{"beach","Plage"},{"genpop","Habitante"},{"artbuyer","Collectionneuse d’art"},{"camper","Camping"},{"cellerica","Cellérica"},{"criminalcity","Milieu urbain"},{"criminalrural","Hors-la-loi rurale"},{"daywear","Tenue de jour"},{"countryclub","Country club"},{"elegant","Tenue chic"},{"bohemian","Style bohème"},{"protestors","Manifestante"},{"fitness","Fitness"},{"rural","Campagne"},{"fishing","Pêcheuse"},{"patriots","Patriote"},{"shabby","Tenue usée"},{"hiker","Randonneuse"},{"hiphop","Hip-hop"},{"hospital","Patiente"},{"junkie","Vie de rue"},{"local","Résidente"},{"motocross","Motocross"},{"motorcycle","Motarde"},{"mountainbiker","Vététiste"},{"mudpark","Circuit tout-terrain"},{"newager","Style zen"},{"party","Soirée"},{"pilot","Pilote"},{"promotergirl","Hôtesse événementielle"},{"hunters","Chasseuse"},{"hippie","Style hippie"},{"rydeme","Chauffeuse privée"},{"scuba","Plongeuse"},{"shopping","Shopping"},{"speedwaycrowd","Tribunes du circuit"},{"sportsfan","Supportrice"},{"swampfolk","Habitante des marais"},{"touristbeach","Vacances à la plage"},{"towners","Citadine"},{"trailerpark","Résidente du camping"},{"tweaker","Vie de rue"},{"unstable","Passante"},{"redneck","Style country"},{"vagrant","Sans-abri"},{"watersports","Sports nautiques"},{"wealthy","Haute société"},{"yacht","Yachting"},{"yoga","Yoga"},{"boatowner","Plaisancière"},{"shopkeeper","Commerçante"},{"leisure","Loisirs"},{"basketball","Basketteuse"},{"raver","Soirée électro"},{"hipster","Style alternatif"},{"hypebeast","Mode urbaine"},{"nightlife","Sortie en ville"},{"skate","Skateuse"},{"streetartist","Artiste de rue"},{"streetwear","Mode de rue"},{"sugarbaby","Style glamour"},{"glam","Glamour"},{"sexy","Tenue de soirée"},
{"prison","Administration pénitentiaire"},{"prisoner","Détenue"},{"airline","Hôtesse de l’air"},{"alderney","Service en salle"},{"ammunation","Vendeuse Ammu-Nation"},{"museum","Employée de musée"},{"zookeeper","Soigneuse au zoo"},{"bankteller","Guichetière"},{"barhipster","Bar branché"},{"barista","Barista"},{"barstaff","Service au bar"},{"bartender","Barmaid"},{"burgershot","Burger Shot"},{"carrental","Location de voitures"},{"chaceys","Service chez Chacey’s"},{"cleaner","Agente d’entretien"},{"clothing","Prêt-à-porter"},{"clubdj","DJ de club"},{"coastguard","Garde-côte"},{"concession","Kiosque"},{"countryclubstaff","Personnel du club"},{"deli","Épicerie fine"},{"djbeach","DJ de plage"},{"djhiphop","DJ hip-hop"},{"djtechno","DJ techno"},{"dockworker","Dockeuse"},{"driverbus","Conductrice de bus"},{"_emt","Ambulancière"},{"equestrian","Centre équestre"},{"factory","Ouvrière"},{"farmworker","Ouvrière agricole"},{"fastfood","Restauration rapide"},{"foodtruck","Cuisine ambulante"},{"waffles","Gaufrier"},{"funeral","Pompes funèbres"},{"gasstation","Station-service"},{"genmech","Mécanicienne"},{"gymstaff","Coach sportive"},{"homeslice","Pizzeria"},{"hotelstaff","Employée d’hôtel"},{"frontdesk","Réceptionniste"},{"housekeeper","Femme de chambre"},{"jewelry","Bijouterie"},{"kitchen","Cuisinière"},{"marina","Personnel du port"},{"medical","Soignante"},{"migrantworker","Travailleuse saisonnière"},{"milkking","Milk King"},{"oceanarium","Aquarium"},{"officeworker","Employée de bureau"},{"parking","Parking"},{"pawnshop","Prêteuse sur gages"},{"peewees","Service chez Peewee’s"},{"pollodiablo","Pollo Diablo"},{"postal","Factrice"},{"security","Agente de sécurité"},{"restaurant","Serveuse"},{"icecream","Marchande de glaces"},{"sanitation","Propreté urbaine"},{"scooter","Location de scooters"},{"electronics","Électronique"},{"shopkeeperclothing","Vendeuse de vêtements"},{"shopkeeperjewelry","Bijoutière"},{"shopkeepercarsales","Concessionnaire"},{"shopkeepershoe","Vendeuse de chaussures"},{"shopkeeperthrift","Friperie"},{"shopliquor","Caviste"},{"spastaff","Esthéticienne"},{"speedwaystaff","Personnel du circuit"},{"tacobomb","Taco Bomb"},{"tollbooth","Péage"},{"warehouse","Entrepôt"},{"winery","Domaine viticole"},{"yachtcaptain","Capitaine de yacht"},{"yachtcrew","Équipage de yacht"},{"tattooparlour","Tatoueuse"},{"tattoopatron","Cliente du salon"},{"cutz","Coiffeuse"},{"barber","Coiffeuse"},{"salon","Salon de beauté"},{"firefighter","Pompière"},{"psychic","Voyante"},{"wait","Serveuse"},{"stripclubdancers","Danseuse de club"},{"concierge","Concierge"},{"attractions","Parc de loisirs"},{"carwash","Lavage auto"},{"dancer","Danseuse"},{"flightschool","École de pilotage"},{"starlet","Actrice"},
{"dirtycops","Police en civil"},{"parkranger","Garde forestière"},{"policeboat","Brigade nautique"},{"dispatch","Opératrice radio"},{"policebeach","Patrouille de plage"},{"policebike","Brigade à moto"},{"policeairport","Police de l’aéroport"},{"cashcity","Cash City"},{"fap","Collectif local"},{"finalchapter","Final Chapter"},{"guardia","Guardia"},{"kingfishers","Kingfishers"},{"koltandassoc","Kolt et associés"},{"m7mara","Mara"},{"polillanegra","Polilla Negra"},{"san4san","San 4 San"},
{"_bank_","Banque"},{"_date_","Rendez-vous"},{"_drone_","Survol en drone"},{"_chase_","Poursuite"},{"_party_","Fête privée"},{"_club","Boîte de nuit"},{"_boat","Bateau"},{"_hotel","Hôtel"},{"_train_","Gare"},{"_truck_","Camion"},{"_gang_","Bande locale"},{"_house_","Maison"},{"_heli_","Hélicoptère"},{"_tower_","Tour"},{"_raid_","Intervention"},{"_taxi","Taxi"},{"_race","Course"},{"_intro_","Introduction"},{"_final_","Finale"},{"_priso","Prison"},{"_ambul","Ambulance"},{"_car_","Voiture"},{"_mannequin","Mannequin de vitrine"},{"_dog_","Promenade"},{"_search_","Recherche"},{"_safe_","Coffre"},{"_aprt_","Appartement"},{"_drive_","Trajet"},{"_meet_","Rencontre"},{"_video_","Tournage"},{"_mud_","Boue"},{"_hack_","Piratage"},{"_escrt_","Escorte"},{"_setup_","Préparatifs"},{"_deal_","Transaction"}
};
std::map<uint64_t,std::string> labels;
std::string describe(const PedCatalogEntry& row,int tab){
    if(!tab)for(auto& f:favorites)if(!strcmp(row.name,f.key))return f.label;
    const char* defaults[]={"Sélection","Passante","Employée","Policière","Membre du groupe","Figurante"};
    std::string n=row.name,title=defaults[tab];
    size_t best=0;
    for(auto& c:captions)if(strlen(c.token)>best&&n.find(c.token)!=n.npos){
        best=strlen(c.token);title=c.text;
    }
    if(tab==5&&!best){
        if(n.rfind("ie_",0)==0)title="Rencontre en ville";
        if(n.rfind("sws_",0)==0)title="Scène de rue";
        if(n.rfind("cmp_",0)==0)title="Activité annexe";
        if(n.rfind("m_",0)==0)title="Mission principale";
        if(n.rfind("ag_",0)==0)title="Mini-jeu";
        if(n.rfind("ci_",0)==0)title="Événement local";
    }
    if(tab==1){
        if(n.find("_swim_")!=n.npos)title+=" • Maillot";
        else if(n.find("_nightlife_")!=n.npos)title+=" • Nuit";
        else if(n.find("_casual_")!=n.npos)title+=" • Détente";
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
