#pragma once

// The preview and the controlled player use separate outfit collections.
// Only the explicit Apply action may queue a change on the controlled player.
namespace outfitMaker {
#ifndef CHECK_MENU
unsigned sceneToken=0, renderedRevision=~0u;
std::optional<Entry> queuedItem;
Job queuedJob=Job::None;
Lease previewAsset;

void beginScene(){
    ++sceneToken;
    renderedRevision=~0u;
}

void endScene(){
    ++sceneToken;
    if(queuedItem||queuedJob!=Job::None){queuedItem.reset();queuedJob=Job::None;working=false;}
    discard();
    previewAsset.releaseNow();
}

void queue(const Entry& item){
    if(!canApply()||working)return;
    queuedItem=item;queuedJob=Job::Item;
    working=true;
}
void queue(Job job){
    if(working||job==Job::None||job==Job::Item)return;
    queuedJob=job;
    working=true;
}
bool canUndo(){return !working&&!undoParts.empty()&&undoOwner==current();}

bool showLook(unsigned token,unsigned revision,const Entry* item){
    const auto wearer=current();
    if(!eligible(wearer))return false;
    const auto rig=vh::invoke<uint64_t>(model,wearer);
    if(!rig)return false;
    const auto stageCurrent=[&]{
        return open&&visible&&nativeStage::active&&sceneToken==token&&previewRevision==revision
            &&current()==wearer&&live(wearer);
    };
    Lease asset;
    if(item&&item->kit.look&&item->kit.donor<std::size(kPedCatalog)){
        const auto donor=kPedCatalog[item->kit.donor].model_hash64;
        if(streamLook(donor,item->kit.look,asset.id)){
            const auto deadline=GetTickCount64()+2200;
            while(stageCurrent()&&!vh::invoke<bool>(loaded,asset.id)&&GetTickCount64()<deadline)WAIT(0);
        }
    }
    if(!stageCurrent())return false;
    wardrobe::Collection outfitCopy;
    morph::Parts pieces,removed;
    if(!valid(outfitCopy.id))return false;
    if(item){
        morph::Parts wornItems,check;
        if(!readWorn(wearer,wornItems)||!merge(wornItems,*item,extended(),pieces,removed))return false;
        for(const auto part:pieces)if(!game.insert(outfitCopy.id,part))return false;
        if(!game.read(outfitCopy.id,check)||!morph::same(check,pieces))return false;
    }else if(!vh::invoke<bool>(outfit,wearer,outfitCopy.id)||
             !game.read(outfitCopy.id,pieces)||!morph::has(pieces,morph::luciaHead))return false;
    if(!beginLoad(outfitCopy.id))return false;

    const auto deadline=GetTickCount64()+(item?2200:3500);
    Entity requestId{};
    while(stageCurrent()&&GetTickCount64()<deadline){
        requestId=vh::invoke<Entity>(request,outfitCopy.id);
        requestId.b=uint32_t(requestId.b);
        if(requestId.valid()&&vh::invoke<bool>(loaded,requestId))break;
        requestId={};
        WAIT(0);
    }
    if(!stageCurrent()||!requestId.valid())return false;
    if(!dummy()||view.viewer!=wearer||vh::invoke<uint64_t>(model,view.actor)!=rig){
        discard();
        auto at=vh::invoke<Vector3>(pos,wearer,false);
        at.z-=5.f;
        Entity mannequin{};
        const bool spawned=spawnPed(rig,at,0.f,&mannequin);
        if(!spawned||!live(mannequin)||mannequin==current())return false;
        vh::invoke<void>(show,mannequin,false);
        if(!stageCurrent()){
            vh::invoke<void>(drop,reinterpret_cast<uint64_t>(&mannequin));
            return false;
        }
        view.actor=mannequin;
        view.viewer=wearer;
    }
    const auto mannequin=view.actor;
    previewPose::stop();
    view.poseHeld=false;
    pin(mannequin);
    if(mannequin==current()||!frame()||!vh::invoke<bool>(applyRequest,mannequin,requestId,false))return false;

    // The dress native confirms the rendered update. Its later collection
    // snapshot can normalize states or omit layers, so use it as a diagnostic
    // and keep the visible result until the user picks a different variant.
    for(int tick=0;tick<4&&stageCurrent()&&dummy()&&view.actor==mannequin;++tick)WAIT(0);
    if(!stageCurrent()||!dummy()||view.actor!=mannequin)return false;
    calmPreviewFace(mannequin);
    if(bodyShape::ready()){
        const auto actor=tint::ped_ptr_by_handle(mannequin);
        const bool managed=wardrobe::state.enabled&&wardrobe::state.player==wearer;
        const auto fitted=managed&&!wardrobe::state.fittedShape.empty()?wardrobe::state.fittedShape:bodyShape::read(wearer);
        const auto written=actor?bodyShape::apply(actor,fitted):0u;
        if(actor&&managed)bodyShape::holdSize(actor,wardrobe::state.appliedSize);
        if(actor&&managed){
            const auto check=bodyShape::compare(fitted,fitted,bodyShape::read(mannequin));
            tint::logf("Lucia Morph | Outfit Maker mannequin profile %s: %zu/%zu controls (%u written), scale %.3f",
                wardrobe::state.donorName,check.matched,check.compatible,written,bodyShape::liveRootSize(actor));
        }
    }
    if(!stageCurrent()||!frame())return false;
    vh::invoke<void>(show,mannequin,true);
    previewAsset=std::move(asset);
    if(item){
        morph::Parts actual;
        const bool same=readWorn(mannequin,actual)&&verified(actual,pieces,removed);
        tint::logf("Lucia Morph | Outfit Maker previewed %08X:%08X%s",item->kit.id,item->kit.state,
            same?"":" (worn snapshot differs)");
    }else logLine("Lucia Morph | Outfit Maker preview mirrors worn look");
    return true;
}

bool sceneStep(){
    if(!open||!visible)return false;
    if(queuedJob!=Job::None){
        const auto job=queuedJob;
        queuedJob=Job::None;
        const auto token=sceneToken;
        bool changed=false;
        if(job==Job::Item&&queuedItem){
            Entry item=std::move(*queuedItem);
            queuedItem.reset();
            changed=equip(item);
        }else if(job==Job::Strip)changed=strip();
        else if(job==Job::Undo)changed=undo();
        working=false;
        if(changed&&open&&sceneToken==token)showCurrent();
        return true;
    }
    if(!nativeStage::active||!view.available||renderedRevision==previewRevision)return true;
    const auto token=sceneToken,revision=previewRevision;
    renderedRevision=revision;
    const auto selectedItem=tryOnItem();
    const auto item=selectedItem?std::optional<Entry>(*selectedItem):std::nullopt;
    const auto relevant=[&]{return open&&sceneToken==token&&previewRevision==revision;};
    view.failed=false;
    const bool tried=showLook(token,revision,item?&*item:nullptr);
    if(!relevant())return true;
    bool ready=tried;
    tryOnReady=tried&&item.has_value();
    if(item&&!tried){
        status="This item could not be previewed on the current model.";
        ready=showLook(token,revision,nullptr);
    }
    if(relevant()){
        view.ready=ready;
        view.failed=!ready;
        if(!ready){discard();previewAsset.releaseNow();logLine("Lucia Morph | Outfit Maker worn preview unavailable");}
    }
    return true;
}
#else
void beginScene(){}
void endScene(){}
void queue(const Entry&){}
Job lastJob=Job::None;
void queue(Job job){lastJob=job;}
bool canUndo(){return !working&&!undoParts.empty();}
bool sceneStep(){return false;}
#endif
}

