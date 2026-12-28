#pragma once
#include "startup-pointer.h"
#include "fo3-title-renderer.h"

namespace fqstartup {
class Panel {
    static constexpr int Width=CanvasWidth,Height=CanvasHeight;
    fo3menuui::Surface surface,cursor;
    Pointers pointers;
    GLuint cursorTexture=0;
    GLuint texture=0;
    int lastPage=-1,lastStatus=-1,lastSelection=-1;
    bool attached=false,sounded=false;
    JNIEnv* env=nullptr;
    ANativeActivity* activity=nullptr;
    jmethodID command=nullptr,draw=nullptr,root=nullptr;
    bool Exception(){
        if(!env->ExceptionCheck())return false;
        env->ExceptionDescribe();env->ExceptionClear();
        return true;
    }
    int Command(int op){
        int flags=env->CallIntMethod(activity->clazz,command,jint(op));
        return Exception()?0:flags;
    }
    void PrepareCursor(){
        if(cursorTexture)return;
        // One small immutable texture. Moving either reticle only changes its
        // transform, never the Java canvas or the main menu texture.
        constexpr int size=48;
        std::array<uint8_t,size*size*4> pixels{};
        for(int y=0;y<size;++y)for(int x=0;x<size;++x){
            const float dx=x-23.5f,dy=y-23.5f,r=std::sqrt(dx*dx+dy*dy);
            auto* c=&pixels[(y*size+x)*4];
            c[0]=c[1]=c[2]=(r<6 || (r>=12 && r<19))?255:16;
            c[3]=uint8_t(255*std::clamp(23.f-r,0.f,1.f));
        }
        fo3hudrenderer::CachedStateGuard guard;
        cursorTexture=fo3hudassets::UploadTexture(size,size,pixels.data());
        if(!cursorTexture)return;
        fo3menu::Box box{-12,-12,24,24};
        cursor.Quad(box,box,{cursorTexture},0);
        cursor.Upload();
        cursor.batches.push_back({cursorTexture,0,6,{1,1,1},1,false});
    }
    void Release(){
        pointers.Reset();
        cursor.Shutdown();
        if(cursorTexture)glDeleteTextures(1,&cursorTexture);
        cursorTexture=0;
        surface.Shutdown();
        if(texture)glDeleteTextures(1,&texture);
        texture=0;
        lastPage=-1;
    }
    bool BindGame(){
        auto path=static_cast<jstring>(env->CallObjectMethod(activity->clazz,root));
        if(Exception()||!path)return false;
        const char* chars=env->GetStringUTFChars(path,nullptr);
        std::string folder=chars?chars:"";
        if(chars)env->ReleaseStringUTFChars(path,chars);
        env->DeleteLocalRef(path);
        if(Exception()||folder.empty()||setenv("FALLOUTQUEST_DATA_ROOT",folder.c_str(),1))return false;
        // Archive indexes are process-local. Never mix a second installation
        // into an active set of indexes if files moved after a failed launch.
        if(fo3assets::FalloutDataRoot()!=folder+"/"){
            __android_log_print(ANDROID_LOG_ERROR,"FalloutQuest","STARTUP install path changed. Restart FalloutQuest.");
            Command(5);
            return false;
        }
        fo3audio::Start(activity->vm,activity->clazz);
        gFo3Title.neutral=false;
        if(fo3titleui::document.attempted)fo3titleui::Retry();
        InitializeFo3Title();
        state.Opening();
        __android_log_print(ANDROID_LOG_INFO,"FalloutQuest","STARTUP opening Fallout 3");
        return true;
    }
public:
    State state;
    bool Begin(ANativeActivity* a){
        activity=a;
        attached=a->vm->GetEnv(reinterpret_cast<void**>(&env),JNI_VERSION_1_6)!=JNI_OK;
        if(attached && a->vm->AttachCurrentThread(&env,nullptr)!=JNI_OK)return false;
        auto cls=env->GetObjectClass(a->clazz);
        if(Exception()||!cls)return false;
        command=env->GetMethodID(cls,"startupCommand","(I)I");
        draw=env->GetMethodID(cls,"startupPanel","(II)Ljava/nio/ByteBuffer;");
        root=env->GetMethodID(cls,"startupRoot","()Ljava/lang/String;");
        env->DeleteLocalRef(cls);
        return !Exception()&&command&&draw&&root;
    }
    bool Game() const {return state.page==Page::Title;}
    void CancelAim(){pointers.Reset();}
    void Input(const std::array<XrPosef,2>& poses,const std::array<bool,2>& tracked,
               const std::array<float,2>& trigger,bool menu,bool a,bool b,
               float x,float y,double now,bool focus,bool& quit){
        if(!gFo3Title.open)return;
        if(Game() && state.drawn){
            bool games=false;
            UpdateFo3Title(menu,a,b,x,y,now,focus,games);
            if(games){
                fo3audio::Context(fo3audio::TitleCell,false);
                gFo3Title.Go(fo3title::Model::Page::Main);
                gFo3Title.neutral=false;
                CancelAim();
                state.Go(Page::Games);
                Command(1);
            }
            return;
        }
        if(menu && focus)fo3titleui::Recenter();
        const auto page=state.page;
        if(focus && state.drawn && fo3titleui::anchored && !state.recenter &&
           (page==Page::Games || page==Page::Guide || page==Page::Recovery)){
            std::array<Hit,2> hits{};
            for(unsigned i=0;i<2;++i)
                if(tracked[i])hits[i]=Project(page,fo3titleui::anchor,poses[i]);
            pointers.Input(state,hits,tracked,trigger,a,b,y);
        }else CancelAim();
        const int flags=state.page==Page::Games || state.page==Page::Guide ||
                        state.page==Page::Checking || a?Command(0):0;
        auto action=state.Tick(now,focus,a,b,x,y,flags);
        if(page!=state.page)CancelAim();
        if(action==Action::Exit)quit=true;
        if(action==Action::Scan)Command(1);
        if(action==Action::Access)Command(2);
        if(action==Action::Open && !BindGame())state.Go(Page::Guide);
    }
    void Prepare(double now,bool focused){
        if(Game()){
            if(now>=state.retryAt){
                if(!state.drawn && state.attempts)fo3titleui::Retry();
                if(fo3titleui::Prepare(gFo3Title,fo3titleprojector::projector.failed)){
                    if(!state.drawn){
                        __android_log_print(ANDROID_LOG_INFO,"FalloutQuest","STARTUP title ready attempts=%d",state.attempts+1);
                        Release();Command(4);
                        state.attempts=0;
                    }
                    state.drawn=true;
                    return;
                }
                __android_log_print(ANDROID_LOG_ERROR,"FalloutQuest","STARTUP title unavailable attempt=%d",state.attempts+1);
                state.Failed(now);
                gFo3Title.neutral=false;
            }
        }
        int page=int(Game()?Page::Checking:state.page);
        int flags=state.page==Page::Games||state.page==Page::Guide?Command(0):0;
        if(page!=lastPage || flags!=lastStatus || state.selected!=lastSelection){
            auto buffer=env->CallObjectMethod(activity->clazz,draw,jint(page),jint(state.selected));
            if(Exception()||!buffer)return;
            auto bytes=static_cast<const uint8_t*>(env->GetDirectBufferAddress(buffer));
            if(!bytes||env->GetDirectBufferCapacity(buffer)!=Width*Height*4){
                env->DeleteLocalRef(buffer);return;
            }
            fo3hudrenderer::CachedStateGuard guard;
            GLuint next=fo3menuui::Shared().Ensure()?fo3hudassets::UploadTexture(Width,Height,bytes):0;
            env->DeleteLocalRef(buffer);
            if(!next)return;
            if(!surface.vao){
                fo3menu::Box box{0,0,Width,Height};
                surface.Quad(box,box,{next},0);
                surface.Upload();
                surface.batches.push_back({next,0,6,{1,1,1},1,false});
            }
            if(texture)glDeleteTextures(1,&texture);
            texture=next;
            surface.batches.front().texture=texture;
            lastPage=page;lastStatus=flags;lastSelection=state.selected;
        }
        if(!sounded && focused && state.page==Page::Logo){Command(3);sounded=true;}
        if(!Game())state.drawn=true;
        if(state.page==Page::Games || state.page==Page::Guide || state.page==Page::Recovery)
            PrepareCursor();
        surface.batches.front().alpha=state.Fade();
    }
    bool Showing() const {return !Game() || !state.drawn;}
    void Render(const float* vp){
        if(!texture || !fo3titleui::anchored)return;
        fo3loadingpose::Matrix view;
        std::copy(vp,vp+16,view.m);
        auto m=fo3loadingpose::Multiply(view,fo3titleui::anchor);
        fo3menuui::WorldRegion(surface,m.m,{0,0,Width,Height},PixelMetres);
        if(cursorTexture)for(const auto& dot:pointers.dots)if(dot.inside){
            const float scale=dot.target==Target::None?.77f:1.f;
            fo3menuui::WorldRegion(cursor,m.m,{-dot.x/scale,-dot.y/scale,Width/scale,Height/scale},PixelMetres*scale);
        }
    }
    void Shutdown(){
        Release();
        if(attached && env)activity->vm->DetachCurrentThread();
        env=nullptr;
    }
};
}
