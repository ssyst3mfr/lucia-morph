#pragma once
// Lucia Morph interface. The menu fills the left half of the window, the live
// mannequin stands in the right half. Every hit area below is also drawn, so
// what is clickable is always what is visible.
namespace studio {
constexpr float width=1440.f,height=880.f,split=width*.5f;

// Palette, 0xRRGGBBAA.
constexpr unsigned ink=0x0E1014FFu, panel=0x161920FFu, raised=0x1F232CFFu, hoverFill=0x2A2F3BFFu,
    border=0x2A2F3AFFu, white=0xF2F3F5FFu, muted=0x9AA1AEFFu, faint=0x666D7BFFu,
    accent=0xFF5C8AFFu, accentHover=0xFF7EA3FFu, accentInk=0x2A0812FFu,
    accentSoft=0x3F2533FFu, accentEdge=0x8A3A55FFu, gold=0xF6C66BFFu;

struct Rect { float x,y,w,h; };
constexpr float left=36.f,right=684.f,inner=right-left;

// Shared frame.
constexpr Rect closeButton{644,28,40,40}, makerButton{488,28,148,40};
constexpr Rect searchField{left,136,inner,40}, clearSearch{646,142,32,28};
constexpr Rect copySpot{596,840,88,24};
constexpr Rect stage{split,0,split,height};
Rect tabRect(int i){const float w=(inner-6.f*6.f)/7.f;return {left+i*(w+6.f),88,w,34};}

// Models screen.
constexpr Rect models{left,192,316,440}, details{368,192,316,440};
Rect modelRow(int i){return {left+8,234.f+38.f*i,300,36};}
constexpr Rect pageBack{left+8,594,34,30}, pageNext{left+266,594,34,30};
constexpr Rect favoriteButton{632,202,40,34};
constexpr Rect outfitBack{384,262,40,40}, outfitNext{628,262,40,40};
constexpr Rect sourceLucia{560,326,54,28}, sourceNpc{614,326,54,28};
Rect skinRow(int i){return {384,366.f+34.f*i,284,32};}
constexpr Rect automatic{384,542,140,30}, presetBack{532,542,30,30}, presetNext{638,542,30,30};
constexpr Rect skinReset{384,584,88,36}, skinCancel{480,584,88,36}, skinSave{576,584,92,36};
constexpr Rect rotateLeft{48,658,40,40}, rotateRight{94,658,40,40};
constexpr Rect fullFrame{146,658,86,40}, portraitFrame{238,658,86,40};
constexpr Rect zoomBar{340,658,222,40}, resetFrame{572,658,100,40};
constexpr Rect restoreButton{left,724,196,52}, applyButton{244,724,440,52}, supportButton{244,832,240,32};

// Outfit Maker screen.
Rect sectionRect(int i){const float w=(inner-18.f)/4.f;return {left+i*(w+6.f),88,w,34};}
constexpr Rect makerCategories{left,192,196,440}, makerItems{244,192,440,440};
Rect makerGroupRow(int i){return {left+6,232.f+30.f*i,184,28};}
Rect makerItemRow(int i){return {252,234.f+36.f*i,424,34};}
constexpr Rect makerItemsPrev{252,598,34,28}, makerItemsNext{642,598,34,28};
constexpr Rect makerSelection{left,644,inner,92};
constexpr Rect makerColorPrev{598,700,38,28}, makerColorNext{642,700,38,28};
constexpr int swatchCount=18;
Rect swatch(int i){return {52.f+29.f*i,702,24,24};}
constexpr Rect makerStrip{left,748,180,48}, makerUndo{224,748,96,48}, makerCurrent{328,748,148,48},
    makerApply{484,748,200,48};
constexpr Rect makerBack=makerButton;

std::atomic<bool> held{},pressed{},back{};
HWND game{};
RECT originalClip{};
POINT originalPos{};
bool clipped=false;
float mx=-9999,my=-9999;
int drag=-1;
constexpr int panDrag=5,zoomDrag=6;
bool hit=false,down=false;
float lastX=0,lastY=0;

void end(){
    if(game&&GetForegroundWindow()==game){
        SetCursorPos(originalPos.x,originalPos.y);
        if(clipped)ClipCursor(&originalClip);
    }
    clipped=false;game=nullptr;drag=-1;held=false;pressed=false;back=false;
    mx=my=-9999;down=hit=false;modelSearch::dismiss();
}
bool poll(){
    HWND fg=GetForegroundWindow();DWORD pid=0;
    GetWindowThreadProcessId(fg,&pid);
    if(!fg||pid!=GetCurrentProcessId()||(game&&fg!=game)||IsIconic(fg))return false;
    RECT rc{};POINT origin{};
    if(!GetClientRect(fg,&rc)||!ClientToScreen(fg,&origin)||rc.right<300||rc.bottom<240)return false;
    const bool first=!game;
    if(first){
        game=fg;GetCursorPos(&originalPos);
        clipped=GetClipCursor(&originalClip)&&
          ((originalClip.right-originalClip.left)<GetSystemMetrics(SM_CXVIRTUALSCREEN)||
           (originalClip.bottom-originalClip.top)<GetSystemMetrics(SM_CYVIRTUALSCREEN));
        logLine("Lucia Morph | full-screen split view");
    }
    RECT limit{};
    if(GetClipCursor(&limit)&&((limit.right-limit.left)<rc.right-2||(limit.bottom-limit.top)<rc.bottom-2))
        ClipCursor(nullptr);
    if(first)SetCursorPos(origin.x+rc.right/4,origin.y+rc.bottom/2);
    POINT p{};
    if(!GetCursorPos(&p))return false;
    mx=float(p.x-origin.x)*width/rc.right;
    my=float(p.y-origin.y)*height/rc.bottom;
    hit=pressed.exchange(false)&&!first;
    down=held.load();
    if(!down||hit)drag=-1;
    return true;
}

// ---- Drawing primitives ----------------------------------------------------
float x(float a){return a/width;}
float y(float b){return b/height;}
bool inside(Rect r){return mx>=r.x&&mx<r.x+r.w&&my>=r.y&&my<r.y+r.h;}
void box(Rect r,unsigned color){
    if(r.w>0&&r.h>0)drawRect(x(r.x),y(r.y),x(r.w),y(r.h),color);
}
// A rounded rectangle with four points per corner.
void rounded(Rect r,unsigned color,float radius=8.f){
    if(r.w<=0||r.h<=0)return;
    radius=std::min(radius,std::min(r.w,r.h)*.5f);
    // Clockwise on screen: top left, top right, bottom right, bottom left.
    const float cx[4]={r.x+radius,r.x+r.w-radius,r.x+r.w-radius,r.x+radius};
    const float cy[4]={r.y+radius,r.y+radius,r.y+r.h-radius,r.y+r.h-radius};
    constexpr float cosine[]={1.f,.866025f,.5f,0.f,-.5f,-.866025f,-1.f,-.866025f,-.5f,0.f,.5f,.866025f};
    float points[32];int n=0;
    for(int corner=0;corner<4;++corner)for(int i=0;i<4;++i){
        // Corner k spans 180+90k to 270+90k degrees, in 30 degree steps.
        const int step=(6+3*corner+i)%12;
        points[n++]=x(cx[corner]+radius*cosine[step]);
        points[n++]=y(cy[corner]+radius*cosine[(step+9)%12]);
    }
    drawPoly(points,16,color);
}
void outline(Rect r,unsigned edge,unsigned fill,float radius=8.f){
    rounded(r,edge,radius);
    rounded({r.x+1,r.y+1,r.w-2,r.h-2},fill,std::max(0.f,radius-1));
}
void circle(float cx,float cy,float radius,unsigned color){
    float points[32];
    for(int i=0;i<16;++i){
        const float a=i*.39269908f;
        points[2*i]=x(cx+radius*std::cos(a));points[2*i+1]=y(cy+radius*std::sin(a));
    }
    drawPoly(points,16,color);
}
void txt(const char* label,float a,float b,float size,unsigned color=white,int align=0,int font=0){
    drawTextFont(label,x(a),y(b),size/height,color,align,font);
}
// Vertically centred text inside a rectangle.
void centered(Rect r,const char* label,float size,unsigned color,int font=3){
    txt(label,r.x+r.w*.5f,r.y+(r.h-size)*.5f-1.f,size,color,1,font);
}
std::string fitLabel(const std::string& value,size_t max){
    if(value.size()<=max)return value;
    while(max&&(static_cast<unsigned char>(value[max])&0xc0)==0x80)--max;
    return value.substr(0,max)+"…";
}

enum class Style { Plain, Primary, Ghost, Selected };
void button(Rect r,const char* label,Style style=Style::Plain,bool enabled=true,float size=15.f){
    const bool over=enabled&&inside(r);
    unsigned fill=over?hoverFill:raised,ink2=enabled?white:faint;
    switch(style){
    case Style::Primary:
        fill=!enabled?raised:over?accentHover:accent;ink2=enabled?accentInk:faint;break;
    case Style::Ghost:
        fill=over?raised:panel;ink2=enabled?(over?white:muted):faint;break;
    case Style::Selected:
        outline(r,accentEdge,accentSoft,8);centered(r,label,size,white);return;
    default:break;
    }
    if(style==Style::Ghost)outline(r,border,fill,8);else rounded(r,fill,8);
    centered(r,label,size,ink2);
}
void card(Rect r){outline(r,border,panel,12);}
// A centred slider fills from the middle, so 0 reads as "unchanged".
void slider(float x0,float y0,float span,float fraction,bool on,bool centred=false){
    fraction=std::clamp(fraction,0.f,1.f);
    rounded({x0,y0,span,4},border,2);
    const float from=centred?std::min(.5f,fraction):0.f,to=centred?std::max(.5f,fraction):fraction;
    if(centred)box({x0+span*.5f-1,y0-3,2,10},faint);
    if(span*(to-from)>=2)rounded({x0+span*from,y0,span*(to-from),4},on?accentHover:accent,2);
    circle(x0+span*fraction,y0+2,on?7.5f:6.5f,white);
}
void toggle(float x0,float y0,bool on){
    rounded({x0,y0,34,18},on?accent:border,9);
    circle(on?x0+25:x0+9,y0+9,6.5f,white);
}
void chevron(Rect r,bool next,bool enabled=true){button(r,next?"›":"‹",Style::Plain,enabled,20.f);}

void searchBox(const char* placeholder,size_t max){
    const bool focused=modelSearch::focused;
    outline(searchField,focused?accent:border,focused?raised:panel,10);
    // Magnifier.
    circle(left+21,156,6.5f,focused?accent:muted);circle(left+21,156,4.8f,focused?raised:panel);
    const float handle[]={x(left+25),y(160),x(left+27),y(158),x(left+32),y(163),x(left+30),y(165)};
    drawPoly(handle,4,focused?accent:muted);
    const auto words=modelSearch::display();
    const auto shown=fitLabel(words,max);
    txt(words.empty()?placeholder:shown.c_str(),left+42,146,16,words.empty()?faint:white);
    if(!words.empty()){
        if(inside(clearSearch))rounded(clearSearch,hoverFill,6);
        centered(clearSearch,"×",20,muted,0);
    }else txt("Ctrl+F",right-14,147,13,faint,2);
}
void head(const char* title,const char* subtitle){
    // The overlay sits over the HUD, so the opaque left half also masks the minimap.
    box({0,0,split,height},ink);
    box({split-1,0,1,height},border);
    rounded({left,30,6,34},accent,3);
    txt(title,left+18,24,32,white,0,2);
    txt(subtitle,left+19,60,13,muted);
    button(closeButton,"×",Style::Ghost,true,20);
}
void drawCopySpot(){
    const bool copied=GetTickCount64()<previewLocation::copiedUntil;
    if(inside(copySpot))rounded(copySpot,raised,6);
    centered(copySpot,copied?"Copied ✓":"Copy coords",12,copied?accent:faint,0);
}
void drawMenuCursor(){
    CURSORINFO ci{sizeof(ci)};
    if(mx>=0&&mx<width&&my>=0&&my<height&&(!GetCursorInfo(&ci)||!(ci.flags&CURSOR_SHOWING))){
        float arrow[]={x(mx),y(my),x(mx+4),y(my+18),x(mx+8),y(my+11),x(mx+15),y(my+10)};
        drawPoly(arrow,4,white);
    }
}
void stagePill(const char* message){
    if(!*message)return;
    const float w=std::max(150.f,8.2f*float(strlen(message))+40.f);
    const Rect r{width*.75f-w*.5f,height-64,w,34};
    rounded(r,0x0E1014C8u,17);
    centered(r,message,14,muted,0);
}
void stageCover(const char* message){
    box(stage,panel);
    txt(message,width*.75f,height*.5f-12,20,muted,1,3);
}

// ---- Input helpers ---------------------------------------------------------
int value(float at){
    const auto r=skinRow(0);
    return std::clamp(int(std::lround((at-r.x)*200/r.w))-100,-100,100);
}
void setZoom(){
    const float fraction=std::clamp((mx-zoomBar.x-12)/(zoomBar.w-24),0.f,1.f);
    nativeStage::zoom=1.f+2.f*fraction;
}
void edit(int i){
    if(!tint::panel)tint::input('C');
    tint::cursor=i;
}
bool accept(){
    if(tint::panel)tint::input(VK_RETURN);
    return !tint::panel;
}
bool pan(){
    if(drag!=panDrag||!down)return false;
    nativeStage::panX=std::clamp(nativeStage::panX+2.f*x(mx-lastX),-.55f,.55f);
    nativeStage::panY=std::clamp(nativeStage::panY+2.f*y(my-lastY),-1.f,1.f);
    lastX=mx;lastY=my;
    return true;
}
bool searchClick(){
    if(!inside(searchField))return false;
    modelSearch::focused=true;
    if(inside(clearSearch))modelSearch::clear();
    return true;
}

// ---- Outfit Maker ----------------------------------------------------------
// The first visible swatch keeps the selected variant in view.
size_t swatchStart(size_t count,size_t current){
    if(count<=size_t(swatchCount))return 0;
    const size_t half=swatchCount/2;
    return std::min(current>half?current-half:0,count-swatchCount);
}
unsigned colorOf(const char* name){
    struct Shade{const char* name;unsigned rgba;};
    constexpr Shade shades[]={{"black",0x1C1C1FFFu},{"white",0xF2F2EFFFu},{"blue",0x3270D8FFu},
        {"grey",0x8B9099FFu},{"gray",0x8B9099FFu},{"red",0xD33B3BFFu},{"pink",0xF08BB4FFu},
        {"brown",0x7A4E2DFFu},{"khaki",0xA89C6BFFu},{"yellow",0xF2CF3AFFu},{"green",0x3F9A55FFu},
        {"orange",0xEE8A2EFFu},{"navy",0x22305AFFu},{"olive",0x6B6E33FFu},{"cream",0xEFE6CFFFu},
        {"purple",0x7A4BC2FFu},{"gold",0xD4AF37FFu},{"silver",0xC0C4CAFFu},{"beige",0xD9C7A3FFu},
        {"tan",0xC29A6BFFu},{"teal",0x2A9D8FFFu}};
    for(const auto& shade:shades)if(!strcmp(shade.name,name))return shade.rgba;
    return 0;
}
std::string titleCase(const char* word){
    std::string text=word;
    if(!text.empty())text[0]=char(toupper(static_cast<unsigned char>(text[0])));
    return text;
}
bool makerInput(DWORD& key){
    using namespace outfitMaker;
    if(!outfitMaker::open)return false;
    if(key||working)return true;
    if(pan())return true;
    if(!hit)return true;
    if(inside(stage)&&view.ready){drag=panDrag;lastX=mx;lastY=my;return true;}
    if(inside(closeButton)){key=VK_F4;return true;}
    if(inside(makerBack)){key=backAction;return true;}
    if(searchClick())return true;
    modelSearch::dismiss();
    for(int i=0;i<int(Section::Count);++i)if(inside(sectionRect(i))){setSection(Section(i));return true;}
    const auto cats=categoriesOf(section);
    const int rows=section==Section::All?int(Section::Count):int(cats.count)+1;
    for(int i=0;i<rows;++i)if(inside(makerGroupRow(i))){
        if(!i)setSection(section);
        else if(section==Section::All)setSection(Section(i));
        else setGroup(int(cats.items[i-1]));
        return true;
    }
    if(inside(makerItemsPrev)||inside(makerItemsNext)){
        if(!results.empty()){
            const int pages=(int(results.size())-1)/pageSize+1;
            const int page=(selected/pageSize+(inside(makerItemsPrev)?pages-1:1))%pages;
            selected=page*pageSize;
        }
        return true;
    }
    for(int i=0;i<pageSize;++i)if(inside(makerItemRow(i))){
        choose(selected/pageSize*pageSize+i);
        return true;
    }
    if(const auto garment=tryOnGarment();garment&&garment->variants.size()>1){
        if(inside(makerColorPrev)||inside(makerColorNext)){cycleVariant(inside(makerColorPrev)?-1:1);return true;}
        const auto start=swatchStart(garment->variants.size(),variantIndex);
        for(int i=0;i<swatchCount&&start+i<garment->variants.size();++i)
            if(inside(swatch(i))){setVariant(start+i);return true;}
    }
    if(inside(makerStrip)){queue(Job::Strip);return true;}
    if(inside(makerUndo)){if(canUndo())queue(Job::Undo);return true;}
    if(inside(makerCurrent)){showCurrent();status.clear();return true;}
    if(inside(makerApply)&&canApply())key=VK_RETURN;
    return true;
}
void renderOutfit(){
    using namespace outfitMaker;
    head("OUTFIT MAKER","Try items on the mannequin, then apply them to Lucia");
    button(makerBack,"‹  Models",Style::Ghost);
    for(int i=0;i<int(Section::Count);++i){
        const auto r=sectionRect(i);
        const bool on=section==Section(i);
        button(r,sectionNames[i],on?Style::Selected:Style::Plain,true,15);
    }
    searchBox("Search items, colors or NPCs (English or French)",58);

    char buf[128];
    card(makerCategories);
    txt("Categories",left+16,204,15,muted,0,3);
    const auto cats=categoriesOf(section);
    const int rows=section==Section::All?int(Section::Count):int(cats.count)+1;
    for(int i=0;i<rows;++i){
        const auto r=makerGroupRow(i);
        const bool overview=section==Section::All&&i;
        const auto current=i&&!overview?cats.items[i-1]:Category::All;
        const bool on=!overview&&group==current;
        if(on)rounded(r,accentSoft,6);else if(inside(r))rounded(r,raised,6);
        if(on)rounded({r.x,r.y+7,3,r.h-14},accent,1.5f);
        const char* name=overview?sectionNames[i]:i?groupName(current):section==Section::All?"All items":"All in this section";
        txt(name,r.x+12,r.y+6,14,on?white:muted,0,on?3:0);
        sprintf_s(buf,"%zu",overview?sectionCount(Section(i)):i?counts[size_t(current)]:sectionCount(section));
        txt(buf,r.x+r.w-10,r.y+7,12,faint,2);
    }

    card(makerItems);
    const char* heading=group==Category::All?(section==Section::All?"All items":sectionNames[size_t(section)]):groupName(group);
    txt(heading,260,202,19,white,0,2);
    sprintf_s(buf,"%zu items",results.size());
    txt(buf,668,206,13,faint,2);
    const auto picked=tryOnGarment();
    for(int i=0;i<pageSize&&selected/pageSize*pageSize+i<int(results.size());++i){
        const auto at=selected/pageSize*pageSize+i;
        const auto& garment=garments[results[at]];
        const auto& item=list[garment.primary];
        const auto r=makerItemRow(i);
        const bool on=picked==&garment;
        if(on)outline(r,accentEdge,accentSoft,7);else if(inside(r))rounded(r,raised,7);
        const auto title=fitLabel(garment.title,40);
        txt(title.c_str(),r.x+12,r.y+3,15,white,0,3);
        const auto detail=fitLabel(item.detail,44);
        txt(detail.c_str(),r.x+12,r.y+20,11,faint);
        if(garment.variants.size()>1){
            // A short row of the first colours tells at a glance that variants exist.
            int shown=0;
            for(size_t v=0;v<garment.variants.size()&&shown<4;++v){
                const auto tone=colorOf(list[garment.variants[v]].kit.color);
                if(!tone)continue;
                circle(r.x+r.w-86+13.f*shown,r.y+17,6,border);
                circle(r.x+r.w-86+13.f*shown,r.y+17,4.8f,tone);++shown;
            }
            sprintf_s(buf,"%zu",garment.variants.size());
            txt(buf,r.x+r.w-12,r.y+10,12,muted,2);
            if(!shown)txt("variants",r.x+r.w-30,r.y+10,12,faint,2);
        }
    }
    if(results.empty())txt("No matching items",464,400,17,muted,1,3);
    if(!results.empty()){
        chevron(makerItemsPrev,false);chevron(makerItemsNext,true);
        sprintf_s(buf,"Page %d of %d",selected/pageSize+1,(int(results.size())+pageSize-1)/pageSize);
        txt(buf,464,604,13,muted,1);
    }

    card(makerSelection);
    const auto item=tryOnItem();
    if(item&&picked){
        const auto name=fitLabel(picked->title,44);
        txt(name.c_str(),left+16,654,18,white,0,2);
        const auto detail=fitLabel(item->detail,60);
        txt(detail.c_str(),left+16,678,12,faint);
        const auto count=picked->variants.size();
        if(count>1){
            const auto start=swatchStart(count,variantIndex);
            for(int i=0;i<swatchCount&&start+i<count;++i){
                const auto at=start+i;
                const auto r=swatch(i);
                const auto tone=colorOf(list[picked->variants[at]].kit.color);
                const bool on=at==variantIndex;
                if(on)rounded({r.x-3,r.y-3,r.w+6,r.h+6},accent,9);
                else if(inside(r))rounded({r.x-2,r.y-2,r.w+4,r.h+4},muted,8);
                rounded(r,0x484C55FFu,7);
                rounded({r.x+1,r.y+1,r.w-2,r.h-2},tone?tone:raised,6);
                if(!tone){sprintf_s(buf,"%zu",at+1);centered(r,buf,11,on?white:muted,0);}
            }
            chevron(makerColorPrev,false);chevron(makerColorNext,true);
            const char* color=item->kit.color;
            if(*color)sprintf_s(buf,"%s  ·  %zu / %zu",titleCase(color).c_str(),variantIndex+1,count);
            else sprintf_s(buf,"Variant %zu / %zu",variantIndex+1,count);
            txt(buf,right-16,658,14,white,2,3);
        }else txt("Single variant",right-16,658,13,faint,2);
    }else{
        txt("Nothing selected",left+16,656,17,white,0,2);
        txt("Click an item to try it on the mannequin. Lucia only changes when you press Apply.",left+16,682,13,muted);
        txt("Remove all clothes starts from a bare body: head, skin, hair, makeup and body shape stay.",left+16,704,13,faint);
    }

    button(makerStrip,"Remove all clothes",Style::Ghost,!working,15);
    button(makerUndo,"Undo",Style::Ghost,canUndo(),15);
    button(makerCurrent,"Current look",item?Style::Plain:Style::Selected,!working,15);
    if(working)button(makerApply,"Applying…",Style::Primary,false,17);
    else button(makerApply,"Apply to Lucia",Style::Primary,canApply(),17);

    const auto text=fitLabel(status,90);
    if(!text.empty())txt(text.c_str(),left,808,14,accent);
    else if(item)txt(tryOnReady?"Previewing on the mannequin":"Loading the item…",left,808,14,muted);
    txt("↑ ↓  Items     ← →  Colors     Enter  Apply     Backspace  Models",left,842,13,faint);
    if(!view.ready)
        stageCover(view.failed||!nativeStage::active||!view.available?"Preview unavailable":"Loading the worn outfit…");
    else stagePill("Drag to move   ·   Z / X to turn");
    drawCopySpot();
    drawMenuCursor();
}

// ---- Models screen ---------------------------------------------------------
void interact(int& tab,int& sel,int& variant,DWORD& key){
    if(back.exchange(false)){key=VK_ESCAPE;return;}
    if(!key&&hit&&inside(copySpot)){key=previewLocation::copyAction;return;}
    if(makerInput(key))return;
    if(key)return;
    if(drag>=0&&drag<panDrag&&!tint::panel)drag=-1;
    if(drag>=0&&down){
        if(drag<panDrag){edit(drag);tint::draft.v[drag]=value(mx);tint::preset=-1;}
        else if(drag==panDrag)pan();
        else setZoom();
        lastX=mx;lastY=my;
        return;
    }
    if(!hit)return;
    if(inside(closeButton)){key=VK_F4;return;}
    if(inside(makerButton)){key=outfitMaker::openAction;return;}
    if(searchClick())return;
    modelSearch::dismiss();
    for(int i=0;i<groupCount;i++)if(inside(tabRect(i))){
        if(tab!=i){modelSearch::leaveTab();tab=i;sel=0;variant=0;}
        return;
    }
    const auto& rows=tabs[tab];
    if(!rows.empty()){
        if(inside(favoriteButton)){key='F';return;}
        for(int i=0;i<page;i++)if(inside(modelRow(i))){
            const int j=sel/page*page+i;
            if(j!=sel&&j<int(rows.size())){sel=j;variant=0;}
            return;
        }
        if(inside(pageBack)||inside(pageNext)){
            const int pages=(int(rows.size())+page-1)/page;
            sel=((sel/page+(inside(pageBack)?pages-1:1))%pages)*page;variant=0;
            return;
        }
        if(inside(outfitBack)||inside(outfitNext)){
            const auto count=variants(*rows[sel]).count;
            if(count&&view.available){
                variant+=inside(outfitBack)?-1:1;
                if(variant>=count)variant=-1;
                if(variant< -1)variant=count-1;
            }
            return;
        }
        if(inside(applyButton)){if(accept())key=VK_RETURN;return;}
    }
    for(int i=0;i<5;i++)if(inside(skinRow(i))){
        drag=i;edit(i);tint::draft.v[i]=value(mx);tint::preset=-1;return;
    }
    if(inside(automatic)){edit(5);tint::input(VK_RIGHT);return;}
    if(inside(presetBack)||inside(presetNext)){edit(6);tint::input(inside(presetBack)?VK_LEFT:VK_RIGHT);return;}
    if(inside(sourceLucia)||inside(sourceNpc)){
        const bool lucia=inside(sourceLucia);
        if(lucia==storySkinMode)return;
        if(!tint::panel)storySkinMode=lucia;
        else note("Skin | Save or cancel current edits first");
        return;
    }
    if(inside(skinReset)){edit(7);tint::input('R');return;}
    if(inside(skinCancel)){if(tint::panel)tint::input(VK_ESCAPE);return;}
    if(inside(skinSave)){if(!tint::panel)edit(0);else accept();return;}
    if(inside(resetFrame)||inside(fullFrame)){nativeStage::resetFraming();view.angle=0;return;}
    if(inside(portraitFrame)){nativeStage::resetFraming();nativeStage::zoom=2.35f;nativeStage::panY=.82f;view.angle=0;return;}
    if(inside(zoomBar)){drag=zoomDrag;setZoom();return;}
    if(inside(stage)&&view.ready){drag=panDrag;lastX=mx;lastY=my;return;}
    if(inside(rotateLeft)||inside(rotateRight)){view.angle+=(inside(rotateLeft)?-1:1)*.78539816f;return;}
    if(inside(restoreButton)){if(tint::panel)tint::input(VK_ESCAPE);key=restoreLookAction;return;}
    if(inside(supportButton))key=supportAction;
}

void render(int tab,int selected,int variant){
    const auto& rows=tabs[tab];
    const int count=int(rows.size());
    const auto row=count?rows[selected]:nullptr;
    char buf[128];
    head("LUCIA MORPH","Wear any NPC's body and outfit with Lucia's face");
    button(makerButton,"Outfit Maker",Style::Plain);

    const char* names[]={"Featured","City","Jobs","Services","Groups","Story","Favorites"};
    for(int i=0;i<groupCount;i++){
        const auto r=tabRect(i);
        button(r,names[i],i==tab&&tab!=modelSearch::tabIndex?Style::Selected:Style::Plain,true,14);
    }
    searchBox("Search models or keywords (English or French)",56);

    // Model list.
    card(models);
    txt(tab==modelSearch::tabIndex?"Search results":groups[tab],left+16,202,19,white,0,2);
    sprintf_s(buf,"%d",count);
    txt(buf,left+300,206,13,faint,2);
    for(int i=0;i<page;i++){
        const int j=selected/page*page+i;
        if(j>=count)break;
        const auto r=modelRow(i);
        const bool on=j==selected;
        if(on)outline(r,accentEdge,accentSoft,7);else if(inside(r))rounded(r,raised,7);
        const auto labelText=fitLabel(label(*rows[j]),30);
        txt(labelText.c_str(),r.x+12,r.y+8,16,on?white:muted,0,on?3:0);
        if(isFavorite(rows[j]))txt("★",r.x+r.w-12,r.y+8,15,gold,2);
    }
    if(row){
        chevron(pageBack,false);chevron(pageNext,true);
        sprintf_s(buf,"Page %d of %d",selected/page+1,(count+page-1)/page);
        txt(buf,left+158,601,13,muted,1);
    }else txt(tab==modelSearch::tabIndex?"No matching models":"Mark a model with ☆ to keep it here.",
        left+16,244,14,muted);

    // Selected model and skin.
    card(details);
    if(row){
        const auto name=fitLabel(label(*row),24);
        txt(name.c_str(),384,204,22,white,0,2);
        txt(row->name,385,232,11,faint);
        const bool saved=isFavorite(row);
        button(favoriteButton,"",Style::Ghost,true,18);
        centered(favoriteButton,saved?"★":"☆",19,saved?gold:muted,0);
        chevron(outfitBack,false,view.available);chevron(outfitNext,true,view.available);
        const Rect outfit{428,262,196,40};
        rounded(outfit,raised,8);
        const auto list=variants(*row);
        if(variant<0||!view.available)sprintf_s(buf,"Auto outfit");
        else sprintf_s(buf,"Outfit %d of %d",variant+1,list.count);
        centered(outfit,buf,16,white);
    }else txt("No model selected",384,206,18,muted,0,3);
    box({384,314,284,1},border);

    const auto& mix=tint::panel?tint::draft:tint::saved;
    txt("Skin",384,328,19,white,0,2);
    txt("Base",552,333,13,muted,2);
    rounded({sourceLucia.x,sourceLucia.y,sourceLucia.w+sourceNpc.w,sourceLucia.h},raised,8);
    rounded(storySkinMode?sourceLucia:sourceNpc,accent,8);
    centered(sourceLucia,"Lucia",13,storySkinMode?accentInk:muted);
    centered(sourceNpc,"NPC",13,storySkinMode?muted:accentInk);
    const char* controls[]={"Skin tone","Warmth","Face","Upper body","Lower body"};
    for(int i=0;i<5;i++){
        const auto r=skinRow(i);
        const bool on=tint::panel&&tint::cursor==i;
        txt(controls[i],r.x,r.y+1,13,on||inside(r)?white:muted);
        sprintf_s(buf,"%+d",mix.v[i]);
        txt(buf,r.x+r.w,r.y+1,13,on?accent:white,2);
        slider(r.x,r.y+22,r.w,(100+mix.v[i])/200.f,on||inside(r),true);
    }
    if(inside(automatic))rounded(automatic,raised,7);
    toggle(automatic.x+4,automatic.y+6,mix.match);
    txt("Auto match",automatic.x+46,automatic.y+7,13,mix.match?white:muted);
    chevron(presetBack,false);chevron(presetNext,true);
    const char* presetName="Custom";
    for(int i=0;i<6;i++)if(std::equal(mix.v,mix.v+5,tint::samples[i].v))presetName=tint::names[i];
    centered({presetBack.x+presetBack.w,presetBack.y,presetNext.x-presetBack.x-presetBack.w,30},presetName,14,white);
    button(skinReset,"Reset",Style::Ghost);
    if(tint::panel){
        button(skinCancel,"Cancel",Style::Ghost);
        button(skinSave,"Save",Style::Primary);
    }else{
        txt("Drag a slider",skinCancel.x+skinCancel.w*.5f,skinCancel.y+10,12,faint,1);
        button(skinSave,"Edit",Style::Plain);
    }

    // Framing toolbar.
    card({left,648,inner,60});
    button(rotateLeft,"↶",Style::Plain,true,18);button(rotateRight,"↷",Style::Plain,true,18);
    button(fullFrame,"Full body",Style::Plain,true,14);button(portraitFrame,"Portrait",Style::Plain,true,14);
    sprintf_s(buf,"Zoom ×%.1f",nativeStage::zoom);
    txt(buf,zoomBar.x+12,zoomBar.y+3,12,muted);
    slider(zoomBar.x+12,zoomBar.y+27,zoomBar.w-24,(nativeStage::zoom-1.f)*.5f,drag==zoomDrag||inside(zoomBar));
    button(resetFrame,"Recenter",Style::Ghost,true,14);

    button(restoreButton,"Restore Lucia",Style::Ghost,true,16);
    if(row)button(applyButton,tint::panel?"Save skin & apply":"Apply look",Style::Primary,true,18);
    else button(applyButton,"Apply look",Style::Primary,false,18);

    txt(keyboard().azerty?"A / E  Tabs     ↑ ↓  Models     ← →  Outfit     W / X  Turn     F  Favorite":
        "Q / E  Tabs     ↑ ↓  Models     ← →  Outfit     Z / X  Turn     F  Favorite",left,808,13,faint);
    txt("Enter  Apply     F4  Close",left,842,13,faint);
    button(supportButton,"Support me: buy me a coffee",Style::Ghost,true,14);
    if(!view.ready)
        stageCover(!row?"Select a model":(view.failed||!nativeStage::active)?"Preview unavailable":"Loading preview…");
    else stagePill(view.poseHeld?"Pose held   ·   drag to move":"Drag to move   ·   use the toolbar to frame");
    drawCopySpot();
    drawMenuCursor();
}
}
