#pragma once
#include "startup-state.h"
#include "fo3-title-renderer.h"

namespace fqstartup {
class Panel {
    static constexpr int Width=1280,Height=800;
    fo3menuui::Surface surface;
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
    void Release(){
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
    void Input(bool menu,bool a,bool b,float x,float y,double now,bool focus,bool& quit){
        if(!gFo3Title.open)return;
        if(Game() && state.drawn){
            UpdateFo3Title(menu,a,b,x,y,now,focus,quit);
            return;
        }
        if(menu && focus)fo3titleui::Recenter();
        const int flags=state.page==Page::Games || state.page==Page::Guide ||
                        state.page==Page::Checking || a?Command(0):0;
        auto action=state.Tick(now,focus,a,b,x,y,flags);
        if(action==Action::Exit)quit=true;
        if(action==Action::Scan)Command(1);
        if(action==Action::Access)Command(2);
        if(action==Action::Open && !BindGame())state.Go(Page::Guide);
    }
    void Prepare(double now,bool focused){
        if(Game()){
            if(now>=state.retryAt){
                if(!state.drawn && state.attempts)fo3titleui::Retry();
                if(fo3titleui::Prepare(gFo3Title)){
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
        surface.batches.front().alpha=state.Fade();
    }
    bool Showing() const {return !Game() || !state.drawn;}
    void Render(const float* vp){
        if(!texture || !fo3titleui::anchored)return;
        fo3loadingpose::Matrix view;
        std::copy(vp,vp+16,view.m);
        auto m=fo3loadingpose::Multiply(view,fo3titleui::anchor);
        fo3menuui::WorldRegion(surface,m.m,{0,0,Width,Height},.00225f);
    }
    void Shutdown(){
        Release();
        if(attached && env)activity->vm->DetachCurrentThread();
        env=nullptr;
    }
};
}
