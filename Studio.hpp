#pragma once
int banner=-1;
void loadBanner(){
    auto path=moduleFolder()+L"LuciaMorph.png";
    char utf8[4096];
    if(WideCharToMultiByte(CP_UTF8,0,path.c_str(),-1,utf8,sizeof utf8,nullptr,nullptr))
        banner=createTexture(utf8);
    if(banner>=0)preloadTextures(&banner,1);
    else logLine("Lucia Morph | using text masthead");
}
void render(int tab,int selected,int variant){
    constexpr uint32_t black=0x080808FA,white=0xFFFFFFFF,ash=0xBCBCBCFF,
        line=0xFFFFFF33,ink=0x101010FF,smoke=0x202020FF;
    auto& rows=tabs[tab];
    float aspect=view.available?vh::invoke<float>(ratio):1.77778f;
    if(!(aspect>=1.25f&&aspect<=4.f))aspect=1.77778f;
    float w=std::min(.407f,.59f/aspect),x=.048f,y=.078f,h=w*aspect*.25f;
    float left=x+.014f,right=x+w-.014f,body=y+h;
    int count=int(rows.size()),start=selected/page*page,len=std::min(page,count-start);
    float list=body+.071f,bottom=list+len*.038f+.009f,end=bottom+.140f;
    auto text=[](const char* s,float a,float b,float size,uint32_t col,int align=0,int font=3){
        drawTextFont(s,a,b,size,col,align,font);
    };
    drawRect(x+.003f,y+.005f,w,end-y,0x00000068);
    drawRect(x,y,w,end-y,black);
    if(banner>=0)drawImage(banner,x,y,w,h,1.f);
    else{
        text("Lucia Morph",left,y+.02f,.049f,white,0,2);
        text("dev by syst3m",left,y+.088f,.018f,ash);
    }
    char n[96];
    drawRect(x,body,w,.001f,line);
    text(groups[tab],left,body+.012f,.026f,white,0,2);
    auto layout=keyboard();
    text(layout.azerty?"A / E    •    LB / RB":"Q / E    •    LB / RB",right,body+.018f,.015f,ash,2);
    float section=(w-.028f)/groupCount;
    for(int i=0;i<groupCount;i++)drawRect(left+i*section,body+.052f,section-.002f,.0025f,i==tab?white:line);
    for(int i=0;i<len;i++){
        int j=start+i;
        float top=list+i*.038f;
        bool on=j==selected;
        if(on)drawRect(x+.006f,top,w-.012f,.036f,white);
        sprintf_s(n,"%03d",j+1);
        text(n,left,top+.009f,.014f,on?0x525252FF:0x929292FF);
        const char* title=label(*rows[j]);
        float size=std::min(.019f,(w-.13f)*aspect*1.76f/float(strlen(title)));
        text(title,left+.027f,top+.006f,size,on?ink:white);
        if(on){
            int total=variants(*rows[j]).count;
            if(variant>=0)sprintf_s(n,"‹  %02d / %02d  ›",variant+1,total);
            else strcpy_s(n,"‹  Auto  ›");
            text(n,right,top+.007f,.017f,ink,2);
        }
    }
    drawRect(x,bottom,w,.042f,smoke);
    text(storySkinMode?"T    Peau de Lucia":"T    Peau du PNJ",left,bottom+.010f,.016f,white);
    sprintf_s(n,"%d / %d",selected+1,count);
    text(n,right,bottom+.010f,.016f,ash,2);
    text("← →   Tenue",left,bottom+.054f,.016f,ash);
    text(layout.azerty?"W / X   Rotation":"Z / X   Rotation",x+w*.5f,bottom+.054f,.016f,ash,1);
    text("F4 / B   Fermer",right,bottom+.054f,.016f,ash,2);
    drawRect(left,bottom+.084f,right-left,.001f,line);
    text("Entrée / A    Appliquer",left,bottom+.098f,.018f,white);
    text("R / Y    Restaurer",right,bottom+.098f,.017f,ash,2);
    // Keep the 3D window aligned with the camera projection in Preview.hpp.
    constexpr float px=centerX-.116f,pw=.232f;
    drawRect(px,.151f,pw,.055f,black);
    text("APERÇU   /   3D",px+.012f,.166f,.019f,white,0,2);
    text(view.ready?"PRÊT":view.failed?"INDISPONIBLE":"CHARGEMENT",px+pw-.012f,.169f,.014f,ash,2);
    if(!view.ready){
        drawRect(px,.206f,pw,.434f,0x090909EC);
        text(view.failed?"Appliquer sans aperçu":"Préparation du modèle…",centerX,.413f,.018f,ash,1);
    }
    for(float a:{px,px+pw-.0007f})drawRect(a,.206f,.0007f,.434f,line);
    for(float t:{.206f,.638f})for(float a:{px,px+pw-.016f}){
        drawRect(a,t,.016f,.002f,white);
        drawRect(a==px?a:a+.015f,t<.4f?t:t-.023f,.001f,.025f,white);
    }
    drawRect(px,.640f,pw,.059f,black);
    auto name=label(*rows[selected]);
    text(name,centerX,.655f,std::min(.021f,.58f/float(strlen(name))),white,1,3);
}
