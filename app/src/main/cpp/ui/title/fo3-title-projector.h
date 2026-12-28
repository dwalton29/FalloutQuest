#pragma once
#include "ui/loading/fo3-loading-vr.h"
#include "ui/interaction/fo3-hud-cached-state.h"

// Title-only playback. The loading screen can start preparing a world as soon
// as Continue is pressed, so never borrow its clock, audio queue or transfers.
namespace fo3titleprojector {
namespace vr=fo3loadingvr;
struct Projector {
    fo3scene::Preparation<vr::CpuDisplay> scene;
    fo3scene::Preparation<Fo3RgbaTexture> photo;
    vr::ShapeTransfer shape;
    fqloading::ImageTransfer transfer;
    std::vector<vr::Shape> layers;
    std::vector<vr::Matrix> deltas;
    std::vector<size_t> order;
    fo3slideshow::Player player;
    std::vector<std::string> pictures;
    std::vector<GLuint> slots;
    size_t uploaded=0, next=0, misses=0;
    bool retiring=false,failed=false,visible=false,queued=false;
    double last=-1, elapsed=0,interval=10;

    void Stop(bool shutdown=false) {
        visible=false;
        if(!retiring) {
            scene.RequestCancel();photo.RequestCancel();
            transfer.Cancel();shape.Cancel();
            vr::DeleteShapes(layers);vr::DeleteImages(slots);
            player={};deltas.clear();order.clear();pictures.clear();
            uploaded=next=misses=0;last=-1;elapsed=0;queued=false;
            failed=false;retiring=true;
        }
        if(shutdown){scene.Reset();photo.Reset();}
        retiring=!scene.TryReset() || !photo.TryReset();
    }
    void Begin(const fo3loadingmenu::Definition& menu) {
        interval=menu.titleInterval;
        pictures=fo3loading::TitlePictures(Fo3LoadingClockUs(),menu.titleLimit);
        auto opening="Textures\\Interface\\Main\\"+menu.titleBackground;
        if(fo3loadingmenu::Lower(opening).find(".dds")==std::string::npos)opening+=".dds";
        failed=!scene.Start([path=menu.overlayPath,opening](vr::CpuDisplay& cpu,const std::atomic<bool>& cancel){
            if(!vr::ReadProjector(path,cpu,cancel))return false;
            bool first=false,second=false;
            for(auto& layer:cpu.overlay) {
                if(cancel.load())return false;
                // Match the plate shown under StartMenu while browsing a
                // submenu. The source plane's top edge maps to DDS row 511.
                if(fo3loadingmenu::Lower(layer.mesh.diffuseTexturePath).find("loading_background.dds")!=std::string::npos)
                    for(auto& v:layer.vertices)v.uv[1]=1.f-v.uv[1];
                if(layer.slide==0) {
                    // The NIF ships with the welcome card in Slide01. The
                    // title starts with sMainMenuBackground in that slot.
                    Fo3RgbaTexture art;
                    if(LoadFalloutTextureRgba(opening,art))layer.image=std::move(art);
                    first=true;
                }
                if(layer.slide==1)second=true;
            }
            return first && second;
        });
    }
    bool Upload(vr::CpuDisplay& cpu) {
        fo3hudrenderer::CachedStateGuard guard;
        glActiveTexture(GL_TEXTURE0);
        if(uploaded<cpu.overlay.size()){
            if(shape.Step(transfer,cpu.overlay[uploaded],layers,true))++uploaded;
            if(transfer.failed)failed=true;
            return false;
        }
        if(layers.empty() || !vr::EnsureProgram() || !player.Configure(cpu.hierarchy,cpu.clips)){
            failed=true;return false;
        }
        cpu.overlay.clear();
        order.resize(layers.size());
        for(size_t i=0;i<order.size();++i)order[i]=i;
        deltas.resize(cpu.hierarchy.bones.size());
        slots.assign(2,0);
        player.Reset(0,2);
        __android_log_print(ANDROID_LOG_INFO,"FalloutQuest",
            "TITLE PROJECTOR layers=%zu pictures=%zu interval=%.2f",layers.size(),pictures.size(),interval);
        return true;
    }
    // Decode only the incoming frame and only replace a fully parked slide.
    // A late upload extends the hold, never the motion of the projector.
    void Prefetch() {
        if(!player.waiting || queued || misses>=pictures.size())return;
        if(!photo.Active()) {
            const auto& path=pictures[next++%pictures.size()];
            if(!photo.Start([path](Fo3RgbaTexture& image,const std::atomic<bool>& cancel){
                return !cancel.load() && LoadFalloutTextureRgba(path,image) && !cancel.load();
            }))++misses;
            return;
        }
        if(!photo.Ready())return;
        if(photo.Successful()) {
            fo3hudrenderer::CachedStateGuard guard;
            glActiveTexture(GL_TEXTURE0);
            if(transfer.Step(photo.Get(),false,false)){
                auto& parked=slots[1-player.visible];
                if(parked)glDeleteTextures(1,&parked);
                parked=transfer.Take();queued=true;misses=0;
            }else if(!transfer.failed)return;
        }
        if(!queued){transfer.Cancel();++misses;}
        photo.Reset();
    }
    void Tick(double now,bool title,bool main,bool focused) {
        visible=false;
        if(!title) {
            if(retiring || scene.Active() || failed)Stop();
            return;
        }
        if(retiring){Stop();return;}
        if(vr::gCatalogFailed || (vr::gCatalog.Ready() && !vr::gCatalog.Successful()))failed=true;
        if(failed || !vr::gCatalog.Successful())return;
        if(!scene.Active()){Begin(vr::gCatalog.Get());return;}
        if(!scene.Ready())return;
        if(!scene.Successful()){failed=true;return;}
        auto& cpu=scene.Get();
        if(!player.running && !Upload(cpu))return;
        if(!main || !focused){last=-1;player.sounds.clear();return;}
        // One clock per submitted stereo pair. Freeze in submenus and on
        // focus loss so a long absence cannot fire a backlog of sound keys.
        if(last>=0)elapsed+=std::clamp(now-last,0.,.1);
        last=now;
        Prefetch();
        const bool held=player.waiting;
        if(!player.Advance(cpu.hierarchy,cpu.clips,elapsed,queued?2:1,interval)){
            failed=true;return;
        }
        if(held && !player.waiting)queued=false;
        if(!held || !player.waiting)
            vr::UpdateProjector(layers,cpu.uiToPanel,cpu.panelToUi,player,deltas,order);
        visible=true;
    }
    void Audio() {
        if(visible)for(const auto& cue:player.sounds)fo3audio::NamedSound(cue);
        player.sounds.clear();
    }
    bool Render(const vr::Matrix& screen) {
        if(!visible)return false;
        fo3hudrenderer::CachedStateGuard guard;
        glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glDisable(GL_CULL_FACE);
        glBlendEquationSeparate(GL_FUNC_ADD,GL_FUNC_ADD);
        glActiveTexture(GL_TEXTURE0);glUseProgram(vr::gProgram);
        glUniform1i(vr::gSampler,0);glUniform1f(vr::gFade,1.f);
        // Scale the authored background width to StartMenu's 1280 pixels.
        // Retain depth ordering but flatten optical layers onto the menu plane.
        auto scale=fo3loadingpose::Identity();
        scale.m[0]=scale.m[5]=.640f/1.2f;scale.m[10]=0;
        vr::DrawProjector(vr::Multiply(screen,scale),layers,scene.Get().halfHeight,deltas,order,player,slots);
        return true;
    }
};
inline Projector projector;
} // namespace fo3titleprojector
