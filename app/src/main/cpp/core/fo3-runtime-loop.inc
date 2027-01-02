#include "ui/title/startup-state.h"
#include "ui/interaction/fo3-item-notification-renderer.h"
#include "ui/interaction/fo3-interaction-hud-assets.h"
#include "world/interaction/fo3-door-prompt.h"
#include "ui/interaction/fo3-interaction-hud-renderer.h"
#include "ui/interaction/fo3-interaction-hud-layout.h"
#include "ui/interaction/fo3-loot-panel.h"
#include "ui/interaction/fo3-dialogue-panel-renderer.h"
#include "ui/interaction/fo3-levelup-renderer.h"
#include "ui/interaction/fo3-xp-meter-renderer.h"
#include "ui/pause/fo3-pause-renderer.h"
#include "ui/interaction/fo3-performance-hud.h"
#include <array>
#include <string>
#include "ui/loading/fo3-loading-vr.h"
#include "ui/loading/fo3-loading-vanilla.h"
#include "ui/loading/fo3-loading-comfort.h"
#define XR_USE_PLATFORM_ANDROID
#define XR_USE_GRAPHICS_API_OPENGL_ES
#ifdef FQ_ENABLE_VULKAN
#define XR_USE_GRAPHICS_API_VULKAN
#include <vulkan/vulkan.h>
#endif

#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include "rendering/spacewarp/fo3-openxr-spacewarp.h"
#include "rendering/spacewarp/fo3-image-lease.h"
#include "rendering/spacewarp/fo3-mode.h"
#include "rendering/renderer-selection.h"
#ifdef FQ_ENABLE_VULKAN
#include "rendering/vulkan/fo3-vulkan-renderer.h"
#endif

#include <android/log.h>
#include <android_native_app_glue.h>
#include "ui/title/startup-panel.h"
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>

#include "fo3-collision-overlay.h"
#include "fo3-megaton-scene.h"
#include "rendering/environment/fo3-environment.h"
#include "rendering/environment/fo3-weather-sky.h"
#include "rendering/environment/fo3-pc-sky.h"
#include "rendering/environment/fo3-weather-sky-color.h"
#include "rendering/environment/fo3-visual-depth.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <vector>

// Q16.14: NativeActivity event bridge for long synchronous Fallout asset work.
// External linkage lets the renderer/collision TUs service Android without
// moving or rewriting any of their authored scene-building behaviour.
static android_app* gFo3AndroidAppQ1860 = nullptr;

void SetFo3AndroidAppQ1860(android_app* app) {
    gFo3AndroidAppQ1860 = app;
}

void PumpFo3AndroidEventsQ1860() {
    android_app* app = gFo3AndroidAppQ1860;
    if (!app) return;

    android_poll_source* source = nullptr;
    int events = 0;
    int processed = 0;
    while (ALooper_pollOnce(0, nullptr, &events,
                            reinterpret_cast<void**>(&source)) >= 0) {
        if (source) {
            source->process(app, source);
            ++processed;
        }
        if (app->destroyRequested) break;
        source = nullptr;
    }

    static uint64_t pumpCalls = 0u;
    static uint64_t processedEvents = 0u;
    ++pumpCalls;
    processedEvents += static_cast<uint64_t>(processed);
    if (processed > 0) {
        __android_log_print(ANDROID_LOG_INFO, "FalloutQuest",
                            "Q16.14 ANDROID EVENT PUMP: call=%llu processed=%d totalEvents=%llu destroy=%d",
                            static_cast<unsigned long long>(pumpCalls), processed,
                            static_cast<unsigned long long>(processedEvents),
                            app->destroyRequested ? 1 : 0);
    }
}

namespace {

constexpr const char* TAG = "FalloutQuest";
constexpr float PI = 3.14159265358979323846f;

// Q7.15: Fallout 3's own default movement settings, expressed in the same
// 70 game-units-per-metre scale used by the FalloutQuest world renderer.
constexpr float FO3_UNITS_PER_METRE_Q715 = 70.0f;
constexpr float FO3_MOVE_BASE_SPEED_Q715 = 77.0f;
constexpr float FO3_MOVE_RUN_MULT_Q715 = 4.0f;
constexpr float FO3_MOVE_NO_WEAPON_MULT_Q715 = 1.1f;
constexpr float MOVE_SPEED_METRES_PER_SECOND =
    (FO3_MOVE_BASE_SPEED_Q715 * FO3_MOVE_RUN_MULT_Q715 *
     FO3_MOVE_NO_WEAPON_MULT_Q715) / FO3_UNITS_PER_METRE_Q715;

#define FQ_LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)
#define FQ_LOGE(...) __android_log_print(ANDROID_LOG_ERROR, TAG, __VA_ARGS__)

bool CheckXr(XrResult result, const char* call) {
    if (XR_FAILED(result)) {
        FQ_LOGE("%s failed: XrResult %d", call, static_cast<int>(result));
        return false;
    }
    return true;
}

float Deadzone(float value, float threshold = 0.18f) {
    const float magnitude = std::fabs(value);
    if (magnitude <= threshold) return 0.0f;
    const float scaled = (magnitude - threshold) / (1.0f - threshold);
    return std::copysign(std::min(scaled, 1.0f), value);
}

void RadialMoveDeadzoneQ715(float rawX, float rawY, float& outX, float& outY,
                            float threshold = 0.18f) {
    const float magnitude = std::sqrt(rawX * rawX + rawY * rawY);
    if (magnitude <= threshold) {
        outX = 0.0f;
        outY = 0.0f;
        return;
    }
    const float clampedMagnitude = std::min(magnitude, 1.0f);
    const float scaledMagnitude = (clampedMagnitude - threshold) / (1.0f - threshold);
    const float invMagnitude = 1.0f / std::max(magnitude, 1e-6f);
    outX = rawX * invMagnitude * scaledMagnitude;
    outY = rawY * invMagnitude * scaledMagnitude;
}

struct Mat4 {
    float m[16]{};
};

Mat4 Multiply(const Mat4& a, const Mat4& b) {
    Mat4 out{};
    for (int c = 0; c < 4; ++c) {
        for (int r = 0; r < 4; ++r) {
            out.m[c * 4 + r] =
                a.m[0 * 4 + r] * b.m[c * 4 + 0] +
                a.m[1 * 4 + r] * b.m[c * 4 + 1] +
                a.m[2 * 4 + r] * b.m[c * 4 + 2] +
                a.m[3 * 4 + r] * b.m[c * 4 + 3];
        }
    }
    return out;
}

XrQuaternionf QuaternionMultiply(const XrQuaternionf& a, const XrQuaternionf& b) {
    return {
        a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
        a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
        a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
        a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
    };
}

XrQuaternionf YawQuaternion(float yaw) {
    const float half = yaw * 0.5f;
    return {0.0f, std::sin(half), 0.0f, std::cos(half)};
}

XrVector3f RotateYaw(const XrVector3f& p, float yaw) {
    const float c = std::cos(yaw);
    const float s = std::sin(yaw);
    return {
        c * p.x + s * p.z,
        p.y,
        -s * p.x + c * p.z,
    };
}

float YawFromQuaternion(const XrQuaternionf& q) {
    return std::atan2(2.0f * (q.w * q.y + q.x * q.z),
                      1.0f - 2.0f * (q.y * q.y + q.z * q.z));
}

Mat4 MatrixFromPose(const XrPosef& pose) {
    const float x = pose.orientation.x;
    const float y = pose.orientation.y;
    const float z = pose.orientation.z;
    const float w = pose.orientation.w;

    Mat4 m{};
    m.m[0] = 1.0f - 2.0f * (y * y + z * z);
    m.m[1] = 2.0f * (x * y + z * w);
    m.m[2] = 2.0f * (x * z - y * w);
    m.m[3] = 0.0f;

    m.m[4] = 2.0f * (x * y - z * w);
    m.m[5] = 1.0f - 2.0f * (x * x + z * z);
    m.m[6] = 2.0f * (y * z + x * w);
    m.m[7] = 0.0f;

    m.m[8] = 2.0f * (x * z + y * w);
    m.m[9] = 2.0f * (y * z - x * w);
    m.m[10] = 1.0f - 2.0f * (x * x + y * y);
    m.m[11] = 0.0f;

    m.m[12] = pose.position.x;
    m.m[13] = pose.position.y;
    m.m[14] = pose.position.z;
    m.m[15] = 1.0f;
    return m;
}

Mat4 ViewFromPose(const XrPosef& pose) {
    const float x = -pose.orientation.x;
    const float y = -pose.orientation.y;
    const float z = -pose.orientation.z;
    const float w = pose.orientation.w;

    Mat4 v{};
    v.m[0] = 1.0f - 2.0f * (y * y + z * z);
    v.m[1] = 2.0f * (x * y + z * w);
    v.m[2] = 2.0f * (x * z - y * w);
    v.m[3] = 0.0f;

    v.m[4] = 2.0f * (x * y - z * w);
    v.m[5] = 1.0f - 2.0f * (x * x + z * z);
    v.m[6] = 2.0f * (y * z + x * w);
    v.m[7] = 0.0f;

    v.m[8] = 2.0f * (x * z + y * w);
    v.m[9] = 2.0f * (y * z - x * w);
    v.m[10] = 1.0f - 2.0f * (x * x + y * y);
    v.m[11] = 0.0f;

    const float px = pose.position.x;
    const float py = pose.position.y;
    const float pz = pose.position.z;
    v.m[12] = -(v.m[0] * px + v.m[4] * py + v.m[8] * pz);
    v.m[13] = -(v.m[1] * px + v.m[5] * py + v.m[9] * pz);
    v.m[14] = -(v.m[2] * px + v.m[6] * py + v.m[10] * pz);
    v.m[15] = 1.0f;
    return v;
}

Mat4 ProjectionFromFov(const XrFovf& fov, float nearZ, float farZ) {
    const float tanLeft = std::tan(fov.angleLeft);
    const float tanRight = std::tan(fov.angleRight);
    const float tanDown = std::tan(fov.angleDown);
    const float tanUp = std::tan(fov.angleUp);
    const float tanWidth = tanRight - tanLeft;
    const float tanHeight = tanUp - tanDown;

    Mat4 p{};
    p.m[0] = 2.0f / tanWidth;
    p.m[5] = 2.0f / tanHeight;
    p.m[8] = (tanRight + tanLeft) / tanWidth;
    p.m[9] = (tanUp + tanDown) / tanHeight;
    p.m[10] = -(farZ + nearZ) / (farZ - nearZ);
    p.m[11] = -1.0f;
    p.m[14] = -(2.0f * farZ * nearZ) / (farZ - nearZ);
    return p;
}

GLuint CompileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok != GL_TRUE) {
        char log[1024]{};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        FQ_LOGE("Shader compile failed: %s", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint CreateProgram() {
    static const char* vertexSource = R"(
        #version 300 es
        layout(location = 0) in vec3 aPosition;
        uniform mat4 uMvp;
        void main() {
            gl_Position = uMvp * vec4(aPosition, 1.0);
        }
    )";

    static const char* fragmentSource = R"(
        #version 300 es
        precision mediump float;
        uniform vec3 uColor;
        out vec4 fragColor;
        void main() {
            fragColor = vec4(uColor, 1.0);
        }
    )";

    GLuint vs = CompileShader(GL_VERTEX_SHADER, vertexSource);
    GLuint fs = CompileShader(GL_FRAGMENT_SHADER, fragmentSource);
    if (!vs || !fs) return 0;

    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint ok = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (ok != GL_TRUE) {
        char log[1024]{};
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        FQ_LOGE("Program link failed: %s", log);
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

struct EyeSwapchain {
    XrSwapchain handle{XR_NULL_HANDLE};
    XrSwapchain depthHandle{XR_NULL_HANDLE};
    std::vector<XrSwapchainImageOpenGLESKHR> depthImages;
    XrCompositionLayerDepthInfoKHR depthInfo{XR_TYPE_COMPOSITION_LAYER_DEPTH_INFO_KHR};
    int32_t width{0};
    int32_t height{0};
    std::vector<XrSwapchainImageOpenGLESKHR> images;
};

class FalloutQuestXr {
    fqstartup::Panel startup_;
public:
    explicit FalloutQuestXr(android_app* app) : app_(app) {
        SetFo3AndroidAppQ1860(app);
        vrSettingsPath_=std::string(app_->activity->internalDataPath)+"/vr-settings.cfg";
        vrSettings_.Load(vrSettingsPath_);
        gFo3PauseMenu.listFiles=PauseSaveList;
        auto& vr=gFo3PauseMenu.files.vr;
        vr.vrSettings=&vrSettings_;
        vr.saveVrSettings=[this]{return vrSettings_.Save(vrSettingsPath_);};
        vr.calibrateHeight=[this]{
            if(!heightTracking_.Calibrate(vrSettings_))return false;
            sneak_.Calibrate(vrSettings_.standing,sneakDown_);return true;
        };
        vr.resetHeight=[this]{
            if(!heightTracking_.ResetHeight(vrSettings_))return false;
            sneak_.Calibrate(vrSettings_.standing,sneakDown_);
            supportAnchor_.ready=false;spacewarpHistory_.Reset();return true;
        };
        gFo3PauseMenu.settingsAction=[](fo3title::Model::Action action){
            ApplyMenuSetting(gFo3PauseMenu.files,action);
        };
    }


    void DetachStartup(){startup_.Shutdown();}
    bool Initialize() {
        if(!startup_.Begin(app_->activity))return false;
        gFo3Title = fo3title::Model{};
        gFo3Title.vr=gFo3PauseMenu.files.vr;
        gFo3TitleInitialized = gFo3TitleMenuDown = false;
        FQ_LOGI("Q7.1 BOOT STEP: InitializeLoader");
        if (!InitializeLoader()) return false;
        FQ_LOGI("Q7.1 BOOT STEP: CreateInstance");
        if (!CreateInstance()) return false;
        FQ_LOGI("Q7.1 BOOT STEP: CreateSystem");
        if (!CreateSystem()) return false;
        FQ_LOGI("Q7.1 BOOT STEP: CreateEgl");
        if (!CreateEgl()) return false;
#ifdef FQ_ENABLE_VULKAN
        if(vulkanGameplay_) {
            uint32_t count=0;
            std::array<XrViewConfigurationView,2> config{{{XR_TYPE_VIEW_CONFIGURATION_VIEW},{XR_TYPE_VIEW_CONFIGURATION_VIEW}}};
            if(!CheckXr(xrEnumerateViewConfigurationViews(instance_,systemId_,XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
                2,&count,config.data()),"Vulkan view configuration")||count!=2)return false;
            const uint32_t width=uint32_t(std::max(config[0].recommendedImageRectWidth,config[1].recommendedImageRectWidth)*fqopaque::Options().scale);
            const uint32_t height=uint32_t(std::max(config[0].recommendedImageRectHeight,config[1].recommendedImageRectHeight)*fqopaque::Options().scale);
            if(!width||!height||width>std::min(config[0].maxImageRectWidth,config[1].maxImageRectWidth)||
               height>std::min(config[0].maxImageRectHeight,config[1].maxImageRectHeight))return false;
            for(auto& eye:eyes_){eye.width=int32_t(width);eye.height=int32_t(height);}
            if(!fqvk::InitializeWorldProbe(instance_,systemId_,width,height,app_->activity->internalDataPath))return false;
        }
#endif
        FQ_LOGI("Q7.1 BOOT STEP: CreateSession");
        if (!CreateSession()) return false;
        if(displayRefreshSupported_){
            PFN_xrVoidFunction fn=nullptr;
            if(XR_SUCCEEDED(xrGetInstanceProcAddr(instance_,"xrGetDisplayRefreshRateFB",&fn))&&fn)
                reinterpret_cast<PFN_xrGetDisplayRefreshRateFB>(fn)(session_,&displayRefreshRate_);
        }
        FQ_LOGI("Q7.1 BOOT STEP: CreateInputActions");
        if (!CreateInputActions()) return false;
        FQ_LOGI("Q7.1 BOOT STEP: CreateReferenceSpace");
        if (!CreateReferenceSpace()) return false;
        FQ_LOGI("Q7.1 BOOT STEP: CreateSwapchains");
        if (!CreateSwapchains()) return false;
        if(spacewarp_.Requested()&&spacewarp_.Backend()!=fqspacewarp::Api::None){
            std::optional<fqmotion::DriverBoundary> runtimeBoundary;
            if(!vulkanGameplay_)runtimeBoundary.emplace("resource-create",true);
            int64_t motionFormat=GL_RGBA16F,depthFormat=GL_DEPTH_COMPONENT24;
#ifdef FQ_ENABLE_VULKAN
            if(vulkanGameplay_){motionFormat=VK_FORMAT_R16G16B16A16_SFLOAT;depthFormat=VK_FORMAT_D32_SFLOAT;}
#endif
            uint32_t count=0;bool ready=false;
            if(XR_SUCCEEDED(xrEnumerateSwapchainFormats(session_,0,&count,nullptr))){
                std::vector<int64_t> formats(count);
                if(XR_SUCCEEDED(xrEnumerateSwapchainFormats(session_,count,&count,formats.data()))&&
                   std::find(formats.begin(),formats.end(),motionFormat)!=formats.end()&&
                   std::find(formats.begin(),formats.end(),depthFormat)!=formats.end())
                    ready=spacewarp_.Create(instance_,systemId_,session_,motionFormat,depthFormat);
            }
            FQ_LOGI("FQ SPACEWARP resources backend=%s ready=%d size0=%ux%u size1=%ux%u motionFormat=%lld depthFormat=%lld samples=1 submissionMotionYScale=%.0f",vulkanGameplay_?"Vulkan":"GLES",ready,
                spacewarp_.Eye(0).width,spacewarp_.Eye(0).height,spacewarp_.Eye(1).width,spacewarp_.Eye(1).height,(long long)motionFormat,(long long)depthFormat,spacewarp_.SubmissionMotionYScale());
#ifdef FQ_ENABLE_VULKAN
            if(vulkanGameplay_){
                std::array<fqvk::MotionSwapchainTarget,2> targets{};
                for(unsigned i=0;i<2;++i){const auto& t=spacewarp_.Eye(i);targets[i]={t.motion,t.depth,t.width,t.height};}
                spacewarpProducerReady_=ready&&fqvk::InitializeSpacewarp(targets);
            }
            else
#endif
            spacewarpProducerReady_=ready&&InitializeSpacewarpProducer();
            fqmotion::requested=false; // Deformation snapshots begin only in an eligible world frame.
            FQ_LOGI("FQ SPACEWARP producer backend=%s ready=%d mode=%s error=%s",vulkanGameplay_?"Vulkan":"GLES",spacewarpProducerReady_,spacewarpSynthesisRequested_?"on":spacewarpVisualize_?"visualize":"validate",spacewarpGles_.Error().c_str());
        }
#ifdef FQ_ENABLE_VULKAN
        if(vulkanProbeRequested_&&!vulkanGameplay_)
            fqvk::InitializeWorldProbe(instance_,systemId_,eyes_[0].width,eyes_[0].height,app_->activity->internalDataPath);
#endif
        FQ_LOGI("Q7.1 BOOT STEP: CreateSceneRenderer");
        if (!CreateSceneRenderer()) return false;

        FQ_LOGI("Q7.15 MOVEMENT: base=%.1f runMult=%.2f noWeaponMult=%.2f unitsPerMetre=%.1f fullStick=%.3fm/s radialAnalog=1",
                FO3_MOVE_BASE_SPEED_Q715, FO3_MOVE_RUN_MULT_Q715,
                FO3_MOVE_NO_WEAPON_MULT_Q715, FO3_UNITS_PER_METRE_Q715,
                MOVE_SPEED_METRES_PER_SECOND);
#ifdef FQ_ENABLE_VULKAN
        if(vulkanGameplay_)fqvk::PrewarmPipelines();
#endif
        FQ_LOGI("Q7.1 READY: Q6K runtime + isolated right-trigger door probe");
        return true;
    }

    void Run() {
        while (!exitRequested_ && !app_->destroyRequested) {
            ProcessAndroidEvents();
            ProcessXrEvents();
            if(startup_.Game())fo3audio::Context(Fo3AudioCell(), sessionState_ == XR_SESSION_STATE_FOCUSED, Fo3PlayerInCombat());
            // Keep stop/export responsive when the headset is removed or XR stops.
            // File I/O happens between measured frames.
            fqperf::Control();
            if (sessionRunning_) RenderFrame();
            else {
                // STOPPING still drains cancellation and the deferred safe save.
                PumpFo3ResidentWorkflow(false);FlushFo3DeferredPlayerState();
            }
        }
    }

    void Shutdown() {
        vrSettings_.Save(vrSettingsPath_);
        gFo3PauseMenu.files.vr={};gFo3Title.vr={};gFo3PauseMenu.settingsAction={};
        // Explicit even when initialization never created either framebuffer.
        // UI, canonical session and GL ownership caches must still be alive.
        if(!ShutdownFo3ResidentWorkflow()){
            FQ_LOGE("Resident shutdown could not drain; retaining GL context and blocking save");
            return;
        }
        FlushFo3PlayerState();
        fo3addonrenderer::Shutdown();
        fo3worldfx::Shutdown();
        fo3titleprojector::projector.Stop(true);
        ShutdownFo3LoadingVr();
        fo3pipui::Shutdown();ResetFo3Pipboy();fo3lockui::Shutdown();fo3terminalui::Shutdown();CancelFo3Lockpick();CancelFo3Terminal();
        fo3notifyui::Shutdown();
        startup_.Shutdown();
        fo3barterui::Shutdown();fo3dialogueui::Shutdown();fo3titleui::Shutdown();ShutdownFo3Vats();fo3menuui::Shutdown();
         fo3levelui::Shutdown();fo3xpui::Shutdown();fo3pauseui::Shutdown();fo3perfui::Shutdown();fo3compassui::Shutdown();fo3sneakui::Shutdown();fo3blinkui::Shutdown();fo3bloodui::Shutdown();gPlayerSeat.Reset();
        gFo3PauseMenu.Close();gFo3PauseOpen=false;
         EndFo3Dialogue("renderer shutdown");
        fo3lootui::Shutdown();
        fo3hudrenderer::Shutdown();
        fqmotion::requested=false;fqmotion::eye={};spacewarpGles_.Shutdown();
#ifdef FQ_ENABLE_VULKAN
        if(vulkanGameplay_)fqvk::ShutdownSpacewarp();
#endif
        spacewarp_.Destroy();spacewarpHistory_.Reset();
        // Explicit session ownership: teardown must also run when initialisation
        // failed before either wrapper framebuffer was allocated.
        if(!ShutdownFo3SceneGpu())return;
        if (sessionRunning_) {
            xrEndSession(session_);
            sessionRunning_ = false;
        }

        if (program_) glDeleteProgram(program_);
        if (vbo_) glDeleteBuffers(1, &vbo_);
        if (vao_) glDeleteVertexArrays(1, &vao_);
        if (framebuffer_) glDeleteFramebuffers(1, &framebuffer_);
        if (depthFramebuffer_) glDeleteFramebuffers(1, &depthFramebuffer_);

        for (XrSpace space : handSpaces_) {
            if (space != XR_NULL_HANDLE) xrDestroySpace(space);
        }
        for (XrSpace space : gripHandSpaces_) {
            if (space != XR_NULL_HANDLE) xrDestroySpace(space);
        }
        for (auto& eye : eyes_) {
            if (eye.depthHandle != XR_NULL_HANDLE) xrDestroySwapchain(eye.depthHandle);
            if (eye.handle != XR_NULL_HANDLE) xrDestroySwapchain(eye.handle);
        }
#ifdef FQ_ENABLE_VULKAN
        fqvk::DestroyGameplaySwapchain();
#endif
        if (scratchColor_) glDeleteTextures(1,&scratchColor_);
        if (floorSpace_ != XR_NULL_HANDLE) xrDestroySpace(floorSpace_);
        if (localSpace_ != XR_NULL_HANDLE) xrDestroySpace(localSpace_);
        if (session_ != XR_NULL_HANDLE) xrDestroySession(session_);
        if (actionSet_ != XR_NULL_HANDLE) xrDestroyActionSet(actionSet_);
#ifdef FQ_ENABLE_VULKAN
        fqvk::ShutdownWorldProbe();
#endif
        if (instance_ != XR_NULL_HANDLE) xrDestroyInstance(instance_);

        if (eglDisplay_ != EGL_NO_DISPLAY) {
            eglMakeCurrent(eglDisplay_, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
            if (eglContext_ != EGL_NO_CONTEXT) eglDestroyContext(eglDisplay_, eglContext_);
            if (eglSurface_ != EGL_NO_SURFACE) eglDestroySurface(eglDisplay_, eglSurface_);
            eglTerminate(eglDisplay_);
        }
    }

private:
    bool InitializeLoader() {
        PFN_xrVoidFunction fn = nullptr;
        if (!CheckXr(xrGetInstanceProcAddr(XR_NULL_HANDLE, "xrInitializeLoaderKHR", &fn),
                     "xrGetInstanceProcAddr(xrInitializeLoaderKHR)")) return false;
        auto initializeLoader = reinterpret_cast<PFN_xrInitializeLoaderKHR>(fn);
        if (!initializeLoader) return false;

        XrLoaderInitInfoAndroidKHR info{XR_TYPE_LOADER_INIT_INFO_ANDROID_KHR};
        info.applicationVM = app_->activity->vm;
        info.applicationContext = app_->activity->clazz;
        return CheckXr(initializeLoader(reinterpret_cast<XrLoaderInitInfoBaseHeaderKHR*>(&info)),
                       "xrInitializeLoaderKHR");
    }

    bool CreateInstance() {
        std::vector<const char*> extensions{
            XR_KHR_ANDROID_CREATE_INSTANCE_EXTENSION_NAME,
            XR_KHR_OPENGL_ES_ENABLE_EXTENSION_NAME,
        };

        uint32_t extensionCount = 0;
        if (!CheckXr(xrEnumerateInstanceExtensionProperties(nullptr, 0, &extensionCount, nullptr),
                     "xrEnumerateInstanceExtensionProperties(count)")) return false;
        std::vector<XrExtensionProperties> available(extensionCount, {XR_TYPE_EXTENSION_PROPERTIES});
        if (!CheckXr(xrEnumerateInstanceExtensionProperties(nullptr, extensionCount, &extensionCount, available.data()),
                     "xrEnumerateInstanceExtensionProperties")) return false;
        char spacewarpRequest[PROP_VALUE_MAX]{};
        __system_property_get("debug.falloutquest.spacewarp",spacewarpRequest);
        const auto spacewarpMode=fqspacewarp::SelectMode(spacewarpRequest);
        fqmotion::reportBoundary=[](const char* label,uint32_t mask){FQ_LOGI("FQ SPACEWARP boundary=%s samplerChanges=0x%X",label?label:"unknown",mask);};
        spacewarpVisualize_=spacewarpMode==fqspacewarp::Mode::Visualize;
        spacewarpSynthesisRequested_=spacewarpMode==fqspacewarp::Mode::Synthesis;
        const bool requestSpacewarp=spacewarpMode!=fqspacewarp::Mode::Off;
        if(const char* extension=spacewarp_.Negotiate(requestSpacewarp,available))extensions.push_back(extension);
        FQ_LOGI("FQ SPACEWARP capability requested=%d api=%s synthesisRequested=%d default=on scope=all-scenes",
            requestSpacewarp,spacewarp_.Backend()==fqspacewarp::Api::EXT?"EXT":spacewarp_.Backend()==fqspacewarp::Api::FB?"FB":"unavailable",spacewarpSynthesisRequested_);
        for (const auto& extension : available) {
            if(std::strcmp(extension.extensionName,XR_FB_DISPLAY_REFRESH_RATE_EXTENSION_NAME)==0){
                displayRefreshSupported_=true;extensions.push_back(XR_FB_DISPLAY_REFRESH_RATE_EXTENSION_NAME);
            }
            if (std::strcmp(extension.extensionName, XR_KHR_COMPOSITION_LAYER_DEPTH_EXTENSION_NAME) == 0) {
                depthSubmissionEnabled_ = true;
                extensions.push_back(XR_KHR_COMPOSITION_LAYER_DEPTH_EXTENSION_NAME);
            }
        }
#ifdef FQ_ENABLE_VULKAN
        char probe[PROP_VALUE_MAX]{},selection[PROP_VALUE_MAX]{};
#ifndef NDEBUG
        __system_property_get("debug.falloutquest.vulkan_probe",probe);
#endif
        __system_property_get("debug.falloutquest.renderer",selection);
        vulkanGameplay_=fqrender::SelectVulkan(selection);
        const bool wantVulkan=vulkanGameplay_||std::atoi(probe)==1;
        if(wantVulkan)for(const auto& extension:available)
            if(!std::strcmp(extension.extensionName,XR_KHR_VULKAN_ENABLE2_EXTENSION_NAME)) {
                vulkanProbeRequested_=true;
                extensions.push_back(XR_KHR_VULKAN_ENABLE2_EXTENSION_NAME);
            }
        if(wantVulkan&&!vulkanProbeRequested_) {
            FQ_LOGE("FQVK requested backend unavailable: OpenXR enable2 absent; fallback=none");
            if(vulkanGameplay_)return false;
        }
        FQ_LOGI("FQ RENDERER requested=%s selected=%s experimental=%d sceneSubmission=%s",
            selection[0]?selection:"vulkan",vulkanGameplay_?"vulkan":"gles",vulkanGameplay_,vulkanGameplay_?"cpu-commands":"gles");
#endif
#if !defined(FQ_ENABLE_VULKAN) && !defined(NDEBUG)
        char selection[PROP_VALUE_MAX]{};__system_property_get("debug.falloutquest.renderer",selection);
        if(!std::strcmp(selection,"vulkan")) {
            FQ_LOGE("FQ RENDERER requested=vulkan unavailable=Vulkan-not-built fallback=none");return false;
        }
#endif
        if(vulkanGameplay_)extensions.erase(std::remove_if(extensions.begin(),extensions.end(),[](const char* name){
            return !std::strcmp(name,XR_KHR_OPENGL_ES_ENABLE_EXTENSION_NAME);
        }),extensions.end());
        if(vulkanGameplay_&&spacewarpVisualize_){
            spacewarpVisualize_=false;
            FQ_LOGI("FQ SPACEWARP Vulkan visualize uses validation/logs; colour overlay is GLES-only");
        }
        FQ_LOGI("XR compositor depth extension enabled=%d", depthSubmissionEnabled_);

        XrInstanceCreateInfoAndroidKHR androidInfo{XR_TYPE_INSTANCE_CREATE_INFO_ANDROID_KHR};
        androidInfo.applicationVM = app_->activity->vm;
        androidInfo.applicationActivity = app_->activity->clazz;

        XrInstanceCreateInfo info{XR_TYPE_INSTANCE_CREATE_INFO};
        info.next = &androidInfo;
        std::strncpy(info.applicationInfo.applicationName, "FalloutQuest", XR_MAX_APPLICATION_NAME_SIZE - 1);
        info.applicationInfo.applicationVersion = 4;
        std::strncpy(info.applicationInfo.engineName, "FalloutQuestNative", XR_MAX_ENGINE_NAME_SIZE - 1);
        info.applicationInfo.engineVersion = 1;
        info.applicationInfo.apiVersion = XR_MAKE_VERSION(1, 0, 0);
        info.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
        info.enabledExtensionNames = extensions.data();

        if (!CheckXr(xrCreateInstance(&info, &instance_), "xrCreateInstance")) return false;

        XrInstanceProperties props{XR_TYPE_INSTANCE_PROPERTIES};
        if (CheckXr(xrGetInstanceProperties(instance_, &props), "xrGetInstanceProperties")) {
            FQ_LOGI("OpenXR runtime: %s", props.runtimeName);
        }
        return true;
    }

    bool CreateSystem() {
        XrSystemGetInfo info{XR_TYPE_SYSTEM_GET_INFO};
        info.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
        return CheckXr(xrGetSystem(instance_, &info, &systemId_), "xrGetSystem");
    }

    bool CreateEgl() {
#ifdef FQ_ENABLE_VULKAN
        if(vulkanGameplay_) {
            fqrender::nativeOnly=true;fqgl::Reset();
#ifdef FQ_OPTIMIZED_PROFILE
            FQ_LOGI("FQ BUILD CONFIG: source=%s variant=profile nativeOptimisation=O2 debugDiagnostics=enabled",FQ_SOURCE_COMMIT);
#else
            FQ_LOGI("FQ BUILD CONFIG: source=%s variant=debug nativeOptimisation=default debugDiagnostics=enabled",FQ_SOURCE_COMMIT);
#endif
            FQ_LOGI("FQ RENDERER preparation=CPU session=Vulkan eglContext=none glesResources=none");
            return true;
        }
#endif
        fqrender::nativeOnly=false;
        PFN_xrVoidFunction fn = nullptr;
        if (!CheckXr(xrGetInstanceProcAddr(instance_, "xrGetOpenGLESGraphicsRequirementsKHR", &fn),
                     "xrGetInstanceProcAddr(xrGetOpenGLESGraphicsRequirementsKHR)")) return false;
        auto getRequirements = reinterpret_cast<PFN_xrGetOpenGLESGraphicsRequirementsKHR>(fn);
        XrGraphicsRequirementsOpenGLESKHR requirements{XR_TYPE_GRAPHICS_REQUIREMENTS_OPENGL_ES_KHR};
        if (!CheckXr(getRequirements(instance_, systemId_, &requirements),
                     "xrGetOpenGLESGraphicsRequirementsKHR")) return false;

        eglDisplay_ = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        if (eglDisplay_ == EGL_NO_DISPLAY) return false;
        EGLint major = 0, minor = 0;
        if (!eglInitialize(eglDisplay_, &major, &minor)) return false;
        eglBindAPI(EGL_OPENGL_ES_API);

        const EGLint configAttribs[] = {
            EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT_KHR,
            EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
            EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
            EGL_NONE
        };
        EGLint configCount = 0;
        if (!eglChooseConfig(eglDisplay_, configAttribs, &eglConfig_, 1, &configCount) || configCount < 1) return false;

        const EGLint contextAttribs[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
        eglContext_ = eglCreateContext(eglDisplay_, eglConfig_, EGL_NO_CONTEXT, contextAttribs);
        if (eglContext_ == EGL_NO_CONTEXT) return false;

        const EGLint pbufferAttribs[] = {EGL_WIDTH, 16, EGL_HEIGHT, 16, EGL_NONE};
        eglSurface_ = eglCreatePbufferSurface(eglDisplay_, eglConfig_, pbufferAttribs);
        if (eglSurface_ == EGL_NO_SURFACE) return false;
        if (!eglMakeCurrent(eglDisplay_, eglSurface_, eglSurface_, eglContext_)) return false;

        fqgl::Reset();
#ifdef FQ_OPTIMIZED_PROFILE
#if defined(NDEBUG) || !defined(__OPTIMIZE__)
#error "Profile requires native optimisation without disabling debug diagnostics"
#endif
        FQ_LOGI("FQ BUILD CONFIG: source=%s variant=profile nativeOptimisation=O2 debugDiagnostics=enabled",FQ_SOURCE_COMMIT);
#else
        FQ_LOGI("FQ BUILD CONFIG: source=%s variant=debug nativeOptimisation=default debugDiagnostics=enabled",FQ_SOURCE_COMMIT);
#endif
        FQ_LOGI("Quest stereo: sequential eyes, cached batches; diagnostics fastMaterial=%d renderScale=%.2f", fqopaque::Options().fastMaterial, fqopaque::Options().scale);
        FQ_LOGI("OpenGL ES renderer: %s", reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
        return true;
    }

    bool CreateSession() {
#ifdef FQ_ENABLE_VULKAN
        if(vulkanGameplay_) {
            XrGraphicsBindingVulkan2KHR binding{XR_TYPE_GRAPHICS_BINDING_VULKAN2_KHR};
            if(!fqvk::GameplayBinding(binding))return false;
            XrSessionCreateInfo info{XR_TYPE_SESSION_CREATE_INFO};info.next=&binding;info.systemId=systemId_;
            return CheckXr(xrCreateSession(instance_,&info,&session_),"xrCreateSession(Vulkan)");
        }
#endif
        FQ_LOGI("FQ RENDERER session=GLES presentation=GLES");
        XrGraphicsBindingOpenGLESAndroidKHR binding{XR_TYPE_GRAPHICS_BINDING_OPENGL_ES_ANDROID_KHR};
        binding.display = eglDisplay_;
        binding.config = eglConfig_;
        binding.context = eglContext_;

        XrSessionCreateInfo info{XR_TYPE_SESSION_CREATE_INFO};
        info.next = &binding;
        info.systemId = systemId_;
        return CheckXr(xrCreateSession(instance_, &info, &session_), "xrCreateSession");
    }

    bool CreateAction(const char* name, const char* localizedName, XrActionType type,
                      uint32_t subactionCount, const XrPath* subactionPaths, XrAction* action) {
        XrActionCreateInfo info{XR_TYPE_ACTION_CREATE_INFO};
        info.actionType = type;
        std::strncpy(info.actionName, name, XR_MAX_ACTION_NAME_SIZE - 1);
        std::strncpy(info.localizedActionName, localizedName, XR_MAX_LOCALIZED_ACTION_NAME_SIZE - 1);
        info.countSubactionPaths = subactionCount;
        info.subactionPaths = subactionPaths;
        return CheckXr(xrCreateAction(actionSet_, &info, action), "xrCreateAction");
    }

    bool Path(const char* text, XrPath* path) {
        return CheckXr(xrStringToPath(instance_, text, path), text);
    }

    bool CreateInputActions() {
        if (!Path("/user/hand/left", &handPaths_[0]) ||
            !Path("/user/hand/right", &handPaths_[1])) return false;

        XrActionSetCreateInfo setInfo{XR_TYPE_ACTION_SET_CREATE_INFO};
        std::strncpy(setInfo.actionSetName, "gameplay", XR_MAX_ACTION_NAME_SIZE - 1);
        std::strncpy(setInfo.localizedActionSetName, "Gameplay", XR_MAX_LOCALIZED_ACTION_NAME_SIZE - 1);
        setInfo.priority = 0;
        if (!CheckXr(xrCreateActionSet(instance_, &setInfo, &actionSet_), "xrCreateActionSet")) return false;

        if (!CreateAction("hand_pose", "Hand Aim Pose", XR_ACTION_TYPE_POSE_INPUT,
                          2, handPaths_.data(), &poseAction_)) return false;
        // Q21.6: keep aim pose for pointing/interactions, but track the
        // controller grip pose separately for anatomical hand/body placement.
        if (!CreateAction("hand_grip_pose", "Hand Grip Pose", XR_ACTION_TYPE_POSE_INPUT,
                          2, handPaths_.data(), &gripPoseAction_)) return false;
        if (!CreateAction("move_x", "Move X", XR_ACTION_TYPE_FLOAT_INPUT,
                          1, &handPaths_[0], &moveXAction_)) return false;
        if (!CreateAction("move_y", "Move Y", XR_ACTION_TYPE_FLOAT_INPUT,
                          1, &handPaths_[0], &moveYAction_)) return false;
        if (!CreateAction("turn_x", "Turn X", XR_ACTION_TYPE_FLOAT_INPUT,
                          1, &handPaths_[1], &turnXAction_)) return false;
        if (!CreateAction("loot_scroll_y", "Loot Scroll", XR_ACTION_TYPE_FLOAT_INPUT,
                          1, &handPaths_[1], &lootScrollAction_)) return false;
        if(!CreateAction("pipboy_expand","Enlarge Pip-Boy",XR_ACTION_TYPE_BOOLEAN_INPUT,1,&handPaths_[0],&pipExpandAction_))return false;
        if(!CreateAction("sneak_toggle","Sneak",XR_ACTION_TYPE_BOOLEAN_INPUT,1,&handPaths_[1],&sneakAction_))return false;
        if (!CreateAction("activate_q160", "Activate", XR_ACTION_TYPE_BOOLEAN_INPUT,
                          1, &handPaths_[1], &activateAction_)) return false;

        if (!CreateAction("weapon_haptic", "Weapon Haptics", XR_ACTION_TYPE_VIBRATION_OUTPUT,
                          2, handPaths_.data(), &weaponHapticAction_)) return false;
        if (!CreateAction("pause_menu", "Pause Menu", XR_ACTION_TYPE_BOOLEAN_INPUT,
                          1, &handPaths_[0], &pauseAction_)) return false;
        if (!CreateAction("pipboy_back", "Pip-Boy Back", XR_ACTION_TYPE_BOOLEAN_INPUT,
                          1, &handPaths_[1], &pipBackAction_)) return false;

        if(!CreateAction("pipboy_secondary","Pip-Boy Repair / Light",XR_ACTION_TYPE_BOOLEAN_INPUT,1,&handPaths_[0],&pipYAction_))return false;
        if(!CreateAction("barter_confirm", "Accept Trade", XR_ACTION_TYPE_BOOLEAN_INPUT,1,&handPaths_[0],&barterConfirmAction_))return false;

        // Q24.0 cleanup: controller triggers are gameplay input, not renderer
        // test controls. Keep one two-hand action for authored finger pose.
        if (!CreateAction("finger_trigger", "Finger Trigger",
                          XR_ACTION_TYPE_FLOAT_INPUT,
                          2, handPaths_.data(),
                          &fingerTriggerAction_)) return false;
        if (!CreateAction("finger_grip", "Finger Grip",
                          XR_ACTION_TYPE_FLOAT_INPUT,
                          2, handPaths_.data(),
                          &fingerGripAction_)) return false;
        if (!CreateAction("finger_trigger_touch", "Trigger Finger Touch",
                          XR_ACTION_TYPE_BOOLEAN_INPUT,
                          2, handPaths_.data(),
                          &fingerTriggerTouchAction_)) return false;
        if (!CreateAction("finger_thumb_contact", "Thumb Contact",
                          XR_ACTION_TYPE_BOOLEAN_INPUT,
                          2, handPaths_.data(),
                          &fingerThumbContactAction_)) return false;

        XrPath profile = XR_NULL_PATH;
        XrPath leftAim = XR_NULL_PATH;
        XrPath rightAim = XR_NULL_PATH;
        XrPath leftGrip = XR_NULL_PATH;
        XrPath rightGrip = XR_NULL_PATH;
        XrPath leftStickX = XR_NULL_PATH;
        XrPath leftStickY = XR_NULL_PATH;
        XrPath rightStickX = XR_NULL_PATH;
        XrPath rightStickY = XR_NULL_PATH;
        XrPath leftStickClick = XR_NULL_PATH;
        XrPath rightStickClick = XR_NULL_PATH;
        XrPath rightA = XR_NULL_PATH;
        XrPath leftX = XR_NULL_PATH, leftY = XR_NULL_PATH;
        XrPath rightB = XR_NULL_PATH;
        XrPath leftMenu = XR_NULL_PATH;
        XrPath leftTriggerValue = XR_NULL_PATH;
        XrPath rightTriggerValue = XR_NULL_PATH;
        XrPath leftSqueezeValue = XR_NULL_PATH;
        XrPath rightSqueezeValue = XR_NULL_PATH;
        XrPath leftTriggerTouch = XR_NULL_PATH;
        XrPath rightTriggerTouch = XR_NULL_PATH;
        XrPath leftThumbstickTouch = XR_NULL_PATH;
        XrPath rightThumbstickTouch = XR_NULL_PATH;
        XrPath leftThumbrestTouch = XR_NULL_PATH;
        XrPath rightThumbrestTouch = XR_NULL_PATH;
        XrPath leftXTouch = XR_NULL_PATH;
        XrPath leftYTouch = XR_NULL_PATH;
        XrPath rightATouch = XR_NULL_PATH;
        XrPath rightBTouch = XR_NULL_PATH;
        if (!Path("/interaction_profiles/oculus/touch_controller", &profile) ||
            !Path("/user/hand/left/input/aim/pose", &leftAim) ||
            !Path("/user/hand/right/input/aim/pose", &rightAim) ||
            !Path("/user/hand/left/input/grip/pose", &leftGrip) ||
            !Path("/user/hand/right/input/grip/pose", &rightGrip) ||
            !Path("/user/hand/left/input/thumbstick/x", &leftStickX) ||
            !Path("/user/hand/left/input/thumbstick/y", &leftStickY) ||
            !Path("/user/hand/right/input/thumbstick/x", &rightStickX) ||
            !Path("/user/hand/right/input/thumbstick/y", &rightStickY) ||
            !Path("/user/hand/left/input/thumbstick/click", &leftStickClick) ||
            !Path("/user/hand/right/input/thumbstick/click", &rightStickClick) ||
            !Path("/user/hand/left/input/x/click", &leftX) ||
            !Path("/user/hand/left/input/y/click", &leftY) ||
            !Path("/user/hand/right/input/a/click", &rightA) ||
            !Path("/user/hand/right/input/b/click", &rightB) ||
            !Path("/user/hand/left/input/menu/click", &leftMenu) ||
            !Path("/user/hand/left/input/trigger/value", &leftTriggerValue) ||
            !Path("/user/hand/right/input/trigger/value", &rightTriggerValue) ||
            !Path("/user/hand/left/input/squeeze/value", &leftSqueezeValue) ||
            !Path("/user/hand/right/input/squeeze/value", &rightSqueezeValue) ||
            !Path("/user/hand/left/input/trigger/touch", &leftTriggerTouch) ||
            !Path("/user/hand/right/input/trigger/touch", &rightTriggerTouch) ||
            !Path("/user/hand/left/input/thumbstick/touch", &leftThumbstickTouch) ||
            !Path("/user/hand/right/input/thumbstick/touch", &rightThumbstickTouch) ||
            !Path("/user/hand/left/input/thumbrest/touch", &leftThumbrestTouch) ||
            !Path("/user/hand/right/input/thumbrest/touch", &rightThumbrestTouch) ||
            !Path("/user/hand/left/input/x/touch", &leftXTouch) ||
            !Path("/user/hand/left/input/y/touch", &leftYTouch) ||
            !Path("/user/hand/right/input/a/touch", &rightATouch) ||
            !Path("/user/hand/right/input/b/touch", &rightBTouch)) return false;

        XrPath leftHaptic=XR_NULL_PATH,rightHaptic=XR_NULL_PATH;
        if(!Path("/user/hand/left/output/haptic",&leftHaptic)||!Path("/user/hand/right/output/haptic",&rightHaptic))return false;
        const std::array<XrActionSuggestedBinding, 31> bindings{{
            {weaponHapticAction_,leftHaptic}, {weaponHapticAction_,rightHaptic},
            {poseAction_, leftAim},
            {poseAction_, rightAim},
            {gripPoseAction_, leftGrip},
            {gripPoseAction_, rightGrip},
            {moveXAction_, leftStickX},
            {moveYAction_, leftStickY},
            {turnXAction_, rightStickX},
            {pipExpandAction_, leftStickClick},
            {sneakAction_, rightStickClick},
            {lootScrollAction_, rightStickY},
            {activateAction_, rightA},
            {barterConfirmAction_,leftX},
            {pipYAction_,leftY},
            {pipBackAction_, rightB},
            {pauseAction_, leftMenu},
            {fingerTriggerAction_, leftTriggerValue},
            {fingerTriggerAction_, rightTriggerValue},
            {fingerGripAction_, leftSqueezeValue},
            {fingerGripAction_, rightSqueezeValue},
            {fingerTriggerTouchAction_, leftTriggerTouch},
            {fingerTriggerTouchAction_, rightTriggerTouch},
            {fingerThumbContactAction_, leftThumbstickTouch},
            {fingerThumbContactAction_, rightThumbstickTouch},
            {fingerThumbContactAction_, leftThumbrestTouch},
            {fingerThumbContactAction_, rightThumbrestTouch},
            {fingerThumbContactAction_, leftXTouch},
            {fingerThumbContactAction_, leftYTouch},
            {fingerThumbContactAction_, rightATouch},
            {fingerThumbContactAction_, rightBTouch},
        }};        XrInteractionProfileSuggestedBinding suggested{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
        suggested.interactionProfile = profile;
        suggested.countSuggestedBindings = static_cast<uint32_t>(bindings.size());
        suggested.suggestedBindings = bindings.data();
        if (!CheckXr(xrSuggestInteractionProfileBindings(instance_, &suggested),
                     "xrSuggestInteractionProfileBindings(Touch)")) return false;

        for (uint32_t hand = 0; hand < 2; ++hand) {
            XrActionSpaceCreateInfo spaceInfo{XR_TYPE_ACTION_SPACE_CREATE_INFO};
            spaceInfo.action = poseAction_;
            spaceInfo.subactionPath = handPaths_[hand];
            spaceInfo.poseInActionSpace.orientation.w = 1.0f;
            if (!CheckXr(xrCreateActionSpace(session_, &spaceInfo, &handSpaces_[hand]),
                         "xrCreateActionSpace(aimHand)")) return false;

            spaceInfo.action = gripPoseAction_;
            if (!CheckXr(xrCreateActionSpace(session_, &spaceInfo, &gripHandSpaces_[hand]),
                         "xrCreateActionSpace(gripHand)")) return false;
        }

        XrSessionActionSetsAttachInfo attach{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};
        attach.countActionSets = 1;
        attach.actionSets = &actionSet_;
        if (!CheckXr(xrAttachSessionActionSets(session_, &attach), "xrAttachSessionActionSets")) return false;

        FQ_LOGI("Q24.0 Touch bindings attached: gameplay controls + trigger/squeeze/capacitive finger pose; renderer test buttons retired");
        return true;
    }

    bool CreateReferenceSpace() {
        XrReferenceSpaceCreateInfo info{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
        info.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
        info.poseInReferenceSpace.orientation.w = 1.0f;
        if(!CheckXr(xrCreateReferenceSpace(session_, &info, &localSpace_), "xrCreateReferenceSpace"))return false;
        // Keep LOCAL for room-scale origin/yaw. Locate STAGE inside it solely
        // for the runtime's physical floor; older runtimes retain calibration.
        info.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_STAGE;
        const auto floorResult=xrCreateReferenceSpace(session_,&info,&floorSpace_);
        if(XR_FAILED(floorResult))floorSpace_=XR_NULL_HANDLE;
        FQ_LOGI("VR HEIGHT floorReference=%s",floorSpace_!=XR_NULL_HANDLE?"STAGE":"calibrated-LOCAL");
        return true;
    }

    bool CreateSwapchains() {
        uint32_t viewCount = 0;
        if (!CheckXr(xrEnumerateViewConfigurationViews(instance_, systemId_,
                        XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 0, &viewCount, nullptr),
                     "xrEnumerateViewConfigurationViews(count)")) return false;
        if (viewCount != 2) return false;

        std::array<XrViewConfigurationView, 2> configViews{
            XrViewConfigurationView{XR_TYPE_VIEW_CONFIGURATION_VIEW},
            XrViewConfigurationView{XR_TYPE_VIEW_CONFIGURATION_VIEW}
        };
        if (!CheckXr(xrEnumerateViewConfigurationViews(instance_, systemId_,
                        XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, viewCount, &viewCount,
                        configViews.data()), "xrEnumerateViewConfigurationViews")) return false;

        const uint32_t q2060RecommendedSamples =
            std::min(configViews[0].recommendedSwapchainSampleCount,
                     configViews[1].recommendedSwapchainSampleCount);
        const uint32_t q2060MaxSamples =
            std::min(configViews[0].maxSwapchainSampleCount,
                     configViews[1].maxSwapchainSampleCount);
        Q2060SetOpenXrSampleInfo(q2060RecommendedSamples, q2060MaxSamples);

#ifdef FQ_ENABLE_VULKAN
        if(vulkanGameplay_) {
            if(!fqvk::CreateGameplaySwapchain(session_,depthSubmissionEnabled_))return false;
            vulkanSwapchainsReady_=true;
            // Transitional GLES submission target only. It is never submitted to OpenXR.
            glGenTextures(1,&scratchColor_);glBindTexture(GL_TEXTURE_2D,scratchColor_);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,eyes_[0].width,eyes_[0].height,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            // Quest is opaque; query the common blend modes below for both backends.
        } else
#endif
        {
        uint32_t formatCount = 0;
        if (!CheckXr(xrEnumerateSwapchainFormats(session_, 0, &formatCount, nullptr),
                     "xrEnumerateSwapchainFormats(count)")) return false;
        std::vector<int64_t> formats(formatCount);
        if (!CheckXr(xrEnumerateSwapchainFormats(session_, formatCount, &formatCount, formats.data()),
                     "xrEnumerateSwapchainFormats")) return false;

        // Q20.4d PC-code -> OpenXR-linear output parity:
        // Fallout's captured final pass writes numeric display-code values to an
        // X8R8G8B8 target with sRGB write disabled. Prefer a linear UNORM
        // OpenXR swapchain here so Quest does not apply an additional hardware
        // linear->sRGB encode to those already-final numeric values.
        int64_t chosenFormat = formats.empty() ? 0 : formats.front();
        bool q204cHaveRgba8 = false;
        bool q204cHaveSrgb8 = false;
        for (int64_t format : formats) {
            if (format == GL_RGBA8) q204cHaveRgba8 = true;
            if (format == GL_SRGB8_ALPHA8) q204cHaveSrgb8 = true;
        }
        if (q204cHaveRgba8) {
            chosenFormat = GL_RGBA8;
        } else if (q204cHaveSrgb8) {
            chosenFormat = GL_SRGB8_ALPHA8;
        }
        if (!chosenFormat) return false;
        FQ_LOGI("Q20.4D OUTPUT DOMAIN: chosen=0x%llX rgba8Available=%d srgb8Available=%d preference=GL_RGBA8_LINEAR_UNORM pcTarget=X8R8G8B8 pcSrgbWrite=0 postPcCodeToLinear=1",
                static_cast<unsigned long long>(chosenFormat),
                q204cHaveRgba8 ? 1 : 0, q204cHaveSrgb8 ? 1 : 0);

        depthSubmissionEnabled_ = depthSubmissionEnabled_ &&
            std::find(formats.begin(), formats.end(), int64_t{GL_DEPTH_COMPONENT24}) != formats.end();
        FQ_LOGI("XR compositor depth format DEPTH_COMPONENT24 available=%d", depthSubmissionEnabled_);

        for (uint32_t i = 0; i < 2; ++i) {
            EyeSwapchain& eye = eyes_[i];
            eye.width = static_cast<int32_t>(configViews[i].recommendedImageRectWidth * fqopaque::Options().scale);
            eye.height = static_cast<int32_t>(configViews[i].recommendedImageRectHeight * fqopaque::Options().scale);

            XrSwapchainCreateInfo info{XR_TYPE_SWAPCHAIN_CREATE_INFO};
            info.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT;
            info.format = chosenFormat;
            info.sampleCount = 1;
            info.width = eye.width;
            info.height = eye.height;
            info.faceCount = 1;
            info.arraySize = 1;
            info.mipCount = 1;
            if (!CheckXr(xrCreateSwapchain(session_, &info, &eye.handle), "xrCreateSwapchain")) return false;

            uint32_t imageCount = 0;
            if (!CheckXr(xrEnumerateSwapchainImages(eye.handle, 0, &imageCount, nullptr),
                         "xrEnumerateSwapchainImages(count)")) return false;
            eye.images.resize(imageCount);
            for (auto& image : eye.images) image = {XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_ES_KHR};
            if (!CheckXr(xrEnumerateSwapchainImages(
                            eye.handle, imageCount, &imageCount,
                            reinterpret_cast<XrSwapchainImageBaseHeader*>(eye.images.data())),
                         "xrEnumerateSwapchainImages")) return false;
            if (depthSubmissionEnabled_) {
                const bool createdDepth = [&]() {
                info.usageFlags = XR_SWAPCHAIN_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT |
                                  XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT;
                info.format = GL_DEPTH_COMPONENT24;
                if (!CheckXr(xrCreateSwapchain(session_, &info, &eye.depthHandle), "xrCreateSwapchain(depth)")) return false;
                uint32_t depthCount = 0;
                if (!CheckXr(xrEnumerateSwapchainImages(eye.depthHandle, 0, &depthCount, nullptr),
                             "xrEnumerateSwapchainImages(depth count)")) return false;
                eye.depthImages.resize(depthCount, {XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_ES_KHR});
                if (!CheckXr(xrEnumerateSwapchainImages(eye.depthHandle, depthCount, &depthCount,
                    reinterpret_cast<XrSwapchainImageBaseHeader*>(eye.depthImages.data())),
                    "xrEnumerateSwapchainImages(depth)")) return false;
                    return true;
                }();
                if (!createdDepth) {
                    FQ_LOGE("XR depth swapchain setup failed; using color-only composition");
                    depthSubmissionEnabled_ = false;
                    for (auto& depthEye : eyes_) {
                        if (depthEye.depthHandle != XR_NULL_HANDLE) xrDestroySwapchain(depthEye.depthHandle);
                        depthEye.depthHandle = XR_NULL_HANDLE;
                        depthEye.depthImages.clear();
                    }
                }
            }

        }

        } // GLES swapchains
        uint32_t blendCount = 0;
        if (CheckXr(xrEnumerateEnvironmentBlendModes(instance_, systemId_,
                        XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 0, &blendCount, nullptr),
                    "xrEnumerateEnvironmentBlendModes(count)") && blendCount > 0) {
            std::vector<XrEnvironmentBlendMode> modes(blendCount);
            if (CheckXr(xrEnumerateEnvironmentBlendModes(instance_, systemId_,
                            XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, blendCount, &blendCount, modes.data()),
                        "xrEnumerateEnvironmentBlendModes")) {
                blendMode_ = modes.front();
                for (auto mode : modes) if (mode == XR_ENVIRONMENT_BLEND_MODE_OPAQUE) blendMode_ = mode;
            }
        }
        return true;
    }

    bool CreateSceneRenderer() {
        program_ = CreateProgram();
        if (!program_) return false;

        std::vector<float> vertices{
            -0.55f, -0.45f, -2.0f,  0.55f, -0.45f, -2.0f,  0.00f, 0.55f, -2.0f,
             0.65f, -0.30f, -3.0f,  1.35f, -0.30f, -3.0f,  1.00f, 0.40f, -3.0f,
            -1.35f, -0.20f, -4.0f, -0.65f, -0.20f, -4.0f, -1.00f, 0.45f, -4.0f,
        };

        gridStartVertex_ = static_cast<GLint>(vertices.size() / 3);
        constexpr float floorY = -1.55f;
        constexpr int gridHalf = 10;
        for (int i = -gridHalf; i <= gridHalf; ++i) {
            const float f = static_cast<float>(i);
            vertices.insert(vertices.end(), {f, floorY, -10.0f, f, floorY, 10.0f});
            vertices.insert(vertices.end(), {-10.0f, floorY, f, 10.0f, floorY, f});
        }
        gridVertexCount_ = static_cast<GLsizei>(vertices.size() / 3 - gridStartVertex_);

        controllerStartVertex_ = static_cast<GLint>(vertices.size() / 3);
        const std::array<float, 18> controllerVertices{
            -0.035f, -0.025f, 0.02f,
             0.035f, -0.025f, 0.02f,
             0.000f,  0.020f, -0.22f,
            -0.025f,  0.020f, 0.02f,
             0.025f,  0.020f, 0.02f,
             0.000f, -0.025f, -0.22f,
        };
        vertices.insert(vertices.end(), controllerVertices.begin(), controllerVertices.end());
        controllerVertexCount_ = 6;

        // Q16.1: vector text "Q16.1" in left-controller local space.
        // +Y places it physically above the hand; +Z keeps it just in front of
        // the controller body. Lines avoid any font/texture dependency.
        versionStartVertex_ = static_cast<GLint>(vertices.size() / 3);
        auto q1600Line = [&](float x0, float y0, float x1, float y1) {
            constexpr float z = 0.035f;
            vertices.insert(vertices.end(), {x0, y0, z, x1, y1, z});
        };
        constexpr float q1600Y = 0.072f;
        constexpr float q1600W = 0.022f;
        constexpr float q1600H = 0.040f;
        constexpr float q1600Gap = 0.007f;
        float q1600X = -0.078f;

        // Q
        q1600Line(q1600X, q1600Y, q1600X + q1600W, q1600Y);
        q1600Line(q1600X, q1600Y + q1600H, q1600X + q1600W, q1600Y + q1600H);
        q1600Line(q1600X, q1600Y, q1600X, q1600Y + q1600H);
        q1600Line(q1600X + q1600W, q1600Y, q1600X + q1600W, q1600Y + q1600H);
        q1600Line(q1600X + q1600W * 0.52f, q1600Y + q1600H * 0.20f,
                  q1600X + q1600W * 1.15f, q1600Y - 0.006f);
        q1600X += q1600W + q1600Gap;

        // Seven-segment helper: A B C D E F G -> bits 0..6.
        auto q1600Digit = [&](float x, unsigned mask) {
            const float y = q1600Y;
            const float m = y + q1600H * 0.5f;
            const float t = y + q1600H;
            if (mask & (1u << 0)) q1600Line(x, t, x + q1600W, t);
            if (mask & (1u << 1)) q1600Line(x + q1600W, t, x + q1600W, m);
            if (mask & (1u << 2)) q1600Line(x + q1600W, m, x + q1600W, y);
            if (mask & (1u << 3)) q1600Line(x, y, x + q1600W, y);
            if (mask & (1u << 4)) q1600Line(x, m, x, y);
            if (mask & (1u << 5)) q1600Line(x, t, x, m);
            if (mask & (1u << 6)) q1600Line(x, m, x + q1600W, m);
        };
        constexpr unsigned q1600Digit1 = 0x06u; // B C
        constexpr unsigned q1600Digit5 = 0x7Du; // Q16.1: digit 6 = A F G E D C

        q1600Digit(q1600X, q1600Digit1);
        q1600X += q1600W + q1600Gap;
        q1600Digit(q1600X, q1600Digit5);
        q1600X += q1600W + q1600Gap;

        // Decimal point.
        q1600Line(q1600X + 0.002f, q1600Y,
                  q1600X + 0.002f, q1600Y + 0.0045f);
        q1600X += 0.006f + q1600Gap;

        q1600Digit(q1600X, 0x5Bu); // Q16.27: 2 = A B G E D
        q1600X += q1600W + q1600Gap;
        q1600Digit(q1600X, 0x07u); // Q16.27: 7 = A B C

        versionVertexCount_ =
            static_cast<GLsizei>(vertices.size() / 3 - versionStartVertex_);

        interactionStartVertex_ = static_cast<GLint>(vertices.size() / 3);
        auto q1700Line = [&](float x0, float y0, float x1, float y1) {
            constexpr float z = 0.045f;
            vertices.insert(vertices.end(), {x0, y0, z, x1, y1, z});
        };
        constexpr float q1700Y = 0.078f;
        constexpr float q1700W = 0.018f;
        constexpr float q1700H = 0.032f;
        constexpr float q1700Gap = 0.005f;
        float q1700X = -0.073f;
        auto q1700Advance = [&]() { q1700X += q1700W + q1700Gap; };

        // Q16.1 vanilla Info widget: Xbox A button glyph on the LEFT.
        // The UI XML resolves &xbuttona; through text_box.xml. FalloutQuest has
        // no Gamebryo UI runtime, so reproduce the authored circular controller
        // glyph around the same A strokes in the HUD's 320:80 (~4:1) layout.
        {
            constexpr int kButtonSegments = 24;
            const float cx = q1700X + q1700W * 0.5f;
            const float cy = q1700Y + q1700H * 0.5f;
            const float rx = q1700W * 0.79f;
            const float ry = q1700H * 0.58f;
            for (int i = 0; i < kButtonSegments; ++i) {
                const float a0 = (6.28318530718f * static_cast<float>(i)) /
                                 static_cast<float>(kButtonSegments);
                const float a1 = (6.28318530718f * static_cast<float>(i + 1)) /
                                 static_cast<float>(kButtonSegments);
                q1700Line(cx + std::cos(a0) * rx, cy + std::sin(a0) * ry,
                          cx + std::cos(a1) * rx, cy + std::sin(a1) * ry);
            }
        }

        // A
        q1700Line(q1700X, q1700Y, q1700X + q1700W * 0.5f, q1700Y + q1700H);
        q1700Line(q1700X + q1700W * 0.5f, q1700Y + q1700H, q1700X + q1700W, q1700Y);
        q1700Line(q1700X + q1700W * 0.22f, q1700Y + q1700H * 0.48f,
                  q1700X + q1700W * 0.78f, q1700Y + q1700H * 0.48f);
        q1700Advance();
        q1700X += q1700Gap * 1.2f;

        // O
        q1700Line(q1700X, q1700Y, q1700X + q1700W, q1700Y);
        q1700Line(q1700X, q1700Y + q1700H, q1700X + q1700W, q1700Y + q1700H);
        q1700Line(q1700X, q1700Y, q1700X, q1700Y + q1700H);
        q1700Line(q1700X + q1700W, q1700Y, q1700X + q1700W, q1700Y + q1700H);
        q1700Advance();
        // P
        q1700Line(q1700X, q1700Y, q1700X, q1700Y + q1700H);
        q1700Line(q1700X, q1700Y + q1700H, q1700X + q1700W, q1700Y + q1700H);
        q1700Line(q1700X + q1700W, q1700Y + q1700H,
                  q1700X + q1700W, q1700Y + q1700H * 0.5f);
        q1700Line(q1700X, q1700Y + q1700H * 0.5f,
                  q1700X + q1700W, q1700Y + q1700H * 0.5f);
        q1700Advance();
        // E
        q1700Line(q1700X, q1700Y, q1700X, q1700Y + q1700H);
        q1700Line(q1700X, q1700Y + q1700H, q1700X + q1700W, q1700Y + q1700H);
        q1700Line(q1700X, q1700Y + q1700H * 0.5f,
                  q1700X + q1700W * 0.82f, q1700Y + q1700H * 0.5f);
        q1700Line(q1700X, q1700Y, q1700X + q1700W, q1700Y);
        q1700Advance();
        // N
        q1700Line(q1700X, q1700Y, q1700X, q1700Y + q1700H);
        q1700Line(q1700X + q1700W, q1700Y, q1700X + q1700W, q1700Y + q1700H);
        q1700Line(q1700X, q1700Y + q1700H, q1700X + q1700W, q1700Y);

        interactionVertexCount_ =
            static_cast<GLsizei>(vertices.size() / 3 - interactionStartVertex_);

        // Q16.5: vanilla HUDMainMenu Info hierarchy, adapted to right-forearm VR.
        // Authored desktop proportions are 320x80 with a 75x75 A button on the
        // left. Scale that relationship to a compact ~15 cm wide arm HUD.
        interactionStartVertex_ = static_cast<GLint>(vertices.size() / 3);
        auto q1750Line = [&](float x0, float y0, float x1, float y1) {
            constexpr float z = 0.068f; // lifted off the controller/forearm plane
            vertices.insert(vertices.end(), {x0, y0, z, x1, y1, z});
        };

        constexpr float q1750CharW = 0.0165f;
        constexpr float q1750CharH = 0.0250f;
        constexpr float q1750CharGap = 0.0042f;
        constexpr float q1750BottomY = 0.097f;
        constexpr float q1750TopY = q1750BottomY + q1750CharH + 0.0090f;
        constexpr float q1750TextX = -0.025f;

        // The real text_box.xml button is 75x75 inside an 80px-high Info widget.
        // Preserve that near-full-height relationship beside the two text lines.
        constexpr float q1750ButtonCx = -0.087f;
        constexpr float q1750ButtonCy = q1750BottomY + q1750CharH + 0.00325f;
        constexpr float q1750ButtonRx = 0.0335f;
        constexpr float q1750ButtonRy = 0.0335f;
        constexpr int q1750ButtonSegments = 32;
        for (int i = 0; i < q1750ButtonSegments; ++i) {
            const float a0 = (6.28318530718f * static_cast<float>(i)) /
                             static_cast<float>(q1750ButtonSegments);
            const float a1 = (6.28318530718f * static_cast<float>(i + 1)) /
                             static_cast<float>(q1750ButtonSegments);
            q1750Line(q1750ButtonCx + std::cos(a0) * q1750ButtonRx,
                      q1750ButtonCy + std::sin(a0) * q1750ButtonRy,
                      q1750ButtonCx + std::cos(a1) * q1750ButtonRx,
                      q1750ButtonCy + std::sin(a1) * q1750ButtonRy);
        }

        // A glyph centered inside the authored button footprint.
        {
            constexpr float aw = 0.0175f;
            constexpr float ah = 0.0255f;
            const float ax = q1750ButtonCx - aw * 0.5f;
            const float ay = q1750ButtonCy - ah * 0.5f;
            q1750Line(ax, ay, ax + aw * 0.5f, ay + ah);
            q1750Line(ax + aw * 0.5f, ay + ah, ax + aw, ay);
            q1750Line(ax + aw * 0.22f, ay + ah * 0.48f,
                      ax + aw * 0.78f, ay + ah * 0.48f);
        }

        auto q1750Glyph = [&](char c, float x, float y) {
            const float w = q1750CharW;
            const float h = q1750CharH;
            const float m = y + h * 0.5f;
            switch (c) {
                case 'O':
                    q1750Line(x, y, x + w, y);
                    q1750Line(x, y + h, x + w, y + h);
                    q1750Line(x, y, x, y + h);
                    q1750Line(x + w, y, x + w, y + h);
                    break;
                case 'P':
                    q1750Line(x, y, x, y + h);
                    q1750Line(x, y + h, x + w, y + h);
                    q1750Line(x + w, y + h, x + w, m);
                    q1750Line(x, m, x + w, m);
                    break;
                case 'E':
                    q1750Line(x, y, x, y + h);
                    q1750Line(x, y + h, x + w, y + h);
                    q1750Line(x, m, x + w * 0.82f, m);
                    q1750Line(x, y, x + w, y);
                    break;
                case 'N':
                    q1750Line(x, y, x, y + h);
                    q1750Line(x + w, y, x + w, y + h);
                    q1750Line(x, y + h, x + w, y);
                    break;
                case 'D':
                    q1750Line(x, y, x, y + h);
                    q1750Line(x, y + h, x + w * 0.72f, y + h);
                    q1750Line(x, y, x + w * 0.72f, y);
                    q1750Line(x + w * 0.72f, y, x + w, y + h * 0.25f);
                    q1750Line(x + w, y + h * 0.25f, x + w, y + h * 0.75f);
                    q1750Line(x + w, y + h * 0.75f, x + w * 0.72f, y + h);
                    break;
                case 'R':
                    q1750Line(x, y, x, y + h);
                    q1750Line(x, y + h, x + w, y + h);
                    q1750Line(x + w, y + h, x + w, m);
                    q1750Line(x, m, x + w, m);
                    q1750Line(x + w * 0.52f, m, x + w, y);
                    break;
                default:
                    break;
            }
        };
        auto q1750Text = [&](const char* s, float x, float y) {
            float pen = x;
            for (const char* p = s; *p; ++p) {
                q1750Glyph(*p, pen, y);
                pen += q1750CharW + q1750CharGap;
            }
        };

        // Fallout 3 feeds the Info string as a verb/object hierarchy. For the
        // current DOOR-only interaction slice that is the familiar Open / Door.
        q1750Text("OPEN", q1750TextX, q1750TopY);
        q1750Text("DOOR", q1750TextX, q1750BottomY);

        interactionVertexCount_ =
            static_cast<GLsizei>(vertices.size() / 3 - interactionStartVertex_);
        FQ_LOGI("Q16.27 BUILD LABEL: text=Q16.27 anchor=left-hand vertices=%d alwaysVisible=1",
                static_cast<int>(versionVertexCount_));

        glGenVertexArrays(1, &vao_);
        glBindVertexArray(vao_);
        glGenBuffers(1, &vbo_);
        glBindBuffer(GL_ARRAY_BUFFER, vbo_);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
                     vertices.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
        glEnableVertexAttribArray(0);

        mvpLocation_ = glGetUniformLocation(program_, "uMvp");
        colorLocation_ = glGetUniformLocation(program_, "uColor");
        glGenFramebuffers(1, &framebuffer_);
        return true;
    }

    void ProcessAndroidEvents() {
        android_poll_source* source = nullptr;
        int events = 0;
        while (ALooper_pollOnce(sessionRunning_ ? 0 : 10, nullptr, &events,
                                reinterpret_cast<void**>(&source)) >= 0) {
            if (source) source->process(app_, source);
            if (app_->destroyRequested) {
                exitRequested_ = true;
                return;
            }
        }
    }

    void ProcessXrEvents() {
        XrEventDataBuffer event{XR_TYPE_EVENT_DATA_BUFFER};
        while (xrPollEvent(instance_, &event) == XR_SUCCESS) {
            if(event.type==XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING){
                const auto* change=reinterpret_cast<const XrEventDataReferenceSpaceChangePending*>(&event);
                if(change->referenceSpaceType==XR_REFERENCE_SPACE_TYPE_LOCAL){
                    heightRecenterTime_=change->changeTime;heightRecenterY_=change->poseInPreviousSpace.position.y;
                    heightRecenterValid_=change->poseValid==XR_TRUE;
                }
            }
            if (event.type == XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED) {
                const auto* changed = reinterpret_cast<const XrEventDataSessionStateChanged*>(&event);
                if (sessionState_ == XR_SESSION_STATE_FOCUSED && changed->state != XR_SESSION_STATE_FOCUSED)
                    FlushFo3PlayerState();
                sessionState_ = changed->state;
                if(gFo3Title.open && sessionState_!=XR_SESSION_STATE_FOCUSED){
                    startup_.CancelAim();
                    startup_.state.Suspend();
                    gFo3Title.neutral=false;
                }
                if(sessionState_!=XR_SESSION_STATE_FOCUSED){
                    vrSettings_.Save(vrSettingsPath_);
                    // STOPPING may submit no more frames. Latch here, before
                    // waiting for a later focused frame, to exclude the gap.
                    PauseFo3ResidentGameplayTime();gFo3FocusPaused=true;
                    CancelFo3Vats();
                    death_.Suspend();
                    gFo3PauseMenu.Close();gFo3PauseOpen=false;
                    residentInputBarrier_.Allow(true,false);gFo3GameplayInputSuppressed=true;
                    lastFrameTime_=0;
                }
                // The original GL context is current on this event thread.
                // Request cancellation now even if STOPPING prevents another
                // submitted frame; unfinished CPU work remains cooperatively held.
                if(sessionState_!=XR_SESSION_STATE_FOCUSED)PumpFo3ResidentWorkflow(false);
                SetFo3ShoulderInteractionFocused(sessionState_==XR_SESSION_STATE_FOCUSED);
                if(sessionState_!=XR_SESSION_STATE_FOCUSED) {fo3notify::Notifications().Clear();ResetFo3Pipboy();CancelFo3Lockpick();CancelFo3Terminal();}
                if(startup_.Game())fo3audio::Context(Fo3AudioCell(),sessionState_ == XR_SESSION_STATE_FOCUSED, Fo3PlayerInCombat());
                FQ_LOGI("OpenXR session state -> %d", static_cast<int>(sessionState_));

                if (sessionState_ == XR_SESSION_STATE_READY && !sessionRunning_) {
#ifdef FQ_ENABLE_VULKAN
                    if(vulkanGameplay_&&!vulkanSwapchainsReady_) {
                        if(!fqvk::CreateGameplaySwapchain(session_,depthSubmissionEnabled_)){exitRequested_=true;return;}
                        fqvk::ResetExposure();vulkanSwapchainsReady_=true;
                    }
#endif
                    XrSessionBeginInfo begin{XR_TYPE_SESSION_BEGIN_INFO};
                    begin.primaryViewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
                    if (CheckXr(xrBeginSession(session_, &begin), "xrBeginSession")) {
                        sessionRunning_ = true;
                        lastFrameTime_ = 0;
                    }
                } else if (sessionState_ == XR_SESSION_STATE_STOPPING && sessionRunning_) {
                    FlushFo3PlayerState();
                    CheckXr(xrEndSession(session_), "xrEndSession");
                    sessionRunning_ = false;
#ifdef FQ_ENABLE_VULKAN
                    if(vulkanGameplay_) {fqvk::DestroyGameplaySwapchain();vulkanSwapchainsReady_=false;}
#endif
                } else if (sessionState_ == XR_SESSION_STATE_EXITING ||
                           sessionState_ == XR_SESSION_STATE_LOSS_PENDING) {
                    exitRequested_ = true;
                }
            } else if(event.type==XR_TYPE_EVENT_DATA_DISPLAY_REFRESH_RATE_CHANGED_FB){
                displayRefreshRate_=reinterpret_cast<const XrEventDataDisplayRefreshRateChangedFB*>(&event)->toDisplayRefreshRate;
            } else if (event.type == XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING) {
                exitRequested_ = true;
            }
            event = {XR_TYPE_EVENT_DATA_BUFFER};
        }
    }

    float ReadFloatAction(XrAction action, XrPath subaction,bool* active=nullptr) {
        if(active)*active=false;
        XrActionStateGetInfo getInfo{XR_TYPE_ACTION_STATE_GET_INFO};
        getInfo.action = action;
        getInfo.subactionPath = subaction;
        XrActionStateFloat state{XR_TYPE_ACTION_STATE_FLOAT};
        if (!CheckXr(xrGetActionStateFloat(session_, &getInfo, &state), "xrGetActionStateFloat")) return 0.0f;
        if(active)*active=state.isActive;
        return state.isActive ? state.currentState : 0.0f;
    }

    bool ReadBooleanActionQ1450(XrAction action, XrPath subaction) {
        XrActionStateGetInfo getInfo{XR_TYPE_ACTION_STATE_GET_INFO};
        getInfo.action = action;
        getInfo.subactionPath = subaction;
        XrActionStateBoolean state{XR_TYPE_ACTION_STATE_BOOLEAN};
        if (!CheckXr(xrGetActionStateBoolean(session_, &getInfo, &state),
                     "xrGetActionStateBoolean")) return false;
        return state.isActive && state.currentState;
    }

    bool ReadBoolActionQ1699(XrAction action, XrPath subaction) {
        XrActionStateGetInfo getInfo{XR_TYPE_ACTION_STATE_GET_INFO};
        getInfo.action = action;
        getInfo.subactionPath = subaction;
        XrActionStateBoolean state{XR_TYPE_ACTION_STATE_BOOLEAN};
        if (!CheckXr(xrGetActionStateBoolean(session_, &getInfo, &state),
                     "xrGetActionStateBoolean(Q16.1 A)")) return false;
        return state.isActive && state.currentState;
    }

    void SyncInput(XrTime time) {
        XrActiveActionSet active{actionSet_, XR_NULL_PATH};
        XrActionsSyncInfo sync{XR_TYPE_ACTIONS_SYNC_INFO};
        sync.countActiveActionSets = 1;
        sync.activeActionSets = &active;
        gripHandTracked_={};pipLeftAimTracked_=false;
        if (!CheckXr(xrSyncActions(session_, &sync), "xrSyncActions")) {
            for(int hand=0;hand<2;hand++)handPoseValid_[hand]=gripHandPoseValid_[hand]=false;
            startup_.CancelAim();
            // A failed sample cannot count as the release needed to rearm.
            residentInputBarrier_.Allow(true,false);gFo3GameplayInputSuppressed=true;
            if(!Fo3GameplayBlocked())ResetFo3Pipboy();
            moveX_=moveY_=turnX_=lootScrollY_=0;
            fingerTriggerValue_={};fingerGripValue_={};
            sneakDown_=false;activateDownQ1700_=pipBackDown_=barterConfirmDown_=false;return;
        }
        const float rawMoveX = ReadFloatAction(moveXAction_, handPaths_[0]);
        const float rawMoveY = ReadFloatAction(moveYAction_, handPaths_[0]);
        RadialMoveDeadzoneQ715(rawMoveX, rawMoveY, moveX_, moveY_);
        turnX_ = Deadzone(ReadFloatAction(turnXAction_, handPaths_[1]));
        lootScrollY_ = ReadFloatAction(lootScrollAction_, handPaths_[1]);

        std::array<bool,2> triggerActive{};
        fingerTriggerValue_[0] =
            ReadFloatAction(fingerTriggerAction_, handPaths_[0], &triggerActive[0]);
        fingerTriggerValue_[1] =
            ReadFloatAction(fingerTriggerAction_, handPaths_[1], &triggerActive[1]);
        fingerGripValue_[0] =
            ReadFloatAction(fingerGripAction_, handPaths_[0],&gGripButtonActive[0]);
        fingerGripValue_[1] =
            ReadFloatAction(fingerGripAction_, handPaths_[1],&gGripButtonActive[1]);
        fingerTriggerTouched_[0] =
            ReadBooleanActionQ1450(
                fingerTriggerTouchAction_, handPaths_[0]);
        fingerTriggerTouched_[1] =
            ReadBooleanActionQ1450(
                fingerTriggerTouchAction_, handPaths_[1]);
        fingerThumbTouched_[0] =
            ReadBooleanActionQ1450(
                fingerThumbContactAction_, handPaths_[0]);
        fingerThumbTouched_[1] =
            ReadBooleanActionQ1450(
                fingerThumbContactAction_, handPaths_[1]);
        sneakDown_=ReadBoolActionQ1699(sneakAction_,handPaths_[1]);
        activateDownQ1700_ = ReadBoolActionQ1699(activateAction_, handPaths_[1]);
        barterConfirmDown_=ReadBoolActionQ1699(barterConfirmAction_,handPaths_[0]);
        pipBackDown_=ReadBoolActionQ1699(pipBackAction_,handPaths_[1]);
        const bool menuDown=ReadBoolActionQ1699(pauseAction_,handPaths_[0]);
        const bool neutral=!menuDown&&moveX_==0&&moveY_==0&&turnX_==0&&std::fabs(lootScrollY_)<.2f&&
            !sneakDown_&&!activateDownQ1700_&&!pipBackDown_&&!barterConfirmDown_&&fingerTriggerValue_[0]<.2f&&fingerTriggerValue_[1]<.2f&&
            fingerGripValue_[0]<.2f&&fingerGripValue_[1]<.2f;
        vatsRelease_.Filter(fingerTriggerValue_[0],fingerTriggerValue_[1],activateDownQ1700_,pipBackDown_);
        // Locate aim poses at this frame's predicted time, before the gameplay
        // input barrier clears the raw menu triggers.
        std::array<bool,2> aimTracked{};
        const XrSpaceLocationFlags required = XR_SPACE_LOCATION_POSITION_VALID_BIT |
                                              XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
        for (uint32_t hand = 0; hand < 2; ++hand) {
            handPoseValid_[hand] = false;
            XrActionStateGetInfo poseInfo{XR_TYPE_ACTION_STATE_GET_INFO};
            poseInfo.action = poseAction_;
            poseInfo.subactionPath = handPaths_[hand];
            XrActionStatePose poseState{XR_TYPE_ACTION_STATE_POSE};
            if (CheckXr(xrGetActionStatePose(session_, &poseInfo, &poseState),
                        "xrGetActionStatePose(aim)") &&
                poseState.isActive) {
                XrSpaceLocation location{XR_TYPE_SPACE_LOCATION};
                if (CheckXr(xrLocateSpace(handSpaces_[hand], localSpace_, time, &location),
                            "xrLocateSpace(aimHand)")) {
                    handPoseValid_[hand] =
                        (location.locationFlags & required) == required;
                    if (handPoseValid_[hand]) handLocalPoses_[hand] = location.pose;
                    aimTracked[hand]=(location.locationFlags & (XR_SPACE_LOCATION_POSITION_TRACKED_BIT|XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT))==(XR_SPACE_LOCATION_POSITION_TRACKED_BIT|XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT);
                    if(hand==0)pipLeftAimTracked_=aimTracked[hand];
                }
            }

            gripHandPoseValid_[hand] = false;
            XrActionStateGetInfo gripInfo{XR_TYPE_ACTION_STATE_GET_INFO};
            gripInfo.action = gripPoseAction_;
            gripInfo.subactionPath = handPaths_[hand];
            XrActionStatePose gripState{XR_TYPE_ACTION_STATE_POSE};
            if (CheckXr(xrGetActionStatePose(session_, &gripInfo, &gripState),
                        "xrGetActionStatePose(grip)") &&
                gripState.isActive) {
                XrSpaceLocation gripLocation{XR_TYPE_SPACE_LOCATION};
                if (CheckXr(xrLocateSpace(gripHandSpaces_[hand], localSpace_, time, &gripLocation),
                            "xrLocateSpace(gripHand)")) {
                    const auto gripTracking=fo3vr::LocationTracking(gripLocation.locationFlags,required,
                        XR_SPACE_LOCATION_POSITION_TRACKED_BIT|XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT);
                    gripHandPoseValid_[hand] = gripTracking.valid;
                    gripHandTracked_[hand]=gripTracking.tracked;
                    if (gripHandPoseValid_[hand])
                        gripHandLocalPoses_[hand] = gripLocation.pose;
                }
            }
        }
        for(unsigned hand=0;hand<2;++hand)
            aimTracked[hand]=aimTracked[hand] && handPoseValid_[hand] && triggerActive[hand];
        startup_.Input(handLocalPoses_,aimTracked,fingerTriggerValue_,menuDown,activateDownQ1700_,pipBackDown_,turnX_,lootScrollY_,
            double(time)*1e-9,sessionState_==XR_SESSION_STATE_FOCUSED,exitRequested_);
        if(gFo3Title.open&&exitRequested_)ANativeActivity_finish(app_->activity);
        if(!gFo3Title.open){
            const bool wasPaused=gFo3PauseOpen;
            if(!wasPaused && menuDown)gFo3PauseMenu.canSave=CanSaveHere();
            UpdateFo3Pause(menuDown,activateDownQ1700_,pipBackDown_,turnX_,lootScrollY_,
                double(time)*1e-9,sessionState_==XR_SESSION_STATE_FOCUSED&&!Fo3PlayerDead());
            if(!wasPaused && gFo3PauseOpen){
                pausePose_=CurrentSavePose();
                gFo3PauseMenu.files.volume=gFo3Title.volume;
                fo3titleui::Recenter();
            }
            if(gFo3PauseOpen && gFo3PauseMenu.request!=fo3debug::Menu::Request::None)
                ApplyPauseRequest();
        }
        // The V.A.T.S. clock owns simulation pause while its controls stay live.
        gFo3GameplayInputSuppressed=!Fo3VatsFocus()&&!residentInputBarrier_.Allow(Fo3GameplayBlocked(),neutral);
        if(gFo3GameplayInputSuppressed){
            moveX_=moveY_=turnX_=lootScrollY_=0;
            fingerTriggerValue_={};fingerGripValue_={};
            sneakDown_=false;activateDownQ1700_=pipBackDown_=barterConfirmDown_=false;
        }

        if(gPlayerSession){const auto& p=gPlayerSession->player;
            // Scripted restrictions affect game controls; tracked head/hands and
            // the system pause control always remain live for VR comfort.
            if(p.PlayerControlDisabled(0)||p.Restrained(fo3player::PlayerRef))moveX_=moveY_=0;
            if(p.PlayerControlDisabled(4)&&!Fo3ScriptMessageFocus()&&!Fo3AppearanceFocus())turnX_=0;
            if(p.PlayerControlDisabled(6))sneakDown_=false;
        }
    }

    float TrackingLift()const{return heightTracking_.Shift(FLOOR_Y,vrSettings_)+seatedLift_+sneak_.offset;}
    void ObserveVrHeight(float headY,XrTime time,bool tracked){
        bool recentered=false;
        if(heightRecenterTime_&&time>=heightRecenterTime_){
            if(gFo3Title.open||gFo3PauseOpen)fo3titleui::Recenter();
            if(heightRecenterValid_)heightTracking_.Recenter(heightRecenterY_);
            else heightTracking_.floorReady=false;
            supportAnchor_.ready=false; heightRecenterTime_=0;spacewarpHistory_.Reset();recentered=true;
        }
        XrSpaceLocation floor{XR_TYPE_SPACE_LOCATION};
        const bool floorValid=floorSpace_!=XR_NULL_HANDLE&&XR_SUCCEEDED(xrLocateSpace(floorSpace_,localSpace_,time,&floor))&&
            (floor.locationFlags&XR_SPACE_LOCATION_POSITION_VALID_BIT);
        heightTracking_.Observe(headY,tracked&&sessionState_==XR_SESSION_STATE_FOCUSED,floorValid,floor.pose.position.y,vrSettings_);
        const float dt=heightSampleTime_&&time>heightSampleTime_?float(time-heightSampleTime_)*1e-9f:0;
        heightSampleTime_=time;
        // A seated origin is session-local. Never overwrite standing calibration.
        const bool seated=fqsettings::options[fqsettings::Seated];
        if(seated && heightTracking_.headTracked && (!seatedMapped_ || recentered)){
            seatedLift_=fo3vrheight::StandardStandingHeight-heightTracking_.MappedHeight(headY,vrSettings_);
            seatedMapped_=true;
            sneak_.Calibrate(fo3vrheight::StandardStandingHeight,sneakDown_);
            supportAnchor_.ready=false;
        }else if(!seated){
            if(seatedMapped_){
                seatedLift_=0;
                seatedMapped_=false;
                supportAnchor_.ready=false;
                sneak_.Calibrate(vrSettings_.standing>0?vrSettings_.standing:fo3vrheight::StandardStandingHeight,sneakDown_);
            }
            if(heightTracking_.AutoCalibrate(vrSettings_,dt))sneak_.Calibrate(vrSettings_.standing,sneakDown_);
            if(vrSettings_.standing>0)sneak_.standing=vrSettings_.standing;
        }
        if(!heightLiftReady_||recentered){appliedHeightLift_=TrackingLift();heightLiftReady_=true;}
    }
    XrVector3f ScaledLocal(XrVector3f point) const {
        point.y+=heightTracking_.Shift(FLOOR_Y,vrSettings_)+seatedLift_;
        const auto mapped=fo3scale::Local({point.x,point.y,point.z},Fo3PlayerTrackingScale(),FLOOR_Y);
        return {mapped[0],mapped[1],mapped[2]};
    }
    void UpdatePlayer(const XrView& headView, XrTime frameTime,bool headTracked) {
        FQ_PERF_SCOPE(Motion);
        const float characterScale=Fo3PlayerTrackingScale();SetFo3PlayerScale(characterScale);
        XrPosef beforeApp{};beforeApp.orientation=YawQuaternion(playerYaw_);beforeApp.position=playerPosition_;beforeApp.position.y+=appliedHeightLift_*characterScale;
        const auto beforeMatrix=MatrixFromPose(beforeApp);
        double dt = 1.0 / 72.0;
        if (lastFrameTime_ != 0 && frameTime > lastFrameTime_) {
            dt = static_cast<double>(frameTime - lastFrameTime_) / 1'000'000'000.0;
            dt = std::clamp(dt, 0.0, 0.05);
        }
        const bool resetSupport=lastFrameTime_==0;
        lastFrameTime_ = frameTime;
        const double seatNow=std::chrono::duration<double>(Fo3GameplayNow().time_since_epoch()).count();
        const bool seatInput=headTracked&&sessionState_==XR_SESSION_STATE_FOCUSED&&!gFo3GameplayInputSuppressed&&!IsFo3LoadingVisible()&&!Fo3GameplayBlocked()&&!Fo3TerminalFocus()&&!Fo3PipboyFocus()&&!Fo3DialogueFocus()&&!Fo3LockpickFocus()&&!Fo3ScriptMessageFocus()&&!Fo3LevelUpFocus()&&!Fo3BarterFocus()&&!gFo3PauseOpen&&
            (!gPlayerSession||!gPlayerSession->player.PlayerControlDisabled(0));
        const bool seatBack=pipBackDown_&&!seatBackDown_;seatBackDown_=pipBackDown_;
        if(!pipBackDown_)seatConsumeB_=false;
        if(gPlayerSeat.seated&&seatInput&&seatBack)seatConsumeB_=true;
        if(gPlayerSeat.seated&&seatInput&&(seatBack||std::hypot(moveX_,moveY_)>.3f))gPlayerSeat.Leave(seatNow);
        const auto seatCommit=headTracked?gPlayerSeat.Step(seatNow):fo3seat::State::Commit::None;
        if(seatCommit!=fo3seat::State::Commit::None){
            const auto& pose=seatCommit==fo3seat::State::Commit::Sit?gPlayerSeat.sitting:gPlayerSeat.standing;
            playerYaw_=pose.yaw-YawFromQuaternion(headView.pose.orientation);
            const auto local=RotateYaw(ScaledLocal(headView.pose.position),playerYaw_);
            const bool sitting=seatCommit==fo3seat::State::Commit::Sit;
            const float physicalDrop=sitting?0:std::max(0.f,sneak_.standing-(heightTracking_.MappedHeight(headView.pose.position.y,vrSettings_)+seatedLift_))*characterScale;
            playerPosition_={pose.eye[0]-local.x,pose.eye[1]-physicalDrop-local.y,pose.eye[2]-local.z};
            if(sitting)seatTrackedY_=headView.pose.position.y;
            ResetFo3PlayerGravity();
            sneak_.manual=false;sneak_.physical=sneak_.sneaking=physicalDrop/characterScale>.22f;sneak_.offset=0;sneak_.drop=physicalDrop/characterScale;
            if(gPlayerSession)gPlayerSession->player.SetSneaking(sneak_.sneaking);
        }
        gPlayerSeatFade=gPlayerSeat.Alpha(seatNow);
        if(gPlayerSession){const auto* slot=gPlayerSeat.scene&&gPlayerSeat.marker<gPlayerSeat.scene->slots.size()?&gPlayerSeat.scene->slots[gPlayerSeat.marker]:nullptr;
            const uint8_t state=gPlayerSeat.Busy()?(gPlayerSeat.entering?(gPlayerSeat.seated?3:2):4):(gPlayerSeat.seated?3:0);
            gPlayerSession->player.SetFurnitureUse(gPlayerSeat.reference,slot?slot->marker.reference:0,state);
        }


        const bool blockTurn=gFo3PauseOpen || gFo3GameplayInputSuppressed || IsFo3LoadingVisible() ||
            sessionState_!=XR_SESSION_STATE_FOCUSED || Fo3BarterFocus() || gPlayerSeat.Active() || Fo3LockpickFocus() || Fo3TerminalFocus() || Fo3DialogueFocus() || Fo3ScriptMessageFocus() || Fo3LevelUpFocus() || Fo3AppearanceFocus() || Fo3PipboyFocus() || gPipActivation.phase==fo3pip::Phase::Candidate || GetFo3LootPanel().reference;
        const float deltaYaw=fqsettings::TurnDelta(turnX_,float(dt),blockTurn,snapTurnLatched_);
        if(deltaYaw!=0) {
            const XrVector3f before = RotateYaw(ScaledLocal(headView.pose.position), playerYaw_);
            const XrVector3f after = RotateYaw(ScaledLocal(headView.pose.position), playerYaw_ + deltaYaw);
            playerPosition_.x += before.x - after.x;
            playerPosition_.z += before.z - after.z;
            playerYaw_ += deltaYaw;
        }

        const bool sneakInput= !gPlayerSeat.Active()&&!gFo3GameplayInputSuppressed&&!IsFo3LoadingVisible()&&sessionState_==XR_SESSION_STATE_FOCUSED&&!Fo3DialogueFocus()&&!Fo3BarterFocus()&&!Fo3PipboyFocus()&&!Fo3TerminalFocus()&&!Fo3LockpickFocus()&&!Fo3ScriptMessageFocus()&&!Fo3LevelUpFocus()&&!gFo3PauseOpen;
        const float physicalHeight=(heightTracking_.MappedHeight(headView.pose.position.y,vrSettings_)+seatedLift_);
        sneak_.Step(physicalHeight,headTracked,sneakInput,sneakDown_,float(dt),vrSettings_.physicalCrouch&&!seatedMapped_,vrSettings_.crouchDrop,vrSettings_.adjustment);
        if(!headTracked||gPlayerSeat.Active()||seatCommit!=fo3seat::State::Commit::None||resetSupport)
            supportAnchor_.ready=false;
        if(!supportAnchor_.ready)supportAnchor_.Follow(headView.pose.position.x,headView.pose.position.z,0);
        const auto previousSupport=RotateYaw({supportAnchor_.x*characterScale,0,supportAnchor_.z*characterScale},playerYaw_);
        supportAnchor_.Follow(headView.pose.position.x,headView.pose.position.z,sneak_.standing-physicalHeight);
        const auto stanceHead=RotateYaw({supportAnchor_.x*characterScale,0,supportAnchor_.z*characterScale},playerYaw_);
        if(!headTracked)supportAnchor_.ready=false;
        const float eyeHeight=physicalHeight+vrSettings_.adjustment;
        const float desiredHeight=(eyeHeight+sneak_.offset+.10f)*characterScale;
        if(headTracked&&sneakInput){const float actualHeight=SetFo3PlayerStanceHeight(stanceHead.x+playerPosition_.x,stanceHead.z+playerPosition_.z,playerPosition_.y,desiredHeight);
            if(actualHeight+.001f<desiredHeight){sneak_.offset=std::min(sneak_.offset,actualHeight/characterScale-.10f-eyeHeight);sneak_.sneaking=true;}
            sneak_.drop=std::max(0.f,sneak_.standing-physicalHeight-sneak_.offset);
            if(gPlayerSession)gPlayerSession->player.SetSneaking(sneak_.sneaking);
        }
        gPlayerSneakDrop=gPlayerSeat.seated?std::max(0.f,gPlayerSeat.sitting.bodyDrop+seatTrackedY_-headView.pose.position.y):sneak_.drop;
        const float headYaw = YawFromQuaternion(headView.pose.orientation) + playerYaw_;
        const float forward = (gPlayerSeat.Active()||Fo3BarterFocus()||Fo3ScriptMessageFocus()||Fo3LockpickFocus()||Fo3LevelUpFocus())?0.f:moveY_;
        const float strafe = (gPlayerSeat.Active()||Fo3BarterFocus()||Fo3ScriptMessageFocus()||Fo3LockpickFocus()||Fo3LevelUpFocus())?0.f:moveX_;
        const float c = std::cos(headYaw);
        const float s = std::sin(headYaw);
        const float sneakSpeed=gPlayerSession&&gPlayerSession->player.IsSneaking()?fo3sneak::Setting(gPlayerSession->player.Definitions().sneakSettings,"fMoveSneakMult"):1.f;
        // A crippled torso interrupts stick movement on impact. Never move the tracked camera.
        const float currentHp=gPlayerSession?gPlayerSession->player.Health():0;
        if(resetSupport||!gPlayerSession||gPlayerSession->player.Snapshot().bodyDamage[1]<100)
            staggerUntil_=0;
        else if(currentHp>0&&currentHp<previousHp_)staggerUntil_=seatNow+.35;
        previousHp_=currentHp;
        gConcussionShade=0;
        if(!gPlayerSession||currentHp<=0||gPlayerSession->player.Snapshot().bodyDamage[0]<100)concussionStart_=-1;
        else if(!Fo3PipboyFocus()&&seatInput){
            // Brief peripheral dimming on the GMST cadence, without forced head movement.
            if(concussionStart_<0)concussionStart_=seatNow;
            const float period=std::max(2.f,gPlayerSession->player.PerkSetting("fConcussionTimer",40));
            const double phase=std::fmod(seatNow-concussionStart_,period);
            if(phase>=0&&phase<1.5)gConcussionShade=.3f*float(std::sin(phase*2.0943951));
        }
        const float velocity = MOVE_SPEED_METRES_PER_SECOND * (seatNow<staggerUntil_?0.f:sneakSpeed) * (gPlayerSession?gPlayerSession->player.LegSpeed():1.f) * characterScale * static_cast<float>(dt);

        const float requestedDx = (strafe * c - forward * s) * velocity;
        const float requestedDz = (-strafe * s - forward * c) * velocity;
        const float desiredPlayerX = playerPosition_.x + requestedDx;
        const float desiredPlayerZ = playerPosition_.z + requestedDz;

        XrVector3f headOffset = stanceHead;
        const float currentCenterX = previousSupport.x + playerPosition_.x;
        const float currentCenterZ = previousSupport.z + playerPosition_.z;
        const float desiredCenterX = headOffset.x + desiredPlayerX;
        const float desiredCenterZ = headOffset.z + desiredPlayerZ;

        float resolvedCenterX = desiredCenterX;
        float resolvedCenterZ = desiredCenterZ;
        float resolvedPlayerY = playerPosition_.y;
        if (!gPlayerSeat.Active() && ResolveFo3PlayerMotionWithGravity(currentCenterX, currentCenterZ,
                                     desiredCenterX, desiredCenterZ,
                                     playerPosition_.y, float(dt),
                                     &resolvedCenterX, &resolvedCenterZ,
                                     &resolvedPlayerY)) {
            // Attribute blocked room-scale travel to the support anchor, so
            // contact cannot translate the tracked view against a real lean.
            const float roomX=stanceHead.x-previousSupport.x,roomZ=stanceHead.z-previousSupport.z;
            const float roomSq=roomX*roomX+roomZ*roomZ;
            if(roomSq>1e-10f){
                const float rejected=std::clamp(((desiredCenterX-resolvedCenterX)*roomX+
                    (desiredCenterZ-resolvedCenterZ)*roomZ)/roomSq,0.f,1.f);
                headOffset.x-=roomX*rejected;headOffset.z-=roomZ*rejected;
                const auto local=RotateYaw(headOffset,-playerYaw_);
                supportAnchor_.x=local.x/characterScale;supportAnchor_.z=local.z/characterScale;
            }
            playerPosition_.x = resolvedCenterX - headOffset.x;
            playerPosition_.z = resolvedCenterZ - headOffset.z;
            playerPosition_.y = resolvedPlayerY;
        } else {
            playerPosition_.x = desiredPlayerX;
            playerPosition_.z = desiredPlayerZ;
        }
        const auto eye=ToVirtualPose(headView.pose).position;
        gVrLean={eye.x-(playerPosition_.x+headOffset.x),0,eye.z-(playerPosition_.z+headOffset.z)};
        if(!headTracked||gPlayerSeat.Active())gVrLean={};
        float targetFade=0;
        if(fo3vr::Length(gVrLean)>.025f){
            FQ_PERF_SCOPE(PlayerClearance);
            const float r=.06f*characterScale;
            fo3rigid::V from{eye.x-gVrLean.x,eye.y-r,eye.z-gVrLean.z},to{eye.x,eye.y-r,eye.z},hit,normal;
            if(fo3rigid::Live().SweepCapsule(from,to,r,2*r,hit,normal,-1.f,0,false,true))
                targetFade=std::clamp(std::hypot(eye.x-hit[0],eye.z-hit[2])/r,0.f,1.f);
        }
        gVrLeanFade+=std::clamp(targetFade-gVrLeanFade,-float(dt)*12,float(dt)*18);
        XrPosef afterApp{};afterApp.orientation=YawQuaternion(playerYaw_);afterApp.position=playerPosition_;afterApp.position.y+=TrackingLift()*characterScale;
        const auto afterMatrix=MatrixFromPose(afterApp);
        fo3rigid::M previousApp,currentApp;
        std::copy_n(beforeMatrix.m,16,previousApp.begin());std::copy_n(afterMatrix.m,16,currentApp.begin());
        {
            FQ_PERF_SCOPE(PlayerHeldMotion);
            fo3rigid::Live().MoveHeld(previousApp,currentApp,float(dt));
        }
        appliedHeightLift_=TrackingLift();
        const bool walkingEnabled=!gPlayerSeat.Active()&&(std::fabs(requestedDx)+std::fabs(requestedDz)>.0001f) &&
            !IsFo3LoadingVisible() && !Fo3BarterFocus() &&
            !Fo3LockpickFocus() && !Fo3DialogueFocus() && !Fo3ScriptMessageFocus() &&
            !Fo3LevelUpFocus() && !Fo3PipboyFocus() &&
            gPipActivation.phase!=fo3pip::Phase::Candidate && !GetFo3LootPanel().reference;
        const float actualDistance=std::hypot(playerPosition_.x+headOffset.x-currentCenterX,
                                              playerPosition_.z+headOffset.z-currentCenterZ);
        const bool sneaking=gPlayerSession&&gPlayerSession->player.IsSneaking();
        gPlayerLegRig.Advance((playerPosition_.x+headOffset.x-currentCenterX)/characterScale,
            (playerPosition_.z+headOffset.z-currentCenterZ)/characterScale,float(dt),
            seatInput&&!gPlayerSeat.Active()&&!resetSupport,sneaking,gQ213TorsoYaw);
        const int step=fo3audio::AdvancePlayerFootsteps(actualDistance/characterScale,float(dt),walkingEnabled,sneaking);
        uint32_t material=0;
        if(step>=0 && SampleFo3PlayerFootstepSurface(playerPosition_.x+headOffset.x,
                playerPosition_.z+headOffset.z,playerPosition_.y,&material)){
            fo3audio::Footstep(material,unsigned(step));
            const double time=std::chrono::duration<double>(Fo3GameplayNow().time_since_epoch()).count();
            gPlayerDetectionStep={{playerPosition_.x+headOffset.x,FLOOR_Y+playerPosition_.y+.05f,
                                   playerPosition_.z+headOffset.z},time,dt>0?actualDistance/float(dt):0,sneaking};
        }
    }

    XrPosef ToVirtualPose(const XrPosef& localPose) const {
        const XrVector3f rotated = RotateYaw(ScaledLocal(localPose.position), playerYaw_);
        XrPosef result{};
        result.orientation = QuaternionMultiply(YawQuaternion(playerYaw_), localPose.orientation);
        result.position = {
            rotated.x + playerPosition_.x,
            rotated.y + playerPosition_.y + sneak_.offset*Fo3PlayerTrackingScale(),
            rotated.z + playerPosition_.z,
        };
        return result;
    }

    void ProbeDoorQ71() {
        if (activateValue_ > 0.75f && !activateLatched_) {
            activateLatched_ = true;
            if (!handPoseValid_[1]) {
                FQ_LOGI("Q7.1 DOOR MISS: right-hand aim pose unavailable at trigger edge");
                return;
            }
            const XrPosef hand = ToVirtualPose(handLocalPoses_[1]);
            const Mat4 handMatrix = MatrixFromPose(hand);
            const float dx = -handMatrix.m[8];
            const float dy = -handMatrix.m[9];
            const float dz = -handMatrix.m[10];
            ProbeMegatonPlayerHouseDoorQ71(hand.position.x, hand.position.y, hand.position.z,
                                           dx, dy, dz);
        } else if (activateValue_ < 0.25f) {
            activateLatched_ = false;
        }
    }

    void UpdateDoorAimQ1700(double lootTime) {
        FQ_PERF_SCOPE(Interaction);
        if (IsFo3LoadingVisible() || Fo3LockpickFocus() || Fo3TerminalFocus() || Fo3DialogueFocus() || Fo3ScriptMessageFocus() || Fo3PipboyFocus() || !handPoseValid_[1]) {
            if (doorAimActiveQ1700_) {
                FQ_LOGI("Q16.13 HUD TARGET HIDE: sourceDoor=%08X reason=%s promptStorage=fixed-retained",
                        doorAimSourceQ1840_,
                        IsFo3LoadingVisible() ? "loading" : "invalid-hand-pose");
            }
            doorAimActiveQ1700_ = false;
            doorAimSourceQ1840_ = 0u;
            doorPromptValidQ1850_ = false;
            UpdateFo3LootSelection({},0,lootTime);
            return;
        }
        const XrPosef hand = ToVirtualPose(handLocalPoses_[1]);
        const Mat4 handMatrix = MatrixFromPose(hand);
        Fo3InteractionTarget target;
        const bool active = QueryFo3Interaction(
            hand.position.x,hand.position.y,hand.position.z,
            -handMatrix.m[8],-handMatrix.m[9],-handMatrix.m[10],target);
        UpdateFo3LootSelection(target,Fo3PipboyFocus()?0:lootScrollY_,lootTime);
        if (active) {
            if (doorAimSourceQ1840_ != target.reference ||
                std::strcmp(doorPromptQ1850_.data(),target.prompt.data()) != 0)
            {
                fo3fontdebug::LogBytes("Fo3InteractionTarget.prompt",target.prompt.data());
                doorPromptQ1850_ = target.prompt;
                fo3fontdebug::LogBytes("doorPrompt-buffer",doorPromptQ1850_.data());
            }
            if(target.talk&&doorAimSourceQ1840_!=target.reference)FQ_LOGI("DIALOGUE TARGET actor=%08X prompt=%s",target.reference,target.prompt.data());
            doorAimSourceQ1840_ = target.reference;
            doorPromptCrime_=target.crime;
            doorPromptValidQ1850_ = target.prompt[0] != '\0';
        } else {
            doorAimSourceQ1840_ = 0;
            doorPromptValidQ1850_ = false;
        }
        doorAimActiveQ1700_ = active;
    }

    void UpdatePlayerHurt(XrTime now) {
        if(!gPlayerSession||gPlayerSession->saveBlocked||!gSceneReady||
           gFo3Title.open||IsFo3LoadingVisible()||gSceneLoad.active){
            hurtOwner_=nullptr;
            return;
        }
        auto& player=gPlayerSession->player;
        const auto generation=player.ScriptRuntimeGeneration();
        const float damage=player.Snapshot().healthDamage;
        const bool samePlayer=hurtOwner_==&player&&hurtGeneration_==generation;
        const bool hurt=samePlayer&&damage>hurtDamage_&&player.Health()>0;
        hurtOwner_=&player;hurtGeneration_=generation;hurtDamage_=damage;
        if(!samePlayer)nextHurt_=0;
        if(!hurt||now<nextHurt_||gFo3FocusPaused||sessionState_!=XR_SESSION_STATE_FOCUSED)return;
        const auto& d=player.Definitions().pipboy;
        const auto quest=d.formNames.find("genericplayer"),topic=d.formNames.find("hit");
        const auto voice=d.formNames.find(player.PlayerFemale()?"playervoicefemale":"playervoicemale");
        if(quest==d.formNames.end()||topic==d.formNames.end()||voice==d.formNames.end())return;
        const auto lines=d.topics.find(topic->second);
        if(lines==d.topics.end())return;
        // GenericPlayer owns the original Hit responses for both player voices.
        std::vector<const fo3pipdata::Info*> choices;
        for(const auto& line:lines->second)
            if(line.quest==quest->second&&!line.responses.empty())choices.push_back(&line);
        if(choices.empty())return;
        const auto& line=*choices[hurtVoice_++%choices.size()];
        fo3audio::VoiceEffect(fo3pipdata::VoicePath(d,line,line.responses.front(),voice->second));
        nextHurt_=now+550000000;
    }
    #include "ui/pause/fo3-pause-actions.inc"

    void UpdatePlayerDeath(XrTime now) {
        if (!Fo3PlayerDead()) {
            death_={};
            return;
        }
        if (gFo3FocusPaused || IsFo3LoadingVisible() || gSceneLoad.active) {
            death_.Suspend();
            return;
        }
        if (death_.Begin()) {
            PauseFo3ResidentGameplayTime();
            CancelFo3Vats();
            ResetFo3Pipboy();
            gPipMenu.playingNote=0;
            EndFo3Dialogue("player death");
            Q230ChatStop("player death");
            CancelFo3Lockpick();
            CancelFo3Terminal();
            ShutdownFo3Movie();
            ResetFo3LevelUpDraftAfterDebug();
            gScriptMessagePanel={};
            gLootPanel={};
            gLootCursor.Target(0,0);
            doorAimActiveQ1700_=false;
            gFo3PauseMenu.Close();
            gFo3PauseOpen=false;
            fo3notify::Notifications().Clear();
            fo3audio::StopDialogueLane(0);
            fo3audio::StopDialogueLane(1);
            fo3audio::Context(fo3audio::DeathCell,true);
            fo3audio::NamedSound("MUSDeath");
            FQ_LOGI("PLAYER DEATH: checkpoint reload pending");
        }
        if (death_.Ready(now))
            BeginFo3SceneLoad({},true,true);
    }

    void ApplyAuthoredDoorFacingQ1810(const XrView& view) {
        const auto& arrival = GetFo3ArrivalFacingQ74();
        const float physicalHeadYaw = YawFromQuaternion(view.pose.orientation);
        if (!arrival.Apply(doorFacingSerialQ1810_, physicalHeadYaw, playerYaw_)) return;
        playerPosition_ = {0.0f, 0.0f, 0.0f};
        lastFrameTime_ = 0;
        FQ_LOGI("AUTHORED ARRIVAL FACING: destinationDoor=%08X XTELrz=%.4f physicalHeadYaw=%.4f playerYaw=%.4f serial=%llu",
                arrival.destination, arrival.gameYaw, physicalHeadYaw, playerYaw_,
                static_cast<unsigned long long>(arrival.serial));
    }

    void RenderFrame() {
        // Stop/write and arm outside the measured frame. Each token records
        // at most 4096 frames, including loading and non-rendered XR frames.
        fqperf::capture.BeginFrame();
        fqperf::FrameGuard perfFrameGuard;
        if(fqperf::capture.recording && !fqperf::capture.size) {
#ifdef FQ_OPTIMIZED_PROFILE
            const char* nativeVariant="profile-O2";
#else
            const char* nativeVariant="debug-default";
#endif
#ifdef FQ_ENABLE_VULKAN
            const bool vulkanProbe=fqvk::WorldProbeActive()&&!vulkanGameplay_;
#else
            const bool vulkanProbe=false;
#endif
            char model[PROP_VALUE_MAX]{};__system_property_get("ro.product.model",model);
            std::snprintf(fqperf::capture.configuration,sizeof(fqperf::capture.configuration),
                "source=%s native=%s hdrPolicy=reflection-before-main-clear headset=%s eye0=%dx%d eye1=%dx%d msaaAtStart=%d renderScale=%.2f cpuSkin=%d fastMaterial=%d lodRadius20=%d lodMinimal=%d lodClipBypass=%d terrainFusion=%d hdrRttRequested=%d renderer=%s vulkanProbe=%d benchmarkValid=%d",
                FQ_SOURCE_COMMIT,nativeVariant,model,eyes_[0].width,eyes_[0].height,eyes_[1].width,eyes_[1].height,
                vulkanGameplay_?1:q2060MsaaActive?q2060MsaaSamples:1,fqopaque::Options().scale,fqactor::CpuReference(),
                fqopaque::Options().fastMaterial,fqopaque::Options().lodRadius20,fqopaque::Options().lodMinimal,fqopaque::Options().lodClipBypass,!fo3terrain::LegacyLayers(),fqopaque::Options().hdrRtt,vulkanGameplay_?"vulkan":"gles",vulkanProbe,!vulkanProbe);
        }
        const auto waitStarted=fqopaque::Clock::now();
        XrFrameWaitInfo waitInfo{XR_TYPE_FRAME_WAIT_INFO};
        XrFrameState frameState{XR_TYPE_FRAME_STATE};
        if (!CheckXr(xrWaitFrame(session_, &waitInfo, &frameState), "xrWaitFrame")) return;
        const auto appFrameStarted=fqopaque::Clock::now();
        const double perfThreadStart=fqperf::capture.recording?fqperf::ThreadUs():-1;
        static uint64_t hitchSerial=0;
        fqframehitch::Trace hitch(++hitchSerial,[](uint64_t serial,uint64_t total,const fqframehitch::Span* spans,size_t count){
            FQ_LOGI("Q284 FRAME HITCH serial=%llu totalUs=%llu loading=%d",(unsigned long long)serial,(unsigned long long)total,IsFo3LoadingVisible());
            for(size_t i=0;i<count;++i)if(spans[i].us>=1000)FQ_LOGI("Q284 HITCH STAGE serial=%llu stage=%s us=%llu",(unsigned long long)serial,spans[i].name,(unsigned long long)spans[i].us);
        });
        auto& perf=fqperf::capture.current;
        if(fqperf::capture.recording) {
            perf.us[fqperf::Wait]=fqopaque::Micros(waitStarted);
            perf.loading=IsFo3LoadingVisible()||!gSceneReady;
            perf.periodUs=frameState.predictedDisplayPeriod/1000.0;
        }
        const double appCadenceUs=fqactor::lastFrame.time_since_epoch().count() ? std::chrono::duration<double,std::micro>(appFrameStarted-fqactor::lastFrame).count() : 0.0;
        fqactor::lastFrame=appFrameStarted;
        const auto beginStarted=fqopaque::Clock::now();
        XrFrameBeginInfo beginInfo{XR_TYPE_FRAME_BEGIN_INFO};
        bool frameBegun=false;
        {
            std::optional<fqmotion::DriverBoundary> runtimeBoundary;
            if(spacewarp_.Requested()&&!vulkanGameplay_)runtimeBoundary.emplace("frame-begin",spacewarpProducerReady_&&(spacewarpSerial_%180)==1);
            frameBegun=CheckXr(xrBeginFrame(session_, &beginInfo), "xrBeginFrame");
        }
        hitch.Mark("xrBegin");
        if(!frameBegun)return;
        if(fqperf::capture.recording)perf.us[fqperf::Begin]=fqopaque::Micros(beginStarted);
        const auto perfGlStart=fqgl::counters;
        // Advance the reserved owner once, even when gameplay and view updates
        // are excluded. It never auto-commits merely because staging is ready.
        PumpFo3ResidentWorkflow(sessionState_==XR_SESSION_STATE_FOCUSED);
        FlushFo3DeferredPlayerState(); // Also after cancellation on a non-rendered frame.
        hitch.Mark("resident+save");
        // Acquisition latches this even when the whole reservation completes
        // between frames. Rebase locomotion and require neutral raw controls.
        if(gFo3ResidentXrClock.Paused()&&!Fo3VatsFocus()){
            if(!Fo3PipboyFocus()){
                lastFrameTime_=0;residentInputBarrier_.Allow(true,false);
            }
        }
        const bool focusBlocked=sessionState_!=XR_SESSION_STATE_FOCUSED||!frameState.shouldRender;
        if(focusBlocked&&!gFo3FocusPaused)PauseFo3ResidentGameplayTime();
        gFo3FocusPaused=focusBlocked;
        if(focusBlocked || gFo3PauseOpen || IsFo3LoadingVisible() || gFo3Title.open){
            fqsettings::vignette=0;gConcussionShade=0;
        }
        if(focusBlocked){death_.Suspend();CancelFo3Vats();ResetFo3Unarmed();gFo3PauseMenu.Close();gFo3PauseOpen=false;PauseFo3Movie();}
        // Sample even on non-rendered/invalid-view frames. Resumption establishes
        // a fresh baseline before any gameplay consumer; XR tracking stays raw.
        (void)Fo3GameplayNow();
        const int64_t gameplayFrameTime=Fo3GameplayXrTime(
            static_cast<int64_t>(frameState.predictedDisplayTime));
        const double gameplaySeconds=static_cast<double>(gameplayFrameTime)*1e-9;
        fqpreview::clock.Tick(gameplaySeconds, !focusBlocked && gPlayerSession && gSceneReady &&
            !IsFo3LoadingVisible() && !gSceneLoad.active && !Fo3GameplayBlocked() && !Fo3MovieFocus());
        const uint64_t catalogStarted=fqloadprofile::NowUs();
        if(startup_.Game() && !startup_.Showing())fo3loadingvr::PrepareCatalog();
        const uint64_t catalogUs=fqloadprofile::NowUs()-catalogStarted;
        if(catalogUs>=16000u)
            fqloadprofile::Log("LOADING_UI_CATALOG generation=%llu prepareMs=%.1f",
                (unsigned long long)GetFo3LoadingGeneration(),catalogUs/1000.0);
        auto& loadingGpu=gLoadingGpuTimer;
        static uint64_t previousLoadingCpu=0;
        loadingGpu.Poll(gSceneLoadFrame);
        fqloading::budget.Begin(fqloading::Now(),uint64_t(std::max<int64_t>(1000,frameState.predictedDisplayPeriod/1000)),
            previousLoadingCpu,uint64_t(std::max(0.0,appCadenceUs)),uint64_t(loadingGpu.gpu.Mean()),IsFo3LoadingVisible()||!gSceneReady);

        if(gLoadingUploadFence) {
            const auto ready=glClientWaitSync(gLoadingUploadFence,0,0);
            if(ready==GL_ALREADY_SIGNALED||ready==GL_CONDITION_SATISFIED||ready==GL_WAIT_FAILED) {
                glDeleteSync(gLoadingUploadFence);gLoadingUploadFence=nullptr;
            } else fqloading::budget.gpuReady=false;
        }

        std::array<XrCompositionLayerProjectionView, 2> projectionViews{
            XrCompositionLayerProjectionView{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW},
            XrCompositionLayerProjectionView{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}
        };
        XrCompositionLayerProjection projectionLayer{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
        std::array<XrCompositionLayerProjectionView,2> effectViews{};
        XrCompositionLayerProjection effectLayer{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
        const XrCompositionLayerBaseHeader* layers[2]{};
        uint32_t layerCount = 0;
        bool spacewarpAttached=false;

        bool pipPoseUpdated=false;
        if (frameState.shouldRender) {
            std::array<XrView, 2> views{XrView{XR_TYPE_VIEW}, XrView{XR_TYPE_VIEW}};
            XrViewState viewState{XR_TYPE_VIEW_STATE};
            XrViewLocateInfo locateInfo{XR_TYPE_VIEW_LOCATE_INFO};
            locateInfo.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
            locateInfo.displayTime = frameState.predictedDisplayTime;
            locateInfo.space = localSpace_;

            const auto locateStarted=fqopaque::Clock::now();
            uint32_t viewCount = 0;
            if (CheckXr(xrLocateViews(session_, &locateInfo, &viewState,
                                     static_cast<uint32_t>(views.size()), &viewCount, views.data()),
                        "xrLocateViews") && viewCount == 2 &&
                (viewState.viewStateFlags & XR_VIEW_STATE_POSITION_VALID_BIT) &&
                (viewState.viewStateFlags & XR_VIEW_STATE_ORIENTATION_VALID_BIT)) {

                if(fqperf::capture.recording)perf.us[fqperf::Input]+=fqopaque::Micros(locateStarted);
                XrPosef loadingHead=views[0].pose;
                loadingHead.position.x=(views[0].pose.position.x+views[1].pose.position.x)*0.5f;
                loadingHead.position.y=(views[0].pose.position.y+views[1].pose.position.y)*0.5f;
                loadingHead.position.z=(views[0].pose.position.z+views[1].pose.position.z)*0.5f;
                const bool heightTracked=(viewState.viewStateFlags&(XR_VIEW_STATE_POSITION_TRACKED_BIT|XR_VIEW_STATE_ORIENTATION_TRACKED_BIT))==(XR_VIEW_STATE_POSITION_TRACKED_BIT|XR_VIEW_STATE_ORIENTATION_TRACKED_BIT);
                ObserveVrHeight(loadingHead.position.y,frameState.predictedDisplayTime,heightTracked);
                fo3loadingvr::SetHead(loadingHead.position.x,loadingHead.position.y,loadingHead.position.z,
                    loadingHead.orientation.x,loadingHead.orientation.y,loadingHead.orientation.z,loadingHead.orientation.w);
                ++gSceneLoadFrame;
                fo3loadingvr::gSlideshow.sounds.clear();
                fo3loadingvr::gAudioFrameGeneration=0;
                UpdatePlayerHurt(frameState.predictedDisplayTime);
                UpdatePlayerDeath(frameState.predictedDisplayTime);
                // All loading work advances once before stereo acquisition.
                // No scene uploads or preparation are dispatched from an eye.
                if(!gSceneReady && !gFo3Title.open) {
                    const uint64_t bootCallStarted=fqloadprofile::NowUs();
                    Q1030BootMegatonOnRender();
                    const uint64_t bootCallUs=fqloadprofile::NowUs()-bootCallStarted;
                    if(bootCallUs>=16000u)
                        fqloadprofile::Log("BOOT_DISPATCH generation=%llu dispatchMs=%.1f",
                            (unsigned long long)GetFo3LoadingGeneration(),bootCallUs/1000.0);
                }
                if(IsFo3LoadingVisible()) {
                    CancelFo3Vats();
                    loadingGpu.Begin(gSceneLoadFrame);
                    const uint64_t assetsStarted=fqloadprofile::NowUs();
                    fo3loadingvr::AdvanceAssets();
                    const uint64_t assetsUs=fqloadprofile::NowUs()-assetsStarted;
                    if(assetsUs>=16000u) {
                        static uint64_t slowAssetGeneration=~uint64_t{0};
                        static unsigned slowAssetReports=0u;
                        if(slowAssetGeneration!=GetFo3LoadingGeneration()) {
                            slowAssetGeneration=GetFo3LoadingGeneration();slowAssetReports=0u;
                        }
                        if(slowAssetReports++<12u)
                            fqloadprofile::Log("SLOW_LOADING_UI_ASSETS generation=%llu advanceMs=%.1f",
                                (unsigned long long)GetFo3LoadingGeneration(),assetsUs/1000.0);
                    }
                    ProcessQ74TransitionRequest();
                }
                {FQ_PERF_SCOPE(Input);SyncInput(frameState.predictedDisplayTime);}
                hitch.Mark("locate+loading+input");
                const auto gameplayStarted=fqopaque::Clock::now();
                // One world clock shared by exterior lighting, resident PACK
                // selection and unloaded XTEL scheduling. Never fast-forward
                // across a loading screen or headset focus interruption.
                const int64_t clockNs=gameplayFrameTime;
                static int64_t previousWorldClockNs=0;
                if(!IsFo3LoadingVisible() && !gFo3Title.open) {
                {FQ_PERF_SCOPE(Scripts);
                if (!Fo3GameplayBlocked() && gPlayerSession && !Fo3PipboyFocus() && !gPlayerSession->saveBlocked && gSceneReady &&
                    !IsFo3LoadingVisible() && sessionState_==XR_SESSION_STATE_FOCUSED &&
                    previousWorldClockNs>0 && clockNs>previousWorldClockNs) {
                    const double seconds=std::clamp(double(clockNs-previousWorldClockNs)*1e-9,0.0,0.25);
                    const bool scriptMenu=Fo3ScriptMessageFocus();
                    if(!scriptMenu)gPlayerSession->player.AdvanceGameClock(seconds);
                    auto& scriptPlayer=gPlayerSession->player;
                    fo3worldscript::Register();
                    if(!scriptMenu){
                        fo3worldscript::seconds+=seconds;
                        fo3worldfx::Advance(fo3worldscript::seconds);
                    }
                    scriptPlayer.SetScriptRuntimeClock(fo3worldscript::seconds,scriptMenu?0:seconds);
                    // Trigger occupancy accounts for the player's width while
                    // heading checks continue to use the tracked view.
                    const float bodyCentreY=(FLOOR_Y+playerPosition_.y+gQ210Head[1])*.5f;
                    scriptPlayer.SetScriptPlayerLocation(
                        gSceneCenterXQ1730+gQ210Head[0]*FO3_UNITS_PER_METRE_Q715,
                        gSceneCenterYQ1730-(gQ210Head[2]-SCENE_FORWARD)*FO3_UNITS_PER_METRE_Q715,
                        gSceneFloorZQ1730+(bodyCentreY-FLOOR_Y)*FO3_UNITS_PER_METRE_Q715,
                        gCurrentCellFormId,gExteriorWorldspaceQ1890,GetFo3PlayerCollisionRadius()*FO3_UNITS_PER_METRE_Q715,
                        gPlayerSeat.seated?&gPlayerSeat.sitting.actorOrigin:nullptr);
                    scriptPlayer.SetScriptPlayerHeading(gQ210Head[3]);
                    if(!scriptMenu)fo3worldscript::SpeechTick();
                    if(!scriptMenu&&!Fo3PipboyFocus())
                        scriptPlayer.RestoreActionPoints(float(seconds)*scriptPlayer.Definitions().weapons.vats.restoreRate);
                    if(!scriptMenu&&!Fo3PipboyFocus()){
                        scriptPlayer.AdvanceAid(seconds);
                        std::string effectError;
                        if(!scriptPlayer.AdvancePlacedEffects(seconds,effectError))
                            FQ_LOGI("Placed enchantment update failed: %s",effectError.c_str());
                    }
                    // Discover resident identities at 4 Hz or a publication change;
                    // drive quest cadence every application frame, not per eye.
                    struct Q230ScriptedStatics {
                        uint64_t revision=~uint64_t{0};
                        const GpuObject* storage=nullptr;
                        size_t count=0;
                        std::vector<uint32_t> ids;
                    };
                    static Q230ScriptedStatics q230Statics;
                    static std::vector<uint32_t> scriptedResidents;
                    static uint64_t scriptActorResidence=~uint64_t{0};
                    static double scriptResidenceElapsed=0;
                    scriptResidenceElapsed=std::min(.5,scriptResidenceElapsed+seconds);
                    const uint64_t revision=gFo3VisualPublication.Revision();
                    const bool staticChanged=!revision||q230Statics.revision!=revision||q230Statics.storage!=gObjects.data()||q230Statics.count!=gObjects.size();
                    uint64_t q230ScanUs=0;
                    if(!scriptMenu&&(scriptResidenceElapsed>=.25||staticChanged||scriptActorResidence!=gQ230NpcResidenceRevision)){
                        fo3worldscript::Events();
                        const auto q230ScanStart=fqopaque::Clock::now();
                        if(staticChanged){
                            q230Statics.ids.clear();
                            for(const auto& object:gObjects)
                                if(object.refFormId&&scriptPlayer.HasReferenceEvent(object.refFormId,"GameMode"))q230Statics.ids.push_back(object.refFormId);
                            q230Statics.revision=revision;q230Statics.storage=gObjects.data();q230Statics.count=gObjects.size();
                        }
                        scriptedResidents=q230Statics.ids;
                        scriptPlayer.AppendResidentGameModeReferences(scriptedResidents);
                        scriptActorResidence=gQ230NpcResidenceRevision;
                        scriptResidenceElapsed=0;q230ScanUs=fqopaque::Micros(q230ScanStart);
                    }
                    if(!scriptMenu)fo3worldscript::TriggerTick();
                    const auto q230PumpStart=fqopaque::Clock::now();
                    if(!Fo3ResidentFrameBlocked()){
                        scriptPlayer.PumpWorldAwareGameMode(seconds,scriptedResidents,
                        [&](std::unique_ptr<fo3player::ScriptTransactionPlan> plan){
                            std::string error;
                            if(PublishFo3DialogueReferences(scriptPlayer,*plan,error))return true;
                            const auto ticket=BeginFo3ResidentPreparedWorkflow({},std::move(plan));
                            if(!ticket)return false;
                            gFo3ResidentGameplayTicket=ticket;
                            FlushFo3PlayerState();return true;
                        },scriptMenu);
                        if(fqperf::capture.recording){
                            const auto& stats=scriptPlayer.LastGameModeWork();
                            auto& frame=fqperf::capture.current;
                            frame.gameModeQuests=stats.quests;frame.gameModeReferences=stats.references;
                            frame.gameModeReadOnly=stats.readOnly;frame.gameModeTransactions=stats.transactions;
                        }
                    }
                    const uint64_t q230PumpUs=fqopaque::Micros(q230PumpStart);
                    if(fqperf::capture.recording)fqperf::capture.current.gameModePumpUs=q230PumpUs;
                    static double nextScriptReport=0;static unsigned q230SlowReports=0;
                    if(fo3worldscript::seconds>=nextScriptReport||(q230PumpUs>=8000u&&q230SlowReports++<12u)){
                        nextScriptReport=fo3worldscript::seconds+30;
                        FQ_LOGI("Q289 GAMEMODE CPU: scanUs=%llu executeUs=%llu staticRefs=%zu residentRefs=%zu indexed=1",
                            (unsigned long long)q230ScanUs,(unsigned long long)q230PumpUs,q230Statics.ids.size(),scriptedResidents.size());
                    }
                    if(!Fo3ResidentFrameBlocked()){
                        fo3worldscript::Actions();
                        if(Fo3AppearanceFocus())if(const auto* screen=fo3chargen::Screen())
                            fo3worldscript::AdvanceMenuDisplay(screen->refFormId,scriptMenu?seconds:0);
                        if(!Fo3ResidentFrameBlocked())fo3worldscript::Animate();
                    }
                }
                }
                static int64_t lastAudioPose=0;
                if(gPlayerSession&&gSceneReady&&!Fo3PlayerDead()&&sessionState_==XR_SESSION_STATE_FOCUSED&&
                   (clockNs-lastAudioPose>=250000000||clockNs<lastAudioPose)){
                    lastAudioPose=clockNs;
                    fo3audio::Listener ear;
                    ear.cell=gCurrentCellFormId;ear.world=gExteriorWorldspaceQ1890;
                    ear.x=gSceneCenterXQ1730+gQ210Head[0]*FO3_UNITS_PER_METRE_Q715;
                    ear.y=gSceneCenterYQ1730-(gQ210Head[2]-SCENE_FORWARD)*FO3_UNITS_PER_METRE_Q715;
                    ear.z=gSceneFloorZQ1730+(gQ210Head[1]-FLOOR_Y)*FO3_UNITS_PER_METRE_Q715;
                    ear.yaw=gQ210Head[3];ear.hour=gPlayerSession->player.Snapshot().gameHour;
                    ear.weather=fo3tod::gRuntime.weatherFormId;ear.states=CaptureFo3ReferenceState();
                    fo3audio::UpdateListener(std::move(ear));
                }
                if (gPlayerSession) fo3tod::gTestHour=gPlayerSession->player.Snapshot().gameHour;
                if (!gFo3Environment.interior) UpdateFo3TimeOfDay(0.0f,clockNs);
                if (!gFo3Environment.interior && fo3tod::gRuntime.ready) {
                    UpdateFo3FogPower(
                        fo3tod::gTestHour,
                        fo3tod::gRuntime.climate.sunriseBegin,
                        fo3tod::gRuntime.climate.sunriseEnd,
                        fo3tod::gRuntime.climate.sunsetBegin,
                        fo3tod::gRuntime.climate.sunsetEnd);
                }
                ApplyAuthoredDoorFacingQ1810(views[0]);
                if (!Fo3GameplayBlocked() && !IsFo3LoadingVisible()) {
                    XrView playerHead=views[0];playerHead.pose.position=loadingHead.position;
                    UpdatePlayer(playerHead, frameState.predictedDisplayTime,
                        (viewState.viewStateFlags&(XR_VIEW_STATE_POSITION_TRACKED_BIT|XR_VIEW_STATE_ORIENTATION_TRACKED_BIT))==(XR_VIEW_STATE_POSITION_TRACKED_BIT|XR_VIEW_STATE_ORIENTATION_TRACKED_BIT));
                } else {
                    // Consume stick edges and physical lowering while menus
                    // pause locomotion, so closing a menu cannot toggle sneak.
                    if(!gPlayerSeat.Active()){
                        sneak_.Step((heightTracking_.MappedHeight(loadingHead.position.y,vrSettings_)+seatedLift_),heightTracking_.headTracked,false,sneakDown_,
                            float(frameState.predictedDisplayPeriod)*1e-9f,vrSettings_.physicalCrouch&&!seatedMapped_,vrSettings_.crouchDrop,vrSettings_.adjustment);
                        gPlayerSneakDrop=sneak_.drop;
                        if(gPlayerSession)gPlayerSession->player.SetSneaking(sneak_.sneaking);
                    }
                    lastFrameTime_ = 0;gVrLean={};gVrLeanFade=0;
                }
                hitch.Mark("scripts+player");
                fqperf::Scope vrInteractionUpdate(fqperf::VrInteractionUpdate);
                fqperf::Scope playerRigUpdate(fqperf::PlayerRigUpdate);
                // Q21.0: drive the Fallout body root from the exact virtual
                // HMD/controller poses used by locomotion and interaction.
                XrPosef q210HeadLocal=views[0].pose;
                const auto centreOrientation=fo3vr::CentreOrientation(
                    {views[0].pose.orientation.x,views[0].pose.orientation.y,views[0].pose.orientation.z,views[0].pose.orientation.w},
                    {views[1].pose.orientation.x,views[1].pose.orientation.y,views[1].pose.orientation.z,views[1].pose.orientation.w});
                q210HeadLocal.orientation={centreOrientation.x,centreOrientation.y,centreOrientation.z,centreOrientation.w};
                q210HeadLocal.position.x=(views[0].pose.position.x+views[1].pose.position.x)*0.5f;
                q210HeadLocal.position.y=(views[0].pose.position.y+views[1].pose.position.y)*0.5f;
                q210HeadLocal.position.z=(views[0].pose.position.z+views[1].pose.position.z)*0.5f;
                const XrPosef q210VirtualHead = ToVirtualPose(q210HeadLocal);
                XrPosef q210Left{};
                XrPosef q210Right{};
                const bool q210LeftValid =
                    gripHandPoseValid_[0];
                const bool q210RightValid =
                    gripHandPoseValid_[1];
                if (q210LeftValid) {
                    q210Left = ToVirtualPose(
                        gripHandLocalPoses_[0]);
                }
                if (q210RightValid) {
                    q210Right = ToVirtualPose(
                        gripHandLocalPoses_[1]);
                }
                SynchronizeFo3PipboyEquipment();
                if(!IsFo3LoadingVisible())Q210EnsurePlayerBody();
                SetFo3PlayerBodyTrackingQ210(
                    q210VirtualHead.position.x,
                    q210VirtualHead.position.y,
                    q210VirtualHead.position.z,
                    YawFromQuaternion(q210VirtualHead.orientation),
                    playerYaw_,
                    ScaledLocal(views[0].pose.position).y+sneak_.offset*Fo3PlayerTrackingScale(),
                    q210LeftValid,
                    q210Left.position.x, q210Left.position.y, q210Left.position.z,
                    q210Left.orientation.x, q210Left.orientation.y,
                    q210Left.orientation.z, q210Left.orientation.w,
                    q210RightValid,
                    q210Right.position.x, q210Right.position.y, q210Right.position.z,
                    q210Right.orientation.x, q210Right.orientation.y,
                    q210Right.orientation.z, q210Right.orientation.w,
                    fingerTriggerValue_[0], fingerGripValue_[0],
                    fingerTriggerTouched_[0], fingerThumbTouched_[0],
                    fingerTriggerValue_[1], fingerGripValue_[1],
                    fingerTriggerTouched_[1], fingerThumbTouched_[1]);

                pipPoseUpdated=true;
                ++gStereoFrame;
                fqactor::player={};fqactor::npc={};
                SynchronizeFo3PipboyEquipment();
                if(!IsFo3LoadingVisible() && Q210EnsurePlayerBody())Q211UpdatePlayerRig();
                playerRigUpdate.Finish();
                const auto pipHead=MatrixFromPose(q210VirtualHead);
                const auto headTracking=fo3vr::LocationTracking(viewState.viewStateFlags,
                    XR_VIEW_STATE_POSITION_VALID_BIT|XR_VIEW_STATE_ORIENTATION_VALID_BIT,
                    XR_VIEW_STATE_POSITION_TRACKED_BIT|XR_VIEW_STATE_ORIENTATION_TRACKED_BIT);
                gVrHeadTracking=headTracking;
                for(int side=0;side<2;++side)gGripPositionTracked[side]=gripHandTracked_[side];
                gVrLeftGripTracking={gripHandPoseValid_[0],gripHandTracked_[0]};
                gVrLeftAimTracking={handPoseValid_[0],pipLeftAimTracked_};
                fqperf::Scope vatsUpdate(fqperf::VatsUpdate);
                const bool vatsOwned=UpdateFo3Vats(double(frameState.predictedDisplayTime)*1e-9,gameplaySeconds,
                    fingerTriggerValue_[0],fingerTriggerValue_[1],activateDownQ1700_,pipBackDown_,
                    sessionState_==XR_SESSION_STATE_FOCUSED&&q210RightValid);
                vatsUpdate.Finish();
                if(vatsOwned){
                    activateLatched_=true;
                    if(!Fo3VatsFocus()){
                        vatsRelease_.Hold(fingerTriggerValue_[0],fingerTriggerValue_[1],activateDownQ1700_,pipBackDown_);
                        // Rebase the clock without requiring a held weapon grip to go neutral.
                        (void)Fo3GameplayXrTime(frameState.predictedDisplayTime);
                    }
                }
                const bool transferWasOpen=gTransfer.reference!=0;
                const bool transferX=barterConfirmDown_&&!transferXDown_;
                const bool transferA=activateDownQ1700_&&!transferADown_;
                const bool transferB=pipBackDown_&&!transferBDown_;
                transferXDown_=barterConfirmDown_;transferADown_=activateDownQ1700_;transferBDown_=pipBackDown_;
                if(Fo3GameplayBlocked()||IsFo3LoadingVisible()||Fo3PipboyFocus()||Fo3DialogueFocus()||Fo3ScriptMessageFocus()||
                   Fo3LevelUpFocus()||Fo3LockpickFocus()||Fo3TerminalFocus()||!gPlayerSession)gTransfer.reference=0;
                if(gTransfer.reference&&(gTransferCell_!=gCurrentCellFormId||gPlayerSession->player.PlayerControlDisabled(0)||
                    std::hypot(gQ210Head[0]-gTransfer.anchor[0],gQ210Head[1]-gTransfer.anchor[1],
                               gQ210Head[2]-gTransfer.anchor[2])>fo3npc::DialoguePolicy::LeaveRange))gTransfer.reference=0;
                bool dialogueControls=vatsOwned;
                const bool movieControls=Fo3MovieFocus();
                fqperf::Scope menuUpdate(fqperf::MenuUpdate);
                if(!Fo3PlayerDead())UpdateFo3Movie(gameplaySeconds,q210RightValid&&activateDownQ1700_,q210RightValid&&pipBackDown_,
                    !Fo3GameplayBlocked()&&!IsFo3LoadingVisible()&&sessionState_==XR_SESSION_STATE_FOCUSED,
                    q210RightValid&&sessionState_==XR_SESSION_STATE_FOCUSED,gQ210Head);
                if(!Fo3GameplayBlocked()&&!vatsOwned) {
                    // A held weapon owns the hands until it is stowed or released.
                    const bool weaponInHand=WeaponHeld()||weaponruntime::stim.hand>=0||gQ220Grab[0].active||gQ220Grab[1].active;
                    if(weaponInHand&&gPipActivation.phase!=fo3pip::Phase::Dormant){
                        gPipActivation.Reset();gPipMenu.dirty=true;
                    }
                    const bool nameControls=movieControls||Fo3PlayerNameFocus()||Fo3SpecialBookFocus()||Fo3TagSkillsFocus()||Fo3AppearanceFocus();
                    UpdateFo3AppearanceMenu(gameplaySeconds,q210RightValid?turnX_:0,q210RightValid?lootScrollY_:0,
                        q210RightValid&&activateDownQ1700_,q210RightValid&&pipBackDown_,sessionState_==XR_SESSION_STATE_FOCUSED&&q210RightValid,gQ210Head);
                    UpdateFo3TagSkills(gameplaySeconds,q210RightValid?lootScrollY_:0,
                        q210RightValid&&activateDownQ1700_,q210RightValid&&pipBackDown_,sessionState_==XR_SESSION_STATE_FOCUSED&&q210RightValid,gQ210Head);
                    const auto* book=Fo3SpecialBookFocus()&&!IsFo3LoadingVisible()&&fo3menuui::BookFrame().Ensure()
                        ?&fo3menuui::BookFrame().timing:nullptr;
                    UpdateFo3SpecialBook(gameplaySeconds,q210RightValid?turnX_:0,q210RightValid?lootScrollY_:0,
                        q210RightValid&&activateDownQ1700_,q210RightValid&&pipBackDown_,sessionState_==XR_SESSION_STATE_FOCUSED&&q210RightValid,gQ210Head,
                        book,q210LeftValid&&fingerTriggerValue_[0]>.65f,q210RightValid&&fingerTriggerValue_[1]>.65f,
                        q210LeftValid&&barterConfirmDown_);
                    UpdateFo3PlayerName(gameplaySeconds,q210RightValid?turnX_:0,q210RightValid?lootScrollY_:0,
                        q210RightValid&&activateDownQ1700_,q210RightValid&&pipBackDown_,sessionState_==XR_SESSION_STATE_FOCUSED&&q210RightValid,gQ210Head);
                    UpdateFo3LevelUp(gameplaySeconds,
                        q210RightValid?lootScrollY_:0,
                        q210RightValid&&activateDownQ1700_,
                        q210RightValid&&pipBackDown_,
                        sessionState_==XR_SESSION_STATE_FOCUSED);
                    fqperf::Scope pipboyUpdate(fqperf::PipboyUpdate);
                    const bool wasExpanded=gPipActivation.expanded;
                    const bool panelAllowed=gSceneReady&&gPipAppearanceWorn&&!weaponInHand&&!nameControls&&
                        !Fo3LevelUpFocus()&&!Fo3LockpickFocus()&&!Fo3TerminalFocus()&&!IsFo3LoadingVisible()&&
                        !Fo3PlayerDead()&&!Fo3DialogueFocus()&&!Fo3BarterFocus()&&!gTransfer.reference&&
                        !gFo3PauseOpen&&headTracking.tracked&&sessionState_==XR_SESSION_STATE_FOCUSED;
                    UpdateFo3Pipboy(gStereoFrame,double(frameState.predictedDisplayTime)*1e-9,pipHead.m,
                        gVrPipTracking.Step(gSceneReady&&gPipAppearanceWorn&&!weaponInHand&&!(Fo3LockpickFocus()||Fo3TerminalFocus())&&!Fo3LevelUpFocus(),IsFo3LoadingVisible(),sessionState_==XR_SESSION_STATE_FOCUSED,
                            headTracking,{gripHandPoseValid_[0],gripHandTracked_[0]},{handPoseValid_[0],pipLeftAimTracked_},
                            double(frameState.predictedDisplayTime)*1e-9),
                        q210RightValid&&!Fo3LevelUpFocus()?turnX_:0,
                        q210RightValid&&!Fo3LevelUpFocus()?lootScrollY_:0,
                        q210RightValid&&!Fo3LevelUpFocus()&&activateDownQ1700_,
                        q210RightValid&&!Fo3LevelUpFocus()&&pipBackDown_,fingerGripValue_[0],fingerTriggerValue_[1],
                        q210LeftValid&&barterConfirmDown_,q210LeftValid&&ReadBoolActionQ1699(pipYAction_,handPaths_[0]),fingerGripValue_[1],
                        ReadBoolActionQ1699(pipExpandAction_,handPaths_[0]),panelAllowed);
                    if(!wasExpanded&&gPipActivation.expanded)expandedPipHead_=pipHead;
                    pipboyUpdate.Finish();
                    const bool terminalControls=Fo3TerminalFocus();
                    UpdateFo3Terminal(gameplaySeconds,q210RightValid?turnX_:0,q210RightValid?lootScrollY_:0,
                        activateDownQ1700_,pipBackDown_,sessionState_==XR_SESSION_STATE_FOCUSED&&q210RightValid,
                        fingerTriggerValue_[1],fingerGripValue_[0]>.25f||fingerGripValue_[1]>.25f);
                    const bool lockControls=Fo3LockpickFocus();
                    UpdateFo3Lockpick(gameplaySeconds,
                        q210RightValid?turnX_:0,q210RightValid?fingerTriggerValue_[1]:0,
                        activateDownQ1700_,pipBackDown_,sessionState_==XR_SESSION_STATE_FOCUSED&&q210RightValid,pipHead.m,fingerGripValue_[0]>.25f||fingerGripValue_[1]>.25f);
                    const bool scriptControls=nameControls||Fo3ScriptMessageFocus();
                    UpdateFo3ScriptMessage(gameplaySeconds,
                        q210RightValid?lootScrollY_:0,q210RightValid&&activateDownQ1700_,
                        q210RightValid&&pipBackDown_,sessionState_==XR_SESSION_STATE_FOCUSED);
                    if(Fo3ScriptMessageFocus())ResetFo3Pipboy();
                    if(Fo3LevelUpFocus())ResetFo3Pipboy();
                    dialogueControls=terminalControls||Fo3TerminalInputBlocked()||lockControls||Fo3LockpickFocus()||
                        Fo3DialogueFocus()||scriptControls||Fo3ScriptMessageFocus()||Fo3LevelUpFocus();
                    menuUpdate.Finish();
                    fqperf::Scope dialogueUpdate(fqperf::DialogueUpdate);
                    const bool dialogueInput=!(lockControls||Fo3LockpickFocus()||terminalControls||Fo3TerminalInputBlocked()||
                        scriptControls||Fo3ScriptMessageFocus()||Fo3LevelUpFocus());
                    UpdateFo3Dialogue(gameplaySeconds,
                        dialogueInput&&q210RightValid?lootScrollY_:0,
                        dialogueInput&&q210RightValid&&activateDownQ1700_,
                        dialogueInput&&q210RightValid&&pipBackDown_,
                        dialogueInput&&sessionState_==XR_SESSION_STATE_FOCUSED,q210RightValid?turnX_:0,q210RightValid?fingerTriggerValue_[1]:0,
                        q210LeftValid?fingerTriggerValue_[0]:0,q210LeftValid&&barterConfirmDown_);
                    dialogueUpdate.Finish();
                    if(dialogueControls&&activateDownQ1700_)activateLatched_=true;
                    {
                        FQ_PERF_SCOPE(WeaponUpdate);
                        WeaponUpdate(gameplaySeconds,(dialogueControls||gPlayerSeat.Active()||seatConsumeB_)?false:pipBackDown_,dialogueControls||nameControls||GetFo3LootPanel().reference||gPlayerSeat.Busy());
                    }
                    fqperf::Scope unarmedUpdate(fqperf::UnarmedUpdate);
                    std::array<std::optional<fo3vr::V>,2> fistTracking{};
                    if(!dialogueControls&&!Fo3DialogueFocus()&&!Fo3MovieFocus()&&!Fo3PipboyFocus()&&
                       !gPlayerSeat.Busy()&&!GetFo3LootPanel().reference&&headTracking.tracked&&
                       sessionState_==XR_SESSION_STATE_FOCUSED){
                        for(size_t hand=0;hand<fistTracking.size();++hand)if(gripHandTracked_[hand]){
                            const auto& grip=gripHandLocalPoses_[hand].position;
                            const auto& head=q210HeadLocal.position;
                            fistTracking[hand]=fo3vr::V{grip.x-head.x,grip.y-head.y,grip.z-head.z};
                        }
                    }
                    UpdateFo3Unarmed(gameplaySeconds,playerYaw_,fistTracking);
                    unarmedUpdate.Finish();
                    if(Fo3PipboyFocus())snapTurnLatched_=std::fabs(turnX_)>=.30f;
                    {
                        FQ_PERF_SCOPE(ScriptSounds);
                        DeliverFo3ScriptSounds();
                    }
                }else ResetFo3Unarmed();
                menuUpdate.Finish();
                if(vatsOwned||!Fo3GameplayBlocked()){
                    for(int hand=0;hand<2;++hand)if(gWeaponHaptic[hand]>0){
                        XrHapticActionInfo info{XR_TYPE_HAPTIC_ACTION_INFO};info.action=weaponHapticAction_;info.subactionPath=handPaths_[hand];
                        XrHapticVibration pulse{XR_TYPE_HAPTIC_VIBRATION};pulse.amplitude=gWeaponHaptic[hand];pulse.duration=20000000;pulse.frequency=XR_FREQUENCY_UNSPECIFIED;
                        xrApplyHapticFeedback(session_,&info,reinterpret_cast<XrHapticBaseHeader*>(&pulse));gWeaponHaptic[hand]=0;
                    }
                }
                // Q20.13: loading freezes player motion, not world preparation.
                // Keep CELL/terrain/LOD streaming alive beneath the overlay.
                const XrPosef q1890VirtualHead = q210VirtualHead;
                vrInteractionUpdate.Finish();
                if(fqperf::capture.recording)perf.us[fqperf::Gameplay]+=fqopaque::Micros(gameplayStarted);
                { FQ_PERF_SCOPE(Streaming);
                hitch.Mark("interactions");
                UpdateFo3ExteriorStreamingQ1890(q1890VirtualHead.position.x,
                                                q1890VirtualHead.position.z); }
                const auto interactionsStarted=fqopaque::Clock::now();
                if(IsFo3LoadingVisible())ResetFo3Pipboy();
                if(!Fo3GameplayBlocked()&&!vatsOwned) {
                    // Q24.0 local DOOR state advances once per gameplay frame, not per eye.
                    UpdateFo3InteriorDoorsQ2400();
                    if(!gTransfer.reference)UpdateDoorAimQ1700(gameplaySeconds);
                    if(!dialogueControls&&!Fo3PipboyFocus()&&!Fo3BarterFocus()&&!Fo3LevelUpFocus()&&
                       !IsFo3LoadingVisible()&&sessionState_==XR_SESSION_STATE_FOCUSED&&!gTransfer.reference&&transferX&&
                       q210LeftValid&&GetFo3LootPanel().reference&&gPlayerSession&&!gPlayerSession->player.PlayerControlDisabled(0)){
                        const auto panelRevision=gTransfer.displayRevision;gTransfer={};gTransfer.displayRevision=panelRevision;gTransfer.reference=GetFo3LootPanel().reference;
                        gTransferCell_=gCurrentCellFormId;gTransfer.anchor=GetFo3LootPanel().anchor;
                        gTransfer.name=GetFo3LootPanel().title;gTransfer.leftDown=fingerTriggerValue_[0]>.5f;gTransfer.rightDown=fingerTriggerValue_[1]>.5f;
                        gTransfer.Refresh(gPlayerSession->player);
                    }else if(gTransfer.reference&&sessionState_==XR_SESSION_STATE_FOCUSED){
                        if(gTransfer.Input(gPlayerSession->player,gameplaySeconds,lootScrollY_,transferA,transferB,transferX,turnX_,fingerTriggerValue_[0],fingerTriggerValue_[1]))
                            FlushFo3PlayerState();
                    }
                    if(transferWasOpen||gTransfer.reference){
                        dialogueControls=true;
                        if(activateDownQ1700_)activateLatched_=true;
                    }
                    if (!dialogueControls && !Fo3DialogueFocus() && !Fo3ScriptMessageFocus() && gPipInput.WorldA(activateDownQ1700_) && !activateLatched_) {
                        activateLatched_ = true;
                        if(gPlayerSession&&gPlayerSession->player.PlayerControlDisabled(0)){
                            const auto sound=gPlayerSession->player.Snapshot().noActivationSound;
                            if(sound)fo3audio::SoundEvent(sound);
                        }else if (handPoseValid_[1]) {
                            const XrPosef handQ1700 = ToVirtualPose(handLocalPoses_[1]);
                            const Mat4 handMatrixQ1700 = MatrixFromPose(handQ1700);
                            (void)ActivateFo3Interaction(
                                    handQ1700.position.x, handQ1700.position.y, handQ1700.position.z,
                                    -handMatrixQ1700.m[8], -handMatrixQ1700.m[9], -handMatrixQ1700.m[10]);
                        }
                    } else if (!activateDownQ1700_) {
                        activateLatched_ = false;
                    }
                }
                FlushFo3DeferredPlayerState();
                hitch.Mark("streaming+doors+save");

                if(fqperf::capture.recording)perf.us[fqperf::Gameplay]+=fqopaque::Micros(interactionsStarted);
                const auto lootViewer=ToVirtualPose(loadingHead);
                const auto& lootPanel=GetFo3LootPanel();
                lootPanelYaw_=std::atan2(lootViewer.position.x-lootPanel.anchor[0],lootViewer.position.z-lootPanel.anchor[2]);
                for (uint32_t eye = 0; eye < 2; ++eye) {
                    const auto pose = ToVirtualPose(views[eye].pose);
                    const auto vp = Multiply(ProjectionFromFov(views[eye].fov, 0.04f,
                        125000.0f / FO3_UNITS_PER_METRE_Q715), ViewFromPose(pose));
                    std::copy(vp.m, vp.m+16, gStereoMvp[eye]);
                }
                auto centrePose = ToVirtualPose(views[0].pose);
                const auto rightPose = ToVirtualPose(views[1].pose);
                centrePose.position = {(centrePose.position.x+rightPose.position.x)*0.5f,
                    (centrePose.position.y+rightPose.position.y)*0.5f,
                    (centrePose.position.z+rightPose.position.z)*0.5f};
                // Enclose both eyes' near-plane corners, including asymmetric FOVs.
                // A head-centred 5.5 cm sphere can end inside the left eye's near plane.
                const auto& centre=centrePose.position;
                const auto& right=rightPose.position;
                const float halfIpd=std::hypot(right.x-centre.x,right.y-centre.y,right.z-centre.z);
                float radius=0;
                for(unsigned eye=0;eye<2;++eye){
                    const auto& fov=views[eye].fov;
                    const float x=std::max(std::abs(std::tan(fov.angleLeft)),std::abs(std::tan(fov.angleRight)));
                    const float y=std::max(std::abs(std::tan(fov.angleDown)),std::abs(std::tan(fov.angleUp)));
                    radius=std::max(radius,halfIpd+.04f*std::sqrt(1+x*x+y*y));
                }
                gFirstPersonEyeClearance={centre.x,centre.y,centre.z,radius};
                // Shared mirror uses the midpoint camera and the union of eye FOVs.
                // Keep a small angular border for distortion at the water edge.
                XrFovf mirrorFov{std::min(views[0].fov.angleLeft,views[1].fov.angleLeft)-0.02f,
                    std::max(views[0].fov.angleRight,views[1].fov.angleRight)+0.02f,
                    std::max(views[0].fov.angleUp,views[1].fov.angleUp)+0.02f,
                    std::min(views[0].fov.angleDown,views[1].fov.angleDown)-0.02f};
                const auto mirrorProjection = ProjectionFromFov(mirrorFov,0.04f,
                    125000.0f / FO3_UNITS_PER_METRE_Q715);
                auto mirrorCamera = ViewFromPose(centrePose);
                const auto mirrorVp = Multiply(mirrorProjection,mirrorCamera);
                std::copy(mirrorVp.m,mirrorVp.m+16,gStereoReflectionMvp);
                mirrorCamera.m[12]=mirrorCamera.m[13]=mirrorCamera.m[14]=0;
                const auto mirrorSky = Multiply(mirrorProjection,mirrorCamera);
                std::copy(mirrorSky.m,mirrorSky.m+16,gStereoReflectionSkyMvp);
                gStereoReflectionEye[0]=centrePose.position.x;
                gStereoReflectionEye[1]=centrePose.position.y;
                gStereoReflectionEye[2]=centrePose.position.z;
                gStereoMvpReady = true;
                fqmotion::requested=spacewarpProducerReady_&&gSceneReady&&
                    !IsFo3LoadingVisible()&&sessionState_==XR_SESSION_STATE_FOCUSED&&!Fo3GameplayBlocked()&&!gPlayerSeat.Busy();
                QActorPrepareStereoFrame();
                if(gPlayerSession&&!Fo3GameplayBlocked()&&!IsFo3LoadingVisible())fo3sneakui::Prepare(gPlayerSession->player,gPlayerSneakIndicator);
                hitch.Mark("actorPrep");
                if(gPlayerSession&&gSceneReady&&!IsFo3LoadingVisible()&&!Fo3GameplayBlocked()&&!Fo3DialogueFocus()&&!Fo3PipboyFocus()&&!gFo3PauseOpen){
                    fo3pipdata::Location location;
                    if(gPlayerSession->player.ScriptReferenceLocation(fo3player::PlayerRef,location)){
                        static fo3compass::Frame targets;static double refresh=0;static uint32_t cell=0,world=0;
                        const double now=std::chrono::duration<double>(Fo3GameplayNow().time_since_epoch()).count();
                        if(now>=refresh||cell!=location.cell||world!=location.world){targets=fo3compass::Build(gPlayerSession->player,location,0);refresh=now+.2;cell=location.cell;world=location.world;}
                        auto compass=targets;compass.bearing=-gQ210Head[3];
                        for(auto& icon:compass.icons){const float angle=icon.x*fo3compass::Window-compass.bearing;icon.x=std::atan2(std::sin(angle),std::cos(angle))/fo3compass::Window;}
                        fo3compassui::Prepare(compass);
                    }
                }
                if(gFo3PauseOpen){
                    auto& pause=gFo3PauseMenu;
                    fo3titleui::Head(loadingHead.position.x,loadingHead.position.y,loadingHead.position.z,
                        loadingHead.orientation.x,loadingHead.orientation.y,loadingHead.orientation.z,loadingHead.orientation.w);
                    fo3pauseui::Prepare();
                    if(!fo3titleui::Prepare(pause.View()) && pause.page==fo3debug::Menu::Page::Files)
                        pause.Result("Save list unavailable.");
                }
                if(gFo3PauseMenu.perfHudMode&&!IsFo3LoadingVisible())fo3perfui::Prepare(gFo3PauseMenu.perfHudMode);
                if(auto* player=GetFo3PlayerSession())fo3pipui::Render(gPipMenu,player->player,Fo3PipboyFocus());
                if(gStereoFrame%180==0){FQ_LOGI("PIPBOY UI: tab=%d page=%d rows=%zu revision=%llu redraws=%u",int(gPipMenu.tab),gPipMenu.page,gPipMenu.rows.size(),(unsigned long long)gPipMenu.revision,fo3pipui::State().redraws);
                    FQ_LOGI("PIPBOY PERF: PipBoyUpdateUs=%.1f PipBoyUiRenderUs=%.1f PipBoyScreenDrawUs=%.1f glDriverQueries=%llu (guarded UI/screen paths)",gPipUpdateUs,fo3pipui::State().renderUs,gPipScreenDrawUs,(unsigned long long)(fo3pipui::State().renderQueries+gPipScreenQueries));}
                gPipScreenDrawUs=0;gPipScreenQueries=0;
                notificationHead_=ToVirtualPose(loadingHead);
                const bool notificationAvailable=!Fo3GameplayBlocked() && gSceneReady && !IsFo3LoadingVisible() && !Fo3DialogueFocus() && !Fo3ScriptMessageFocus() && !Fo3LevelUpFocus() && !Fo3PipboyFocus() && !(Fo3LockpickFocus()||Fo3TerminalFocus()) && sessionState_==XR_SESSION_STATE_FOCUSED;
                // Retain the canonical once-per-logical-frame item notification
                // preparation call; authored scene tests also enforce this boundary.
                if(!Fo3GameplayBlocked())fo3notifyui::Prepare(gameplaySeconds,notificationAvailable,gSceneReady);
                if(!Fo3GameplayBlocked()) {
                    // Texture uploads and pointer motion happen before stereo eyes.
                    if(notificationAvailable)fo3xpui::Prepare();
                    if(Fo3LevelUpFocus())
                        fo3levelui::Prepare(gLevelUp.panel,Fo3LevelUpSelectedIcon());
                }
                if(notificationAvailable){
                    // Audio belongs to the committed XP/quest event, not to
                    // successful DDS/font initialization. Missing Textures.bsa
                    // must never suppress an available original Sound.bsa cue.
                    const auto sound=fo3notify::Notifications().TakeSound();
                    if(!sound.empty())fo3audio::NamedSound(sound);
                }
                } else {
                    lastFrameTime_=0;ResetFo3Pipboy();
                    const auto head=ToVirtualPose(loadingHead);
                    {FQ_PERF_SCOPE(Streaming);UpdateFo3ExteriorStreamingQ1890(head.position.x,head.position.z);}
                }
                previousWorldClockNs=clockNs;
                if(gFo3Title.open){
                    const bool focused=sessionState_==XR_SESSION_STATE_FOCUSED;
                    if(startup_.state.recenter && focused){
                        fo3titleui::Recenter();
                        startup_.state.recenter=false;
                    }
                    fo3titleui::Head(loadingHead.position.x,loadingHead.position.y,loadingHead.position.z,
                        loadingHead.orientation.x,loadingHead.orientation.y,loadingHead.orientation.z,loadingHead.orientation.w);
                    startup_.Prepare(double(frameState.predictedDisplayTime)*1e-9,focused);
                }
                fo3titleprojector::projector.Tick(double(frameState.predictedDisplayTime)*1e-9,
                    gFo3Title.open && !startup_.Showing(),gFo3Title.page==fo3title::Model::Page::Main,
                    sessionState_==XR_SESSION_STATE_FOCUSED);
                if(IsFo3LoadingVisible() && fo3loadingvr::gGeneration!=GetFo3LoadingGeneration())
                    fo3loadingvr::AdvanceAssets();
                loadingGpu.End();
                if(IsFo3LoadingVisible() && !gLoadingUploadFence && fqloading::budget.operations)
                    gLoadingUploadFence=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
                bool rendered = true;
                if(fqperf::capture.recording) {
                    fqperf::gpu.Poll(fqperf::capture.serial);
                }
                hitch.Mark("uiPrep");
                if(spacewarpProducerReady_){
                    fqspacewarp::Frame frame;frame.serial=++spacewarpSerial_;
                    frame.scene=gSceneLoad.generation;frame.displayTime=frameState.predictedDisplayTime;
                    frame.world=gExteriorWorldspaceQ1890;frame.origin={gSceneCenterXQ1730,gSceneCenterYQ1730,gSceneFloorZQ1730};
                    frame.sceneReady=gSceneReady;frame.loading=IsFo3LoadingVisible();frame.focused=sessionState_==XR_SESSION_STATE_FOCUSED;
                    frame.trackingScale=Fo3PlayerTrackingScale();
                    frame.modal=Fo3PlayerDead()||Fo3VatsFocus()||gFo3Title.open||gPlayerSeat.Busy()||Fo3PipboyFocus()||Fo3DialogueFocus()||Fo3TerminalFocus()||Fo3LockpickFocus()||gFo3PauseOpen||Fo3ScriptMessageFocus()||Fo3LevelUpFocus();
                    XrPosef appPose{};appPose.orientation=YawQuaternion(playerYaw_);appPose.position=playerPosition_;appPose.position.y+=TrackingLift()*frame.trackingScale;
                    const auto appMatrix=MatrixFromPose(appPose);std::copy(appMatrix.m,appMatrix.m+16,frame.appToWorld.begin());
                    for(unsigned eye=0;eye<2;++eye){const auto vp=Multiply(ProjectionFromFov(views[eye].fov,.04f,125000.f/FO3_UNITS_PER_METRE_Q715),ViewFromPose(ToVirtualPose(views[eye].pose)));
                        std::copy(vp.m,vp.m+16,frame.viewProjection[eye].begin());}
                    spacewarpHistory_.Begin(frame);spacewarpCoverage_={};
                }
                if(fqpreview::pending)
                    fqpreview::Frame(gSceneLoad.generation,!focusBlocked && gSceneReady && !gSceneLoad.active &&
                        !IsFo3LoadingVisible() && !Fo3GameplayBlocked() && !Fo3PlayerDead() &&
                        !Fo3MovieFocus() && !Fo3PipboyFocus() && !Fo3DialogueFocus() && !Fo3TerminalFocus() &&
                        !Fo3AppearanceFocus() && !Fo3ScriptMessageFocus() && !Fo3VatsFocus());
#ifdef FQ_ENABLE_VULKAN
                if(fqvk::WorldProbeActive()) {
                    Mat4 matrices[2];XrPosef poses[2];
                    for(uint32_t i=0;i<2;++i) {
                        poses[i]=(IsFo3LoadingVisible()||gFo3Title.open)?views[i].pose:ToVirtualPose(views[i].pose);
                        matrices[i]=Multiply(ProjectionFromFov(views[i].fov,0.04f,125000.0f/FO3_UNITS_PER_METRE_Q715),ViewFromPose(poses[i]));
                    }
                    const Fo3Environment& clearEnvironment=GetFo3Environment();
                    static constexpr float fallbackHorizon[3]{0.018f,0.028f,0.020f};
                    const float* clearHorizon=clearEnvironment.valid?clearEnvironment.horizon:fallbackHorizon;
                    const bool begun=fqvk::BeginWorldProbe(matrices[0].m,matrices[1].m,&poses[0].position.x,&poses[1].position.x,IsFo3LoadingVisible()||gFo3Title.open||(!Fo3PlayerDead()&&Fo3MovieFocus()),clearHorizon,spacewarpProducerReady_&&spacewarpSynthesisRequested_&&spacewarpHistory_.Ready());
                    if(vulkanGameplay_&&!begun){rendered=false;exitRequested_=true;}
                }
#endif
                for (uint32_t eye = 0; eye < (vulkanGameplay_?1u:2u)&&rendered; ++eye) {
                    fqperf::Scope eyeScope(eye==0?fqperf::Eye0:fqperf::Eye1);
                    rendered = RenderEye(eye, views[eye], projectionViews[eye]) && rendered;
                    if(spacewarp_.Requested()&&rendered)spacewarpHistory_.EyeRendered(eye);
#ifdef FQ_ENABLE_VULKAN
                    if(eye==0&&!vulkanGameplay_)fqvk::EndWorldProbe();
#endif
                    if(fqperf::capture.recording) {
                        if(!IsFo3LoadingVisible()) {
                            const auto& phases=fqopaque::phases[eye];
                            perf.us[eye==0?fqperf::Native0:fqperf::Native1]=phases[fqopaque::NativeLod].lastCpu;
                            perf.us[eye==0?fqperf::Detail0:fqperf::Detail1]=phases[fqopaque::DetailedWorld].lastCpu;
                            perf.us[eye==0?fqperf::NpcDraw0:fqperf::NpcDraw1]=phases[fqopaque::Npc].lastCpu;
                            perf.us[eye==0?fqperf::PlayerDraw0:fqperf::PlayerDraw1]=phases[fqopaque::Player].lastCpu;
                            perf.us[fqperf::ScenePrep]+=fqopaque::preparationUs;
                        }
                    }
                }
#ifdef FQ_ENABLE_VULKAN
                if(vulkanGameplay_) {
                    const float scale=Fo3PlayerTrackingScale();
                    rendered=fqvk::PresentGameplay(views.data(),projectionViews.data(),
                        fqspacewarp::TrackingMetres(.04f,scale),
                        fqspacewarp::TrackingMetres(125000.f/FO3_UNITS_PER_METRE_Q715,scale))&&rendered;
                    if(rendered&&spacewarp_.Requested())spacewarpHistory_.EyeRendered(1); // One native multiview submission covers both eyes.
                    if(!rendered){FQ_LOGE("FQVK gameplay presentation failed; exiting without GLES fallback");exitRequested_=true;}
                }
#endif
                if(fqperf::capture.recording) {
                    perf.rendered=rendered;
                }
                if (!projectionViews[0].next || !projectionViews[1].next) {
                    projectionViews[0].next = projectionViews[1].next = nullptr;
                }
                if(spacewarpSynthesisRequested_&&spacewarpProducerReady_&&rendered&&gSceneReady&&!IsFo3LoadingVisible()&&
                   spacewarpHistory_.CanSynthesize(spacewarpCoverage_)&&
                   spacewarpHistory_.CurrentFrame().scene==gSceneLoad.generation){
                    XrPosef delta{};
                    const auto& current=spacewarpHistory_.CurrentFrame();
                    if(fqspacewarp::ArtificialYawDelta(spacewarpHistory_.PreviousFrame().appToWorld,
                       current.appToWorld,spacewarp_.Backend(),delta,current.trackingScale))
                        spacewarpAttached=spacewarp_.Attach(projectionViews,spacewarpHistory_,spacewarpCoverage_,delta,.04f,125000.f/FO3_UNITS_PER_METRE_Q715);
                }

                projectionLayer.space = localSpace_;
                projectionLayer.viewCount = 2;
                projectionLayer.views = projectionViews.data();
                layers[0] = reinterpret_cast<const XrCompositionLayerBaseHeader*>(&projectionLayer);
                layerCount = rendered ? 1 : 0;
#ifdef FQ_ENABLE_VULKAN
                if(rendered&&vulkanGameplay_&&fqvk::SpacewarpOverlay(views.data(),effectViews.data())){
                    effectLayer.space=localSpace_;effectLayer.layerFlags=XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT;
                    effectLayer.viewCount=2;effectLayer.views=effectViews.data();layers[layerCount++]=reinterpret_cast<const XrCompositionLayerBaseHeader*>(&effectLayer);
                }
#endif

                if ((frameCounter_++ % 180) == 0) {
                    FQ_LOGI("Q21.17 live: player %.2f %.2f %.2f collision=%d aim=(L%d,R%d) gripPose=(L%d,R%d) bodyHandSource=(L%s,R%s) move %.2f %.2f fingers=L[t%.2f g%.2f tt%d th%d] R[t%.2f g%.2f tt%d th%d]",
                            playerPosition_.x, playerPosition_.y, playerPosition_.z,
                            IsFo3PlayerCollisionReadyQ6G() ? 1 : 0,
                            handPoseValid_[0] ? 1 : 0, handPoseValid_[1] ? 1 : 0,
                            gripHandPoseValid_[0] ? 1 : 0, gripHandPoseValid_[1] ? 1 : 0,
                            gripHandPoseValid_[0] ? "grip" : (handPoseValid_[0] ? "aim-fallback" : "none"),
                            gripHandPoseValid_[1] ? "grip" : (handPoseValid_[1] ? "aim-fallback" : "none"),
                            moveX_, moveY_,
                            fingerTriggerValue_[0], fingerGripValue_[0],
                            fingerTriggerTouched_[0] ? 1 : 0,
                            fingerThumbTouched_[0] ? 1 : 0,
                            fingerTriggerValue_[1], fingerGripValue_[1],
                            fingerTriggerTouched_[1] ? 1 : 0,
                            fingerThumbTouched_[1] ? 1 : 0);
                }
            }
        }

        hitch.Mark("render+present");
        if(!pipPoseUpdated){death_.Suspend();ResetFo3Pipboy();}
        XrFrameEndInfo endInfo{XR_TYPE_FRAME_END_INFO};
        endInfo.displayTime = frameState.predictedDisplayTime;
        endInfo.environmentBlendMode = blendMode_;
        endInfo.layerCount = layerCount;
        endInfo.layers = layerCount ? layers : nullptr;
        const auto submitStarted=fqloading::Now();
        bool q1700FrameSubmitted=false;
        {
            std::optional<fqmotion::DriverBoundary> runtimeBoundary;
            if(spacewarp_.Requested()&&!vulkanGameplay_)runtimeBoundary.emplace("frame-submit",spacewarpProducerReady_&&(spacewarpSerial_%180)==1);
            q1700FrameSubmitted=CheckXr(xrEndFrame(session_, &endInfo), "xrEndFrame");
        }
        if(spacewarpAttached&&!q1700FrameSubmitted){
            spacewarpSynthesisRequested_=spacewarpProducerReady_=fqmotion::requested=false;
            FQ_LOGE("FQ SPACEWARP synthesis disabled after failed submission; restart required to retry");
        }
        if(spacewarp_.Requested()){
            const auto& rejection=spacewarpHistory_.FirstRejection();
            if(spacewarpHistory_.Active()&&rejection.reason){
                if(fqperf::capture.recording)fqperf::capture.current.motionRejection=rejection;
                if(!lastHistoryRejectLog_||spacewarpSerial_-lastHistoryRejectLog_>=180){
                    lastHistoryRejectLog_=spacewarpSerial_;
                    const auto placement=spacewarpHistory_.RejectedPlacement();
                    FQ_LOGI("FQ SPACEWARP history rejection frame=%llu reason=%s object=%llu ref=%08X mesh=%u objects=%zu/%zu usedBytes=%zu/%zu recordBytes=%zu placement=%u instance=%llu model=%s",
                        (unsigned long long)spacewarpSerial_,rejection.reason,(unsigned long long)rejection.identity,
                        rejection.reference,rejection.mesh,rejection.objects,fqspacewarp::History::MaxDrawables,
                        rejection.usedBytes,fqspacewarp::History::MaxHistoryBytes,rejection.recordBytes,
                        unsigned(placement.kind),(unsigned long long)placement.id,spacewarpHistory_.RejectedModel().c_str());
                }
            }
            if(spacewarpProducerReady_)spacewarpHistory_.Finish(q1700FrameSubmitted&&layerCount>=1);
            else spacewarpHistory_.Reset();
            if(spacewarpProducerReady_&&(spacewarpSerial_%180)==1)FQ_LOGI("FQ SPACEWARP frame world=%08X cell=%08X trackingScale=%.3f history=%u native=%d synthesisAttached=%d submitted=%d motionCoverage=%d/%d nativeEffectsLayer=%d layers=%u periodUs=%lld",
                gExteriorWorldspaceQ1890,gCurrentCellFormId,Fo3PlayerTrackingScale(),spacewarpHistory_.SubmittedFrames(),!spacewarpAttached,spacewarpAttached,q1700FrameSubmitted,
                spacewarpCoverage_[0].Complete(spacewarpSerial_),spacewarpCoverage_[1].Complete(spacewarpSerial_),layerCount==2,layerCount,
                (long long)(frameState.predictedDisplayPeriod/1000));
        }
        if(q1700FrameSubmitted&&layerCount&&(presentationFrames_++%120)==0)
            FQ_LOGI("FQ PRESENTED api=%s stereo=%s frame=%llu",vulkanGameplay_?"Vulkan":"GLES",
                vulkanGameplay_?"multiview-array":"sequential",(unsigned long long)presentationFrames_);
        if(vulkanGameplay_&&q1700FrameSubmitted&&layerCount&&(presentationFrames_%120)==1)
            FQ_LOGI("FQ NATIVE FRONTEND: eglContext=none glesDriverCalls=%llu handles=%u",(unsigned long long)fqrender::driverCalls,fqrender::nextHandle-1);
        const double perfEndUs=double(fqloading::Now()-submitStarted);
        hitch.Mark("xrEnd");
        const bool perfLoadingAtSubmit=IsFo3LoadingVisible();
        if(IsFo3LoadingVisible()) {
            previousLoadingCpu=fqloading::Now()-uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(appFrameStarted.time_since_epoch()).count());
            static uint64_t reportGeneration=~uint64_t{0},frames=0,missed=0,worst=0;
            static bool animated=false,artSeen=false;
            const uint64_t period=uint64_t(std::max<int64_t>(1000,frameState.predictedDisplayPeriod/1000));
            if(reportGeneration!=GetFo3LoadingGeneration()) {reportGeneration=GetFo3LoadingGeneration();frames=missed=worst=0;animated=artSeen=false;}
            if(q1700FrameSubmitted&&layerCount) {
                ++frames;worst=std::max(worst,previousLoadingCpu);
                if(previousLoadingCpu>period || uint64_t(std::max(0.0,appCadenceUs))>period*3/2)++missed;
                if(frames==1) {
                    FQ_LOGI("LOADING FIRST FRAME: generation=%llu elapsedUs=%llu",(unsigned long long)reportGeneration,(unsigned long long)GetFo3LoadingElapsedUs());
                    fqloadprofile::Log("UI_FIRST_FRAME generation=%llu elapsedMs=%.1f",
                        (unsigned long long)reportGeneration,GetFo3LoadingElapsedUs()/1000.0);
                }
                if(!artSeen && fo3loadingvr::Ready() && fo3loadingvr::gArt) {
                    artSeen=true;FQ_LOGI("LOADING FIRST ART FRAME: generation=%llu elapsedUs=%llu",(unsigned long long)reportGeneration,(unsigned long long)GetFo3LoadingElapsedUs());
                    fqloadprofile::Log("UI_FIRST_ART generation=%llu elapsedMs=%.1f",
                        (unsigned long long)reportGeneration,GetFo3LoadingElapsedUs()/1000.0);
                }
                if(!animated && (!fo3loadingvr::gCompass.empty()||!fo3loadingvr::gModel.empty()||fo3loadingvr::gSlideshow.running)) {
                    animated=true;FQ_LOGI("LOADING FIRST ANIMATED FRAME: generation=%llu elapsedUs=%llu",(unsigned long long)reportGeneration,(unsigned long long)GetFo3LoadingElapsedUs());
                    fqloadprofile::Log("UI_FIRST_ANIMATED generation=%llu elapsedMs=%.1f",
                        (unsigned long long)reportGeneration,GetFo3LoadingElapsedUs()/1000.0);
                }
                // Sample once per ~72 frames, plus the first POST frame.
                // Never flush the profile file once per POST frame.
                static uint64_t lastPostSampleGeneration=~uint64_t{0};
                const bool firstPost=(gFo3LoadingPhase.load()==FO3_LOADING_POST &&
                    lastPostSampleGeneration!=reportGeneration);
                if(frames%72==0 || firstPost) {
                    if(firstPost)lastPostSampleGeneration=reportGeneration;
                    FQ_LOGI("LOADING FRAME STATS: generation=%llu frames=%llu missed=%llu appElapsedUs=%llu cadenceUs=%.1f worstAppElapsedUs=%llu submitUs=%llu workApiElapsedUs=%llu uploadGpuUs=%.1f gpuSupported=%d periodUs=%llu",(unsigned long long)reportGeneration,(unsigned long long)frames,(unsigned long long)missed,(unsigned long long)previousLoadingCpu,appCadenceUs,(unsigned long long)worst,(unsigned long long)(fqloading::Now()-submitStarted),(unsigned long long)fqloading::budget.spent,loadingGpu.gpu.Mean(),loadingGpu.supported,(unsigned long long)period);
                    fqloadprofile::Log("UI_FRAMES generation=%llu frames=%llu estimatedOverBudget=%llu cpuFrameMs=%.1f worstCpuFrameMs=%.1f cadenceMs=%.1f glWorkApiMs=%.1f gpuTimerMs=%.1f gpuTimerSupported=%d frameBudgetMs=%.1f",
                        (unsigned long long)reportGeneration,(unsigned long long)frames,(unsigned long long)missed,
                        previousLoadingCpu/1000.0,worst/1000.0,appCadenceUs/1000.0,
                        fqloading::budget.spent/1000.0,loadingGpu.gpu.Mean()/1000.0,
                        loadingGpu.supported?1:0,period/1000.0);
                }
            }
        } else previousLoadingCpu=0;
        if(!IsFo3LoadingVisible() && !gSceneReady && !gSceneLoad.active && !gFo3Title.open) {
            static uint64_t lastBlankWarningUs=0u;
            const uint64_t now=fqloadprofile::NowUs();
            if(now-lastBlankWarningUs>=2000000u) {
                lastBlankWarningUs=now;
                fqloadprofile::Log("BLANK_WORLD generation=%llu loadingVisible=0 sceneReady=0 objects=%zu lastAbort=%s",
                    (unsigned long long)GetFo3LoadingGeneration(),gObjects.size(),gSceneLoad.abortReason.c_str());
            }
        }
        if(gStereoMvpReady && layerCount>0 && !IsFo3LoadingVisible())
            QActorReportFrame(fqopaque::Micros(appFrameStarted),appCadenceUs);
#ifdef FQ_ENABLE_VULKAN
        if(vulkanGameplay_&&q1700FrameSubmitted&&layerCount)
            fqvk::FrameTiming(appCadenceUs,double(fqopaque::Micros(appFrameStarted)),perfEndUs);
#endif
        static uint64_t pendingPlayableGeneration=0;
        if (q1700FrameSubmitted && layerCount > 0) {
            if(gFo3Title.open && !startup_.Showing())fo3titleprojector::projector.Audio();
            const bool wasLoading = IsFo3LoadingVisible();
            if(wasLoading) {
                MarkFo3LoadingFramePresented(fo3loadingvr::FullyVisible());
                if(!gFo3Title.open)fo3loadingvr::SubmitAudioCues();
            }
            if (wasLoading && !IsFo3LoadingVisible()) {
                fo3audio::StopLoadingSound();
                pendingPlayableGeneration=GetFo3LoadingGeneration();
                fqloadprofile::Log("PRESENTATION_COMPLETE generation=%llu elapsedMs=%.1f sceneReady=%d worldObjects=%zu collisionReady=%d sceneLoadActive=%d",
                    (unsigned long long)pendingPlayableGeneration,GetFo3LoadingElapsedUs()/1000.0,
                    gSceneReady?1:0,gObjects.size(),gSceneLoad.collisionReady?1:0,
                    gSceneLoad.active?1:0);
                FQ_LOGI("LOADING PRESENTATION COMPLETE: generation=%llu cell=%08X worldspace=%08X totalUs=%llu",
                        static_cast<unsigned long long>(GetFo3LoadingGeneration()),
                        GetFo3LoadingCell(), GetFo3LoadingWorldspace(),
                        static_cast<unsigned long long>(GetFo3LoadingElapsedUs()));
            } else if(!wasLoading && pendingPlayableGeneration==GetFo3LoadingGeneration() &&
                      pendingPlayableGeneration && gSceneReady && !Fo3GameplayBlocked()) {
                FQ_LOGI("SCENE FIRST PLAYABLE FRAME: generation=%llu elapsedUs=%llu",(unsigned long long)pendingPlayableGeneration,(unsigned long long)GetFo3LoadingElapsedUs());
                fqloadprofile::Log("PLAYABLE_FIRST_FRAME generation=%llu elapsedMs=%.1f worldObjects=%zu",
                    (unsigned long long)pendingPlayableGeneration,GetFo3LoadingElapsedUs()/1000.0,gObjects.size());
                pendingPlayableGeneration=0;
            }
        }
        fo3perfui::Tick(gFo3PauseMenu.perfHudMode,q1700FrameSubmitted&&layerCount>0,
            gSceneReady&&!perfLoadingAtSubmit&&!Fo3GameplayBlocked(),
            fqopaque::Micros(appFrameStarted),uint32_t(gQ230NpcActors.size()),
            displayRefreshRate_,spacewarpAttached);
        if(fqperf::capture.recording) {
            perf.us[fqperf::End]=perfEndUs;
            perf.us[fqperf::Work]=fqopaque::Micros(appFrameStarted);
            const double threadEnd=fqperf::ThreadUs();
            perf.threadCpuUs=perfThreadStart>=0&&threadEnd>=perfThreadStart?threadEnd-perfThreadStart:-1;
            perf.spacewarp=spacewarpAttached;
            perf.focused=sessionState_==XR_SESSION_STATE_FOCUSED;
            perf.us[fqperf::Cadence]=fqperf::capture.size?appCadenceUs:0.0;
            perf.loading=perf.loading||perfLoadingAtSubmit;
            perf.blocked=Fo3GameplayBlocked();perf.submitted=q1700FrameSubmitted&&layerCount>0;
            perf.cell=gCurrentCellFormId;perf.world=gExteriorWorldspaceQ1890;
            perf.sceneSamples=vulkanGameplay_?1:q2060MsaaActive?q2060MsaaSamples:1;
            perf.streaming=gExteriorStreamBusyQ1890;
            perf.paletteSkipped=perf.loading?0:fqactor::npc.paletteSkipped;
            perf.draws=fqgl::counters.draws-perfGlStart.draws;
            perf.submittedVertices=fqgl::counters.vertices-perfGlStart.vertices;
            perf.states=fqgl::counters.state-perfGlStart.state;
            perf.uniforms=fqgl::counters.uniforms-perfGlStart.uniforms;
            perf.textures=fqgl::counters.textures-perfGlStart.textures;
            fqperf::capture.FinishFrame();
        }
    }

    void SetMvpAndColor(const Mat4& mvp, float r, float g, float b) {
        glUniformMatrix4fv(mvpLocation_, 1, GL_FALSE, mvp.m);
        glUniform3f(colorLocation_, r, g, b);
    }

    bool InitializeSpacewarpProducer(){
        for(unsigned eye=0;eye<2;++eye){
            const auto& target=spacewarp_.Eye(eye);
            auto enumerate=[](XrSwapchain handle,std::vector<XrSwapchainImageOpenGLESKHR>& images){
                uint32_t count=0;
                if(XR_FAILED(xrEnumerateSwapchainImages(handle,0,&count,nullptr))||!count)return false;
                images.assign(count,{XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_ES_KHR});
                return XR_SUCCEEDED(xrEnumerateSwapchainImages(handle,count,&count,reinterpret_cast<XrSwapchainImageBaseHeader*>(images.data())));
            };
            if(!enumerate(target.motion,spacewarpMotionImages_[eye])||!enumerate(target.depth,spacewarpDepthImages_[eye]))return false;
        }
        return spacewarpGles_.Initialize(false); // Caller encloses XR creation and GL setup.
    }
    fqspacewarp::Coverage RenderSpacewarpEye(unsigned eye){
        // RenderEye owns the boundary through the primary image releases too.
        const auto started=fqopaque::Clock::now();
        const auto uploadBefore=spacewarpGles_.UploadedBytes(),allocationBefore=spacewarpGles_.Allocations();
        const auto& target=spacewarp_.Eye(eye);
        fqspacewarp::ImageLease motion,depth;
        if(!motion.Acquire(target.motion)||!depth.Acquire(target.depth)){
            spacewarpProducerReady_=fqmotion::requested=false;
            fqmotion::eye.Block(fqmotion::Resources);
            FQ_LOGE("FQ SPACEWARP producer stopped: swapchain acquisition/wait failed eye=%u",eye);
            return fqmotion::eye.Coverage(false);
        }
        bool rendered=false;
        if(motion.index<spacewarpMotionImages_[eye].size()&&depth.index<spacewarpDepthImages_[eye].size()){
            const std::array<float,3> scale=spacewarp_.Backend()==fqspacewarp::Api::EXT?
                std::array<float,3>{1,-1,.5f}:std::array<float,3>{1,1,1};
            rendered=spacewarpGles_.Render(fqmotion::eye,eye,q1370PostDepth,
                spacewarpMotionImages_[eye][motion.index].image,spacewarpDepthImages_[eye][depth.index].image,
                target.width,target.height,scale,false);
            if(rendered&&spacewarpVisualize_)rendered=spacewarpGles_.Visualize(framebuffer_,eyes_[eye].width,eyes_[eye].height,spacewarpMotionImages_[eye][motion.index].image,false);
            if(spacewarpGles_.Failed()){
                spacewarpProducerReady_=fqmotion::requested=false;fqmotion::eye.Block(fqmotion::Resources);
                FQ_LOGE("FQ SPACEWARP producer stopped: %s",spacewarpGles_.Error().c_str());
            }
        }
        glFlush();
        const bool depthReleased=depth.Release(),motionReleased=motion.Release();
        if(!depthReleased||!motionReleased){
            spacewarpProducerReady_=fqmotion::requested=false;rendered=false;
            FQ_LOGE("FQ SPACEWARP producer stopped: swapchain release failed eye=%u",eye);
        }
        const auto coverage=fqmotion::eye.Coverage(rendered);
        if((spacewarpSerial_%180)==1)FQ_LOGI("FQ SPACEWARP motion eye=%u gpuSubmitted=%d dynamic=%u coverage=%d reasons=0x%X cpuUs=%llu uploadBytes=%llu allocations=%llu",
            eye,rendered,coverage.dynamicExpected,coverage.Complete(spacewarpSerial_),fqmotion::eye.reasons,
            (unsigned long long)fqopaque::Micros(started),(unsigned long long)(spacewarpGles_.UploadedBytes()-uploadBefore),(unsigned long long)(spacewarpGles_.Allocations()-allocationBefore));
        return coverage;
    }

    bool RenderEye(uint32_t eyeIndex, const XrView& view,
                   XrCompositionLayerProjectionView& projectionView) {
        fqopaque::eye = eyeIndex;
        EyeSwapchain& eye = eyes_[eyeIndex];
        std::optional<fqmotion::DriverBoundary> runtimeBoundary;
        fqmotion::eye.Begin(spacewarpHistory_);
        const auto acquireStarted=fqopaque::Clock::now();
        uint32_t imageIndex = 0;
        XrSwapchainImageAcquireInfo acquireInfo{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
        XrSwapchainImageWaitInfo waitInfo{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
        waitInfo.timeout = XR_INFINITE_DURATION;
        if(!vulkanGameplay_) {
        if (!CheckXr(xrAcquireSwapchainImage(eye.handle, &acquireInfo, &imageIndex),
                     "xrAcquireSwapchainImage")) return false;
        if (!CheckXr(xrWaitSwapchainImage(eye.handle, &waitInfo), "xrWaitSwapchainImage")) {
            XrSwapchainImageReleaseInfo release{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
            xrReleaseSwapchainImage(eye.handle, &release);
            return false;
        }
        }
        uint32_t depthIndex = 0;
        bool depthReady = false;
        if (!IsFo3LoadingVisible() && eye.depthHandle != XR_NULL_HANDLE &&
            CheckXr(xrAcquireSwapchainImage(eye.depthHandle, &acquireInfo, &depthIndex), "xrAcquireSwapchainImage(depth)")) {
            depthReady = CheckXr(xrWaitSwapchainImage(eye.depthHandle, &waitInfo), "xrWaitSwapchainImage(depth)");
            if (!depthReady) {
                XrSwapchainImageReleaseInfo release{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
                xrReleaseSwapchainImage(eye.depthHandle, &release);
            }
        }
        if(fqperf::capture.recording)fqperf::capture.current.us[fqperf::Swapchain]+=fqopaque::Micros(acquireStarted);
        if(spacewarp_.Requested()&&!vulkanGameplay_){fqmotion::Gles::PrepareSceneSampling();fqgl::Invalidate();}
        bool rendered = false;
        bool depthCopied = false;
        fqperf::GpuScope gpuEye(fqperf::GpuEyeTotal);
        // Suppress the known-bad elapsed-query diagnostics during captures.
        fqopaque::externalGpuScope=fqperf::capture.recording;

        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                               vulkanGameplay_?scratchColor_:eye.images[imageIndex].image, 0);
        const bool titleEye=gFo3Title.open;
        const bool showHud=!Fo3PlayerDead();
        const bool movieEye=showHud&&Fo3MovieFocus()&&!IsFo3LoadingVisible()&&!titleEye;
        const bool loadingEye=IsFo3LoadingVisible()||titleEye||movieEye;
        if(!loadingEye) {
            Q1280BeginEyePostQ1280(framebuffer_, eye.width, eye.height);
            glViewport(0, 0, eye.width, eye.height);
        }

        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE) {
            if(loadingEye) {
                const Mat4 projection=ProjectionFromFov(view.fov,0.04f,125000.0f/FO3_UNITS_PER_METRE_Q715);
                const Mat4 loadingVp=Multiply(projection,ViewFromPose(view.pose));
                if(titleEye){
                    glViewport(0,0,eye.width,eye.height);glDepthMask(GL_TRUE);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                    if(startup_.Showing())startup_.Render(loadingVp.m);
                    else fo3titleui::Render(loadingVp.m,fo3titleprojector::projector);
                }else if(movieEye){
                    glViewport(0,0,eye.width,eye.height);glDepthMask(GL_TRUE);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                    const auto movieVp=Multiply(projection,ViewFromPose(ToVirtualPose(view.pose)));RenderFo3Movie(movieVp.m);
                    if(gFo3PauseOpen){
                        const auto pause=fo3titleui::Screen(loadingVp.m);
                        fo3pauseui::Render(pause.m);
                        fo3titleui::RenderPaused(pause.m);
                    }
                }else RenderFo3LoadingVr(framebuffer_,eye.width,eye.height,loadingVp.m,eyeIndex==0);
                rendered=true;
            } else {
            glDisable(GL_DEPTH_TEST);
            const Fo3Environment& q1000Env = GetFo3Environment();
            if (q1000Env.valid) {
                glClearColor(q1000Env.horizon[0], q1000Env.horizon[1], q1000Env.horizon[2], 1.0f);
            } else {
                glClearColor(0.018f, 0.028f, 0.020f, 1.0f);
            }
            // Main colour/depth clear is deferred until after the reflection prepass.

            constexpr float Q1850_FO3_BLOCK_LOAD_DISTANCE_UNITS = 125000.0f;
            constexpr float Q1850_FAR_CLIP_METRES =
                Q1850_FO3_BLOCK_LOAD_DISTANCE_UNITS / FO3_UNITS_PER_METRE_Q715;
            const Mat4 projection = ProjectionFromFov(
                view.fov, 0.04f, Q1850_FAR_CLIP_METRES);
            static bool q1850FarClipLogged = false;
            if (!q1850FarClipLogged) {
                q1850FarClipLogged = true;
                FQ_LOGI("Q18.5 FAR CLIP: near=0.04m far=%.3fm source=Fallout.ini/fBlockLoadDistance gameUnits=%.1f unitsPerMetre=%.1f",
                        Q1850_FAR_CLIP_METRES,
                        Q1850_FO3_BLOCK_LOAD_DISTANCE_UNITS,
                        FO3_UNITS_PER_METRE_Q715);
            }
            const XrPosef virtualEyePose = ToVirtualPose(view.pose);
            if (eyeIndex == 0u && !gFo3Environment.interior) UpdateFo3VisualEye(virtualEyePose.position.x, virtualEyePose.position.y, virtualEyePose.position.z);
            else { gFo3EyePosition[0]=virtualEyePose.position.x; gFo3EyePosition[1]=virtualEyePose.position.y; gFo3EyePosition[2]=virtualEyePose.position.z; }
            const Mat4 camera = ViewFromPose(virtualEyePose);
            Mat4 skyView = camera;
            skyView.m[12] = 0.0f;
            skyView.m[13] = 0.0f;
            skyView.m[14] = 0.0f;
            const Mat4 skyMvp = Multiply(projection, skyView);
            SetFo3WaterSkyMvpQ2090(skyMvp.m);
            const Mat4 viewProjection = Multiply(projection, camera);

            glUseProgram(program_);
            glBindVertexArray(vao_);

            // Scene boot/loading and world draws must run even with all
            // prototype geometry hidden and no tracked controllers.
            RenderScene(viewProjection.m);
            const auto motionUiBefore=fqgl::counters.draws;
            // Ordinary overlays draw after the image-space composite below.
            // Lockpicking draws after post on a separate modal depth surface.
            // It no longer modifies the world/MSAA depth target.
            const bool q234LateDepthWritesPossible =
                IsFo3LoadingVisible();
            if(fqgl::counters.draws!=motionUiBefore)fqmotion::eye.Block(fqmotion::Ui);
            bool motionDepthReady=q1280PostActive&&q1280PostFbo&&q1370PostDepth;
            Q1350CompositeEyePostQ1350(eyeIndex, framebuffer_, eye.width, eye.height,
                                       q234LateDepthWritesPossible);
            if(!vulkanGameplay_ && eyeIndex==0 && fqpreview::Requested())
                fqpreview::CaptureEye(framebuffer_,eye.width,eye.height);
            if(spacewarpProducerReady_&&glGetError()!=GL_NO_ERROR)motionDepthReady=false;
            const auto motionLateUiBefore=fqgl::counters.draws;
            if(showHud&&!IsFo3LoadingVisible()) {
                if(!Fo3VatsFocus())Q230RenderHealthHud(viewProjection.m);
                if(Fo3TerminalFocus())RenderFo3Terminal(viewProjection.m);
            }

            // UI system colours are display colours, never world image-space inputs.
            if(showHud&&(Fo3PlayerNameFocus()||Fo3SpecialBookFocus()||Fo3TagSkillsFocus()||Fo3AppearanceFocus())&&!IsFo3LoadingVisible()&&gPlayerSession){
                const bool appearance=Fo3AppearanceFocus();
                const auto& panel=appearance?fo3chargen::panel:Fo3TagSkillsFocus()?gTagSkillsPanel:Fo3SpecialBookFocus()?gSpecialBookPanel:gPlayerNameKeyboard;Mat4 model{};const float yaw=panel.yaw;
                model.m[0]=std::cos(yaw);model.m[2]=-std::sin(yaw);model.m[5]=1;
                model.m[8]=std::sin(yaw);model.m[10]=std::cos(yaw);
                model.m[12]=panel.anchor[0];model.m[13]=panel.anchor[1];model.m[14]=panel.anchor[2];model.m[15]=1;
                const auto keyboard=Multiply(viewProjection,model);
                if(appearance&&panel.visible){
                    if(fo3chargen::menu.confirmation==fo3chargen::Menu::Confirm::None)
                        fo3menuui::Appearance(keyboard.m,fo3chargen::menu,*fo3chargen::controls,
                            gPlayerSession->player,gFo3AppearanceTexture,fo3chargen::textureUv);
                    else fo3menuui::Message(keyboard.m,panel,gPlayerSession->player);
                }else if(Fo3SpecialBookFocus()&&gSpecialBookEntry.authored&&panel.visible){
                    fo3hudrenderer::CachedStateGuard guard;
                    fo3lockoverlay::DepthScope depth(eye.width,eye.height);
                    if(depth.valid)fo3menuui::BookFrame().Draw(keyboard.m,gSpecialBookEntry,gPlayerSession->player);
                }else if(!appearance)fo3menuui::Message(keyboard.m,panel,gPlayerSession->player);
                if(Fo3PlayerNameFocus()){
                    model.m[13]+=.65f;
                    const auto field=Multiply(viewProjection,model);fo3menuui::PlayerName(field.m,gPlayerSession->player,gPlayerNameEntry.cursor.selected==2);
                }
            }
            if(showHud&&gScriptMessagePanel.visible&&!IsFo3LoadingVisible()) {
                const float yaw=gQ210Head[3];
                Mat4 model{};
                model.m[0]=std::cos(yaw);model.m[2]=-std::sin(yaw);model.m[5]=1;
                model.m[8]=std::sin(yaw);model.m[10]=std::cos(yaw);
                model.m[12]=gQ210Head[0]-std::sin(yaw)*1.1f;
                model.m[13]=gQ210Head[1]+0.12f;
                model.m[14]=gQ210Head[2]-std::cos(yaw)*1.1f;
                model.m[15]=1;
                const auto mvp=Multiply(viewProjection,model);
                if(gPlayerSession)fo3menuui::Message(mvp.m,gScriptMessagePanel,gPlayerSession->player);
            }
            if(showHud&&Fo3LevelUpFocus()&&!IsFo3LoadingVisible()) {
                const float yaw=gQ210Head[3];
                Mat4 model{};
                model.m[0]=std::cos(yaw);model.m[2]=-std::sin(yaw);model.m[5]=1;
                model.m[8]=std::sin(yaw);model.m[10]=std::cos(yaw);
                model.m[12]=gQ210Head[0]-std::sin(yaw)*1.1f;
                model.m[13]=gQ210Head[1]+.12f;
                model.m[14]=gQ210Head[2]-std::cos(yaw)*1.1f;
                model.m[15]=1;
                const auto mvp=Multiply(viewProjection,model);
                fo3levelui::Render(mvp.m,gLevelUp.panel);
            }
            const auto headMvp=Multiply(viewProjection,MatrixFromPose(notificationHead_));
            if(showHud&&Fo3PipboyFocus()&&gPipActivation.expanded&&!gFo3PauseOpen&&
               !Fo3GameplayBlocked()&&!IsFo3LoadingVisible()&&!Fo3VatsFocus()){
                const auto panel=Multiply(viewProjection,expandedPipHead_);
                fo3pipui::RenderExpanded(panel.m);
            }
            if(showHud&&gTransfer.reference&&!IsFo3LoadingVisible()){
                Mat4 offset{};offset.m[0]=offset.m[5]=offset.m[10]=offset.m[15]=1;offset.m[14]=-1.1f;
                const auto mvp=Multiply(headMvp,offset);
                if(gPlayerSession)fo3menuui::Container(mvp.m,gPlayerSession->player,gTransfer);
            }
            if(showHud&&gRepair.panel.visible&&!gScriptMessagePanel.visible&&!IsFo3LoadingVisible()){
                Mat4 offset{};offset.m[0]=offset.m[5]=offset.m[10]=offset.m[15]=1.f;
                offset.m[14]=-1.1f;offset.m[13]=.10f;
                const auto mvp=Multiply(headMvp,offset);
                fo3dialogueui::Render(mvp.m,gRepair.panel);
            }
            if(showHud&&gPlayerSession&&!Fo3BarterFocus()&&!gScriptMessagePanel.visible&&!IsFo3LoadingVisible()){
                // Script-forced lines remain visible independently of ambient chatter.
                const auto& panel=gDialoguePanel.visible?gDialoguePanel:
                    fo3worldscript::scriptSubtitle.visible?fo3worldscript::scriptSubtitle:gAmbientSubtitle;
                const bool subtitles=gDialoguePanel.visible?fqsettings::options[fqsettings::Dialogue]:
                    (fo3worldscript::scriptSubtitle.visible || fqsettings::options[fqsettings::General]);
                if(panel.visible && (subtitles || !panel.choices.empty())){
                    Mat4 offset{};
                    offset.m[0]=offset.m[5]=offset.m[10]=offset.m[15]=1.f;
                    offset.m[14]=-1.5f;
                    const auto dialogueMvp=Multiply(headMvp,offset);
                    fo3menuui::Conversation(dialogueMvp.m,panel,gPlayerSession->player,subtitles);
                }
            }

            if(showHud&&gBarter.active&&!gScriptMessagePanel.visible&&!IsFo3LoadingVisible()) {
                const auto& panel=gBarter.merchantPanel;Mat4 model{};const float yaw=panel.yaw;
                model.m[0]=std::cos(yaw);model.m[2]=-std::sin(yaw);model.m[5]=1;
                model.m[8]=std::sin(yaw);model.m[10]=std::cos(yaw);
                model.m[12]=panel.anchor[0];model.m[13]=panel.anchor[1];model.m[14]=panel.anchor[2];model.m[15]=1;
                const auto mvp=Multiply(viewProjection,model);
                if(gPlayerSession)fo3menuui::Barter(mvp.m,gPlayerSession->player,gBarter.session,gBarter.buying,gBarter.cursor.selected,
                    gBarter.playerPanel.revision+gBarter.merchantPanel.revision,gBarter.status,gBarter.controls);

            }
            for (uint32_t hand = 0; hand < 2; ++hand) {
                if (!showHud || !handPoseValid_[hand]) continue;
                const XrPosef virtualHandPose = ToVirtualPose(handLocalPoses_[hand]);
                const Mat4 model = MatrixFromPose(virtualHandPose);
                const Mat4 mvp = Multiply(viewProjection, model);
                // The right-hand interaction HUD remains; prototype controller
                // markers, build labels and the world grid are no longer drawn.
                if (hand == 1) {
                    if(WeaponHeld()&&!Fo3VatsFocus()&&!(Fo3LockpickFocus()||Fo3TerminalFocus())&&!Fo3PipboyFocus()&&!IsFo3LoadingVisible())fo3ammoui::Render(mvp.m);
                    if (doorAimActiveQ1700_&&!Fo3VatsFocus()) {
                        if (doorPromptValidQ1850_ && !GetFo3LootPanel().reference) {
                            RenderFo3InteractionHud(mvp.m, doorPromptQ1850_.data(),doorPromptCrime_);
                        }

                    }
                    const auto& loot=GetFo3LootPanel();
                    if (loot.reference&&!gTransfer.reference&&!Fo3VatsFocus()) {
                        const float yaw=lootPanelYaw_;
                        Mat4 panelModel{};
                        panelModel.m[0]=std::cos(yaw);panelModel.m[2]=-std::sin(yaw);
                        panelModel.m[5]=1;panelModel.m[8]=std::sin(yaw);panelModel.m[10]=std::cos(yaw);
                        panelModel.m[12]=loot.anchor[0];panelModel.m[13]=loot.anchor[1];panelModel.m[14]=loot.anchor[2];panelModel.m[15]=1;
                        const auto panelMvp=Multiply(viewProjection,panelModel);
                        fo3lootui::Render(panelMvp.m,loot);
                    }
                    if (false) {
                        static bool q1780HudDrawLogged = false;
                        if (!q1780HudDrawLogged) {
                            q1780HudDrawLogged = true;
                            __android_log_print(ANDROID_LOG_INFO, "FalloutQuest",
                                                "Q16.8 HUD DRAW: start=%d count=%d layout=A+OPEN/DOOR scale=1.22 HUDMainRGB=(26,255,128)",
                                                interactionStartVertex_, interactionVertexCount_);
                        }
                        // hud_main_menu.xml -> Info -> text_box.xml semantics:
                        // HUDMain system colour, glow=true, line_alpha=255,
                        // xbuttona on the left; Q16.5 mounts the 320:80 layout above the right forearm.
                        const GLboolean q1710BlendWasEnabled = glIsEnabled(GL_BLEND);
                        GLint q1710BlendSrcRgb = GL_ONE;
                        GLint q1710BlendDstRgb = GL_ZERO;
                        GLint q1710BlendSrcAlpha = GL_ONE;
                        GLint q1710BlendDstAlpha = GL_ZERO;
                        glGetIntegerv(GL_BLEND_SRC_RGB, &q1710BlendSrcRgb);
                        glGetIntegerv(GL_BLEND_DST_RGB, &q1710BlendDstRgb);
                        glGetIntegerv(GL_BLEND_SRC_ALPHA, &q1710BlendSrcAlpha);
                        glGetIntegerv(GL_BLEND_DST_ALPHA, &q1710BlendDstAlpha);

                        glDepthFunc(GL_ALWAYS);
                        glEnable(GL_BLEND);
                        glBlendFunc(GL_ONE, GL_ONE);

                        // Soft Gamebryo-style glow using the RGB-only line shader.
                        glLineWidth(7.0f);
                        SetMvpAndColor(mvp,
                                       (26.0f / 255.0f) * 0.10f,
                                       0.10f,
                                       (128.0f / 255.0f) * 0.10f);
                        glDrawArrays(GL_LINES, interactionStartVertex_, interactionVertexCount_);
                        glLineWidth(4.0f);
                        SetMvpAndColor(mvp,
                                       (26.0f / 255.0f) * 0.22f,
                                       0.22f,
                                       (128.0f / 255.0f) * 0.22f);
                        glDrawArrays(GL_LINES, interactionStartVertex_, interactionVertexCount_);

                        // Full-alpha vanilla HUDMain core: RGB(26,255,128).
                        glBlendFunc(GL_ONE, GL_ZERO);
                        glLineWidth(2.0f);
                        SetMvpAndColor(mvp, 26.0f / 255.0f, 1.0f, 128.0f / 255.0f);
                        glDrawArrays(GL_LINES, interactionStartVertex_, interactionVertexCount_);

                        glBlendFuncSeparate(q1710BlendSrcRgb, q1710BlendDstRgb,
                                            q1710BlendSrcAlpha, q1710BlendDstAlpha);
                        if (!q1710BlendWasEnabled) glDisable(GL_BLEND);
                        glLineWidth(1.0f);
                        glDepthFunc(GL_LEQUAL);
                    }
                }
            }
            const bool ordinaryHud=showHud&&!IsFo3LoadingVisible()&&!Fo3VatsFocus()&&!Fo3DialogueFocus()&&
                !Fo3ScriptMessageFocus()&&!Fo3LevelUpFocus()&&!Fo3PipboyFocus()&&!Fo3LockpickFocus()&&!Fo3TerminalFocus();
            if(ordinaryHud&&!gFo3PauseOpen&&!(gPlayerSession&&fo3player::EarlyFirstPerson(gPlayerSession->player))){
                fo3compassui::Render(headMvp.m);fo3sneakui::Render(headMvp.m);
            }
            if(ordinaryHud&&WeaponHeld()&&!gFo3PauseOpen&&!Fo3BarterFocus()&&!gTransfer.reference&&
               !Fo3MovieFocus()&&!Fo3GameplayBlocked()&&!gFo3GameplayInputSuppressed&&
               fqsettings::options[fqsettings::GuidedAmmo]&&fo3reloadui::Get().visible){
                // Use the same head-facing plane and world point for both eyes.
                const auto& guide=fo3reloadui::Get();
                auto billboard=MatrixFromPose(notificationHead_);
                billboard.m[12]=guide.point.x;billboard.m[13]=guide.point.y;billboard.m[14]=guide.point.z;
                for(int i=0;i<12;++i)billboard.m[i]*=guide.radius;
                const auto marker=Multiply(viewProjection,billboard);
                fo3reloadui::Render(headMvp.m,marker.m);
            }
            if(showHud&&Fo3VatsFocus()&&!IsFo3LoadingVisible())RenderFo3Vats(viewProjection.m,headMvp.m);
            // Modal lockpicking is last among world/hand/ordinary HUD draws.
            // It has fresh self-occlusion depth, independent of nearby models.
            if(showHud&&Fo3LockpickFocus()&&gPlayerSession) {
                glBindFramebuffer(GL_FRAMEBUFFER,framebuffer_);
                fo3lockui::Render(viewProjection.m,gLockpick,gPlayerSession->player,eye.width,eye.height);
            }
            if(showHud){
                fo3bloodui::Render(fo3worldscript::seconds);
                fo3blinkui::Render(std::max(gPlayerSeatFade,gVrLeanFade));
            }
            if (depthReady) {
                fqperf::GpuScope gpuDepth(fqperf::GpuDepthCopy);
                if (!depthFramebuffer_) glGenFramebuffers(1, &depthFramebuffer_);
                glBindFramebuffer(GL_FRAMEBUFFER, depthFramebuffer_);
                glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D,
                                       eye.depthImages[depthIndex].image, 0);
                const GLenum none = GL_NONE;
                glDrawBuffers(1, &none); glReadBuffer(GL_NONE);
                if (glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE) {
                    if (q1280PostFbo && !IsFo3LoadingVisible()) {
                        while (glGetError() != GL_NO_ERROR) {}
                        glBindFramebuffer(GL_READ_FRAMEBUFFER, q1280PostFbo);
                        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, depthFramebuffer_);
                        glBlitFramebuffer(0,0,eye.width,eye.height,0,0,eye.width,eye.height,
                                          GL_DEPTH_BUFFER_BIT,GL_NEAREST);
                        const auto depthError = glGetError();
                        depthCopied = depthError == GL_NO_ERROR;
                        if (!depthCopied) FQ_LOGE("XR depth copy failed eye=%u error=0x%X", eyeIndex, depthError);
                    }
                    // Loading is drawn in a separate physical-pose camera;
                    // omit depth metadata until that overlay has its own depth.
                }
                glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_);
            }
            rendered = true;
            if(showHud&&gFo3PauseMenu.perfHudMode&&!IsFo3LoadingVisible()) {
                const float yaw=gQ210Head[3];Mat4 model{};
                model.m[0]=std::cos(yaw);model.m[2]=-std::sin(yaw);model.m[5]=1;
                model.m[8]=std::sin(yaw);model.m[10]=std::cos(yaw);
                model.m[12]=gQ210Head[0]-std::sin(yaw)*1.3f;
                model.m[13]=gQ210Head[1];model.m[14]=gQ210Head[2]-std::cos(yaw)*1.3f;
                model.m[15]=1;
                const auto hudMvp=Multiply(viewProjection,model);
                fo3perfui::Render(hudMvp.m,gFo3PauseMenu.perfHudMode);
            }
            if(showHud&&gFo3PauseOpen&&!IsFo3LoadingVisible()) {
                // Anchor in tracking space just like the title, independent of
                // player scale, body turn and the frozen save position.
                const auto vp=Multiply(projection,ViewFromPose(view.pose));
                const auto pause=fo3titleui::Screen(vp.m);
                fo3pauseui::Render(pause.m);
                fo3titleui::RenderPaused(pause.m);
            }
            // Submit notices after every world, hand, and overlay draw.
            if(ordinaryHud){
                fo3notifyui::Render(headMvp.m);
                fo3xpui::Render(headMvp.m);
            }
            if(fqgl::counters.draws!=motionLateUiBefore)fqmotion::eye.Block(fqmotion::Ui);
            if(spacewarpProducerReady_&&fqmotion::eye.history){
                if(!vulkanGameplay_)runtimeBoundary.emplace("motion+image-release",(spacewarpSerial_%180)==1);
                const uint32_t unsupported=fqmotion::eye.reasons&~uint32_t(fqmotion::MissingHistory);
                if(spacewarpSynthesisRequested_&&unsupported){
                    if(!vulkanGameplay_)spacewarpGles_.Retain(fqmotion::eye);spacewarpCoverage_[eyeIndex]=fqmotion::eye.Coverage(false);
                    if((spacewarpSerial_%180)==1)FQ_LOGI("FQ SPACEWARP native fallback eye=%u reasons=0x%X motionPassSkipped=1",eyeIndex,fqmotion::eye.reasons);
                }
                else
#ifdef FQ_ENABLE_VULKAN
                if(vulkanGameplay_)fqvk::QueueSpacewarp(fqmotion::eye,spacewarpCoverage_);
                else
#endif
                if(motionDepthReady)spacewarpCoverage_[eyeIndex]=RenderSpacewarpEye(eyeIndex);
                else{fqmotion::eye.Block(fqmotion::Resources);spacewarpCoverage_[eyeIndex]=fqmotion::eye.Coverage(false);}
            }
            } // gameplay eye; loading has no world/HUD/post/depth-copy work
        } else {
            FQ_LOGE("Incomplete eye framebuffer");
        }
        if(fqperf::capture.recording) {
            fqopaque::externalGpuScope=false;
        }
        fqperf::EndHdrPass();
        gpuEye.Finish();
        if(spacewarp_.Requested()&&!vulkanGameplay_&&!runtimeBoundary)runtimeBoundary.emplace("image-release",false);
        glFlush();

        if(vulkanGameplay_)return rendered; // Native compositor acquisition/release happens once after stereo recording.
        XrSwapchainImageReleaseInfo releaseInfo{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
        CheckXr(xrReleaseSwapchainImage(eye.handle, &releaseInfo), "xrReleaseSwapchainImage");

        if (depthReady) CheckXr(xrReleaseSwapchainImage(eye.depthHandle, &releaseInfo), "xrReleaseSwapchainImage(depth)");
        if (depthCopied) {
            eye.depthInfo.subImage.swapchain = eye.depthHandle;
            eye.depthInfo.subImage.imageRect = {{0,0},{eye.width,eye.height}};
            eye.depthInfo.subImage.imageArrayIndex = 0;
            eye.depthInfo.minDepth = 0.0f; eye.depthInfo.maxDepth = 1.0f;
            const float scale=Fo3PlayerTrackingScale();
            eye.depthInfo.nearZ = fqspacewarp::TrackingMetres(.04f,scale);
            eye.depthInfo.farZ = fqspacewarp::TrackingMetres(125000.f/FO3_UNITS_PER_METRE_Q715,scale);
            projectionView.next = &eye.depthInfo;
        }
        projectionView.pose = view.pose;
        projectionView.fov = view.fov;
        projectionView.subImage.swapchain = eye.handle;
        projectionView.subImage.imageRect.offset = {0, 0};
        projectionView.subImage.imageRect.extent = {eye.width, eye.height};
        projectionView.subImage.imageArrayIndex = 0;
        return rendered;
    }

private:
    android_app* app_{};
    bool displayRefreshSupported_=false;
    float displayRefreshRate_=0;
    fqspacewarp::Session spacewarp_;
    fqspacewarp::History spacewarpHistory_;
    uint64_t spacewarpSerial_=0,lastHistoryRejectLog_=0;
    fqmotion::Gles spacewarpGles_;
    bool spacewarpProducerReady_=false;
    bool spacewarpVisualize_=false;
    bool spacewarpSynthesisRequested_=false;
    std::array<fqspacewarp::Coverage,2> spacewarpCoverage_{};
    std::array<std::vector<XrSwapchainImageOpenGLESKHR>,2> spacewarpMotionImages_,spacewarpDepthImages_;
    bool vulkanGameplay_{false};
    bool vulkanSwapchainsReady_{false};
    uint64_t presentationFrames_{0};
    GLuint scratchColor_{0};
    XrInstance instance_{XR_NULL_HANDLE};
    XrSystemId systemId_{XR_NULL_SYSTEM_ID};
    XrSession session_{XR_NULL_HANDLE};
    XrSpace localSpace_{XR_NULL_HANDLE};
    XrSpace floorSpace_{XR_NULL_HANDLE};
    fo3vrheight::Settings vrSettings_;
    fo3vrheight::Tracking heightTracking_;
    bool seatedMapped_=false;
    float seatedLift_=0;
    fo3vrheight::SupportAnchor supportAnchor_;
    std::string vrSettingsPath_;
    XrTime heightRecenterTime_=0,heightSampleTime_=0;
    float heightRecenterY_=0,appliedHeightLift_=0;
    bool heightRecenterValid_=false,heightLiftReady_=false;
    XrPosef notificationHead_{};
    XrSessionState sessionState_{XR_SESSION_STATE_UNKNOWN};
    bool sessionRunning_{false};
    bool exitRequested_{false};
    XrEnvironmentBlendMode blendMode_{XR_ENVIRONMENT_BLEND_MODE_OPAQUE};
    std::array<EyeSwapchain, 2> eyes_{};

    XrActionSet actionSet_{XR_NULL_HANDLE};
    XrAction poseAction_{XR_NULL_HANDLE};
    XrAction gripPoseAction_{XR_NULL_HANDLE};
    XrAction moveXAction_{XR_NULL_HANDLE};
    XrAction moveYAction_{XR_NULL_HANDLE};
    XrAction turnXAction_{XR_NULL_HANDLE};
    XrAction pipExpandAction_{XR_NULL_HANDLE};
    Mat4 expandedPipHead_{};
    XrAction sneakAction_{XR_NULL_HANDLE};
    fo3sneak::Stance sneak_;
    bool sneakDown_=false,seatBackDown_=false,seatConsumeB_=false;
    float seatTrackedY_=0;
    XrAction activateAction_{XR_NULL_HANDLE};
    XrAction pauseAction_=XR_NULL_HANDLE;
    XrAction pipBackAction_{XR_NULL_HANDLE};
    XrAction pipYAction_{XR_NULL_HANDLE};
    XrAction barterConfirmAction_{XR_NULL_HANDLE};
    uint32_t gTransferCell_=0;
    bool transferXDown_=false,transferADown_=false,transferBDown_=false;
    bool barterConfirmDown_=false;
    bool pipBackDown_=false,pipLeftAimTracked_=false;
    XrAction lootScrollAction_{XR_NULL_HANDLE};
    float lootScrollY_=0;
    float lootPanelYaw_=0;
    XrAction weaponHapticAction_{XR_NULL_HANDLE};
    XrAction fingerTriggerAction_{XR_NULL_HANDLE};
    XrAction fingerGripAction_{XR_NULL_HANDLE};
    XrAction fingerTriggerTouchAction_{XR_NULL_HANDLE};
    XrAction fingerThumbContactAction_{XR_NULL_HANDLE};
    std::array<XrPath, 2> handPaths_{XR_NULL_PATH, XR_NULL_PATH};
    std::array<XrSpace, 2> handSpaces_{XR_NULL_HANDLE, XR_NULL_HANDLE};
    std::array<XrSpace, 2> gripHandSpaces_{XR_NULL_HANDLE, XR_NULL_HANDLE};
    std::array<XrPosef, 2> handLocalPoses_{};
    std::array<XrPosef, 2> gripHandLocalPoses_{};
    std::array<bool, 2> handPoseValid_{false, false};
    std::array<bool, 2> gripHandPoseValid_{false, false};
    std::array<bool, 2> gripHandTracked_{false, false};
    float moveX_{0.0f};
    float moveY_{0.0f};
    float turnX_{0.0f};
    float activateValue_{0.0f}; // legacy Q7.1 method only; no longer sampled
    bool activateDownQ1700_{false};
    std::array<float, 2> fingerTriggerValue_{0.0f, 0.0f};
    std::array<float, 2> fingerGripValue_{0.0f, 0.0f};
    std::array<bool, 2> fingerTriggerTouched_{false, false};
    std::array<bool, 2> fingerThumbTouched_{false, false};
    bool activateLatched_{false};
    fo3scene::ResidentInputBarrier residentInputBarrier_;
    fo3vats::InputRelease vatsRelease_;
    fo3death::Sequence death_;
    const fo3player::Player* hurtOwner_=nullptr;
    uint64_t hurtGeneration_=0;
    float hurtDamage_=0;
    XrTime nextHurt_=0;
    size_t hurtVoice_=0;

    XrVector3f playerPosition_{0.0f, 0.0f, 0.0f};
    float playerYaw_{0.0f};
    bool snapTurnLatched_{false};
    XrTime lastFrameTime_{0};
    float previousHp_=0;
    double staggerUntil_=0,concussionStart_=-1;

    EGLDisplay eglDisplay_{EGL_NO_DISPLAY};
    EGLConfig eglConfig_{nullptr};
    EGLContext eglContext_{EGL_NO_CONTEXT};
    EGLSurface eglSurface_{EGL_NO_SURFACE};

    GLuint program_{0};
    GLuint vao_{0};
    GLuint vbo_{0};
    GLuint framebuffer_{0};
    GLuint depthFramebuffer_{0};
    bool depthSubmissionEnabled_{false};
    bool vulkanProbeRequested_{false};
    GLint mvpLocation_{-1};
    GLint colorLocation_{-1};
    GLint gridStartVertex_{0};
    GLsizei gridVertexCount_{0};
    GLint controllerStartVertex_{0};
    GLsizei controllerVertexCount_{0};
    GLint versionStartVertex_{0};
    GLsizei versionVertexCount_{0};
    GLint interactionStartVertex_{0};
    GLsizei interactionVertexCount_{0};
    bool doorAimActiveQ1700_{false};
    uint32_t doorAimSourceQ1840_{0u};
    std::array<char, 512> doorPromptQ1850_{};
    bool doorPromptValidQ1850_{false};
    bool doorPromptCrime_{false};
    uint64_t doorFacingSerialQ1810_{0u};

    uint64_t frameCounter_{0};
};

} // namespace

extern "C" void android_main(struct android_app* app) {
    app_dummy();
    FQ_LOGI("FalloutQuest Q7.1 native OpenXR process booting");
    // The launcher starts game audio only after selecting a verified install.
    FalloutQuestXr xr(app);
    if (!xr.Initialize()) {
        FQ_LOGE("FalloutQuest Q7.1 initialization failed");
        xr.DetachStartup();
        fo3audio::Shutdown();
        return;
    }
    xr.Run();
    fo3audio::Shutdown();
    xr.Shutdown();
    FQ_LOGI("FalloutQuest Q7.1 process stopped");
}
