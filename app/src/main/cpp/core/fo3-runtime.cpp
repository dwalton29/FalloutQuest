#include <future>
#include "rendering/distant-shading.h"
#include "rendering/mesh/fo3-actor-effect-addons.h"
#include "player/fo3-player-presentation.h"
#include "player/fo3-player-death.h"
#include "scripting/fo3-script-cell-handoff.h"
#include "npc/fo3-response-animation.h"
#include "rendering/mesh/fo3-lod-material.h"
#include "world/interaction/fo3-door-activation.h"
#include "world/interaction/fo3-world-door-anchors.h"
#include "npc/fo3-actor-clip-path.h"
#include "rendering/fo3-visual-admission.h"
#include "rendering/spacewarp/fo3-motion-gles.h"
#include "physics/fo3-contact-limit.h"
#include "physics/fo3-rigid-world.h"
#include "npc/fo3-ragdoll-pose.h"
#include "player/fo3-sneak.h"
#include "player/fo3-new-game.h"
#include "ui/chargen/fo3-name-entry.h"
#include "player/fo3-player-seat.h"
#include "npc/fo3-detection.h"
#include "scripting/fo3-script-imagespace.h"
#include "scripting/fo3-nonresident-script.h"
bool Fo3ScriptMessageFocus();
bool Fo3PlayerNameFocus();
bool Fo3SpecialBookFocus();
void ShutdownFo3Movie();
namespace fo3worldscript {
void ResetSpeech();
void CombatVoice(uint32_t actor,uint32_t target,const char* topic);
uint32_t SpeechLookTarget(uint32_t actor);
fo3script::ImagePresentation Presentation();
bool PackageEvent(uint32_t reference,uint32_t package,bool completed);
bool Event(uint32_t reference,const char* event,uint32_t activator,bool persist);
bool OwnsSpeechResultAdmission(bool admitting,uint64_t ticket);
bool AllowsPlayerDialogue();
void PauseForPlayerDialogue();
}
#include "dialogue/fo3-dialogue-session.h"
#include "dialogue/fo3-dialogue-panel.h"
#include "npc/fo3-npc-state.h"
#include "npc/fo3-npc-residency.h"
#include "npc/fo3-npc-conversation.h"
#include "dialogue/fo3-dialogue-selection.h"
#include "npc/fo3-unloaded-ai.h"
#include "data/fo3-xtel-index.h"
#include "npc/fo3-facial-data.h"
#include "npc/fo3-npc-combat.h"
#include "npc/fo3-npc-combat-assets.h"
#include "player/fo3-vr-body.h"
#include "player/fo3-vr-tracking.h"
#ifdef __ANDROID__
#include <sys/system_properties.h>
#endif
#include "ui/pipboy/fo3-pipboy-mesh.h"
#include "ui/pipboy/fo3-pipboy-renderer.h"
#include "pipboy/fo3-local-map-build.h"
#include "world/interaction/fo3-shoulder-zone.h"
#include "weapons/fo3-weapon-asset.h"
#include "weapons/fo3-grenade-flight.h"
#include "weapons/fo3-weapon-hit.h"
#include "weapons/fo3-vats-state.h"
#include "ui/menu/fo3-menu-vats-layout.h"
#include "ui/interaction/fo3-weapon-ammo-hud.h"
#include "ui/interaction/fo3-reload-guide-hud.h"
#include "ui/interaction/fo3-health-bar-hud.h"
#include "ui/interaction/fo3-compass-hud.h"
#include "ui/interaction/fo3-sneak-hud.h"
#include "ui/interaction/fo3-blink-hud.h"
#include "ui/interaction/fo3-screen-blood.h"
#include "npc/fo3-animation-bounds.h"
#include "rendering/actor-skinning.h"
#include "rendering/opaque-telemetry.h"
#include "rendering/spacewarp/fo3-driver-boundary.h"
#include "rendering/fixed-foveation.h"
#include "rendering/conservative-occlusion.h"
#include "rendering/tiled-occlusion.h"
#include "rendering/frame-hitch-timing.h"
#include "rendering/performance-capture-android.h"
#include "rendering/loading-work-scope.h"
#include "rendering/loading-diagnostics.h"
#include "rendering/loading-transfer.h"
#include "rendering/quest-render-policy.h"
#include "rendering/hdr-rtt-target.h"
#include "rendering/terrain/terrain-layer-options.h"
#include "fo3-npc-appearance.h"
#include "fo3-install-paths.h"
#include "rendering/water/fo3-water.h"
#include "world/fo3-worldspace-runtime.h"
#include "world/fo3-scene-preparation.h"
#include "world/fo3-scene-publication.h"
#include "world/fo3-visual-exchange.h"
#include "world/fo3-resident-resources.h"
#include "world/fo3-resident-authored-admission.h"
#include "scripting/fo3-script-master-match.h"
#include "world/fo3-resident-pause-clock.h"
#include "world/fo3-resident-texture-upload.h"
#include "world/fo3-resident-gpu-stage.h"
#include "world/fo3-resident-preparation-lane.h"
#include "world/fo3-resident-input-barrier.h"
#include "world/fo3-resource-exchange.h"
#include "world/fo3-resident-lighting.h"
#include "world/fo3-resident-interaction.h"
#include "world/fo3-reference-exchange.h"
#include "world/fo3-resident-exchange.h"
#include "world/fo3-resident-workflow.h"
#include "world/interaction/fo3-door-resources.h"
#include "world/fo3-world-streaming.h"
void SetNextFo3CollisionExteriorModeQ1931(bool exterior);
#include <array>
#include <cstdlib>
#include <atomic>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_set>
#include "rendering/terrain/fo3-terrain.h"
extern void SetFo3TerrainSelectionOverrideQ1890(bool enabled, float gameX, float gameY);
#include "world/interaction/fo3-authored-door-cache.h"
#include "world/interaction/fo3-door-nif-animation.h"
extern void PumpFo3AndroidEventsQ1860();
#include "world/interaction/fo3-door-prompt.h"
#include <chrono>
// Must be included at global scope before the fo3runtime namespace embeds NPC .inc files.
#include <queue>
#include <functional>
#include "world/interaction/fo3-authored-door-query.h"
#include "fo3-cell-traversal.h"
#include "ui/loading/fo3-loading-state.h"
#include "ui/loading/fo3-loading-screen.h"
#include "fo3-megaton-scene.h"
#include "npc/fo3-navigation-index.h"
#include "fo3-npc.h"
#include "fo3-actor-animation.h"
#include "npc/fo3-combat-animation.h"
#include "player/fo3-player-state.h"
#include "player/fo3-development-clock.h"
#include "ui/pause/fo3-debug-menu.h"
#include "ui/title/fo3-title-state.h"
#include "ui/interaction/fo3-item-notifications.h"
#include "ui/title/fo3-legacy-preview.h"
#include "ui/title/fo3-title-save-pose.h"
#include <ctime>
#include "audio/fo3-audio.h"
#include "audio/fo3-animation-sounds.h"
#include "world/interaction/fo3-interaction.h"
#include "ui/terminal/fo3-terminal-surface.h"
#include "world/interaction/fo3-interaction-ray.h"
#include "world/interaction/fo3-loot-cursor.h"
#include "rendering/mesh/fo3-static-nif.h"
#include "fo3-bsa-reader.h"
#include "fo3-texture-bsa.h"
#include "fo3-collision-overlay.h"
#include "physics/fo3-collision-token.h"
#include "fo3-nif-collision.h"
#include "physics/fo3-nif-trigger.h"
#include "fo3-transition.h"
#include "rendering/environment/fo3-environment.h"
#include "rendering/environment/fo3-imagespace.h"
#include "rendering/environment/fo3-weather-imagespace.h"
#include "rendering/environment/fo3-weather-light.h"
#include "rendering/environment/fo3-pc-sky.h"
#include "rendering/environment/fo3-external-emittance.h"
#include "rendering/environment/fo3-authored-color.h"
#include "rendering/environment/fo3-megaton-cell-environment.h"
float GetFo3FogPower() { return gFo3Environment.interior ? fo3cellenv::gFogPower : fo3cellenv::GetFo3FogPower(); }
#define LoadFo3ImageSpace LoadFo3BaseImageSpaceForCell
#include "rendering/environment/fo3-time-of-day.h"
#define FO3_DEFINE_WEATHER_REFRESH 1
#include "rendering/environment/fo3-weather-byte-staging.h"
#undef FO3_DEFINE_WEATHER_REFRESH
#undef LoadFo3ImageSpace
#include "rendering/environment/fo3-visual-depth.h"
#include "rendering/environment/fo3-interior-lighting.h"
#include "rendering/environment/fo3-interior-publication.h"

void SetFo3TerrainShadowQ1050(GLuint depthTexture, const float* lightMvp, bool enabled);
void RenderFo3TerrainShadowQ1050(const float* lightMvp, GLuint program, GLint mvpLocation, GLint alphaTestLocation);

bool QueueFo3MegatonEntryQ1000();
bool QueueFo3MegatonEntryQ1040();
bool QueueFo3MegatonEntryQ1860();

#include <GLES3/gl3.h>
#include <android/log.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cerrno>
#include <deque>
#include <cstring>
#include <functional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {
static fo3scene::ResidentInteractionActivity CaptureFo3SceneRefreshActivity() noexcept;
fo3scene::ResidentInteractionActivity CaptureFo3ResidentInteractionActivity() noexcept;
fo3scene::ResidentInteractionHazard Fo3ResidentInteractionHazard(uint32_t reference) noexcept;
bool Fo3ResidentInteractionAdmissionCurrent() noexcept;
bool Fo3ResidentAssetLaneBlocked();
bool Fo3ResidentFrameBlocked();
fo3title::Model gFo3Title;
std::string gFo3StartupPath=std::string(fo3title::SaveRoot)+"/player-state.fqps";
bool gFo3StartupNew=false;
uint32_t gFo3StartupQuest=0;
std::string gFo3StartupError;
std::string gFo3CheckpointPath; // Separate from the most recent save used after death.
bool gFo3PauseOpen=false,gFo3FocusPaused=false,gFo3GameplayInputSuppressed=false;
bool Fo3VatsFocus();
bool Fo3PlayerDead();
void CancelFo3NotePlayback();
bool Fo3GameplayBlockedOutsideVats(){return Fo3PlayerDead()||gFo3Title.open||gFo3PauseOpen||gFo3FocusPaused||Fo3ResidentFrameBlocked();}
bool Fo3GameplayBlocked(){return Fo3GameplayBlockedOutsideVats()||Fo3VatsFocus();}
bool Fo3ResidentLegacyStreamActive();
fo3scene::ResidentAssetActivity CaptureFo3ResidentAssetActivity();
void ResetFo3ResidentPreparationLane();
void DiscardFo3ResidentGpuStage() noexcept;
void DiscardFo3ResidentLightPlan() noexcept;
void DiscardFo3ResidentDoorInteractionPlan() noexcept;
bool QuiesceFo3ResidentForSceneChange() noexcept;
bool ShutdownFo3ResidentWorkflow() noexcept;
bool ReconcileFo3ResidentParkedWork(fo3scene::ResidentExchangeStatus status);
void ResetFo3InteriorExposureHistory();
void PrepareFo3InteriorSceneLights();
struct GpuObject;
bool Q1970ShouldRenderFullDetail(const GpuObject& object);
bool Q220IsLooseRecordType(const std::string& type);
void RetireFo3LooseBody(uint32_t reference);
bool Q1900CellVisualReadyQ19(int32_t x, int32_t y);
void Q1900LogLifetimeQ19(size_t added, size_t removed);
void Q1970ProbeNativeLod(float gameX, float gameY);
extern const float Q1890_EXTERIOR_CELL_SIZE;
extern bool gExteriorStreamingActiveQ1890;
extern bool gExteriorStreamBusyQ1890;
extern uint32_t gExteriorWorldspaceQ1890;
extern uint32_t gExteriorPersistentCellQ1890;
extern float gExteriorOriginXQ1890;
extern float gExteriorOriginYQ1890;
extern float gExteriorOriginZQ1890;
extern int32_t gExteriorWindowGridXQ1890;
extern int32_t gExteriorWindowGridYQ1890;
extern uint64_t gExteriorWindowGenerationQ1890;

// Q20.8A water executes before the post-process declarations later in this
// translation unit. Forward-declare the existing Q20.6 resolve state here.
extern GLuint q1280PostFbo;
extern GLuint q1280PostColor;
extern GLuint q1370PostDepth;
extern GLsizei q1280PostWidth;
extern GLsizei q1280PostHeight;
extern GLuint q2060MsaaFbo;
extern GLsizei q2060MsaaSamples;
extern bool q2060MsaaActive;
void Q2060ResolveEyeMsaaQ2060(GLbitfield mask = GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

extern bool gQ1920LatestGridValid;
extern int32_t gQ1920LatestGridX;
extern int32_t gQ1920LatestGridY;
void Q1990EnsureNativeLodForCell(int32_t cellX, int32_t cellY,
                                 float centerX, float centerY, float floorZ);

void Q1970AdvanceNativeLodQ19(int32_t cellX, int32_t cellY,
                              float centerX, float centerY, float floorZ);
bool Q1970AnyLodWorkerQ19();
bool Q2013NativeLodBootstrapReadyQ19(
    int32_t cellX, int32_t cellY, size_t* outReady);
bool Q2013HasNativeObjectLodForCellQ19(int32_t cellX, int32_t cellY);
bool Q1990LodBlockDesired(int32_t blockX, int32_t blockY);
bool Q1990TerrainLodBlockDesired(int32_t blockX, int32_t blockY);
// Declared here because the exterior warmup check runs before LOD definitions.
extern bool gQ2023LodAssetsDiscovered;
void Q2024GetAuthoredWarmupState(size_t& level32Ready,
                                 size_t& level32Target,
                                 size_t& highReady,
                                 size_t& highTarget);


constexpr const char* Q6H_TAG = "FalloutQuest";
constexpr float FO3_UNITS_PER_METRE = 70.0f;
constexpr float FLOOR_Y = -1.55f;
constexpr float SCENE_FORWARD = 0.00f;
constexpr size_t MAX_SCENE_OBJECTS = 1200u;
constexpr size_t MAX_MODEL_ATTEMPTS = 2000u;
constexpr float MAX_MODEL_EXTENT_UNITS = 20000.0f;
constexpr uint32_t Q2025_FLAG_VISIBLE_WHEN_DISTANT = 0x00008000u;
constexpr uint32_t Q2025_FLAG_HIGH_PRIORITY_LOD = 0x00010000u;

#define Q6H_LOGI(...) __android_log_print(ANDROID_LOG_INFO, Q6H_TAG, __VA_ARGS__)
#define Q6H_LOGW(...) __android_log_print(ANDROID_LOG_WARN, Q6H_TAG, __VA_ARGS__)
#define Q6H_LOGE(...) __android_log_print(ANDROID_LOG_ERROR, Q6H_TAG, __VA_ARGS__)

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

Vec3 Normalize(Vec3 v) {
    const float length = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (length < 1e-7f) return {0.0f, 1.0f, 0.0f};
    v.x /= length;
    v.y /= length;
    v.z /= length;
    return v;
}

Vec3 RotateX(Vec3 v, float radians) {
    const float c = std::cos(radians), s = std::sin(radians);
    return {v.x, c * v.y - s * v.z, s * v.y + c * v.z};
}

Vec3 RotateY(Vec3 v, float radians) {
    const float c = std::cos(radians), s = std::sin(radians);
    return {c * v.x + s * v.z, v.y, -s * v.x + c * v.z};
}

Vec3 RotateZ(Vec3 v, float radians) {
    const float c = std::cos(radians), s = std::sin(radians);
    return {c * v.x - s * v.y, s * v.x + c * v.y, v.z};
}

Vec3 ApplyEsmRotation(Vec3 v, const Fo3WorldPlacement& p) {
    v = RotateX(v, p.rx);
    v = RotateY(v, p.ry);
    v = RotateZ(v, p.rz);
    return v;
}

Vec3 GameDirectionToOpenXr(Vec3 v) {
    return Normalize({v.x, v.z, -v.y});
}

void Q2016MulMat4(const float a[16], const float b[16], float out[16]) {
    float r[16]{};
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
            for (int k = 0; k < 4; ++k) {
                r[col * 4 + row] +=
                    a[k * 4 + row] * b[col * 4 + k];
            }
        }
    }
    std::copy(r, r + 16, out);
}

bool Q2016InvertAffine(const float m[16], float out[16]) {
    const float a00=m[0], a01=m[4], a02=m[8];
    const float a10=m[1], a11=m[5], a12=m[9];
    const float a20=m[2], a21=m[6], a22=m[10];
    const float c00 = a11*a22 - a12*a21;
    const float c01 = a02*a21 - a01*a22;
    const float c02 = a01*a12 - a02*a11;
    const float det = a00*c00 + a10*c01 + a20*c02;
    if (std::fabs(det) < 1.0e-8f) return false;
    const float invDet = 1.0f / det;

    // Column-major inverse of the 3x3 affine basis.
    out[0]  = c00 * invDet;
    out[4]  = c01 * invDet;
    out[8]  = c02 * invDet;
    out[1]  = (a12*a20 - a10*a22) * invDet;
    out[5]  = (a00*a22 - a02*a20) * invDet;
    out[9]  = (a02*a10 - a00*a12) * invDet;
    out[2]  = (a10*a21 - a11*a20) * invDet;
    out[6]  = (a01*a20 - a00*a21) * invDet;
    out[10] = (a00*a11 - a01*a10) * invDet;
    out[3]=out[7]=out[11]=0.0f;
    out[15]=1.0f;

    const float tx=m[12], ty=m[13], tz=m[14];
    out[12] = -(out[0]*tx + out[4]*ty + out[8]*tz);
    out[13] = -(out[1]*tx + out[5]*ty + out[9]*tz);
    out[14] = -(out[2]*tx + out[6]*ty + out[10]*tz);
    return true;
}

void Q2016BuildPlacementMatrix(
        const Fo3WorldPlacement& placement,
        float centerX, float centerY, float floorZ,
        float out[16]) {
    const Vec3 xAxis = GameDirectionToOpenXr(
        ApplyEsmRotation({1.0f, 0.0f, 0.0f}, placement));
    const Vec3 yAxis = GameDirectionToOpenXr(
        ApplyEsmRotation({0.0f, 1.0f, 0.0f}, placement));
    const Vec3 zAxis = GameDirectionToOpenXr(
        ApplyEsmRotation({0.0f, 0.0f, 1.0f}, placement));
    const float s = placement.scale;

    std::fill(out, out + 16, 0.0f);
    out[0]=xAxis.x*s; out[1]=xAxis.y*s; out[2]=xAxis.z*s;
    out[4]=yAxis.x*s; out[5]=yAxis.y*s; out[6]=yAxis.z*s;
    out[8]=zAxis.x*s; out[9]=zAxis.y*s; out[10]=zAxis.z*s;
    out[12]=(placement.x-centerX)/FO3_UNITS_PER_METRE;
    out[13]=FLOOR_Y+(placement.z-floorZ)/FO3_UNITS_PER_METRE;
    out[14]=SCENE_FORWARD-(placement.y-centerY)/FO3_UNITS_PER_METRE;
    out[15]=1.0f;
}

bool Q2016RelativeMatrix(
        const float representative[16],
        const float target[16],
        float out[16]) {
    float inverse[16]{};
    if (!Q2016InvertAffine(representative, inverse)) return false;
    Q2016MulMat4(target, inverse, out);
    return true;
}

std::shared_ptr<const fo3dooranim::Asset> LoadFo3ObjectAnimation(const std::string& model){
    using Ptr=std::shared_ptr<const fo3dooranim::Asset>;
    static std::mutex mutex;static std::unordered_map<std::string,Ptr> cache;
    {std::lock_guard<std::mutex> lock(mutex);const auto i=cache.find(model);if(i!=cache.end())return i->second;}
    Ptr result;std::vector<uint8_t> bytes;
    if(LoadFalloutMeshFile(model,bytes,nullptr)){
        fo3dooranim::Asset asset;
        if(fo3anim::DecodeObjectAnimation(bytes,asset.hierarchy,asset.blockBones,asset.clips,true)){
            for(auto& bone:asset.hierarchy.bones)if(bone.parent<0)bone.bind={};
            if(fo3anim::FinalizeSkeleton(asset.hierarchy))result=std::make_shared<const fo3dooranim::Asset>(std::move(asset));
        }
    }
    std::lock_guard<std::mutex> lock(mutex);return cache.emplace(model,result).first->second;
}

// Q24.1: decode embedded Open/Close controller sequences once per unique DOOR
// model. World doors may also contain visibility and optional effect tracks.
std::shared_ptr<const fo3dooranim::Asset>
Q2401LoadDoorNifAnimation(const std::string& modelPath) {
    using AssetPtr=std::shared_ptr<const fo3dooranim::Asset>;
    static std::mutex mutex;
    static std::unordered_map<std::string,AssetPtr> cache;
    {
        std::lock_guard<std::mutex> lock(mutex);
        const auto found=cache.find(modelPath);
        if(found!=cache.end()) return found->second;
    }

    AssetPtr decoded;
    std::vector<uint8_t> bytes;
    std::string resolved;
    if(LoadFalloutMeshFile(modelPath,bytes,&resolved)) {
        fo3anim::Skeleton hierarchy;
        std::vector<int> blockBones;
        std::vector<fo3anim::Clip> clips;
        if(fo3anim::DecodeObjectAnimation(bytes,hierarchy,blockBones,clips,true)) {
            fo3dooranim::Asset asset;
            if(fo3dooranim::Configure(
                    std::move(hierarchy),std::move(blockBones),
                    std::move(clips),asset,true)) {
                decoded=std::make_shared<const fo3dooranim::Asset>(
                    std::move(asset));
            }
        }
    }

    bool inserted=false;
    {
        std::lock_guard<std::mutex> lock(mutex);
        const auto result=cache.emplace(modelPath,decoded);
        decoded=result.first->second;
        inserted=result.second;
    }
    if(inserted) {
        if(decoded) {
            const auto& open=decoded->clips[static_cast<size_t>(decoded->openClip)];
            const auto& close=decoded->clips[static_cast<size_t>(decoded->closeClip)];
            const char* target=decoded->collisionBone>=0
                ? decoded->hierarchy.bones[static_cast<size_t>(decoded->collisionBone)].name.c_str()
                : "<multi-track>";
            Q6H_LOGI("Q24.1 DOOR NIF ANIM: model=%s resolved=%s open=%.4fs close=%.4fs target=%s openTracks=%zu closeTracks=%zu source=embedded-NiControllerSequence",
                     modelPath.c_str(),resolved.c_str(),
                     fo3dooranim::Duration(*decoded,true),
                     fo3dooranim::Duration(*decoded,false),
                     target,open.tracks.size(),close.tracks.size());
        } else {
            Q6H_LOGI("Q24.1 DOOR NIF ANIM: model=%s result=no-embedded-Open-Close fallback=legacy-rigid",
                     modelPath.c_str());
        }
    }
    return decoded;
}

// Geometry/properties prepared on the existing scene worker. Never decode NIFs
// or read archives from a grab/finger/contact update.
struct Fo3PreparedRigidBody {fo3rigid::Asset asset;Vec3 centerGame;};
std::shared_ptr<const Fo3PreparedRigidBody> PrepareFo3RigidBody(
    const Fo3WorldPlacement& placement,const std::vector<Fo3StaticNifMesh>& meshes,uint32_t fragment=UINT32_MAX) {
    if(!Q220IsLooseRecordType(placement.baseRecordType)&&placement.baseRecordType!="MSTT")return {};
    auto out=std::make_shared<Fo3PreparedRigidBody>();
    using Shapes=std::shared_ptr<const std::vector<Fo3NifCollisionShapeQ6F>>;
    static std::mutex mutex;static std::unordered_map<std::string,Shapes> cache;Shapes source;
    {std::lock_guard<std::mutex> lock(mutex);const auto i=cache.find(placement.modelPath);if(i!=cache.end())source=i->second;}
    if(!source){std::vector<Fo3NifCollisionShapeQ6F> decoded;if(!LoadFo3NifCollisionShapesComplete(placement.modelPath,decoded))decoded.clear();
        auto next=std::make_shared<const std::vector<Fo3NifCollisionShapeQ6F>>(std::move(decoded));
        std::lock_guard<std::mutex> lock(mutex);source=cache.emplace(placement.modelPath,next).first->second;}
    std::vector<Fo3NifCollisionShapeQ6F> selected;
    if(fragment!=UINT32_MAX){
        for(const auto& shape:*source)if(shape.bodyBlock==fragment&&shape.destructionPart)selected.push_back(shape);
        if(selected.empty())return {};
    }
    const auto& shapes=fragment==UINT32_MAX?*source:selected;
    const bool authored=!shapes.empty();
    if(placement.baseRecordType=="MSTT"&&!Fo3MovablePropBody(shapes))return {};
    Vec3 modelCenter{};
    if(authored){
        for(const auto& shape:shapes)if(shape.physicalProperties){
            const auto& a=shape;out->asset.material={a.massKg,a.friction,a.restitution,a.linearDamping,a.angularDamping,{},true};
            modelCenter={a.centerOfMass[0],a.centerOfMass[1],a.centerOfMass[2]};
            const Vec3 axis[3]{ApplyEsmRotation({1,0,0},placement),ApplyEsmRotation({0,1,0},placement),ApplyEsmRotation({0,0,1},placement)};
            const float R[9]{axis[0].x,axis[1].x,axis[2].x,axis[0].z,axis[1].z,axis[2].z,-axis[0].y,-axis[1].y,-axis[2].y};
            for(int i=0;i<3;++i)for(int j=0;j<3;++j)for(int k=0;k<3;++k)for(int l=0;l<3;++l)
                out->asset.material.tensor[i*3+j]+=R[i*3+k]*a.inertiaTensor[k*3+l]*R[j*3+l]*.01f*placement.scale*placement.scale;
            break;
        }
    }else{
        Vec3 lo{INFINITY,INFINITY,INFINITY},hi{-INFINITY,-INFINITY,-INFINITY};
        for(const auto& mesh:meshes)for(size_t i=0;i+2<mesh.positions.size();i+=3){
            lo.x=std::min(lo.x,mesh.positions[i]);lo.y=std::min(lo.y,mesh.positions[i+1]);lo.z=std::min(lo.z,mesh.positions[i+2]);
            hi.x=std::max(hi.x,mesh.positions[i]);hi.y=std::max(hi.y,mesh.positions[i+1]);hi.z=std::max(hi.z,mesh.positions[i+2]);
        }
        modelCenter={(lo.x+hi.x)*.5f,(lo.y+hi.y)*.5f,(lo.z+hi.z)*.5f};
    }
    auto rotated=[&](Vec3 p){return ApplyEsmRotation({p.x*placement.scale,p.y*placement.scale,p.z*placement.scale},placement);};
    const auto c=rotated(modelCenter);out->centerGame={placement.x+c.x,placement.y+c.y,placement.z+c.z};
    auto hull=[&](const std::vector<float>& vertices){std::vector<fo3rigid::V> points;points.reserve(vertices.size()/3);
        for(size_t i=0;i+2<vertices.size();i+=3){const auto q=rotated({vertices[i]-modelCenter.x,vertices[i+1]-modelCenter.y,vertices[i+2]-modelCenter.z});points.push_back({q.x/FO3_UNITS_PER_METRE,q.z/FO3_UNITS_PER_METRE,-q.y/FO3_UNITS_PER_METRE});}
        if(points.size()>=4)out->asset.hulls.push_back(std::move(points));};
    if(authored){for(const auto& shape:shapes)hull(shape.positions);}
    else for(const auto& mesh:meshes)hull(mesh.positions);
    auto visible=[&](const Fo3StaticNifMesh& mesh,uint32_t index)->fo3rigid::V{
        const size_t i=size_t(index)*3;const auto q=rotated({mesh.positions[i]-modelCenter.x,mesh.positions[i+1]-modelCenter.y,mesh.positions[i+2]-modelCenter.z});return {q.x/FO3_UNITS_PER_METRE,q.z/FO3_UNITS_PER_METRE,-q.y/FO3_UNITS_PER_METRE};};
    for(const auto& mesh:meshes)for(size_t i=0;i+2<mesh.indices.size();i+=3)
        out->asset.surface.push_back({visible(mesh,mesh.indices[i]),visible(mesh,mesh.indices[i+1]),visible(mesh,mesh.indices[i+2])});
    return out->asset.hulls.empty()?nullptr:out;
}

struct CpuObject {
#ifdef FQ_ENABLE_VULKAN
    fqdetail::Levels geometryLevels;
#endif
    std::shared_ptr<const fo3doorpick::Bounds> doorActivation;
    bool nonvisualResident=false;
    std::shared_ptr<const Fo3PreparedRigidBody> rigidBody;
    Fo3WorldPlacement placement;
    Fo3StaticNifMesh mesh;
    std::vector<Vec3> positionsGame;
    std::vector<fo3occ::Surface> occluders;
    std::vector<Vec3> normalsGame;
    std::vector<Vec3> tangentsGame;
    std::vector<Vec3> bitangentsGame;

    // Q19.6: final interleaved vertex stream is prepared by the CELL worker.
    // Non-Q19 callers lazily populate it in UploadCpuObject as before.
    std::vector<float> q1960ExpandedVertices;
    bool q1960ExpandedReady = false;
    bool q236IndexedPrepared = false;
    // Explicit loader provenance, not a fabricated ESM record type. Native
    // terrain/object LOD is immutable too, including Level8/16/32 and .High.
    bool q237ImmutableNativeLod = false;
    float q1960MinX = 0.0f, q1960MaxX = 0.0f;
    float q1960MinY = 0.0f, q1960MaxY = 0.0f;
    float q1960MinZ = 0.0f, q1960MaxZ = 0.0f;
    uint32_t q2016ShapeIndex = 0u;
    uint32_t mergedExtraShapes = 0;
    std::shared_ptr<const fo3dooranim::Asset> q2401DoorAnimation;
    int q2401AnimationBone = -1;
};

struct GpuObject {
    std::shared_ptr<const std::vector<fo3interaction::Point>> interactionTriangles;
    unsigned sceneryProbeGroup=0;
    mutable int geometryTier=-1;
    float geometryScale=1.f;
    std::shared_ptr<const fo3doorpick::Bounds> doorActivation;
    mutable uint64_t motionIdentity=0;
    std::shared_ptr<fqspacewarp::Drawable> motionShape;
    std::shared_ptr<const Fo3PreparedRigidBody> rigidBody;
    Vec3 rigidCenter{};
    std::shared_ptr<const fo3terminal::Surface> terminalScreen;
    std::shared_ptr<const std::vector<fo3occ::Surface>> occluders;
    mutable uint64_t occlusionGeneration=0;
    mutable bool occlusionHidden=false;
    std::shared_ptr<const fo3scene::ResidentTextureOwnership> residentTextures;
    bool pipboy=false,pipScreen=false,pipEffect=false;
    int pipButton=-1;
    int pipDial=-1;
    mutable uint64_t interiorLightFrame = UINT64_MAX;
    mutable fo3interior::Selection interiorLights;
    mutable uint64_t interiorLightRevision=0;
    GLuint skinAttributes=0, skinPalette=0;
    int skinMode=0;
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint q236IndexBuffer = 0;
    bool q236Indexed = false;
    GLsizei q236UniqueVertices = 0;
    GLuint diffuse = 0;
    GLuint normal = 0;
    GLuint glow = 0;
    GLuint environmentCube = 0;
    GLuint environmentMask = 0;
    GLsizei vertexCount = 0;
    float glossiness = 10.0f;
    float materialAlpha = 1.0f;
    float alphaThreshold = 0.5f;
    bool alphaBlend = false;
    bool alphaTest = false;
    uint8_t alphaSourceBlend = 6u;
    uint8_t alphaDestBlend = 7u;
    bool zBufferTestQ1200 = true;
    bool zBufferWriteQ1200 = true;
    bool realDiffuse = false;
    bool realNormal = false;
    bool realGlow = false;
    bool realEnvironmentCube = false;
    bool realEnvironmentMask = false;
    bool environmentEnabledQ2050 = false;
    float environmentMapScaleQ2050 = 1.0f;
    bool noLighting = false;
    bool noLightingFalloff = false;
    float noLightingFalloffParams[4]{0.0f, 1.0f, 1.0f, 1.0f};
    bool stencilDrawModePresent = false;
    uint8_t stencilDrawMode = 0u;
    bool decalQ1170 = false;
    bool useVertexColor = false;
    bool useVertexAlpha = false;
    bool specularEnabled = false;
    float specularColor[3]{1.0f, 1.0f, 1.0f};
    float emissiveColor[3]{0.0f, 0.0f, 0.0f};
    float emissiveMult = 1.0f;
    bool externalEmittanceFlagQ1380 = false;
    bool externalEmittanceEnabledQ1380 = false;
    bool externalEmittanceRegionQ1380 = false;
    float externalEmittanceColorQ1380[3]{0.0f, 0.0f, 0.0f};
    uint32_t externalEmittanceFormIdQ1380 = 0u;
    uint32_t refFormId = 0;
    uint32_t baseFormId = 0;
    std::string editorId;
    std::string modelPath;
    int32_t q1970GridX = 0;
    int32_t q1970GridY = 0;
    bool q1990NativeLod = false;
    bool q2024TerrainLod = false;
    bool q2025LandscapeRock = false;
    bool q2025VisibleWhenDistant = false;
    bool q2025HighPriorityLod = false;
    bool q210PlayerBody = false;
    bool q220LooseObject = false;
    uint64_t fragmentId=0;
    int modelStage=-1;
    bool physicalWeapon = false;
    bool q230NpcActor = false;
    bool q2400SwingDoor = false;
    bool scriptAnimated=false,scriptVisible=true,retainedSwitch=false;
    bool geneScreen=false;
    std::array<float,4> geneUv{};
    bool nonvisualResident=false;
    std::shared_ptr<const fo3dooranim::Asset> q2401DoorAnimation;
    int q2401AnimationBone = -1;
    float q223PlacementScale = 1.0f;
    float q220DynamicTransform[16]{
        1,0,0,0,
        0,1,0,0,
        0,0,1,0,
        0,0,0,1
    };
    // Door vertices are already expanded into scene coordinates. Q24.1 stores
    // the conjugated NIF-node delta here, preserving the authored child pivot.
    // Q24.0's whole-object hinge remains only as a fallback for door NIFs that
    // genuinely have no embedded Open/Close controller sequence.
    float scriptDiffuseRows[2][4]{};
    float q2400DoorTransform[16]{
        1,0,0,0,
        0,1,0,0,
        0,0,1,0,
        0,0,0,1
    };
    // Q21.16: authored upperbody.nif can participate in the VR IK solve
    // without being visually drawn underneath equipped armour.
    bool q215IkReferenceOnly = false;
    std::string baseRecordType;
    Fo3DoorTeleport teleport;
    float minX = 0.0f, maxX = 0.0f;
    float minY = 0.0f, maxY = 0.0f;
    float minZ = 0.0f, maxZ = 0.0f;
    uint32_t q2016ShapeIndex = 0u;
    uint32_t mergedExtraShapes = 0;
    uint64_t q2016BatchKey = 0u;
    float q2016PlacementMatrix[16]{
        1,0,0,0,
        0,1,0,0,
        0,0,1,0,
        0,0,0,1
    };
    bool q2017SharedCandidate = false;
    bool q2017SharedGeometry = false;
    uint64_t q2017SharedMeshKey = 0u;
    float q2017RelativeMatrix[16]{
        1,0,0,0,
        0,1,0,0,
        0,0,1,0,
        0,0,0,1
    };
    std::vector<Vec3> q1580NormalSamples;
};

struct CachedGpuTexture {
    GLuint id = 0;
    bool real = false;
    bool opaque = false;
};

// Q20.15: keep the 7x7 buffer resident, but reject AABBs outside the current
// eye frustum before any GL state changes. Bounds are already in scene metres.
// These runtime objects are defined later in this translation unit.
extern bool gWaterReflectionPassQ2090;
extern std::vector<GpuObject> gObjects;

Vec3 Q2400TransformPoint(const float m[16], Vec3 p) {
    return {
        m[0]*p.x + m[4]*p.y + m[8]*p.z + m[12],
        m[1]*p.x + m[5]*p.y + m[9]*p.z + m[13],
        m[2]*p.x + m[6]*p.y + m[10]*p.z + m[14],
    };
}
void Q2400ObjectBounds(const GpuObject& object, Vec3& minimum, Vec3& maximum) {
    if (!object.q2400SwingDoor&&!object.scriptAnimated) {
        minimum={object.minX,object.minY,object.minZ};
        maximum={object.maxX,object.maxY,object.maxZ};
        return;
    }
    minimum={1e30f,1e30f,1e30f};
    maximum={-1e30f,-1e30f,-1e30f};
    for(int corner=0;corner<8;++corner) {
        const Vec3 p=Q2400TransformPoint(object.q2400DoorTransform,
            {corner&1?object.maxX:object.minX,
             corner&2?object.maxY:object.minY,
             corner&4?object.maxZ:object.minZ});
        minimum.x=std::min(minimum.x,p.x);maximum.x=std::max(maximum.x,p.x);
        minimum.y=std::min(minimum.y,p.y);maximum.y=std::max(maximum.y,p.y);
        minimum.z=std::min(minimum.z,p.z);maximum.z=std::max(maximum.z,p.z);
    }
}

float gFrustumPadding = 1.0f;
bool gQ2015FrustumCullActive = false;
float gQ2015FrustumMvp[16]{};
questrender::Frustum gQ223Frustum;
uint64_t gQ2015CullTested = 0u;
uint64_t gQ2015CullRejected = 0u;
uint64_t gQ2015CullPassed = 0u;
uint64_t gQ2015CullScopes = 0u;

#include "rendering/actor-gpu-skin.inc"
void PrepareFo3InteriorObjectLights(GpuObject&,const QActorSkin*);

bool Q2015AabbVisible(const GpuObject& object) {
    // Q20.20: reflection passes now install their own reflected-camera frustum.
    // Do not bypass culling merely because we are drawing the planar mirror.
    if (!gQ2015FrustumCullActive) return true;
    if (object.minX > object.maxX || object.minY > object.maxY ||
        object.minZ > object.maxZ) return true;

    Vec3 q2400Min{},q2400Max{};
    Q2400ObjectBounds(object,q2400Min,q2400Max);
    ++gQ2015CullTested;
    const bool visible = questrender::Visible(gQ223Frustum,
        {q2400Min.x,q2400Max.x,q2400Min.y,q2400Max.y,q2400Min.z,q2400Max.z},
        gFrustumPadding);
    if (visible) ++gQ2015CullPassed; else ++gQ2015CullRejected;
    return visible;
}

struct Q2015FrustumCullScope {
    float previousPadding = 1.0f;
    bool previousActive = false;
    float previousMvp[16]{};
    questrender::Frustum previousFrustum;

    explicit Q2015FrustumCullScope(const float* mvp, float padding = 1.0f) {
        previousPadding = gFrustumPadding; gFrustumPadding = padding;
        previousActive = gQ2015FrustumCullActive;
        previousFrustum=gQ223Frustum;
        gQ223Frustum=questrender::Frustum(mvp);
        if (previousActive)
            std::copy(gQ2015FrustumMvp, gQ2015FrustumMvp + 16, previousMvp);
        std::copy(mvp, mvp + 16, gQ2015FrustumMvp);
        gQ2015FrustumCullActive = true;
    }
    ~Q2015FrustumCullScope() {
        gFrustumPadding = previousPadding;
        gQ223Frustum=previousFrustum;
        if (previousActive) {
            std::copy(previousMvp, previousMvp + 16, gQ2015FrustumMvp);
            gQ2015FrustumCullActive = true;
        } else {
            gQ2015FrustumCullActive = false;
        }
        ++gQ2015CullScopes;
        // Formerly emitted hundreds of FRUSTUM lines per second in outdoor
        // scenes (4,714 in a 17s capture). Preserve counters/visibility, but
        // sample once per second to avoid logcat and formatting overhead.
        if ((gQ2015CullScopes % 300u) == 0u) {
            static uint64_t lastReportUs=0u;
            const uint64_t nowUs=fqloadprofile::NowUs();
            if(lastReportUs && nowUs-lastReportUs < 1000000u)return;
            lastReportUs=nowUs;
            const double pct = gQ2015CullTested > 0u
                ? 100.0 * static_cast<double>(gQ2015CullRejected) /
                  static_cast<double>(gQ2015CullTested)
                : 0.0;
            Q6H_LOGI("Q20.20 FRUSTUM: tested=%llu rejected=%llu passed=%llu rejectedPct=%.1f liveShapes=%zu scope=nested-main+reflection-aabb conservativePaddingM=1.0",
                     static_cast<unsigned long long>(gQ2015CullTested),
                     static_cast<unsigned long long>(gQ2015CullRejected),
                     static_cast<unsigned long long>(gQ2015CullPassed),
                     pct, gObjects.size());
            gQ2015CullTested = gQ2015CullRejected = gQ2015CullPassed = 0u;
        }
    }
};

GLuint gProgram = 0;
GLint gMvpLocation = -1;
GLint gInstancingEnabledLocationQ2016 = -1;
GLint gFastMaterialLocation = -1;
float gOpaqueLodClipCells[25*4]{};
int gOpaqueLodClipCount = 0;
float gNativeLodOffsetFactor = 0, gNativeLodOffsetUnits = 0;
bool gNativeLodOffsetActive = false;
GLint gObjectTransformEnabledLocationQ2017 = -1;
GLint gObjectTransformLocationQ2017 = -1;
GLuint gInstanceBufferQ2016 = 0u;
bool gInstancedDrawActiveQ2016 = false;
size_t gInstanceMatrixBaseFloatQ2017 = 0u;
GLsizei gInstanceCountQ2017 = 0;
GLint gDiffuseLocation = -1;
GLint gNormalLocation = -1;
GLint gGlossinessLocation = -1;
GLint gNormalStrengthLocation = -1;
GLint gMaterialAlphaLocation = -1,gScriptDiffuseRowULocation=-1,gScriptDiffuseRowVLocation=-1;
GLint gAlphaTestLocation = -1;
GLint gWeaponHeadClearanceLocation = -1;
GLint gAlphaThresholdLocation = -1;
GLint gGlowLocationQ1020 = -1;
GLint gNoLightingLocationQ1020 = -1;
GLint gNoLightingFalloffLocationQ1160 = -1;
GLint gNoLightingFalloffParamsLocationQ1160 = -1;
GLint gUseVertexColorLocationQ1020 = -1;
GLint gUseVertexAlphaLocationQ1020 = -1;
GLint gSpecularEnabledLocationQ1020 = -1;
GLint gSpecularColorLocationQ1020 = -1;
GLint gEnvironmentCubeLocationQ2050 = -1;
GLint gEnvironmentMaskLocationQ2050 = -1;
GLint gEnvironmentPassLocationQ2050 = -1;
GLint gEnvironmentScaleLocationQ2050 = -1;
GLint gEnvironmentCustomMaskLocationQ2050 = -1;
bool gEnvironmentPassEnabledQ205A = true;
size_t gEnvironmentCandidatesQ205A = 0u;
size_t gEnvironmentEnabledMaterialsQ205A = 0u;
size_t gEnvironmentCubeFailuresQ205A = 0u;
size_t gEnvironmentMaskFailuresQ205A = 0u;
uint64_t gEnvironmentHeartbeatFrameQ205A = 0u;
GLint gEmissiveColorLocationQ1020 = -1;
GLint gEmissiveMultLocationQ1020 = -1;
GLint gGlowEnabledLocationQ1020 = -1;
GLint gExternalEmittanceEnabledLocationQ1380 = -1;
GLint gExternalEmittanceColorLocationQ1380 = -1;
GLint gNativeLodClipEnabledLocationQ1810 = -1;
GLint gLodFadeModeLocationQ2021 = -1;
GLint gTerrainLodModeLocationQ2024 = -1;
GLint gLodFadePlayerLocationQ2021 = -1;
GLint gLodFadeRangeLocationQ2021 = -1;
GLint gNativeLodClipCellCountLocationQ1900 = -1;
GLint gNativeLodClipCellsLocationQ1900 = -1;
GLint gWaterReflectionClipEnabledLocationQ2090 = -1;
GLint gWaterReflectionPlaneYLocationQ2090 = -1;
bool gWaterReflectionPassQ2090 = false;
float gWaterReflectionPlaneYQ2090 = 0.0f;
GLint gLightMvpLocationQ1050 = -1;
GLint gShadowMapLocationQ1050 = -1;
GLint gShadowTexelLocationQ1050 = -1;
GLint gShadowsEnabledLocationQ1050 = -1;
GLuint gShadowFboQ1050 = 0;
GLuint gShadowDepthQ1050 = 0;
GLuint gShadowProgramQ1050 = 0;
GLint gShadowMvpLocationQ1050 = -1;
GLint gShadowDiffuseLocationQ1050 = -1;
GLint gShadowAlphaTestLocationQ1050 = -1;
GLint gShadowAlphaThresholdLocationQ1050 = -1;
float gLightMvpQ1050[16]{};
float gShadowLastEyeQ1050[3]{1e30f, 1e30f, 1e30f};
float gShadowLastSunQ1050[3]{0.0f, 0.0f, 0.0f};
bool gShadowReadyQ1050 = false;
bool gShadowDirtyQ1050 = true;
constexpr GLsizei Q1050_SHADOW_SIZE = 1024;
GLint gAmbientColorLocationQ1000 = -1;
GLint gSunlightColorLocationQ1000 = -1;
GLint gSunDirectionLocationQ1000 = -1;
GLint gEyePositionLocationQ1010 = -1;
GLint gFogColorLocationQ1010 = -1;
GLint gFogNearLocationQ1010 = -1;
GLint gFogFarLocationQ1010 = -1;
GLint gFogPowerLocationQ1410 = -1;
GLint gFogNearVertexLocationQ1532 = -1;
GLint gFogFarVertexLocationQ1532 = -1;
GLint gFogPowerVertexLocationQ1532 = -1;
GLint gSunDirectionVertexLocationQ1540 = -1;
GLint gEyePositionVertexLocationQ1630 = -1;
GLint gInteriorModeLocation = -1;
GLint gLocalLightCountLocationQ1010 = -1;
GLint gLocalLightPosRadiusLocationQ1010 = -1;
GLint gLocalLightColorFalloffLocationQ1010 = -1;
std::vector<GpuObject> gObjects;
fo3scene::VisualPublication gFo3VisualPublication;

struct Q2400InteriorDoorState {
    bool targetOpen=false;
    bool collisionDisabled=false;
    float progress=0.0f;
    int swingSign=1;
    uint64_t collisionSceneSerial=0u;
    std::chrono::steady_clock::time_point lastUpdate{};
    bool q2401NifAnimation=false;
    bool q2401Moving=false;
    bool articulatedCollision=false;
    double lastCollisionSample=-1,lastSoundSample=-1;
    std::chrono::steady_clock::time_point q2401Started{};
    fo3anim::Pose q2401Pose;
};
std::unordered_map<uint32_t,Q2400InteriorDoorState> gQ2400InteriorDoors;
uint64_t gQ2400DoorSceneSerial=1u;

// Q21.0: real Fallout actor geometry kept outside CELL ownership.
std::vector<GpuObject> gQ210PlayerBody;
struct Q230RigPart {
    fo3face::ExpandedDeltas facialDeltas;
    std::vector<float> facialBind,facialWork;
    std::vector<uint32_t> facialIndices;
    fo3face::Weights facialPublished{},facialRadius{};
    QActorSkin skin;
    std::vector<int> bones;
    std::vector<fo3anim::Matrix> sceneToBone;
    std::vector<std::array<float,3>> hitVertices;
    std::vector<uint8_t> hitRegions;
    std::vector<std::pair<std::array<float,3>,std::array<float,3>>> interactionBounds;
    fo3anim::Matrix placement{}, inversePlacement{}, scenePlacement{}, inverseScenePlacement{};
    bool hasUnweighted=false;
    int rigidBone = -1;
    size_t gpuIndex = 0;
    float centerX=0, centerY=0, floorZ=0;
};
struct Q240NavigationGraph {
    fo3npc::NavigationIndex nearest;
    std::vector<fo3npc::RoamTriangle> roam;
    std::vector<std::shared_ptr<const Fo3NpcNavMeshQ240>> meshes;
    std::unordered_map<uint32_t,size_t> byForm;
    std::vector<size_t> triangleOffsets;
    size_t triangleCount=0u;
};
struct Q230CombatWeapon {
    fo3weapon::Definition definition;
    fo3anim::Skeleton model;
    std::vector<int> modelBlocks;
    std::array<fo3anim::Clip,4> clips; // aim, attack, reload, recoil
    std::array<fo3anim::Clip,2> aimVariants;
    std::vector<size_t> gpu;
    std::array<float,3> muzzle{};
    bool ready=false;
};
struct Q230ActorVisual {
  int geometryTier=-1;
  std::unordered_map<uint32_t,fo3anim::Clip> responseClips;
  uint32_t responseIdle=0,responseToken=0,responseInfo=0;
  double responseStarted=0,responseLastTime=-1;
    std::unordered_map<std::string,std::shared_ptr<const fo3face::Tri>> facialAssets;
    fo3face::Weights facialWeights{};
    Fo3NpcActorQ230 source;
    fo3npc::RuntimeState runtime;
    fo3sneak::Observer playerDetection;
    std::array<fo3anim::Clip,size_t(fo3npc::Animation::Count)> animations;
    std::array<std::array<fo3anim::Clip,3>,6> authoredHitClips; // 18 original IDLE hit variants.
    int activeAnimation=0,headBone=-1,chestBone=-1;
    std::vector<fo3anim::Transform> blendFrom;
    std::vector<uint8_t> basePriorities,blendPrioritiesFrom;
    double blendStart=-1;
    fo3anim::Matrix dialogueRoot=fo3anim::Identity();
    fo3anim::Skeleton skeleton;
    fo3anim::Clip clip;
    fo3anim::Pose pose;
    std::shared_ptr<const fo3rag::Definition> ragdollDefinition;
    std::shared_ptr<const fo3player::CorpsePose> corpsePose;
    mutable std::shared_ptr<const fo3player::CorpsePose> boundsCorpse;
    mutable fo3anim::Matrix corpseBoundsScene{};
    mutable questrender::Bounds cachedCorpseBounds{};
    std::vector<int> ragdollBones;
    std::vector<float> ragdollScales;
    bool ragdollStarted=false;
    bool ragdollParked=false;
    fo3rigid::V parkedRoot{};
    std::array<float,3> ragdollPreviousPosition{},ragdollVelocity{};
    double ragdollMotionAt=-1;
    fo3npc::CombatPose combatPose;
    std::vector<CpuObject> parts;
    std::vector<GpuObject> objects;
    std::vector<Q230RigPart> rigs;
    std::vector<fo3anim::Envelope> renderEnvelope;
    std::shared_ptr<const Fo3NpcNavMeshQ240> navigation;
    std::shared_ptr<const Q240NavigationGraph> navigationGraph;
    std::vector<std::array<float,3>> aiPathGame;
    std::vector<std::pair<size_t,size_t>> aiPathSurfaces;
    std::array<float,3> aiAnchorGame{};
    size_t aiPathIndex=0u;
    uint32_t aiPackage=0u,aiSequence=0u;
    double aiLastUpdate=-1.0,aiRepathAt=0.0;
    std::unordered_map<uint32_t,Q230CombatWeapon> combatWeapons;
    bool stateRestored=false;
    uint64_t scriptMoveEpoch=0;
    uint64_t animationSerial=0;
    GpuObject renderBounds;
    bool renderBoundsReady=false, renderVisible=true;
    std::unordered_map<std::string,Fo3RgbaTexture> generatedTextures;
    std::chrono::steady_clock::time_point animationStart{};
    bool poseReady=false,skinPending=false,liveBoxReady=false;
    fqskin::PoseBox liveBox;
    uint64_t lastFrame = UINT64_MAX;
    uint64_t profiledAnimationFrame=UINT64_MAX;
};
float gPlayerSneakDrop=0,gPlayerDetectionSpeed=0;
fo3sneak::Noise gPlayerDetectionShot,gPlayerDetectionStep;
fo3sneak::Indicator gPlayerSneakIndicator=fo3sneak::Indicator::Hidden;
fo3seat::State gPlayerSeat;
float gPlayerSeatFade=0,gVrLeanFade=0;
fo3vr::V gVrLean{},gVrFootOffset{};
fo3vr::R gVrFootRotation=fo3vr::Identity();
std::vector<Q230ActorVisual> gQ230NpcActors;
uint64_t gQ230NpcResidenceRevision=0;
fo3health::Tracker gQ230HealthBars;
static fo3unloaded::Scheduler gQ230UnloadedScheduler;
void Q230DeleteNpcActors();
void Q230PrepareActors(uint32_t cell, uint32_t worldspace,
    std::vector<Q230ActorVisual>& out, const std::atomic<bool>& cancel,
    const fo3player::PagedStateMap<fo3player::ActorState>* savedOverride=nullptr,
    const std::unordered_set<uint32_t>* onlyRefs=nullptr,
    const fo3player::Catalog* catalogOverride=nullptr,float centreX=0,float centreY=0,
    const std::unordered_map<uint64_t,uint32_t>* templateChoices=nullptr);
bool Fo3DialogueFocus();
bool Fo3BarterFocus();
void EndFo3Dialogue(const char* reason);
void Q230UpdateActor(Q230ActorVisual&);
void Q230PrepareRagdolls();
void Q230CaptureRagdolls();
void Q230ActorHitReaction(uint32_t target,uint8_t region,float healthFractionLost);
void Q230CacheDialogueAnimations(Q230ActorVisual&,const fo3pipdata::Definitions*);
void Q230CacheCombat(Q230ActorVisual&,const fo3player::Catalog*,const std::unordered_map<uint64_t,uint32_t>*);
bool Q230LiveBounds(Q230ActorVisual& actor,std::array<float,3>& lo,std::array<float,3>& hi);
bool Q230UploadActorPart(Q230ActorVisual& actor, CpuObject& part,
    float centerX, float centerY, float floorZ);

bool gQ210PlayerBodyAttempted = false;
bool gQ210PlayerBodyReady = false;
uint64_t gQ210PlayerBodyFrames = 0u;
float gQ210PlayerRoot[16]{
    1,0,0,0,
    0,1,0,0,
    0,0,1,0,
    0,0,0,1
};
fo3anim::Matrix gPipBind=fo3anim::Identity(),gPipWorld=fo3anim::Identity();
fo3pip::Surface gPipSurface;
fo3pip::Activation gPipActivation;
fo3pip::Menu gPipMenu;
struct WristDial {Vec3 pivot{},axis{}; float angle=0;};
std::array<WristDial,3> gWristDials{};
float gConcussionShade=0;
fo3pip::Input gPipInput;
bool gPipAnchorReady=false,gPipSolved=false;
bool gPipEquipmentChanged=false;
uint64_t gPipAppearanceRevision=UINT64_MAX;
std::string gPipAppearanceModel;
bool gPipAppearanceFemale=false,gPipAppearanceWorn=true;uint32_t gPipAppearanceRace=0;
Vec3 gPipShoulder{},gPipHand{};
double gPipUpdateUs=0,gPipScreenDrawUs=0;
uint64_t gPipScreenQueries=0;
GLint gPipGain=-1;
fo3vr::PipboyTracking gVrPipTracking;
uint64_t gPipRadioRefresh=0;
void RefreshFo3PipboyRadio(){++gPipRadioRefresh;gPipMenu.dirty=true;}
void ResetFo3Pipboy(){gPipMenu.CancelPrompt();gPipMenu.travelPrompt=false;gVrPipTracking.Reset();gPipActivation.Reset();gPipSolved=false;gPipMenu.dirty=true;}
bool Fo3PipboyFocus(){return gPipActivation.Focus()&&!Fo3PlayerDead();}
float gQ210Head[4]{0.0f, 0.0f, 0.0f, 0.0f};
float gQ210LeftHand[3]{0.0f, 0.0f, 0.0f};
float gQ210RightHand[3]{0.0f, 0.0f, 0.0f};
float gQ218LeftHandQuat[4]{0.0f, 0.0f, 0.0f, 1.0f};
float gQ218RightHandQuat[4]{0.0f, 0.0f, 0.0f, 1.0f};
bool gQ210LeftHandValid = false;
bool gQ210RightHandValid = false;

// Q21.17 controller-driven finger pose. These are VR input/calibration values;
// the actual finger grouping and curl axes are derived from Fallout's authored
// hand skeleton at runtime.
float gQ217FingerTrigger[2]{0.0f, 0.0f};
float gQ217FingerGrip[2]{0.0f, 0.0f};
bool gQ217TriggerTouched[2]{false, false};
bool gQ217ThumbTouched[2]{false, false};

// One authored skeleton and one mutable VR pose history. No session arm growth.
fo3anim::Skeleton gVrSkeleton;
fo3vr::Tracking gVrHeadTracking,gVrLeftGripTracking,gVrLeftAimTracking;
fo3vr::Delta gVrNeckPose;fo3vr::ArmPose gVrSolvedArms[2];
Vec3 gVrEyeAnchor{},gVrNeckAnchor{};bool gVrEyeAnchorValid=false;
fo3vr::ArmRig gVrArms[2];
fo3vr::ArmState gVrArmState[2];
fo3vr::TorsoState gVrTorso;
float gVrPoseDt = 1.0f / 72.0f;
bool gQ213TorsoYawReady = false;
float gQ213TorsoYaw = 0.0f;

uint64_t gQ211TrackingSerial = 0u;
uint64_t gQ211RigRevision = 0u;
uint64_t gQ211LastSkinnedSerial = ~0ull;

struct Q211PlayerRigPart {
    size_t gpuIndex = 0u;
    std::string sourceModelPath;
    std::vector<float> bindExpanded;
    QActorSkin skin;
    std::vector<int> roles;
    std::array<std::array<std::vector<size_t>,3>,2> legSlots;
    std::vector<std::string> boneNames;

    std::vector<uint16_t> expandedBoneIndices; // 4 per expanded vertex
    std::vector<float> expandedBoneWeights;     // 4 per expanded vertex
    std::vector<Fo3NifSkinBone> bones;
    int leftHand = -1;
    int rightHand = -1;
};

std::vector<Q211PlayerRigPart> gQ211PlayerRigParts;

std::unordered_map<std::string, CachedGpuTexture> gTextureCache;
std::unordered_map<std::string, CachedGpuTexture> gCubeTextureCacheQ2050;
std::unordered_map<std::string, Fo3RgbaTexture> gQ234GeneratedTextures;

struct Q2017SharedGeometryEntry {
    GLuint vao = 0u;
    GLuint vbo = 0u;
    GLuint q236IndexBuffer = 0u;
    bool q236Indexed = false;
    GLsizei q236UniqueVertices = 0;
    GLsizei vertexCount = 0;
    std::string modelPath;
    uint32_t shapeIndex = 0u;
    float ownerPlacementMatrix[16]{
        1,0,0,0,
        0,1,0,0,
        0,0,1,0,
        0,0,0,1
    };
    size_t refs = 0u;
};
std::unordered_map<uint64_t, Q2017SharedGeometryEntry> gQ2017SharedGeometry;
uint64_t gQ2017SharedHits = 0u;
uint64_t gQ2017SharedMisses = 0u;
uint64_t gQ2017SharedAvoidedBytes = 0u;

uint64_t Q2017SharedMeshKey(const GpuObject& gpu) {
    uint64_t hash =
        static_cast<uint64_t>(std::hash<std::string>{}(gpu.modelPath));
    auto mix = [&](uint64_t value) {
        hash ^= value + 0x9e3779b97f4a7c15ULL +
                (hash << 6u) + (hash >> 2u);
    };
    mix(gpu.q2016ShapeIndex);
    if(gpu.mergedExtraShapes)mix(gpu.mergedExtraShapes);
    mix(static_cast<uint64_t>(gpu.vertexCount));
    mix(static_cast<uint64_t>(gpu.q236Indexed));
    mix(static_cast<uint64_t>(gpu.q236UniqueVertices));
    return hash == 0u ? 1u : hash;
}

#ifdef FQ_ENABLE_VULKAN
bool DistantActorsEnabled() {
#ifdef __ANDROID__
    static const bool enabled=[] {
        char value[PROP_VALUE_MAX]{};
        __system_property_get("debug.falloutquest.distant_actor",value);
        return std::strcmp(value,"0")!=0;
    }();
    return enabled;
#else
    return true;
#endif
}
#endif

bool StaticDecalBatchesEnabled() {
#if defined(FQ_ENABLE_VULKAN) && defined(__ANDROID__)
    static const bool enabled=[] {
        char value[PROP_VALUE_MAX]{};
        __system_property_get("debug.falloutquest.decal_batch",value);
        return std::strcmp(value,"0")!=0;
    }();
    return enabled;
#else
    return false;
#endif
}

bool Q2017CanShareGeometry(const GpuObject& gpu,bool exteriorPlacement) {
    const bool authoredStatic =
        gpu.baseRecordType == "STAT" ||
        gpu.baseRecordType == "SCOL" ||
        gpu.baseRecordType == "TREE";
    // Geometry is immutable independently of the previous committed scene.
    // Initial exterior/child-world uploads precede the streaming-context commit.
    // Draw batching still requires the active exterior context below.
    return authoredStatic &&
           !gpu.q1990NativeLod &&
           !gpu.alphaBlend &&
           (!gpu.decalQ1170 || (exteriorPlacement && StaticDecalBatchesEnabled() &&
                (gpu.baseRecordType=="STAT" || gpu.baseRecordType=="SCOL") &&
                gpu.zBufferTestQ1200 && gpu.zBufferWriteQ1200 && !gpu.skinMode)) &&
           !gpu.externalEmittanceFlagQ1380 &&
           gpu.vertexCount > 0 &&
           !gpu.modelPath.empty();
}

bool Q2017TryReuseSharedGeometry(GpuObject& gpu) {
    if (!gpu.q2017SharedCandidate || gpu.q2017SharedMeshKey == 0u)
        return false;
    const auto found = gQ2017SharedGeometry.find(gpu.q2017SharedMeshKey);
    if (found == gQ2017SharedGeometry.end()) return false;
    Q2017SharedGeometryEntry& shared = found->second;
    if (shared.modelPath != gpu.modelPath ||
        shared.shapeIndex != gpu.q2016ShapeIndex ||
        shared.vertexCount != gpu.vertexCount ||
        shared.q236Indexed != gpu.q236Indexed ||
        shared.q236UniqueVertices != gpu.q236UniqueVertices ||
        (gpu.q236Indexed && !shared.q236IndexBuffer) ||
        shared.vao == 0u || shared.vbo == 0u) {
        return false;
    }

    float relative[16]{};
    if (!Q2016RelativeMatrix(
            shared.ownerPlacementMatrix,
            gpu.q2016PlacementMatrix,
            relative)) {
        return false;
    }
    std::copy(relative, relative + 16, gpu.q2017RelativeMatrix);
    gpu.geometryScale=std::sqrt(relative[0]*relative[0]+relative[1]*relative[1]+relative[2]*relative[2]);
    gpu.vao = shared.vao;
    gpu.vbo = shared.vbo;
    gpu.q236IndexBuffer=shared.q236IndexBuffer;
    gpu.q2017SharedGeometry = true;
    // The owner's simplifier can select different triangles at another scale.
    gpu.occluders.reset();
    ++shared.refs;
    ++gQ2017SharedHits;
    gQ2017SharedAvoidedBytes +=
        static_cast<uint64_t>(gpu.q236UniqueVertices)*18u*sizeof(float)+
        (gpu.q236Indexed?static_cast<uint64_t>(gpu.vertexCount)*sizeof(uint32_t):0u);
    return true;
}

void Q2017PublishSharedGeometry(GpuObject& gpu) {
    if (!gpu.q2017SharedCandidate ||
        gpu.q2017SharedGeometry ||
        gpu.q2017SharedMeshKey == 0u ||
        gpu.vao == 0u || gpu.vbo == 0u ||
        gpu.vertexCount <= 0) {
        return;
    }

    const auto existing =
        gQ2017SharedGeometry.find(gpu.q2017SharedMeshKey);
    if (existing != gQ2017SharedGeometry.end()) {
        Q2017SharedGeometryEntry& shared = existing->second;
        if (shared.modelPath == gpu.modelPath &&
            shared.shapeIndex == gpu.q2016ShapeIndex &&
            shared.vertexCount == gpu.vertexCount &&
            shared.q236Indexed == gpu.q236Indexed &&
            shared.q236UniqueVertices == gpu.q236UniqueVertices) {
            float relative[16]{};
            if (Q2016RelativeMatrix(
                    shared.ownerPlacementMatrix,
                    gpu.q2016PlacementMatrix,
                    relative)) {
                glDeleteBuffers(1, &gpu.vbo);
                if(gpu.q236IndexBuffer)glDeleteBuffers(1,&gpu.q236IndexBuffer);
                glDeleteVertexArrays(1, &gpu.vao);
                gpu.vbo = shared.vbo;
                gpu.q236IndexBuffer=shared.q236IndexBuffer;
                gpu.geometryScale=std::sqrt(relative[0]*relative[0]+relative[1]*relative[1]+relative[2]*relative[2]);
                gpu.vao = shared.vao;
                std::copy(relative, relative + 16,
                          gpu.q2017RelativeMatrix);
                gpu.q2017SharedGeometry = true;
                gpu.occluders.reset();
                ++shared.refs;
                ++gQ2017SharedHits;
                return;
            }
        }
        return;
    }

    Q2017SharedGeometryEntry shared;
    shared.vao = gpu.vao;
    shared.vbo = gpu.vbo;
    shared.q236IndexBuffer=gpu.q236IndexBuffer;
    shared.q236Indexed=gpu.q236Indexed;
    shared.q236UniqueVertices=gpu.q236UniqueVertices;
    shared.vertexCount = gpu.vertexCount;
    shared.modelPath = gpu.modelPath;
    shared.shapeIndex = gpu.q2016ShapeIndex;
    std::copy(gpu.q2016PlacementMatrix,
              gpu.q2016PlacementMatrix + 16,
              shared.ownerPlacementMatrix);
    shared.refs = 1u;
    gQ2017SharedGeometry.emplace(gpu.q2017SharedMeshKey, std::move(shared));
    gpu.q2017SharedGeometry = true;
    std::fill(gpu.q2017RelativeMatrix,
              gpu.q2017RelativeMatrix + 16, 0.0f);
    gpu.q2017RelativeMatrix[0] = gpu.q2017RelativeMatrix[5] =
        gpu.q2017RelativeMatrix[10] = gpu.q2017RelativeMatrix[15] = 1.0f;
    ++gQ2017SharedMisses;
}

bool Q2017ReleaseSharedGeometry(GpuObject& gpu) {
    if (!gpu.q2017SharedGeometry || gpu.q2017SharedMeshKey == 0u)
        return false;
    const auto found = gQ2017SharedGeometry.find(gpu.q2017SharedMeshKey);
    if (found != gQ2017SharedGeometry.end()) {
        Q2017SharedGeometryEntry& shared = found->second;
        if (shared.refs > 0u) --shared.refs;
        if (shared.refs == 0u) {
            if (shared.vbo) glDeleteBuffers(1, &shared.vbo);
            if (shared.q236IndexBuffer) glDeleteBuffers(1,&shared.q236IndexBuffer);
            if (shared.vao) glDeleteVertexArrays(1, &shared.vao);
            gQ2017SharedGeometry.erase(found);
        }
    }
    gpu.vbo = 0u;
    gpu.vao = 0u;
    gpu.q236IndexBuffer=0u;
    gpu.q2017SharedGeometry = false;
    gpu.q2017SharedCandidate = false;
    gpu.q2017SharedMeshKey = 0u;
    return true;
}

void Q2017ForceClearSharedGeometry() {
    for (auto& entry : gQ2017SharedGeometry) {
        if (entry.second.vbo) glDeleteBuffers(1, &entry.second.vbo);
        if (entry.second.q236IndexBuffer)glDeleteBuffers(1,&entry.second.q236IndexBuffer);
        if (entry.second.vao) glDeleteVertexArrays(1, &entry.second.vao);
    }
    gQ2017SharedGeometry.clear();
}

// Q19: decoded DDS data is prepared on the serialized asset worker and
// consumed later by the render thread. OpenGL handles remain render-thread only.
struct Q1900PreparedTextureQ19 {
    Fo3RgbaTexture texture;
    bool real = false;
};
std::mutex gQ1900TextureCpuMutexQ19;
std::mutex gQ2012TextureDecodeMutexQ19;
std::unordered_map<std::string, Q1900PreparedTextureQ19>
    gQ1900PreparedTexturesQ19;
std::unordered_set<std::string> gQ1900KnownGpuTextureKeysQ19;

bool gQ1960CaptureVboQ19 = false;
std::vector<float>* gQ1960CapturedVboVerticesQ19 = nullptr;
GLuint gDepthRenderbuffer = 0;
GLsizei gDepthWidth = 0;
GLsizei gDepthHeight = 0;
bool gSceneReady = false;

// Quest planar reflection: 512px midpoint camera shared by stereo eyes.
// Each water draw samples with the matrix that generated the cached image.
constexpr GLsizei Q2090_REFLECTION_SIZE = 512;
GLuint gWaterReflectionFboQ2090 = 0u;
GLuint gWaterReflectionColorQ2090 = 0u;
GLuint gWaterReflectionDepthQ2090 = 0u;
bool gWaterReflectionTargetReadyQ2090 = false;
bool gWaterReflectionHalfQ238 = true;
bool gWaterReflectionTargetLoggedQ2090 = false;
float gWaterSkyMvpQ2090[16]{};
bool gWaterSkyMvpReadyQ2090 = false;
uint64_t gWaterReflectionFramesQ2090 = 0u;

bool gLoggedFirstDraw = false;
uint32_t gCurrentCellFormId = 0x00002DBDu;
float gSceneCenterXQ1730 = 0.0f;
float gSceneCenterYQ1730 = 0.0f;
float gSceneFloorZQ1730 = 0.0f;
size_t gQ1380ExternalFlagShapes = 0u;
size_t gQ1380ExternalResolvedShapes = 0u;
size_t gQ1380ExternalFixedShapes = 0u;
size_t gQ1380ExternalRegionShapes = 0u;
// Scene generation owns the worldspace for mesh uploads; never hardcode Megaton.
uint32_t gQ2220UploadWorldspace = 0x00000A74u;

std::string TextureCacheKey(const std::string& path, const char* label) {
    if (path.empty()) return std::string("<fallback>:") + label;
    std::string key = path;
    for (char& ch : key) {
        if (ch == '/') ch = '\\';
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    while (!key.empty() && key.front() == '\\') key.erase(key.begin());
    if (key.rfind("data\\", 0) == 0) key = key.substr(5);
    if (key.rfind("textures\\", 0) == 0) key = key.substr(9);
    return std::string("textures\\") + key;
}

bool Q1900GpuTextureKnownQ19(const std::string& path) {
    if (path.empty()) return true;
    const std::string key = TextureCacheKey(path, "");
    std::lock_guard<std::mutex> lock(gQ1900TextureCpuMutexQ19);
    return gQ1900KnownGpuTextureKeysQ19.find(key) !=
               gQ1900KnownGpuTextureKeysQ19.end() ||
           gQ1900PreparedTexturesQ19.find(key) !=
               gQ1900PreparedTexturesQ19.end();
}

void Q1900PrepareTextureCpuQ19(const std::string& path) {
    if (path.empty()) return;
    const std::string key = TextureCacheKey(path, "");
    {
        std::lock_guard<std::mutex> lock(gQ1900TextureCpuMutexQ19);
        if (gQ1900KnownGpuTextureKeysQ19.find(key) !=
                gQ1900KnownGpuTextureKeysQ19.end() ||
            gQ1900PreparedTexturesQ19.find(key) !=
                gQ1900PreparedTexturesQ19.end()) {
            return;
        }
    }

    Fo3RgbaTexture decoded;
    bool real = false;
    {
        // Multiple detailed CELL workers may prepare textures concurrently in
        // Q20.12. Keep the lazy texture-BSA/index decoder single-entry while
        // still allowing NIF transforms to run in parallel.
        std::lock_guard<std::mutex> decodeLock(gQ2012TextureDecodeMutexQ19);
        real = LoadFalloutTextureRgba(path, decoded);
    }
    std::lock_guard<std::mutex> lock(gQ1900TextureCpuMutexQ19);
    if (gQ1900KnownGpuTextureKeysQ19.find(key) ==
            gQ1900KnownGpuTextureKeysQ19.end() &&
        gQ1900PreparedTexturesQ19.find(key) ==
            gQ1900PreparedTexturesQ19.end()) {
        Q1900PreparedTextureQ19 prepared;
        prepared.texture = std::move(decoded);
        prepared.real = real;
        gQ1900PreparedTexturesQ19.emplace(key, std::move(prepared));
    }
}

bool Q1900TakePreparedTextureQ19(const std::string& key,
                                 Fo3RgbaTexture& texture,
                                 bool& real) {
    std::lock_guard<std::mutex> lock(gQ1900TextureCpuMutexQ19);
    auto found = gQ1900PreparedTexturesQ19.find(key);
    if (found == gQ1900PreparedTexturesQ19.end()) return false;
    texture = std::move(found->second.texture);
    real = found->second.real;
    gQ1900PreparedTexturesQ19.erase(found);
    return true;
}

void Q1900MarkGpuTextureKnownQ19(const std::string& key) {
    if (key.empty() || key.rfind("<fallback>:", 0) == 0) return;
    std::lock_guard<std::mutex> lock(gQ1900TextureCpuMutexQ19);
    gQ1900KnownGpuTextureKeysQ19.insert(key);
}

GLuint CompileQ6HShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok != GL_TRUE) {
        char log[1024]{};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        Q6H_LOGE("Q6H shader compile failed: %s", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint CreateQ6HProgram() {
    static const char* vertexSource = R"(
        #version 300 es
        layout(location = 0) in vec3 aPosition;
        layout(location = 1) in vec3 aNormal;
        layout(location = 2) in vec3 aTangent;
        layout(location = 3) in vec3 aBitangent;
        layout(location = 4) in vec2 aUv;
        layout(location = 5) in vec4 aColor;
        layout(location = 6) in vec4 aInstance0Q2016;
        layout(location = 7) in vec4 aInstance1Q2016;
        layout(location = 8) in vec4 aInstance2Q2016;
        layout(location = 9) in vec4 aInstance3Q2016;
        layout(location = 10) in vec4 aBoneWeights;
        layout(location = 11) in vec4 aBoneIndices;
        uniform int uActorSkinMode;
        uniform highp sampler2D uActorPalette;
        mat4 actorBone(int index,int offset) {
            return mat4(texelFetch(uActorPalette,ivec2(offset,index),0),
                        texelFetch(uActorPalette,ivec2(offset+1,index),0),
                        texelFetch(uActorPalette,ivec2(offset+2,index),0),
                        texelFetch(uActorPalette,ivec2(offset+3,index),0));
        }
        vec3 actorDirection(mat3 matrix,vec3 bind) {
            vec3 result=matrix*bind;
            float magnitude=length(result);
            if(uActorSkinMode==1) return magnitude>1e-6 ? result/magnitude : bind;
            return magnitude>=1e-7 ? result/magnitude : vec3(0.0,0.0,-1.0);
        }
        uniform mat4 uMvp;
        uniform float uInstancingEnabledQ2016;
        uniform float uObjectTransformEnabledQ2017;
        uniform mat4 uObjectTransformQ2017;
        uniform highp float uFogNearVertexQ1532;
        uniform highp float uFogFarVertexQ1532;
        uniform highp float uFogPowerVertexQ1532;
        uniform highp vec3 uSunDirectionVertexQ1540;
        uniform highp vec3 uEyePositionVertexQ1630;
        out vec3 vNormal;
        out highp float vFogFactorQ1532;
        out highp vec3 vSp17LightEncodedQ1540;
        // Vulkan specialises this constant only for exact zero specular weight.
        const bool fqMatte = false;
        const int fqSceneryTier = 0;
        out highp vec3 vSp17HalfQ1630;
        out vec3 vTangent;
        out vec3 vBitangent;
        out vec2 vUv;
        out highp vec3 vPosition;
        out vec4 vColor;
        out vec4 vShadowCoord;
        uniform mat4 uLightMvp;
        void main() {
            mat4 q2016Instance = mat4(
                aInstance0Q2016, aInstance1Q2016,
                aInstance2Q2016, aInstance3Q2016);
            mat4 q2017Transform = mat4(1.0);
            if (uInstancingEnabledQ2016 > 0.5) {
                q2017Transform = q2016Instance;
            } else if (uObjectTransformEnabledQ2017 > 0.5) {
                q2017Transform = uObjectTransformQ2017;
            }
            vec3 actorPosition=aPosition, actorNormal=aNormal, actorTangent=aTangent, actorBitangent=aBitangent;
            if (uActorSkinMode != 0) {
                mat4 positionSkin=mat4(0.0), directionSkin=mat4(0.0);
                float total=0.0;
                for(int i=0;i<4;++i) {
                    float weight=aBoneWeights[i];
                    if(weight<=0.0) continue;
                    int bone=int(aBoneIndices[i]);
                    positionSkin+=actorBone(bone,0)*weight;
                    directionSkin+=actorBone(bone,4)*weight;
                    total+=weight;
                }
                if(uActorSkinMode==1) {
                    if(total<0.999) {
                        positionSkin+=mat4(1.0)*max(0.0,1.0-total);
                        directionSkin+=mat4(1.0)*max(0.0,1.0-total);
                    }
                } else {
                    if(total>1e-8) { positionSkin/=total;directionSkin/=total; }
                    else { positionSkin=mat4(1.0);directionSkin=mat4(1.0); }
                }
                // Preserve CPU xyz semantics even for authored overweight vertices.
                actorPosition=(positionSkin*vec4(aPosition,1.0)).xyz;
                actorNormal=actorDirection(mat3(directionSkin),aNormal);
                actorTangent=actorDirection(mat3(directionSkin),aTangent);
                actorBitangent=actorDirection(mat3(directionSkin),aBitangent);
            }
            vec4 q2016WorldPosition =
                q2017Transform * vec4(actorPosition, 1.0);
            mat3 q2016Basis = mat3(q2017Transform);
            vec3 q2016Normal = normalize(q2016Basis * actorNormal);
            vNormal = q2016Normal;
            vUv = aUv;
            if (fqSceneryTier == 2) {
                vTangent = vBitangent = vSp17LightEncodedQ1540 = vSp17HalfQ1630 = vec3(0.0);
            } else {
                vec3 q2016Tangent = normalize(q2016Basis * actorTangent);
                vec3 q2016Bitangent = normalize(q2016Basis * actorBitangent);
                vTangent = q2016Tangent;
                vBitangent = q2016Bitangent;
                // SLS1011.vso: LightData is dotted with the authored T/B/N rows in
                // the vertex stage, then encoded for interpolation to the pixel stage.
                vec3 q1540LightData = normalize(uSunDirectionVertexQ1540);
                vec3 q1540LightTangent = vec3(
                    dot(q2016Tangent, q1540LightData),
                    dot(q2016Bitangent, q1540LightData),
                    dot(q2016Normal, q1540LightData));
                // PC SLS vertex shader: dp3 T/B/N then rsq-normalize before oT1.
                float q1610LightLen2 = dot(q1540LightTangent, q1540LightTangent);
                vSp17LightEncodedQ1540 = q1540LightTangent *
                    inversesqrt(max(q1610LightLen2, 1.0e-12));

                // PC SLS: normalize(EyePosition - vertex), add LightData, normalize,
                // project the half vector into T/B/N, then normalize before oT3.
                if (fqMatte) {
                    vSp17HalfQ1630 = vec3(0.0);
                } else {
                    vec3 q1630ViewWorld =
                        normalize(uEyePositionVertexQ1630 - q2016WorldPosition.xyz);
                    vec3 q1630HalfWorld = normalize(q1630ViewWorld + q1540LightData);
                    vec3 q1630HalfTangent = vec3(
                        dot(q2016Tangent, q1630HalfWorld),
                        dot(q2016Bitangent, q1630HalfWorld),
                        dot(q2016Normal, q1630HalfWorld));
                    float q1630HalfLen2 = dot(q1630HalfTangent, q1630HalfTangent);
                    vSp17HalfQ1630 = q1630HalfTangent *
                        inversesqrt(max(q1630HalfLen2, 1.0e-12));
                }
            }
            vPosition = q2016WorldPosition.xyz;
            vColor = aColor;
            vShadowCoord = uLightMvp * q2016WorldPosition;
            vec4 q1532Clip = uMvp * q2016WorldPosition;
            gl_Position = q1532Clip;
            float q1532FogDistance = length(q1532Clip.xyz);
            float q1532FogT = 1.0 - clamp(
                (uFogFarVertexQ1532 - q1532FogDistance) /
                (uFogFarVertexQ1532 - uFogNearVertexQ1532), 0.0, 1.0);
            vFogFactorQ1532 = pow(q1532FogT, uFogPowerVertexQ1532);
        }
    )";

    static const char* fragmentSource = R"(
        #version 300 es
        precision mediump float;
        in vec3 vNormal;
        in vec3 vTangent;
        in vec3 vBitangent;
        in vec2 vUv;
        in highp vec3 vPosition;
        in highp float vFogFactorQ1532;
        in highp vec3 vSp17LightEncodedQ1540;
        // Vulkan specialises this constant only for exact zero specular weight.
        const bool fqMatte = false;
        const int fqSceneryTier = 0;
        in highp vec3 vSp17HalfQ1630;
        in vec4 vColor;
        in vec4 vShadowCoord;
        uniform sampler2D uDiffuse;
        uniform sampler2D uNormalGloss;
        uniform sampler2D uGlow;
        uniform float uFastMaterial;
        uniform float uGlossiness;
        uniform float uNormalStrength;
        uniform float uMaterialAlpha;
        uniform float uAlphaTest;
        uniform float uAlphaThreshold;
        uniform float uNoLighting;
        uniform float uPipScreenGain;
// Pip-Boy CRT. Original INI radius 3.5 px, blur 0.25 and gain 1.30.
vec3 pipDisplay(sampler2D screenMap, vec2 uv, vec3 colour, float phase) {
    vec2 d = vec2(3.5 / 1024.0, 3.5 / 768.0);
    vec3 halo = textureLod(screenMap, uv + vec2(d.x,0.0), 0.0).rgb
              + textureLod(screenMap, uv - vec2(d.x,0.0), 0.0).rgb
              + textureLod(screenMap, uv + vec2(0.0,d.y), 0.0).rgb
              + textureLod(screenMap, uv - vec2(0.0,d.y), 0.0).rgb;
    vec2 edge = 2.0*uv - 1.0;
    float vignette = 1.0 - 0.13*smoothstep(0.35,1.95,dot(edge,edge));
    float sweep = 1.0-smoothstep(0.0,0.13,abs(uv.y-1.15+1.30*phase));
    float gain = 1.30 + 0.012*sin(phase*106.81415) + 0.095*sweep;
    return vignette * (gain*colour + 0.0625*halo);
}
        uniform float uNoLightingFalloff;
        uniform vec4 uNoLightingFalloffParams;
        uniform float uUseVertexColor;
        uniform float uUseVertexAlpha;
        uniform float uSpecularEnabled;
        uniform vec3 uSpecularColor;
        uniform samplerCube uEnvironmentCubeQ2050;
        uniform sampler2D uEnvironmentMaskQ2050;
        uniform float uEnvironmentPassQ2050;
        uniform float uEnvironmentScaleQ2050;
        uniform float uEnvironmentCustomMaskQ2050;
        uniform vec3 uEmissiveColor;
        uniform float uEmissiveMult;
        uniform float uGlowEnabled;
        uniform float uExternalEmittanceEnabledQ1380;
        uniform vec3 uExternalEmittanceColorQ1380;
        uniform sampler2D uShadowMap;
        uniform vec2 uShadowTexelSize;
        uniform float uShadowsEnabled;
        uniform vec3 uAmbientColor;
        uniform vec3 uSunlightColor;
        uniform vec3 uSunDirection;
        uniform vec3 uEyePosition;
        uniform vec3 uFogColor;
        uniform float uFogNear;
        uniform float uFogFar;
        uniform float uFogPower;
        uniform float uNativeLodClipEnabledQ1810;
        uniform int uNativeLodClipCellCountQ1900;
        uniform vec4 uNativeLodClipCellsQ1900[25];
        uniform float uLodFadeModeQ2021;
        uniform float uTerrainLodModeQ2024;
        uniform vec2 uLodFadePlayerQ2021;
        uniform vec2 uLodFadeRangeQ2021;
        uniform float uWaterReflectionClipEnabledQ2090;
        uniform float uWaterReflectionPlaneYQ2090;
        uniform int uInteriorMode;
        uniform int uLocalLightCount;
        uniform vec4 uLocalLightPosRadius[8];
        uniform vec4 uLocalLightColorFalloff[8];
        out vec4 fragColor;
        float Q1050ShadowVisibility(vec4 shadowCoord, vec3 N, vec3 L) {
            if (uShadowsEnabled < 0.5 || shadowCoord.w <= 0.0) return 1.0;
            vec3 projected = shadowCoord.xyz / shadowCoord.w;
            projected = projected * 0.5 + 0.5;
            if (projected.x <= 0.0 || projected.x >= 1.0 ||
                projected.y <= 0.0 || projected.y >= 1.0 ||
                projected.z <= 0.0 || projected.z >= 1.0) return 1.0;
            float ndotl = max(dot(N, L), 0.0);
            float bias = max(0.00015, 0.00065 * (1.0 - ndotl));
            vec2 halfTexel = uShadowTexelSize * 0.5;
            float visible = 0.0;
            visible += projected.z - bias <= texture(uShadowMap, projected.xy + vec2(-halfTexel.x, -halfTexel.y)).r ? 1.0 : 0.0;
            visible += projected.z - bias <= texture(uShadowMap, projected.xy + vec2( halfTexel.x, -halfTexel.y)).r ? 1.0 : 0.0;
            visible += projected.z - bias <= texture(uShadowMap, projected.xy + vec2(-halfTexel.x,  halfTexel.y)).r ? 1.0 : 0.0;
            visible += projected.z - bias <= texture(uShadowMap, projected.xy + vec2( halfTexel.x,  halfTexel.y)).r ? 1.0 : 0.0;
            return visible * 0.25;
        }
        uniform highp vec4 uWeaponHeadClearance;
        uniform vec4 uScriptDiffuseRowU;
        uniform vec4 uScriptDiffuseRowV;
        uniform float uDistantBlend;
        void main() {
            if (uWaterReflectionClipEnabledQ2090 > 0.5 &&
                vPosition.y < uWaterReflectionPlaneYQ2090) {
                discard;
            }
            if (uWeaponHeadClearance.w > 0.0) {
                highp vec3 fromHead = vPosition - uWeaponHeadClearance.xyz;
                if (dot(fromHead, fromHead) < uWeaponHeadClearance.w * uWeaponHeadClearance.w) discard;
            }
            // Q19: clip authored Level4 only where the corresponding detailed
            // exterior CELL is actually resident. A slow/missing CELL therefore
            // keeps its LOD instead of turning into a hole at the boundary.
            if (uNativeLodClipEnabledQ1810 > 0.5) {
                for (int q1900I = 0; q1900I < 25; ++q1900I) {
                    if (q1900I >= uNativeLodClipCellCountQ1900) break;
                    vec4 q1900Bounds = uNativeLodClipCellsQ1900[q1900I];
                    if (vPosition.x >= q1900Bounds.x &&
                        vPosition.x <= q1900Bounds.y &&
                        vPosition.z >= q1900Bounds.z &&
                        vPosition.z <= q1900Bounds.w) {
                        discard;
                    }
                }
            }
            float q2021FadeAlpha = 1.0;
            if (uLodFadeModeQ2021 > 0.5) {
                float q2021Distance =
                    length(vPosition.xz - uLodFadePlayerQ2021);
                float q2021Span = max(
                    uLodFadeRangeQ2021.y -
                    uLodFadeRangeQ2021.x, 0.001);
                float q2021T = clamp(
                    (q2021Distance - uLodFadeRangeQ2021.x) /
                    q2021Span, 0.0, 1.0);
                float q2021DetailWeight =
                    1.0 - smoothstep(0.0, 1.0, q2021T);
                q2021FadeAlpha =
                    uLodFadeModeQ2021 < 1.5
                        ? q2021DetailWeight
                        : (1.0 - q2021DetailWeight);
            }

            vec3 uv = vec3(vUv,1.0);
            vec4 diffuseTexel = texture(uDiffuse,vUv+vec2(dot(uv,uScriptDiffuseRowU.xyz),dot(uv,uScriptDiffuseRowV.xyz)));
            vec3 baseColor = diffuseTexel.rgb * mix(vec3(1.0), vColor.rgb, uUseVertexColor);
            float alpha = diffuseTexel.a * uMaterialAlpha * mix(1.0, vColor.a, uUseVertexAlpha);
            if (uNoLightingFalloff > 0.5) {
                vec3 viewDirectionQ1160 = normalize(vPosition - uEyePosition);
                float viewAngleQ1160 = abs(dot(normalize(vNormal), viewDirectionQ1160));
                float falloffSpanQ1190 = uNoLightingFalloffParams.y - uNoLightingFalloffParams.x;
                float falloffTQ1160 = abs(falloffSpanQ1190) > 0.00001
                    ? clamp((viewAngleQ1160 - uNoLightingFalloffParams.x) / falloffSpanQ1190, 0.0, 1.0)
                    : 0.0;
                float startOpacityQ1160 = clamp(uNoLightingFalloffParams.z, 0.0, 1.0);
                float stopOpacityQ1160 = clamp(uNoLightingFalloffParams.w, 0.0, 1.0);
                alpha *= mix(startOpacityQ1160, stopOpacityQ1160, falloffTQ1160);
            }
            if (uAlphaTest > 0.5 && alpha < uAlphaThreshold) discard;
            alpha *= q2021FadeAlpha;
            if (uPipScreenGain >= 2.0) {
                fragColor = vec4(pipDisplay(uDiffuse,vUv,diffuseTexel.rgb,uPipScreenGain-2.0),alpha);
                return;
            }

            // Developer A/B only: preserve alpha test, LOD fade/clip and all
            // geometry/visibility while bypassing normal/specular/local lights.
            if (uFastMaterial > 0.5) {
                fragColor = vec4(uFastMaterial > 1.5 ? mix(baseColor, uFogColor, vFogFactorQ1532) : baseColor, alpha);
                return;
            }
            // Only static, exterior, lit draws beyond all local lights qualify.
            // Keep the shared alpha/clip, emission and fog paths on both sides.
            vec3 lit;
            vec3 farDiffuse = vec3(0.0);
            if (fqSceneryTier != 0) {
                float diffuse = clamp(dot(vNormal, normalize(uSunDirection)), 0.0, 1.0);
                farDiffuse = baseColor * max(uAmbientColor + uSunlightColor * diffuse, vec3(0.0));
            }
            if (fqSceneryTier == 2) {
                lit = farDiffuse;
            } else {
                vec4 normalGloss = texture(uNormalGloss, vUv);
                vec3 tangentNormal = normalGloss.rgb * 2.0 - 1.0;
                tangentNormal.xy *= uNormalStrength;
                tangentNormal = normalize(tangentNormal);
                // Q11.3: no tangent-space Y inversion; UVs are no longer double-flipped.

                vec3 N = normalize(vNormal);
                vec3 T = normalize(vTangent - N * dot(N, vTangent));
                vec3 B = normalize(vBitangent - N * dot(N, vBitangent));
                vec3 mappedNormal = normalize(mat3(T, B, N) * tangentNormal);

                // Q20.5 SP17 environment pass. The supplied Megaton NIFs bind
                // slot 4 as EnvironmentCubeMap and slot 5 as CustomEnvMask.
                // PC SLS2057 computes 2*dot(N,V)*N - V, samples the cube, then
                // multiplies by the custom mask, Toggles.z (NIF env scale),
                // optional vertex colour, and vertex fog visibility.
                if (uEnvironmentPassQ2050 > 0.5) {
                    // SP17 SLS2050.vso scales the authored tangent and bitangent
                    // by exactly 0.1 before ObjToCubeSpace, while leaving the normal
                    // at full strength. Reconstruct the same reflection normal here:
                    // normal-map X/Y perturbation is therefore one tenth of Z.
                    vec3 q2050ReflectionNormal = normalize(
                        T * (tangentNormal.x * 0.1) +
                        B * (tangentNormal.y * 0.1) +
                        N * tangentNormal.z);
                    vec3 q2050SurfaceToEye = normalize(uEyePosition - vPosition);
                    vec3 q2050ReflectionScene =
                        reflect(-q2050SurfaceToEye, q2050ReflectionNormal);

                    // Gamebryo -> OpenXR is (x,z,-y); invert that bridge for the
                    // authored Fallout cubemap coordinate domain.
                    vec3 q2050ReflectionGame = vec3(
                        q2050ReflectionScene.x,
                        -q2050ReflectionScene.z,
                        q2050ReflectionScene.y);

                    vec3 q2050Cube =
                        texture(uEnvironmentCubeQ2050, q2050ReflectionGame).rgb;
                    float q2050Mask = uEnvironmentCustomMaskQ2050 > 0.5
                        ? texture(uEnvironmentMaskQ2050, vUv).r
                        : normalGloss.a;
                    q2050Mask *= uEnvironmentScaleQ2050;

                    vec3 q2050Env = q2050Cube * q2050Mask;
                    q2050Env *= mix(vec3(1.0), vColor.rgb, uUseVertexColor);
                    q2050Env *= q2021FadeAlpha;
                    float q2050FogVisibility = 1.0 - vFogFactorQ1532;
                    q2050Env *= q2050FogVisibility;

                    // PC c1.w is an additional per-object environment fade. Its
                    // source has not yet been recovered, so Q20.5 leaves that
                    // scalar neutral rather than inventing a distance formula.
                    fragColor = vec4(max(q2050Env, vec3(0.0)), 1.0);
                    return;
                }

                vec3 lightDirection = normalize(uSunDirection);
                float q1540QuestLambert = max(dot(mappedNormal, lightDirection), 0.0);

                vec3 q1540Sp17Normal = normalize(normalGloss.rgb * 2.0 - 1.0);
                vec3 q1540Sp17Light = vSp17LightEncodedQ1540;
                // PC SLS pixel shader: dp3 + saturate. The interpolated light is
                // intentionally not renormalized in the pixel stage.
                float q1540Sp17Lambert =
                    clamp(dot(q1540Sp17Normal, q1540Sp17Light), 0.0, 1.0);

                // Q15.6: Q15.4 tangent A/B retired; LEFT X is render-stage only.
                // Q15.11: PC SP17 diffuse is NormalMap dot tangent-space LightData.
                float lambert = uInteriorMode != 0 ? q1540QuestLambert : q1540Sp17Lambert;
                // Q15.13: instruction-for-instruction SP17 specular structure from
                // the captured Megaton shader. No synthetic 0.32 attenuation and no
                // material RGB multiplier exist in this PC permutation.
                float q1630Exponent = clamp(uGlossiness, 0.0, 128.0);
                vec3 q1630SpecularRgb = vec3(0.0);
                if (!fqMatte) {
                    vec3 q1630Sp17Half = normalize(vSp17HalfQ1630);
                    float q1630RawNdotL = dot(q1540Sp17Normal, q1540Sp17Light);
                    float q1630NdotH = clamp(dot(q1540Sp17Normal, q1630Sp17Half), 0.0, 1.0);
                    float q1630SpecBase = normalGloss.a * pow(q1630NdotH, q1630Exponent);
                    float q1630SpecLow = q1630SpecBase * clamp(q1630RawNdotL + 0.5, 0.0, 1.0);
                    float q1630Spec = q1630RawNdotL <= 0.2 ? q1630SpecLow : q1630SpecBase;
                    q1630SpecularRgb = clamp(uSunlightColor * q1630Spec, 0.0, 1.0)
                                          * uSpecularEnabled
                                          * (1.0 - uTerrainLodModeQ2024);
                }
                float q1050SunVisibility = Q1050ShadowVisibility(vShadowCoord, mappedNormal, lightDirection);
                vec3 q1630Sp17Lighting = max(
                    uAmbientColor + uSunlightColor * lambert, vec3(0.0));

                // Original SLS2003/2006: landscape-LOD normals are in game
                // world axes, not this mesh's tangent frame. Decode without a
                // second normalization; clamp the combined ambient + signed sun
                // contribution, rather than clamping Lambert before ambient.
                if (uTerrainLodModeQ2024 > 0.5) {
                    vec3 lodNormal = normalGloss.rgb * 2.0 - 1.0;
                    vec3 lodLight = vec3(lightDirection.x, -lightDirection.z, lightDirection.y);
                    q1630Sp17Lighting = max(uAmbientColor + uSunlightColor * dot(lodNormal,lodLight), vec3(0.0));
                }

                if (!fqMatte && uInteriorMode != 0) {
                    vec3 H = normalize(lightDirection + normalize(uEyePosition-vPosition));
                    float ndl = dot(mappedNormal,lightDirection);
                    float sp = normalGloss.a * pow(max(dot(mappedNormal,H),0.0),q1630Exponent);
                    if (ndl <= 0.2) sp *= clamp(ndl+0.5,0.0,1.0);
                    q1630SpecularRgb = clamp(uSunlightColor*sp,0.0,1.0)*uSpecularEnabled;
                }
                vec3 q1470WorldDiffuse = baseColor * q1630Sp17Lighting;
                if(uPipScreenGain<0.0) {
                    bvec3 low=lessThanEqual(baseColor,vec3(0.04045));
                    baseColor=mix(pow((baseColor+vec3(0.055))/1.055,vec3(2.4)),baseColor/12.92,low);
                } else baseColor *= uPipScreenGain;
                lit = uNoLighting > 0.5
                    ? baseColor
                    : q1470WorldDiffuse + q1630SpecularRgb;
                for (int i = 0; i < 8; ++i) {
                    if (uNoLighting > 0.5 ||
                        uTerrainLodModeQ2024 > 0.5 ||
                        i >= uLocalLightCount) break;
                    vec3 toLight = uLocalLightPosRadius[i].xyz - vPosition;
                    float distanceToLight = length(toLight);
                    float radius = max(uLocalLightPosRadius[i].w, 0.001);
                    if (distanceToLight >= radius) continue;
                    vec3 L = toLight / max(distanceToLight, 0.001);
                    float localLambert = max(dot(mappedNormal, L), 0.0);
                    float edge = clamp(1.0 - distanceToLight / radius, 0.0, 1.0);
                    // FO3 SP17 SLS2034/2096: subtract saturated squared normalized distance.
                    float attenuation = uInteriorMode != 0
                        ? clamp(1.0 - dot(toLight,toLight)/(radius*radius),0.0,1.0)
                        : pow(edge, max(uLocalLightColorFalloff[i].w, 0.25));
                    vec3 localColor = uLocalLightColorFalloff[i].rgb;
                    lit += baseColor * localColor * localLambert * attenuation;
                    if (!fqMatte && uInteriorMode != 0) {
                        vec3 H = normalize(L + normalize(uEyePosition-vPosition));
                        float ndl = dot(mappedNormal,L);
                        float sp = normalGloss.a * pow(max(dot(mappedNormal,H),0.0),q1630Exponent);
                        if (ndl <= 0.2) sp *= clamp(ndl+0.5,0.0,1.0);
                        lit += localColor * sp * attenuation * uSpecularEnabled;
                    }
                }
                if (fqSceneryTier == 1) lit = mix(lit, farDiffuse, uDistantBlend);
            }
            if (uExternalEmittanceEnabledQ1380 > 0.5) {
                vec3 externalMaskQ1380 = uGlowEnabled > 0.5
                    ? texture(uGlow, vUv).rgb
                    : baseColor;
                if (uNoLighting > 0.5) {
                    // NoLighting FX/statics are already self-lit. External
                    // emittance is their authored surface colour, not another
                    // additive light layered on top of the texture.
                    lit = externalMaskQ1380 * uExternalEmittanceColorQ1380;
                } else {
                    // PP-lit geometry keeps ambient/sun/local lighting while its
                    // emitted component comes from the reference's XEMI source.
                    lit += externalMaskQ1380 * uExternalEmittanceColorQ1380;
                }
            } else if (uNoLighting < 0.5) {
                vec3 emissiveMask = uGlowEnabled > 0.5
                    ? texture(uGlow, vUv).rgb
                    : baseColor;
                lit += emissiveMask * uEmissiveColor * uEmissiveMult;
            }
            // Q20.3c PC static parity: SLS1011.vso computes FogParam in
            // the vertex shader and SLS1017.pso consumes the interpolated D1.w.
            // Do not recompute a separate world-distance fog in the pixel stage.
            float fogFactor = vFogFactorQ1532;
            lit = mix(lit, uFogColor, fogFactor);
            fragColor = vec4(max(lit, vec3(0.0)), alpha);
        }
    )";

    GLuint vs = CompileQ6HShader(GL_VERTEX_SHADER, vertexSource);
    GLuint fs = CompileQ6HShader(GL_FRAGMENT_SHADER, fragmentSource);
    if (!vs || !fs) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        return 0;
    }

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
        Q6H_LOGE("Q6H shader link failed: %s", log);
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

void Q1070ApplyStaticAnisotropy() {
    static bool checked = false;
    static float level = 1.0f;
    static bool logged = false;
    if (!checked) {
        checked = true;
        const char* extensions = reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS));
        if (extensions && std::strstr(extensions, "GL_EXT_texture_filter_anisotropic")) {
            constexpr GLenum GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT_Q1070 = 0x84FF;
            GLfloat driverMax = 1.0f;
            glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT_Q1070, &driverMax);
            level = std::max(1.0f, std::min(4.0f, static_cast<float>(driverMax)));
        }
    }
    if (level > 1.0f) {
        constexpr GLenum GL_TEXTURE_MAX_ANISOTROPY_EXT_Q1070 = 0x84FE;
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT_Q1070, level);
    }
    if (!logged) {
        logged = true;
        Q6H_LOGI("Q10.7 STATIC FILTER: anisotropy=%.1fx trilinear=1", level);
    }
}

// Render-thread override used only by detached resident uploads. Borrowed
// real cache handles remain cache-owned; new handles belong to the batch lease.
struct Fo3ResidentTextureUpload {
    const fo3scene::ResidentTextures* decoded=nullptr;
    std::shared_ptr<fo3scene::ResidentTextureOwnership> ownership;
    std::unordered_map<std::string,CachedGpuTexture> images,cubes;
};
Fo3ResidentTextureUpload* gFo3ResidentTextureUpload=nullptr;
bool UploadFo3ResidentTexture(const std::string& path,const std::vector<uint8_t>& fallback,
        GLuint& id,bool& real,const char* label,bool cube) {
    id=0;real=false;
    auto& work=*gFo3ResidentTextureUpload;
    if(cube&&path.empty())return true;
    const auto key=cube?"cube:"+TextureCacheKey(path,label):TextureCacheKey(path,label);
    auto& cache=cube?work.cubes:work.images;
    const auto found=cache.find(key);
    if(found!=cache.end()){id=found->second.id;real=found->second.real;return true;}
    const auto decodedKey=fo3scene::ResidentTextureKey(path);
    // Require the validated packet even when borrowing an existing real image.
    if(!path.empty()&&(cube?work.decoded->cubes.count(decodedKey):
                               work.decoded->images.count(decodedKey))==0)return false;
    const auto& global=cube?gCubeTextureCacheQ2050:gTextureCache;
    const auto borrowed=global.find(key);
    if(borrowed!=global.end()&&borrowed->second.id&&borrowed->second.real) {
        id=borrowed->second.id;real=true;
    } else if(cube) {
        if(!fo3scene::UploadResidentCube(work.decoded->cubes.at(decodedKey),*work.ownership,id))return false;
        real=true;
    } else {
        Fo3RgbaTexture neutral;
        const Fo3RgbaTexture* image=nullptr;
        if(path.empty()){neutral.width=neutral.height=1;neutral.rgba=fallback;image=&neutral;}
        else image=&work.decoded->images.at(decodedKey);
        if(!fo3scene::UploadResidentImage(*image,*work.ownership,id,Q1070ApplyStaticAnisotropy))return false;
        real=!path.empty();
    }
    bool opaque=false;
    if(!cube) {
        if(borrowed!=global.end()&&borrowed->second.id==id)opaque=borrowed->second.opaque;
        else if(path.empty())opaque=fo3occ::OpaquePixels(fallback.data(),fallback.size());
        else {
            const auto& image=work.decoded->images.at(decodedKey);
            opaque=fo3occ::OpaquePixels(image.rgba.data(),image.rgba.size());
        }
    }
    cache.emplace(key,CachedGpuTexture{id,real,opaque});
    return true;
}

bool UploadTexture(const std::string& path,
                   const std::vector<uint8_t>& fallback,
                   GLuint& textureId, bool& real, const char* label,
                   uint32_t refFormId) {
    if(gFo3ResidentTextureUpload)
        return UploadFo3ResidentTexture(path,fallback,textureId,real,label,false);
    const std::string cacheKey = TextureCacheKey(path, label);
    const auto cached = gTextureCache.find(cacheKey);
    if (cached != gTextureCache.end()) {
        textureId = cached->second.id;
        real = cached->second.real;
        Q1900MarkGpuTextureKnownQ19(cacheKey);
        if (!gExteriorStreamingActiveQ1890) Q6H_LOGI("Q6H GPU %s CACHE HIT: ref=%08X key=%s real=%d",
                 label, refFormId, cacheKey.c_str(), real ? 1 : 0);
        return true;
    }

    Fo3RgbaTexture texture;
    bool q234Generated = false;
    const auto q234It = gQ234GeneratedTextures.find(path);
    if (q234It != gQ234GeneratedTextures.end()) {
        texture = q234It->second;
        real = true;
        q234Generated = true;
    }

    bool q1900PreparedQ19 = false;
    if (!q234Generated && !path.empty()) {
        q1900PreparedQ19 =
            Q1900TakePreparedTextureQ19(TextureCacheKey(path, ""), texture, real);
    }
    if (!q234Generated && !q1900PreparedQ19) {
        real = !path.empty() && LoadFalloutTextureRgba(path, texture);
    }
    if (!real) {
        texture.width = 1;
        texture.height = 1;
        texture.rgba = fallback;
        texture.sourcePath = "<fallback>";
        texture.format = "fallback";
    }

    const bool q1230TextureTarget =
        cacheKey.find("megatonsignscrap01") != std::string::npos ||
        cacheKey.find("megatonsignscrap02") != std::string::npos ||
        cacheKey.find("megatonsignscrap03") != std::string::npos ||
        cacheKey.find("metalscrapshing") != std::string::npos ||
        cacheKey.find("metalscrapdoor03") != std::string::npos ||
        cacheKey.find("fxwhite.dds") != std::string::npos ||
        cacheKey.find("fxsoftglowspot01.dds") != std::string::npos;
    if (q1230TextureTarget && texture.rgba.size() >= 4u) {
        uint8_t q1230Min[4]{255u, 255u, 255u, 255u};
        uint8_t q1230Max[4]{0u, 0u, 0u, 0u};
        uint64_t q1230Sum[4]{0u, 0u, 0u, 0u};
        size_t q1230AlphaZero = 0u;
        size_t q1230AlphaMid = 0u;
        size_t q1230AlphaFull = 0u;
        const size_t q1230Pixels = texture.rgba.size() / 4u;
        for (size_t q1230I = 0u; q1230I < q1230Pixels; ++q1230I) {
            const size_t q1230Base = q1230I * 4u;
            for (size_t q1230C = 0u; q1230C < 4u; ++q1230C) {
                const uint8_t q1230V = texture.rgba[q1230Base + q1230C];
                if (q1230V < q1230Min[q1230C]) q1230Min[q1230C] = q1230V;
                if (q1230V > q1230Max[q1230C]) q1230Max[q1230C] = q1230V;
                q1230Sum[q1230C] += q1230V;
            }
            const uint8_t q1230A = texture.rgba[q1230Base + 3u];
            if (q1230A == 0u) ++q1230AlphaZero;
            else if (q1230A == 255u) ++q1230AlphaFull;
            else ++q1230AlphaMid;
        }
        Q6H_LOGI("Q12.3 TEX: key=%s real=%d source=%s size=%dx%d format=%s min=(%u %u %u %u) max=(%u %u %u %u) avg=(%u %u %u %u) alpha0=%zu alphaMid=%zu alpha255=%zu pixels=%zu",
                 cacheKey.c_str(), real ? 1 : 0, texture.sourcePath.c_str(),
                 texture.width, texture.height, texture.format.c_str(),
                 static_cast<unsigned>(q1230Min[0]), static_cast<unsigned>(q1230Min[1]),
                 static_cast<unsigned>(q1230Min[2]), static_cast<unsigned>(q1230Min[3]),
                 static_cast<unsigned>(q1230Max[0]), static_cast<unsigned>(q1230Max[1]),
                 static_cast<unsigned>(q1230Max[2]), static_cast<unsigned>(q1230Max[3]),
                 static_cast<unsigned>(q1230Sum[0] / q1230Pixels),
                 static_cast<unsigned>(q1230Sum[1] / q1230Pixels),
                 static_cast<unsigned>(q1230Sum[2] / q1230Pixels),
                 static_cast<unsigned>(q1230Sum[3] / q1230Pixels),
                 q1230AlphaZero, q1230AlphaMid, q1230AlphaFull, q1230Pixels);
    }

    glGenTextures(1, &textureId);
    glBindTexture(GL_TEXTURE_2D, textureId);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    Q1070ApplyStaticAnisotropy();
    // Q20.3c PC static parity: the complete D3D9 trace contains no
    // D3DSAMP_SRGBTEXTURE state change. D3D9 therefore leaves sampler sRGB
    // decode at its default disabled state. Preserve decoded DDS bytes as raw
    // normalized texture values for BaseMap as well as data textures.
    const GLenum q1620InternalFormat = GL_RGBA8;
    glTexImage2D(GL_TEXTURE_2D, 0, q1620InternalFormat,
                 texture.width, texture.height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, texture.rgba.data());
    glGenerateMipmap(GL_TEXTURE_2D);
#ifdef FQ_ENABLE_VULKAN
    fqvk::Texture(textureId,texture.width,texture.height,texture.rgba.data());
#endif
    glBindTexture(GL_TEXTURE_2D, 0);

    if (glGetError() != GL_NO_ERROR) {
        if (textureId) glDeleteTextures(1, &textureId);
        textureId = 0;
        return false;
    }

    gTextureCache.emplace(cacheKey, CachedGpuTexture{textureId, real,
        fo3occ::OpaquePixels(texture.rgba.data(),texture.rgba.size())});
    Q1900MarkGpuTextureKnownQ19(cacheKey);
    if (!gExteriorStreamingActiveQ1890) Q6H_LOGI("Q6H GPU %s CACHE MISS: ref=%08X source=%s %dx%d format=%s uniqueTextures=%zu",
             label, refFormId, real ? texture.sourcePath.c_str() : "<fallback>",
             texture.width, texture.height, texture.format.c_str(), gTextureCache.size());
    return true;
}


bool UploadCubeTextureQ2050(const std::string& path,
                            GLuint& textureId, bool& real,
                            const char* label, uint32_t refFormId) {
    if(gFo3ResidentTextureUpload)
        return UploadFo3ResidentTexture(path,{},textureId,real,label,true);
    textureId = 0u;
    real = false;
    if (path.empty()) return true;

    const std::string cacheKey = std::string("cube:") + TextureCacheKey(path, label);
    const auto cached = gCubeTextureCacheQ2050.find(cacheKey);
    if (cached != gCubeTextureCacheQ2050.end()) {
        textureId = cached->second.id;
        real = cached->second.real;
        return true;
    }

    Fo3RgbaCubeTexture cube;
    real = LoadFalloutCubeTextureRgba(path, cube);
    if (!real || cube.width <= 0 || cube.height <= 0 ||
        cube.mipLevels <= 0) {
        ++gEnvironmentCubeFailuresQ205A;
        Q6H_LOGW("Q20.5A CUBE UPLOAD SKIP: ref=%08X path=%s reason=decode-failed failures=%zu",
                 refFormId, path.c_str(), gEnvironmentCubeFailuresQ205A);
        return true;
    }

    glGenTextures(1, &textureId);
    glBindTexture(GL_TEXTURE_CUBE_MAP, textureId);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER,
                    cube.mipLevels > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);

    for (int face = 0; face < 6; ++face) {
        int w = cube.width;
        int h = cube.height;
        if (static_cast<int>(cube.rgbaLevels[face].size()) != cube.mipLevels) {
            glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
            glDeleteTextures(1, &textureId);
            textureId = 0u;
            real = false;
            return true;
        }
        for (int mip = 0; mip < cube.mipLevels; ++mip) {
            const std::vector<uint8_t>& rgba = cube.rgbaLevels[face][mip];
            const size_t expected =
                static_cast<size_t>(w) * static_cast<size_t>(h) * 4u;
            if (rgba.size() != expected) {
                glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
                glDeleteTextures(1, &textureId);
                textureId = 0u;
                real = false;
                return true;
            }
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, mip, GL_RGBA8,
                         w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
            w = std::max(1, w >> 1);
            h = std::max(1, h >> 1);
        }
    }
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

    if (glGetError() != GL_NO_ERROR) {
        glDeleteTextures(1, &textureId);
        textureId = 0u;
        real = false;
        return true;
    }

#ifdef FQ_ENABLE_VULKAN
    fqvk::Cube(textureId,cube);
#endif
    gCubeTextureCacheQ2050.emplace(cacheKey,
                                   CachedGpuTexture{textureId, true});
    Q6H_LOGI("Q20.5 CUBE GPU READY: ref=%08X path=%s size=%dx%d mips=%d format=%s cache=%zu faces=+X,-X,+Y,-Y,+Z,-Z",
             refFormId, path.c_str(), cube.width, cube.height, cube.mipLevels,
             cube.format.c_str(), gCubeTextureCacheQ2050.size());
    return true;
}

float MaxModelExtent(const Fo3StaticNifMesh& mesh) {
    if (mesh.positions.size() < 3u) return 1e30f;
    Vec3 minimum{1e30f, 1e30f, 1e30f};
    Vec3 maximum{-1e30f, -1e30f, -1e30f};
    for (size_t i = 0; i + 2u < mesh.positions.size(); i += 3u) {
        minimum.x = std::min(minimum.x, mesh.positions[i]);
        minimum.y = std::min(minimum.y, mesh.positions[i + 1u]);
        minimum.z = std::min(minimum.z, mesh.positions[i + 2u]);
        maximum.x = std::max(maximum.x, mesh.positions[i]);
        maximum.y = std::max(maximum.y, mesh.positions[i + 1u]);
        maximum.z = std::max(maximum.z, mesh.positions[i + 2u]);
    }
    return std::max({maximum.x - minimum.x, maximum.y - minimum.y, maximum.z - minimum.z});
}

std::shared_ptr<const fo3doorpick::Bounds> LoadFo3DoorActivation(const std::string& model){
    static std::mutex mutex;
    static std::unordered_map<std::string,std::shared_ptr<const fo3doorpick::Bounds>> cache;
    auto key=model;for(char& c:key){if(c=='/')c='\\';c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));}
    {std::lock_guard<std::mutex> lock(mutex);const auto found=cache.find(key);if(found!=cache.end())return found->second;}
    std::vector<Fo3NifCollisionShapeQ6F> shapes;
    std::shared_ptr<const fo3doorpick::Bounds> result;
    if(LoadFo3NifCollisionShapesQ6F(model,shapes)){
        auto bounds=fo3doorpick::FromShapes(shapes);
        if(bounds.valid)result=std::make_shared<const fo3doorpick::Bounds>(bounds);
    }
    if(!result){
        // Some original load doors are editor-only proxies with no BHK. Their
        // geometry provides activation bounds without entering the render list.
        std::vector<Fo3StaticNifMesh> proxy;
        if(LoadFo3StaticNifMeshes(model,proxy,false,true,true,true)){
            const auto bounds=fo3doorpick::FromShapes(proxy);
            if(bounds.valid)result=std::make_shared<const fo3doorpick::Bounds>(bounds);
        }
    }
    std::lock_guard<std::mutex> lock(mutex);return cache.emplace(key,std::move(result)).first->second;
}

bool Q74ShouldSkipPlacement(const Fo3WorldPlacement& placement);

#ifdef FQ_ENABLE_VULKAN
#include "rendering/fo3-static-shape-merge.inc"
#endif

bool BuildCpuObjects(const Fo3WorldPlacement& placement, std::vector<CpuObject>& outs,
                     bool requireComplete = false, bool keepWeaponReloadProp = false) {
    outs.clear();
    if(Fo3IsTriggerHelperModel(placement.modelPath)) {
        CpuObject part;part.placement=placement;part.nonvisualResident=true;
        outs.push_back(std::move(part));return true;
    }

    const auto doorActivation=placement.baseRecordType=="DOOR"?LoadFo3DoorActivation(placement.modelPath):nullptr;
    const auto q2401DoorAnimation =
        placement.baseRecordType=="DOOR"
            ? Q2401LoadDoorNifAnimation(placement.modelPath)
            : (placement.baseRecordType=="ACTI"||placement.baseRecordType=="MSTT"||placement.baseRecordType=="FURN"||placement.baseRecordType=="LIGH"?LoadFo3ObjectAnimation(placement.modelPath):std::shared_ptr<const fo3dooranim::Asset>{});

    const bool effectVolume = placement.activator.scripted && Fo3EffectModel(placement.modelPath) &&
        placement.activator.HasVolume();
    const bool animatedVisibility=q2401DoorAnimation&&(placement.baseRecordType!="DOOR"||
        std::any_of(q2401DoorAnimation->clips.begin(),q2401DoorAnimation->clips.end(),[](const auto& clip){
            return std::any_of(clip.properties.begin(),clip.properties.end(),[](const auto& track){
                return track.kind==fo3anim::PropertyKind::Visibility;
            });
        }));

    // Q20.12: detailed CELLs can build in parallel. Keep parsed NIFs immutable
    // behind shared_ptrs so cache lookup/insertion is thread-safe without
    // serializing each placement's transform/expanded-vertex work.
    using Q2012CachedMeshes =
        std::shared_ptr<const std::vector<Fo3StaticNifMesh>>;
    static std::mutex modelCacheMutex;
    static std::unordered_map<std::string, Q2012CachedMeshes> ordinaryCache, completeCache;
    auto& modelCache = requireComplete ? completeCache : ordinaryCache;
    const bool referenceRoot = Fo3UsesPlacedReferenceRoot(placement.baseRecordType);
    const std::string cacheKey = placement.modelPath+
        (referenceRoot ? "|reference-root" : "|authored-root")+
        (animatedVisibility ? "|animated-visibility" : "")+
        (placement.modelStage>=0?"|stage"+std::to_string(placement.modelStage):"");
    Q2012CachedMeshes cachedMeshes;
    {
        std::lock_guard<std::mutex> lock(modelCacheMutex);
        const auto cached = modelCache.find(cacheKey);
        if (cached != modelCache.end()) cachedMeshes = cached->second;
    }

    if (effectVolume) {
        // The controller may still point at the exit between visible FX frames.
        // Publish one stable volume per reference alongside any drawable parts.
        CpuObject part;
        part.placement=placement;
        part.nonvisualResident=true;
        part.q2401DoorAnimation=q2401DoorAnimation;
        outs.push_back(std::move(part));
    }
    if (!cachedMeshes) {
        std::vector<Fo3StaticNifMesh> meshes;
        if (!LoadFo3StaticNifMeshes(placement.modelPath, meshes, requireComplete, referenceRoot, animatedVisibility,false,placement.modelStage) &&
            !(placement.baseRecordType=="LIGH" && q2401DoorAnimation))return effectVolume;
        auto candidate = std::make_shared<const std::vector<Fo3StaticNifMesh>>(
            std::move(meshes));
        bool inserted = false;
        size_t uniqueModels = 0u;
        {
            std::lock_guard<std::mutex> lock(modelCacheMutex);
            const auto result =
                modelCache.emplace(cacheKey, candidate);
            cachedMeshes = result.first->second;
            inserted = result.second;
            uniqueModels = modelCache.size();
        }
        if (inserted) {
            Q6H_LOGI("Q20.12 MODEL CACHE MISS: model=%s shapes=%zu uniqueModels=%zu parallelSafe=1",
                     placement.modelPath.c_str(), cachedMeshes->size(),
                     uniqueModels);
        }
    }


    if(cachedMeshes->empty()) {
        if(effectVolume)return true;
        CpuObject part;part.placement=placement;part.nonvisualResident=true;part.doorActivation=doorActivation;
        if(placement.baseRecordType=="LIGH")part.q2401DoorAnimation=q2401DoorAnimation;
        outs.push_back(std::move(part));return true;
    }
    const auto rigidBody=PrepareFo3RigidBody(placement,*cachedMeshes);
    std::unordered_map<uint32_t,std::shared_ptr<const Fo3PreparedRigidBody>> fragments;
    size_t shapeIndex = 0;
    for (const Fo3StaticNifMesh& cachedMesh : *cachedMeshes) {
        // The original idle hides the BB reload carton. Retain the prop only
        // in the separately cached physical weapon used by the reload.
        if(!keepWeaponReloadProp&&placement.baseRecordType=="WEAP"&&
           cachedMesh.shapeName.rfind("##BBCarton:",0)==0){++shapeIndex;continue;}
        Fo3StaticNifMesh mesh = cachedMesh;
        Fo3SuppressIntactGoreCaps(mesh);
        if(mesh.indices.empty()){++shapeIndex;continue;}
        const float extent = MaxModelExtent(mesh) * placement.scale;
        if (!(extent >= 1.0f && extent <= MAX_MODEL_EXTENT_UNITS)) {
            Q6H_LOGW("Q7.16 STATIC SKIP SIZE: ref=%08X model=%s shape=%zu extent=%.1f",
                     placement.refFormId, placement.modelPath.c_str(), shapeIndex++, extent);
            if (requireComplete) { outs.clear(); return false; }
            continue;
        }

        const size_t vertexCount = mesh.positions.size() / 3u;
        if (mesh.normals.size() / 3u != vertexCount ||
            mesh.tangents.size() / 3u != vertexCount ||
            mesh.bitangents.size() / 3u != vertexCount ||
            mesh.texcoords.size() / 2u != vertexCount) {
            ++shapeIndex;
            if (requireComplete) { outs.clear(); return false; }
            continue;
        }

        CpuObject out;
        out.placement = placement;
        out.rigidBody = rigidBody;
        if(placement.modelStage>=0&&placement.baseRecordType=="MSTT"&&cachedMesh.destructionBody!=UINT32_MAX){
            auto entry=fragments.try_emplace(cachedMesh.destructionBody);
            if(entry.second)entry.first->second=PrepareFo3RigidBody(placement,{},cachedMesh.destructionBody);
            out.rigidBody=entry.first->second;
        }
        out.q2016ShapeIndex = static_cast<uint32_t>(shapeIndex);
        out.mesh = std::move(mesh);
        out.q2401DoorAnimation=q2401DoorAnimation;
        out.q2401AnimationBone=q2401DoorAnimation
            ? fo3dooranim::ShapeBone(
                *q2401DoorAnimation,out.mesh.shapeBlock)
            : -1;
        out.doorActivation=doorActivation;
        out.positionsGame.resize(vertexCount);
        out.normalsGame.resize(vertexCount);
        out.tangentsGame.resize(vertexCount);
        out.bitangentsGame.resize(vertexCount);

        for (size_t i = 0; i < vertexCount; ++i) {
            Vec3 position{
                out.mesh.positions[i * 3u] * placement.scale,
                out.mesh.positions[i * 3u + 1u] * placement.scale,
                out.mesh.positions[i * 3u + 2u] * placement.scale,
            };
            position = ApplyEsmRotation(position, placement);
            position.x += placement.x;
            position.y += placement.y;
            position.z += placement.z;
            out.positionsGame[i] = position;

            out.normalsGame[i] = Normalize(ApplyEsmRotation({
                out.mesh.normals[i * 3u], out.mesh.normals[i * 3u + 1u], out.mesh.normals[i * 3u + 2u]}, placement));
            out.tangentsGame[i] = Normalize(ApplyEsmRotation({
                out.mesh.tangents[i * 3u], out.mesh.tangents[i * 3u + 1u], out.mesh.tangents[i * 3u + 2u]}, placement));
            out.bitangentsGame[i] = Normalize(ApplyEsmRotation({
                out.mesh.bitangents[i * 3u], out.mesh.bitangents[i * 3u + 1u], out.mesh.bitangents[i * 3u + 2u]}, placement));
        }

        outs.push_back(std::move(out));
        ++shapeIndex;
    }
#ifdef FQ_ENABLE_VULKAN
    if (placement.hasExteriorGrid && placement.modelStage < 0 && !rigidBody &&
        (placement.baseRecordType == "STAT" || placement.baseRecordType == "SCOL") &&
        outs.size() > 1 && StaticShapeMergeEnabled())
        MergeStaticShapeRuns(outs);
#endif
    return !outs.empty();
}

bool LookupCatalogDoor(uint32_t reference, Fo3DoorTeleport& out);

bool ResolveDoorTeleportCachedQ1698(uint32_t refFormId,
                                      bool wastelandExterior,
                                      Fo3DoorTeleport& out) {
    fqperf::Scope doorScope(fqperf::DoorResolve,refFormId);
    if (LookupCatalogDoor(refFormId, out)) return out.valid;
    static std::mutex cacheMutex;
    std::lock_guard<std::mutex> cacheLock(cacheMutex);
    static std::unordered_map<uint32_t, Fo3DoorTeleport> cache;
    const auto cached = cache.find(refFormId);
    if (cached != cache.end()) {
        out = cached->second;
        return out.valid;
    }

    Fo3DoorTeleport resolved;
    bool q1920IndexReady = false;
    bool q1920IndexedLookup = false;
    if (wastelandExterior) {
        q1920IndexedLookup =
            LookupFo3WastelandDoorTeleportQ1920(
                refFormId, &resolved, &q1920IndexReady);
    }

    if (wastelandExterior && q1920IndexReady) {
        if (q1920IndexedLookup && resolved.valid) {
            Q6H_LOGI("Q19.2 DOOR XTEL INDEX HIT: sourceDoor=%08X destinationDoor=%08X destinationCell=%08X renderThreadEsmScan=0",
                     refFormId, resolved.destinationDoorRefFormId,
                     resolved.destinationCellFormId);
        } else {
            // Preparation may still carry the previous live world's identity.
            // Absence from the Wasteland index cannot classify another world's
            // load door as a swing door. Resolve its original XTEL before caching.
            ResolveFo3DoorTeleportQ1700(refFormId, &resolved);
            Q6H_LOGI("Q19.2 DOOR XTEL INDEX MISS: sourceDoor=%08X genericResolved=%d",
                     refFormId,resolved.valid?1:0);
        }
    } else {
        // Interior and non-Wasteland worlds retain the proven generic resolver.
        // If the Wasteland index failed unexpectedly, correctness wins over the
        // optimisation and this path remains a safe fallback.
        ResolveFo3DoorTeleportQ1700(refFormId, &resolved);
        if (wastelandExterior) {
            Q6H_LOGW("Q19.2 DOOR XTEL INDEX FALLBACK: sourceDoor=%08X reason=index-unavailable",
                     refFormId);
        }
    }

    cache.emplace(refFormId, resolved);
    out = resolved;
    return out.valid;
}

// Q236/Q237: authored, immutable STAT/SCOL/TREE and explicit native LOD
// loader output can use indexed vertices.
// Preserve original alpha/material/UV seams: every original NIF vertex stays
// distinct. Leave dynamic and skinned/animated models on the proven path.
bool Q236CanIndexStaticNif(const CpuObject& cpu){
    const auto& t=cpu.placement.baseRecordType;
    const size_t unique=cpu.positionsGame.size(),corners=cpu.mesh.indices.size();
    if(!((t=="STAT"||t=="SCOL"||t=="TREE"||cpu.q237ImmutableNativeLod)&&!cpu.mesh.skinned&&
        unique>0u&&corners%3u==0u&&corners>unique&&
        (corners-unique)*18u>corners&&
        unique<=static_cast<size_t>(std::numeric_limits<GLsizei>::max())&&
        corners<=static_cast<size_t>(std::numeric_limits<GLsizei>::max())))return false;
    for(uint32_t index:cpu.mesh.indices)if(index>=unique)return false;
    return true;
}
void Q236PrepareIndexedStaticNif(CpuObject& cpu,float centerX,float centerY,float floorZ){
    const size_t n=cpu.positionsGame.size();
    constexpr size_t stride=18u;
    std::vector<float> interleaved;
    interleaved.reserve(n*stride);
    std::vector<Vec3> positions;positions.reserve(n);
    for(size_t i=0;i<n;++i){
        const Vec3 pg=cpu.positionsGame[i];
        const Vec3 p{(pg.x-centerX)/FO3_UNITS_PER_METRE,
                     FLOOR_Y+(pg.z-floorZ)/FO3_UNITS_PER_METRE,
                     SCENE_FORWARD-(pg.y-centerY)/FO3_UNITS_PER_METRE};
        positions.push_back(p);
        const Vec3 normal=GameDirectionToOpenXr(cpu.normalsGame[i]);
        const Vec3 tangent=GameDirectionToOpenXr(cpu.tangentsGame[i]);
        const Vec3 bitangent=GameDirectionToOpenXr(cpu.bitangentsGame[i]);
        float r=1.f,g=1.f,b=1.f,a=1.f;
        if(cpu.mesh.vertexColors.size()==n*4u){
            r=cpu.mesh.vertexColors[i*4u];
            g=cpu.mesh.vertexColors[i*4u+1u];
            b=cpu.mesh.vertexColors[i*4u+2u];
            a=cpu.mesh.vertexColors[i*4u+3u];
        }
        interleaved.insert(interleaved.end(),{
            p.x,p.y,p.z,normal.x,normal.y,normal.z,
            tangent.x,tangent.y,tangent.z,
            bitangent.x,bitangent.y,bitangent.z,
            cpu.mesh.texcoords[i*2u],cpu.mesh.texcoords[i*2u+1u],
            r,g,b,a});
    }
    // Do not let unreferenced NIF points expand frustum/collision bounds:
    // this must match the previous expanded-triangle bounding box exactly.
    Vec3 lo{1e30f,1e30f,1e30f},hi{-1e30f,-1e30f,-1e30f};
    for(uint32_t index:cpu.mesh.indices){
        const Vec3 p=positions[index];
        lo.x=std::min(lo.x,p.x);lo.y=std::min(lo.y,p.y);lo.z=std::min(lo.z,p.z);
        hi.x=std::max(hi.x,p.x);hi.y=std::max(hi.y,p.y);hi.z=std::max(hi.z,p.z);
    }
    cpu.q1960ExpandedVertices=std::move(interleaved);
    cpu.q1960ExpandedReady=true;
    cpu.q236IndexedPrepared=true;
    cpu.q1960MinX=lo.x;cpu.q1960MaxX=hi.x;
    cpu.q1960MinY=lo.y;cpu.q1960MaxY=hi.y;
    cpu.q1960MinZ=lo.z;cpu.q1960MaxZ=hi.z;
}
// Store only selected original triangles. Runs with normal CPU mesh preparation
// (the scene/streaming worker), never a per-frame mesh walk.
namespace q241 { bool Enabled(); }
void Q241PrepareOccluders(CpuObject& cpu,float cx,float cy,float cz) {
    cpu.occluders.clear();
    if(!q241::Enabled())return;
    const auto& type=cpu.placement.baseRecordType;
    if((type!="STAT"&&type!="SCOL")||cpu.mesh.skinned||cpu.mesh.alphaBlend||
       cpu.mesh.alphaTest||cpu.mesh.alpha<1.f)return;
    struct Candidate {float size=0;fo3occ::Triangle triangle;size_t first=0;};
    std::array<Candidate,16> best{};
    size_t count=0;
    for(size_t i=0;i+2<cpu.mesh.indices.size();i+=3) {
        fo3occ::Triangle t;
        bool valid=true;
        for(unsigned k=0;k<3;++k) {
            const auto index=cpu.mesh.indices[i+k];
            if(index>=cpu.positionsGame.size()){valid=false;break;}
            const auto p=cpu.positionsGame[index];
            t.p[k]={(p.x-cx)/70.f,FLOOR_Y+(p.z-cz)/70.f,SCENE_FORWARD-(p.y-cy)/70.f};
        }
        if(!valid)continue;
        const auto a=t.p[0],b=t.p[1],c=t.p[2];
        const float ux=b.x-a.x,uy=b.y-a.y,uz=b.z-a.z;
        const float vx=c.x-a.x,vy=c.y-a.y,vz=c.z-a.z;
        const float x=uy*vz-uz*vy,y=uz*vx-ux*vz,z=ux*vy-uy*vx;
        const float size=x*x+y*y+z*z;
        if(!std::isfinite(size)||size<16.f)continue;
        if(count<best.size())best[count++]={size,t,i};
        else {
            auto it=std::min_element(best.begin(),best.end(),[](const auto& l,const auto& r){return l.size<r.size;});
            if(size>it->size)*it={size,t,i};
        }
    }
#ifdef FQ_ENABLE_VULKAN
    size_t kept=0;
    for(size_t i=0;i<count;++i)
        if(fqdetail::RetainedTriangle(cpu.geometryLevels,cpu.mesh.indices,best[i].first,!cpu.q236IndexedPrepared))
            best[kept++]=best[i];
    count=kept;
#endif
    cpu.occluders.reserve(count);
    std::array<bool,16> merged{};
    for(size_t i=0;i<count;++i) {
        if(merged[i])continue;
        fo3occ::Surface surface{{best[i].triangle.p[0],best[i].triangle.p[1],best[i].triangle.p[2],{}},3};
        for(size_t j=i+1;j<count;++j)if(!merged[j]&&fo3occ::Merge(best[i].triangle,best[j].triangle,surface)) {
            merged[j]=true;break;
        }
        cpu.occluders.push_back(surface);
    }
}
bool PrepareExpandedVertexStreamQ1960(
        CpuObject& cpu, float centerX, float centerY, float floorZ) {
    if(cpu.nonvisualResident)return true;
    constexpr size_t FLOATS_PER_VERTEX = 18u;
    if (cpu.q1960ExpandedReady && !cpu.q1960ExpandedVertices.empty())
        return true;
#ifdef FQ_ENABLE_VULKAN
    auto prepareDetail=[&]{
        const auto& type=cpu.placement.baseRecordType;
        // Authored distant blocks already implement LOD and own the borders
        // between neighbouring terrain tiles. Keep those original meshes.
        if(!cpu.q237ImmutableNativeLod&&(type=="STAT"||type=="SCOL"||type=="TREE"||
            type=="FURN"||type=="CONT"||type=="ACTI"||type=="MSTT")&&
           !cpu.mesh.skinned&&!cpu.mesh.alphaBlend&&!cpu.mesh.alphaTest)
            cpu.geometryLevels=fqdetail::Build(fqdetail::Family::Scenery,cpu.q1960ExpandedVertices.data(),
                cpu.q1960ExpandedVertices.size()/18,18,cpu.mesh.indices,!cpu.q236IndexedPrepared);
    };
#endif
    if(Q236CanIndexStaticNif(cpu)){
        Q236PrepareIndexedStaticNif(cpu,centerX,centerY,floorZ);
#ifdef FQ_ENABLE_VULKAN
        prepareDetail();
#endif
        Q241PrepareOccluders(cpu,centerX,centerY,floorZ);
        return true;
    }
    cpu.q236IndexedPrepared=false;

    const size_t vertexCount = cpu.positionsGame.size();
    std::vector<float> expanded;
    expanded.reserve(cpu.mesh.indices.size() * FLOATS_PER_VERTEX);
    Vec3 objectMinimum{1e30f, 1e30f, 1e30f};
    Vec3 objectMaximum{-1e30f, -1e30f, -1e30f};

    for (uint32_t index : cpu.mesh.indices) {
        if (index >= vertexCount) return false;
        const Vec3 gameP = cpu.positionsGame[index];
        const Vec3 p{
            (gameP.x - centerX) / FO3_UNITS_PER_METRE,
            FLOOR_Y + (gameP.z - floorZ) / FO3_UNITS_PER_METRE,
            SCENE_FORWARD - (gameP.y - centerY) / FO3_UNITS_PER_METRE,
        };
        objectMinimum.x = std::min(objectMinimum.x, p.x);
        objectMinimum.y = std::min(objectMinimum.y, p.y);
        objectMinimum.z = std::min(objectMinimum.z, p.z);
        objectMaximum.x = std::max(objectMaximum.x, p.x);
        objectMaximum.y = std::max(objectMaximum.y, p.y);
        objectMaximum.z = std::max(objectMaximum.z, p.z);
        const Vec3 n = GameDirectionToOpenXr(cpu.normalsGame[index]);
        const Vec3 t = GameDirectionToOpenXr(cpu.tangentsGame[index]);
        const Vec3 b = GameDirectionToOpenXr(cpu.bitangentsGame[index]);
        const float u = cpu.mesh.texcoords[static_cast<size_t>(index) * 2u];
        const float v = cpu.mesh.texcoords[static_cast<size_t>(index) * 2u + 1u];
        float cr = 1.0f, cg = 1.0f, cb = 1.0f, ca = 1.0f;
        if (cpu.mesh.vertexColors.size() == vertexCount * 4u) {
            const size_t ci = static_cast<size_t>(index) * 4u;
            cr = cpu.mesh.vertexColors[ci + 0u];
            cg = cpu.mesh.vertexColors[ci + 1u];
            cb = cpu.mesh.vertexColors[ci + 2u];
            ca = cpu.mesh.vertexColors[ci + 3u];
        }

        expanded.insert(expanded.end(), {
            p.x, p.y, p.z,
            n.x, n.y, n.z,
            t.x, t.y, t.z,
            b.x, b.y, b.z,
            u, v,
            cr, cg, cb, ca,
        });
    }
    if (expanded.empty()) return false;

    cpu.q1960ExpandedVertices = std::move(expanded);
#ifdef FQ_ENABLE_VULKAN
    prepareDetail();
#endif
    Q241PrepareOccluders(cpu,centerX,centerY,floorZ);
    cpu.q1960ExpandedReady = true;
    cpu.q1960MinX = objectMinimum.x; cpu.q1960MaxX = objectMaximum.x;
    cpu.q1960MinY = objectMinimum.y; cpu.q1960MaxY = objectMaximum.y;
    cpu.q1960MinZ = objectMinimum.z; cpu.q1960MaxZ = objectMaximum.z;
    return true;
}

bool UploadCpuObject(CpuObject& cpu, float centerX, float centerY, float floorZ,
                     GpuObject& gpu) {
    fqperf::Scope uploadScope(fqperf::ObjectUpload,cpu.placement.refFormId);
    if(cpu.nonvisualResident){
        gpu={};gpu.refFormId=cpu.placement.refFormId;gpu.baseFormId=cpu.placement.baseFormId;
        gpu.editorId=cpu.placement.editorId;gpu.modelPath=cpu.placement.modelPath;
        gpu.baseRecordType=cpu.placement.baseRecordType;gpu.nonvisualResident=true;
        gpu.q2401DoorAnimation=cpu.q2401DoorAnimation;gpu.scriptAnimated=bool(cpu.q2401DoorAnimation);
        gpu.scriptVisible=false;
        gpu.q1970GridX=cpu.placement.hasExteriorGrid?cpu.placement.gridX:static_cast<int32_t>(std::floor(cpu.placement.x/Q1890_EXTERIOR_CELL_SIZE));
        gpu.q1970GridY=cpu.placement.hasExteriorGrid?cpu.placement.gridY:static_cast<int32_t>(std::floor(cpu.placement.y/Q1890_EXTERIOR_CELL_SIZE));
        Q2016BuildPlacementMatrix(cpu.placement,centerX,centerY,floorZ,gpu.q2016PlacementMatrix);
        gpu.doorActivation=cpu.doorActivation;
        const auto& activator=cpu.placement.activator;
        if (activator.scripted && activator.HasVolume() && Fo3EffectModel(cpu.placement.modelPath)) {
            fo3doorpick::Bounds local;
            local.valid=true;
            for (size_t i=0;i<3;++i) {
                local.lo[i]=activator.bounds[i];
                local.hi[i]=activator.bounds[i+3];
            }
            gpu.doorActivation=std::make_shared<const fo3doorpick::Bounds>(local);
        }
        if(gpu.baseRecordType=="DOOR"){
            ResolveDoorTeleportCachedQ1698(gpu.refFormId,gExteriorWorldspaceQ1890==0x3cu,gpu.teleport);
            if(gpu.teleport.valid&&!gFo3ResidentTextureUpload)CacheFo3DoorPromptQ1840(gpu.refFormId,gpu.baseFormId,gpu.teleport);
        }
        return true;
    }
    constexpr size_t FLOATS_PER_VERTEX = 18u;
    const size_t vertexCount = cpu.positionsGame.size();
    if (!PrepareExpandedVertexStreamQ1960(cpu, centerX, centerY, floorZ))
        return false;

    std::vector<float> expanded = std::move(cpu.q1960ExpandedVertices);
    cpu.q1960ExpandedReady = false;
    const bool q236Indexed=cpu.q236IndexedPrepared;
    cpu.q236IndexedPrepared=false;
    const size_t q1960ExpandedFloatCount = expanded.size();
    if (q1960ExpandedFloatCount == 0u) return false;

    Vec3 objectMinimum{cpu.q1960MinX, cpu.q1960MinY, cpu.q1960MinZ};
    Vec3 objectMaximum{cpu.q1960MaxX, cpu.q1960MaxY, cpu.q1960MaxZ};

    gpu = {};
    if(gFo3ResidentTextureUpload)gpu.residentTextures=gFo3ResidentTextureUpload->ownership;
    gpu.glossiness = std::max(2.0f, cpu.mesh.glossiness);
    gpu.materialAlpha = std::clamp(cpu.mesh.alpha, 0.0f, 1.0f);
    gpu.alphaThreshold = std::clamp(cpu.mesh.alphaThreshold, 0.0f, 1.0f);
    gpu.alphaBlend = cpu.mesh.alphaBlend || gpu.materialAlpha < 0.999f;
    gpu.alphaTest = cpu.mesh.alphaTest;
    gpu.alphaSourceBlend = cpu.mesh.alphaSourceBlend;
    gpu.alphaDestBlend = cpu.mesh.alphaDestBlend;
    gpu.zBufferTestQ1200 = (cpu.mesh.shaderFlags1 & 0x80000000u) != 0u;
    gpu.zBufferWriteQ1200 = (cpu.mesh.shaderFlags2 & 0x00000001u) != 0u;
    if(fo3lod::Surface(cpu.q237ImmutableNativeLod,cpu.mesh.shaderFlags2)){
        gpu.zBufferTestQ1200=true;gpu.zBufferWriteQ1200=true;
    }
    if (!gExteriorStreamingActiveQ1890) Q6H_LOGI("Q12.0 Z STATE: ref=%08X model=%s test=%d write=%d alphaBlend=%d flags1=%08X flags2=%08X",
             gpu.refFormId, cpu.placement.modelPath.c_str(),
             gpu.zBufferTestQ1200 ? 1 : 0, gpu.zBufferWriteQ1200 ? 1 : 0,
             gpu.alphaBlend ? 1 : 0, cpu.mesh.shaderFlags1, cpu.mesh.shaderFlags2);
    if (gpu.alphaBlend) {
        Q6H_LOGI("Q11.5 BLEND STATE: ref=%08X model=%s src=%u dst=%u noLighting=%d",
                 gpu.refFormId, cpu.placement.modelPath.c_str(),
                 static_cast<unsigned>(gpu.alphaSourceBlend),
                 static_cast<unsigned>(gpu.alphaDestBlend),
                 cpu.mesh.noLighting ? 1 : 0);
    }
    gpu.noLighting = cpu.mesh.noLighting;
    gpu.noLightingFalloff =
        cpu.mesh.noLightingFalloff && !cpu.mesh.diffuseTexturePath.empty();
    if (cpu.mesh.noLightingFalloff && cpu.mesh.diffuseTexturePath.empty()) {
        Q6H_LOGI("Q11.9 NOLIGHT FALLOFF SKIP: ref=%08X model=%s reason=textureless",
                 gpu.refFormId, cpu.placement.modelPath.c_str());
    }
    for (int q1160i = 0; q1160i < 4; ++q1160i) gpu.noLightingFalloffParams[q1160i] = cpu.mesh.noLightingFalloffParams[q1160i];
    gpu.stencilDrawModePresent = cpu.mesh.stencilDrawModePresent;
    gpu.stencilDrawMode = cpu.mesh.stencilDrawMode;
    gpu.decalQ1170 = (cpu.mesh.shaderFlags1 & 0x04000000u) != 0u;
    if (gpu.decalQ1170) {
        Q6H_LOGI("Q11.7 DECAL BIAS: ref=%08X model=%s shaderFlags1=%08X",
                 gpu.refFormId, cpu.placement.modelPath.c_str(), cpu.mesh.shaderFlags1);
    }
    if (gpu.noLightingFalloff) {
        Q6H_LOGI("Q11.6 NOLIGHT FALLOFF: ref=%08X model=%s angle=(%.4f %.4f) opacity=(%.4f %.4f)",
                 gpu.refFormId, cpu.placement.modelPath.c_str(),
                 gpu.noLightingFalloffParams[0], gpu.noLightingFalloffParams[1],
                 gpu.noLightingFalloffParams[2], gpu.noLightingFalloffParams[3]);
    }
    if (gpu.stencilDrawModePresent) {
        Q6H_LOGI("Q11.6 STENCIL DRAW: ref=%08X model=%s mode=%u",
                 gpu.refFormId, cpu.placement.modelPath.c_str(),
                 static_cast<unsigned>(gpu.stencilDrawMode));
    }
    const bool q1120HasVertexColorStream =
        cpu.mesh.vertexColors.size() == vertexCount * 4u;

    // Q20.4b Fallout3.exe PPLighting rule:
    // Toggles.x is driven by the geometry's vertex-colour stream presence,
    // not BSShaderPPLightingProperty shaderFlags2 bit 0x20.  This replaces
    // Q20.4a's Church-only trace override with the recovered engine rule.
    gpu.useVertexColor = q1120HasVertexColorStream;

    const bool q204bOldLitVertexColorGate =
        !cpu.mesh.noLighting &&
        (cpu.mesh.shaderFlags2 & 0x00000020u) != 0u;
    if (q1120HasVertexColorStream && !cpu.mesh.noLighting &&
        !q204bOldLitVertexColorGate) {
        // Diagnostic only: these are shapes Q20.4a and earlier incorrectly
        // forced to white even though Fallout3.exe enables Toggles.x.
        static uint32_t q204bRecoveredLitVcolorShapes = 0u;
        ++q204bRecoveredLitVcolorShapes;
        if (q204bRecoveredLitVcolorShapes <= 24u) {
            Q6H_LOGI(
                "Q20.4B EXE VCOLOR: ref=%08X model=%s stream=1 shaderFlags2=%08X oldGate=0 exeRule=1 recoveredIndex=%u",
                cpu.placement.refFormId, cpu.placement.modelPath.c_str(),
                cpu.mesh.shaderFlags2, q204bRecoveredLitVcolorShapes);
        } else if (q204bRecoveredLitVcolorShapes == 25u) {
            Q6H_LOGI("Q20.4B EXE VCOLOR: additional recovered lit shapes suppressed from log");
        }
    }

    const bool q1140TexturelessNoLightingOverlay =
        q1120HasVertexColorStream && cpu.mesh.noLighting &&
        cpu.mesh.diffuseTexturePath.empty() && cpu.mesh.alphaBlend;
    gpu.useVertexAlpha =
        gpu.useVertexColor &&
        (((cpu.mesh.shaderFlags1 & 0x00000008u) != 0u) ||
         q1140TexturelessNoLightingOverlay);
    if (q1140TexturelessNoLightingOverlay) {
        float q1140MinAlpha = 1.0f;
        float q1140MaxAlpha = 0.0f;
        for (size_t q1140i = 3u; q1140i < cpu.mesh.vertexColors.size(); q1140i += 4u) {
            q1140MinAlpha = std::min(q1140MinAlpha, cpu.mesh.vertexColors[q1140i]);
            q1140MaxAlpha = std::max(q1140MaxAlpha, cpu.mesh.vertexColors[q1140i]);
        }
        Q6H_LOGI("Q11.4 OVERLAY ALPHA: ref=%08X model=%s min=%.3f max=%.3f applied=1",
                 gpu.refFormId, cpu.placement.modelPath.c_str(),
                 q1140MinAlpha, q1140MaxAlpha);
    }
    gpu.specularEnabled = !gpu.noLighting && (cpu.mesh.shaderFlags1 & 0x00000001u) != 0u;
    for (int i = 0; i < 3; ++i) { gpu.specularColor[i] = cpu.mesh.specularColor[i]; gpu.emissiveColor[i] = cpu.mesh.emissiveColor[i]; }
    gpu.emissiveMult = std::max(0.0f, cpu.mesh.emissiveMult);
    gpu.environmentMapScaleQ2050 = std::max(0.0f, cpu.mesh.environmentMapScale);
    gpu.externalEmittanceFlagQ1380 =
        (cpu.mesh.shaderFlags1 & fo3emittance::EXTERNAL_EMITTANCE_SHADER_FLAG) != 0u;
    if (gpu.externalEmittanceFlagQ1380) {
        ++gQ1380ExternalFlagShapes;
        Fo3ExternalEmittance q1380;
        if (TryResolvePublishedFo3ExternalEmittanceQ2220(
                gQ2220UploadWorldspace,cpu.placement.refFormId,q1380)) {
            gpu.externalEmittanceEnabledQ1380 = true;
            gpu.externalEmittanceRegionQ1380 = q1380.regionDriven;
            gpu.externalEmittanceFormIdQ1380 = q1380.emittanceFormId;
            for (int i = 0; i < 3; ++i) {
                gpu.externalEmittanceColorQ1380[i] = q1380.color[i];
            }
            ++gQ1380ExternalResolvedShapes;
            if (q1380.regionDriven) ++gQ1380ExternalRegionShapes;
            else ++gQ1380ExternalFixedShapes;
        }
    }
    // An open, hollow activator can surround a second usable reference.
    // Keep the rendered surface for picking in its current animated pose.
    if(cpu.q2401DoorAnimation && (cpu.placement.baseRecordType=="ACTI" || cpu.placement.baseRecordType=="FURN")){
        auto triangles=std::make_shared<std::vector<fo3interaction::Point>>();
        triangles->reserve(cpu.mesh.indices.size());
        for(auto index:cpu.mesh.indices){
            const auto& p=cpu.positionsGame[index];
            triangles->push_back({(p.x-centerX)/FO3_UNITS_PER_METRE,FLOOR_Y+(p.z-floorZ)/FO3_UNITS_PER_METRE,
                                  SCENE_FORWARD-(p.y-centerY)/FO3_UNITS_PER_METRE});
        }
        gpu.interactionTriangles=std::move(triangles);
    }
    if(cpu.placement.baseRecordType=="TERM"){
      const auto texture=TextureCacheKey(cpu.mesh.diffuseTexturePath,"");
      if(texture.find("screen")!=std::string::npos&&texture.find("glare")==std::string::npos){
        std::vector<fo3terminal::Point> points,normals;points.reserve(vertexCount);normals.reserve(vertexCount);
        for(size_t i=0;i<vertexCount;++i){const auto& p=cpu.positionsGame[i];const auto n=GameDirectionToOpenXr(cpu.normalsGame[i]);
          points.push_back({(p.x-centerX)/FO3_UNITS_PER_METRE,FLOOR_Y+(p.z-floorZ)/FO3_UNITS_PER_METRE,SCENE_FORWARD-(p.y-centerY)/FO3_UNITS_PER_METRE});
          normals.push_back({n.x,n.y,n.z});}
        const auto up=GameDirectionToOpenXr(ApplyEsmRotation({0,0,1},cpu.placement));
        const auto fallback=GameDirectionToOpenXr(ApplyEsmRotation({0,1,0},cpu.placement));
        auto screen=std::make_shared<fo3terminal::Surface>();if(screen->Build(points,cpu.mesh.indices,normals,{up.x,up.y,up.z},{fallback.x,fallback.y,fallback.z}))gpu.terminalScreen=std::move(screen);
      }
    }
    gpu.doorActivation=cpu.doorActivation;
    gpu.retainedSwitch=cpu.placement.retainedSwitch;
    gpu.refFormId = cpu.placement.refFormId;
    gpu.baseFormId = cpu.placement.baseFormId;
    gpu.editorId = cpu.placement.editorId;
    gpu.modelPath = cpu.placement.modelPath;
    const std::string q2025ModelLower =
        TextureCacheKey(cpu.placement.modelPath, "");
    if(q2025ModelLower == R"(textures\clutter\junk\tirepile02.nif)")gpu.sceneryProbeGroup=1;
    if(q2025ModelLower == R"(textures\clutter\sandbag\sandbag_straight01.nif)")gpu.sceneryProbeGroup=2;
    gpu.q2025LandscapeRock =
        q2025ModelLower.find("landscape\\rocks\\") != std::string::npos;
    const uint32_t q2025LodFlags =
        cpu.placement.referenceRecordFlags |
        cpu.placement.baseRecordFlags;
    gpu.q2025VisibleWhenDistant =
        (q2025LodFlags & Q2025_FLAG_VISIBLE_WHEN_DISTANT) != 0u;
    gpu.q2025HighPriorityLod =
        (cpu.placement.referenceRecordFlags &
         Q2025_FLAG_HIGH_PRIORITY_LOD) != 0u;
    gpu.q2016ShapeIndex = cpu.q2016ShapeIndex;
    gpu.mergedExtraShapes = cpu.mergedExtraShapes;
    gpu.q2401DoorAnimation=cpu.q2401DoorAnimation;
    gpu.scriptAnimated=bool(cpu.q2401DoorAnimation)&&cpu.placement.baseRecordType!="DOOR";
    gpu.q2401AnimationBone=cpu.q2401AnimationBone;
    if(gpu.scriptAnimated&&fo3appearance::SameModel(gpu.modelPath,"Terminals/GeneProjectorAnim01.NIF")&&
       fo3appearance::SameModel(cpu.mesh.shapeName,"Sphere01:0")&&!cpu.mesh.texcoords.empty()){
        gpu.geneScreen=true;
        gpu.geneUv={1,1,0,0};
        for(size_t i=0;i+1<cpu.mesh.texcoords.size();i+=2){
            gpu.geneUv[0]=std::min(gpu.geneUv[0],cpu.mesh.texcoords[i]);
            gpu.geneUv[1]=std::min(gpu.geneUv[1],cpu.mesh.texcoords[i+1]);
            gpu.geneUv[2]=std::max(gpu.geneUv[2],cpu.mesh.texcoords[i]);
            gpu.geneUv[3]=std::max(gpu.geneUv[3],cpu.mesh.texcoords[i+1]);
        }
    }
    if(gpu.q2401DoorAnimation){
        for(int bone=gpu.q2401AnimationBone;bone>=0;bone=gpu.q2401DoorAnimation->hierarchy.bones[size_t(bone)].parent)
            gpu.scriptVisible=gpu.scriptVisible&&gpu.q2401DoorAnimation->hierarchy.bones[size_t(bone)].visible;
    }
    Q2016BuildPlacementMatrix(
        cpu.placement, centerX, centerY, floorZ,
        gpu.q2016PlacementMatrix);
    gpu.q1970GridX = cpu.placement.hasExteriorGrid
        ? cpu.placement.gridX
        : static_cast<int32_t>(std::floor(cpu.placement.x / Q1890_EXTERIOR_CELL_SIZE));
    gpu.q1970GridY = cpu.placement.hasExteriorGrid
        ? cpu.placement.gridY
        : static_cast<int32_t>(std::floor(cpu.placement.y / Q1890_EXTERIOR_CELL_SIZE));
    gpu.modelStage=cpu.placement.modelStage;
    gpu.rigidBody=cpu.rigidBody;
    if(cpu.placement.modelStage>=0&&cpu.rigidBody&&cpu.mesh.destructionBody!=UINT32_MAX)
        gpu.fragmentId=(uint64_t{1}<<61)|(uint64_t(cpu.placement.refFormId)<<20)|cpu.mesh.destructionBody;
    if(cpu.rigidBody){const auto c=cpu.rigidBody->centerGame;gpu.rigidCenter={(c.x-centerX)/FO3_UNITS_PER_METRE,FLOOR_Y+(c.z-floorZ)/FO3_UNITS_PER_METRE,SCENE_FORWARD-(c.y-centerY)/FO3_UNITS_PER_METRE};}
    gpu.baseRecordType = cpu.placement.baseRecordType;
    gpu.q220LooseObject =
        cpu.placement.refFormId != 0u &&
        (Q220IsLooseRecordType(gpu.baseRecordType)||(gpu.baseRecordType=="MSTT"&&gpu.rigidBody));
    gpu.q223PlacementScale = cpu.placement.scale;
    if (gpu.q220LooseObject) {
        static std::unordered_set<uint32_t> q220LoggedRefs;
        if (q220LoggedRefs.insert(gpu.refFormId).second) {
            Q6H_LOGI("Q22.5 LOOSE CANDIDATE: ref=%08X base=%08X type=%s edid=%s model=%s",
                     gpu.refFormId, gpu.baseFormId,
                     gpu.baseRecordType.c_str(),
                     gpu.editorId.empty() ? "<none>" : gpu.editorId.c_str(),
                     gpu.modelPath.c_str());
        }
    }
    if (gpu.baseRecordType == "DOOR") {
        const bool q1920WastelandExterior =
            gExteriorWorldspaceQ1890 == 0x0000003Cu &&
            (cpu.placement.hasExteriorGrid ||
             cpu.placement.persistentExteriorRef);
        ResolveDoorTeleportCachedQ1698(
            gpu.refFormId, q1920WastelandExterior, gpu.teleport);
        gpu.q2400SwingDoor = !gpu.teleport.valid;
        if (gpu.teleport.valid && !gFo3ResidentTextureUpload) {
            CacheFo3DoorPromptQ1840(gpu.refFormId,
                                    cpu.placement.baseFormId,
                                    gpu.teleport);
        }
    }
    gpu.minX = objectMinimum.x; gpu.maxX = objectMaximum.x;
    gpu.minY = objectMinimum.y; gpu.maxY = objectMaximum.y;
    gpu.minZ = objectMinimum.z; gpu.maxZ = objectMaximum.z;

    constexpr size_t Q1580_MAX_NORMAL_SAMPLES = 64u;
    const size_t q1580IndexCount = cpu.mesh.indices.size();
    const size_t q1580Wanted = std::min(Q1580_MAX_NORMAL_SAMPLES, q1580IndexCount);
    gpu.q1580NormalSamples.reserve(q1580Wanted);
    for (size_t q1580Sample = 0; q1580Sample < q1580Wanted; ++q1580Sample) {
        const size_t q1580StreamPos =
            (q1580Sample * q1580IndexCount) / std::max<size_t>(q1580Wanted, 1u);
        if (q1580StreamPos >= q1580IndexCount) continue;
        const uint32_t q1580Index = cpu.mesh.indices[q1580StreamPos];
        if (q1580Index >= cpu.normalsGame.size()) continue;
        gpu.q1580NormalSamples.push_back(
            GameDirectionToOpenXr(cpu.normalsGame[q1580Index]));
    }

    std::string q1230ModelLower = cpu.placement.modelPath;
    for (char& q1230Ch : q1230ModelLower) {
        if (q1230Ch == '/') q1230Ch = '\\';
        q1230Ch = static_cast<char>(std::tolower(static_cast<unsigned char>(q1230Ch)));
    }
    const bool q1230MeshTarget =
        q1230ModelLower.find("megatonbrasslanternsign") != std::string::npos ||
        q1230ModelLower.find("megatonchurchofatom") != std::string::npos;
    if (q1230MeshTarget) {
        Q6H_LOGI("Q12.3 MESH: ref=%08X EDID=%s model=%s verts=%zu tris=%zu diffuse=%s normal=%s glow=%s noLighting=%d flags1=%08X flags2=%08X alphaBlend=%d src=%u dst=%u alphaTest=%d threshold=%.4f matAlpha=%.4f useVC=%d useVA=%d specEnabled=%d spec=(%.4f %.4f %.4f) emissive=(%.4f %.4f %.4f) emissiveMult=%.4f gloss=%.4f envScale=%.4f",
                 gpu.refFormId,
                 cpu.placement.editorId.empty() ? "<none>" : cpu.placement.editorId.c_str(),
                 cpu.placement.modelPath.c_str(), vertexCount, cpu.mesh.indices.size() / 3u,
                 cpu.mesh.diffuseTexturePath.empty() ? "<none>" : cpu.mesh.diffuseTexturePath.c_str(),
                 cpu.mesh.normalTexturePath.empty() ? "<none>" : cpu.mesh.normalTexturePath.c_str(),
                 cpu.mesh.glowTexturePath.empty() ? "<none>" : cpu.mesh.glowTexturePath.c_str(),
                 cpu.mesh.noLighting ? 1 : 0, cpu.mesh.shaderFlags1, cpu.mesh.shaderFlags2,
                 cpu.mesh.alphaBlend ? 1 : 0,
                 static_cast<unsigned>(cpu.mesh.alphaSourceBlend),
                 static_cast<unsigned>(cpu.mesh.alphaDestBlend),
                 cpu.mesh.alphaTest ? 1 : 0, cpu.mesh.alphaThreshold, cpu.mesh.alpha,
                 gpu.useVertexColor ? 1 : 0, gpu.useVertexAlpha ? 1 : 0,
                 gpu.specularEnabled ? 1 : 0,
                 cpu.mesh.specularColor[0], cpu.mesh.specularColor[1], cpu.mesh.specularColor[2],
                 cpu.mesh.emissiveColor[0], cpu.mesh.emissiveColor[1], cpu.mesh.emissiveColor[2],
                 cpu.mesh.emissiveMult, cpu.mesh.glossiness, cpu.mesh.environmentMapScale);

        if (cpu.mesh.texcoords.size() >= 2u) {
            float q1230MinU = cpu.mesh.texcoords[0], q1230MaxU = cpu.mesh.texcoords[0];
            float q1230MinV = cpu.mesh.texcoords[1], q1230MaxV = cpu.mesh.texcoords[1];
            double q1230SumU = 0.0, q1230SumV = 0.0;
            const size_t q1230UvCount = cpu.mesh.texcoords.size() / 2u;
            for (size_t q1230I = 0u; q1230I < q1230UvCount; ++q1230I) {
                const float q1230U = cpu.mesh.texcoords[q1230I * 2u];
                const float q1230V = cpu.mesh.texcoords[q1230I * 2u + 1u];
                if (q1230U < q1230MinU) q1230MinU = q1230U;
                if (q1230U > q1230MaxU) q1230MaxU = q1230U;
                if (q1230V < q1230MinV) q1230MinV = q1230V;
                if (q1230V > q1230MaxV) q1230MaxV = q1230V;
                q1230SumU += q1230U;
                q1230SumV += q1230V;
            }
            Q6H_LOGI("Q12.3 UV: ref=%08X model=%s tris=%zu count=%zu min=(%.5f %.5f) max=(%.5f %.5f) avg=(%.5f %.5f)",
                     gpu.refFormId, cpu.placement.modelPath.c_str(), cpu.mesh.indices.size() / 3u,
                     q1230UvCount, q1230MinU, q1230MinV, q1230MaxU, q1230MaxV,
                     static_cast<float>(q1230SumU / static_cast<double>(q1230UvCount)),
                     static_cast<float>(q1230SumV / static_cast<double>(q1230UvCount)));
        }

        if (cpu.mesh.vertexColors.size() >= 4u) {
            float q1230MinC[4]{cpu.mesh.vertexColors[0], cpu.mesh.vertexColors[1],
                               cpu.mesh.vertexColors[2], cpu.mesh.vertexColors[3]};
            float q1230MaxC[4]{q1230MinC[0], q1230MinC[1], q1230MinC[2], q1230MinC[3]};
            double q1230SumC[4]{0.0, 0.0, 0.0, 0.0};
            const size_t q1230ColorCount = cpu.mesh.vertexColors.size() / 4u;
            for (size_t q1230I = 0u; q1230I < q1230ColorCount; ++q1230I) {
                for (size_t q1230C = 0u; q1230C < 4u; ++q1230C) {
                    const float q1230V = cpu.mesh.vertexColors[q1230I * 4u + q1230C];
                    if (q1230V < q1230MinC[q1230C]) q1230MinC[q1230C] = q1230V;
                    if (q1230V > q1230MaxC[q1230C]) q1230MaxC[q1230C] = q1230V;
                    q1230SumC[q1230C] += q1230V;
                }
            }
            Q6H_LOGI("Q12.3 VCOLOR: ref=%08X model=%s tris=%zu count=%zu min=(%.4f %.4f %.4f %.4f) max=(%.4f %.4f %.4f %.4f) avg=(%.4f %.4f %.4f %.4f)",
                     gpu.refFormId, cpu.placement.modelPath.c_str(), cpu.mesh.indices.size() / 3u,
                     q1230ColorCount,
                     q1230MinC[0], q1230MinC[1], q1230MinC[2], q1230MinC[3],
                     q1230MaxC[0], q1230MaxC[1], q1230MaxC[2], q1230MaxC[3],
                     static_cast<float>(q1230SumC[0] / static_cast<double>(q1230ColorCount)),
                     static_cast<float>(q1230SumC[1] / static_cast<double>(q1230ColorCount)),
                     static_cast<float>(q1230SumC[2] / static_cast<double>(q1230ColorCount)),
                     static_cast<float>(q1230SumC[3] / static_cast<double>(q1230ColorCount)));
        } else {
            Q6H_LOGI("Q12.3 VCOLOR: ref=%08X model=%s tris=%zu count=0",
                     gpu.refFormId, cpu.placement.modelPath.c_str(), cpu.mesh.indices.size() / 3u);
        }
    }

    const bool q1110NoLightingVertexColorOnly =
        cpu.mesh.noLighting &&
        cpu.mesh.diffuseTexturePath.empty() &&
        cpu.mesh.vertexColors.size() == vertexCount * 4u;
    if (q1110NoLightingVertexColorOnly) {
        if (!UploadTexture(cpu.mesh.diffuseTexturePath, {255u, 255u, 255u, 255u},
                           gpu.diffuse, gpu.realDiffuse,
                           "DIFFUSE_NOLIGHT_VCOLOR", gpu.refFormId)) return false;
        Q6H_LOGI("Q11.1 NOLIGHT VCOLOR: ref=%08X model=%s vertices=%zu diffuse=<white-neutral>",
                 gpu.refFormId, cpu.placement.modelPath.c_str(), vertexCount);
    } else {
        if (!UploadTexture(cpu.mesh.diffuseTexturePath, {190u, 170u, 135u, 255u},
                           gpu.diffuse, gpu.realDiffuse, "DIFFUSE", gpu.refFormId)) return false;
    }
    if (!UploadTexture(cpu.mesh.normalTexturePath, {128u, 128u, 255u, 0u},
                       gpu.normal, gpu.realNormal, "NORMAL", gpu.refFormId)) return false;
    if (!UploadTexture(cpu.mesh.glowTexturePath, {0u, 0u, 0u, 255u},
                       gpu.glow, gpu.realGlow, "GLOW", gpu.refFormId)) return false;
    if (!cpu.mesh.environmentCubeTexturePath.empty()) {
        ++gEnvironmentCandidatesQ205A;
    }
    if (!UploadTexture(cpu.mesh.environmentMaskTexturePath,
                       {255u, 255u, 255u, 255u},
                       gpu.environmentMask, gpu.realEnvironmentMask,
                       "ENV_MASK", gpu.refFormId)) return false;
    if (!cpu.mesh.environmentMaskTexturePath.empty() && !gpu.realEnvironmentMask) {
        ++gEnvironmentMaskFailuresQ205A;
    }
    if (!UploadCubeTextureQ2050(cpu.mesh.environmentCubeTexturePath,
                                gpu.environmentCube,
                                gpu.realEnvironmentCube,
                                "ENV_CUBE", gpu.refFormId)) return false;
    gpu.environmentEnabledQ2050 =
        !gpu.noLighting && gpu.realNormal && gpu.realEnvironmentCube &&
        gpu.environmentMapScaleQ2050 > 0.0f;
    if (gpu.environmentEnabledQ2050) {
        ++gEnvironmentEnabledMaterialsQ205A;
    }
    if (gpu.environmentEnabledQ2050) {
        Q6H_LOGI("Q20.5 ENV MATERIAL: ref=%08X model=%s cube=%s mask=%s customMask=%d scale=%.4f vertexColor=%d pcPass=SLS2057/2058 blend=ONE+ONE depth=EQUAL fadeScalar=neutral-until-recovered",
                 gpu.refFormId, gpu.modelPath.c_str(),
                 cpu.mesh.environmentCubeTexturePath.c_str(),
                 cpu.mesh.environmentMaskTexturePath.empty() ? "<normal-alpha>" :
                     cpu.mesh.environmentMaskTexturePath.c_str(),
                 gpu.realEnvironmentMask ? 1 : 0,
                 gpu.environmentMapScaleQ2050,
                 gpu.useVertexColor ? 1 : 0);
    }

    gpu.q236Indexed=q236Indexed;
    const auto& imageCache=gFo3ResidentTextureUpload ? gFo3ResidentTextureUpload->images : gTextureCache;
    const bool fullAlpha=std::any_of(imageCache.begin(),imageCache.end(),[&](const auto& entry){
        return entry.second.id==gpu.diffuse && entry.second.opaque;
    });
    // Native object LOD carries its cutout atlas without NiAlphaProperty.
    // Keep explicit authored alpha states; otherwise use the existing material
    // cutoff (0.5 default) for the standalone cutout pass, not alpha blending.
    if(fo3lod::Cutout(cpu.q237ImmutableNativeLod,cpu.mesh.shaderFlags2,
                     cpu.mesh.alphaPropertyPresent,gpu.realDiffuse,fullAlpha)){
        gpu.alphaTest=true;
    }
    if(!gpu.nonvisualResident && fullAlpha && !gpu.alphaBlend && !gpu.alphaTest && !gpu.useVertexAlpha &&
       !gpu.noLightingFalloff && !gpu.decalQ1170 && gpu.zBufferWriteQ1200 &&
       gpu.zBufferTestQ1200 && !cpu.occluders.empty())
        gpu.occluders=std::make_shared<const std::vector<fo3occ::Surface>>(std::move(cpu.occluders));
    gpu.q236UniqueVertices=static_cast<GLsizei>(q1960ExpandedFloatCount/FLOATS_PER_VERTEX);
    // Preserve triangle-corner count semantics for all existing metrics.
    gpu.vertexCount=q236Indexed?static_cast<GLsizei>(cpu.mesh.indices.size()):gpu.q236UniqueVertices;
    gpu.q2017SharedCandidate = Q2017CanShareGeometry(gpu,cpu.placement.hasExteriorGrid && cpu.placement.modelStage<0);
    gpu.q2017SharedMeshKey = gpu.q2017SharedCandidate
        ? Q2017SharedMeshKey(gpu) : 0u;

#ifdef FQ_ENABLE_VULKAN
    auto geometryLevels=std::move(cpu.geometryLevels);
#endif
    const bool q2017Reused =
        gpu.q2017SharedCandidate && Q2017TryReuseSharedGeometry(gpu);
    if (!q2017Reused) {
        glGenVertexArrays(1, &gpu.vao);
        glBindVertexArray(gpu.vao);
        glGenBuffers(1, &gpu.vbo);
        glBindBuffer(GL_ARRAY_BUFFER, gpu.vbo);
        // VAO holds EBO binding across the Q19 sliced vertex upload.
        if(q236Indexed){
            glGenBuffers(1,&gpu.q236IndexBuffer);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,gpu.q236IndexBuffer);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                static_cast<GLsizeiptr>(cpu.mesh.indices.size()*sizeof(uint32_t)),
                cpu.mesh.indices.data(),GL_STATIC_DRAW);
        }
        const GLsizeiptr q1960VboBytes =
            static_cast<GLsizeiptr>(
                q1960ExpandedFloatCount * sizeof(float));
#ifdef FQ_ENABLE_VULKAN
        fqvk::Mesh(gpu.vao,expanded.data(),q1960ExpandedFloatCount/FLOATS_PER_VERTEX,
                   FLOATS_PER_VERTEX,q236Indexed?cpu.mesh.indices.data():nullptr,
                   q236Indexed?cpu.mesh.indices.size():0u,
                   !gpu.alphaTest&&!gpu.alphaBlend&&!gpu.decalQ1170&&gpu.zBufferTestQ1200&&gpu.zBufferWriteQ1200);
        if(!gpu.alphaTest&&!gpu.decalQ1170)fqvk::Detail(gpu.vao,geometryLevels);
#endif
        if (gQ1960CaptureVboQ19 && gQ1960CapturedVboVerticesQ19) {
            *gQ1960CapturedVboVerticesQ19 = std::move(expanded);
            glBufferData(GL_ARRAY_BUFFER, q1960VboBytes,
                         nullptr, GL_STATIC_DRAW);
        } else {
            glBufferData(GL_ARRAY_BUFFER, q1960VboBytes,
                         expanded.data(), GL_STATIC_DRAW);
        }

        constexpr GLsizei stride =
            static_cast<GLsizei>(
                FLOATS_PER_VERTEX * sizeof(float));
        glVertexAttribPointer(
            0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(
            1, 3, GL_FLOAT, GL_FALSE, stride,
            reinterpret_cast<const void*>(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(
            2, 3, GL_FLOAT, GL_FALSE, stride,
            reinterpret_cast<const void*>(6 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(
            3, 3, GL_FLOAT, GL_FALSE, stride,
            reinterpret_cast<const void*>(9 * sizeof(float)));
        glEnableVertexAttribArray(3);
        glVertexAttribPointer(
            4, 2, GL_FLOAT, GL_FALSE, stride,
            reinterpret_cast<const void*>(12 * sizeof(float)));
        glEnableVertexAttribArray(4);
        glVertexAttribPointer(
            5, 4, GL_FLOAT, GL_FALSE, stride,
            reinterpret_cast<const void*>(14 * sizeof(float)));
        glEnableVertexAttribArray(5);
        glBindVertexArray(0);

        // Synchronous/non-Q19 callers have already filled the VBO.
        // Q19 publishes after its chunked glBufferSubData completes.
        if (!gQ1960CaptureVboQ19) {
            Q2017PublishSharedGeometry(gpu);
        }
    } else if (gQ1960CapturedVboVerticesQ19) {
        gQ1960CapturedVboVerticesQ19->clear();
    }

    // Same NIF path + shape index means identical authored vertex/material
    // content. Include render-state handles as a collision-resistant guard.
    uint64_t q2016Hash =
        static_cast<uint64_t>(std::hash<std::string>{}(gpu.modelPath));
    auto q2016Mix = [&](uint64_t value) {
        q2016Hash ^= value + 0x9e3779b97f4a7c15ULL +
                     (q2016Hash << 6u) + (q2016Hash >> 2u);
    };
    q2016Mix(gpu.q2016ShapeIndex);
    if(gpu.mergedExtraShapes)q2016Mix(gpu.mergedExtraShapes);
    q2016Mix(static_cast<uint64_t>(gpu.vertexCount));
    q2016Mix(static_cast<uint64_t>(gpu.q236Indexed));
    q2016Mix(static_cast<uint64_t>(gpu.q236UniqueVertices));
    q2016Mix(static_cast<uint64_t>(gpu.diffuse));
    q2016Mix(static_cast<uint64_t>(gpu.normal));
    q2016Mix(static_cast<uint64_t>(gpu.glow));
    q2016Mix(static_cast<uint64_t>(gpu.environmentCube));
    q2016Mix(static_cast<uint64_t>(gpu.environmentMask));
    q2016Mix(static_cast<uint64_t>(gpu.alphaTest));
    q2016Mix(static_cast<uint64_t>(gpu.zBufferTestQ1200) << 1u |
             static_cast<uint64_t>(gpu.zBufferWriteQ1200));
    q2016Mix(static_cast<uint64_t>(gpu.stencilDrawModePresent) << 8u |
             static_cast<uint64_t>(gpu.stencilDrawMode));
    gpu.q2016BatchKey = q2016Hash == 0u ? 1u : q2016Hash;

    if (glGetError() != GL_NO_ERROR) return false;

    if (!gExteriorStreamingActiveQ1890) Q6H_LOGI("Q6H GPU OBJECT READY: ref=%08X EDID=%s model=%s triangles=%d diffuse=%s normal=%s alphaBlend=%d alphaTest=%d alpha=%.2f threshold=%.2f",
             gpu.refFormId, gpu.editorId.empty() ? "<none>" : gpu.editorId.c_str(),
             gpu.modelPath.c_str(), gpu.vertexCount / 3,
             gpu.realDiffuse ? "REAL" : "FALLBACK",
             gpu.realNormal ? "REAL" : "FALLBACK",
             gpu.alphaBlend ? 1 : 0, gpu.alphaTest ? 1 : 0,
             gpu.materialAlpha, gpu.alphaThreshold);
    return true;
}

struct Q1050V3 { float x, y, z; };

Q1050V3 Q1050Sub(Q1050V3 a, Q1050V3 b) { return {a.x-b.x, a.y-b.y, a.z-b.z}; }
float Q1050Dot(Q1050V3 a, Q1050V3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
Q1050V3 Q1050Cross(Q1050V3 a, Q1050V3 b) {
    return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}
Q1050V3 Q1050Norm(Q1050V3 v) {
    const float l = std::sqrt(Q1050Dot(v,v));
    if (l < 1e-6f) return {0.0f,1.0f,0.0f};
    return {v.x/l,v.y/l,v.z/l};
}
void Q1050Mul(const float a[16], const float b[16], float out[16]) {
    float r[16]{};
    for (int c=0;c<4;++c) for (int row=0;row<4;++row) {
        for (int k=0;k<4;++k) r[c*4+row] += a[k*4+row] * b[c*4+k];
    }
    std::copy(r,r+16,out);
}
void Q1050LookAt(Q1050V3 eye, Q1050V3 center, Q1050V3 up, float out[16]) {
    const Q1050V3 f = Q1050Norm(Q1050Sub(center,eye));
    Q1050V3 s = Q1050Norm(Q1050Cross(f,up));
    if (std::fabs(Q1050Dot(s,s)) < 1e-5f) s = {1.0f,0.0f,0.0f};
    const Q1050V3 u = Q1050Cross(s,f);
    const float m[16]{
        s.x,u.x,-f.x,0.0f,
        s.y,u.y,-f.y,0.0f,
        s.z,u.z,-f.z,0.0f,
        -Q1050Dot(s,eye),-Q1050Dot(u,eye),Q1050Dot(f,eye),1.0f
    };
    std::copy(m,m+16,out);
}
void Q1050Ortho(float halfSpan, float nearZ, float farZ, float out[16]) {
    std::fill(out,out+16,0.0f);
    out[0] = 1.0f/halfSpan;
    out[5] = 1.0f/halfSpan;
    out[10] = -2.0f/(farZ-nearZ);
    out[14] = -(farZ+nearZ)/(farZ-nearZ);
    out[15] = 1.0f;
}
void Q1050BuildLightMvp(float out[16]) {
    const Fo3Environment& env = GetFo3RenderEnvironment();
    Q1050V3 sun = Q1050Norm({env.sunDirection[0],env.sunDirection[1],env.sunDirection[2]});
    Q1050V3 center{gFo3EyePosition[0], gFo3EyePosition[1] + 4.0f, gFo3EyePosition[2]};
    Q1050V3 eye{center.x + sun.x*80.0f, center.y + sun.y*80.0f, center.z + sun.z*80.0f};
    Q1050V3 up = std::fabs(sun.y) > 0.92f ? Q1050V3{0.0f,0.0f,1.0f} : Q1050V3{0.0f,1.0f,0.0f};
    float view[16], projection[16];
    Q1050LookAt(eye,center,up,view);
    Q1050Ortho(58.0f,1.0f,180.0f,projection);
    Q1050Mul(projection,view,out);
}

bool Q1050CreateShadowResources() {
    if (gShadowFboQ1050 && gShadowDepthQ1050 && gShadowProgramQ1050) return true;

    static const char* vsSource = R"(
        #version 300 es
        layout(location=0) in vec3 aPosition;
        layout(location=4) in vec2 aUv;
        uniform mat4 uMvp;
        out vec2 vUv;
        void main(){ vUv=aUv; gl_Position=uMvp*vec4(aPosition,1.0); }
    )";
    static const char* fsSource = R"(
        #version 300 es
        precision mediump float;
        in vec2 vUv;
        uniform sampler2D uDiffuse;
        uniform float uAlphaTest;
        uniform float uAlphaThreshold;
        void main(){
            if (uAlphaTest > 0.5 && texture(uDiffuse,vUv).a < uAlphaThreshold) discard;
        }
    )";
    GLuint vs = CompileQ6HShader(GL_VERTEX_SHADER,vsSource);
    GLuint fs = CompileQ6HShader(GL_FRAGMENT_SHADER,fsSource);
    if (!vs || !fs) return false;
    gShadowProgramQ1050 = glCreateProgram();
    glAttachShader(gShadowProgramQ1050,vs);
    glAttachShader(gShadowProgramQ1050,fs);
    glLinkProgram(gShadowProgramQ1050);
    glDeleteShader(vs); glDeleteShader(fs);
    GLint linked=GL_FALSE; glGetProgramiv(gShadowProgramQ1050,GL_LINK_STATUS,&linked);
    if (linked != GL_TRUE) {
        char log[1024]{}; glGetProgramInfoLog(gShadowProgramQ1050,sizeof(log),nullptr,log);
        Q6H_LOGE("Q10.5 SHADOW FAILED: stage=program log=%s",log);
        glDeleteProgram(gShadowProgramQ1050); gShadowProgramQ1050=0; return false;
    }
    gShadowMvpLocationQ1050=glGetUniformLocation(gShadowProgramQ1050,"uMvp");
    gShadowDiffuseLocationQ1050=glGetUniformLocation(gShadowProgramQ1050,"uDiffuse");
    gShadowAlphaTestLocationQ1050=glGetUniformLocation(gShadowProgramQ1050,"uAlphaTest");
    gShadowAlphaThresholdLocationQ1050=glGetUniformLocation(gShadowProgramQ1050,"uAlphaThreshold");

    GLint previousFbo=0, previousTex=0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING,&previousFbo);
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&previousTex);
    glGenTextures(1,&gShadowDepthQ1050);
    glBindTexture(GL_TEXTURE_2D,gShadowDepthQ1050);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,Q1050_SHADOW_SIZE,Q1050_SHADOW_SIZE,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
    glGenFramebuffers(1,&gShadowFboQ1050);
    glBindFramebuffer(GL_FRAMEBUFFER,gShadowFboQ1050);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,gShadowDepthQ1050,0);
    const GLenum none=GL_NONE;
    glDrawBuffers(1,&none);
    glReadBuffer(GL_NONE);
    const GLenum status=glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_FRAMEBUFFER,static_cast<GLuint>(previousFbo));
    glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(previousTex));
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        Q6H_LOGE("Q10.5 SHADOW FAILED: stage=fbo status=0x%X",status);
        return false;
    }
    Q6H_LOGI("Q10.5 SHADOW RESOURCES READY: size=%dx%d format=DEPTH24 footprint=116m stereoShared=1",Q1050_SHADOW_SIZE,Q1050_SHADOW_SIZE);
    return true;
}

bool Fo3WorldReferenceHidden(uint32_t reference);
bool Q1050UpdateSunShadow() {
    if (!gSceneReady || gObjects.empty()) return false;
    const Fo3Environment& env=GetFo3RenderEnvironment();
    if (!env.valid || !Q1050CreateShadowResources()) return false;
    const float dx=gFo3EyePosition[0]-gShadowLastEyeQ1050[0];
    const float dy=gFo3EyePosition[1]-gShadowLastEyeQ1050[1];
    const float dz=gFo3EyePosition[2]-gShadowLastEyeQ1050[2];
    const float sdx=env.sunDirection[0]-gShadowLastSunQ1050[0];
    const float sdy=env.sunDirection[1]-gShadowLastSunQ1050[1];
    const float sdz=env.sunDirection[2]-gShadowLastSunQ1050[2];
    if (gShadowReadyQ1050 && !gShadowDirtyQ1050 &&
        dx*dx+dy*dy+dz*dz < 0.0625f && sdx*sdx+sdy*sdy+sdz*sdz < 1e-6f) return true;

    Q1050BuildLightMvp(gLightMvpQ1050);
    GLint previousFbo=0, previousProgram=0, previousVao=0, previousViewport[4]{}, previousActiveTex=0, previousTex0=0;
    GLint previousDepthFunc=GL_LESS, previousCullFace=GL_BACK;
    GLboolean previousDepthMask=GL_TRUE;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING,&previousFbo);
    glGetIntegerv(GL_CURRENT_PROGRAM,&previousProgram);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&previousVao);
    glGetIntegerv(GL_VIEWPORT,previousViewport);
    glGetIntegerv(GL_ACTIVE_TEXTURE,&previousActiveTex);
    glGetIntegerv(GL_DEPTH_FUNC,&previousDepthFunc);
    glGetIntegerv(GL_CULL_FACE_MODE,&previousCullFace);
    glGetBooleanv(GL_DEPTH_WRITEMASK,&previousDepthMask);
    const GLboolean depthWas=glIsEnabled(GL_DEPTH_TEST), blendWas=glIsEnabled(GL_BLEND), cullWas=glIsEnabled(GL_CULL_FACE), polyWas=glIsEnabled(GL_POLYGON_OFFSET_FILL);
    glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D,&previousTex0);

    glBindFramebuffer(GL_FRAMEBUFFER,gShadowFboQ1050);
    glViewport(0,0,Q1050_SHADOW_SIZE,Q1050_SHADOW_SIZE);
    glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LESS); glDepthMask(GL_TRUE);
    glDisable(GL_BLEND); glEnable(GL_CULL_FACE); glCullFace(GL_BACK);
    glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(1.5f,3.0f);
    glClearDepthf(1.0f); glClear(GL_DEPTH_BUFFER_BIT);
    glUseProgram(gShadowProgramQ1050);
    glUniformMatrix4fv(gShadowMvpLocationQ1050,1,GL_FALSE,gLightMvpQ1050);
    glUniform1i(gShadowDiffuseLocationQ1050,0);

    size_t staticCasters=0;
    for (const GpuObject& object:gObjects) {
        if (gExteriorWorldspaceQ1890 == 0x0000003Cu) {
            const int32_t q1970ShadowGridX = gQ1920LatestGridValid
                ? gQ1920LatestGridX : gExteriorWindowGridXQ1890;
            const int32_t q1970ShadowGridY = gQ1920LatestGridValid
                ? gQ1920LatestGridY : gExteriorWindowGridYQ1890;
            if (std::abs(object.q1970GridX - q1970ShadowGridX) > 1 ||
                std::abs(object.q1970GridY - q1970ShadowGridY) > 1) continue;
        }
        if (object.alphaBlend || !object.vao || object.vertexCount<=0 ||
            (object.retainedSwitch&&Fo3WorldReferenceHidden(object.refFormId))) continue;
        glUniform1f(gShadowAlphaTestLocationQ1050,object.alphaTest?1.0f:0.0f);
        glUniform1f(gShadowAlphaThresholdLocationQ1050,object.alphaThreshold);
        glBindTexture(GL_TEXTURE_2D,object.diffuse);
        glBindVertexArray(object.vao);
        if(object.q236Indexed)glDrawElements(GL_TRIANGLES,object.vertexCount,GL_UNSIGNED_INT,nullptr);
        else glDrawArrays(GL_TRIANGLES,0,object.vertexCount);
        ++staticCasters;
    }
    RenderFo3TerrainShadowQ1050(gLightMvpQ1050,gShadowProgramQ1050,gShadowMvpLocationQ1050,gShadowAlphaTestLocationQ1050);

    glBindFramebuffer(GL_FRAMEBUFFER,static_cast<GLuint>(previousFbo));
    glViewport(previousViewport[0],previousViewport[1],previousViewport[2],previousViewport[3]);
    glUseProgram(static_cast<GLuint>(previousProgram));
    glBindVertexArray(static_cast<GLuint>(previousVao));
    glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(previousTex0));
    glActiveTexture(static_cast<GLenum>(previousActiveTex));
    glDepthFunc(static_cast<GLenum>(previousDepthFunc)); glDepthMask(previousDepthMask);
    glCullFace(static_cast<GLenum>(previousCullFace));
    if (depthWas) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
    if (blendWas) glEnable(GL_BLEND); else glDisable(GL_BLEND);
    if (cullWas) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
    if (polyWas) glEnable(GL_POLYGON_OFFSET_FILL); else glDisable(GL_POLYGON_OFFSET_FILL);

    std::copy(gFo3EyePosition,gFo3EyePosition+3,gShadowLastEyeQ1050);
    std::copy(env.sunDirection,env.sunDirection+3,gShadowLastSunQ1050);
    gShadowReadyQ1050=true; gShadowDirtyQ1050=false;
    SetFo3TerrainShadowQ1050(gShadowDepthQ1050,gLightMvpQ1050,true);
    static size_t updates=0; ++updates;
    if (updates<=8 || updates%40==0) Q6H_LOGI("Q10.5 SHADOW MAP: update=%zu staticCasters=%zu eye=(%.2f %.2f %.2f) footprint=116m",updates,staticCasters,gFo3EyePosition[0],gFo3EyePosition[1],gFo3EyePosition[2]);
    return true;
}

bool InitializeScene() {
    if (gSceneReady) return true;
    gFo3VisualPublication.Changed();

    std::vector<Fo3WorldPlacement> placements;
    if (!LoadMegatonPlayerHousePlacements(placements)) {
        Q6H_LOGE("Q6H FAILED: ESM returned no MegatonPlayerHouse model placements");
        return false;
    }

    float centroidX = 0.0f, centroidY = 0.0f, centroidZ = 0.0f;
    for (const auto& p : placements) {
        centroidX += p.x;
        centroidY += p.y;
        centroidZ += p.z;
    }
    centroidX /= static_cast<float>(placements.size());
    centroidY /= static_cast<float>(placements.size());
    centroidZ /= static_cast<float>(placements.size());

    Q6H_LOGI("Q6H CELL SOURCE: cell=000151E3 modelPlacements=%zu centroid=(%.1f %.1f %.1f) fullCell=1",
             placements.size(), centroidX, centroidY, centroidZ);

    std::vector<CpuObject> selected;
    selected.reserve(placements.size() * 2u);
    size_t attempts = 0;
    size_t selectedPlacements = 0;
    size_t filteredMarkersEffects = 0;
    size_t unsupportedPlacements = 0;
    std::unordered_map<std::string, size_t> attemptedTypes;
    std::unordered_map<std::string, size_t> renderedTypes;

    for (const Fo3WorldPlacement& placement : placements) {
        ++attempts;
        const std::string type = placement.baseRecordType.empty() ? "<none>" : placement.baseRecordType;
        ++attemptedTypes[type];

        if (Q74ShouldSkipPlacement(placement)) {
            ++filteredMarkersEffects;
            continue;
        }

        std::vector<CpuObject> parts;
        if (BuildCpuObjects(placement, parts)) {
            ++selectedPlacements;
            ++renderedTypes[type];
            for (CpuObject& part : parts) selected.push_back(std::move(part));
        } else {
            ++unsupportedPlacements;
        }
    }

    Q6H_LOGI("Q7.16 STATIC COVERAGE: esmModelPlacements=%zu attempted=%zu renderedPlacements=%zu drawShapes=%zu filteredMarkersEffects=%zu unsupported=%zu fullCell=1",
             placements.size(), attempts, selectedPlacements, selected.size(),
             filteredMarkersEffects, unsupportedPlacements);
    for (const auto& entry : attemptedTypes) {
        const auto rendered = renderedTypes.find(entry.first);
        const size_t renderedCount = rendered == renderedTypes.end() ? 0u : rendered->second;
        Q6H_LOGI("Q6H CELL TYPE: type=%s attempted=%zu rendered=%zu",
                 entry.first.c_str(), entry.second, renderedCount);
    }

    if (selected.size() < 2u) {
        Q6H_LOGE("Q6H FAILED: only %zu supported ESM-driven objects after %zu attempts",
                 selected.size(), attempts);
        return false;
    }

    Vec3 minimum{1e30f, 1e30f, 1e30f};
    Vec3 maximum{-1e30f, -1e30f, -1e30f};
    for (const CpuObject& object : selected) {
        for (const Vec3& p : object.positionsGame) {
            minimum.x = std::min(minimum.x, p.x);
            minimum.y = std::min(minimum.y, p.y);
            minimum.z = std::min(minimum.z, p.z);
            maximum.x = std::max(maximum.x, p.x);
            maximum.y = std::max(maximum.y, p.y);
            maximum.z = std::max(maximum.z, p.z);
        }
    }

    float structureMinX = 1e30f, structureMinY = 1e30f;
    float structureMaxX = -1e30f, structureMaxY = -1e30f;
    size_t structureShapes = 0;
    for (const CpuObject& object : selected) {
        const std::string& path = object.placement.modelPath;
        const bool architecture =
            path.find("Architecture\\Megaton\\interior\\ShackInteriors") != std::string::npos ||
            path.find("architecture\\megaton\\interior\\shackinteriors") != std::string::npos;
        if (!architecture) continue;
        structureMinX = std::min(structureMinX, object.placement.x);
        structureMaxX = std::max(structureMaxX, object.placement.x);
        structureMinY = std::min(structureMinY, object.placement.y);
        structureMaxY = std::max(structureMaxY, object.placement.y);
        ++structureShapes;
    }

    Fo3CellArrival q6kArrival;
    const bool q6kArrivalReady = LoadMegatonPlayerHouseArrival(q6kArrival) && q6kArrival.valid;
    const float fallbackCenterX = structureShapes > 0u
        ? (structureMinX + structureMaxX) * 0.5f
        : (minimum.x + maximum.x) * 0.5f;
    const float fallbackCenterY = structureShapes > 0u
        ? (structureMinY + structureMaxY) * 0.5f
        : (minimum.y + maximum.y) * 0.5f;

    const float centerX = q6kArrivalReady ? q6kArrival.x : fallbackCenterX;
    const float centerY = q6kArrivalReady ? q6kArrival.y : fallbackCenterY;
    const float floorZ = q6kArrivalReady ? q6kArrival.z : minimum.z;
    gSceneCenterXQ1730 = centerX;
    gSceneCenterYQ1730 = centerY;
    gSceneFloorZQ1730 = floorZ;
    Q6H_LOGI("Q6H SPAWN SEED: source=%s center=(%.2f %.2f) floorReferenceZ=%.2f structureShapes=%zu VRseed=(0,0) collisionValidation=pending",
             q6kArrivalReady ? "Fallout3.esm/XTEL" : "structure-fallback",
             centerX, centerY, floorZ, structureShapes);
    Q6H_LOGI("Q6H SCENE FRAME: selected=%zu attempts=%zu gameBounds=[%.1f %.1f %.1f]-[%.1f %.1f %.1f] sizeMetres=(%.2f %.2f %.2f) globalOffsetOnly=1",
             selected.size(), attempts,
             minimum.x, minimum.y, minimum.z,
             maximum.x, maximum.y, maximum.z,
             (maximum.x - minimum.x) / FO3_UNITS_PER_METRE,
             (maximum.y - minimum.y) / FO3_UNITS_PER_METRE,
             (maximum.z - minimum.z) / FO3_UNITS_PER_METRE);

    std::vector<Fo3WorldPlacement> q6hCollisionPlacements;
    q6hCollisionPlacements.reserve(selected.size());
    for (const CpuObject& object : selected) {
        q6hCollisionPlacements.push_back(object.placement);
    }
    const bool collisionReady = InitializeFo3CollisionOverlay(q6hCollisionPlacements,
                                                               centerX, centerY, floorZ,
                                                               SCENE_FORWARD, FLOOR_Y,
                                                               FO3_UNITS_PER_METRE);
    Q6H_LOGI("Q6H COLLISION WORLD: requestedRefs=%zu ready=%d safeSpawnValidation=firstFrame",
             q6hCollisionPlacements.size(), collisionReady ? 1 : 0);

    gProgram = CreateQ6HProgram();
#ifdef FQ_ENABLE_VULKAN
    fqvk::Program(gProgram,false);
#endif
    if (!gProgram) return false;
    gFastMaterialLocation = glGetUniformLocation(gProgram, "uFastMaterial");
    gActorSkinMode=glGetUniformLocation(gProgram,"uActorSkinMode");
    gActorPalette=glGetUniformLocation(gProgram,"uActorPalette");
    gMvpLocation = glGetUniformLocation(gProgram, "uMvp");
    gInstancingEnabledLocationQ2016 =
        glGetUniformLocation(gProgram, "uInstancingEnabledQ2016");
    gObjectTransformEnabledLocationQ2017 =
        glGetUniformLocation(gProgram, "uObjectTransformEnabledQ2017");
    gObjectTransformLocationQ2017 =
        glGetUniformLocation(gProgram, "uObjectTransformQ2017");
    gDiffuseLocation = glGetUniformLocation(gProgram, "uDiffuse");
    gNormalLocation = glGetUniformLocation(gProgram, "uNormalGloss");
    gGlossinessLocation = glGetUniformLocation(gProgram, "uGlossiness");
    gNormalStrengthLocation = glGetUniformLocation(gProgram, "uNormalStrength");
    gMaterialAlphaLocation = glGetUniformLocation(gProgram, "uMaterialAlpha");
    gScriptDiffuseRowULocation=glGetUniformLocation(gProgram,"uScriptDiffuseRowU");
    gScriptDiffuseRowVLocation=glGetUniformLocation(gProgram,"uScriptDiffuseRowV");
    gAlphaTestLocation = glGetUniformLocation(gProgram, "uAlphaTest");
    gWeaponHeadClearanceLocation = glGetUniformLocation(gProgram, "uWeaponHeadClearance");
    gAlphaThresholdLocation = glGetUniformLocation(gProgram, "uAlphaThreshold");
    gGlowLocationQ1020 = glGetUniformLocation(gProgram, "uGlow");
    gNoLightingLocationQ1020 = glGetUniformLocation(gProgram, "uNoLighting");
    gPipGain=glGetUniformLocation(gProgram,"uPipScreenGain");
    gNoLightingFalloffLocationQ1160 = glGetUniformLocation(gProgram, "uNoLightingFalloff");
    gNoLightingFalloffParamsLocationQ1160 = glGetUniformLocation(gProgram, "uNoLightingFalloffParams");
    gUseVertexColorLocationQ1020 = glGetUniformLocation(gProgram, "uUseVertexColor");
    gUseVertexAlphaLocationQ1020 = glGetUniformLocation(gProgram, "uUseVertexAlpha");
    gSpecularEnabledLocationQ1020 = glGetUniformLocation(gProgram, "uSpecularEnabled");
    gSpecularColorLocationQ1020 = glGetUniformLocation(gProgram, "uSpecularColor");
    gEnvironmentCubeLocationQ2050 = glGetUniformLocation(gProgram, "uEnvironmentCubeQ2050");
    gEnvironmentMaskLocationQ2050 = glGetUniformLocation(gProgram, "uEnvironmentMaskQ2050");
    gEnvironmentPassLocationQ2050 = glGetUniformLocation(gProgram, "uEnvironmentPassQ2050");
    gEnvironmentScaleLocationQ2050 = glGetUniformLocation(gProgram, "uEnvironmentScaleQ2050");
    gEnvironmentCustomMaskLocationQ2050 = glGetUniformLocation(gProgram, "uEnvironmentCustomMaskQ2050");
    gEmissiveColorLocationQ1020 = glGetUniformLocation(gProgram, "uEmissiveColor");
    gEmissiveMultLocationQ1020 = glGetUniformLocation(gProgram, "uEmissiveMult");
    gGlowEnabledLocationQ1020 = glGetUniformLocation(gProgram, "uGlowEnabled");
    gExternalEmittanceEnabledLocationQ1380 =
        glGetUniformLocation(gProgram, "uExternalEmittanceEnabledQ1380");
    gExternalEmittanceColorLocationQ1380 =
        glGetUniformLocation(gProgram, "uExternalEmittanceColorQ1380");
    gNativeLodClipEnabledLocationQ1810 =
        glGetUniformLocation(gProgram, "uNativeLodClipEnabledQ1810");
    gLodFadeModeLocationQ2021 =
        glGetUniformLocation(gProgram, "uLodFadeModeQ2021");
    gTerrainLodModeLocationQ2024 =
        glGetUniformLocation(gProgram, "uTerrainLodModeQ2024");
    gLodFadePlayerLocationQ2021 =
        glGetUniformLocation(gProgram, "uLodFadePlayerQ2021");
    gLodFadeRangeLocationQ2021 =
        glGetUniformLocation(gProgram, "uLodFadeRangeQ2021");
    gNativeLodClipCellCountLocationQ1900 =
        glGetUniformLocation(gProgram, "uNativeLodClipCellCountQ1900");
    gNativeLodClipCellsLocationQ1900 =
        glGetUniformLocation(gProgram, "uNativeLodClipCellsQ1900[0]");
    gWaterReflectionClipEnabledLocationQ2090 =
        glGetUniformLocation(gProgram, "uWaterReflectionClipEnabledQ2090");
    gWaterReflectionPlaneYLocationQ2090 =
        glGetUniformLocation(gProgram, "uWaterReflectionPlaneYQ2090");
    gLightMvpLocationQ1050 = glGetUniformLocation(gProgram, "uLightMvp");
    gShadowMapLocationQ1050 = glGetUniformLocation(gProgram, "uShadowMap");
    gShadowTexelLocationQ1050 = glGetUniformLocation(gProgram, "uShadowTexelSize");
    gShadowsEnabledLocationQ1050 = glGetUniformLocation(gProgram, "uShadowsEnabled");
    gAmbientColorLocationQ1000 = glGetUniformLocation(gProgram, "uAmbientColor");
    gSunlightColorLocationQ1000 = glGetUniformLocation(gProgram, "uSunlightColor");
    gSunDirectionLocationQ1000 = glGetUniformLocation(gProgram, "uSunDirection");
    gEyePositionLocationQ1010 = glGetUniformLocation(gProgram, "uEyePosition");
    gFogColorLocationQ1010 = glGetUniformLocation(gProgram, "uFogColor");
    gFogNearLocationQ1010 = glGetUniformLocation(gProgram, "uFogNear");
    gFogFarLocationQ1010 = glGetUniformLocation(gProgram, "uFogFar");
    gFogPowerLocationQ1410 = glGetUniformLocation(gProgram, "uFogPower");
    gFogNearVertexLocationQ1532 = glGetUniformLocation(gProgram, "uFogNearVertexQ1532");
    gFogFarVertexLocationQ1532 = glGetUniformLocation(gProgram, "uFogFarVertexQ1532");
    gFogPowerVertexLocationQ1532 = glGetUniformLocation(gProgram, "uFogPowerVertexQ1532");
    gSunDirectionVertexLocationQ1540 = glGetUniformLocation(gProgram, "uSunDirectionVertexQ1540");
    gEyePositionVertexLocationQ1630 = glGetUniformLocation(gProgram, "uEyePositionVertexQ1630");
    gInteriorModeLocation = glGetUniformLocation(gProgram, "uInteriorMode");
    gLocalLightCountLocationQ1010 = glGetUniformLocation(gProgram, "uLocalLightCount");
    gLocalLightPosRadiusLocationQ1010 = glGetUniformLocation(gProgram, "uLocalLightPosRadius[0]");
    gLocalLightColorFalloffLocationQ1010 = glGetUniformLocation(gProgram, "uLocalLightColorFalloff[0]");

    LoadFo3ExternalEmittance(gQ2220UploadWorldspace);
    gObjects.reserve(selected.size());
    size_t q1860GpuPumpCount = 0u;
    for (CpuObject& cpu : selected) {
        PumpFo3AndroidEventsQ1860();
        ++q1860GpuPumpCount;
        GpuObject gpu;
        if (UploadCpuObject(cpu, centerX, centerY, floorZ, gpu)) {
            gObjects.push_back(std::move(gpu));
        }
    }

    Q6H_LOGI("Q13.8 EMITTANCE GPU: nifFlagShapes=%zu resolvedShapes=%zu fixedLIGHShapes=%zu regionDayShapes=%zu shaderFlag=0x%08X dayEndpoint=1 authoredOnly=1 effectsFolderStillDeferred=1",
             gQ1380ExternalFlagShapes, gQ1380ExternalResolvedShapes,
             gQ1380ExternalFixedShapes, gQ1380ExternalRegionShapes,
             fo3emittance::EXTERNAL_EMITTANCE_SHADER_FLAG);
    gSceneReady = gObjects.size() >= 2u;
    if (gSceneReady) {
        size_t realDiffuse = 0, realNormal = 0;
        size_t triangles = 0, alphaBlend = 0, alphaTest = 0;
        size_t q1020NoLighting = 0, q1020VertexColor = 0, q1020Glow = 0,
               q1020Specular = 0, q1020Emissive = 0;
        for (const GpuObject& object : gObjects) {
            if (object.realDiffuse) ++realDiffuse;
            if (object.realNormal) ++realNormal;
            if (object.alphaBlend) ++alphaBlend;
            if (object.alphaTest) ++alphaTest;
            if (object.noLighting) ++q1020NoLighting;
            if (object.useVertexColor) ++q1020VertexColor;
            if (object.realGlow) ++q1020Glow;
            if (object.specularEnabled) ++q1020Specular;
            if (object.emissiveMult > 0.0f && (object.emissiveColor[0] != 0.0f || object.emissiveColor[1] != 0.0f || object.emissiveColor[2] != 0.0f)) ++q1020Emissive;
            triangles += static_cast<size_t>(object.vertexCount / 3);
        }
        Q6H_LOGI("Q10.2 MATERIAL READY: drawShapes=%zu noLighting=%zu vertexColor=%zu glowMaps=%zu specular=%zu emissive=%zu", gObjects.size(), q1020NoLighting, q1020VertexColor, q1020Glow, q1020Specular, q1020Emissive);
        Q6H_LOGI("Q13.8 EMITTANCE GPU: nifFlagShapes=%zu resolvedShapes=%zu fixedLIGHShapes=%zu regionDayShapes=%zu shaderFlag=0x%08X dayEndpoint=1 authoredOnly=1 effectsFolderStillDeferred=1",
                 gQ1380ExternalFlagShapes, gQ1380ExternalResolvedShapes,
                 gQ1380ExternalFixedShapes, gQ1380ExternalRegionShapes,
                 fo3emittance::EXTERNAL_EMITTANCE_SHADER_FLAG);

        Q6H_LOGI("Q6H READY: ESM->REFR->BASE->MODL->BSA->NIF objects=%zu triangles=%zu realDiffuse=%zu realNormal=%zu uniqueTextures=%zu alphaBlend=%zu alphaTest=%zu cell=MegatonPlayerHouse",
                 gObjects.size(), triangles, realDiffuse, realNormal, gTextureCache.size(), alphaBlend, alphaTest);
    } else {
        Q6H_LOGE("Q6H FAILED: GPU scene objects=%zu", gObjects.size());
    }
    return gSceneReady;
}

bool Q74ShouldSkipPlacement(const Fo3WorldPlacement& placement) {
    std::string edid = placement.editorId;
    for (char& ch : edid) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    if (placement.baseRecordType == "IDLM") return true;
    if (!placement.activator.scripted && Fo3EffectModel(placement.modelPath)) return true;
    if (edid == "xmarker" || edid == "xmarkerheading") return true;
    if (edid.find("marker") != std::string::npos) return true;
    if (edid == "counterlean" || edid == "barkeep") return true;
    return false;
}

// After publishing the worker's XEMI map, bind any objects uploaded while
// the map was unavailable. No ESM I/O or GL calls occur during this pass.
size_t RebindFo3PublishedEmittanceQ2220(uint32_t worldspace) {
    size_t rebound=0u;
    for(GpuObject& gpu:gObjects){
        if(!gpu.externalEmittanceFlagQ1380 || gpu.externalEmittanceEnabledQ1380)continue;
        Fo3ExternalEmittance record;
        if(!TryResolvePublishedFo3ExternalEmittanceQ2220(
                 worldspace,gpu.refFormId,record))continue;
        gpu.externalEmittanceEnabledQ1380=true;
        gpu.externalEmittanceRegionQ1380=record.regionDriven;
        gpu.externalEmittanceFormIdQ1380=record.emittanceFormId;
        for(int i=0;i<3;++i)gpu.externalEmittanceColorQ1380[i]=record.color[i];
        ++gQ1380ExternalResolvedShapes;
        if(record.regionDriven)++gQ1380ExternalRegionShapes;
        else ++gQ1380ExternalFixedShapes;
        ++rebound;
    }
    return rebound;
}

void Q74DeleteGpuObjects(std::vector<GpuObject>& objects) {
    if (&objects == &gObjects) gFo3VisualPublication.Changed();
    for (GpuObject& object : objects) {
        QActorDeleteSkin(object);
        if (Q2017ReleaseSharedGeometry(object)) continue;
        if (object.vbo) glDeleteBuffers(1, &object.vbo);
        if (object.q236IndexBuffer) glDeleteBuffers(1,&object.q236IndexBuffer);
        if (object.vao) glDeleteVertexArrays(1, &object.vao);
        object.vbo = 0u;
        object.vao = 0u;
    }
    objects.clear();
}

// Called while the original GL context is still current, before scene teardown.
// The worker is joined before the owning player session can be replaced.
bool gQ2013ExteriorWarmupPending = false;
bool gFo3LoadingWarmupWarned = false;
std::chrono::steady_clock::time_point gQ2013ExteriorWarmupStarted{};

struct Fo3SceneCpuPreparation {
    Fo3CellTransitionRequestQ74 request{};
    std::shared_ptr<const fo3world::ReferenceStateSnapshot> referenceState;
    fo3interior::Snapshot interiorLighting;
    std::vector<Fo3WorldPlacement> placements;
    std::vector<Fo3WorldPlacement> collisionPlacements;
    std::vector<CpuObject> selected;
    std::vector<Q230ActorVisual> actors;
    std::shared_ptr<const fo3furniture::Scene> playerFurniture;
    std::unique_ptr<fo3player::Session> playerSession;
    std::string startupError;
    size_t skipped = 0u;
    size_t unsupported = 0u;
    size_t preparedTextures = 0u;
    uint64_t resolveUs = 0u;
    uint64_t playerUs = 0u;
    uint64_t metadataUs = 0u;
    uint64_t cpuUs = 0u;
    uint64_t textureUs = 0u;
    uint64_t meshUs = 0u, actorUs = 0u;
    uint64_t worstMeshParseUs = 0u, worstTextureDecodeUs = 0u;
    std::string worstMeshPath, worstTexturePath;
    size_t uniqueTextures = 0u;
};

struct Fo3SceneCollisionPreparation {
    std::vector<Fo3WorldPlacement> placements;
    uint64_t token = 0u;
    uint64_t elapsedUs = 0u;
    ~Fo3SceneCollisionPreparation() { if (token) DiscardFo3CollisionSnapshotQ1930(token); }
};

struct Fo3SceneLoadWork {
    fo3scene::Preparation<Fo3SceneCpuPreparation> preparation;
    fo3scene::Preparation<Fo3SceneCollisionPreparation> collisionPreparation;
    // Original two-pass ESM door-anchor scan runs concurrently with CPU scene
    // preparation; only the ready packet mutates live resources on render thread.
    fo3scene::Preparation<Fo3AuthoredDoorCpuCache> doorPreparation;
    // Exterior water WRLD/CELL/WATR catalogue is prepared independently of
    // the GL scene; it is published only after the collision/visual swap.
    fo3scene::Preparation<Fo3WaterCpuCatalogQ2200> waterPreparation;
    fo3scene::Preparation<fo3env::RecordIndexQ2210> environmentIndexPreparation;
    fo3scene::Preparation<Fo3ExternalEmittanceCpuQ2210> emittancePreparation;
    bool environmentIndexAttempted=false,emittanceAttempted=false;
    bool waterWorkerAttempted=false;
    bool doorWorkerAttempted=false;
    bool npcTexturesInstalled=false;
    bool collisionStarted = false;
    bool collisionComplete = false;
    bool collisionReady = false;
    uint64_t collisionUs = 0u;
    std::vector<GpuObject> replacement;
    fo3scene::Preparation<Q1900PreparedTextureQ19> texturePreparation;
    Q1900PreparedTextureQ19 texture;
    std::string textureKey;
    std::unordered_set<std::string> missingTextures;
    fqloading::ImageTransfer imageTransfer;
    std::vector<float> vertexTransfer;
    size_t vertexOffset=0;
    bool vertexPending=false;
    std::chrono::steady_clock::time_point started{};
    uint64_t generation = 0u;
    uint64_t lastFrame = UINT64_MAX;
    uint64_t uploadUs = 0u;
    uint64_t textureDecodeUs=0,textureUploadUs=0,npcUploadUs=0;
    size_t peakStagedImageBytes=0;
    uint64_t maxUploadSliceUs = 0u;
    uint64_t worstObjectUploadUs = 0u;
    std::string worstObjectPath;
    size_t slowObjectUploads = 0u, skippedObjectUploads = 0u, slowNpcUploads = 0u;
    uint64_t lastProgressUs = 0u;
    size_t uploadIndex = 0u;
    size_t npcActorIndex = 0u, npcPartIndex = 0u;
    bool active = false;
    bool aborting=false;
    std::string abortReason;
    bool boot = false;
    bool bootAttempted = false;
    bool deathReload = false, manualReload = false;
    bool contextApplied = false;
    std::unordered_set<std::string> previousCollisionPolicy;
};
Fo3SceneLoadWork gSceneLoad;
void AbortFo3SceneLoad(const char* reason);
// Stage one texture at a time. Misses decode on one bounded worker, including
// textures beyond the former 64 MiB speculative cache. No DDS decoder runs in
// the scene upload turn. Existing fallback material semantics are retained.
uint64_t gSceneLoadFrame = 0u;
fqopaque::GpuTimer gLoadingGpuTimer;
GLsync gLoadingUploadFence=nullptr;
std::unique_ptr<fo3player::Session> gPlayerSession;

// GPU upload runs on the render thread, where the active session is owned.
// A known source without XTEL is a local door even during a world transition.
bool LookupCatalogDoor(uint32_t reference, Fo3DoorTeleport& out) {
    if (!gPlayerSession) return false;
    const auto& catalog = gPlayerSession->player.Definitions();
    const auto teleport = catalog.doorTeleports.find(reference);
    if (teleport != catalog.doorTeleports.end()) {
        out = teleport->second;
        return true;
    }
    out = {};
    return catalog.references.count(reference) != 0;
}
bool Fo3PlayerDead(){return gPlayerSession&&gPlayerSession->player.Health()<=0;}
bool Fo3PlayerInCombat(){
    if(!gPlayerSession||gFo3Title.open||Fo3PlayerDead())return false;
    const auto& catalog=gPlayerSession->player.Definitions();
    const float radius=catalog.nearCombatMusicRadius/FO3_UNITS_PER_METRE;
    return std::any_of(gQ230NpcActors.begin(),gQ230NpcActors.end(),[radius](const auto& actor){
        const auto& state=actor.runtime;
        if(state.offScene||state.activity!=fo3npc::Activity::Combat||!state.combatTarget)return false;
        if(state.combatTarget==fo3player::PlayerRef)return true;
        const auto& pos=state.position;
        return std::hypot(pos[0]-gQ210Head[0],pos[1]-gQ210Head[1],pos[2]-gQ210Head[2])<=radius;
    });
}
uint32_t Fo3AudioCell(){return gFo3Title.open?fo3audio::TitleCell:Fo3PlayerDead()?fo3audio::DeathCell:gCurrentCellFormId;}
float Fo3PlayerTrackingScale(){return gPlayerSession?std::clamp(gPlayerSession->player.PlayerTrackingScale(),.1f,10.f):1.f;}
std::shared_ptr<const fo3world::ReferenceStateSnapshot> gFo3ReferenceState;
// Disabled inventory displays keep their immutable GPU resources until normal
// scene retirement, while render, targeting and collision share the removal.
std::unordered_set<uint32_t> gFo3ScriptRemovedItems;
std::unordered_set<uint32_t> gFo3RetainedSwitches, gFo3DormantSwitches;
bool Fo3WorldReferenceHidden(uint32_t reference){
    return gFo3DormantSwitches.count(reference)||gFo3ScriptRemovedItems.count(reference)||
        (gPlayerSession&&gPlayerSession->player.IsCollected(reference));
}
void RefreshFo3RemovedCollisionRefs(){
    if(!gPlayerSession)return;
    const auto& player=gPlayerSession->player;
    for(auto i=gFo3ScriptRemovedItems.begin();i!=gFo3ScriptRemovedItems.end();){bool disabled=false;std::string error;
        if(!player.ReferenceDisabled(*i,disabled,error)||!disabled)i=gFo3ScriptRemovedItems.erase(i);else ++i;
    }
    auto refs=player.Snapshot().collected;refs.insert(gFo3ScriptRemovedItems.begin(),gFo3ScriptRemovedItems.end());SetFo3CollectedCollisionRefs(refs);
}

fo3scene::ReferencePublication gFo3ScenePublication;
bool Fo3AcceptsScenePublication(fo3scene::PublicationStamp stamp) {
    const uint64_t revision = gPlayerSession
        ? gPlayerSession->player.Snapshot().referenceStateRevision : 0;
    return gFo3ScenePublication.Accepts(stamp, revision);
}
// Render-thread cache: the bounded XESP projection is built once per committed
// world-state revision, never scanned for each eye or streaming worker.
std::shared_ptr<const fo3world::ReferenceStateSnapshot> CaptureFo3ReferenceState() {
    if(!gPlayerSession) return {};
    if(!gFo3ReferenceState || gFo3ReferenceState->revision!=gPlayerSession->player.Snapshot().referenceStateRevision||
       gFo3ReferenceState->damageModelRevision!=gPlayerSession->player.Snapshot().damageModelRevision)
        gFo3ReferenceState=std::make_shared<const fo3world::ReferenceStateSnapshot>(gPlayerSession->player.CaptureReferenceState());
    return gFo3ReferenceState;
}


// Reserved ownership layer for the resident outer coordinator. Staged objects
// must already own their GL/shared-buffer references; the live slots are never
// copied. Actor/light/door/held-object/resource preflight belongs to the caller.
using Fo3ResidentVisualPlan = fo3scene::VisualExchange<GpuObject>;
struct Fo3ResidentCpuPreparation;
const Fo3ResidentCpuPreparation* gFo3ResidentPreparedPacket=nullptr;
uint64_t gFo3ResidentPreparedCollision=0;
bool gFo3ResidentExchangeExecuting=false,gFo3ResidentExchangeRecoveryFailed=false;
void InvalidateFo3ResidentPreparedBinding() noexcept {
    gFo3ResidentPreparedPacket=nullptr;gFo3ResidentPreparedCollision=0;
}
std::unique_ptr<fo3scene::ResidentInteractionAdmission> gFo3ResidentInteractionAdmission;
std::unique_ptr<fo3scene::ReferenceExchange> gFo3ResidentReferencePublicationPlan;
uint64_t gFo3ResidentReferencePublicationTicket=0;
void DiscardFo3ResidentReferencePublicationPlan() noexcept {
    InvalidateFo3ResidentPreparedBinding();
    gFo3ResidentReferencePublicationPlan.reset();gFo3ResidentReferencePublicationTicket=0;
}
std::unique_ptr<Fo3ResidentVisualPlan> gFo3ResidentVisualPlan;
void DisposeFo3ResidentVisuals(std::vector<GpuObject>& objects) noexcept {
    Q74DeleteGpuObjects(objects);
}
void DiscardFo3ResidentVisualPlan() noexcept { InvalidateFo3ResidentPreparedBinding();gFo3ResidentVisualPlan.reset(); }
bool PrepareFo3ResidentVisualPlan(
        const std::vector<size_t>& retain, std::vector<GpuObject>& staged) {
    if (!gSceneReady || gSceneLoad.active || gFo3ResidentVisualPlan) return false;
    gFo3ResidentVisualPlan = Fo3ResidentVisualPlan::Prepare(gObjects, gFo3VisualPublication,
        retain, staged, DisposeFo3ResidentVisuals);
    return bool(gFo3ResidentVisualPlan);
}
bool CommitFo3ResidentVisualPlan() noexcept {
    if (gSceneLoad.active || !Fo3ResidentInteractionAdmissionCurrent() || !gFo3ResidentVisualPlan ||
        !gFo3ResidentVisualPlan->Commit(gObjects, gFo3VisualPublication)) return false;
    // Frame-local pointer caches also compare the visual ownership epoch.
    gShadowDirtyQ1050 = true;
    gShadowReadyQ1050 = false;
    SetFo3TerrainShadowQ1050(gShadowDepthQ1050, gLightMvpQ1050, false);
    return true;
}
bool RollbackFo3ResidentVisualPlan() noexcept {
    if (gSceneLoad.active || !gFo3ResidentVisualPlan ||
        !gFo3ResidentVisualPlan->Rollback(gObjects, gFo3VisualPublication)) return false;
    gShadowDirtyQ1050 = true;
    gShadowReadyQ1050 = false;
    SetFo3TerrainShadowQ1050(gShadowDepthQ1050, gLightMvpQ1050, false);
    return true;
}

// Value-only asset-worker entry point for the outer resident coordinator.
// The coordinator must isolate/drain the asset lane before invoking it and
// revalidate all live scene/Player/resource stamps before consuming the packet.
struct Fo3ResidentCpuPreparation {
    fo3script::ScriptMasterMatch scriptMaster;
    fo3scene::ResidentAuthoredAdmission authored;
    Fo3CellTransitionRequestQ74 request;
    Fo3WorldspaceSelection exteriorScope;
    std::shared_ptr<const fo3world::ReferenceStateSnapshot> published, candidate, rollback;
    fo3scene::ResidentResourceSelection selection;
    fo3scene::PublicationStamp publication;
    uint64_t visualRevision=0;
    uint64_t assetTicket=0,lightRevision=0,doorRevision=0;
    std::vector<uint32_t> affected;
    Fo3DoorResources doors;
    fo3scene::ResidentTextures textures;
    fo3scene::ResidentInteriorLighting lighting;
    std::vector<Fo3PlacedLight> placedLights;
    Fo3CollisionSnapshotOwner collision;
    Fo3WorldspaceSelection collisionScope;
    std::vector<Fo3WorldPlacement> collisionPlacements;
    std::vector<CpuObject> incoming;
    fo3scene::PublicationStamp settledPublication;
    uint64_t settledVisual=0,settledLight=0,settledDoor=0,settledCollision=0;
    bool settled=false;
};
bool PrepareFo3ResidentCpuResources(const Fo3CellTransitionRequestQ74& request,
        const Fo3WorldspaceSelection& exteriorScope,
        fo3scene::PublicationStamp publication, uint64_t visualRevision,
        std::shared_ptr<const fo3world::ReferenceStateSnapshot> published,
        std::shared_ptr<const fo3world::ReferenceStateSnapshot> candidate,
        const std::vector<fo3scene::ResidentVisualRecord>& live,
        const std::vector<uint32_t>& affected,const std::vector<fo3player::ScriptExecution>& programs,
        const std::unordered_set<uint32_t>& messageActivators,Fo3ResidentCpuPreparation& out,
        const std::atomic<bool>& cancelled, std::string& error) {
    error.clear();
    if (!request.valid || !published || !candidate || !publication.scene ||
        !visualRevision || publication.references!=published->revision ||
        !std::isfinite(request.x) || !std::isfinite(request.y) || !std::isfinite(request.z)) {
        error="invalid resident preparation input"; return false;
    }
    if (request.worldspaceFormId && (exteriorScope.worldspace != request.worldspaceFormId ||
        exteriorScope.persistentCell != request.cellFormId || !std::isfinite(exteriorScope.gameX) ||
        !std::isfinite(exteriorScope.gameY))) { error="invalid resident exterior scope"; return false; }
    if (cancelled.load(std::memory_order_acquire)) { error="resident preparation cancelled"; return false; }
    Fo3ResidentCpuPreparation next;
    // Classify every logical change, including references with no MODL/live mesh.
    // No exterior, route-dependent geometry or unknown authored attachments yet.
    if(request.worldspaceFormId){error="resident exterior authored admission unsupported";return false;}
    if(!fo3script::MatchScriptProgramsToMaster(fo3assets::FalloutMasterPath(),
            programs,next.scriptMaster,cancelled,error))return false;
    // Only authenticated original reference-event SCPT containers can own an
    // incoming SCRO edge to their own changed REFR. All other SCRO, CTDA, FLST
    // and authored incoming dependencies remain fail-closed.
    std::vector<uint32_t> executedScriptOwners;
    for(const auto& execution:programs)
        if(execution.origin.kind==fo3player::ScriptProgramKind::ReferenceEvent &&
            execution.origin.record)
            executedScriptOwners.push_back(execution.origin.record);
    if(!fo3scene::PrepareResidentAuthoredAdmission(fo3assets::FalloutMasterPath(),
            request.cellFormId,affected,next.authored,cancelled,error,
            executedScriptOwners))return false;
    next.publication=publication; next.visualRevision=visualRevision;
    next.request=request; next.published=std::move(published); next.candidate=std::move(candidate);
    next.exteriorScope=exteriorScope; next.exteriorScope.candidateSelection=true;
    // Streaming selection can move independently of the fixed scene/GPU origin.
    auto load=[&](auto& placements,const auto& state) {
        return request.worldspaceFormId
            ?LoadFo3WorldspacePlacements(next.exteriorScope,placements,state.get())
            :LoadFo3ScenePlacements(request,placements,state.get(),true,&messageActivators);
    };
    std::vector<Fo3WorldPlacement> before, after;
    if (!load(before,next.published) || !load(after,next.candidate)) {
        error="resident placement selection failed"; return false;
    }
    if (!fo3scene::SelectResidentResources(before,after,live,affected,next.selection,error)) return false;
    if (!fo3scene::PrepareResidentCpuParts(next.selection,next.incoming,
            [](const Fo3WorldPlacement& placement,std::vector<CpuObject>& parts) {
                return BuildCpuObjects(placement,parts,true);
            }, Q74ShouldSkipPlacement, cancelled,error)) return false;
    std::vector<fo3scene::ResidentTextureRequest> textures;
    for(auto& part:next.incoming) {
        if(cancelled.load(std::memory_order_acquire)) {error="resident preparation cancelled";return false;}
        if(!PrepareExpandedVertexStreamQ1960(part,request.x,request.y,request.z)) {
            error="resident vertex expansion failed";return false;
        }
        for(const auto* path:{&part.mesh.diffuseTexturePath,&part.mesh.normalTexturePath,
                &part.mesh.glowTexturePath,&part.mesh.environmentMaskTexturePath})
            textures.push_back({*path,false});
        textures.push_back({part.mesh.environmentCubeTexturePath,true});
    }
    if(!fo3scene::PrepareResidentTextures(textures,next.textures,
            [](const std::string& path,Fo3RgbaTexture& image) {
                std::lock_guard<std::mutex> lock(gQ2012TextureDecodeMutexQ19);
                return LoadFalloutTextureRgba(path,image);
            },[](const std::string& path,Fo3RgbaCubeTexture& cube) {
                std::lock_guard<std::mutex> lock(gQ2012TextureDecodeMutexQ19);
                return LoadFalloutCubeTextureRgba(path,cube);
            },cancelled,64u*1024u*1024u,error))return false;
    out=std::move(next);
    return true;
}

using Fo3ResidentLane=fo3scene::ResidentPreparationLane<Fo3ResidentCpuPreparation>;
Fo3ResidentLane gFo3ResidentLane;
struct Fo3ResidentWorkflowRequest {Fo3WorldspaceSelection visuals,collision;};
using Fo3ResidentWorkflow=fo3scene::ResidentWorkflow<fo3player::ScriptTransactionPlan,
    Fo3ResidentCpuPreparation,Fo3ResidentWorkflowRequest>;
Fo3ResidentWorkflow gFo3ResidentWorkflow;
uint64_t gFo3DialogueResultTicket=0,gFo3DialogueCompletedTicket=0;
int gFo3DialogueCompletedStatus=-1;
bool gFo3DialogueResultAdmission=false;
uint64_t gFo3ResidentGameplayTicket=0; // Explicit gameplay request; Ready is not implicit commit.
bool gFo3ResidentWorkflowCleanup=false;
bool gFo3ResidentTeardownActive=false;
Fo3CellTransitionRequestQ74 gFo3ResidentLaneContext;
fo3scene::PublicationStamp gFo3ResidentLanePublication;
uint64_t gFo3ResidentLaneVisualRevision=0;
bool Fo3ResidentAssetLaneBlocked(){return gFo3ResidentLane.Blocked();}
// Same render-thread reservation owns frame exclusion from acquisition through
// draining, private CPU/GPU work, commit/recovery and final release/cancellation.
bool Fo3ResidentFrameBlocked(){
    return gFo3ResidentLane.Blocked()||gFo3ResidentWorkflow.Active()||gFo3ResidentExchangeExecuting||gFo3ResidentExchangeRecoveryFailed||gFo3ResidentTeardownActive;
}
std::chrono::steady_clock::time_point Fo3ResidentRawSteadyNow() noexcept {
    return std::chrono::steady_clock::now();
}
#include "world/fo3-resident-time-runtime.inc"
#include "world/fo3-resident-reset-runtime.inc"
bool Fo3ResidentLaneContextCurrent() {
    return gSceneReady&&!gSceneLoad.active&&!IsFo3LoadingVisible()&&
        Fo3AcceptsScenePublication(gFo3ResidentLanePublication)&&
        gFo3ResidentLaneVisualRevision!=0&&gFo3ResidentLaneVisualRevision==gFo3VisualPublication.Revision()&&
        gFo3ResidentLaneContext.cellFormId==gCurrentCellFormId&&
        gFo3ResidentLaneContext.worldspaceFormId==gExteriorWorldspaceQ1890&&
        gFo3ResidentLaneContext.x==gSceneCenterXQ1730&&gFo3ResidentLaneContext.y==gSceneCenterYQ1730&&
        gFo3ResidentLaneContext.z==gSceneFloorZQ1730;
}
uint64_t AcquireFo3ResidentAssetLane() {
    if(!CaptureFo3ResidentInteractionActivity().Idle()||Fo3ResidentFrameBlocked()||
        !gSceneReady||gSceneLoad.active||IsFo3LoadingVisible()||gFo3ResidentVisualPlan||gFo3ResidentInteractionAdmission||gFo3ResidentReferencePublicationPlan||
        Fo3ResidentLegacyStreamActive()||!gFo3VisualPublication.Revision()||
        !Fo3AcceptsScenePublication(gFo3ScenePublication.Stamp()))return 0;
    const auto ticket=gFo3ResidentLane.Acquire();
    if(!ticket)return 0;
    PauseFo3ResidentGameplayTime();
    gFo3ResidentLaneContext={};gFo3ResidentLaneContext.valid=true;
    gFo3ResidentLaneContext.cellFormId=gCurrentCellFormId;
    gFo3ResidentLaneContext.worldspaceFormId=gExteriorWorldspaceQ1890;
    gFo3ResidentLaneContext.x=gSceneCenterXQ1730;gFo3ResidentLaneContext.y=gSceneCenterYQ1730;
    gFo3ResidentLaneContext.z=gSceneFloorZQ1730;
    gFo3ResidentLanePublication=gFo3ScenePublication.Stamp();
    gFo3ResidentLaneVisualRevision=gFo3VisualPublication.Revision();
    return ticket;
}
bool PollFo3ResidentAssetLane(uint64_t ticket) {
    if(!gFo3ResidentLane.Owns(ticket)||!Fo3ResidentLaneContextCurrent())return false;
    return gFo3ResidentLane.Poll(ticket,CaptureFo3ResidentAssetActivity());
}
bool StartFo3ResidentCpuPreparation(uint64_t ticket,const Fo3WorldspaceSelection& scope,
        Fo3WorldspaceSelection collisionScope,
        std::shared_ptr<const fo3world::ReferenceStateSnapshot> candidate,
        std::shared_ptr<const fo3world::ReferenceStateSnapshot> rollback,
        std::vector<uint32_t> affected,std::vector<fo3player::ScriptExecution> programs) {
    if(!gFo3ResidentLane.Exclusive(ticket)||!Fo3ResidentLaneContextCurrent()||!candidate||
        fo3scene::ResidentInteractionAdmission::Check(affected,CaptureFo3ResidentInteractionActivity(),
            Fo3ResidentInteractionHazard)!=fo3scene::ResidentInteractionAdmissionResult::Ready)return false;
    auto published=gFo3ScenePublication.Snapshot();
    if(!published||!rollback||!fo3scene::ValidResidentReferenceProjections(*published,*candidate,*rollback))return false;
    std::vector<fo3scene::ResidentVisualRecord> live;live.reserve(gObjects.size());
    for(const auto& object:gObjects)live.push_back({object.refFormId,object.q1990NativeLod});
    const auto context=gFo3ResidentLaneContext;
    const auto publication=gFo3ResidentLanePublication;
    const auto visualRevision=gFo3ResidentLaneVisualRevision;
    if(context.worldspaceFormId&&(collisionScope.worldspace!=context.worldspaceFormId||
        collisionScope.persistentCell!=context.cellFormId||!std::isfinite(collisionScope.gameX)||
        !std::isfinite(collisionScope.gameY)))return false;
    collisionScope.candidateSelection=true;
    const auto collisionState=CaptureFo3CollisionMutationState();
    const auto lightRevision=gFo3LightPublication.Revision();
    const auto doorRevision=GetFo3DoorResourceRevision();
    const auto catalog=gPlayerSession->player.SharedDefinitions();
    auto capturedDoors=context.worldspaceFormId?Fo3DoorResources{}:CaptureFo3DoorResources();
    return gFo3ResidentLane.Start(ticket,[context,scope,publication,visualRevision,ticket,collisionScope,collisionState,lightRevision,doorRevision,catalog,
            capturedDoors=std::move(capturedDoors),published=std::move(published),candidate=std::move(candidate),rollback=std::move(rollback),
            live=std::move(live),affected=std::move(affected),programs=std::move(programs)](
            Fo3ResidentCpuPreparation& result,const std::atomic<bool>& cancelled) {
        std::string error;
        if(!PrepareFo3ResidentCpuResources(context,scope,publication,visualRevision,
                published,candidate,live,affected,programs,catalog->messageActivatorBases,result,cancelled,error))return false;
        result.assetTicket=ticket;result.collisionScope=collisionScope;result.lightRevision=lightRevision;result.doorRevision=doorRevision;
        result.affected=affected;result.rollback=rollback;
        if(!context.worldspaceFormId) {
            if(!fo3scene::PrepareResidentInteriorLighting(fo3assets::FalloutMasterPath(),context.cellFormId,
                    {context.x,context.y,context.z},*published,*candidate,affected,result.lighting,cancelled,error))return false;
            result.placedLights=PrepareFo3PlacedInteriorLights(result.lighting.candidate);
            if(!PrepareFo3ResidentDoorResources(fo3assets::FalloutMasterPath(),context.cellFormId,
                    *published,*candidate,affected,capturedDoors,result.doors,cancelled,error))return false;
        }
        if(context.worldspaceFormId) {
            if(!LoadFo3WorldspacePlacements(collisionScope,result.collisionPlacements,candidate.get()))return false;
        } else result.collisionPlacements=result.selection.collisionPlacements;
        uint64_t collisionToken=0;
        if(!PrepareFo3ResidentCollisionSnapshot(result.collisionPlacements,context.x,context.y,context.z,
                SCENE_FORWARD,FLOOR_Y,FO3_UNITS_PER_METRE,collisionState,cancelled,&collisionToken,
                context.worldspaceFormId!=0,context.cellFormId))return false;
        result.collision=Fo3CollisionSnapshotOwner(collisionToken);
        return !cancelled.load(std::memory_order_acquire);
    });
}
bool TakeFo3ResidentCpuPreparation(uint64_t ticket,std::unique_ptr<Fo3ResidentCpuPreparation>& packet) {
    if(!Fo3ResidentLaneContextCurrent()||!gFo3ResidentLane.Successful(ticket))return false;
    return gFo3ResidentLane.Take(ticket,packet);
}

using Fo3ResidentLightPlan=fo3scene::ResourceExchange<fo3interior::Snapshot,std::vector<Fo3PlacedLight>>;
std::unique_ptr<Fo3ResidentLightPlan> gFo3ResidentLightPlan;
uint64_t gFo3ResidentLightTicket=0;
void DiscardFo3ResidentLightPlan() noexcept {InvalidateFo3ResidentPreparedBinding();gFo3ResidentLightPlan.reset();gFo3ResidentLightTicket=0;}
bool PrepareFo3ResidentLightPlan(Fo3ResidentCpuPreparation& cpu) {
    if(cpu.request.worldspaceFormId)return true; // Exterior light admission remains separate.
    if(gFo3ResidentLightPlan||!gFo3ResidentLane.Exclusive(cpu.assetTicket)||
        !cpu.lightRevision||cpu.lightRevision!=gFo3LightPublication.Revision()||
        !fo3scene::SameResidentLighting(gFo3InteriorLighting,cpu.lighting.before)||
        !MatchesFo3PlacedInteriorLights(gFo3InteriorLighting,gFo3PlacedLights))return false;
    Fo3ResidentLightPlan::Payload payload{std::move(cpu.lighting.candidate),std::move(cpu.placedLights)};
    auto plan=Fo3ResidentLightPlan::Prepare(gFo3LightPublication,
        std::tie(gFo3InteriorLighting,gFo3PlacedLights),payload);
    if(!plan)return false;
    gFo3ResidentLightTicket=cpu.assetTicket;gFo3ResidentLightPlan=std::move(plan);return true;
}
bool CommitFo3ResidentLightPlan() noexcept {
    if(gSceneLoad.active||!Fo3ResidentInteractionAdmissionCurrent()||!gFo3ResidentLane.Exclusive(gFo3ResidentLightTicket)||!gFo3ResidentLightPlan||
        !gFo3ResidentLightPlan->Commit(gFo3LightPublication,std::tie(gFo3InteriorLighting,gFo3PlacedLights)))return false;
    ResetFo3SelectedLights();return true;
}
bool RollbackFo3ResidentLightPlan() noexcept {
    if(gSceneLoad.active||!gFo3ResidentLane.Exclusive(gFo3ResidentLightTicket)||!gFo3ResidentLightPlan||
        !gFo3ResidentLightPlan->Rollback(gFo3LightPublication,std::tie(gFo3InteriorLighting,gFo3PlacedLights)))return false;
    ResetFo3SelectedLights();return true;
}

// The door bundle owns anchors, metadata and prompt bytes under one epoch.
uint64_t gFo3ResidentDoorTicket=0;
void DiscardFo3ResidentDoorInteractionPlan() noexcept {
    InvalidateFo3ResidentPreparedBinding();
    DiscardFo3ResidentDoorPlan();gFo3ResidentDoorTicket=0;
}
bool PrepareFo3ResidentDoorInteractionPlan(Fo3ResidentCpuPreparation& cpu) {
    if(cpu.request.worldspaceFormId)return true; // Exterior admission remains separate.
    if(!gFo3ResidentLane.Exclusive(cpu.assetTicket)||
        !PrepareFo3ResidentDoorPlan(cpu.doorRevision,cpu.doors))return false;
    gFo3ResidentDoorTicket=cpu.assetTicket;return true;
}
bool CommitFo3ResidentDoorInteractionPlan() noexcept {
    return !gSceneLoad.active&&Fo3ResidentInteractionAdmissionCurrent()&&gFo3ResidentLane.Exclusive(gFo3ResidentDoorTicket)&&
        CommitFo3ResidentDoorPlan();
}
bool RollbackFo3ResidentDoorInteractionPlan() noexcept {
    return !gSceneLoad.active&&gFo3ResidentLane.Exclusive(gFo3ResidentDoorTicket)&&
        RollbackFo3ResidentDoorPlan();
}

bool Fo3ResidentInteractionAdmissionCurrent() noexcept {
    return gFo3ResidentInteractionAdmission&&
        gFo3ResidentLane.Exclusive(gFo3ResidentInteractionAdmission->Ticket())&&
        gFo3ResidentInteractionAdmission->Current(gFo3ResidentInteractionAdmission->Ticket(),
            CaptureFo3ResidentInteractionActivity(),Fo3ResidentInteractionHazard)==
                fo3scene::ResidentInteractionAdmissionResult::Ready;
}
bool PrepareFo3ResidentInteractionAdmission(const Fo3ResidentCpuPreparation& cpu,
        const std::vector<GpuObject>& staged) {
    if(gFo3ResidentInteractionAdmission||!gFo3ResidentLane.Exclusive(cpu.assetTicket))return false;
    // Newly enabled local doors/loose objects have no live registry entry yet.
    // Their transient ownership must not slip past the live-reference preflight.
    for(const auto& object:staged)
        if(object.q2400SwingDoor||object.scriptAnimated||object.q220LooseObject||object.baseRecordType=="FURN"||
            object.baseRecordType=="NPC_"||object.baseRecordType=="CREA")return false;
    auto admission=fo3scene::ResidentInteractionAdmission::Prepare(cpu.assetTicket,cpu.affected,
        CaptureFo3ResidentInteractionActivity(),Fo3ResidentInteractionHazard);
    if(!admission)return false;
    gFo3ResidentInteractionAdmission=std::move(admission);return true;
}

bool PrepareFo3ResidentReferencePublicationPlan(const Fo3ResidentCpuPreparation& cpu) {
    if(gFo3ResidentReferencePublicationPlan||!gFo3ResidentLane.Exclusive(cpu.assetTicket)||
        !(cpu.publication==gFo3ScenePublication.Stamp()))return false;
    auto plan=fo3scene::ReferenceExchange::Prepare(gFo3ScenePublication,gFo3ReferenceState,
        cpu.published,cpu.candidate,cpu.rollback);
    if(!plan)return false;
    gFo3ResidentReferencePublicationPlan=std::move(plan);
    gFo3ResidentReferencePublicationTicket=cpu.assetTicket;return true;
}
// Publication only: the resident workflow owns the canonical ScriptTransactionPlan
// and the composite executor coordinates resource exchange and recovery.
bool CanPublishFo3ResidentReferencesBeforeCommit() noexcept {
    return !gSceneLoad.active&&gPlayerSession&&Fo3ResidentInteractionAdmissionCurrent()&&
        gFo3ResidentLane.Exclusive(gFo3ResidentReferencePublicationTicket)&&gFo3ResidentReferencePublicationPlan&&
        gFo3ResidentReferencePublicationPlan->CanPublishBefore(gFo3ScenePublication,gFo3ReferenceState,
            gPlayerSession->player.Snapshot().referenceStateRevision);
}
bool CommitFo3ResidentReferencePublicationPlan() noexcept {
    return !gSceneLoad.active&&gPlayerSession&&Fo3ResidentInteractionAdmissionCurrent()&&
        gFo3ResidentLane.Exclusive(gFo3ResidentReferencePublicationTicket)&&gFo3ResidentReferencePublicationPlan&&
        gFo3ResidentReferencePublicationPlan->Commit(gFo3ScenePublication,gFo3ReferenceState,
            gPlayerSession->player.Snapshot().referenceStateRevision);
}
bool RollbackFo3ResidentReferencePublicationPlan() noexcept {
    return !gSceneLoad.active&&gPlayerSession&&
        gFo3ResidentLane.Exclusive(gFo3ResidentReferencePublicationTicket)&&gFo3ResidentReferencePublicationPlan&&
        gFo3ResidentReferencePublicationPlan->Rollback(gFo3ScenePublication,gFo3ReferenceState,
            gPlayerSession->player.Snapshot().referenceStateRevision);
}

// Render-thread-only private GPU preparation. The outer coordinator supplies
// stamps captured with the input visual inventory, before worker preparation.
struct Fo3ResidentGpuWork {
    std::unique_ptr<Fo3ResidentCpuPreparation> cpu;
    fo3scene::ResidentGpuStage<GpuObject> stage;
    Fo3ResidentTextureUpload textures;
    explicit Fo3ResidentGpuWork(size_t count):stage(count,DisposeFo3ResidentVisuals){}
};
std::unique_ptr<Fo3ResidentGpuWork> gFo3ResidentGpuWork;
void DiscardFo3ResidentGpuStage() noexcept {gFo3ResidentGpuWork.reset();}
bool Fo3ResidentPacketCurrent(const Fo3ResidentCpuPreparation& cpu) {
    return cpu.rollback&&cpu.scriptMaster.Verified()&&cpu.authored.Matches(cpu.request.cellFormId,cpu.affected)&&
        gFo3ResidentLane.Exclusive(cpu.assetTicket)&&Fo3ResidentLaneContextCurrent()&&
        fo3scene::ResidentInteractionAdmission::Check(cpu.affected,CaptureFo3ResidentInteractionActivity(),
            Fo3ResidentInteractionHazard)==fo3scene::ResidentInteractionAdmissionResult::Ready&&
        (cpu.request.worldspaceFormId||(cpu.lightRevision&&cpu.lightRevision==gFo3LightPublication.Revision()&&
            cpu.doorRevision&&cpu.doorRevision==GetFo3DoorResourceRevision()))&&
        cpu.collision.Get()&&CanExchangeFo3CollisionMutationSnapshot(cpu.collision.Get())&&
        gSceneReady&&!gSceneLoad.active&&!gFo3ResidentVisualPlan&&!HasFo3ResidentDoorPlan()&&!gFo3ResidentInteractionAdmission&&!gFo3ResidentReferencePublicationPlan&&!gFo3ResidentPreparedPacket&&
        Fo3AcceptsScenePublication(cpu.publication)&&cpu.visualRevision!=0&&
        cpu.visualRevision==gFo3VisualPublication.Revision()&&
        cpu.request.cellFormId==gCurrentCellFormId&&
        cpu.request.worldspaceFormId==gExteriorWorldspaceQ1890&&
        cpu.request.x==gSceneCenterXQ1730&&cpu.request.y==gSceneCenterYQ1730&&
        cpu.request.z==gSceneFloorZQ1730;
}
void DeleteFo3ResidentTexture(uint32_t id) noexcept {glDeleteTextures(1,&id);}
bool BeginFo3ResidentGpuStage(std::unique_ptr<Fo3ResidentCpuPreparation>& packet) {
    if(!packet||gFo3ResidentGpuWork||gFo3ResidentTextureUpload||gQ1960CaptureVboQ19||
        gQ1960CapturedVboVerticesQ19||!Fo3ResidentPacketCurrent(*packet))return false;
    try {
        auto work=std::make_unique<Fo3ResidentGpuWork>(packet->incoming.size());
        work->textures.ownership=std::make_shared<fo3scene::ResidentTextureOwnership>(DeleteFo3ResidentTexture);
        work->textures.ownership->Reserve(packet->textures.images.size()+packet->textures.cubes.size()+5);
        work->cpu=std::move(packet);
        work->textures.decoded=&work->cpu->textures;
        gFo3ResidentGpuWork=std::move(work);
        return true;
    }catch(...){return false;}
}
struct Fo3ResidentUploadScope {
    GLint active=0,image=0,cube=0,vao=0,buffer=0,unpack=0;
    Fo3ResidentTextureUpload* previous;
    explicit Fo3ResidentUploadScope(Fo3ResidentTextureUpload& textures):previous(gFo3ResidentTextureUpload) {
        glGetIntegerv(GL_ACTIVE_TEXTURE,&active);
        glGetIntegerv(GL_TEXTURE_BINDING_2D,&image);
        glGetIntegerv(GL_TEXTURE_BINDING_CUBE_MAP,&cube);
        glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);
        glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&buffer);
        glGetIntegerv(GL_UNPACK_ALIGNMENT,&unpack);
        gFo3ResidentTextureUpload=&textures;
    }
    ~Fo3ResidentUploadScope() {
        gFo3ResidentTextureUpload=previous;
        glActiveTexture(active);
        glBindTexture(GL_TEXTURE_2D,image);glBindTexture(GL_TEXTURE_CUBE_MAP,cube);
        glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,buffer);
        glPixelStorei(GL_UNPACK_ALIGNMENT,unpack);
    }
};
fo3scene::GpuStageResult AdvanceFo3ResidentGpuStage(
        std::unique_ptr<Fo3ResidentCpuPreparation>& completed) {
    using Result=fo3scene::GpuStageResult;
    if(!gFo3ResidentGpuWork)return Result::Failed;
    auto& work=*gFo3ResidentGpuWork;
    if(gFo3ResidentTextureUpload||gQ1960CaptureVboQ19||gQ1960CapturedVboVerticesQ19||
        !Fo3ResidentPacketCurrent(*work.cpu)) {
        DiscardFo3ResidentGpuStage();return Result::Failed;
    }
    // One complete part per call. No maximum frame-time guarantee is claimed.
    const auto result=work.stage.Advance([&](size_t i,GpuObject& gpu) {
        Fo3ResidentUploadScope scope(work.textures);
        return UploadCpuObject(work.cpu->incoming[i],work.cpu->request.x,
            work.cpu->request.y,work.cpu->request.z,gpu)&&
            (gpu.nonvisualResident||(gpu.vao&&gpu.vbo&&gpu.vertexCount>0));
    });
    if(result==Result::Pending)return result;
    if(result==Result::Failed){DiscardFo3ResidentGpuStage();return result;}
    bool prepared=false;
    try {
        prepared=PrepareFo3ResidentInteractionAdmission(*work.cpu,*work.stage.ReadyObjects())&&
            PrepareFo3ResidentReferencePublicationPlan(*work.cpu)&&
            PrepareFo3ResidentDoorInteractionPlan(*work.cpu)&&
            PrepareFo3ResidentLightPlan(*work.cpu)&&
            PrepareFo3ResidentVisualPlan(work.cpu->selection.retainedSlots,*work.stage.ReadyObjects());
    }catch(...){prepared=false;}
    if(prepared){
        gFo3ResidentPreparedPacket=work.cpu.get();gFo3ResidentPreparedCollision=work.cpu->collision.Get();
        completed=std::move(work.cpu);
    }
    else {
        DiscardFo3ResidentLightPlan();DiscardFo3ResidentDoorInteractionPlan();
        DiscardFo3ResidentReferencePublicationPlan();gFo3ResidentInteractionAdmission.reset();
    }
    DiscardFo3ResidentGpuStage();
    return prepared?Result::Ready:Result::Failed;
}

bool ReleaseFo3ResidentAssetLane(uint64_t ticket) {
    if((gFo3ResidentWorkflow.Active()&&!(gFo3ResidentWorkflowCleanup&&
            gFo3ResidentWorkflow.State()==fo3scene::ResidentWorkflowPhase::Finalizing))||
        gFo3ResidentExchangeExecuting||gFo3ResidentExchangeRecoveryFailed)return false;
    if(gFo3ResidentGpuWork||gFo3ResidentVisualPlan||gFo3ResidentLightPlan||HasFo3ResidentDoorPlan()||gFo3ResidentReferencePublicationPlan)return false;
    if(!gFo3ResidentLane.Release(ticket))return false;
    gFo3ResidentPreparedPacket=nullptr;gFo3ResidentPreparedCollision=0;
    gFo3ResidentInteractionAdmission.reset();return true;
}
bool CancelFo3ResidentPreparation(uint64_t ticket) {
    if((gFo3ResidentWorkflow.Active()&&!gFo3ResidentWorkflowCleanup)||
        gFo3ResidentExchangeExecuting||gFo3ResidentExchangeRecoveryFailed||!gFo3ResidentLane.Owns(ticket)||(gFo3ResidentVisualPlan&&gFo3ResidentVisualPlan->Applied())||
        (gFo3ResidentLightPlan&&gFo3ResidentLightPlan->Applied())||Fo3ResidentDoorPlanApplied()||
        (gFo3ResidentReferencePublicationPlan&&gFo3ResidentReferencePublicationPlan->Applied()))return false;
    DiscardFo3ResidentGpuStage();DiscardFo3ResidentVisualPlan();DiscardFo3ResidentLightPlan();
    DiscardFo3ResidentDoorInteractionPlan();
    DiscardFo3ResidentReferencePublicationPlan();
    gFo3ResidentPreparedPacket=nullptr;gFo3ResidentPreparedCollision=0;
    gFo3ResidentInteractionAdmission.reset();
    return gFo3ResidentLane.Cancel(ticket);
}

// Reserved one-turn commit executor. No world-command caller uses it yet.
// The workflow still needs navigation/queue/finalization admission.
struct Fo3ResidentExchangeAdapter {
    Fo3ResidentCpuPreparation& cpu;
    fo3player::ScriptTransactionPlan& script;
    bool Preflight() noexcept {
        return gPlayerSession&&!gPlayerSession->saveBlocked&&!gSceneLoad.active&&gSceneReady&&
            gFo3ResidentWorkflow.OwnsExchange(cpu.assetTicket,cpu,script)&&
            &cpu==gFo3ResidentPreparedPacket&&cpu.collision.Get()&&cpu.collision.Get()==gFo3ResidentPreparedCollision&&
            !cpu.request.worldspaceFormId&&gFo3ResidentLane.Exclusive(cpu.assetTicket)&&Fo3ResidentLaneContextCurrent()&&
            script.HasProgramProvenance()&&script.HasReferenceChanges()&&script.CandidateReferences()==cpu.candidate&&
            script.RollbackReferences()==cpu.rollback&&script.AffectedReferences()==cpu.affected&&
            cpu.scriptMaster.Matches(script.ExecutedScripts())&&
            cpu.authored.Matches(cpu.request.cellFormId,cpu.affected)&&
            gPlayerSession->player.CanCommitScriptTransaction(script)&&
            gFo3ResidentLightTicket==cpu.assetTicket&&gFo3ResidentDoorTicket==cpu.assetTicket&&
            gFo3ResidentReferencePublicationTicket==cpu.assetTicket&&
            gFo3ResidentVisualPlan&&gFo3ResidentLightPlan&&
            gFo3ResidentVisualPlan->CanCommit(gObjects,gFo3VisualPublication)&&
            gFo3ResidentLightPlan->CanCommit(gFo3LightPublication,std::tie(gFo3InteriorLighting,gFo3PlacedLights))&&
            CanCommitFo3ResidentDoorPlan()&&CanExchangeFo3CollisionMutationSnapshot(cpu.collision.Get())&&
            CanPublishFo3ResidentReferencesBeforeCommit();
    }
    bool Apply(fo3scene::ResidentExchangeStage stage) noexcept {
        using Stage=fo3scene::ResidentExchangeStage;
        switch(stage) {
            case Stage::Canonical:return gPlayerSession->player.CommitScriptTransaction(script);
            case Stage::Collision:return ExchangeFo3CollisionMutationSnapshot(cpu.collision.Get());
            case Stage::Lights:return CommitFo3ResidentLightPlan();
            case Stage::Visuals:return CommitFo3ResidentVisualPlan();
            case Stage::Doors:return CommitFo3ResidentDoorInteractionPlan();
            case Stage::Publication:return CommitFo3ResidentReferencePublicationPlan();
            default:return false;
        }
    }
    bool Undo(fo3scene::ResidentExchangeStage stage) noexcept {
        using Stage=fo3scene::ResidentExchangeStage;
        switch(stage) {
            case Stage::Collision:return ExchangeFo3CollisionMutationSnapshot(cpu.collision.Get());
            case Stage::Lights:return RollbackFo3ResidentLightPlan();
            case Stage::Visuals:return RollbackFo3ResidentVisualPlan();
            case Stage::Doors:return RollbackFo3ResidentDoorInteractionPlan();
            case Stage::Canonical:return gPlayerSession->player.RollbackScriptTransaction(script);
            case Stage::Publication:return RollbackFo3ResidentReferencePublicationPlan();
            default:return false;
        }
    }
    bool Published() noexcept {
        return gPlayerSession->player.CanRollbackScriptTransaction(script)&&
            gFo3ResidentLane.Exclusive(cpu.assetTicket)&&Fo3ResidentInteractionAdmissionCurrent()&&
            gFo3ResidentVisualPlan->CanRollback(gObjects,gFo3VisualPublication)&&
            gFo3ResidentLightPlan->CanRollback(gFo3LightPublication,std::tie(gFo3InteriorLighting,gFo3PlacedLights))&&
            CanRollbackFo3ResidentDoorPlan()&&CanExchangeFo3CollisionMutationSnapshot(cpu.collision.Get())&&
            gFo3ResidentReferencePublicationPlan->Applied()&&gFo3ReferenceState==cpu.candidate&&
            gFo3ScenePublication.Snapshot()==cpu.candidate&&Fo3AcceptsScenePublication(gFo3ScenePublication.Stamp());
    }
};
fo3scene::ResidentExchangeResult ExecuteFo3ResidentPreparedExchange(Fo3ResidentCpuPreparation& cpu,
        fo3player::ScriptTransactionPlan& script) noexcept {
    if(gFo3ResidentExchangeExecuting||gFo3ResidentExchangeRecoveryFailed)return {};
    gFo3ResidentExchangeExecuting=true;
    Fo3ResidentExchangeAdapter adapter{cpu,script};
    const auto result=fo3scene::ExecuteResidentExchange(adapter);
    gFo3ResidentExchangeExecuting=false;
    cpu.settledPublication=gFo3ScenePublication.Stamp();
    cpu.settledVisual=gFo3VisualPublication.Revision();cpu.settledLight=gFo3LightPublication.Revision();
    cpu.settledDoor=GetFo3DoorResourceRevision();cpu.settledCollision=GetFo3CollisionPublicationRevision();cpu.settled=true;
    if(result.status==fo3scene::ResidentExchangeStatus::RecoveryFailed) {
        // Never continue gameplay or persist a mixed resource/canonical world.
        // Keep owners and reservation intact for teardown/restart.
        gFo3ResidentExchangeRecoveryFailed=true;gSceneReady=false;
        if(gPlayerSession)gPlayerSession->saveBlocked=true;
    }
    return result;
}

// Reserved asynchronous owner. Script preparation happens synchronously under
// the reservation; it is never deferred to an asset worker or event callback.
struct Fo3ResidentWorkflowAdapter {
    struct Cleanup {
        Cleanup(){gFo3ResidentWorkflowCleanup=true;}
        ~Cleanup(){gFo3ResidentWorkflowCleanup=false;}
    };
    bool Current(uint64_t ticket,const fo3player::ScriptTransactionPlan& script) const noexcept {
        return gFo3ResidentLane.Owns(ticket)&&!gFo3ResidentExchangeRecoveryFailed&&
            Fo3ResidentLaneContextCurrent()&&CaptureFo3ResidentInteractionActivity().Idle()&&
            gPlayerSession&&!gPlayerSession->saveBlocked&&script.HasProgramProvenance()&&script.HasReferenceChanges()&&
            script.CandidateReferences()&&script.RollbackReferences()&&
            gPlayerSession->player.CanCommitScriptTransaction(script);
    }
    bool Drain(uint64_t ticket){return PollFo3ResidentAssetLane(ticket);}
    bool StartCpu(uint64_t ticket,const Fo3ResidentWorkflowRequest& request,
            const fo3player::ScriptTransactionPlan& script) {
        return StartFo3ResidentCpuPreparation(ticket,request.visuals,request.collision,
            script.CandidateReferences(),script.RollbackReferences(),script.AffectedReferences(),script.ExecutedScripts());
    }
    fo3scene::ResidentCpuProgress CpuProgress(uint64_t ticket) {
        if(!gFo3ResidentLane.Ready(ticket))return fo3scene::ResidentCpuProgress::Pending;
        return gFo3ResidentLane.Successful(ticket)?fo3scene::ResidentCpuProgress::Ready:fo3scene::ResidentCpuProgress::Failed;
    }
    bool TakeCpu(uint64_t ticket,std::unique_ptr<Fo3ResidentCpuPreparation>& packet){return TakeFo3ResidentCpuPreparation(ticket,packet);}
    bool BeginGpu(std::unique_ptr<Fo3ResidentCpuPreparation>& packet){return BeginFo3ResidentGpuStage(packet);}
    fo3scene::GpuStageResult AdvanceGpu(std::unique_ptr<Fo3ResidentCpuPreparation>& packet){return AdvanceFo3ResidentGpuStage(packet);}
    bool Cancel(uint64_t ticket) {
        Cleanup cleanup;
        return CancelFo3ResidentPreparation(ticket);
    }
    fo3scene::ResidentExchangeResult Execute(Fo3ResidentCpuPreparation& packet,
            fo3player::ScriptTransactionPlan& script) noexcept {
        return ExecuteFo3ResidentPreparedExchange(packet,script);
    }
    bool CanFinalize(uint64_t ticket,const Fo3ResidentCpuPreparation& cpu,
            const fo3player::ScriptTransactionPlan& script,const fo3scene::ResidentExchangeResult& outcome) const noexcept {
        using Status=fo3scene::ResidentExchangeStatus;using Stage=fo3scene::ResidentExchangeStage;
        const bool committed=outcome.status==Status::Committed;
        if(outcome.recoveryFailures||outcome.status==Status::RecoveryFailed||
            (committed&&(outcome.applied!=fo3scene::ResidentExchangeBit(Stage::Complete)-1||outcome.failedAt!=Stage::Complete))||
            (outcome.status==Status::Rejected&&outcome.applied)||
            (outcome.status==Status::RolledBack&&!(outcome.applied&fo3scene::ResidentExchangeBit(Stage::Canonical))))return false;
        const auto expected=committed?cpu.candidate:(outcome.status==Status::RolledBack?cpu.rollback:cpu.published);
        return cpu.settled&&cpu.scriptMaster.Matches(script.ExecutedScripts())&&cpu.authored.Matches(cpu.request.cellFormId,cpu.affected)&&
            ticket==cpu.assetTicket&& &cpu==gFo3ResidentPreparedPacket&&
            cpu.collision.Get()==gFo3ResidentPreparedCollision&&cpu.collision.Get()&&
            !gFo3ResidentExchangeExecuting&&!gFo3ResidentExchangeRecoveryFailed&&!gFo3ResidentGpuWork&&
            !gSceneLoad.active&&gSceneReady&&!IsFo3LoadingVisible()&&gPlayerSession&&!gPlayerSession->saveBlocked&&
            CaptureFo3ResidentInteractionActivity().Idle()&&
            !cpu.request.worldspaceFormId&&!gExteriorWorldspaceQ1890&&cpu.request.cellFormId==gCurrentCellFormId&&
            cpu.request.x==gSceneCenterXQ1730&&cpu.request.y==gSceneCenterYQ1730&&cpu.request.z==gSceneFloorZQ1730&&
            gFo3ResidentLane.CanRelease(ticket)&&CaptureFo3ResidentAssetActivity().Quiescent()&&
            cpu.settledPublication==gFo3ScenePublication.Stamp()&&cpu.settledVisual==gFo3VisualPublication.Revision()&&
            cpu.settledLight==gFo3LightPublication.Revision()&&cpu.settledDoor==GetFo3DoorResourceRevision()&&
            cpu.settledCollision==GetFo3CollisionPublicationRevision()&&
            gPlayerSession->player.CanFinalizeScriptTransaction(script,committed)&&
            gFo3ReferenceState==expected&&gFo3ScenePublication.Snapshot()==expected&&Fo3AcceptsScenePublication(cpu.settledPublication)&&
            gFo3ResidentVisualPlan&&gFo3ResidentVisualPlan->CanFinalize(gObjects,gFo3VisualPublication,committed)&&
            gFo3ResidentLightTicket==ticket&&gFo3ResidentLightPlan&&
            gFo3ResidentLightPlan->CanFinalize(gFo3LightPublication,std::tie(gFo3InteriorLighting,gFo3PlacedLights),committed)&&
            gFo3ResidentDoorTicket==ticket&&CanFinalizeFo3ResidentDoorPlan(committed)&&
            gFo3ResidentReferencePublicationTicket==ticket&&gFo3ResidentReferencePublicationPlan&&
            gFo3ResidentReferencePublicationPlan->CanFinalize(gFo3ScenePublication,gFo3ReferenceState,
                gPlayerSession->player.Snapshot().referenceStateRevision,committed)&&
            CanExchangeFo3CollisionMutationSnapshot(cpu.collision.Get());
    }
    bool Reconcile(const fo3scene::ResidentExchangeResult& outcome){return ReconcileFo3ResidentParkedWork(outcome.status);}
    void Retire(Fo3ResidentCpuPreparation& cpu) noexcept {
        DiscardFo3ResidentVisualPlan();DiscardFo3ResidentLightPlan();DiscardFo3ResidentDoorInteractionPlan();
        DiscardFo3ResidentReferencePublicationPlan();gFo3ResidentInteractionAdmission.reset();cpu.collision.Reset();
    }
    bool Release(uint64_t ticket) noexcept {Cleanup cleanup;return ReleaseFo3ResidentAssetLane(ticket);}
    void FinalizationFailed() noexcept {
        gFo3ResidentExchangeRecoveryFailed=true;gSceneReady=false;
        if(gPlayerSession)gPlayerSession->saveBlocked=true;
    }
};
uint64_t BeginFo3ResidentWorkflow(Fo3ResidentWorkflowRequest request,
        const std::function<std::unique_ptr<fo3player::ScriptTransactionPlan>(const fo3player::Player&)>& prepare) {
    if(!prepare||gFo3ResidentWorkflow.Active())return 0;
    const auto ticket=AcquireFo3ResidentAssetLane();
    if(!ticket)return 0;
    try {
        const auto& player=gPlayerSession->player;
        auto script=prepare(player);
        Fo3ResidentWorkflowAdapter adapter;
        if(gFo3ResidentWorkflow.Begin(ticket,script,request,adapter))return ticket;
    }catch(...){/* Preparation failure leaves canonical state and effects alone. */}
    // No resident CPU/GPU job was started by Begin. Ordinary workers stay in
    // their original queues, so this unused reservation can cancel immediately.
    CancelFo3ResidentPreparation(ticket);
    return 0;
}
// The gameplay handler already prepared the exact original event. Reuse it:
// preparing again would evaluate the script twice and could change its results.
uint64_t BeginFo3ResidentPreparedWorkflow(Fo3ResidentWorkflowRequest request,
        std::unique_ptr<fo3player::ScriptTransactionPlan> script) {
    if(!script||!script->HasReferenceChanges()||gFo3ResidentWorkflow.Active())return 0;
    const auto ticket=AcquireFo3ResidentAssetLane();
    if(!ticket)return 0;
    try {
        Fo3ResidentWorkflowAdapter adapter;
        if(gFo3ResidentWorkflow.Begin(ticket,script,request,adapter))return ticket;
    }catch(...){/* A failed reservation never publishes the private candidate. */}
    CancelFo3ResidentPreparation(ticket);
    return 0;
}
bool CancelFo3ResidentWorkflow(uint64_t ticket) noexcept {return gFo3ResidentWorkflow.RequestCancel(ticket);}
void PumpFo3ResidentWorkflow(bool focused) noexcept {
    Fo3ResidentWorkflowAdapter adapter;
    if(!focused) {
        gFo3ResidentWorkflow.Interrupt(adapter);
    } else {
        gFo3ResidentWorkflow.Pump(adapter);
        if(gFo3ResidentGameplayTicket &&
            gFo3ResidentWorkflow.Ticket()==gFo3ResidentGameplayTicket) {
            using Phase=fo3scene::ResidentWorkflowPhase;
            if(gFo3ResidentWorkflow.State()==Phase::Ready) {
                const auto outcome=gFo3ResidentWorkflow.Execute(gFo3ResidentGameplayTicket,adapter);
                Q6H_LOGI("SCRIPT RESIDENT EXCHANGE: ticket=%llu status=%d failedStage=%d",
                    (unsigned long long)gFo3ResidentGameplayTicket,int(outcome.status),int(outcome.failedAt));
            }
            if(gFo3ResidentWorkflow.State()==Phase::Settled &&
                gFo3ResidentWorkflow.Finalize(gFo3ResidentGameplayTicket,adapter)) {
                Q6H_LOGI("SCRIPT RESIDENT FINALIZED: ticket=%llu",
                    (unsigned long long)gFo3ResidentGameplayTicket);
            }
        }
    }
    if(gFo3DialogueResultTicket&&!gFo3ResidentWorkflow.Active()){
        gFo3DialogueCompletedTicket=gFo3DialogueResultTicket;
        gFo3DialogueCompletedStatus=gFo3ResidentWorkflow.Outcome().status==fo3scene::ResidentExchangeStatus::Committed?1:-1;
        gFo3DialogueResultTicket=0;
    }
    if(!gFo3ResidentWorkflow.Active() ||
        (gFo3ResidentGameplayTicket &&
         gFo3ResidentWorkflow.Ticket()!=gFo3ResidentGameplayTicket))
        gFo3ResidentGameplayTicket=0;
}
fo3scene::ResidentExchangeResult ExecuteFo3ResidentWorkflow(uint64_t ticket) noexcept {
    Fo3ResidentWorkflowAdapter adapter;
    return gFo3ResidentWorkflow.Execute(ticket,adapter);
}
bool FinalizeFo3ResidentWorkflow(uint64_t ticket) noexcept {
    Fo3ResidentWorkflowAdapter adapter;
    return gFo3ResidentWorkflow.Finalize(ticket,adapter);
}

#include "world/interaction/fo3-script-activation-runtime.inc"
#include "world/fo3-resident-lifecycle-runtime.inc"

// Dynamic NPC arrivals use the same original ESM/NIF/KF scene-worker pipeline
// as normal actors, but upload only missing actors and never rebuild the world.
struct Q230NpcArrivalBatch {
    std::vector<Q230ActorVisual> actors;
    // CPU decoded assets belong to this worker publication. A cancelled CELL
    // discards them with the batch rather than leaving a global decode cache.
    std::unordered_map<std::string,Q1900PreparedTextureQ19> stagedTextures;
    size_t expandedParts=0u;
    size_t stagedBytes=0u;
};
struct Q230NpcArrivalWork {
    fo3scene::PublicationStamp publication;
    fo3scene::Preparation<Q230NpcArrivalBatch> preparation;
    std::unordered_map<uint32_t,std::array<float,3>> doorArrivals;
    std::unordered_set<uint32_t> pending;
    std::unordered_set<uint32_t> requested;
    size_t actorIndex=0,partIndex=0;
    uint32_t cell=0,world=0;
    bool active=false;
};
static Q230NpcArrivalWork gQ230NpcArrival;
void Q230ResetNpcArrivals() {
    if(gQ230NpcArrival.preparation.Ready()){
        for(auto& actor:gQ230NpcArrival.preparation.Get().actors){
            Q74DeleteGpuObjects(actor.objects);
            for(const auto& entry:actor.generatedTextures)
                gQ234GeneratedTextures.erase(entry.first);
        }
    }
    gQ230NpcArrival.preparation.Reset();
    gQ230NpcArrival.doorArrivals.clear();
    gQ230NpcArrival.pending.clear();
    gQ230NpcArrival.requested.clear();
    gQ230NpcArrival.actorIndex=0;
    gQ230NpcArrival.partIndex=0;
    gQ230NpcArrival.active=false;
}
void Q230PumpNpcArrivals();

void WeaponUpdate(double now,bool back,bool modal);
void WeaponRender(bool alpha);
void WeaponShutdown();
void WeaponPersistWorld();
bool WeaponHeld();
bool WeaponReloadActive();
void WeaponLeftHandPose(fo3vr::V&,fo3vr::R&);
bool Fo3ClosedFist(size_t hand);
float gWeaponHaptic[2]{};
Vec3 gWeaponPalm[2]{};
bool gWeaponPalmValid[2]{};

bool gFo3WeaponSyncPending=false;
// Gameplay callbacks only synchronize world weapons into the live session.
// They never serialize a save, even when resumed after a resident exchange.
void FlushFo3PlayerState() {
    if (!gPlayerSession || gPlayerSession->saveBlocked || gFo3ResidentExchangeRecoveryFailed) return;
    if(Fo3PlayerDead()){gFo3WeaponSyncPending=false;return;}
    if(Fo3ResidentFrameBlocked()){gFo3WeaponSyncPending=true;return;}
    WeaponPersistWorld();
    gFo3WeaponSyncPending=false;
}

static fqpreview::Details Fo3SaveDetails(const fo3title::Pose& arrival) {
    const auto& player=gPlayerSession->player;
    fqpreview::Details d;
    d.level=player.Snapshot().level;
    d.karma=player.Snapshot().karma;
    d.number=++fqpreview::latest;
    d.seconds=static_cast<uint32_t>(std::min(fqpreview::clock.elapsed,double(UINT32_MAX)));
    d.partial=fqpreview::clock.partial;
    std::snprintf(d.name,sizeof(d.name),"%s",player.PlayerName().c_str());
    const auto& worlds=player.Definitions().pipboy.worlds;
    const auto w=worlds.find(arrival.world);
    const auto location=fqpreview::Location(player.CellFullName(arrival.cell),arrival.world,
                                           w==worlds.end()?"":w->second.name);
    std::snprintf(d.location,sizeof(d.location),"%s",location.c_str());
    return d;
}

// Called once at successful scene publication. Capture the destination directly
// because the headset still has the outgoing pose until the next player reset.
bool WriteFo3Checkpoint(const fo3title::Pose& arrival);
void SaveFo3Arrival(const Fo3CellTransitionRequestQ74& request) {
    if(!fqsettings::SaveArrival(request.fastTravel))return;
    if(!gSceneLoad.active || !IsFo3LoadingVisible() || !gSceneReady ||
       gSceneLoad.deathReload || gSceneLoad.manualReload || (gSceneLoad.boot && !gFo3StartupNew) ||
       request.preserveView || !request.valid || !request.cellFormId ||
       !gPlayerSession || gPlayerSession->saveBlocked || Fo3PlayerDead() || Fo3ResidentFrameBlocked()) return;
    if(!std::isfinite(request.x) || !std::isfinite(request.y) ||
       !std::isfinite(request.z) || !std::isfinite(request.rz)) return;
    const fo3title::Pose arrival{request.cellFormId,request.worldspaceFormId,
        request.x,request.y,request.z,request.rz,true};
    WriteFo3Checkpoint(arrival);
}
bool WriteFo3Checkpoint(const fo3title::Pose& arrival){
    if(!arrival.valid || !arrival.cell || !gPlayerSession || gPlayerSession->saveBlocked ||
       Fo3PlayerDead() || Fo3ResidentFrameBlocked())return false;
    fqframehitch::Operation saveTiming("player-save",[](const char* name,uint64_t us){Q6H_LOGI("Q284 SLOW OP name=%s us=%llu",name,(unsigned long long)us);});
    FlushFo3PlayerState();
    std::string error;
    if(gFo3CheckpointPath.empty() || fo3slots::Checkpoint(gFo3CheckpointPath)!=gFo3CheckpointPath)return false;
    const auto previous=gPlayerSession->savePath;
    if(previous!=gFo3CheckpointPath){
        gPlayerSession->savePath=gFo3CheckpointPath;
        gPlayerSession->savedRevision=UINT64_MAX;
    }
    if(!gPlayerSession->Flush(error)) {
        gPlayerSession->savePath=previous;
        Q6H_LOGE("PLAYER SAVE: %s",error.c_str());
    }
    else if(!fo3title::WritePose(gPlayerSession->savePath,arrival)){
        gPlayerSession->savePath=previous;
        Q6H_LOGE("PLAYER SAVE: arrival metadata write failed; state preserved");
    }
    else {
        Q6H_LOGI("PLAYER CHECKPOINT cell=%08X world=%08X",arrival.cell,arrival.world);
        const auto& path=gPlayerSession->savePath;
        auto d=Fo3SaveDetails(arrival);
        if(fo3title::SaveIdentity(path,d.id) && fqpreview::Commit(path,".preview",d))
            fqpreview::Queue({path,d,gSceneLoad.generation});
        else Q6H_LOGE("PLAYER CHECKPOINT preview metadata unavailable");
        return true;
    }
    return false;
}
void FlushFo3DeferredPlayerState() {
    if(gFo3WeaponSyncPending&&!Fo3ResidentFrameBlocked())FlushFo3PlayerState();
}

bool DrainFo3TransitionBackgroundWork();

void StartFo3SceneEnvironmentIndexWorker() {
    if(gSceneLoad.environmentIndexAttempted)return;
    gSceneLoad.environmentIndexAttempted=true;
    const std::string master=fo3assets::FalloutMasterPath();
    if(fo3env::HasRecordIndexQ2210(master)){
        fqloadprofile::Log("ENV_INDEX_CACHE_HIT generation=%llu",
            (unsigned long long)gSceneLoad.generation);
        return;
    }
    if(!gSceneLoad.environmentIndexPreparation.Start(
        [master](fo3env::RecordIndexQ2210& result,const std::atomic<bool>& cancel){
            return fo3env::PrepareRecordIndexQ2210(master,result,cancel);
        }))fqloadprofile::Log("ENV_INDEX_START_FAILED generation=%llu fallback=legacy",
            (unsigned long long)gSceneLoad.generation);
}
void StartFo3SceneEmittanceWorker(uint32_t worldspace){
    if(!worldspace || gSceneLoad.emittanceAttempted)return;
    gSceneLoad.emittanceAttempted=true;
    if(gFo3ExternalEmittanceLoaded && gFo3ExternalEmittanceWorld==worldspace){
        fqloadprofile::Log("XEMI_CACHE_HIT generation=%llu worldspace=%08X",
            (unsigned long long)gSceneLoad.generation,worldspace);
        return;
    }
    if(!gSceneLoad.emittancePreparation.Start(
        [worldspace](Fo3ExternalEmittanceCpuQ2210& result,
                     const std::atomic<bool>& cancel){
            return PrepareFo3ExternalEmittanceQ2210(worldspace,result,&cancel);
        }))fqloadprofile::Log("XEMI_START_FAILED generation=%llu worldspace=%08X fallback=legacy",
            (unsigned long long)gSceneLoad.generation,worldspace);
}

void StartFo3SceneWaterWorker(uint32_t worldspaceFormId) {
    if(!worldspaceFormId || gSceneLoad.waterWorkerAttempted)return;
    gSceneLoad.waterWorkerAttempted=true;
    if(HasFo3WaterCatalogCachedQ2200(worldspaceFormId)) {
        fqloadprofile::Log("WATER_CACHE_HIT generation=%llu worldspace=%08X",
            (unsigned long long)gSceneLoad.generation,worldspaceFormId);
        return;
    }
    if(!gSceneLoad.waterPreparation.Start(
        [worldspaceFormId](Fo3WaterCpuCatalogQ2200& result,
                           const std::atomic<bool>& cancel) {
            return PrepareFo3WaterCatalogQ2200(worldspaceFormId,result,cancel);
        })) {
        fqloadprofile::Log("WATER_WORKER_START_FAILED generation=%llu worldspace=%08X fallback=legacy",
            (unsigned long long)gSceneLoad.generation,worldspaceFormId);
    }
}

void StartFo3SceneDoorWorker(uint32_t cellFormId) {
    // Boot starts with an unresolved CELL=0. Launch only after the real entry
    // cell has been selected by the existing Fallout 3 spawn resolver.
    if(!cellFormId || gSceneLoad.doorWorkerAttempted)return;
    gSceneLoad.doorWorkerAttempted=true;
    if(HasFo3AuthoredDoorAnchorsCachedQ2190(cellFormId)) {
        fqloadprofile::Log("DOOR_CACHE_HIT generation=%llu cell=%08X",
            (unsigned long long)gSceneLoad.generation,cellFormId);
        return;
    }
    if(!gSceneLoad.doorPreparation.Start(
        [cellFormId](Fo3AuthoredDoorCpuCache& result,
                     const std::atomic<bool>& cancel) {
            return PrepareFo3AuthoredDoorAnchorsQ2190(cellFormId,result,cancel);
        })) {
        fqloadprofile::Log("DOOR_WORKER_START_FAILED generation=%llu cell=%08X fallback=legacy",
            (unsigned long long)gSceneLoad.generation,cellFormId);
    }
}

uint64_t Fo3SceneElapsedUs(std::chrono::steady_clock::time_point since) {
    return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now() - since).count());
}

void AbortFo3SceneLoad(const char* reason) {
    if(!gSceneLoad.aborting) {
        gSceneLoad.aborting=true;gSceneLoad.abortReason=reason;
        Q6H_LOGE("SCENE LOAD FAILED: reason=%s oldSceneRetained=1 cancellation=cooperative", reason);
        fqloadprofile::Log("ABORT generation=%llu boot=%d elapsedMs=%.1f reason=%s cpuReady=%d contextApplied=%d objects=%zu uploaded=%zu actors=%zu collisionStarted=%d collisionReady=%d",
            (unsigned long long)gSceneLoad.generation, gSceneLoad.boot?1:0,
            Fo3SceneElapsedUs(gSceneLoad.started)/1000.0, reason,
            gSceneLoad.preparation.Ready()?1:0, gSceneLoad.contextApplied?1:0,
            gSceneLoad.replacement.size(), gSceneLoad.uploadIndex, gSceneLoad.npcActorIndex,
            gSceneLoad.collisionStarted?1:0, gSceneLoad.collisionReady?1:0);
    }
    gSceneLoad.preparation.RequestCancel();gSceneLoad.collisionPreparation.RequestCancel();gSceneLoad.texturePreparation.RequestCancel();
    gSceneLoad.doorPreparation.RequestCancel();
    gSceneLoad.waterPreparation.RequestCancel();
    gSceneLoad.environmentIndexPreparation.RequestCancel();
    gSceneLoad.emittancePreparation.RequestCancel();
    // A superseded scene stays private while an in-flight decoder retires.
    // Render frames keep submitting; only shutdown is allowed to join work.
    if((gSceneLoad.preparation.Active()&&!gSceneLoad.preparation.Ready()) ||
       (gSceneLoad.collisionPreparation.Active()&&!gSceneLoad.collisionPreparation.Ready()) ||
       (gSceneLoad.texturePreparation.Active()&&!gSceneLoad.texturePreparation.Ready()) ||
       (gSceneLoad.doorPreparation.Active()&&!gSceneLoad.doorPreparation.Ready()) ||
       (gSceneLoad.waterPreparation.Active()&&!gSceneLoad.waterPreparation.Ready()) ||
       (gSceneLoad.environmentIndexPreparation.Active()&&!gSceneLoad.environmentIndexPreparation.Ready()) ||
       (gSceneLoad.emittancePreparation.Active()&&!gSceneLoad.emittancePreparation.Ready()))return;
    gSceneLoad.texturePreparation.Reset();gSceneLoad.imageTransfer.Cancel();
    gSceneLoad.texture={};gSceneLoad.textureKey.clear();gSceneLoad.missingTextures.clear();
    gSceneLoad.vertexTransfer.clear();gSceneLoad.vertexOffset=0;gSceneLoad.vertexPending=false;
    Q74DeleteGpuObjects(gSceneLoad.replacement);
    gSceneLoad.collisionPreparation.Reset();
    gSceneLoad.doorPreparation.Reset();
    gSceneLoad.waterPreparation.Reset();
    gSceneLoad.environmentIndexPreparation.Reset();
    gSceneLoad.emittancePreparation.Reset();
    if (gSceneLoad.contextApplied)
        Fo3DynamicOnlyCollisionModelsQ710() = std::move(gSceneLoad.previousCollisionPolicy);
    if (gSceneLoad.preparation.Ready()) {
        for (auto& actor : gSceneLoad.preparation.Get().actors)
            Q74DeleteGpuObjects(actor.objects);
    }
    gQ234GeneratedTextures.clear();
    gSceneLoad.preparation.Reset();
    gSceneLoad.missingTextures.clear();
    gSceneLoad.active = false;
    if (gSceneLoad.generation == GetFo3LoadingGeneration()) CancelFo3Loading();
    if(gSceneLoad.manualReload && gPlayerSession && gSceneReady){
        DiscardFo3PendingCellTransitionQ74();
        fo3notify::Notifications().Enqueue("Load failed. Current game retained.");
        return;
    }
    if(gSceneLoad.deathReload||(gSceneLoad.boot&&!gSceneReady)){
        if(gSceneLoad.deathReload){
            fo3worldscript::ResetSpeech();
            WeaponShutdown();
            gSceneReady=false;
            gExteriorStreamingActiveQ1890=false;
            gFo3WeaponSyncPending=false;
            gFo3Title.saves=fo3title::Saves(fo3title::SaveRoot);
        }
        CancelFo3NotePlayback();gPlayerSession.reset();gFo3Title.open=true;gFo3Title.neutral=false;
        gFo3Title.Notice(gFo3StartupError.empty()?"Could not load the selected game. The save has been preserved. Check logcat for the asset or save error.":gFo3StartupError);}
}

static void Q230RealizeSceneActors(fo3player::Player& player,uint32_t cell,uint32_t world,float x,float y){
    const auto& worlds=player.Definitions().pipboy.worlds;const auto w=worlds.find(world);
    const bool small=w!=worlds.end()&&(w->second.flags&1);
    for(const auto& entry:player.Snapshot().actors){const auto& a=entry.second;
        if(!fo3npc::Resident(cell,world,small,x,y,a.cell,a.world,a.position))continue;
        bool disabled=true;std::string error;
        if(player.ReferenceDisabled(entry.first,disabled,error)&&!disabled)player.RealizeActor(entry.first);
    }
}
bool BeginFo3SceneLoad(const Fo3CellTransitionRequestQ74& request, bool boot, bool deathReload=false,
                       const std::string& manualPath={}) {
    const bool replacing=deathReload || !manualPath.empty();
    if (gSceneLoad.active || (deathReload&&!Fo3PlayerDead())) return false;
    if(!QuiesceFo3ResidentForSceneChange())return false;
    if(replacing){
        DiscardFo3PendingCellTransitionQ74();
        BeginFo3Loading(0,0);
        gFo3StartupError.clear();
    }
    DiscardFo3ResidentGpuStage();
    DiscardFo3ResidentVisualPlan();
    DiscardFo3ResidentLightPlan();
    DiscardFo3ResidentDoorInteractionPlan();
    Q230ResetNpcArrivals();
    gSceneLoad.active = true;
    gSceneLoad.aborting=false;gSceneLoad.abortReason.clear();
    gSceneLoad.boot = boot;
    gSceneLoad.deathReload = deathReload;
    gSceneLoad.manualReload = !manualPath.empty();
    gSceneLoad.contextApplied = false;
    gSceneLoad.doorWorkerAttempted=false;
    gSceneLoad.waterWorkerAttempted=false;
    gSceneLoad.environmentIndexAttempted=false;
    gSceneLoad.emittanceAttempted=false;
    gSceneLoad.doorPreparation.Reset();
    gSceneLoad.waterPreparation.Reset();
    gSceneLoad.environmentIndexPreparation.Reset();
    gSceneLoad.emittancePreparation.Reset();
    gSceneLoad.collisionPreparation.Reset();
    gSceneLoad.collisionStarted = gSceneLoad.collisionComplete = gSceneLoad.collisionReady = false;
    gSceneLoad.collisionUs = 0u;
    gSceneLoad.started = std::chrono::steady_clock::now();
    gSceneLoad.generation = GetFo3LoadingGeneration();
    gSceneLoad.uploadIndex = 0u;
    gSceneLoad.npcActorIndex = gSceneLoad.npcPartIndex = 0u;
    gSceneLoad.npcTexturesInstalled=false;
    gSceneLoad.uploadUs = 0u;
    gSceneLoad.textureDecodeUs=gSceneLoad.textureUploadUs=gSceneLoad.npcUploadUs=0;
    gSceneLoad.peakStagedImageBytes=0;
    gSceneLoad.maxUploadSliceUs = 0u;
    gSceneLoad.worstObjectUploadUs=0u;gSceneLoad.worstObjectPath.clear();
    gSceneLoad.slowObjectUploads=gSceneLoad.skippedObjectUploads=gSceneLoad.slowNpcUploads=0u;
    gSceneLoad.lastProgressUs=fqloadprofile::NowUs();
    gSceneLoad.replacement.clear();
    MarkFo3TransitionWorkStarted();
    Q6H_LOGI("SCENE LOAD BEGIN: boot=%d cell=%08X worldspace=%08X generation=%llu cpuWorker=1",
             boot ? 1 : 0, request.cellFormId, request.worldspaceFormId,
             static_cast<unsigned long long>(gSceneLoad.generation));
    const bool loadPlayer = !gPlayerSession||replacing;
    const auto residentCatalog=gPlayerSession?gPlayerSession->player.SharedDefinitions():nullptr;
    const std::string startupPath=deathReload?gPlayerSession->savePath:!manualPath.empty()?manualPath:gFo3StartupPath;
    const bool startupNew=!replacing&&gFo3StartupNew;
    const uint32_t startupQuest=startupNew?gFo3StartupQuest:0;
    fqloadprofile::Log("BEGIN generation=%llu mode=%s cell=%08X worldspace=%08X playerCatalog=%d sceneReadyBefore=%d",
        (unsigned long long)gSceneLoad.generation,boot?"cold-boot":"transition",
        request.cellFormId,request.worldspaceFormId,loadPlayer?1:0,gSceneReady?1:0);
    // Known transition cells can prefetch immediately. The cold-boot CELL
    // must instead wait for ResolveFo3StartupEntryQ1860 in the CPU worker.
    StartFo3SceneEnvironmentIndexWorker();
    StartFo3SceneDoorWorker(request.cellFormId);
    StartFo3SceneWaterWorker(request.worldspaceFormId);
    StartFo3SceneEmittanceWorker(request.worldspaceFormId);
    if(gPlayerSession&&!replacing)Q230RealizeSceneActors(gPlayerSession->player,request.cellFormId,request.worldspaceFormId,request.x,request.y);
    const auto referenceState=replacing?nullptr:CaptureFo3ReferenceState();
    if (!gSceneLoad.preparation.Start(
            [request, boot, loadPlayer, residentCatalog, referenceState, startupPath, startupNew, startupQuest](Fo3SceneCpuPreparation& result, const std::atomic<bool>& cancel) {
        result.request = request;
        result.referenceState=referenceState;
        auto phase = std::chrono::steady_clock::now();
        if (loadPlayer) {
            if (residentCatalog) {
                result.playerSession = std::make_unique<fo3player::Session>(residentCatalog);
            } else {
                fo3player::Catalog catalog;
                std::string error;
                const auto loadTrigger=[](const std::string& model,fo3pipdata::TriggerPrimitive& shape){
                    std::vector<uint8_t> bytes;
                    return LoadFalloutMeshFile(model,bytes)&&fo3trigger::DecodePhantom(bytes,shape);
                };
                if (!fo3player::LoadCatalog(fo3assets::FalloutMasterPath(),catalog,error,loadTrigger)) {
                    Q6H_LOGE("PLAYER STATE UNAVAILABLE: %s",error.c_str());
                    return false;
                }
                // Keep the original global clock on New Game and the existing
                // legacy fallback when an old save lacks clock data.
                if(!startupNew)catalog.initial.gameHour=fo3devclock::kStartupGameHour;
                result.playerSession = std::make_unique<fo3player::Session>(std::move(catalog));
            }
            auto& session = *result.playerSession;
            session.player.SetScriptEventDiagnostic([](const std::string& message) {
                Q6H_LOGI("SCRIPT EVENT: %s",message.c_str());
            });
            if(!residentCatalog)Q6H_LOGI("GAME START source=%s gameHour=%.6f timeScale=%.1f",
                startupNew?"original-globals":"legacy-development-default",
                session.player.Snapshot().gameHour,session.player.Definitions().gameTimeScale);
            session.savePath = startupPath;
            // Restore into the candidate before publishing any live state.
            if(!startupNew){
                std::string restoreError;
                if(!session.player.Restore(session.savePath,restoreError)){
                    Q6H_LOGE("PLAYER RESTORE FAILED (save retained): %s",restoreError.c_str());
                    if(residentCatalog)result.startupError="Could not reload the previous save. Choose another save from Load.";
                    return false;
                }
                if(session.player.Health()<=0){
                    result.startupError="This save contains a dead player. Choose another save from Load.";
                    return false;
                }
                Q6H_LOGI("PLAYER RESTORED: %s",session.savePath.c_str());
            }
            const auto census=session.player.RegisterOriginalActors();
            Q6H_LOGI("NPC ACHR CENSUS authored=%zu registered=%zu existing=%zu conditional=%zu unsupportedBase=%zu unsupportedPose=%zu cap=%zu",
                census.authored,census.registered,census.alreadyTracked,
                census.disabledOrConditional,census.unsupportedBase,
                census.unsupportedPlacement,census.limitReached);
            if(residentCatalog)session.savedRevision=session.player.Revision();
        }
        if (cancel.load(std::memory_order_acquire)) return false;
        if(startupNew&&result.playerSession){
            auto& player=result.playerSession->player;
            auto plan=player.PrepareNewGameTransaction(startupQuest,result.startupError);
            if(!plan||!player.CommitScriptTransaction(*plan)){
                if(result.startupError.empty())result.startupError="Could not publish original New Game setup";
                Q6H_LOGE("NEW GAME SETUP FAILED: %s",result.startupError.c_str());return false;
            }
        }
        if(result.playerSession)
            result.referenceState=std::make_shared<const fo3world::ReferenceStateSnapshot>(result.playerSession->player.CaptureReferenceState());
        result.playerUs = Fo3SceneElapsedUs(phase);
        phase = std::chrono::steady_clock::now();
        if (boot) {
            fo3title::Pose pose;
            const bool savedPose=!startupNew&&fo3title::ReadPose(startupPath,pose);
            const auto checkpoint=fo3slots::Checkpoint(startupPath);
            if(!startupNew && checkpoint!=startupPath && (!savedPose || checkpoint.empty())){
                result.startupError="Manual save location is missing or damaged.";
                return false;
            }
            const auto* pending=result.playerSession?&result.playerSession->player.Snapshot().playerMove:nullptr;
            if(pending&&pending->marker&&(pending->pending||!savedPose)){
                const auto& move=result.playerSession->player.Snapshot().playerMove;
                result.request={};result.request.destinationDoorRef=move.marker;
                result.request.cellFormId=move.cell;result.request.worldspaceFormId=move.world;
                result.request.x=move.position[0];result.request.y=move.position[1];result.request.z=move.position[2];
                result.request.rx=move.rotation[0];result.request.ry=move.rotation[1];result.request.rz=move.rotation[2];result.request.valid=true;
                Q6H_LOGI("NEW GAME SCRIPT ARRIVAL quest=%08X marker=%08X cell=%08X",startupQuest,move.marker,move.cell);
            } else if(savedPose) {
                result.request={};result.request.cellFormId=pose.cell;result.request.worldspaceFormId=pose.world;
                result.request.x=pose.x;result.request.y=pose.y;result.request.z=pose.z;result.request.rz=pose.yaw;result.request.valid=true;
            } else {
                if(!startupNew)Q6H_LOGI("TITLE SAVE: no matching arrival metadata; using supported legacy Vault cave start");
                if(!ResolveFo3StartupEntryQ1860(result.request,&cancel))return false;
            }
        }
        result.resolveUs = Fo3SceneElapsedUs(phase);
        if (cancel.load(std::memory_order_acquire)) return false;
        phase = std::chrono::steady_clock::now();
        const auto catalog=result.playerSession?result.playerSession->player.SharedDefinitions():residentCatalog;
        if (!LoadFo3ScenePlacements(result.request,result.placements,result.referenceState.get(),false,
                catalog?&catalog->messageActivatorBases:nullptr))return false;
        if (result.request.worldspaceFormId == 0u)
            fo3interior::Load(fo3assets::FalloutMasterPath(), result.request.cellFormId,
                {result.request.x,result.request.y,result.request.z}, result.interiorLighting, result.referenceState.get());
        result.metadataUs = Fo3SceneElapsedUs(phase);
        phase = std::chrono::steady_clock::now();
        result.selected.reserve(result.placements.size() * 2u);
        const auto meshStarted = std::chrono::steady_clock::now();
        // Interiors select authored REFRs before visual filtering or expansion.
        // Exterior selection/streaming remains unchanged.
        if (result.request.worldspaceFormId == 0u)
            result.collisionPlacements = SelectFo3AuthoredCollisionPlacements(result.placements);
        for (const Fo3WorldPlacement& placement : result.placements) {
            if (cancel.load(std::memory_order_acquire)) return false;
            if (Q74ShouldSkipPlacement(placement)) { ++result.skipped; continue; }
            std::vector<CpuObject> parts;
            const uint64_t parseStarted=fqloadprofile::NowUs();
            if (!BuildCpuObjects(placement, parts)) {
                const uint64_t parseUs=fqloadprofile::NowUs()-parseStarted;
                if(parseUs>result.worstMeshParseUs) {
                    result.worstMeshParseUs=parseUs;result.worstMeshPath=placement.modelPath;
                }
                ++result.unsupported;
                continue;
            }
            const uint64_t parseUs=fqloadprofile::NowUs()-parseStarted;
            if(parseUs>result.worstMeshParseUs) {
                result.worstMeshParseUs=parseUs;result.worstMeshPath=placement.modelPath;
            }
            for (CpuObject& part : parts) {
                if (result.request.worldspaceFormId != 0u)
                    result.collisionPlacements.push_back(part.placement);
                // Preserve the existing unsupported-visual policy while moving
                // expansion off-thread; authored collision inputs remain intact.
                if(!PrepareExpandedVertexStreamQ1960(part,result.request.x,result.request.y,result.request.z)) {
                    ++result.unsupported;continue;
                }
                result.selected.push_back(std::move(part));
            }
        }
        result.meshUs=Fo3SceneElapsedUs(meshStarted);
        const auto actorStarted=std::chrono::steady_clock::now();
        if(result.playerSession)Q230RealizeSceneActors(result.playerSession->player,result.request.cellFormId,result.request.worldspaceFormId,result.request.x,result.request.y);
        const auto* sourcePlayer=result.playerSession?&result.playerSession->player:
            (gPlayerSession?&gPlayerSession->player:nullptr);
        std::unordered_set<uint32_t> actorRefs;
        if(sourcePlayer)for(const auto& entry:sourcePlayer->Snapshot().actors){
            bool disabled=true;std::string error;
            if(sourcePlayer->ReferenceDisabled(entry.first,disabled,error)&&!disabled)actorRefs.insert(entry.first);
        }
        Q230PrepareActors(result.request.cellFormId, result.request.worldspaceFormId,
            result.actors,cancel,sourcePlayer?&sourcePlayer->Snapshot().actors:nullptr,
            &actorRefs,sourcePlayer?&sourcePlayer->Definitions():nullptr,result.request.x,result.request.y,sourcePlayer?&sourcePlayer->Snapshot().actorTemplateChoices:nullptr);
        if(!result.actors.empty())result.playerFurniture=result.actors.front().runtime.furniture.scene;
        if(!result.playerFurniture&&sourcePlayer){
            const auto& defs=sourcePlayer->Definitions().pipboy;std::unordered_set<uint32_t> cells{result.request.cellFormId};
            const auto world=defs.worlds.find(result.request.worldspaceFormId);const bool small=world!=defs.worlds.end()&&(world->second.flags&1);
            if(result.request.worldspaceFormId)for(const auto& cell:defs.cellGrids){const auto owner=defs.cellWorlds.find(cell.first);
                if(owner!=defs.cellWorlds.end()&&owner->second==result.request.worldspaceFormId&&(small||(std::abs(cell.second[0]-int(std::floor(result.request.x/4096.f)))<=1&&std::abs(cell.second[1]-int(std::floor(result.request.y/4096.f)))<=1)))cells.insert(cell.first);
            }
            result.playerFurniture=fo3furniture::BuildScene(defs,result.request.cellFormId,result.request.worldspaceFormId,[](const std::string& path,std::vector<uint8_t>& bytes){return LoadFalloutMeshFile(path,bytes);},true,&cells);
        }
        if(result.referenceState)result.actors.erase(std::remove_if(result.actors.begin(),result.actors.end(),
            [&](const Q230ActorVisual& actor){return !result.referenceState->Enabled(actor.source.refFormId,true);}),result.actors.end());
        const auto* actorDefinitions=result.playerSession?&result.playerSession->player.Definitions().pipboy:
            (gPlayerSession?&gPlayerSession->player.Definitions().pipboy:nullptr);
        for(auto& actor:result.actors)Q230CacheDialogueAnimations(actor,actorDefinitions);
        const auto* actorCatalog=result.playerSession?&result.playerSession->player.Definitions():
            (gPlayerSession?&gPlayerSession->player.Definitions():nullptr);
        for(auto& actor:result.actors) {
            Q230CacheCombat(actor,actorCatalog,sourcePlayer?&sourcePlayer->Snapshot().actorTemplateChoices:nullptr);
        }
        result.actorUs=Fo3SceneElapsedUs(actorStarted);
        result.cpuUs = Fo3SceneElapsedUs(phase);
        if (result.selected.size() < 2u) return false;
        phase = std::chrono::steady_clock::now();
        // Restore the proven v215 bounded speculative image decode on the
        // CPU preparation worker. Scene uploads can then reuse the immutable
        // prepared map without decoding a unique texture on every XR frame.
        std::unordered_set<std::string> texturePaths;
        for (const CpuObject& cpu : result.selected) {
            for (const std::string* path : {&cpu.mesh.diffuseTexturePath,
                    &cpu.mesh.normalTexturePath, &cpu.mesh.glowTexturePath,
                    &cpu.mesh.environmentMaskTexturePath}) {
                if (!path->empty()) texturePaths.insert(*path);
            }
        }
        result.uniqueTextures=texturePaths.size();
        for (const std::string& path : texturePaths) {
            if (cancel.load(std::memory_order_acquire)) return false;
            // Bound speculative decoded-image retention. Remaining textures use
            // the existing upload-time decoder; no assets are omitted.
            size_t retainedBytes = 0u;
            {
                std::lock_guard<std::mutex> lock(gQ1900TextureCpuMutexQ19);
                for (const auto& entry : gQ1900PreparedTexturesQ19)
                    retainedBytes += entry.second.texture.rgba.size();
            }
            if (retainedBytes >= 64u * 1024u * 1024u) break;
            const uint64_t decodeStarted=fqloadprofile::NowUs();
            Q1900PrepareTextureCpuQ19(path);
            const uint64_t decodeUs=fqloadprofile::NowUs()-decodeStarted;
            if(decodeUs>result.worstTextureDecodeUs) {
                result.worstTextureDecodeUs=decodeUs;result.worstTexturePath=path;
            }
            ++result.preparedTextures;
        }
        result.textureUs = Fo3SceneElapsedUs(phase);
        return !cancel.load(std::memory_order_acquire);
    })) {
        AbortFo3SceneLoad("worker-start");
        return false;
    }
    return true;
}

bool Q1030InitializeRenderProgramOnly();
bool ProcessQ74TransitionRequest() {
    // Advance once per submitted frame, not once for each stereo eye.
    if (gSceneLoad.lastFrame == gSceneLoadFrame) return false;
    gSceneLoad.lastFrame = gSceneLoadFrame;
    if (!gSceneLoad.active) {
        if(!HasPendingFo3CellTransitionRequestQ74())return false;
        // Keep the original queued request/generation until cooperative
        // cancellation or settlement has released every resident owner.
        if(!QuiesceFo3ResidentForSceneChange())return false;
        Fo3CellTransitionRequestQ74 request;
        if (!ConsumeFo3CellTransitionRequestQ74(request) || !request.valid) return false;
        BeginFo3SceneLoad(request, false);
        return false;
    }
    if(gSceneLoad.aborting){AbortFo3SceneLoad(gSceneLoad.abortReason.c_str());return false;}
    if (gSceneLoad.generation != GetFo3LoadingGeneration()) {
        AbortFo3SceneLoad("superseded-generation");
        return false;
    }
    if(gSceneLoad.boot && !gProgram) {
        if(GetFo3LoadingPresentedFrames()==0)return false;
        fqloading::WorkScope operation("world-shader-compile/link");
        const uint64_t shaderStarted=fqloadprofile::NowUs();
        const bool shaderReady=Q1030InitializeRenderProgramOnly();
        fqloadprofile::Log("SHADER generation=%llu elapsedMs=%.1f compileMs=%.1f success=%d",
            (unsigned long long)gSceneLoad.generation,Fo3SceneElapsedUs(gSceneLoad.started)/1000.0,
            (fqloadprofile::NowUs()-shaderStarted)/1000.0,shaderReady?1:0);
        if(!shaderReady)AbortFo3SceneLoad("render-program");
        return false;
    }
    const uint64_t profileNow=fqloadprofile::NowUs();
    if(profileNow-gSceneLoad.lastProgressUs>=2000000u) {
        gSceneLoad.lastProgressUs=profileNow;
        fqloadprofile::Log("PROGRESS generation=%llu elapsedMs=%.1f cpuReady=%d contextApplied=%d meshesUploaded=%zu liveGpuObjects=%zu actorsDone=%zu collisionStarted=%d collisionReady=%d budgetGpuReady=%d",
            (unsigned long long)gSceneLoad.generation,Fo3SceneElapsedUs(gSceneLoad.started)/1000.0,
            gSceneLoad.preparation.Ready()?1:0,gSceneLoad.contextApplied?1:0,
            gSceneLoad.uploadIndex,gSceneLoad.replacement.size(),gSceneLoad.npcActorIndex,
            gSceneLoad.collisionStarted?1:0,gSceneLoad.collisionPreparation.Ready()?1:0,
            fqloading::budget.gpuReady?1:0);
    }
    if (!gSceneLoad.preparation.Ready()) return false;
    MarkFo3TransitionWorkStarted();
    if (!gSceneLoad.preparation.Successful()) {
        gFo3StartupError=gSceneLoad.preparation.Get().startupError;
        AbortFo3SceneLoad("cpu-preparation");
        return false;
    }
    Fo3SceneCpuPreparation& prepared = gSceneLoad.preparation.Get();
    // On boot, ResolveFo3StartupEntryQ1860 fills in the actual CELL during
    // CPU preparation, leaving the lengthy GPU upload phase for overlap.
    StartFo3SceneDoorWorker(prepared.request.cellFormId);
    StartFo3SceneWaterWorker(prepared.request.worldspaceFormId);
    StartFo3SceneEmittanceWorker(prepared.request.worldspaceFormId);
    // Recheck every frame, including between GPU slices and the collision swap.
    // A prepared projection must never publish over a newer committed save state.
    if (gPlayerSession && !gSceneLoad.deathReload && !gSceneLoad.manualReload && (!prepared.referenceState ||
        prepared.referenceState->revision != gPlayerSession->player.Snapshot().referenceStateRevision)) {
        AbortFo3SceneLoad("reference-state-changed");
        return false;
    }
    const Fo3CellTransitionRequestQ74 request = prepared.request;
    gQ2220UploadWorldspace=request.worldspaceFormId;
    auto& selected = prepared.selected;
    const size_t skipped = prepared.skipped;
    const size_t unsupported = prepared.unsupported;
    if (!gSceneLoad.contextApplied) {
        const uint64_t contextStarted=fqloadprofile::NowUs();
        fqloading::WorkScope operation("scene-context/policy-reset");
        // Retire completed background collision tasks before changing its policy.
        if (!DrainFo3TransitionBackgroundWork()) return false;
        SetFo3TransitionContextQ74(request);
        gFo3LoadingCell.store(request.cellFormId, std::memory_order_release);
        gFo3LoadingWorldspace.store(request.worldspaceFormId, std::memory_order_release);
        gSceneLoad.previousCollisionPolicy = Fo3DynamicOnlyCollisionModelsQ710();
        ClearFo3CollisionPolicyQ710();
        ConfigureFo3CollisionPolicyQ710(prepared.placements);
        ResetFo3CollisionSceneCache();
        gQ2013ExteriorWarmupPending = request.worldspaceFormId == 0x0000003Cu && IsFo3LoadingVisible();
        gQ2013ExteriorWarmupStarted = std::chrono::steady_clock::time_point{};
        gFo3LoadingWarmupWarned = false;
        gSceneLoad.replacement.reserve(selected.size());
        gSceneLoad.contextApplied = true;
        size_t expandedBytes=0;
        for(const auto& cpu:selected)expandedBytes+=cpu.q1960ExpandedVertices.size()*sizeof(float);
        Q6H_LOGI("SCENE WORKER TIMELINE: queuedUs=%llu executionUs=%llu cpuReadyElapsedUs=%llu expandedBytes=%zu texturePredecode=bounded-worker",
            (unsigned long long)gSceneLoad.preparation.QueueDelayUs(),(unsigned long long)gSceneLoad.preparation.ExecutionUs(),
            (unsigned long long)Fo3SceneElapsedUs(gSceneLoad.started),expandedBytes);
        Q6H_LOGI("SCENE CPU READY: boot=%d cell=%08X placements=%zu shapes=%zu resolveUs=%llu playerUs=%llu metadataUs=%llu cpuUs=%llu textureUs=%llu preparedTextures=%zu",
                 gSceneLoad.boot ? 1 : 0, request.cellFormId, prepared.placements.size(), selected.size(),
                 static_cast<unsigned long long>(prepared.resolveUs),
                 static_cast<unsigned long long>(prepared.playerUs),
                 static_cast<unsigned long long>(prepared.metadataUs),
                 static_cast<unsigned long long>(prepared.cpuUs),
                 static_cast<unsigned long long>(prepared.textureUs), prepared.preparedTextures);
        fqloadprofile::Log("CPU_READY generation=%llu elapsedMs=%.1f queueMs=%.1f workerMs=%.1f playerMs=%.1f resolveMs=%.1f placementsMs=%.1f meshesMs=%.1f actorsMs=%.1f texturePredecodeMs=%.1f contextMs=%.1f placements=%zu meshes=%zu actors=%zu texturesUnique=%zu texturesPredecoded=%zu worstMeshParseMs=%.1f worstMesh=%s worstTextureDecodeMs=%.1f worstTexture=%s",
            (unsigned long long)gSceneLoad.generation,Fo3SceneElapsedUs(gSceneLoad.started)/1000.0,
            gSceneLoad.preparation.QueueDelayUs()/1000.0,gSceneLoad.preparation.ExecutionUs()/1000.0,
            prepared.playerUs/1000.0,prepared.resolveUs/1000.0,prepared.metadataUs/1000.0,
            prepared.meshUs/1000.0,prepared.actorUs/1000.0,prepared.textureUs/1000.0,
            (fqloadprofile::NowUs()-contextStarted)/1000.0,prepared.placements.size(),
            selected.size(),prepared.actors.size(),prepared.uniqueTextures,prepared.preparedTextures,
            prepared.worstMeshParseUs/1000.0,prepared.worstMeshPath.c_str(),
            prepared.worstTextureDecodeUs/1000.0,prepared.worstTexturePath.c_str());
    }
    if(request.worldspaceFormId==0u || request.worldspaceFormId==0x3Cu || request.worldspaceFormId==0xA74u) {
            if (!gSceneLoad.collisionStarted) {
                // Existing CELL collision workers are drained before contextApplied.
                // Player queries and hidden-world draws are paused under the loader;
                // only this worker may write the placement cache until publication.
                std::vector<Fo3WorldPlacement> source = std::move(prepared.collisionPlacements);
                gSceneLoad.collisionStarted = gSceneLoad.collisionPreparation.Start(
                    [request, source = std::move(source)](Fo3SceneCollisionPreparation& out,
                                                       const std::atomic<bool>& cancelled) {
                    const auto started = std::chrono::steady_clock::now();
                    for (const auto& placement : source) {
                        if (cancelled.load(std::memory_order_acquire)) return false;
                        if (request.worldspaceFormId == 0x0000003Cu) {
                            const int32_t gx = static_cast<int32_t>(std::floor(placement.x / 4096.0f));
                            const int32_t gy = static_cast<int32_t>(std::floor(placement.y / 4096.0f));
                            const int32_t tx = static_cast<int32_t>(std::floor(request.x / 4096.0f));
                            const int32_t ty = static_cast<int32_t>(std::floor(request.y / 4096.0f));
                            if (std::abs(gx-tx)>1 || std::abs(gy-ty)>1) continue;
                        }
                        out.placements.push_back(placement);
                        size_t triangles = 0u;
                        if (!PrimeFo3CollisionPlacementCacheQ1820(placement,
                                request.x, request.y, request.z, SCENE_FORWARD, FLOOR_Y,
                                FO3_UNITS_PER_METRE, &triangles)) return false;
                    }
                    if (cancelled.load(std::memory_order_acquire)) return false;
                    const bool ready = PrepareFo3CollisionSnapshotQ1930(out.placements,
                        request.x, request.y, request.z, SCENE_FORWARD, FLOOR_Y,
                        FO3_UNITS_PER_METRE, &out.token, request.worldspaceFormId != 0u, request.cellFormId);
                    out.elapsedUs = Fo3SceneElapsedUs(started);
                    return ready;
                });
                if (!gSceneLoad.collisionStarted) {
                    AbortFo3SceneLoad("collision-worker-start");
                }
                if(!gSceneLoad.collisionStarted)return false;
            }
    }
    // v217 recovery: restore v215's proven complete GL object upload.
    // The v216 staged pipeline made formerly optional unsupported mesh/NPC
    // parts fatal, aborting first boot and exposing an empty tinted world.
    // Keep the v216 isolated XR loading path and measured shared scheduler,
    // but do not publish an unpopulated VBO or require every optional shape.
    if (!fqloading::Allow()) return false;
    const auto uploadStarted = std::chrono::steady_clock::now();
    if (gSceneLoad.uploadIndex < selected.size()) {
        do {
            CpuObject& cpu = selected[gSceneLoad.uploadIndex++];
            GpuObject gpu;
            const uint64_t modelStarted=fqloadprofile::NowUs();
            const bool modelUploaded=UploadCpuObject(cpu, request.x, request.y, request.z, gpu);
            const uint64_t modelUs=fqloadprofile::NowUs()-modelStarted;
            if(modelUs>gSceneLoad.worstObjectUploadUs) {
                gSceneLoad.worstObjectUploadUs=modelUs;gSceneLoad.worstObjectPath=cpu.placement.modelPath;
            }
            if(modelUs>=16000u) {
                ++gSceneLoad.slowObjectUploads;
                if(gSceneLoad.slowObjectUploads<=12u)
                    fqloadprofile::Log("SLOW_MESH generation=%llu elapsedMs=%.1f modelMs=%.1f ref=%08X model=%s result=%d",
                        (unsigned long long)gSceneLoad.generation,Fo3SceneElapsedUs(gSceneLoad.started)/1000.0,
                        modelUs/1000.0,cpu.placement.refFormId,cpu.placement.modelPath.c_str(),modelUploaded?1:0);
            }
            if (modelUploaded) {
                gSceneLoad.replacement.push_back(std::move(gpu));
            } else {
                ++gSceneLoad.skippedObjectUploads;
                if(gSceneLoad.skippedObjectUploads<=12u)
                    fqloadprofile::Log("MESH_SKIPPED generation=%llu ref=%08X model=%s",
                        (unsigned long long)gSceneLoad.generation,cpu.placement.refFormId,cpu.placement.modelPath.c_str());
                Q6H_LOGW("SCENE OPTIONAL MESH SKIPPED: ref=%08X model=%s uploadFailed=1",
                    cpu.placement.refFormId,cpu.placement.modelPath.c_str());
                // Preserve v215's cleanup; cached material textures and
                // shared geometry are not independently owned by this failed part.
                if (gpu.vbo) glDeleteBuffers(1, &gpu.vbo);
                if (gpu.q236IndexBuffer) glDeleteBuffers(1,&gpu.q236IndexBuffer);
                if (gpu.vao) glDeleteVertexArrays(1, &gpu.vao);
            }
            // Release transformed/expanded CPU buffers after their GPU upload.
            cpu = CpuObject{};
        } while (gSceneLoad.uploadIndex < selected.size() &&
                 Fo3SceneElapsedUs(uploadStarted) < 4000u &&
                 fqloading::Allow());
        const uint64_t sliceUs = Fo3SceneElapsedUs(uploadStarted);
        gSceneLoad.uploadUs += sliceUs;
        gSceneLoad.maxUploadSliceUs = std::max(gSceneLoad.maxUploadSliceUs, sliceUs);
        return false; // collision/finalization starts on a clean following frame
    }
    if (gSceneLoad.npcActorIndex < prepared.actors.size()) {
        auto& actor = prepared.actors[gSceneLoad.npcActorIndex];
        if (gSceneLoad.npcPartIndex == 0u) {
            for (auto& entry : actor.generatedTextures)
                gQ234GeneratedTextures[entry.first] = std::move(entry.second);
        }
        if (gSceneLoad.npcPartIndex < actor.parts.size()) {
            auto& part = actor.parts[gSceneLoad.npcPartIndex++];
            const uint64_t npcStarted=fqloadprofile::NowUs();
            const bool npcUploaded=Q230UploadActorPart(actor, part, request.x, request.y, request.z);
            const uint64_t npcUs=fqloadprofile::NowUs()-npcStarted;
            gSceneLoad.npcUploadUs+=npcUs;
            if(npcUs>=16000u) {
                ++gSceneLoad.slowNpcUploads;
                if(gSceneLoad.slowNpcUploads<=12u)
                    fqloadprofile::Log("SLOW_NPC generation=%llu partMs=%.1f ref=%08X part=%zu success=%d",
                        (unsigned long long)gSceneLoad.generation,npcUs/1000.0,
                        actor.source.refFormId,gSceneLoad.npcPartIndex-1u,npcUploaded?1:0);
            }
            if(!npcUploaded)
                Q6H_LOGW("SCENE OPTIONAL NPC PART SKIPPED: ref=%08X part=%zu",
                    actor.source.refFormId,gSceneLoad.npcPartIndex-1u);
            return false;
        }
        for (const auto& entry : actor.generatedTextures)
            gQ234GeneratedTextures.erase(entry.first);
        actor.generatedTextures.clear();
        actor.parts.clear();
        ++gSceneLoad.npcActorIndex;
        gSceneLoad.npcPartIndex = 0u;
        return false;
    }
    auto& replacement = gSceneLoad.replacement;
    if (replacement.size() < 2u) {
        AbortFo3SceneLoad("gpu-upload-too-small");
        return false;
    }
    if (!gSceneLoad.collisionComplete) {
        const bool backgroundExterior = request.worldspaceFormId == 0x0000003Cu ||
                                        request.worldspaceFormId == 0x00000A74u;
        if (backgroundExterior || request.worldspaceFormId == 0u) {
            if (!gSceneLoad.collisionPreparation.Ready()) return false;
            if (!gSceneLoad.collisionPreparation.Successful()) {
                AbortFo3SceneLoad("collision-preparation");
                return false;
            }
            // Keep the immutable token pending. Publish in the same render-thread
            // turn as the visual swap, after the final generation check.
        } else {
            // Other exterior worldspaces retain their existing synchronous path.
            SetNextFo3CollisionExteriorModeQ1931(request.worldspaceFormId != 0u);
            const auto started = std::chrono::steady_clock::now();
            gSceneLoad.collisionReady = InitializeFo3CollisionOverlay(prepared.collisionPlacements,
                request.x, request.y, request.z, SCENE_FORWARD, FLOOR_Y, FO3_UNITS_PER_METRE);
            gSceneLoad.collisionUs = Fo3SceneElapsedUs(started);
            if(!gSceneLoad.collisionReady){AbortFo3SceneLoad("collision-preparation");return false;}
        }
        gSceneLoad.collisionComplete = true;
        return false; // Commit/environment/terrain gets a separate submitted frame.
    }
    // Do not make the critical scene publication wait for synchronous ESM door
    // scanning. Its independent worker normally finishes during GPU uploads.
    // Delayed workers keep the original loading scene visible and responsive.
    if(gSceneLoad.doorPreparation.Active()&&!gSceneLoad.doorPreparation.Ready())return false;
    if(gSceneLoad.waterPreparation.Active()&&!gSceneLoad.waterPreparation.Ready())return false;
    if(gSceneLoad.environmentIndexPreparation.Active()&&!gSceneLoad.environmentIndexPreparation.Ready())return false;
    if(gSceneLoad.emittancePreparation.Active()&&!gSceneLoad.emittancePreparation.Ready())return false;
    // Admission precedes the atomic collision/visual commit. Never yield after
    // consuming the collision token and before completing visual publication.
    if(!fqloading::Allow())return false;
    if (gSceneLoad.collisionStarted) {
        auto& collision = gSceneLoad.collisionPreparation.Get();
        uint64_t swapUs = 0u;
        gSceneLoad.collisionReady = PublishFo3CollisionSnapshotQ1930(collision.token, &swapUs);
        collision.token = 0u;
        gSceneLoad.collisionUs = collision.elapsedUs + swapUs;
        if (!gSceneLoad.collisionReady) {
            AbortFo3SceneLoad("collision-publication");
            return false;
        }
        fqloadprofile::Log("COLLISION_READY generation=%llu elapsedMs=%.1f queueMs=%.1f workerMs=%.1f prepareMs=%.1f swapMs=%.1f placements=%zu",
            (unsigned long long)gSceneLoad.generation,Fo3SceneElapsedUs(gSceneLoad.started)/1000.0,
            gSceneLoad.collisionPreparation.QueueDelayUs()/1000.0,
            gSceneLoad.collisionPreparation.ExecutionUs()/1000.0,collision.elapsedUs/1000.0,
            swapUs/1000.0,collision.placements.size());
        Q6H_LOGI("SCENE COLLISION READY: placements=%zu prepareUs=%llu swapUs=%llu background=1",
                 collision.placements.size(),
                 static_cast<unsigned long long>(collision.elapsedUs),
                 static_cast<unsigned long long>(swapUs));
        gSceneLoad.collisionPreparation.Reset();
    }
    const bool collisionReady = gSceneLoad.collisionReady;
    const uint64_t collisionUs = gSceneLoad.collisionUs;
    fqloading::WorkScope publicationOperation("scene-publication/environment/terrain");
    const auto finalizationStarted = std::chrono::steady_clock::now();
    uint64_t lastFinalizeStamp=fqloadprofile::NowUs();
    const auto markFinalization=[&](const char* stage) {
        const uint64_t now=fqloadprofile::NowUs();
        const double intervalMs=(now-lastFinalizeStamp)/1000.0;
        const double cumulativeMs=Fo3SceneElapsedUs(finalizationStarted)/1000.0;
        lastFinalizeStamp=now;
        if(intervalMs>=1.0)
            fqloadprofile::Log("FINALIZE_STEP generation=%llu stage=%s stepMs=%.1f cumulativeMs=%.1f",
                (unsigned long long)gSceneLoad.generation,stage,intervalMs,cumulativeMs);
    };
    if(gSceneLoad.environmentIndexPreparation.Active()){
        if(gSceneLoad.environmentIndexPreparation.Successful()){
            auto& packet=gSceneLoad.environmentIndexPreparation.Get();
            fqloadprofile::Log("ENV_INDEX_READY generation=%llu queueMs=%.1f workerMs=%.1f scanMs=%.1f indexed=%zu",
                (unsigned long long)gSceneLoad.generation,
                gSceneLoad.environmentIndexPreparation.QueueDelayUs()/1000.0,
                gSceneLoad.environmentIndexPreparation.ExecutionUs()/1000.0,
                packet.scanUs/1000.0,packet.records.size());
            (void)fo3env::PublishRecordIndexQ2210(std::move(packet));
        }else fqloadprofile::Log("ENV_INDEX_FAILED generation=%llu fallback=legacy",
            (unsigned long long)gSceneLoad.generation);
        gSceneLoad.environmentIndexPreparation.Reset();
    }
    if(gSceneLoad.emittancePreparation.Active()){
        if(gSceneLoad.emittancePreparation.Successful() &&
           gSceneLoad.emittancePreparation.Get().worldspace==request.worldspaceFormId){
            auto& packet=gSceneLoad.emittancePreparation.Get();
            fqloadprofile::Log("XEMI_WORKER_READY generation=%llu worldspace=%08X queueMs=%.1f workerMs=%.1f scanMs=%.1f entries=%zu",
                (unsigned long long)gSceneLoad.generation,request.worldspaceFormId,
                gSceneLoad.emittancePreparation.QueueDelayUs()/1000.0,
                gSceneLoad.emittancePreparation.ExecutionUs()/1000.0,
                packet.scanUs/1000.0,packet.entries.size());
            (void)PublishFo3ExternalEmittanceQ2210(std::move(packet));
        }else fqloadprofile::Log("XEMI_WORKER_FAILED generation=%llu worldspace=%08X fallback=legacy",
            (unsigned long long)gSceneLoad.generation,request.worldspaceFormId);
        gSceneLoad.emittancePreparation.Reset();
    }
    markFinalization("publish-environment-prefetch");
    const size_t oldObjects = gObjects.size();
    if (prepared.playerSession) {
        if(gSceneLoad.manualReload){
            gFo3StartupNew=false;
            gFo3StartupQuest=0;
        }
        if(gSceneLoad.deathReload || gSceneLoad.manualReload){
            fo3worldscript::ResetSpeech();
            WeaponShutdown();
        }
        CancelFo3NotePlayback();
        gPlayerSession = std::move(prepared.playerSession);
        gFo3CheckpointPath=fo3slots::Checkpoint(gPlayerSession->savePath);
        if(!gSceneLoad.deathReload)fqpreview::clock.Restore(gPlayerSession->savePath,gFo3StartupNew);
        gPlayerSession->player.SetInventoryScriptPublisher([](auto plan){
            std::string error;return gPlayerSession&&PublishFo3DialogueReferences(gPlayerSession->player,*plan,error);
        });
        gFo3WeaponSyncPending=false;
        const auto& p = gPlayerSession->player;
        Q6H_LOGI("PLAYER STATE READY: level=%u HP=%.1f/%.1f AP=%.1f/%.1f weight=%.2f/%.1f stacks=%zu items=%zu saveBlocked=%d",
            p.Snapshot().level, p.Health(), p.MaxHealth(), p.ActionPoints(), p.MaxActionPoints(),
            p.InventoryWeight(), p.CarryCapacity(), p.Snapshot().inventory.size(), p.Definitions().items.size(),
            gPlayerSession->saveBlocked ? 1 : 0);
    }
    gFo3ReferenceState=prepared.referenceState;
    gFo3ScenePublication.Publish(prepared.referenceState);
    if (gPlayerSession) RefreshFo3RemovedCollisionRefs();
    if(request.travelHours>0&&gPlayerSession){
        const bool advanced=gPlayerSession->player.AdvanceGameHours(request.travelHours);
        Q6H_LOGI("FAST TRAVEL ARRIVED marker=%08X elapsedHours=%.3f clockAdvanced=%d",request.destinationDoorRef,request.travelHours,advanced);
    }
    gPlayerSeat.Reset();gPlayerSeat.scene=std::move(prepared.playerFurniture);gPlayerSeatFade=0;
    Q74DeleteGpuObjects(gObjects);
    Q230DeleteNpcActors();
    gQ230NpcActors = std::move(prepared.actors);++gQ230NpcResidenceRevision;
    for (auto& actor : gQ230NpcActors)
        actor.animationStart = Fo3GameplayNow();
    gObjects = std::move(replacement);
    gFo3RetainedSwitches.clear();gFo3DormantSwitches.clear();
    for(const auto& object:gObjects)if(object.retainedSwitch&&gFo3RetainedSwitches.insert(object.refFormId).second){
        bool disabled=true;
        std::string error;
        if(!gPlayerSession||!gPlayerSession->player.ReferenceDisabled(object.refFormId,disabled,error)||disabled){
            SetFo3RetainedCollisionEnabled(object.refFormId,false);
            gFo3DormantSwitches.insert(object.refFormId);
        }
    }
    // Worker was published before this swap; defer missing XEMI binding until
    // all pending meshes are owned by the new scene. One fallback scan per scene
    // (never per object) preserves authored region/light colours on worker errors.
    if(request.worldspaceFormId != 0u &&
       (!gFo3ExternalEmittanceLoaded ||
        gFo3ExternalEmittanceWorld != request.worldspaceFormId)){
        fqloadprofile::Log("XEMI_SCENE_FALLBACK generation=%llu worldspace=%08X",
            (unsigned long long)gSceneLoad.generation,request.worldspaceFormId);
        LoadFo3ExternalEmittance(request.worldspaceFormId);
    }
    const size_t rebound=RebindFo3PublishedEmittanceQ2220(request.worldspaceFormId);
    fqloadprofile::Log("XEMI_GPU_REBIND generation=%llu worldspace=%08X rebound=%zu objects=%zu",
        (unsigned long long)gSceneLoad.generation,request.worldspaceFormId,
        rebound,gObjects.size());
    markFinalization("retire-and-replace-world-actors");
    if(++gQ2400DoorSceneSerial==0u) gQ2400DoorSceneSerial=1u;
    gSceneReady = !gObjects.empty();
    gSceneCenterXQ1730 = request.x;
    gSceneCenterYQ1730 = request.y;
    gSceneFloorZQ1730 = request.z;
    gLoggedFirstDraw = false;
    gShadowDirtyQ1050 = true;
    gShadowReadyQ1050 = false;
    SetFo3TerrainShadowQ1050(gShadowDepthQ1050,gLightMvpQ1050,false);

    size_t triangles = 0u;
    size_t realDiffuse = 0u;
    size_t realNormal = 0u;
    for (const GpuObject& object : gObjects) {
        triangles += static_cast<size_t>(object.vertexCount / 3);
        if (object.realDiffuse) ++realDiffuse;
        if (object.realNormal) ++realNormal;
    }

    if(gPlayerSession){
        const auto& move=gPlayerSession->player.Snapshot().playerMove;
        if(move.pending&&move.cell==request.cellFormId&&move.world==request.worldspaceFormId&&
           move.position==std::array<float,3>{request.x,request.y,request.z})gPlayerSession->player.AcknowledgePlayerMove();
    }
    CompleteFo3CellTransitionQ74(request.cellFormId);
    markFinalization("complete-cell-transition");
    gCurrentCellFormId = request.cellFormId;
    if(gSceneLoad.doorPreparation.Active()) {
        if(gSceneLoad.doorPreparation.Successful()) {
            auto& door=gSceneLoad.doorPreparation.Get();
            fqloadprofile::Log("DOOR_WORKER_READY generation=%llu cell=%08X queueMs=%.1f workerMs=%.1f scanMs=%.1f anchors=%zu records=%zu",
                (unsigned long long)gSceneLoad.generation,request.cellFormId,
                gSceneLoad.doorPreparation.QueueDelayUs()/1000.0,
                gSceneLoad.doorPreparation.ExecutionUs()/1000.0,
                door.preparationUs/1000.0,door.anchors.size(),door.scannedRecords);
            PublishFo3AuthoredDoorAnchorsQ2190(std::move(door));
        } else {
            fqloadprofile::Log("DOOR_WORKER_FAILED generation=%llu cell=%08X fallback=legacy",
                (unsigned long long)gSceneLoad.generation,request.cellFormId);
        }
        gSceneLoad.doorPreparation.Reset();
    }
    PrimeFo3AuthoredDoorAnchorsQ1870(gCurrentCellFormId);
    markFinalization("publish-authored-door-cache");

    if (request.worldspaceFormId != 0u) {
        gExteriorStreamingActiveQ1890 = true;
        gExteriorWorldspaceQ1890 = request.worldspaceFormId;
        gExteriorPersistentCellQ1890 = request.cellFormId;
        gExteriorOriginXQ1890 = request.x;
        gExteriorOriginYQ1890 = request.y;
        gExteriorOriginZQ1890 = request.z;
        gExteriorWindowGridXQ1890 = static_cast<int32_t>(
            std::floor(request.x / Q1890_EXTERIOR_CELL_SIZE));
        gExteriorWindowGridYQ1890 = static_cast<int32_t>(
            std::floor(request.y / Q1890_EXTERIOR_CELL_SIZE));
        gExteriorWindowGenerationQ1890 = 0u;
        Q6H_LOGI("Q16.27 STREAM CONTEXT: active=1 worldspace=%08X persistent=%08X grid=(%d,%d) originXTEL=(%.2f %.2f %.2f) residentRadius=2 activeRadius=1 collisionRadius=1 terrainRadius=3 rebuildMode=5x5-visible+7x7-warm+cached-3x3-collision+7x7-terrain+progressive-Level4-LOD",
                 gExteriorWorldspaceQ1890, gExteriorPersistentCellQ1890,
                 gExteriorWindowGridXQ1890, gExteriorWindowGridYQ1890,
                 gExteriorOriginXQ1890, gExteriorOriginYQ1890,
                 gExteriorOriginZQ1890);
    } else {
        gExteriorStreamingActiveQ1890 = false;
        gExteriorWorldspaceQ1890 = 0u;
        gExteriorPersistentCellQ1890 = 0u;
        Q6H_LOGI("Q16.27 STREAM CONTEXT: active=0 reason=interior");
    }
    if (request.worldspaceFormId != 0u) {
        gFo3LightPublication.Changed();
        gFo3InteriorLighting = {};
        LoadFo3CellEnvironment(request.cellFormId, request.worldspaceFormId, request.x, request.y);
    } else {
        PublishFo3InteriorLighting(std::move(prepared.interiorLighting));
    }
    markFinalization("scene-environment");
    for(auto& object:gQ210PlayerBody) object.interiorLightFrame=UINT64_MAX;
    PrepareFo3InteriorSceneLights();
    markFinalization("interior-scene-lights");
    if (gFo3Environment.interior) {
        int maximum=0;size_t zero=0;
        for(const auto& object:gObjects){maximum=std::max(maximum,object.interiorLights.count);if(!object.interiorLights.count)++zero;}
        Q6H_LOGI("INTERIOR LIGHT SHADER cell=%08X objectMaximum=%d budget=%d objectsWithoutLocal=%zu objects=%zu actorSelection=skinned-bounds stereoShared=1",
            request.cellFormId,maximum,FO3_SHADER_LIGHTS,zero,gObjects.size());
    }
    ResetFo3InteriorExposureHistory();
    markFinalization("exposure-reset");
    Q6H_LOGI("Q20.9A WATER TRANSITION DISPATCH: cell=%08X worldspace=%08X XTEL=(%.2f %.2f %.2f) exteriorStreaming=%d",
             request.cellFormId, request.worldspaceFormId,
             request.x, request.y, request.z,
             gExteriorStreamingActiveQ1890 ? 1 : 0);
    if (request.worldspaceFormId != 0u) {
        if(gSceneLoad.waterPreparation.Active()) {
            if(gSceneLoad.waterPreparation.Successful() &&
               gSceneLoad.waterPreparation.Get().worldspace==request.worldspaceFormId) {
                auto& catalog=gSceneLoad.waterPreparation.Get();
                fqloadprofile::Log("WATER_WORKER_READY generation=%llu worldspace=%08X queueMs=%.1f workerMs=%.1f scanMs=%.1f cells=%zu types=%zu",
                    (unsigned long long)gSceneLoad.generation,request.worldspaceFormId,
                    gSceneLoad.waterPreparation.QueueDelayUs()/1000.0,
                    gSceneLoad.waterPreparation.ExecutionUs()/1000.0,
                    catalog.scanUs/1000.0,catalog.cells.size(),catalog.types.size());
                (void)PublishFo3WaterCatalogQ2200(std::move(catalog));
            } else {
                fqloadprofile::Log("WATER_WORKER_FAILED generation=%llu worldspace=%08X fallback=legacy",
                    (unsigned long long)gSceneLoad.generation,request.worldspaceFormId);
            }
            gSceneLoad.waterPreparation.Reset();
        }
        markFinalization("water-catalog-publish");
        const bool q209aWaterLoaded =
            LoadFo3WaterSceneQ2070(request.worldspaceFormId, request.x, request.y);
        Q6H_LOGI("Q20.9A WATER TRANSITION RESULT: worldspace=%08X loaded=%d nearbyWaterCells=%zu",
                 request.worldspaceFormId,
                 q209aWaterLoaded ? 1 : 0,
                 GetFo3WaterCellsQ2070().size());
    } else {
        ClearFo3WaterSceneQ2070();
        Q6H_LOGI("Q20.9A WATER TRANSITION RESULT: worldspace=00000000 loaded=0 nearbyWaterCells=0 reason=interior-or-missing-WRLD");
    }
    markFinalization("scene-water");
    // Rebuild Q14.0 from the corrected region weather/XCIM on the first frame.
    fo3tod::gRuntime = {};
    fo3tod::gAppliedOnce = false;
    fo3tod::gLastPredictedNs = 0;
    fo3tod::gLastLoggedHour = -1;
    fo3tod::gLastLoggedPhase.clear();
    markFinalization("time-weather-reset");
    SaveFo3Arrival(request);
    markFinalization("flush-player-state");
    Q6H_LOGI("Q7.4 SCENE SWAP READY: cell=%08X worldspace=%08X oldObjects=%zu newObjects=%zu triangles=%zu realDiffuse=%zu realNormal=%zu skippedMarkersEffects=%zu unsupported=%zu collisionReady=%d XTELorigin=1 orientationPreserved=1",
             request.cellFormId, request.worldspaceFormId,
             oldObjects, gObjects.size(), triangles, realDiffuse, realNormal,
             skipped, unsupported, collisionReady ? 1 : 0);
    prepared.textureUs=gSceneLoad.textureDecodeUs;
    Q6H_LOGI("SCENE UPLOAD TIMELINE: textureDecodeUs=%llu textureUploadApiUs=%llu npcUploadApiUs=%llu peakStagedImageBytes=%zu",
        (unsigned long long)gSceneLoad.textureDecodeUs,(unsigned long long)gSceneLoad.textureUploadUs,
        (unsigned long long)gSceneLoad.npcUploadUs,gSceneLoad.peakStagedImageBytes);
    Q6H_LOGI("SCENE LOAD READY: boot=%d cell=%08X resolveUs=%llu metadataUs=%llu cpuUs=%llu textureUs=%llu uploadUs=%llu maxUploadSliceUs=%llu collisionUs=%llu finalizationUs=%llu totalUs=%llu exteriorWarmupPending=%d",
             gSceneLoad.boot ? 1 : 0, request.cellFormId,
             static_cast<unsigned long long>(prepared.resolveUs),
             static_cast<unsigned long long>(prepared.metadataUs),
             static_cast<unsigned long long>(prepared.cpuUs),
             static_cast<unsigned long long>(prepared.textureUs),
             static_cast<unsigned long long>(gSceneLoad.uploadUs),
             static_cast<unsigned long long>(gSceneLoad.maxUploadSliceUs),
             static_cast<unsigned long long>(collisionUs),
             static_cast<unsigned long long>(Fo3SceneElapsedUs(finalizationStarted)),
             static_cast<unsigned long long>(Fo3SceneElapsedUs(gSceneLoad.started)),
             gQ2013ExteriorWarmupPending ? 1 : 0);
    fqloadprofile::Log("SCENE_READY generation=%llu mode=%s cell=%08X elapsedMs=%.1f workerMs=%.1f meshUploadApiMs=%.1f worstMeshUploadMs=%.1f worstMeshUpload=%s slowMeshes=%zu skippedMeshes=%zu npcUploadApiMs=%.1f slowNpcParts=%zu collisionMs=%.1f finalizationMs=%.1f publishedMeshes=%zu sceneReady=%d exteriorWarmup=%d",
        (unsigned long long)gSceneLoad.generation,gSceneLoad.boot?"boot":"transition",
        request.cellFormId,Fo3SceneElapsedUs(gSceneLoad.started)/1000.0,
        gSceneLoad.preparation.ExecutionUs()/1000.0,gSceneLoad.uploadUs/1000.0,
        gSceneLoad.worstObjectUploadUs/1000.0,gSceneLoad.worstObjectPath.c_str(),
        gSceneLoad.slowObjectUploads,gSceneLoad.skippedObjectUploads,gSceneLoad.npcUploadUs/1000.0,
        gSceneLoad.slowNpcUploads,collisionUs/1000.0,Fo3SceneElapsedUs(finalizationStarted)/1000.0,
        gObjects.size(),gSceneReady?1:0,gQ2013ExteriorWarmupPending?1:0);
    gSceneLoad.preparation.Reset();
    gSceneLoad.missingTextures.clear();
    gSceneLoad.previousCollisionPolicy.clear();
    gSceneLoad.active = false;
    return true;
}

GLenum Q1150BlendFactor(uint8_t mode, bool source) {
    switch (mode) {
        case 0u: return GL_ONE;
        case 1u: return GL_ZERO;
        case 2u: return GL_SRC_COLOR;
        case 3u: return GL_ONE_MINUS_SRC_COLOR;
        case 4u: return GL_DST_COLOR;
        case 5u: return GL_ONE_MINUS_DST_COLOR;
        case 6u: return GL_SRC_ALPHA;
        case 7u: return GL_ONE_MINUS_SRC_ALPHA;
        case 8u: return GL_DST_ALPHA;
        case 9u: return GL_ONE_MINUS_DST_ALPHA;
        case 10u: return GL_SRC_ALPHA_SATURATE;
        default: return source ? GL_SRC_ALPHA : GL_ONE_MINUS_SRC_ALPHA;
    }
}

struct Q1580NdotLStats {
    size_t samples = 0u;
    size_t zero = 0u;
    size_t below10 = 0u;
    size_t below25 = 0u;
    double sum = 0.0;
    float maximum = 0.0f;
};

void Q1580AddNdotL(Q1580NdotLStats& stats, const Vec3& normal, const Vec3& light) {
    const float ndotl = std::max(normal.x * light.x + normal.y * light.y + normal.z * light.z, 0.0f);
    ++stats.samples;
    if (ndotl <= 0.0001f) ++stats.zero;
    if (ndotl < 0.10f) ++stats.below10;
    if (ndotl < 0.25f) ++stats.below25;
    stats.sum += ndotl;
    stats.maximum = std::max(stats.maximum, ndotl);
}

float Q1580Mean(const Q1580NdotLStats& stats) {
    return stats.samples ? static_cast<float>(stats.sum / static_cast<double>(stats.samples)) : 0.0f;
}
float Q1580Pct(size_t part, size_t whole) {
    return whole ? 100.0f * static_cast<float>(part) / static_cast<float>(whole) : 0.0f;
}
bool Q1580MegatonArchitecture(const GpuObject& object) {
    return object.modelPath.find("megaton") != std::string::npos ||
           object.modelPath.find("Megaton") != std::string::npos;
}

void Q1580LogLightTrace(const Fo3Environment& env) {
    static bool q1580Logged = false;
    if (q1580Logged || !env.valid || env.worldspaceFormId != 0x00000A74u ||
        !fo3tod::gRuntime.ready || gObjects.empty()) return;

    const Vec3 uploaded = Normalize({env.sunDirection[0], env.sunDirection[1], env.sunDirection[2]});
    const Vec3 converted = GameDirectionToOpenXr({env.sunDirection[0], env.sunDirection[1], env.sunDirection[2]});
    const Vec3 inverted{-uploaded.x, -uploaded.y, -uploaded.z};

    Q1580NdotLStats allA, allB, allInv, archA, archB, archInv;
    size_t litObjects = 0u, archObjects = 0u, details = 0u;
    for (const GpuObject& object : gObjects) {
        if (object.noLighting || object.q1580NormalSamples.empty()) continue;
        ++litObjects;
        const bool arch = Q1580MegatonArchitecture(object);
        if (arch) ++archObjects;
        Q1580NdotLStats objA, objB, objInv;
        for (const Vec3& normal : object.q1580NormalSamples) {
            Q1580AddNdotL(allA, normal, uploaded);
            Q1580AddNdotL(allB, normal, converted);
            Q1580AddNdotL(allInv, normal, inverted);
            Q1580AddNdotL(objA, normal, uploaded);
            Q1580AddNdotL(objB, normal, converted);
            Q1580AddNdotL(objInv, normal, inverted);
            if (arch) {
                Q1580AddNdotL(archA, normal, uploaded);
                Q1580AddNdotL(archB, normal, converted);
                Q1580AddNdotL(archInv, normal, inverted);
            }
        }
        if (arch && details < 12u) {
            ++details;
            Q6H_LOGI("Q15.8 LIGHT TRACE OBJECT: ref=%08X base=%08X model=%s samples=%zu uploaded(mean=%.3f zero=%.1f%% lt10=%.1f%% lt25=%.1f%% max=%.3f) converted(mean=%.3f zero=%.1f%% max=%.3f) inverted(mean=%.3f zero=%.1f%% max=%.3f)",
                     object.refFormId, object.baseFormId, object.modelPath.c_str(), objA.samples,
                     Q1580Mean(objA), Q1580Pct(objA.zero,objA.samples), Q1580Pct(objA.below10,objA.samples), Q1580Pct(objA.below25,objA.samples), objA.maximum,
                     Q1580Mean(objB), Q1580Pct(objB.zero,objB.samples), objB.maximum,
                     Q1580Mean(objInv), Q1580Pct(objInv.zero,objInv.samples), objInv.maximum);
        }
    }

    Q6H_LOGI("Q15.8 LIGHT TRACE HEADER: world=%08X climate=%08X weather=%08X EDID=%s hour=%.2f uploadedSun=(%.6f %.6f %.6f) convertedCandidate=(%.6f %.6f %.6f) pcSP17LightDataUnaligned=(-0.684054 0.286799 0.670684) ambient=(%.6f %.6f %.6f) sunlight=(%.6f %.6f %.6f)",
             env.worldspaceFormId, env.climateFormId, env.weatherFormId,
             env.weatherEditorId.empty()?"<none>":env.weatherEditorId.c_str(), GetFo3TimeOfDayHour(),
             uploaded.x, uploaded.y, uploaded.z, converted.x, converted.y, converted.z,
             env.ambient[0], env.ambient[1], env.ambient[2], env.sunlight[0], env.sunlight[1], env.sunlight[2]);
    Q6H_LOGI("Q15.8 LIGHT TRACE SUMMARY: litObjects=%zu samples=%zu uploaded(mean=%.3f zero=%.1f%% lt10=%.1f%% lt25=%.1f%% max=%.3f) converted(mean=%.3f zero=%.1f%% lt10=%.1f%% lt25=%.1f%% max=%.3f) inverted(mean=%.3f zero=%.1f%% max=%.3f)",
             litObjects, allA.samples,
             Q1580Mean(allA),Q1580Pct(allA.zero,allA.samples),Q1580Pct(allA.below10,allA.samples),Q1580Pct(allA.below25,allA.samples),allA.maximum,
             Q1580Mean(allB),Q1580Pct(allB.zero,allB.samples),Q1580Pct(allB.below10,allB.samples),Q1580Pct(allB.below25,allB.samples),allB.maximum,
             Q1580Mean(allInv),Q1580Pct(allInv.zero,allInv.samples),allInv.maximum);
    Q6H_LOGI("Q15.8 LIGHT TRACE ARCH: architectureObjects=%zu samples=%zu uploaded(mean=%.3f zero=%.1f%% lt10=%.1f%% lt25=%.1f%% max=%.3f) converted(mean=%.3f zero=%.1f%% lt10=%.1f%% lt25=%.1f%% max=%.3f) inverted(mean=%.3f zero=%.1f%% max=%.3f) renderChanged=0",
             archObjects, archA.samples,
             Q1580Mean(archA),Q1580Pct(archA.zero,archA.samples),Q1580Pct(archA.below10,archA.samples),Q1580Pct(archA.below25,archA.samples),archA.maximum,
             Q1580Mean(archB),Q1580Pct(archB.zero,archB.samples),Q1580Pct(archB.below10,archB.samples),Q1580Pct(archB.below25,archB.samples),archB.maximum,
             Q1580Mean(archInv),Q1580Pct(archInv.zero,archInv.samples),archInv.maximum);
    q1580Logged = true;
}

bool Q1590GetPcSp17LightConstants(float ambient[3], float sunlight[3],
                                  float& baseSunDimmer, float& effectiveSunScale) {
    using namespace fo3tod;
    if (!gRuntime.ready || !gRuntime.weather.haveNam0 || !gRuntime.climate.valid ||
        !gFo3ImageSpace.valid) {
        return false;
    }

    const TimeWeights weights = WeightsForHour(gTestHour, gRuntime.climate);
    float rawAmbient[3]{0.0f, 0.0f, 0.0f};
    float rawSunlight[3]{0.0f, 0.0f, 0.0f};
    for (int tod = 0; tod < 4; ++tod) {
        const float w = weights.w[tod];
        for (int c = 0; c < 3; ++c) {
            rawAmbient[c] += gRuntime.weather.encoded[3][tod][c] * w;
            rawSunlight[c] += gRuntime.weather.encoded[4][tod][c] * w;
        }
    }

    // Q20.3b: keep the capture-proven raw WTHR SP17 colour domain, but stop
    // freezing the directional-light multiplier at the noon capture's x2.5.
    // Q14 already carries the live blended ImageSpace/IMAD Sunlight Dimmer;
    // use the same authored runtime value here so statics follow 12:00->18:00
    // ->00:00 intensity changes without touching the still-unresolved direction.
    baseSunDimmer = gFo3ImageSpace.hdrSunlightDimmer;
    effectiveSunScale =
        fo3weather::EffectiveSunlightScale(baseSunDimmer);
    for (int c = 0; c < 3; ++c) {
        ambient[c] = rawAmbient[c];
        sunlight[c] = rawSunlight[c] * effectiveSunScale;
    }
    return true;
}

void Q1590UploadPcSp17LightConstants() {
    float ambient[3]{0.34f, 0.34f, 0.34f};
    float sunlight[3]{0.66f, 0.66f, 0.66f};
    float baseSunDimmer = 0.0f;
    float effectiveSunScale = 1.0f;
    if (!Q1590GetPcSp17LightConstants(
            ambient, sunlight, baseSunDimmer, effectiveSunScale)) {
        return;
    }

    if (gAmbientColorLocationQ1000 >= 0) {
        glUniform3fv(gAmbientColorLocationQ1000, 1, ambient);
    }
    if (gSunlightColorLocationQ1000 >= 0) {
        glUniform3fv(gSunlightColorLocationQ1000, 1, sunlight);
    }

    static uint32_t q1590LastWeather = 0u;
    static int q1590LastHour = -1;
    const int hourBucket = static_cast<int>(std::floor(fo3tod::gTestHour * 10.0f));
    if (q1590LastWeather != fo3tod::gRuntime.weatherFormId ||
        q1590LastHour != hourBucket) {
        q1590LastWeather = fo3tod::gRuntime.weatherFormId;
        q1590LastHour = hourBucket;
        Q6H_LOGI(
            "Q15.13 SP17 CORE: weather=%08X EDID=%s hour=%.2f ambient=(%.6f %.6f %.6f) sunlight=(%.6f %.6f %.6f) baseSunDimmer=%.3f effectiveSunScale=%.3f scope=static-PPLighting core=PC_DP3_DIFFUSE_TANGENT_HALF_SPEC normalAlphaSpec=1 lowNdotLSpecGate=1 syntheticSpec032=0 baseMap=GL_RGBA8_RAW pcFog=VERTEX_INTERPOLATED LightData=PC_CAPTURE_Q20.3D vcolorRule=EXE_GEOMETRY_STREAM_Q20.4B sunScaleSource=Q14-ImageSpace",
            fo3tod::gRuntime.weatherFormId,
            fo3tod::gRuntime.weather.editorId.empty()
                ? "<none>" : fo3tod::gRuntime.weather.editorId.c_str(),
            fo3tod::gTestHour,
            ambient[0], ambient[1], ambient[2],
            sunlight[0], sunlight[1], sunlight[2],
            baseSunDimmer, effectiveSunScale);
    }
}

bool RayAabbQ7(float ox, float oy, float oz,
               float dx, float dy, float dz,
               const GpuObject& object, float& outT) {
    constexpr float PAD = 0.08f;
    Vec3 q2400Min{},q2400Max{};
    Q2400ObjectBounds(object,q2400Min,q2400Max);
    const float mins[3]{q2400Min.x-PAD,q2400Min.y-PAD,q2400Min.z-PAD};
    const float maxs[3]{q2400Max.x+PAD,q2400Max.y+PAD,q2400Max.z+PAD};
    const float origins[3]{ox, oy, oz};
    const float dirs[3]{dx, dy, dz};
    float tMin = 0.0f;
    float tMax = 3.0f;
    for (int axis = 0; axis < 3; ++axis) {
        if (std::fabs(dirs[axis]) < 1e-6f) {
            if (origins[axis] < mins[axis] || origins[axis] > maxs[axis]) return false;
            continue;
        }
        float t1 = (mins[axis] - origins[axis]) / dirs[axis];
        float t2 = (maxs[axis] - origins[axis]) / dirs[axis];
        if (t1 > t2) std::swap(t1, t2);
        tMin = std::max(tMin, t1);
        tMax = std::min(tMax, t2);
        if (tMin > tMax) return false;
    }
    outT = tMin;
    return tMax >= 0.0f && tMin <= 3.0f;
}

const GpuObject* Q2400FindSwingDoorObject(uint32_t refFormId) {
    const GpuObject* first=nullptr;
    for(const GpuObject& object:gObjects) {
        if(!object.q2400SwingDoor||object.baseRecordType!="DOOR"||object.refFormId!=refFormId)continue;
        if(object.q2401DoorAnimation)return &object;
        if(!first)first=&object;
    }
    return first;
}
void Q2401Identity(float out[16]) {
    std::fill(out,out+16,0.0f);
    out[0]=out[5]=out[10]=out[15]=1.0f;
}
bool Q2401ModelDeltaToScene(const GpuObject& object,
                            const fo3anim::Matrix& modelDelta,
                            float out[16]) {
    fo3anim::Matrix sceneDelta{};
    if(!fo3dooranim::ModelDeltaToScene(
            object.q2016PlacementMatrix,
            FO3_UNITS_PER_METRE,
            modelDelta,
            sceneDelta)) return false;
    std::copy(sceneDelta.begin(),sceneDelta.end(),out);
    return true;
}
bool Q2401ApplyNifDoorVisual(uint32_t refFormId,
                             Q2400InteriorDoorState& state,
                             double elapsed) {
    const GpuObject* first=Q2400FindSwingDoorObject(refFormId);
    if(!first||!first->q2401DoorAnimation) return false;
    const auto& asset=*first->q2401DoorAnimation;
    if(!fo3dooranim::Sample(asset,state.targetOpen,elapsed,state.q2401Pose))
        return false;
    for(GpuObject& object:gObjects) {
        if(!object.q2400SwingDoor||object.refFormId!=refFormId) continue;
        int shapeBone=object.q2401AnimationBone;
        object.scriptVisible=true;
        for(int bone=shapeBone;bone>=0;bone=asset.hierarchy.bones[bone].parent){
            bool visible=asset.hierarchy.bones[bone].visible;
            for(const auto& key:state.q2401Pose.properties)if(key.bone==bone){
                if(key.kind==fo3anim::PropertyKind::Visibility)visible=key.value[0]!=0;
                if(bone==shapeBone&&key.kind==fo3anim::PropertyKind::Alpha)object.materialAlpha=std::clamp(key.value[0],0.f,1.f);
            }
            if(!visible){object.scriptVisible=false;break;}
        }
        const auto* delta=fo3dooranim::ShapeDelta(
            asset,state.q2401Pose,shapeBone);
        if(!delta||!Q2401ModelDeltaToScene(object,*delta,object.q2400DoorTransform))
            Q2401Identity(object.q2400DoorTransform);
    }
    return true;
}
bool Q2401PublishDoorCollision(const GpuObject& object,
                               const Q2400InteriorDoorState& state) {
    if(!object.q2401DoorAnimation)return false;
    const auto& asset=*object.q2401DoorAnimation;
    Fo3DoorCollisionPose collision;
    const auto targets=GetFo3ScriptCollisionTargets(object.refFormId);
    for(const auto block:targets) {
        const auto* delta=fo3dooranim::ShapeDelta(asset,state.q2401Pose,fo3dooranim::ShapeBone(asset,block));
        fo3anim::Matrix transform;
        if(delta&&Q2401ModelDeltaToScene(object,*delta,transform.data()))
            collision.nodeTransforms.emplace(block,transform);
    }
    if(!collision.nodeTransforms.empty())return SetFo3ScriptCollisionPose(object.refFormId,collision);
    const auto* delta=fo3dooranim::CollisionDelta(asset,state.q2401Pose);
    if(delta&&Q2401ModelDeltaToScene(object,*delta,collision.transform.data()))
        return SetFo3ScriptCollisionPose(object.refFormId,collision);
    return !state.targetOpen&&SetFo3ScriptCollisionPose(object.refFormId,collision);
}

// Q24.0 compatibility fallback for rigid DOOR NIFs with no embedded Open/Close
// sequence. Authored Q24.1 animation always wins when present.
void Q2400BuildDoorTransform(const GpuObject& object,float progress,int sign,float out[16]) {
    constexpr float HALF_PI=1.57079632679489661923f;
    const float a=HALF_PI*std::clamp(progress,0.0f,1.0f)*(sign<0?-1.0f:1.0f);
    const float c=std::cos(a),s=std::sin(a);
    const float px=object.q2016PlacementMatrix[12],pz=object.q2016PlacementMatrix[14];
    std::fill(out,out+16,0.0f);
    out[0]=c;out[2]=-s;out[5]=1.0f;out[8]=s;out[10]=c;
    out[12]=px-(c*px+s*pz);out[14]=pz-(-s*px+c*pz);out[15]=1.0f;
}
void Q2400ApplyDoorVisual(uint32_t refFormId,const Q2400InteriorDoorState& state) {
    for(GpuObject& object:gObjects) {
        if(!object.q2400SwingDoor||object.refFormId!=refFormId) continue;
        Q2400BuildDoorTransform(object,state.progress,state.swingSign,object.q2400DoorTransform);
    }
}
bool Q2400DoorOpen(uint32_t refFormId) {
    const auto found=gQ2400InteriorDoors.find(refFormId);
    return found!=gQ2400InteriorDoors.end()&&found->second.targetOpen;
}
int Q2400ChooseDoorSwingSign(uint32_t refFormId,float activatorX,float activatorZ) {
    const GpuObject* first=Q2400FindSwingDoorObject(refFormId);
    if(!first) return 1;
    const float px=first->q2016PlacementMatrix[12],pz=first->q2016PlacementMatrix[14];
    Vec3 lo{1e30f,1e30f,1e30f},hi{-1e30f,-1e30f,-1e30f};
    for(const GpuObject& object:gObjects) {
        if(!object.q2400SwingDoor||object.refFormId!=refFormId) continue;
        lo.x=std::min(lo.x,object.minX);hi.x=std::max(hi.x,object.maxX);
        lo.z=std::min(lo.z,object.minZ);hi.z=std::max(hi.z,object.maxZ);
    }
    float vx=(lo.x+hi.x)*0.5f-px,vz=(lo.z+hi.z)*0.5f-pz;
    if(vx*vx+vz*vz<1.0e-5f) {vx=first->q2016PlacementMatrix[0];vz=first->q2016PlacementMatrix[2];}
    const float plusX=px+vz,plusZ=pz-vx,minusX=px-vz,minusZ=pz+vx;
    const float pdx=plusX-activatorX,pdz=plusZ-activatorZ;
    const float mdx=minusX-activatorX,mdz=minusZ-activatorZ;
    return pdx*pdx+pdz*pdz>=mdx*mdx+mdz*mdz?1:-1;
}
bool Q2400ToggleInteriorDoor(uint32_t refFormId,float activatorX,float activatorZ) {
    const GpuObject* first=Q2400FindSwingDoorObject(refFormId);
    if(!first) return false;
    Q2400InteriorDoorState& state=gQ2400InteriorDoors[refFormId];

    if(first->q2401DoorAnimation) {
        if(state.q2401Moving) {
            Q6H_LOGI("Q24.1 DOOR INPUT: ref=%08X ignored=sequence-in-flight target=%s",
                     refFormId,state.targetOpen?"open":"closed");
            return true;
        }
        const bool opening=!state.targetOpen;
        state.targetOpen=opening;
        state.q2401NifAnimation=true;
        state.q2401Moving=true;
        state.q2401Started=Fo3GameplayNow();
        state.lastCollisionSample=state.lastSoundSample=-1;
        state.articulatedCollision=first->q2401DoorAnimation->collisionBone<0&&
            !GetFo3ScriptCollisionTargets(refFormId).empty();
        state.q2401Pose={};
        const auto* clip=fo3dooranim::Sequence(*first->q2401DoorAnimation,opening);
        if(clip) fo3anim::BindClip(
            first->q2401DoorAnimation->hierarchy,*clip,state.q2401Pose);
        if(state.articulatedCollision){
            state.collisionSceneSerial=gQ2400DoorSceneSerial;
        }else if(!state.collisionDisabled||
           state.collisionSceneSerial!=gQ2400DoorSceneSerial) {
            if(SetFo3DoorCollisionTransformQ2400(refFormId,nullptr,false)) {
                state.collisionDisabled=true;
                state.collisionSceneSerial=gQ2400DoorSceneSerial;
            }
        }
        Q6H_LOGI("Q24.1 INTERIOR DOOR ACTIVATE: ref=%08X action=%s sequence=%s duration=%.4fs input=RIGHT_A pivot=NIF-node",
                 refFormId,opening?"open":"close",
                 clip?clip->name.c_str():"<missing>",
                 fo3dooranim::Duration(*first->q2401DoorAnimation,opening));
        if(gPlayerSession)gPlayerSession->player.ScriptDoorState(refFormId,state.targetOpen);
        return true;
    }

    const bool opening=!state.targetOpen;
    state.q2401NifAnimation=false;
    if(opening&&state.progress<=0.001f)
        state.swingSign=Q2400ChooseDoorSwingSign(refFormId,activatorX,activatorZ);
    state.targetOpen=opening;
    state.lastUpdate=Fo3GameplayNow();
    if(!state.collisionDisabled||state.collisionSceneSerial!=gQ2400DoorSceneSerial) {
        if(SetFo3DoorCollisionTransformQ2400(refFormId,nullptr,false)) {
            state.collisionDisabled=true;state.collisionSceneSerial=gQ2400DoorSceneSerial;
        }
    }
    Q6H_LOGI("Q24.0 INTERIOR DOOR ACTIVATE: ref=%08X action=%s progress=%.3f swingSign=%d input=RIGHT_A fallback=no-NIF-sequence",
             refFormId,opening?"open":"close",state.progress,state.swingSign);
    if(gPlayerSession)gPlayerSession->player.ScriptDoorState(refFormId,state.targetOpen);
    return true;
}
void UpdateFo3InteriorDoorsQ2400() {
    if(gPlayerSession&&!Fo3GameplayBlocked()){
      static const fo3player::Player* owner=nullptr;
      static uint64_t generation=UINT64_MAX,sceneSerial=UINT64_MAX;
      static std::unordered_map<uint32_t,bool> appliedTargets;
      static bool retry=false;
      auto& player=gPlayerSession->player;
      if(owner!=&player||generation!=player.ScriptRuntimeGeneration()){
        owner=&player;generation=player.ScriptRuntimeGeneration();
        for(const auto& old:gQ2400InteriorDoors){
            const auto* object=Q2400FindSwingDoorObject(old.first);
            if(!object)continue;
            Q2400InteriorDoorState closed;
            if(!object->q2401DoorAnimation){
                Q2400ApplyDoorVisual(old.first,closed);
            }else{
                // The end of Close is the authored resting transform.
                Q2401ApplyNifDoorVisual(old.first,closed,fo3dooranim::Duration(*object->q2401DoorAnimation,false));
            }
            SetFo3DoorCollisionTransformQ2400(old.first,nullptr,true);
        }
        gQ2400InteriorDoors.clear();appliedTargets.clear();sceneSerial=UINT64_MAX;
      }
      if(retry||appliedTargets!=player.Snapshot().doorStates||sceneSerial!=gQ2400DoorSceneSerial){
        const bool republished=sceneSerial!=gQ2400DoorSceneSerial;
        appliedTargets=player.Snapshot().doorStates;sceneSerial=gQ2400DoorSceneSerial;retry=false;
        for(const auto& target:player.Snapshot().doorStates){
          const auto door=Q2400FindSwingDoorObject(target.first);if(!door)continue;
          const auto moving=gQ2400InteriorDoors.find(target.first);
          if(moving!=gQ2400InteriorDoors.end()&&moving->second.q2401Moving){retry=true;continue;}
          if(republished&&door->q2401DoorAnimation&&moving==gQ2400InteriorDoors.end()){
            auto& state=gQ2400InteriorDoors[target.first];
            state.targetOpen=target.second;state.q2401NifAnimation=true;
            const auto* run=player.ScriptAnimation(target.first);
            if(run&&run->group==(target.second?"open":"close")&&fo3script::Playing(*run,player.ScriptRuntimeSeconds())){
                const double phase=player.ScriptRuntimeSeconds()-run->started;
                state.q2401Moving=true;state.lastSoundSample=phase;
                state.q2401Started=Fo3GameplayNow()-std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(phase));
                state.articulatedCollision=door->q2401DoorAnimation->collisionBone<0&&!GetFo3ScriptCollisionTargets(target.first).empty();
            }
          }else if(Q2400DoorOpen(target.first)!=target.second){
            Q2400ToggleInteriorDoor(target.first,gQ210Head[0],gQ210Head[2]);
          }
        }
      }
    }
    if(gQ2400InteriorDoors.empty()) return;
    const auto now=Fo3GameplayNow();
    constexpr float DURATION=0.60f,EPS=0.0001f;
    for(auto& entry:gQ2400InteriorDoors) {
        const uint32_t ref=entry.first;Q2400InteriorDoorState& state=entry.second;
        const GpuObject* first=Q2400FindSwingDoorObject(ref);if(!first) continue;

        if(state.q2401NifAnimation&&first->q2401DoorAnimation) {
            const auto& asset=*first->q2401DoorAnimation;
            const double duration=fo3dooranim::Duration(asset,state.targetOpen);
            const bool sceneChanged=
                state.collisionSceneSerial!=gQ2400DoorSceneSerial;
            if(!state.q2401Moving&&!sceneChanged) continue;

            if(sceneChanged) {
                if(state.targetOpen) {
                    if(SetFo3DoorCollisionTransformQ2400(ref,nullptr,false))
                        state.collisionDisabled=true;
                } else {
                    // A freshly published closed CELL already owns its original
                    // authored BHK; do not delete/rebuild it needlessly.
                    state.collisionDisabled=false;
                }
                state.collisionSceneSerial=gQ2400DoorSceneSerial;
            }

            const double elapsed=state.q2401Moving
                ? std::chrono::duration<double>(now-state.q2401Started).count()
                : duration;
            if(!Q2401ApplyNifDoorVisual(ref,state,elapsed)) {
                Q6H_LOGW("Q24.1 DOOR NIF SAMPLE FAILED: ref=%08X model=%s fallbackVisual=bind",
                         ref,first->modelPath.c_str());
                state.q2401Moving=false;
                continue;
            }

            if(state.q2401Moving){
                const auto* sequence=fo3dooranim::Sequence(asset,state.targetOpen);
                if(sequence&&gPlayerSession&&!IsFo3LoadingVisible()){
                    const float* origin=first->q2016PlacementMatrix+12;
                    const float dx=origin[0]-gQ210Head[0],dz=origin[2]-gQ210Head[2];
                    const float horizontal=std::hypot(dx,dz);
                    const float pan=horizontal>0?(dx*std::cos(gQ210Head[3])-dz*std::sin(gQ210Head[3]))/horizontal:0;
                    fo3animsound::Advance(gPlayerSession->player.Definitions().pipboy,*sequence,state.lastSoundSample,
                        std::min(elapsed,duration),[&](uint32_t sound){fo3audio::SoundAt(sound,
                        std::hypot(horizontal,origin[1]-gQ210Head[1])*FO3_UNITS_PER_METRE,pan);});
                }
                state.lastSoundSample=elapsed;
                if(state.articulatedCollision&&(state.lastCollisionSample<0||elapsed-state.lastCollisionSample>=.1||elapsed>=duration)){
                    Q2401PublishDoorCollision(*first,state);
                    state.lastCollisionSample=elapsed;
                }
                if(elapsed+1.0e-6<duration)continue;
            }
            state.q2401Moving=false;

            if(state.collisionDisabled) {
                if(Q2401PublishDoorCollision(*first,state)) {
                    state.collisionDisabled=false;
                    state.collisionSceneSerial=gQ2400DoorSceneSerial;
                    Q6H_LOGI("Q24.1 INTERIOR DOOR SETTLED: ref=%08X state=%s duration=%.4fs collision=authored-bhk+nif-node-delta",
                             ref,state.targetOpen?"open":"closed",duration);
                } else if(state.targetOpen) {
                    // Keep the open passage clear when the asset has no supported collision target.
                    state.collisionDisabled=false;
                    Q6H_LOGW("Q24.1 INTERIOR DOOR SETTLED: ref=%08X state=open collision=disabled reason=authored-target-unavailable",
                             ref);
                }
            }
            continue;
        }

        if(state.lastUpdate.time_since_epoch().count()==0) state.lastUpdate=now;
        const float dt=std::clamp(std::chrono::duration<float>(now-state.lastUpdate).count(),0.0f,0.10f);
        state.lastUpdate=now;
        state.progress=std::clamp(state.progress+(state.targetOpen?1.0f:-1.0f)*(dt/DURATION),0.0f,1.0f);
        Q2400ApplyDoorVisual(ref,state);
        const bool closed=state.progress<=EPS&&!state.targetOpen;
        const bool opened=state.progress>=1.0f-EPS&&state.targetOpen;
        const bool endpoint=closed||opened;
        if(state.collisionSceneSerial!=gQ2400DoorSceneSerial) {
            if(closed) {state.collisionDisabled=false;state.collisionSceneSerial=gQ2400DoorSceneSerial;}
            else if(!endpoint&&SetFo3DoorCollisionTransformQ2400(ref,nullptr,false)) {
                state.collisionDisabled=true;state.collisionSceneSerial=gQ2400DoorSceneSerial;
            }
        }
        if(endpoint&&(state.collisionDisabled||state.collisionSceneSerial!=gQ2400DoorSceneSerial)) {
            float transform[16]{};Q2400BuildDoorTransform(*first,state.progress,state.swingSign,transform);
            if(SetFo3DoorCollisionTransformQ2400(ref,transform,true)) {
                state.collisionDisabled=false;state.collisionSceneSerial=gQ2400DoorSceneSerial;
                Q6H_LOGI("Q24.0 INTERIOR DOOR SETTLED: ref=%08X state=%s progress=%.3f collision=legacy-rigid-fallback",
                         ref,opened?"open":"closed",state.progress);
            }
        }
    }
}

static std::shared_ptr<const fo3xtel::Index> Q230NpcXtelIndex();
bool QueryFo3WorldDoorAnchor(float ox,float oy,float oz,float dx,float dy,float dz,Fo3DoorAimQ1700* out){
    if(!gPlayerSession||!gExteriorWorldspaceQ1890)return false;
    const auto index=Q230NpcXtelIndex();if(!index)return false;
    auto& player=gPlayerSession->player;
    static std::shared_ptr<const fo3xtel::Index> cachedIndex;
    static fo3scene::PublicationStamp scene{};
    static uint32_t world=0;static uint64_t revision=~uint64_t{0};
    static std::vector<Fo3DoorAnchor> anchors;
    const auto stamp=gFo3ScenePublication.Stamp();
    if(cachedIndex!=index||!(scene==stamp)||world!=gExteriorWorldspaceQ1890||revision!=player.Snapshot().referenceStateRevision){
        anchors=Fo3WorldDoorAnchors(*index,player.Definitions().pipboy,gExteriorWorldspaceQ1890,[&](uint32_t ref){
            bool disabled=true;std::string error;return player.ReferenceDisabled(ref,disabled,error)&&!disabled;
        });
        cachedIndex=index;scene=stamp;world=gExteriorWorldspaceQ1890;revision=player.Snapshot().referenceStateRevision;
    }
    return QueryFo3DoorAnchorResources(anchors,gSceneCenterXQ1730,gSceneCenterYQ1730,gSceneFloorZQ1730,
        FO3_UNITS_PER_METRE,FLOOR_Y,SCENE_FORWARD,ox,oy,oz,dx,dy,dz,out);
}

bool QueryDoorInternalQ1700(float ox, float oy, float oz,
                            float dx, float dy, float dz,
                            Fo3DoorAimQ1700* outAim) {
    if (outAim) *outAim = {};
    if (!gSceneReady || IsFo3LoadingVisible()) return false;
    const float len = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (len < 1e-5f) return false;
    dx /= len; dy /= len; dz /= len;

    const GpuObject* hit = nullptr;
    float bestT = 3.0f;
    for (const GpuObject& object : gObjects) {
        if (object.baseRecordType != "DOOR") continue;
        if(object.nonvisualResident&&!object.doorActivation)continue;
        const bool localSwing=object.q2400SwingDoor;
        if(!object.teleport.valid&&!localSwing) continue;
        float t = 0.0f;
        bool intersects=false;
        if((object.teleport.valid||object.nonvisualResident)&&object.doorActivation){
            float inverse[16]{};
            if(Q2016InvertAffine(object.q2016PlacementMatrix,inverse))
                intersects=fo3doorpick::Ray(*object.doorActivation,inverse,FO3_UNITS_PER_METRE,{ox,oy,oz},{dx,dy,dz},bestT,t);
        }else intersects=RayAabbQ7(ox,oy,oz,dx,dy,dz,object,t);
        if (intersects && t < bestT) {
            if(gPlayerSession){bool disabled=true;std::string error;
                if(!gPlayerSession->player.ReferenceDisabled(object.refFormId,disabled,error)||disabled)continue;
            }
            bestT = t;
            hit = &object;
        }
    }
    if (!hit) {
        if(QueryFo3WorldDoorAnchor(ox,oy,oz,dx,dy,dz,outAim))return true;
        static auto nextDoorReport=std::chrono::steady_clock::time_point{};
        const auto reportTime=std::chrono::steady_clock::now();
        if(reportTime>=nextDoorReport){
            nextDoorReport=reportTime+std::chrono::seconds(2);
            unsigned nearby=0;
            for(const auto& door:gObjects){
                if(door.baseRecordType!="DOOR")continue;
                Vec3 lo{},hi{};Q2400ObjectBounds(door,lo,hi);
                if(door.teleport.valid&&door.doorActivation){const auto bounds=fo3doorpick::SceneBounds(*door.doorActivation,door.q2016PlacementMatrix,FO3_UNITS_PER_METRE);
                    lo={bounds.lo[0],bounds.lo[1],bounds.lo[2]};hi={bounds.hi[0],bounds.hi[1],bounds.hi[2]};}

                const float x=std::clamp(ox,lo.x,hi.x)-ox,y=std::clamp(oy,lo.y,hi.y)-oy,z=std::clamp(oz,lo.z,hi.z)-oz;
                if(x*x+y*y+z*z>100)continue;
                bool disabled=false;std::string error;
                const bool known=gPlayerSession&&gPlayerSession->player.ReferenceDisabled(door.refFormId,disabled,error);
                Q6H_LOGI("Q286 DOOR NEAR ref=%08X xtel=%d nonvisual=%d enabled=%d bounds=(%.2f,%.2f,%.2f)-(%.2f,%.2f,%.2f) model=%s",
                    door.refFormId,door.teleport.valid?1:0,door.nonvisualResident?1:0,known&&!disabled?1:0,
                    lo.x,lo.y,lo.z,hi.x,hi.y,hi.z,door.modelPath.c_str());
                if(++nearby>=8)break;
            }
            if(nearby)Q6H_LOGI("Q286 DOOR AIM MISS cell=%08X world=%08X nearby=%u origin=(%.2f,%.2f,%.2f) dir=(%.3f,%.3f,%.3f)",
                gCurrentCellFormId,gExteriorWorldspaceQ1890,nearby,ox,oy,oz,dx,dy,dz);
        }
        // Exterior anchors were already queried from the immutable WRLD
        // index. A CELL fallback adds no links and could synchronously scan
        // the master when the controller first misses after crossing a grid.
        if(gExteriorWorldspaceQ1890)return false;
        Fo3DoorAimQ1700 authoredAim;
        if (QueryFo3AuthoredDoorAnchorQ1730(
                gCurrentCellFormId,
                gSceneCenterXQ1730, gSceneCenterYQ1730, gSceneFloorZQ1730,
                FO3_UNITS_PER_METRE, FLOOR_Y, SCENE_FORWARD,
                ox, oy, oz, dx, dy, dz, &authoredAim) && authoredAim.valid) {
            if (outAim) *outAim = authoredAim;
            Q6H_LOGI("Q16.4 DOOR AIM FALLBACK: cell=%08X sourceDoor=%08X destinationDoor=%08X distance=%.2f source=ESM_XTEL_ANCHOR",
                     gCurrentCellFormId, authoredAim.sourceDoorRef,
                     authoredAim.destinationDoorRef, authoredAim.distance);
            return true;
        }
        return false;
    }

    if (outAim) {
        outAim->valid = true;
        outAim->sourceDoorRef = hit->refFormId;
        outAim->destinationDoorRef = hit->teleport.destinationDoorRefFormId;
        outAim->localSwing=!hit->teleport.valid&&hit->q2400SwingDoor;
        outAim->open=outAim->localSwing&&Q2400DoorOpen(hit->refFormId);
        outAim->distance = bestT;
        outAim->x = hit->teleport.x;
        outAim->y = hit->teleport.y;
        outAim->z = hit->teleport.z;
        outAim->rx = hit->teleport.rx;
        outAim->ry = hit->teleport.ry;
        outAim->rz = hit->teleport.rz;
    }
    return true;
}

bool ActivateDoorInternalQ1700(float ox, float oy, float oz,
                               float dx, float dy, float dz) {
    Fo3DoorAimQ1700 aim;
    if (!QueryDoorInternalQ1700(ox, oy, oz, dx, dy, dz, &aim) || !aim.valid) {
        Q6H_LOGI("Q16.0 ACTIVATE MISS: maxDistance=3.0m");
        return false;
    }
    if (!gPlayerSession || !gPlayerSession->player.CanOpenDoor(aim.sourceDoorRef)) {
        Q6H_LOGI("DOOR BLOCKED: source=%08X authored lock/ownership/script policy",aim.sourceDoorRef);
        return false;
    }
    if(aim.localSwing){
        if(!Q2400ToggleInteriorDoor(aim.sourceDoorRef,ox,oz))return false;
        if(gPlayerSession->player.ScriptDoorState(aim.sourceDoorRef,Q2400DoorOpen(aim.sourceDoorRef)))FlushFo3PlayerState();
        return true;
    }
    if (!QueueFo3DoorTransitionQ1700(aim.sourceDoorRef,
                                     aim.destinationDoorRef,
                                     aim.x, aim.y, aim.z,
                                     aim.rx, aim.ry, aim.rz)) {
        return false;
    }
    Q6H_LOGI("Q16.0 DOOR ACTIVATE: sourceDoor=%08X destinationDoor=%08X distance=%.2f input=RIGHT_A queue=Q7.4",
             aim.sourceDoorRef, aim.destinationDoorRef, aim.distance);
    return true;
}

bool ActivateDoorInternalQ7(float ox, float oy, float oz,
                            float dx, float dy, float dz) {
    return ActivateDoorInternalQ1700(ox, oy, oz, dx, dy, dz);
}

enum Q1800TransitionStage {
    Q1800_STAGE_IDLE = 0,
    Q1800_STAGE_LOAD_PLACEMENTS = 1,
    Q1800_STAGE_BUILD_CPU = 2,
    Q1800_STAGE_UPLOAD_GPU = 3,
    Q1800_STAGE_COLLISION = 4,
    Q1800_STAGE_SWAP = 5,
};

struct Q1800TransitionWork {
    Q1800TransitionStage stage = Q1800_STAGE_IDLE;
    Fo3CellTransitionRequestQ74 request{};
    std::vector<Fo3WorldPlacement> placements;
    std::vector<CpuObject> selected;
    std::vector<GpuObject> replacement;
    size_t placementIndex = 0u;
    size_t uploadIndex = 0u;
    size_t skipped = 0u;
    size_t unsupported = 0u;
    bool collisionReady = false;
};

Q1800TransitionWork gQ1800TransitionWork;

void Q1800AbortTransition(const char* reason) {
    Q74DeleteGpuObjects(gQ1800TransitionWork.replacement);
    Q6H_LOGE("Q16.10 PHASED LOAD FAILED: stage=%d cell=%08X reason=%s oldSceneRetained=1",
             static_cast<int>(gQ1800TransitionWork.stage),
             gQ1800TransitionWork.request.cellFormId,
             reason ? reason : "unknown");
    CancelFo3Loading();
    gQ1800TransitionWork = {};
}

bool ProcessQ74TransitionRequestExperimentalQ1800() {
    Q1800TransitionWork& work = gQ1800TransitionWork;

    if (work.stage == Q1800_STAGE_IDLE) {
        Fo3CellTransitionRequestQ74 request;
        if (!ConsumeFo3CellTransitionRequestQ74(request) || !request.valid) return false;

        work = {};
        work.request = request;
        work.stage = Q1800_STAGE_LOAD_PLACEMENTS;
        MarkFo3TransitionWorkStarted();
        Q6H_LOGI("Q16.10 PHASED LOAD BEGIN: door=%08X cell=%08X worldspace=%08X loadingFrames=%u",
                 request.destinationDoorRef, request.cellFormId, request.worldspaceFormId,
                 GetFo3LoadingPresentedFrames());
        return true;
    }

    if (work.stage == Q1800_STAGE_LOAD_PLACEMENTS) {
        Q6H_LOGI("Q16.10 LOAD STAGE: cell=%08X phase=placements begin",
                 work.request.cellFormId);
        if (!LoadFo3CellPlacementsQ74(work.request.cellFormId, work.placements)) {
            Q1800AbortTransition("cell-loader");
            return false;
        }
        work.selected.reserve(work.placements.size() * 2u);
        work.stage = Q1800_STAGE_BUILD_CPU;
        Q6H_LOGI("Q16.10 LOAD STAGE: cell=%08X phase=placements ready count=%zu",
                 work.request.cellFormId, work.placements.size());
        return true;
    }

    if (work.stage == Q1800_STAGE_BUILD_CPU) {
        const auto sliceStart = std::chrono::steady_clock::now();
        size_t processedThisSlice = 0u;
        while (work.placementIndex < work.placements.size()) {
            const Fo3WorldPlacement& placement = work.placements[work.placementIndex++];
            ++processedThisSlice;

            if (Q74ShouldSkipPlacement(placement)) {
                ++work.skipped;
            } else {
                std::vector<CpuObject> parts;
                if (!BuildCpuObjects(placement, parts)) {
                    ++work.unsupported;
                } else {
                    for (CpuObject& part : parts) work.selected.push_back(std::move(part));
                }
            }

            const float elapsedMs = std::chrono::duration<float, std::milli>(
                std::chrono::steady_clock::now() - sliceStart).count();
            if (processedThisSlice >= 12u || elapsedMs >= 3.0f) break;
        }

        if (work.placementIndex >= work.placements.size()) {
            if (work.selected.size() < 2u) {
                Q1800AbortTransition("cpu-build-too-small");
                return false;
            }
            work.replacement.reserve(work.selected.size());
            work.stage = Q1800_STAGE_UPLOAD_GPU;
            Q6H_LOGI("Q16.10 LOAD STAGE: cell=%08X phase=cpu ready drawShapes=%zu skipped=%zu unsupported=%zu",
                     work.request.cellFormId, work.selected.size(),
                     work.skipped, work.unsupported);
        }
        return true;
    }

    if (work.stage == Q1800_STAGE_UPLOAD_GPU) {
        const auto sliceStart = std::chrono::steady_clock::now();
        size_t uploadedThisSlice = 0u;
        while (work.uploadIndex < work.selected.size()) {
            CpuObject& cpu = work.selected[work.uploadIndex++];
            GpuObject gpu;
            if (UploadCpuObject(cpu,
                                work.request.x, work.request.y, work.request.z,
                                gpu)) {
                work.replacement.push_back(std::move(gpu));
            } else {
                if (gpu.vbo) glDeleteBuffers(1, &gpu.vbo);
                if (gpu.q236IndexBuffer) glDeleteBuffers(1,&gpu.q236IndexBuffer);
                if (gpu.vao) glDeleteVertexArrays(1, &gpu.vao);
            }
            ++uploadedThisSlice;

            const float elapsedMs = std::chrono::duration<float, std::milli>(
                std::chrono::steady_clock::now() - sliceStart).count();
            if (uploadedThisSlice >= 8u || elapsedMs >= 3.0f) break;
        }

        if (work.uploadIndex >= work.selected.size()) {
            if (work.replacement.size() < 2u) {
                Q1800AbortTransition("gpu-upload-too-small");
                return false;
            }
            work.stage = Q1800_STAGE_COLLISION;
            Q6H_LOGI("Q16.10 LOAD STAGE: cell=%08X phase=gpu ready objects=%zu",
                     work.request.cellFormId, work.replacement.size());
        }
        return true;
    }

    if (work.stage == Q1800_STAGE_COLLISION) {
        std::vector<Fo3WorldPlacement> collisionPlacements;
        collisionPlacements.reserve(work.selected.size());
        for (const CpuObject& cpu : work.selected) {
            collisionPlacements.push_back(cpu.placement);
        }

        work.collisionReady = InitializeFo3CollisionOverlay(
            collisionPlacements,
            work.request.x, work.request.y, work.request.z,
            SCENE_FORWARD, FLOOR_Y, FO3_UNITS_PER_METRE);
        work.stage = Q1800_STAGE_SWAP;
        Q6H_LOGI("Q16.10 LOAD STAGE: cell=%08X phase=collision ready=%d",
                 work.request.cellFormId, work.collisionReady ? 1 : 0);
        return true;
    }

    if (work.stage == Q1800_STAGE_SWAP) {
        const Fo3CellTransitionRequestQ74 request = work.request;
        const size_t skipped = work.skipped;
        const size_t unsupported = work.unsupported;
        const bool collisionReady = work.collisionReady;
        const size_t oldObjects = gObjects.size();

        Q74DeleteGpuObjects(gObjects);
        gObjects = std::move(work.replacement);
        gSceneReady = !gObjects.empty();
        gLoggedFirstDraw = false;

        size_t triangles = 0u;
        size_t realDiffuse = 0u;
        size_t realNormal = 0u;
        for (const GpuObject& object : gObjects) {
            triangles += static_cast<size_t>(object.vertexCount / 3);
            if (object.realDiffuse) ++realDiffuse;
            if (object.realNormal) ++realNormal;
        }

        // Q16.0's completion hook advances WORK -> POST and requests the player
        // origin reset. POST remains visible until one destination frame reaches
        // xrEndFrame, so the new world cannot tear through mid-frame.
        CompleteFo3CellTransitionQ74(request.cellFormId);
        gCurrentCellFormId = request.cellFormId;

        Q6H_LOGI("Q16.10 PHASED LOAD COMPLETE: cell=%08X worldspace=%08X oldObjects=%zu newObjects=%zu triangles=%zu realDiffuse=%zu realNormal=%zu skipped=%zu unsupported=%zu collisionReady=%d loading=POST",
                 request.cellFormId, request.worldspaceFormId,
                 oldObjects, gObjects.size(), triangles, realDiffuse, realNormal,
                 skipped, unsupported, collisionReady ? 1 : 0);

        work = {};
        return true;
    }

    Q1800AbortTransition("invalid-stage");
    return false;
}

constexpr float Q1890_EXTERIOR_CELL_SIZE = 4096.0f;
constexpr float Q1890_BOUNDARY_HYSTERESIS = 96.0f;
bool gExteriorStreamingActiveQ1890 = false;
bool gExteriorStreamBusyQ1890 = false;
uint32_t gExteriorWorldspaceQ1890 = 0u;
uint32_t gExteriorPersistentCellQ1890 = 0u;
float gExteriorOriginXQ1890 = 0.0f;
float gExteriorOriginYQ1890 = 0.0f;
float gExteriorOriginZQ1890 = 0.0f;
int32_t gExteriorWindowGridXQ1890 = 0;
int32_t gExteriorWindowGridYQ1890 = 0;
uint64_t gExteriorWindowGenerationQ1890 = 0u;

// Q20.21 source-backed exterior handoff values from the supplied PC INIs:
// uGridsToLoad=5, fNoLODFarDistanceMax=10240,
// fLODFadeOutPercent=0.6000, bLODPopObjects=0.
// The fade therefore starts at 6144 game units and ends at 10240.
constexpr float Q2021_DETAIL_FADE_START_GAME = 6144.0f;
constexpr float Q2021_DETAIL_FADE_END_GAME = 10240.0f;
constexpr float Q2021_DETAIL_FADE_START_M =
    Q2021_DETAIL_FADE_START_GAME / FO3_UNITS_PER_METRE;
constexpr float Q2021_DETAIL_FADE_END_M =
    Q2021_DETAIL_FADE_END_GAME / FO3_UNITS_PER_METRE;

// Q20.25: most Fallout 3 rock/cliff STATs are not authored VWD. Do not
// pretend they have generated block LOD. Instead, for non-VWD landscape-rock
// detail that is already resident in the 7x7 visual cache, hold it through the
// old generic cutoff and fade it across the outer resident ring.
constexpr float Q2025_ROCK_FADE_START_GAME = 10240.0f;
constexpr float Q2025_ROCK_FADE_END_GAME = 14336.0f; // 3.5 exterior CELLs.
constexpr float Q2025_ROCK_FADE_START_M =
    Q2025_ROCK_FADE_START_GAME / FO3_UNITS_PER_METRE;
constexpr float Q2025_ROCK_FADE_END_M =
    Q2025_ROCK_FADE_END_GAME / FO3_UNITS_PER_METRE;

bool gQ2021PlayerSceneValid = false;
float gQ2021PlayerSceneX = 0.0f;
float gQ2021PlayerSceneZ = 0.0f;

bool Q1890InsideCandidatePastHysteresis(float gameX, float gameY,
                                        int32_t oldX, int32_t oldY,
                                        int32_t newX, int32_t newY) {
    const float localX = gameX - static_cast<float>(newX) * Q1890_EXTERIOR_CELL_SIZE;
    const float localY = gameY - static_cast<float>(newY) * Q1890_EXTERIOR_CELL_SIZE;
    if (newX > oldX && localX < Q1890_BOUNDARY_HYSTERESIS) return false;
    if (newX < oldX && localX > Q1890_EXTERIOR_CELL_SIZE - Q1890_BOUNDARY_HYSTERESIS) return false;
    if (newY > oldY && localY < Q1890_BOUNDARY_HYSTERESIS) return false;
    if (newY < oldY && localY > Q1890_EXTERIOR_CELL_SIZE - Q1890_BOUNDARY_HYSTERESIS) return false;
    return true;
}

bool RebuildExteriorWindowQ1890(float selectionGameX, float selectionGameY,
                                int32_t targetGridX, int32_t targetGridY) {
    if (!gExteriorStreamingActiveQ1890 || gExteriorStreamBusyQ1890) return false;
    gExteriorStreamBusyQ1890 = true;
    const uint64_t generation = ++gExteriorWindowGenerationQ1890;

    Q6H_LOGI("Q16.17 WINDOW BUILD BEGIN: generation=%llu worldspace=%08X persistent=%08X fromGrid=(%d,%d) toGrid=(%d,%d) selection=(%.2f %.2f) originXTEL=(%.2f %.2f %.2f)",
             static_cast<unsigned long long>(generation),
             gExteriorWorldspaceQ1890, gExteriorPersistentCellQ1890,
             gExteriorWindowGridXQ1890, gExteriorWindowGridYQ1890,
             targetGridX, targetGridY, selectionGameX, selectionGameY,
             gExteriorOriginXQ1890, gExteriorOriginYQ1890, gExteriorOriginZQ1890);

    PumpFo3AndroidEventsQ1860();
    std::vector<Fo3WorldPlacement> placements;
    if (!LoadFo3WorldspaceNeighborhoodQ75(
            gExteriorWorldspaceQ1890,
            gExteriorPersistentCellQ1890,
            selectionGameX, selectionGameY,
            placements, CaptureFo3ReferenceState().get())) {
        Q6H_LOGE("Q16.17 WINDOW BUILD FAILED: generation=%llu phase=worldspace-load targetGrid=(%d,%d) oldSceneRetained=1",
                 static_cast<unsigned long long>(generation), targetGridX, targetGridY);
        gExteriorStreamBusyQ1890 = false;
        return false;
    }

    const size_t dynamicOnlyModels = ConfigureFo3CollisionPolicyQ710(placements);
    std::vector<CpuObject> selected;
    selected.reserve(placements.size() * 2u);
    size_t skipped = 0u;
    size_t unsupported = 0u;
    size_t cpuBoundaries = 0u;
    for (const Fo3WorldPlacement& placement : placements) {
        PumpFo3AndroidEventsQ1860();
        ++cpuBoundaries;
        if (Q74ShouldSkipPlacement(placement)) {
            ++skipped;
            continue;
        }
        std::vector<CpuObject> parts;
        if (!BuildCpuObjects(placement, parts)) {
            ++unsupported;
            continue;
        }
        for (CpuObject& part : parts) selected.push_back(std::move(part));
    }
    if (selected.size() < 2u) {
        Q6H_LOGE("Q16.17 WINDOW BUILD FAILED: generation=%llu phase=cpu placements=%zu shapes=%zu skipped=%zu unsupported=%zu oldSceneRetained=1",
                 static_cast<unsigned long long>(generation), placements.size(),
                 selected.size(), skipped, unsupported);
        gExteriorStreamBusyQ1890 = false;
        return false;
    }

    std::vector<GpuObject> replacement;
    replacement.reserve(selected.size());
    size_t gpuBoundaries = 0u;
    for (CpuObject& cpu : selected) {
        PumpFo3AndroidEventsQ1860();
        ++gpuBoundaries;
        GpuObject gpu;
        if (UploadCpuObject(cpu,
                            gExteriorOriginXQ1890,
                            gExteriorOriginYQ1890,
                            gExteriorOriginZQ1890,
                            gpu)) {
            replacement.push_back(std::move(gpu));
        } else {
            if (gpu.vbo) glDeleteBuffers(1, &gpu.vbo);
            if (gpu.q236IndexBuffer) glDeleteBuffers(1,&gpu.q236IndexBuffer);
            if (gpu.vao) glDeleteVertexArrays(1, &gpu.vao);
        }
    }
    if (replacement.size() < 2u) {
        Q74DeleteGpuObjects(replacement);
        Q6H_LOGE("Q16.17 WINDOW BUILD FAILED: generation=%llu phase=gpu shapes=%zu oldSceneRetained=1",
                 static_cast<unsigned long long>(generation), replacement.size());
        gExteriorStreamBusyQ1890 = false;
        return false;
    }

    std::vector<Fo3WorldPlacement> collisionPlacements;
    collisionPlacements.reserve(selected.size());
    for (const CpuObject& cpu : selected) collisionPlacements.push_back(cpu.placement);

    PumpFo3AndroidEventsQ1860();
    const bool collisionReady = InitializeFo3CollisionOverlay(
        collisionPlacements,
        gExteriorOriginXQ1890,
        gExteriorOriginYQ1890,
        gExteriorOriginZQ1890,
        SCENE_FORWARD, FLOOR_Y, FO3_UNITS_PER_METRE);
    PumpFo3AndroidEventsQ1860();

    // Select LAND around the player's NEW grid but retain the original XTEL as
    // the render/grounding origin. This is the key no-snap distinction.
    SetFo3TerrainSelectionOverrideQ1890(true, selectionGameX, selectionGameY);
    const bool terrainReady = InitializeFo3TerrainRenderQ76(
        gExteriorWorldspaceQ1890,
        gExteriorOriginXQ1890,
        gExteriorOriginYQ1890,
        gExteriorOriginZQ1890,
        SCENE_FORWARD, FLOOR_Y, FO3_UNITS_PER_METRE);
    SetFo3TerrainSelectionOverrideQ1890(false, 0.0f, 0.0f);
    if (terrainReady) {
        ActivateFo3TerrainGroundingQ77(
            gExteriorWorldspaceQ1890,
            gExteriorOriginXQ1890,
            gExteriorOriginYQ1890,
            gExteriorOriginZQ1890,
            SCENE_FORWARD, FLOOR_Y, FO3_UNITS_PER_METRE);
    }
    PumpFo3AndroidEventsQ1860();

    const size_t oldObjects = gObjects.size();
    Q74DeleteGpuObjects(gObjects);
    gObjects = std::move(replacement);
    gSceneReady = !gObjects.empty();
    gLoggedFirstDraw = false;
    gExteriorWindowGridXQ1890 = targetGridX;
    gExteriorWindowGridYQ1890 = targetGridY;

    // Q20.9 generic water window follows the same actual-centred exterior
    // stream. The expensive ESM scan is catalogue-cached per worldspace.
    LoadFo3WaterSceneQ2070(
        gExteriorWorldspaceQ1890, selectionGameX, selectionGameY);

    size_t triangles = 0u;
    for (const GpuObject& object : gObjects) {
        triangles += static_cast<size_t>(object.vertexCount / 3);
    }

    Q6H_LOGI("Q16.17 WINDOW BUILD READY: generation=%llu grid=(%d,%d) oldObjects=%zu newObjects=%zu triangles=%zu placements=%zu cpuBoundaries=%zu gpuBoundaries=%zu dynamicOnlyModels=%zu collisionReady=%d terrainReady=%d originPreserved=1 playerReset=0 loadingScreen=0",
             static_cast<unsigned long long>(generation),
             gExteriorWindowGridXQ1890, gExteriorWindowGridYQ1890,
             oldObjects, gObjects.size(), triangles, placements.size(),
             cpuBoundaries, gpuBoundaries, dynamicOnlyModels,
             collisionReady ? 1 : 0, terrainReady ? 1 : 0);

    gExteriorStreamBusyQ1890 = false;
    return true;
}

enum class Q1900StreamPhase : uint8_t {
    Metadata = 0,
    Cpu,
    Gpu,
    Collision,
    Terrain,
    Commit,
};

struct Q1900MetadataTask {
    uint32_t worldspace = 0u;
    uint32_t persistentCell = 0u;
    float selectionGameX = 0.0f;
    float selectionGameY = 0.0f;
    std::vector<Fo3WorldPlacement> placements;
    bool success = false;
    uint64_t elapsedUs = 0u;
    std::atomic<bool> ready{false};
};

std::vector<std::weak_ptr<Q1900MetadataTask>> gFo3LegacyMetadataWorkers;

struct Q1900PendingStream {
    bool active = false;
    uint64_t generation = 0u;
    int32_t targetGridX = 0;
    int32_t targetGridY = 0;
    float selectionGameX = 0.0f;
    float selectionGameY = 0.0f;
    uint32_t sourceWorldspace = 0u;
    uint32_t sourcePersistentCell = 0u;
    float sourceOriginX = 0.0f;
    float sourceOriginY = 0.0f;
    float sourceOriginZ = 0.0f;
    Q1900StreamPhase phase = Q1900StreamPhase::Metadata;
    std::shared_ptr<Q1900MetadataTask> metadata;
    std::vector<Fo3WorldPlacement> targetPlacements;
    std::vector<Fo3WorldPlacement> incomingPlacements;
    std::vector<Fo3WorldPlacement> collisionPlacements;
    std::vector<Fo3WorldPlacement> collisionPrimePlacements;
    std::vector<CpuObject> incomingCpu;
    std::vector<GpuObject> incomingGpu;
    std::unordered_map<uint32_t, uint8_t> targetRefs;
    std::unordered_map<uint32_t, uint8_t> visibleRefs;
    size_t cpuCursor = 0u;
    size_t gpuCursor = 0u;
    size_t collisionPrimeCursor = 0u;
    size_t collisionPrimeBuilt = 0u;
    size_t collisionPrimeNegative = 0u;
    size_t collisionPrimeFailed = 0u;
    size_t collisionPrimeTriangles = 0u;
    size_t collisionPrimeFrames = 0u;
    uint64_t collisionPrimeMaxItemUs = 0u;
    bool collisionWindowPrepared = false;
    size_t retainedShapes = 0u;
    size_t skippedPlacements = 0u;
    size_t unsupportedPlacements = 0u;
    size_t dynamicOnlyModels = 0u;
    size_t frames = 0u;
    std::chrono::steady_clock::time_point startedAt{};
    uint64_t metadataUs = 0u;
    uint64_t cpuUs = 0u;
    uint64_t gpuUs = 0u;
    uint64_t collisionUs = 0u;
    uint64_t collisionPrimeUs = 0u;
    uint64_t collisionPublishUs = 0u;
    uint64_t terrainUs = 0u;
    bool collisionReady = false;
    bool terrainReady = false;
};

Q1900PendingStream gPendingStreamQ1900;
bool Fo3ResidentLegacyStreamActive(){return gPendingStreamQ1900.active;}
bool gQ1920LatestGridValid = false;
int32_t gQ1920LatestGridX = 0;
int32_t gQ1920LatestGridY = 0;

constexpr size_t Q1900_CPU_PLACEMENTS_PER_FRAME = 2u; // Q18.3 keep CPU prep below a VR frame
constexpr size_t Q1900_GPU_SHAPES_PER_FRAME = 1u; // Q18.3 one geometry/texture upload per frame
constexpr uint64_t Q1820_COLLISION_PRIME_BUDGET_US = 2500u;

void Q1900DeleteGpuShape(GpuObject& object) {
    object.residentTextures.reset();
    // Q20.17 shared STAT/SCOL/TREE VBOs live until their final REFR leaves.
    if (Q2017ReleaseSharedGeometry(object)) return;
    // diffuse/normal are shared texture-cache handles and must survive a REFR
    // leaving the live window. Only per-shape geometry belongs to this object.
    if (object.vbo) {
        glDeleteBuffers(1, &object.vbo);
        object.vbo = 0u;
    }
    if(object.q236IndexBuffer){
        glDeleteBuffers(1,&object.q236IndexBuffer);
        object.q236IndexBuffer=0u;
    }
    if (object.vao) {
        glDeleteVertexArrays(1, &object.vao);
        object.vao = 0u;
    }
}

void Q1900CancelPending(const char* reason) {
    if (!gPendingStreamQ1900.active) {
        gExteriorStreamBusyQ1890 = false;
        return;
    }
    const uint64_t generation = gPendingStreamQ1900.generation;
    for (GpuObject& object : gPendingStreamQ1900.incomingGpu) {
        Q1900DeleteGpuShape(object);
    }
    Q6H_LOGW("Q16.27 STREAM CANCELLED: generation=%llu reason=%s oldWindowRetained=1",
             static_cast<unsigned long long>(generation),
             reason ? reason : "unknown");
    gPendingStreamQ1900 = Q1900PendingStream{};
    gExteriorStreamBusyQ1890 = false;
}

bool Q1900BeginStream(float selectionGameX, float selectionGameY,
                      int32_t targetGridX, int32_t targetGridY) {
    if(Fo3ResidentAssetLaneBlocked())return false;
    if (!gExteriorStreamingActiveQ1890 || gExteriorStreamBusyQ1890 ||
        gPendingStreamQ1900.active) return false;

    gExteriorStreamBusyQ1890 = true;
    gPendingStreamQ1900 = Q1900PendingStream{};
    gPendingStreamQ1900.active = true;
    gPendingStreamQ1900.generation = ++gExteriorWindowGenerationQ1890;
    gPendingStreamQ1900.targetGridX = targetGridX;
    gPendingStreamQ1900.targetGridY = targetGridY;
    gPendingStreamQ1900.selectionGameX = selectionGameX;
    gPendingStreamQ1900.selectionGameY = selectionGameY;
    gPendingStreamQ1900.sourceWorldspace = gExteriorWorldspaceQ1890;
    gPendingStreamQ1900.sourcePersistentCell = gExteriorPersistentCellQ1890;
    gPendingStreamQ1900.sourceOriginX = gExteriorOriginXQ1890;
    gPendingStreamQ1900.sourceOriginY = gExteriorOriginYQ1890;
    gPendingStreamQ1900.sourceOriginZ = gExteriorOriginZQ1890;
    gPendingStreamQ1900.phase = Q1900StreamPhase::Metadata;
    gPendingStreamQ1900.startedAt = std::chrono::steady_clock::now();

    auto task = std::make_shared<Q1900MetadataTask>();
    task->worldspace = gExteriorWorldspaceQ1890;
    task->persistentCell = gExteriorPersistentCellQ1890;
    task->selectionGameX = selectionGameX;
    task->selectionGameY = selectionGameY;
    gFo3LegacyMetadataWorkers.erase(std::remove_if(gFo3LegacyMetadataWorkers.begin(),
        gFo3LegacyMetadataWorkers.end(),[](const auto& weak){
            auto job=weak.lock();return !job||job->ready.load(std::memory_order_acquire);
        }),gFo3LegacyMetadataWorkers.end());
    gFo3LegacyMetadataWorkers.push_back(task);
    gPendingStreamQ1900.metadata = task;

    Q6H_LOGI("Q16.27 STREAM QUEUED: generation=%llu worldspace=%08X persistent=%08X fromGrid=(%d,%d) toGrid=(%d,%d) selection=(%.2f %.2f) retainedWindowLive=1 metadataThread=worker cpuBudget=%zu gpuBudget=%zu",
             static_cast<unsigned long long>(gPendingStreamQ1900.generation),
             task->worldspace, task->persistentCell,
             gExteriorWindowGridXQ1890, gExteriorWindowGridYQ1890,
             targetGridX, targetGridY, selectionGameX, selectionGameY,
             Q1900_CPU_PLACEMENTS_PER_FRAME, Q1900_GPU_SHAPES_PER_FRAME);

    std::thread([task]() {
        const auto q1800MetadataStarted = std::chrono::steady_clock::now();
        task->success = LoadFo3WorldspacePlacements(
            {task->worldspace, task->persistentCell,
             task->selectionGameX, task->selectionGameY, 2},
            task->placements);
        task->elapsedUs = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() - q1800MetadataStarted).count());
        task->ready.store(true, std::memory_order_release);
    }).detach();
    return true;
}

void Q1900PrepareMetadata() {
    auto task = gPendingStreamQ1900.metadata;
    if (!task || !task->ready.load(std::memory_order_acquire)) return;

    if (!task->success || task->placements.empty()) {
        Q6H_LOGE("Q16.27 STREAM FAILED: generation=%llu phase=metadata placements=%zu oldWindowRetained=1",
                 static_cast<unsigned long long>(gPendingStreamQ1900.generation),
                 task ? task->placements.size() : 0u);
        Q1900CancelPending("metadata-failed");
        return;
    }

    gPendingStreamQ1900.metadataUs = task->elapsedUs;
    gPendingStreamQ1900.targetPlacements = std::move(task->placements);
    gPendingStreamQ1900.metadata.reset();
    gPendingStreamQ1900.dynamicOnlyModels =
        ConfigureFo3CollisionPolicyQ710(gPendingStreamQ1900.targetPlacements);

    std::unordered_map<uint32_t, uint8_t> existingRefs;
    existingRefs.reserve(gObjects.size());
    for (const GpuObject& object : gObjects) {
        if (object.refFormId != 0u) existingRefs[object.refFormId] = 1u;
    }

    gPendingStreamQ1900.targetRefs.reserve(
        gPendingStreamQ1900.targetPlacements.size());
    std::unordered_map<uint32_t, uint8_t> queuedEnteringRefs;
    queuedEnteringRefs.reserve(gPendingStreamQ1900.targetPlacements.size());

    for (const Fo3WorldPlacement& placement : gPendingStreamQ1900.targetPlacements) {
        if (placement.refFormId == 0u) continue;
        gPendingStreamQ1900.targetRefs[placement.refFormId] = 1u;
        if (existingRefs.find(placement.refFormId) == existingRefs.end() &&
            queuedEnteringRefs.emplace(placement.refFormId, 1u).second) {
            gPendingStreamQ1900.incomingPlacements.push_back(placement);
        }
    }

    for (const GpuObject& object : gObjects) {
        if (gPendingStreamQ1900.targetRefs.find(object.refFormId) !=
            gPendingStreamQ1900.targetRefs.end()) {
            ++gPendingStreamQ1900.retainedShapes;
            gPendingStreamQ1900.visibleRefs[object.refFormId] = 1u;
        }
    }

    gPendingStreamQ1900.incomingCpu.reserve(
        gPendingStreamQ1900.incomingPlacements.size() * 2u);
    // Q16.27: publish authored local physics before expensive entering visuals.
    gPendingStreamQ1900.phase = Q1900StreamPhase::Collision;

    Q6H_LOGI("Q16.27 METADATA READY: generation=%llu targetPlacements=%zu targetRefs=%zu enteringPlacements=%zu retainedShapes=%zu dynamicOnlyModels=%zu oldWindowStillLive=1",
             static_cast<unsigned long long>(gPendingStreamQ1900.generation),
             gPendingStreamQ1900.targetPlacements.size(),
             gPendingStreamQ1900.targetRefs.size(),
             gPendingStreamQ1900.incomingPlacements.size(),
             gPendingStreamQ1900.retainedShapes,
             gPendingStreamQ1900.dynamicOnlyModels);
}

void Q1900AdvanceCpu() {
    if(Fo3ResidentAssetLaneBlocked())return;
    const auto q1800CpuStarted = std::chrono::steady_clock::now();
    size_t budget = Q1900_CPU_PLACEMENTS_PER_FRAME;
    while (budget-- > 0u &&
           gPendingStreamQ1900.cpuCursor < gPendingStreamQ1900.incomingPlacements.size()) {
        const Fo3WorldPlacement& placement =
            gPendingStreamQ1900.incomingPlacements[gPendingStreamQ1900.cpuCursor++];
        if (Q74ShouldSkipPlacement(placement)) {
            ++gPendingStreamQ1900.skippedPlacements;
            continue;
        }
        std::vector<CpuObject> parts;
        if (!BuildCpuObjects(placement, parts)) {
            ++gPendingStreamQ1900.unsupportedPlacements;
            continue;
        }
        for (CpuObject& part : parts) {
            gPendingStreamQ1900.incomingCpu.push_back(std::move(part));
        }
    }

    gPendingStreamQ1900.cpuUs += static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - q1800CpuStarted).count());

    if (gPendingStreamQ1900.cpuCursor >=
        gPendingStreamQ1900.incomingPlacements.size()) {
        gPendingStreamQ1900.phase = gPendingStreamQ1900.incomingCpu.empty()
            ? Q1900StreamPhase::Terrain : Q1900StreamPhase::Gpu;
        Q6H_LOGI("Q16.27 CPU READY: generation=%llu enteringPlacements=%zu cpuShapes=%zu skipped=%zu unsupported=%zu frames=%zu",
                 static_cast<unsigned long long>(gPendingStreamQ1900.generation),
                 gPendingStreamQ1900.incomingPlacements.size(),
                 gPendingStreamQ1900.incomingCpu.size(),
                 gPendingStreamQ1900.skippedPlacements,
                 gPendingStreamQ1900.unsupportedPlacements,
                 gPendingStreamQ1900.frames);
    }
}

void Q1900AdvanceGpu() {
    if(Fo3ResidentAssetLaneBlocked())return;
    const auto q1800GpuStarted = std::chrono::steady_clock::now();
    size_t budget = Q1900_GPU_SHAPES_PER_FRAME;
    while (budget-- > 0u &&
           gPendingStreamQ1900.gpuCursor < gPendingStreamQ1900.incomingCpu.size()) {
        CpuObject& cpu = gPendingStreamQ1900.incomingCpu[gPendingStreamQ1900.gpuCursor++];
        const uint32_t refFormId = cpu.placement.refFormId;
        GpuObject gpu;
        if (UploadCpuObject(cpu,
                            gExteriorOriginXQ1890,
                            gExteriorOriginYQ1890,
                            gExteriorOriginZQ1890,
                            gpu)) {
            gPendingStreamQ1900.visibleRefs[refFormId] = 1u;
            gPendingStreamQ1900.incomingGpu.push_back(std::move(gpu));
        } else {
            Q1900DeleteGpuShape(gpu);
        }
        cpu = CpuObject{};
    }

    gPendingStreamQ1900.gpuUs += static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - q1800GpuStarted).count());

    if (gPendingStreamQ1900.gpuCursor >= gPendingStreamQ1900.incomingCpu.size()) {
        gPendingStreamQ1900.phase = Q1900StreamPhase::Terrain;
        Q6H_LOGI("Q16.27 GPU READY: generation=%llu uploadedShapes=%zu visibleRefs=%zu frames=%zu textureCachePreserved=1",
                 static_cast<unsigned long long>(gPendingStreamQ1900.generation),
                 gPendingStreamQ1900.incomingGpu.size(),
                 gPendingStreamQ1900.visibleRefs.size(),
                 gPendingStreamQ1900.frames);
    }
}

void Q1900AdvanceCollision() {
    if(Fo3ResidentAssetLaneBlocked())return;
    if (gExteriorWorldspaceQ1890 == 0x0000003Cu && gQ1920LatestGridValid &&
        (std::abs(gPendingStreamQ1900.targetGridX - gQ1920LatestGridX) > 1 ||
         std::abs(gPendingStreamQ1900.targetGridY - gQ1920LatestGridY) > 1)) {
        Q6H_LOGW("Q16.27 RESIDENT PREP STALE: generation=%llu target=(%d,%d) actual=(%d,%d) action=cancel-before-collision reason=5x5-no-longer-covers-active-3x3",
                 static_cast<unsigned long long>(gPendingStreamQ1900.generation),
                 gPendingStreamQ1900.targetGridX, gPendingStreamQ1900.targetGridY,
                 gQ1920LatestGridX, gQ1920LatestGridY);
        Q1900CancelPending("resident-no-longer-covers-active-3x3");
        return;
    }

    if (!gPendingStreamQ1900.collisionWindowPrepared) {
        std::unordered_map<uint32_t, uint8_t> seenRefs;
        seenRefs.reserve(gPendingStreamQ1900.targetPlacements.size());
        size_t outsideCollisionWindow = 0u;
        constexpr int Q1950_COLLISION_GRID_RADIUS = 1;
        const int32_t collisionGridX = gPendingStreamQ1900.targetGridX;
        const int32_t collisionGridY = gPendingStreamQ1900.targetGridY;

        gPendingStreamQ1900.collisionPlacements.reserve(
            gPendingStreamQ1900.targetPlacements.size());
        for (const Fo3WorldPlacement& placement :
             gPendingStreamQ1900.targetPlacements) {
            const int32_t placementGridX = placement.hasExteriorGrid
                ? placement.gridX
                : static_cast<int32_t>(
                    std::floor(placement.x / Q1890_EXTERIOR_CELL_SIZE));
            const int32_t placementGridY = placement.hasExteriorGrid
                ? placement.gridY
                : static_cast<int32_t>(
                    std::floor(placement.y / Q1890_EXTERIOR_CELL_SIZE));
            if (std::abs(placementGridX - collisionGridX) >
                    Q1950_COLLISION_GRID_RADIUS ||
                std::abs(placementGridY - collisionGridY) >
                    Q1950_COLLISION_GRID_RADIUS) {
                ++outsideCollisionWindow;
                continue;
            }
            if (placement.refFormId == 0u ||
                !seenRefs.emplace(placement.refFormId, 1u).second ||
                Q74ShouldSkipPlacement(placement)) {
                continue;
            }
            gPendingStreamQ1900.collisionPlacements.push_back(placement);
            if (!IsFo3CollisionPlacementCachedQ1820(placement))
                gPendingStreamQ1900.collisionPrimePlacements.push_back(placement);
        }
        gPendingStreamQ1900.collisionWindowPrepared = true;

        Q6H_LOGI("Q18.2 COLLISION WINDOW: generation=%llu targetGrid=(%d,%d) visualPlacements=%zu localRenderableRefs=%zu primeMissRefs=%zu outside3x3=%zu radius=1 prewarmBudgetUs=%llu oldCollisionLive=1",
                 static_cast<unsigned long long>(gPendingStreamQ1900.generation),
                 gPendingStreamQ1900.targetGridX,
                 gPendingStreamQ1900.targetGridY,
                 gPendingStreamQ1900.targetPlacements.size(),
                 gPendingStreamQ1900.collisionPlacements.size(),
                 gPendingStreamQ1900.collisionPrimePlacements.size(),
                 outsideCollisionWindow,
                 static_cast<unsigned long long>(
                     Q1820_COLLISION_PRIME_BUDGET_US));
    }

    if (gPendingStreamQ1900.collisionPrimeCursor <
        gPendingStreamQ1900.collisionPrimePlacements.size()) {
        const auto frameStarted = std::chrono::steady_clock::now();
        ++gPendingStreamQ1900.collisionPrimeFrames;
        size_t processedThisFrame = 0u;

        while (gPendingStreamQ1900.collisionPrimeCursor <
               gPendingStreamQ1900.collisionPrimePlacements.size()) {
            const Fo3WorldPlacement& placement =
                gPendingStreamQ1900.collisionPrimePlacements[
                    gPendingStreamQ1900.collisionPrimeCursor++];
            size_t primedTriangles = 0u;
            const auto itemStarted = std::chrono::steady_clock::now();
            const bool primed = PrimeFo3CollisionPlacementCacheQ1820(
                placement,
                gExteriorOriginXQ1890,
                gExteriorOriginYQ1890,
                gExteriorOriginZQ1890,
                SCENE_FORWARD, FLOOR_Y, FO3_UNITS_PER_METRE,
                &primedTriangles);
            const uint64_t itemUs = static_cast<uint64_t>(
                std::chrono::duration_cast<std::chrono::microseconds>(
                    std::chrono::steady_clock::now() - itemStarted).count());
            gPendingStreamQ1900.collisionPrimeUs += itemUs;
            gPendingStreamQ1900.collisionPrimeMaxItemUs =
                std::max(gPendingStreamQ1900.collisionPrimeMaxItemUs, itemUs);
            if (!primed) {
                ++gPendingStreamQ1900.collisionPrimeFailed;
            } else if (primedTriangles == 0u) {
                ++gPendingStreamQ1900.collisionPrimeNegative;
            } else {
                ++gPendingStreamQ1900.collisionPrimeBuilt;
                gPendingStreamQ1900.collisionPrimeTriangles += primedTriangles;
            }
            ++processedThisFrame;
            PumpFo3AndroidEventsQ1860();

            const uint64_t frameUs = static_cast<uint64_t>(
                std::chrono::duration_cast<std::chrono::microseconds>(
                    std::chrono::steady_clock::now() - frameStarted).count());
            if (frameUs >= Q1820_COLLISION_PRIME_BUDGET_US) break;
        }

        if (gPendingStreamQ1900.collisionPrimeCursor <
            gPendingStreamQ1900.collisionPrimePlacements.size()) {
            if (gPendingStreamQ1900.collisionPrimeFrames <= 3u ||
                (gPendingStreamQ1900.collisionPrimeFrames % 30u) == 0u) {
                Q6H_LOGI("Q18.2 COLLISION PRIME: generation=%llu cursor=%zu/%zu processed=%zu built=%zu negative=%zu failed=%zu triangles=%zu primeUs=%llu maxItemUs=%llu oldCollisionLive=1",
                         static_cast<unsigned long long>(
                             gPendingStreamQ1900.generation),
                         gPendingStreamQ1900.collisionPrimeCursor,
                         gPendingStreamQ1900.collisionPrimePlacements.size(),
                         processedThisFrame,
                         gPendingStreamQ1900.collisionPrimeBuilt,
                         gPendingStreamQ1900.collisionPrimeNegative,
                         gPendingStreamQ1900.collisionPrimeFailed,
                         gPendingStreamQ1900.collisionPrimeTriangles,
                         static_cast<unsigned long long>(
                             gPendingStreamQ1900.collisionPrimeUs),
                         static_cast<unsigned long long>(
                             gPendingStreamQ1900.collisionPrimeMaxItemUs));
            }
            return;
        }

        Q6H_LOGI("Q18.2 COLLISION PRIME READY: generation=%llu refs=%zu built=%zu negative=%zu failed=%zu triangles=%zu frames=%zu primeUs=%llu maxItemUs=%llu",
                 static_cast<unsigned long long>(
                     gPendingStreamQ1900.generation),
                 gPendingStreamQ1900.collisionPrimePlacements.size(),
                 gPendingStreamQ1900.collisionPrimeBuilt,
                 gPendingStreamQ1900.collisionPrimeNegative,
                 gPendingStreamQ1900.collisionPrimeFailed,
                 gPendingStreamQ1900.collisionPrimeTriangles,
                 gPendingStreamQ1900.collisionPrimeFrames,
                 static_cast<unsigned long long>(
                     gPendingStreamQ1900.collisionPrimeUs),
                 static_cast<unsigned long long>(
                     gPendingStreamQ1900.collisionPrimeMaxItemUs));
        return; // publish on a clean frame after the final prewarm item
    }

    const auto publishStarted = std::chrono::steady_clock::now();
    PumpFo3AndroidEventsQ1860();
    SetNextFo3CollisionExteriorModeQ1931(true);
    gPendingStreamQ1900.collisionReady = InitializeFo3CollisionOverlay(
        gPendingStreamQ1900.collisionPlacements,
        gExteriorOriginXQ1890,
        gExteriorOriginYQ1890,
        gExteriorOriginZQ1890,
        SCENE_FORWARD, FLOOR_Y, FO3_UNITS_PER_METRE);
    PumpFo3AndroidEventsQ1860();

    gPendingStreamQ1900.collisionPublishUs = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - publishStarted).count());
    gPendingStreamQ1900.collisionUs =
        gPendingStreamQ1900.collisionPrimeUs +
        gPendingStreamQ1900.collisionPublishUs;

    gPendingStreamQ1900.phase = gPendingStreamQ1900.incomingPlacements.empty()
        ? Q1900StreamPhase::Terrain : Q1900StreamPhase::Cpu;

    Q6H_LOGI("Q18.2 COLLISION READY: generation=%llu uniqueRenderableRefs=%zu ready=%d staged=1 primeRefs=%zu primeFrames=%zu primeUs=%llu publishUs=%llu totalCollisionUs=%llu maxPrimeItemUs=%llu",
             static_cast<unsigned long long>(gPendingStreamQ1900.generation),
             gPendingStreamQ1900.collisionPlacements.size(),
             gPendingStreamQ1900.collisionReady ? 1 : 0,
             gPendingStreamQ1900.collisionPrimePlacements.size(),
             gPendingStreamQ1900.collisionPrimeFrames,
             static_cast<unsigned long long>(
                 gPendingStreamQ1900.collisionPrimeUs),
             static_cast<unsigned long long>(
                 gPendingStreamQ1900.collisionPublishUs),
             static_cast<unsigned long long>(
                 gPendingStreamQ1900.collisionUs),
             static_cast<unsigned long long>(
                 gPendingStreamQ1900.collisionPrimeMaxItemUs));
}

void Q1900AdvanceTerrain() {
    if(Fo3ResidentAssetLaneBlocked())return;
    const auto q1800TerrainStarted = std::chrono::steady_clock::now();
    static bool q1950TerrainWindowValid = false;
    static uint32_t q1950TerrainWorldspace = 0u;
    static uint32_t q1950TerrainPersistent = 0u;
    static int32_t q1950TerrainGridX = 0;
    static int32_t q1950TerrainGridY = 0;

    const bool q1950TerrainContextChanged =
        !q1950TerrainWindowValid ||
        q1950TerrainWorldspace != gExteriorWorldspaceQ1890 ||
        q1950TerrainPersistent != gExteriorPersistentCellQ1890;
    if (q1950TerrainContextChanged) {
        q1950TerrainWindowValid = true;
        q1950TerrainWorldspace = gExteriorWorldspaceQ1890;
        q1950TerrainPersistent = gExteriorPersistentCellQ1890;
        q1950TerrainGridX = gExteriorWindowGridXQ1890;
        q1950TerrainGridY = gExteriorWindowGridYQ1890;
        Q6H_LOGI("Q16.27 TERRAIN RESIDENCY RESET: worldspace=%08X persistent=%08X centre=(%d,%d) radius=3",
                 q1950TerrainWorldspace, q1950TerrainPersistent,
                 q1950TerrainGridX, q1950TerrainGridY);
    }

    const int32_t q1990TerrainReferenceGridX = gQ1920LatestGridValid
        ? gQ1920LatestGridX : gPendingStreamQ1900.targetGridX;
    const int32_t q1990TerrainReferenceGridY = gQ1920LatestGridValid
        ? gQ1920LatestGridY : gPendingStreamQ1900.targetGridY;
    const int q1950TerrainDx = std::abs(q1990TerrainReferenceGridX - q1950TerrainGridX);
    const int q1950TerrainDy = std::abs(q1990TerrainReferenceGridY - q1950TerrainGridY);
    // Radius 3 can keep an actual-centred radius-1 near world fully backed while
    // actualGrid moves two cells from the retained LAND centre.
    if (q1950TerrainDx <= 2 && q1950TerrainDy <= 2) {
        gPendingStreamQ1900.terrainReady = true;
        gPendingStreamQ1900.terrainUs += static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() - q1800TerrainStarted).count());
        gPendingStreamQ1900.phase = Q1900StreamPhase::Commit;
        Q6H_LOGI("Q16.27 TERRAIN RETAIN: generation=%llu retainedCentre=(%d,%d) target=(%d,%d) delta=(%d,%d) radius=3 fullGpuRebuild=0",
                 static_cast<unsigned long long>(gPendingStreamQ1900.generation),
                 q1950TerrainGridX, q1950TerrainGridY,
                 gPendingStreamQ1900.targetGridX, gPendingStreamQ1900.targetGridY,
                 q1950TerrainDx, q1950TerrainDy);
        return;
    }

    PumpFo3AndroidEventsQ1860();
    const float q1990TerrainSelectionGameX =
        (static_cast<float>(q1990TerrainReferenceGridX) + 0.5f) * Q1890_EXTERIOR_CELL_SIZE;
    const float q1990TerrainSelectionGameY =
        (static_cast<float>(q1990TerrainReferenceGridY) + 0.5f) * Q1890_EXTERIOR_CELL_SIZE;
    SetFo3TerrainSelectionOverrideQ1890(
        true, q1990TerrainSelectionGameX, q1990TerrainSelectionGameY);
    gPendingStreamQ1900.terrainReady = InitializeFo3TerrainRenderQ76(
        gExteriorWorldspaceQ1890,
        gExteriorOriginXQ1890,
        gExteriorOriginYQ1890,
        gExteriorOriginZQ1890,
        SCENE_FORWARD, FLOOR_Y, FO3_UNITS_PER_METRE);
    SetFo3TerrainSelectionOverrideQ1890(false, 0.0f, 0.0f);
    if (gPendingStreamQ1900.terrainReady) {
        q1950TerrainGridX = q1990TerrainReferenceGridX;
        q1950TerrainGridY = q1990TerrainReferenceGridY;
        Q6H_LOGI("Q16.27 TERRAIN RECENTER: generation=%llu centre=(%d,%d) radius=3 fullGpuRebuild=1",
                 static_cast<unsigned long long>(gPendingStreamQ1900.generation),
                 q1950TerrainGridX, q1950TerrainGridY);
    }
    if (gPendingStreamQ1900.terrainReady) {
        ActivateFo3TerrainGroundingQ77(
            gExteriorWorldspaceQ1890,
            gExteriorOriginXQ1890,
            gExteriorOriginYQ1890,
            gExteriorOriginZQ1890,
            SCENE_FORWARD, FLOOR_Y, FO3_UNITS_PER_METRE);
    }
    PumpFo3AndroidEventsQ1860();
    gPendingStreamQ1900.terrainUs += static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - q1800TerrainStarted).count());
    gPendingStreamQ1900.phase = Q1900StreamPhase::Commit;

    Q6H_LOGI("Q18 TERRAIN READY: generation=%llu selection=(%.2f %.2f) ready=%d isolatedFrame=1 originPreserved=1",
             static_cast<unsigned long long>(gPendingStreamQ1900.generation),
             gPendingStreamQ1900.selectionGameX,
             gPendingStreamQ1900.selectionGameY,
             gPendingStreamQ1900.terrainReady ? 1 : 0);
}

void Q1900CommitWindow() {
    if(Fo3ResidentAssetLaneBlocked())return;
    const auto q1800CommitStarted = std::chrono::steady_clock::now();
    if (gExteriorWorldspaceQ1890 == 0x0000003Cu && gQ1920LatestGridValid &&
        (std::abs(gPendingStreamQ1900.targetGridX - gQ1920LatestGridX) > 1 ||
         std::abs(gPendingStreamQ1900.targetGridY - gQ1920LatestGridY) > 1)) {
        Q6H_LOGW("Q16.27 RESIDENT COMMIT STALE: generation=%llu target=(%d,%d) actual=(%d,%d) action=cancel reason=5x5-no-longer-covers-active-3x3",
                 static_cast<unsigned long long>(gPendingStreamQ1900.generation),
                 gPendingStreamQ1900.targetGridX, gPendingStreamQ1900.targetGridY,
                 gQ1920LatestGridX, gQ1920LatestGridY);
        Q1900CancelPending("resident-no-longer-covers-active-3x3-at-commit");
        return;
    }
    const size_t oldShapes = gObjects.size();
    const size_t enteringShapes = gPendingStreamQ1900.incomingGpu.size();
    std::vector<GpuObject> replacement;
    replacement.reserve(gPendingStreamQ1900.retainedShapes + enteringShapes);

    size_t retiredShapes = 0u;
    gFo3VisualPublication.Changed();
    for (GpuObject& object : gObjects) {
        if (gPendingStreamQ1900.targetRefs.find(object.refFormId) !=
            gPendingStreamQ1900.targetRefs.end()) {
            replacement.push_back(std::move(object));
            // GpuObject is not an owning RAII type; clear moved geometry handles
            // so no later cleanup path can accidentally delete retained shapes.
            object.vbo = 0u;
            object.vao = 0u;
        } else {
            Q1900DeleteGpuShape(object);
            ++retiredShapes;
        }
    }
    gObjects.clear();

    for (GpuObject& object : gPendingStreamQ1900.incomingGpu) {
        replacement.push_back(std::move(object));
        object.vbo = 0u;
        object.vao = 0u;
    }

    gObjects = std::move(replacement);
    gSceneReady = !gObjects.empty();
    gLoggedFirstDraw = false;
    gExteriorWindowGridXQ1890 = gPendingStreamQ1900.targetGridX;
    gExteriorWindowGridYQ1890 = gPendingStreamQ1900.targetGridY;

    const float q2090WaterSelectionX =
        (static_cast<float>(gExteriorWindowGridXQ1890) + 0.5f) *
        Q1890_EXTERIOR_CELL_SIZE;
    const float q2090WaterSelectionY =
        (static_cast<float>(gExteriorWindowGridYQ1890) + 0.5f) *
        Q1890_EXTERIOR_CELL_SIZE;
    LoadFo3WaterSceneQ2070(
        gExteriorWorldspaceQ1890,
        q2090WaterSelectionX, q2090WaterSelectionY);

    size_t triangles = 0u;
    for (const GpuObject& object : gObjects) {
        triangles += static_cast<size_t>(object.vertexCount / 3);
    }

    Q1900LogLifetimeQ19(enteringShapes, retiredShapes);
    Q6H_LOGI("DETAIL COMMIT generation=%llu before=%zu retained=%zu entered=%zu retired=%zu finalLive=%zu balance=%d",
        (unsigned long long)gPendingStreamQ1900.generation,oldShapes,oldShapes-retiredShapes,
        enteringShapes,retiredShapes,gObjects.size(),
        gObjects.size()==oldShapes-retiredShapes+enteringShapes);

    const uint64_t generation = gPendingStreamQ1900.generation;
    const size_t frames = gPendingStreamQ1900.frames;
    const size_t retainedShapes = gPendingStreamQ1900.retainedShapes;
    const bool collisionReady = gPendingStreamQ1900.collisionReady;
    const bool terrainReady = gPendingStreamQ1900.terrainReady;

    const uint64_t q1800CommitUs = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - q1800CommitStarted).count());
    const uint64_t q1800TotalUs = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - gPendingStreamQ1900.startedAt).count());

    Q6H_LOGI("Q18 WINDOW READY: generation=%llu grid=(%d,%d) oldShapes=%zu retainedShapes=%zu enteringShapes=%zu retiredShapes=%zu liveShapes=%zu triangles=%zu stagedFrames=%zu collisionReady=%d terrainReady=%d metadataUs=%llu cpuUs=%llu gpuUs=%llu collisionUs=%llu collisionPrimeUs=%llu collisionPublishUs=%llu terrainUs=%llu commitUs=%llu totalUs=%llu originPreserved=1 playerReset=0 fullSceneRebuild=0",
             static_cast<unsigned long long>(generation),
             gExteriorWindowGridXQ1890, gExteriorWindowGridYQ1890,
             oldShapes, retainedShapes, enteringShapes, retiredShapes,
             gObjects.size(), triangles, frames,
             collisionReady ? 1 : 0, terrainReady ? 1 : 0,
             static_cast<unsigned long long>(gPendingStreamQ1900.metadataUs),
             static_cast<unsigned long long>(gPendingStreamQ1900.cpuUs),
             static_cast<unsigned long long>(gPendingStreamQ1900.gpuUs),
             static_cast<unsigned long long>(gPendingStreamQ1900.collisionUs),
             static_cast<unsigned long long>(gPendingStreamQ1900.collisionPrimeUs),
             static_cast<unsigned long long>(gPendingStreamQ1900.collisionPublishUs),
             static_cast<unsigned long long>(gPendingStreamQ1900.terrainUs),
             static_cast<unsigned long long>(q1800CommitUs),
             static_cast<unsigned long long>(q1800TotalUs));

    gPendingStreamQ1900 = Q1900PendingStream{};
    gExteriorStreamBusyQ1890 = false;
}

void Q1900AdvanceStream() {
    if(Fo3ResidentAssetLaneBlocked())return;
    if (!gPendingStreamQ1900.active) return;
    ++gPendingStreamQ1900.frames;

    // Let explicit door/cell loading own the renderer while its loading state is
    // visible. A detached metadata read may finish meanwhile, but is not consumed.
    if (IsFo3LoadingVisible()) return;

    const bool contextChanged =
        !gExteriorStreamingActiveQ1890 ||
        gPendingStreamQ1900.sourceWorldspace != gExteriorWorldspaceQ1890 ||
        gPendingStreamQ1900.sourcePersistentCell != gExteriorPersistentCellQ1890 ||
        std::fabs(gPendingStreamQ1900.sourceOriginX - gExteriorOriginXQ1890) > 0.01f ||
        std::fabs(gPendingStreamQ1900.sourceOriginY - gExteriorOriginYQ1890) > 0.01f ||
        std::fabs(gPendingStreamQ1900.sourceOriginZ - gExteriorOriginZQ1890) > 0.01f;
    if (contextChanged) {
        Q1900CancelPending("scene-context-changed");
        return;
    }

    if (gQ1920LatestGridValid &&
        (std::abs(gPendingStreamQ1900.targetGridX - gQ1920LatestGridX) > 1 ||
         std::abs(gPendingStreamQ1900.targetGridY - gQ1920LatestGridY) > 1)) {
        Q6H_LOGW("Q16.27 RESIDENT STALE EARLY: generation=%llu target=(%d,%d) actual=(%d,%d) action=cancel-before-more-work reason=5x5-no-longer-covers-active-3x3",
                 static_cast<unsigned long long>(gPendingStreamQ1900.generation),
                 gPendingStreamQ1900.targetGridX, gPendingStreamQ1900.targetGridY,
                 gQ1920LatestGridX, gQ1920LatestGridY);
        Q1900CancelPending("resident-no-longer-covers-active-3x3");
        return;
    }

    switch (gPendingStreamQ1900.phase) {
        case Q1900StreamPhase::Metadata:
            Q1900PrepareMetadata();
            break;
        case Q1900StreamPhase::Cpu:
            Q1900AdvanceCpu();
            break;
        case Q1900StreamPhase::Gpu:
            Q1900AdvanceGpu();
            break;
        case Q1900StreamPhase::Collision:
            Q1900AdvanceCollision();
            break;
        case Q1900StreamPhase::Terrain:
            Q1900AdvanceTerrain();
            break;
        case Q1900StreamPhase::Commit:
            Q1900CommitWindow();
            break;
    }
}

#include "fo3-cell-streaming.inc"

bool DrainFo3TransitionBackgroundWork() {
    Q1900ConsumeWorkerQ19();
    if (gWorldStreaming.collisionTask) {
        if (!gWorldStreaming.collisionTask->ready.load(std::memory_order_acquire)) return false;
        DiscardFo3CollisionSnapshotQ1930(gWorldStreaming.collisionTask->snapshotToken);
        gWorldStreaming.collisionTask.reset();
    }
    return !Q1900AnyCellWorkerQ19() && DrainFo3TerrainStreamingCpuQ2000();
}

void UpdateFo3ExteriorStreamingQ1890(float virtualHeadX, float virtualHeadZ) {
    if (Fo3ResidentAssetLaneBlocked() || gSceneLoad.active ||
        (IsFo3LoadingVisible() && !gQ2013ExteriorWarmupPending)) return;
    static std::chrono::steady_clock::time_point q1970PreviousUpdate{};
    static uint64_t q1970PreviousLodUs = 0u;
    static uint64_t q1970PreviousDetailUs = 0u;
    const auto q1970UpdateStarted = std::chrono::steady_clock::now();
    if (q1970PreviousUpdate.time_since_epoch().count() != 0) {
        const uint64_t gapUs = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(
                q1970UpdateStarted - q1970PreviousUpdate).count());
        if (gapUs >= 50000u) {
            Q6H_LOGW("Q19.7 FRAME GAP: gapUs=%llu thresholdUs=50000 previousLodUs=%llu previousDetailUs=%llu worldspace=%08X",
                     static_cast<unsigned long long>(gapUs),
                     static_cast<unsigned long long>(q1970PreviousLodUs),
                     static_cast<unsigned long long>(q1970PreviousDetailUs),
                     gExteriorWorldspaceQ1890);
        }
    }
    q1970PreviousUpdate = q1970UpdateStarted;
    q1970PreviousLodUs = 0u;
    q1970PreviousDetailUs = 0u;

    if (!gExteriorStreamingActiveQ1890) {
        gQ1920LatestGridValid = false;
        gQ2021PlayerSceneValid = false;
        return;
    }

    const float gameX = gExteriorOriginXQ1890 +
                        virtualHeadX * FO3_UNITS_PER_METRE;
    const float gameY = gExteriorOriginYQ1890 +
                        (SCENE_FORWARD - virtualHeadZ) * FO3_UNITS_PER_METRE;
    gQ2021PlayerSceneValid = true;
    gQ2021PlayerSceneX = virtualHeadX;
    gQ2021PlayerSceneZ = virtualHeadZ;
    const int32_t actualGridX = static_cast<int32_t>(
        std::floor(gameX / Q1890_EXTERIOR_CELL_SIZE));
    const int32_t actualGridY = static_cast<int32_t>(
        std::floor(gameY / Q1890_EXTERIOR_CELL_SIZE));
    gQ1920LatestGridValid = true;
    gQ1920LatestGridX = actualGridX;
    gQ1920LatestGridY = actualGridY;
    if (gExteriorWorldspaceQ1890 != 0u) {
        // Q20.10: CELL-specific streaming now owns every exterior worldspace,
        // including child worlds such as MegatonWorld. Native Level4 LOD remains
        // Wasteland-only because those archive paths are authored for 0000003C.
        const auto q1970DetailStarted = std::chrono::steady_clock::now();
        Q1900UpdateCellStreamingQ19(gameX, gameY, actualGridX, actualGridY);
        q1970PreviousDetailUs = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() - q1970DetailStarted).count());

        if (gExteriorWorldspaceQ1890 == 0x0000003Cu) {
            if (gQ2013ExteriorWarmupPending &&
                IsFo3LoadingVisible() &&
                gQ2013ExteriorWarmupStarted.time_since_epoch().count() == 0) {
                gQ2013ExteriorWarmupStarted =
                    std::chrono::steady_clock::now();
                Q6H_LOGI("Q20.25 EXTERIOR WARMUP STREAM START: actual=(%d,%d) timerOrigin=first-wasteland-stream-frame",
                         actualGridX, actualGridY);
            }

            const auto q1970LodStarted = std::chrono::steady_clock::now();
            Q1990EnsureNativeLodForCell(actualGridX, actualGridY,
                                        gExteriorOriginXQ1890,
                                        gExteriorOriginYQ1890,
                                        gExteriorOriginZQ1890);
            q1970PreviousLodUs = static_cast<uint64_t>(
                std::chrono::duration_cast<std::chrono::microseconds>(
                    std::chrono::steady_clock::now() - q1970LodStarted).count());

            if (gQ2013ExteriorWarmupPending && IsFo3LoadingVisible()) {
                size_t detailReady = 0u;
                size_t lodReady = 0u;
                const bool detailComplete =
                    Q1900WarmShellReadyQ2013(
                        actualGridX, actualGridY, &detailReady);
                Q2013NativeLodBootstrapReadyQ19(
                    actualGridX, actualGridY, &lodReady);
                size_t level32Ready = 0u, level32Target = 0u;
                size_t highReady = 0u, highTarget = 0u;
                Q2024GetAuthoredWarmupState(
                    level32Ready, level32Target,
                    highReady, highTarget);
                const bool nearLodComplete = lodReady >= 9u;
                // Q245: empty requested LOD windows are complete. v244 omits
                // out-of-range High VWD and coarse tiles, so the old nonzero
                // target requirements could keep loading visible forever.
                // Wait for archive discovery before treating zero as empty.
                const bool horizonComplete =
                    gQ2023LodAssetsDiscovered &&
                    level32Ready >= level32Target &&
                    highReady >= highTarget;
                const uint64_t warmupUs =
                    gQ2013ExteriorWarmupStarted.time_since_epoch().count() == 0
                        ? 0u
                        : static_cast<uint64_t>(
                            std::chrono::duration_cast<std::chrono::microseconds>(
                                std::chrono::steady_clock::now() -
                                gQ2013ExteriorWarmupStarted).count());
                const bool timeout = warmupUs >= 25000000u;
                if (timeout && !gFo3LoadingWarmupWarned) {
                    gFo3LoadingWarmupWarned = true;
                    Q6H_LOGW("LOADING WARMUP STILL PENDING: detail=%zu/49 nearLOD=%zu/9 coarseLevel16=%zu/%zu high=%zu/%zu assetsDiscovered=%d; presentation stays covered until requested content is ready",
                             detailReady, lodReady, level32Ready, level32Target, highReady, highTarget,
                             gQ2023LodAssetsDiscovered ? 1 : 0);
                }
                if (Fo3LoadingExteriorReady(detailComplete, nearLodComplete, horizonComplete)) {
                    Q6H_LOGI("Q20.25 EXTERIOR WARMUP COMPLETE: detailReady=%zu/49 nearLevel4=%zu/9 coarseLevel16=%zu/%zu high=%zu/%zu elapsedUs=%llu timeout=%d action=release-loading-screen",
                             detailReady, lodReady,
                             level32Ready, level32Target,
                             highReady, highTarget,
                             static_cast<unsigned long long>(warmupUs),
                             timeout ? 1 : 0);
                    gQ2013ExteriorWarmupPending = false;
                    NotifyFo3TransitionComplete();
                }
            }
        }

        const uint64_t q1970TotalUs = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() - q1970UpdateStarted).count());
        if (q1970TotalUs >= 50000u) {
            Q6H_LOGW("Q20.10 STREAM STALL: totalUs=%llu lodUs=%llu detailUs=%llu worldspace=%08X actual=(%d,%d) streamBusy=%d",
                     static_cast<unsigned long long>(q1970TotalUs),
                     static_cast<unsigned long long>(q1970PreviousLodUs),
                     static_cast<unsigned long long>(q1970PreviousDetailUs),
                     gExteriorWorldspaceQ1890,
                     actualGridX, actualGridY,
                     gExteriorStreamBusyQ1890 ? 1 : 0);
        }
        return;
    }

    static bool q1970ActiveLogReady = false;
    static int32_t q1970LastActiveGridX = 0;
    static int32_t q1970LastActiveGridY = 0;
    if (!q1970ActiveLogReady || actualGridX != q1970LastActiveGridX ||
        actualGridY != q1970LastActiveGridY) {
        q1970ActiveLogReady = true;
        q1970LastActiveGridX = actualGridX;
        q1970LastActiveGridY = actualGridY;
        size_t q1970ActiveShapes = 0u;
        size_t q1970ActiveTriangles = 0u;
        for (const GpuObject& q1970Object : gObjects) {
            if (!Q1970ShouldRenderFullDetail(q1970Object)) continue;
            ++q1970ActiveShapes;
            q1970ActiveTriangles += static_cast<size_t>(q1970Object.vertexCount / 3);
        }
        Q6H_LOGI("Q20.21 VANILLA HANDOFF: actual=(%d,%d) residentCentre=(%d,%d) residentShapes=%zu activeShapes=%zu activeTriangles=%zu uGrids=5 distantCount=20 fadeStartGame=6144 fadeEndGame=10240 fadePercent=0.6 popObjects=0 mode=continuous-radius+a2c",
                 actualGridX, actualGridY,
                 gExteriorWindowGridXQ1890, gExteriorWindowGridYQ1890,
                 gObjects.size(), q1970ActiveShapes, q1970ActiveTriangles);
    }

    // Give a pending generation current player position before it advances.
    Q1900AdvanceStream();
    if (gExteriorStreamBusyQ1890 || IsFo3LoadingVisible()) return;

    static uint32_t q1920MotionWorldspace = 0u;
    static uint32_t q1920MotionPersistent = 0u;
    static float q1920MotionOriginX = 0.0f;
    static float q1920MotionOriginY = 0.0f;
    static bool q1920MotionReady = false;
    static float q1920PreviousGameX = 0.0f;
    static float q1920PreviousGameY = 0.0f;
    static float q1920SmoothDx = 0.0f;
    static float q1920SmoothDy = 0.0f;
    static int32_t q1920PreviousActualGridX = 0;
    static int32_t q1920PreviousActualGridY = 0;

    const bool newContext = !q1920MotionReady ||
        q1920MotionWorldspace != gExteriorWorldspaceQ1890 ||
        q1920MotionPersistent != gExteriorPersistentCellQ1890 ||
        std::fabs(q1920MotionOriginX - gExteriorOriginXQ1890) > 0.01f ||
        std::fabs(q1920MotionOriginY - gExteriorOriginYQ1890) > 0.01f;
    if (newContext) {
        q1920MotionWorldspace = gExteriorWorldspaceQ1890;
        q1920MotionPersistent = gExteriorPersistentCellQ1890;
        q1920MotionOriginX = gExteriorOriginXQ1890;
        q1920MotionOriginY = gExteriorOriginYQ1890;
        q1920MotionReady = true;
        q1920PreviousGameX = gameX;
        q1920PreviousGameY = gameY;
        q1920SmoothDx = 0.0f;
        q1920SmoothDy = 0.0f;
        q1920PreviousActualGridX = actualGridX;
        q1920PreviousActualGridY = actualGridY;
        Q6H_LOGI("Q16.27 MOTION RESET: worldspace=%08X persistent=%08X actual=(%d,%d) reason=context",
                 gExteriorWorldspaceQ1890, gExteriorPersistentCellQ1890,
                 actualGridX, actualGridY);
        return;
    }

    const int32_t q1830PreviousActualGridX = q1920PreviousActualGridX;
    const int32_t q1830PreviousActualGridY = q1920PreviousActualGridY;
    const bool actualCellChanged =
        actualGridX != q1830PreviousActualGridX ||
        actualGridY != q1830PreviousActualGridY;
    q1920PreviousActualGridX = actualGridX;
    q1920PreviousActualGridY = actualGridY;

    const float frameDx = gameX - q1920PreviousGameX;
    const float frameDy = gameY - q1920PreviousGameY;
    q1920PreviousGameX = gameX;
    q1920PreviousGameY = gameY;

    // A single rendered-frame delta larger than this is a stall, teleport or
    // scene discontinuity, not a locomotion velocity sample. Do not predict from it.
    constexpr float Q1920_MAX_VALID_FRAME_DELTA = 96.0f;
    if (std::fabs(frameDx) > Q1920_MAX_VALID_FRAME_DELTA ||
        std::fabs(frameDy) > Q1920_MAX_VALID_FRAME_DELTA) {
        const int q1830CellDx = actualGridX - q1830PreviousActualGridX;
        const int q1830CellDy = actualGridY - q1830PreviousActualGridY;
        const bool q1830AdjacentTravel =
            std::abs(q1830CellDx) <= 2 && std::abs(q1830CellDy) <= 2 &&
            (q1830CellDx != 0 || q1830CellDy != 0);
        if (q1830AdjacentTravel) {
            q1920SmoothDx = q1830CellDx > 0 ? 1.0f : (q1830CellDx < 0 ? -1.0f : 0.0f);
            q1920SmoothDy = q1830CellDy > 0 ? 1.0f : (q1830CellDy < 0 ? -1.0f : 0.0f);
        } else {
            q1920SmoothDx = 0.0f;
            q1920SmoothDy = 0.0f;
        }
        Q6H_LOGW("Q18.3 MOTION SAMPLE REJECTED: delta=(%.2f %.2f) actual=(%d,%d) inferredCellDirection=(%d,%d) reason=stall-or-teleport",
                 frameDx, frameDy, actualGridX, actualGridY,
                 q1830CellDx, q1830CellDy);
    } else {
        q1920SmoothDx = q1920SmoothDx * 0.82f + frameDx * 0.18f;
        q1920SmoothDy = q1920SmoothDy * 0.82f + frameDy * 0.18f;
    }

    // Q18.3: crossing an authored CELL boundary is not itself a reason to rebuild.
    // A resident radius-2 window still fully covers the actual-centred radius-1
    // draw/collision neighborhood while actual is at most one CELL from its centre.
    // Keep using that runway and prepare the next strip from motion direction.
    if (actualCellChanged &&
        std::abs(actualGridX - gExteriorWindowGridXQ1890) <= 1 &&
        std::abs(actualGridY - gExteriorWindowGridYQ1890) <= 1) {
        Q6H_LOGI("Q18.3 RESIDENT RUNWAY: window=(%d,%d) actual=(%d,%d) boundaryRecenter=0 residentRadius=2 activeRadius=1",
                 gExteriorWindowGridXQ1890, gExteriorWindowGridYQ1890,
                 actualGridX, actualGridY);
    }

    // Q18.4: if streaming ever falls far enough behind that the live 5x5 no
    // longer covers the actual-centred 3x3, this is recovery, not prediction.
    // Jump the target centre directly under the player. The old one-CELL step
    // could itself be >1 CELL behind actual, so the stale guard cancelled it
    // immediately and requeued forever.
    if (std::abs(actualGridX - gExteriorWindowGridXQ1890) > 1 ||
        std::abs(actualGridY - gExteriorWindowGridYQ1890) > 1) {
        const int32_t q1980CatchupGridX = actualGridX;
        const int32_t q1980CatchupGridY = actualGridY;
        const float selectionX =
            (static_cast<float>(q1980CatchupGridX) + 0.5f) * Q1890_EXTERIOR_CELL_SIZE;
        const float selectionY =
            (static_cast<float>(q1980CatchupGridY) + 0.5f) * Q1890_EXTERIOR_CELL_SIZE;
        Q6H_LOGW("Q18.4 DIRECT CATCHUP: window=(%d,%d) actual=(%d,%d) target=(%d,%d) selection=(%.2f %.2f) reason=resident-runway-missed",
                 gExteriorWindowGridXQ1890, gExteriorWindowGridYQ1890,
                 actualGridX, actualGridY, q1980CatchupGridX, q1980CatchupGridY,
                 selectionX, selectionY);
        Q1900BeginStream(selectionX, selectionY,
                         q1980CatchupGridX, q1980CatchupGridY);
        return;
    }

    // MegatonExterior (00000A74) is a small child worldspace whose loader already
    // selects the complete authored worldspace. Recentering it buys nothing and
    // was the source of the stale generation observed during the Megaton exit.
    if (gExteriorWorldspaceQ1890 == 0x00000A74u) return;

    const float cellMinX = static_cast<float>(actualGridX) * Q1890_EXTERIOR_CELL_SIZE;
    const float cellMinY = static_cast<float>(actualGridY) * Q1890_EXTERIOR_CELL_SIZE;
    const float localX = gameX - cellMinX;
    const float localY = gameY - cellMinY;
    const float distWest = localX;
    const float distEast = Q1890_EXTERIOR_CELL_SIZE - localX;
    const float distSouth = localY;
    const float distNorth = Q1890_EXTERIOR_CELL_SIZE - localY;

    constexpr float Q1920_PREFETCH_DISTANCE = 4096.0f; // Q16.27 earliest stable-direction adjacent prefetch
    constexpr float Q1920_DIRECTION_EPSILON = 0.35f;
    int axis = 0; // 1 = X, 2 = Y
    int step = 0;
    float bestDistance = Q1920_PREFETCH_DISTANCE + 1.0f;

    if (q1920SmoothDx > Q1920_DIRECTION_EPSILON && distEast < bestDistance) {
        axis = 1; step = 1; bestDistance = distEast;
    }
    if (q1920SmoothDx < -Q1920_DIRECTION_EPSILON && distWest < bestDistance) {
        axis = 1; step = -1; bestDistance = distWest;
    }
    if (q1920SmoothDy > Q1920_DIRECTION_EPSILON && distNorth < bestDistance) {
        axis = 2; step = 1; bestDistance = distNorth;
    }
    if (q1920SmoothDy < -Q1920_DIRECTION_EPSILON && distSouth < bestDistance) {
        axis = 2; step = -1; bestDistance = distSouth;
    }
    if (axis == 0 || bestDistance > Q1920_PREFETCH_DISTANCE) return;

    // Move the resident centre by exactly one CELL. If it is already one CELL
    // ahead of the player, hold it there; if it trails by one, this catches the
    // resident window up without treating the boundary as a load trigger.
    int32_t desiredGridX = gExteriorWindowGridXQ1890;
    int32_t desiredGridY = gExteriorWindowGridYQ1890;
    if (axis == 1) {
        desiredGridX = std::clamp(gExteriorWindowGridXQ1890 + step,
                                  actualGridX - 1, actualGridX + 1);
    } else {
        desiredGridY = std::clamp(gExteriorWindowGridYQ1890 + step,
                                  actualGridY - 1, actualGridY + 1);
    }

    if (desiredGridX == gExteriorWindowGridXQ1890 &&
        desiredGridY == gExteriorWindowGridYQ1890) return;

    const float selectionGameX =
        (static_cast<float>(desiredGridX) + 0.5f) * Q1890_EXTERIOR_CELL_SIZE;
    const float selectionGameY =
        (static_cast<float>(desiredGridY) + 0.5f) * Q1890_EXTERIOR_CELL_SIZE;
    Q6H_LOGI("Q18.3 RESIDENT PREFETCH: window=(%d,%d) actual=(%d,%d) desired=(%d,%d) axis=%c step=%d edgeDistance=%.1f smoothDelta=(%.2f %.2f) selection=(%.2f %.2f)",
             gExteriorWindowGridXQ1890, gExteriorWindowGridYQ1890,
             actualGridX, actualGridY, desiredGridX, desiredGridY,
             axis == 1 ? 'X' : 'Y', step, bestDistance,
             q1920SmoothDx, q1920SmoothDy,
             selectionGameX, selectionGameY);
    Q1900BeginStream(selectionGameX, selectionGameY,
                     desiredGridX, desiredGridY);
}

int32_t Q1970FloorToLevel4Block(int32_t cell) {
    int32_t quotient = cell / 4;
    if (cell < 0 && (cell % 4) != 0) --quotient;
    return quotient * 4;
}

void Q1970ProbeLodPath(const char* kind, const std::string& path,
                       int32_t blockX, int32_t blockY) {
    std::vector<uint8_t> raw;
    std::string resolved;
    const bool found = LoadFalloutMeshFile(path, raw, &resolved);
    std::vector<Fo3StaticNifMesh> meshes;
    const bool parsed = found && LoadFo3StaticNifMeshes(path, meshes) && !meshes.empty();

    float minX = 1e30f, minY = 1e30f, minZ = 1e30f;
    float maxX = -1e30f, maxY = -1e30f, maxZ = -1e30f;
    size_t vertices = 0u;
    size_t triangles = 0u;
    if (parsed) {
        for (const Fo3StaticNifMesh& mesh : meshes) {
            vertices += mesh.positions.size() / 3u;
            triangles += mesh.indices.size() / 3u;
            for (size_t i = 0u; i + 2u < mesh.positions.size(); i += 3u) {
                minX = std::min(minX, mesh.positions[i]);
                minY = std::min(minY, mesh.positions[i + 1u]);
                minZ = std::min(minZ, mesh.positions[i + 2u]);
                maxX = std::max(maxX, mesh.positions[i]);
                maxY = std::max(maxY, mesh.positions[i + 1u]);
                maxZ = std::max(maxZ, mesh.positions[i + 2u]);
            }
        }
    }

    Q6H_LOGI("Q16.27 NATIVE LOD PROBE: kind=%s block=(%d,%d) found=%d bytes=%zu parsed=%d shapes=%zu vertices=%zu triangles=%zu bounds=[%.1f %.1f %.1f]-[%.1f %.1f %.1f] path=%s resolved=%s",
             kind, blockX, blockY, found ? 1 : 0, raw.size(), parsed ? 1 : 0,
             meshes.size(), vertices, triangles,
             parsed ? minX : 0.0f, parsed ? minY : 0.0f, parsed ? minZ : 0.0f,
             parsed ? maxX : 0.0f, parsed ? maxY : 0.0f, parsed ? maxZ : 0.0f,
             path.c_str(), resolved.empty() ? "<none>" : resolved.c_str());
}

void Q1970ProbeNativeLod(float gameX, float gameY) {
    static bool q1970Probed = false;
    if (q1970Probed) return;
    q1970Probed = true;

    const int32_t cellX = static_cast<int32_t>(std::floor(gameX / Q1890_EXTERIOR_CELL_SIZE));
    const int32_t cellY = static_cast<int32_t>(std::floor(gameY / Q1890_EXTERIOR_CELL_SIZE));
    const int32_t blockX = Q1970FloorToLevel4Block(cellX);
    const int32_t blockY = Q1970FloorToLevel4Block(cellY);
    const std::string suffix = "Wasteland.Level4.X" + std::to_string(blockX) +
                               ".Y" + std::to_string(blockY) + ".NIF";
    const std::string terrainPath = "Landscape\\LOD\\Wasteland\\" + suffix;
    const std::string objectPath = "Landscape\\LOD\\Wasteland\\Blocks\\" + suffix;
    Q6H_LOGI("Q16.27 NATIVE LOD EXPECTED: playerCell=(%d,%d) level4Block=(%d,%d)",
             cellX, cellY, blockX, blockY);
    Q1970ProbeLodPath("terrain", terrainPath, blockX, blockY);
    Q1970ProbeLodPath("objects", objectPath, blockX, blockY);
}

bool Q1970GetActiveGrid(int32_t& gridX, int32_t& gridY) {
    if (gExteriorWorldspaceQ1890 != 0x0000003Cu) return false;
    if (gQ1920LatestGridValid) {
        gridX = gQ1920LatestGridX;
        gridY = gQ1920LatestGridY;
    } else {
        gridX = gExteriorWindowGridXQ1890;
        gridY = gExteriorWindowGridYQ1890;
    }
    return true;
}

bool Q1970ShouldRenderFullDetail(const GpuObject& object) {
    if (object.q1990NativeLod) return true;
    int32_t activeGridX = 0;
    int32_t activeGridY = 0;
    if (!Q1970GetActiveGrid(activeGridX, activeGridY)) return true;

    const int cheb =
        std::max(std::abs(object.q1970GridX - activeGridX),
                 std::abs(object.q1970GridY - activeGridY));

    if (gExteriorWorldspaceQ1890 != 0x0000003Cu ||
        !gQ2021PlayerSceneValid) {
        if (cheb <= 2) return true;
        if (cheb > 3) return false;
        return true;
    }

    // Q20.25: keep the generic Q20.21 fade for authored VWD/static objects.
    // Non-VWD landscape rocks have no generated block replacement in the
    // overwhelming majority of the ESM, so let already-resident rock detail
    // survive to the edge of the 7x7 visual cache and fade there instead.
    if (cheb > 3) return false;
    const float nearestX =
        gQ2021PlayerSceneX < object.minX ? object.minX :
        (gQ2021PlayerSceneX > object.maxX ? object.maxX :
         gQ2021PlayerSceneX);
    const float nearestZ =
        gQ2021PlayerSceneZ < object.minZ ? object.minZ :
        (gQ2021PlayerSceneZ > object.maxZ ? object.maxZ :
         gQ2021PlayerSceneZ);
    const float dx = nearestX - gQ2021PlayerSceneX;
    const float dz = nearestZ - gQ2021PlayerSceneZ;
    const float fadeEnd =
        object.q2025LandscapeRock &&
        !object.q2025VisibleWhenDistant
            ? Q2025_ROCK_FADE_END_M
            : Q2021_DETAIL_FADE_END_M;
    return dx * dx + dz * dz <= fadeEnd * fadeEnd;
}

int Q1900BuildNativeLodClipCells(float* bounds, bool objectLod) {
    int32_t activeGridX = 0;
    int32_t activeGridY = 0;
    if (!Q1970GetActiveGrid(activeGridX, activeGridY)) return 0;

    int count = 0;
    for (int dy = -2; dy <= 2; ++dy) {
        for (int dx = -2; dx <= 2; ++dx) {
            const int32_t cellX = activeGridX + dx;
            const int32_t cellY = activeGridY + dy;
            if (objectLod && !Q1900CellVisualReadyQ19(cellX, cellY)) continue;

            const float minGameX =
                static_cast<float>(cellX) * Q1890_EXTERIOR_CELL_SIZE;
            const float maxGameX =
                static_cast<float>(cellX + 1) * Q1890_EXTERIOR_CELL_SIZE;
            const float minGameY =
                static_cast<float>(cellY) * Q1890_EXTERIOR_CELL_SIZE;
            const float maxGameY =
                static_cast<float>(cellY + 1) * Q1890_EXTERIOR_CELL_SIZE;
            const float minX =
                (minGameX - gExteriorOriginXQ1890) / FO3_UNITS_PER_METRE;
            const float maxX =
                (maxGameX - gExteriorOriginXQ1890) / FO3_UNITS_PER_METRE;
            const float z0 =
                SCENE_FORWARD -
                (minGameY - gExteriorOriginYQ1890) / FO3_UNITS_PER_METRE;
            const float z1 =
                SCENE_FORWARD -
                (maxGameY - gExteriorOriginYQ1890) / FO3_UNITS_PER_METRE;

            bounds[count * 4 + 0] = minX;
            bounds[count * 4 + 1] = maxX;
            bounds[count * 4 + 2] = std::min(z0, z1);
            bounds[count * 4 + 3] = std::max(z0, z1);
            ++count;
        }
    }
    return count;
}

extern uint64_t gStereoFrame;
// Q230: Q2017 classified opaque details already passed these two expensive
// world-state checks for the published frame. This flag is scoped only to
// detailed opaque submission, never native LOD, alpha or environment passes.
bool gQ230DetailedObjectPrevalidated=false;
bool Q241Hidden(const GpuObject& object);
GLuint gFo3AppearanceTexture=0;
uint32_t gFo3AppearanceScreenRef=0;
int WithPipLight(int count,float* positions,float* colours){
    if(!gPipAppearanceWorn||!gPlayerSession||!gPlayerSession->player.Snapshot().pipboy.light)return count;
    const auto& light=gPlayerSession->player.Definitions().pipLight;
    if(!light[3])return count;
    const int slot=std::min(count,int(FO3_SHADER_LIGHTS)-1);
    for(int i=0;i<3;++i){
        positions[4*slot+i]=gQ210LeftHandValid?gQ210LeftHand[i]:gQ210Head[i];
        colours[4*slot+i]=light[i];
    }
    positions[4*slot+3]=light[3]/FO3_UNITS_PER_METRE;
    colours[4*slot+3]=0;
    return slot+1;
}
#ifdef FQ_ENABLE_VULKAN
float SceneryShadingBlend(const GpuObject& o) {
    if(!fqrender::distantShading || !gExteriorStreamingActiveQ1890 || gFo3Environment.interior ||
       gWaterReflectionPassQ2090 || !fqdetail::DistantStatic(o))return 0.f;
    return fqdetail::DistantBlend({o.minX,o.maxX,o.minY,o.maxY,o.minZ,o.maxZ},
        gQ210Head,gFo3SelectedLightPosRadius,gFo3SelectedLightCount);
}
int SceneryGeometryTier(const GpuObject& object) {
    // These bounds belong to the placement, including when it shares its owner's VAO.
    const float d=fqdetail::Distance(gQ210Head,object.minX,object.maxX,object.minY,object.maxY,object.minZ,object.maxZ);
    if(!std::isfinite(object.geometryScale)||object.geometryScale<=0)return -1;
    return object.geometryTier=fqdetail::Tier(d/std::max(1.f,object.geometryScale),object.geometryTier);
}
#endif
const questrender::Bounds* gInstanceProbeBounds=nullptr;
bool ProbeStatic(const GpuObject& o) {
    return !o.alphaBlend&&!o.alphaTest&&!o.decalQ1170&&!o.scriptAnimated&&!o.q2400SwingDoor&&
        !o.q220LooseObject&&!o.physicalWeapon&&!o.q210PlayerBody&&!o.q230NpcActor&&!o.skinMode&&
        (o.baseRecordType=="STAT"||o.baseRecordType=="SCOL"||o.baseRecordType=="TREE"||o.q1990NativeLod);
}
void DrawSceneObject(const GpuObject& object, bool environmentPassQ2050 = false, fqspacewarp::Placement placement = {},
                     const std::array<float,4>* headClearance = nullptr) {
    if(object.nonvisualResident||!object.scriptVisible)return;
    if (!gQ230DetailedObjectPrevalidated &&
        Fo3WorldReferenceHidden(object.refFormId)) return;
    if (!object.q210PlayerBody &&
        !object.q230NpcActor && !object.physicalWeapon &&
        !gInstancedDrawActiveQ2016 &&
        !gQ230DetailedObjectPrevalidated &&
        !Q1970ShouldRenderFullDetail(object)) return;
    if (!object.q210PlayerBody &&
        !object.q230NpcActor && !object.physicalWeapon &&
        !object.q220LooseObject &&
        !gInstancedDrawActiveQ2016 &&
        !Q2015AabbVisible(object)) {
        if (fqopaque::collectingNative) ++fqopaque::nativeWork.frustumRejectedShapes;
        return;
    }
    if (environmentPassQ2050 && !object.environmentEnabledQ2050) return;
    if(!gInstancedDrawActiveQ2016 && Q241Hidden(object))return;
#ifdef FQ_ENABLE_VULKAN
    const questrender::Bounds ownBounds{object.minX,object.maxX,object.minY,object.maxY,object.minZ,object.maxZ};
    const bool probe=fqperf::capture.recording && fqperf::capture.serial%64==4 &&
        !environmentPassQ2050 && !gWaterReflectionPassQ2090 && ProbeStatic(object);
    fqrender::ProbeBoundsScope probeScope(probe?(gInstancedDrawActiveQ2016?gInstanceProbeBounds:&ownBounds):nullptr);
    if(object.sceneryProbeGroup && fqperf::capture.recording && !gWaterReflectionPassQ2090){
        auto& frame=fqperf::capture.current;
        if(frame.sceneryProbePhase>=0){
            if(!environmentPassQ2050){
                const int instances=gInstancedDrawActiveQ2016?std::max(1,gInstanceCountQ2017):1;
                frame.sceneryProbeInput[object.sceneryProbeGroup-1]+=uint64_t(object.vertexCount)*instances;
            }
            if(unsigned(frame.sceneryProbePhase)==object.sceneryProbeGroup)return;
        }
    }
    fqrender::DistantScope shading((environmentPassQ2050 || headClearance) ? 0.f :
        (gInstancedDrawActiveQ2016 ? fqrender::distantBlend : SceneryShadingBlend(object)));
    const int detailTier=(object.q230NpcActor||gInstancedDrawActiveQ2016)?fqrender::detailTier:SceneryGeometryTier(object);
    fqrender::DetailScope detailDraw(object.q210PlayerBody||object.physicalWeapon||object.scriptAnimated||
        object.q2400SwingDoor||object.q220LooseObject||object.alphaBlend||
        (object.alphaTest && !(object.q230NpcActor && DistantActorsEnabled()))?-1:detailTier);
#endif
    if (gFo3Environment.interior) {
        float positions[FO3_SHADER_LIGHTS*4]{}, colours[FO3_SHADER_LIGHTS*4]{};
        for (int i=0;i<object.interiorLights.count;++i) {
            const auto& l=gFo3InteriorLighting.lights[object.interiorLights.indices[i]];
            for(int c=0;c<3;++c){positions[i*4+c]=l.position[c];colours[i*4+c]=l.colour[c];}
            positions[i*4+3]=l.radius;
        }
        glUniform1i(gLocalLightCountLocationQ1010,WithPipLight(object.interiorLights.count,positions,colours));
        glUniform4fv(gLocalLightPosRadiusLocationQ1010,FO3_SHADER_LIGHTS,positions);
        glUniform4fv(gLocalLightColorFalloffLocationQ1010,FO3_SHADER_LIGHTS,colours);
    }
    fqopaque::SubmissionScope submissionScope;
    fqrender::SynthesisOverlayScope synthesisLayer(object.alphaBlend||!object.zBufferTestQ1200||!object.zBufferWriteQ1200);
    glUniform1i(gActorSkinMode,object.skinMode);
    if(object.skinMode) {
        glUniform1i(gActorPalette,6);glActiveTexture(GL_TEXTURE6);
        glBindTexture(GL_TEXTURE_2D,object.skinPalette);glActiveTexture(GL_TEXTURE0);
    }
    if (fqopaque::collectingNative) {
        glUniform1f(gFastMaterialLocation,
            fqopaque::nativeObjectMaterial && fqopaque::Options().lodMinimal ? 2.0f :
            (fqopaque::Options().fastMaterial ? 1.0f : 0.0f));
    }
    if (gInstancingEnabledLocationQ2016 >= 0) {
        glUniform1f(gInstancingEnabledLocationQ2016,
                    gInstancedDrawActiveQ2016 ? 1.0f : 0.0f);
    }
    const bool q2017UseObjectTransform =
        (object.q2017SharedGeometry ||
         object.q210PlayerBody ||
         object.q220LooseObject || object.physicalWeapon ||
         (object.q2400SwingDoor||object.scriptAnimated)) &&
        !gInstancedDrawActiveQ2016;
    if (gObjectTransformEnabledLocationQ2017 >= 0) {
        glUniform1f(gObjectTransformEnabledLocationQ2017,
                    q2017UseObjectTransform ? 1.0f : 0.0f);
    }
    if (q2017UseObjectTransform &&
        gObjectTransformLocationQ2017 >= 0) {
        const float* q220Transform =
            object.q210PlayerBody
                ? (object.pipboy ? gPipWorld.data() : gQ210PlayerRoot)
                : (object.q220LooseObject || object.physicalWeapon)
                    ? object.q220DynamicTransform
                    : (object.q2400SwingDoor||object.scriptAnimated)
                        ? object.q2400DoorTransform
                        : object.q2017RelativeMatrix;
        glUniformMatrix4fv(
            gObjectTransformLocationQ2017, 1, GL_FALSE,
            q220Transform);
    }

    // Cell bounds and player position are eye/pass constants, prepared once.
    const int q1900LodClipCount = object.q1990NativeLod &&
        object.modelPath.find("\\blocks\\") == std::string::npos ? gOpaqueLodClipCount : 0;
    if (gNativeLodClipEnabledLocationQ1810 >= 0) {
        glUniform1f(gNativeLodClipEnabledLocationQ1810,
                    q1900LodClipCount > 0 && !(fqopaque::collectingNative && fqopaque::Options().lodClipBypass) ? 1.0f : 0.0f);
    }

    if (gLodFadeModeLocationQ2021 >= 0) {
        float q2021Mode = 0.0f;
        if (gExteriorWorldspaceQ1890 == 0x0000003Cu &&
            gQ2021PlayerSceneValid) {
            if (!object.q1990NativeLod &&
                !object.q210PlayerBody &&
                !object.q230NpcActor) {
                q2021Mode = 1.0f;
            } else if (object.modelPath.find("\\blocks\\") !=
                       std::string::npos) {
                q2021Mode = 2.0f;
            }
        }
        glUniform1f(gLodFadeModeLocationQ2021, q2021Mode);
    }
    if (gTerrainLodModeLocationQ2024 >= 0) {
        glUniform1f(gTerrainLodModeLocationQ2024,
                    object.q2024TerrainLod ? 1.0f : 0.0f);
    }
    if (gLodFadeRangeLocationQ2021 >= 0) {
        const bool q2025ExtendedRockFade =
            !object.q1990NativeLod &&
            object.q2025LandscapeRock &&
            !object.q2025VisibleWhenDistant;
        glUniform2f(gLodFadeRangeLocationQ2021,
                    q2025ExtendedRockFade
                        ? Q2025_ROCK_FADE_START_M
                        : Q2021_DETAIL_FADE_START_M,
                    q2025ExtendedRockFade
                        ? Q2025_ROCK_FADE_END_M
                        : Q2021_DETAIL_FADE_END_M);
    }
    if (gNativeLodClipCellCountLocationQ1900 >= 0) {
        glUniform1i(gNativeLodClipCellCountLocationQ1900,
                    q1900LodClipCount);
    }
    const bool genePreview=object.geneScreen&&gFo3AppearanceTexture&&object.refFormId==gFo3AppearanceScreenRef;
    const float pipGain=object.pipScreen ? (Fo3PipboyFocus()? fo3pipui::State().signal : .012f) : 1.f;
    // Motion capture needs the same alpha policy as both material paths.
    const bool q2025ApplyVertexAlpha=object.useVertexAlpha && !object.q2024TerrainLod;
    bool materialSubmitted=false;
#ifdef FQ_ENABLE_VULKAN
    if(fqrender::nativeOnly && fqgl::state.program.known && fqgl::state.program.value==gProgram &&
       fqvk::hooks.worldMaterial) {
        materialSubmitted=fqvk::hooks.worldMaterial(gProgram,
            fqvk::WorldMaterial::From(object,genePreview,environmentPassQ2050,pipGain));
    }
#endif
    if(!materialSubmitted) {
        glUniform1f(gGlossinessLocation, object.glossiness);
        glUniform1f(gNoLightingLocationQ1020, (object.noLighting||genePreview) ? 1.0f : 0.0f);
        glUniform1f(gPipGain,pipGain);
        glUniform1f(gNoLightingFalloffLocationQ1160, object.noLightingFalloff ? 1.0f : 0.0f);
        glUniform4fv(gNoLightingFalloffParamsLocationQ1160, 1, object.noLightingFalloffParams);
        // Q20.25: landscape-LOD NIF vertex colours are not the detailed LAND
        // material colour path. Multiplying them into the diffuse was driving far
        // terrain towards black. Keep the authored stream for diagnostics, but do
        // not apply it to landscape LOD colour/alpha.
        const bool q2025ApplyVertexColor =
            object.useVertexColor && !object.q2024TerrainLod && !genePreview;
        glUniform1f(gUseVertexColorLocationQ1020,
                    q2025ApplyVertexColor ? 1.0f : 0.0f);
        glUniform1f(gUseVertexAlphaLocationQ1020,
                    q2025ApplyVertexAlpha ? 1.0f : 0.0f);
        glUniform1f(gSpecularEnabledLocationQ1020, object.specularEnabled ? 1.0f : 0.0f);
        glUniform3fv(gSpecularColorLocationQ1020, 1, object.specularColor);
        if (gEnvironmentPassLocationQ2050 >= 0)
            glUniform1f(gEnvironmentPassLocationQ2050, environmentPassQ2050 ? 1.0f : 0.0f);
        if (gEnvironmentScaleLocationQ2050 >= 0)
            glUniform1f(gEnvironmentScaleLocationQ2050, object.environmentMapScaleQ2050);
        if (gEnvironmentCustomMaskLocationQ2050 >= 0)
            glUniform1f(gEnvironmentCustomMaskLocationQ2050,
                        object.realEnvironmentMask ? 1.0f : 0.0f);
        glUniform3fv(gEmissiveColorLocationQ1020, 1, object.emissiveColor);
        glUniform1f(gEmissiveMultLocationQ1020, object.emissiveMult);
        glUniform1f(gGlowEnabledLocationQ1020, object.realGlow ? 1.0f : 0.0f);
        glUniform1f(gExternalEmittanceEnabledLocationQ1380,
                    object.externalEmittanceEnabledQ1380 ? 1.0f : 0.0f);
        glUniform3fv(gExternalEmittanceColorLocationQ1380, 1,
                     object.externalEmittanceColorQ1380);
        glUniform1f(gNormalStrengthLocation, object.realNormal ? 1.0f : 0.0f);
        glUniform1f(gMaterialAlphaLocation, object.materialAlpha);
        glUniform4fv(gScriptDiffuseRowULocation,1,object.scriptDiffuseRows[0]);
        glUniform4fv(gScriptDiffuseRowVLocation,1,object.scriptDiffuseRows[1]);
        glUniform1f(gAlphaTestLocation, object.alphaTest ? 1.0f : 0.0f);
        glUniform1f(gAlphaThresholdLocation, object.alphaThreshold);
    }
    const auto diffuse=genePreview?gFo3AppearanceTexture:
        object.pipScreen&&fo3pipui::State().ready?fo3pipui::State().texture:object.diffuse;
    fqgl::BindTextureUnit(GL_TEXTURE0, GL_TEXTURE_2D, diffuse);
    fqgl::BindTextureUnit(GL_TEXTURE1, GL_TEXTURE_2D, object.normal);
    fqgl::BindTextureUnit(GL_TEXTURE2, GL_TEXTURE_2D, object.glow);
    fqgl::BindTextureUnit(GL_TEXTURE4, GL_TEXTURE_CUBE_MAP,
        object.environmentEnabledQ2050 ? object.environmentCube : 0u);
    fqgl::BindTextureUnit(GL_TEXTURE5, GL_TEXTURE_2D,
        object.realEnvironmentMask ? object.environmentMask : 0u);
    glBindVertexArray(object.vao);

    if (gInstancedDrawActiveQ2016 &&
        gInstanceCountQ2017 > 0 &&
        gInstanceBufferQ2016 != 0u) {
        glBindBuffer(GL_ARRAY_BUFFER, gInstanceBufferQ2016);
        constexpr GLsizei q2016Stride =
            static_cast<GLsizei>(16u * sizeof(float));
        const uintptr_t q2017BaseBytes =
            static_cast<uintptr_t>(
                gInstanceMatrixBaseFloatQ2017 * sizeof(float));
        for (GLuint q2016Column = 0u; q2016Column < 4u; ++q2016Column) {
            const GLuint location = 6u + q2016Column;
            glEnableVertexAttribArray(location);
            glVertexAttribPointer(
                location, 4, GL_FLOAT, GL_FALSE, q2016Stride,
                reinterpret_cast<const void*>(
                    q2017BaseBytes +
                    q2016Column * 4u * sizeof(float)));
            glVertexAttribDivisor(location, 1u);
        }
    }

    // Compute the final authored state before issuing any transition. Repeated
    // two-sided/reversed shapes must not toggle through the ordinary defaults.
    const bool cull = !(object.stencilDrawModePresent && object.stencilDrawMode == 3u);
    GLenum front = object.stencilDrawModePresent && object.stencilDrawMode == 2u ? GL_CW : GL_CCW;
    if(gWaterReflectionPassQ2090) front = front == GL_CW ? GL_CCW : GL_CW;
    if(cull) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
    glCullFace(GL_BACK); glFrontFace(front);

    if (object.decalQ1170) {
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(-0.65f, -1.0f);
    } else if (object.q1990NativeLod && gNativeLodOffsetActive) {
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(gNativeLodOffsetFactor, gNativeLodOffsetUnits);
    } else if (!object.q1990NativeLod) {
        // Ordinary materials leave the decal class.
        glDisable(GL_POLYGON_OFFSET_FILL);
    }

    if(fqperf::capture.recording&&!environmentPassQ2050&&!gWaterReflectionPassQ2090&&
       !object.q230NpcActor&&!object.q210PlayerBody&&!object.physicalWeapon){
        auto& frame=fqperf::capture.current;
        const uint64_t corners=uint64_t(object.vertexCount)*(gInstancedDrawActiveQ2016?std::max(1,gInstanceCountQ2017):1);
        if(corners>frame.largestWorldInput){
            frame.largestWorldInput=corners;frame.largestWorldRef=object.refFormId;frame.largestWorldMesh=object.vao;
            std::snprintf(frame.largestWorldModel.data(),frame.largestWorldModel.size(),"%s",object.modelPath.c_str());
        }
    }
#ifdef FQ_ENABLE_VULKAN
    if(fqmotion::eye.collecting && object.q230NpcActor && object.skinMode &&
       !object.physicalWeapon && !object.alphaBlend && !object.decalQ1170 &&
       object.zBufferTestQ1200 && object.zBufferWriteQ1200 &&
       !environmentPassQ2050 && !gWaterReflectionPassQ2090 && placement.kind==fqspacewarp::PlacementKind::Scene &&
       !headClearance && object.motionShape) {
        if(!object.motionIdentity)object.motionIdentity=++fqmotion::nextIdentity;
        fqrender::actorMotionIdentity=object.motionIdentity;
    }
#endif
    if (gInstancedDrawActiveQ2016 &&
        gInstanceCountQ2017 > 0) {
        if(object.q236Indexed)glDrawElementsInstanced(GL_TRIANGLES,object.vertexCount,GL_UNSIGNED_INT,nullptr,gInstanceCountQ2017);
        else glDrawArraysInstanced(
            GL_TRIANGLES, 0, object.vertexCount,
            gInstanceCountQ2017);
        for (GLuint q2016Column = 0u; q2016Column < 4u; ++q2016Column) {
            const GLuint location = 6u + q2016Column;
            glVertexAttribDivisor(location, 0u);
            glDisableVertexAttribArray(location);
        }
    } else {
        if(object.q236Indexed)glDrawElements(GL_TRIANGLES,object.vertexCount,GL_UNSIGNED_INT,nullptr);
        else glDrawArrays(GL_TRIANGLES, 0, object.vertexCount);
    }
#ifdef FQ_ENABLE_VULKAN
    fqrender::actorMotionIdentity=0;
#endif
    if(fqmotion::eye.collecting&&!environmentPassQ2050&&!gWaterReflectionPassQ2090){
        const bool colourOnly=object.alphaBlend||!object.zBufferTestQ1200||!object.zBufferWriteQ1200;
        if(colourOnly)fqmotion::eye.Block(fqmotion::Transparency);
        const bool moving=object.q210PlayerBody||object.q230NpcActor||object.physicalWeapon||object.q220LooseObject||object.q2400SwingDoor||object.scriptAnimated;
        if(moving&&!(colourOnly&&fqmotion::separatedComposition)){
            if(gInstancedDrawActiveQ2016)fqmotion::eye.Block(fqmotion::Instancing);
            else{
                if(!object.motionIdentity)object.motionIdentity=++fqmotion::nextIdentity;
                fqspacewarp::Drawable shape;
                if(object.motionShape)shape=*object.motionShape;
                if(object.skinMode&&shape.palette.empty())fqmotion::eye.Block(fqmotion::Deformation);
                shape.geometry=object.motionIdentity;
                if(q2017UseObjectTransform){
                    const float* transform=object.q210PlayerBody?(object.pipboy?gPipWorld.data():gQ210PlayerRoot):
                        (object.q220LooseObject||object.physicalWeapon)?object.q220DynamicTransform:
                        (object.q2400SwingDoor||object.scriptAnimated)?object.q2400DoorTransform:object.q2017RelativeMatrix;
                    std::copy_n(transform,16,shape.model.begin());
                }
                fqmotion::Draw draw;draw.identity={object.motionIdentity,placement};draw.vbo=object.vbo;draw.indexBuffer=object.q236IndexBuffer;
                draw.mesh=object.vao;
#ifdef FQ_ENABLE_VULKAN
                draw.detailTier=fqrender::detailTier;
#endif
                draw.skinAttributes=object.skinAttributes;draw.paletteTexture=object.skinPalette;draw.diffuse=object.diffuse;
                draw.count=object.vertexCount;draw.vertices=object.q236Indexed?object.q236UniqueVertices:object.vertexCount;draw.skinMode=object.skinMode;draw.indexed=object.q236Indexed;
                draw.cull=cull;draw.clockwise=front==GL_CW;draw.decal=object.decalQ1170;draw.alphaTest=object.alphaTest;
                if(headClearance)draw.headClearance=*headClearance;
                draw.vertexAlpha=q2025ApplyVertexAlpha;draw.alpha=object.materialAlpha;draw.threshold=object.alphaThreshold;
                fqmotion::eye.Record(draw,shape,object.refFormId,object.modelPath.c_str());
            }
        }
    }
}

// nullptr means eligible. Identify the specific state blocking a static batch
// before reporting missing geometry, which is often a consequence of that state.
const char* Q2017InstancingRejection(const GpuObject& object) {
    if (gFo3Environment.interior) return "interior";
    if (!gExteriorStreamingActiveQ1890) return "exterior-streaming-inactive";
    if (object.nonvisualResident) return "nonvisual";
    if (object.scriptAnimated) return "script-animation";
    if (object.q2400SwingDoor || object.baseRecordType=="DOOR") return "door";
    if (object.q210PlayerBody || object.q230NpcActor) return "actor";
    if (object.physicalWeapon) return "weapon";
    if (object.q220LooseObject) return "loose-object";
    if (object.q1990NativeLod) return "native-lod";
    if (object.alphaBlend) return "alpha-blend";
    if (object.decalQ1170) return "decal";
    if (object.externalEmittanceFlagQ1380) return "external-emittance";
    if (!object.q2017SharedGeometry) {
        if (object.baseRecordType!="STAT" && object.baseRecordType!="SCOL" && object.baseRecordType!="TREE")
            return "record-type-outside-static-sharing";
        return object.q2017SharedCandidate ? "shared-mesh-unavailable" : "no-shared-candidate";
    }
    if (!object.q2016BatchKey) return "missing-batch-key";
    if (!object.vao || object.vertexCount<=0) return "missing-geometry";
    return nullptr;
}
bool Q2017EligibleForInstancing(const GpuObject& object) {
    return Q2017InstancingRejection(object)==nullptr;
}

struct Q2017InstanceBatch {
    const GpuObject* representative = nullptr;
    size_t matrixBaseFloat = 0u;
    GLsizei count = 0;
    int detailTier=2;
    questrender::Bounds probeBounds{};
    bool hasProbeBounds=false;
    float sceneryBlend=0.f;
};

// Frame-local pointers are valid only until the next scene preparation boundary.
// Capacity is retained; no hash nodes or per-group vectors are allocated per eye.
uint64_t gStereoFrame = 0;
float gStereoMvp[2][16]{};
bool gStereoMvpReady = false;
float gStereoReflectionMvp[16]{}, gStereoReflectionSkyMvp[16]{};
float gStereoReflectionEye[3]{};
std::array<float,4> gFirstPersonEyeClearance{};
struct Q2017FrameBatches {
    uint64_t visualRevision = 0;
    uint64_t frame = ~uint64_t{0};
    const GpuObject* storage = nullptr;
    size_t objectCount = 0;
    std::vector<const GpuObject*> candidates, singles, groupFallbacks;
    struct DecalRun {size_t first; Q2017InstanceBatch batch;};
    std::vector<DecalRun> decalRuns;
    std::vector<Q2017InstanceBatch> batches;
    std::vector<int> reflectiveBatchByObject;
    std::vector<float> matrices;
    GLuint buffer = 0;
    size_t visible = 0, instancedObjects = 0, largestBatch = 0;
};
Q2017FrameBatches gMainBatches, gMirrorBatches;
std::vector<const GpuObject*> gOpaqueFrameOrder;
// Stable publication-ordered draw lists. Built with the opaque order so the
// stereo eyes and planar reflection do not re-scan all resident placements.
std::vector<const GpuObject*> gAlphaFrameOrder, gEnvironmentFrameOrder;
std::vector<const GpuObject*> gOccluderFrameOrder;
uint64_t gOpaqueOrderFrame = ~uint64_t{0};
const GpuObject* gOpaqueOrderStorage = nullptr;
size_t gOpaqueOrderCount = 0;
uint64_t gOpaqueOrderVisualRevision = 0;

void Q2017PrepareOpaqueOrder() {
    if (gFo3VisualPublication.Revision() != 0 &&
        gOpaqueOrderStorage == gObjects.data() &&
        gOpaqueOrderCount == gObjects.size() &&
        gOpaqueOrderVisualRevision == gFo3VisualPublication.Revision()) return;
    gOpaqueOrderFrame = gStereoFrame; gOpaqueOrderStorage = gObjects.data();
    gOpaqueOrderCount = gObjects.size();
    gOpaqueOrderVisualRevision = gFo3VisualPublication.Revision();
    gOpaqueFrameOrder.clear(); gOpaqueFrameOrder.reserve(gObjects.size());
    gAlphaFrameOrder.clear(); gAlphaFrameOrder.reserve(gObjects.size());
    gEnvironmentFrameOrder.clear(); gEnvironmentFrameOrder.reserve(gObjects.size());
    gOccluderFrameOrder.clear();
    for (const auto& object : gObjects) {
        if(object.occluders)gOccluderFrameOrder.push_back(&object);
        if (object.alphaBlend) gAlphaFrameOrder.push_back(&object);
        else gOpaqueFrameOrder.push_back(&object);
        // Retain gObjects publication order for transparency and additive
        // passes. These authored material flags change with visual publication.
        if (object.environmentEnabledQ2050 && object.zBufferWriteQ1200)
            gEnvironmentFrameOrder.push_back(&object);
    }
    std::sort(gOpaqueFrameOrder.begin(), gOpaqueFrameOrder.end(),
        [](const GpuObject* a, const GpuObject* b) { return a->q2016BatchKey < b->q2016BatchKey; });
}

#include "rendering/fo3-occlusion-runtime.inc"

// One camera preparation per stereo frame, shared by world and actor bounds.
// Matrix comparison also handles same-frame recentering and publication changes.
bool Q223StereoBoundsVisible(const questrender::Bounds& bounds) {
    if(!gStereoMvpReady)
        return !gQ2015FrustumCullActive || questrender::Visible(gQ223Frustum,bounds,gFrustumPadding);
    static float matrices[2][16]{};
    static questrender::Frustum frusta[2];
    static uint64_t frame=~uint64_t{0};
    if(frame!=gStereoFrame || std::memcmp(matrices,gStereoMvp,sizeof(matrices))!=0) {
        std::memcpy(matrices,gStereoMvp,sizeof(matrices));
        for(unsigned eye=0;eye<2;++eye) frusta[eye]=questrender::Frustum(gStereoMvp[eye]);
        frame=gStereoFrame;
    }
    for(const auto& frustum:frusta) {
        ++gQ2015CullTested;
        const bool visible=questrender::Visible(frustum,bounds,1.0f);
        if(visible) {++gQ2015CullPassed;return true;}
        ++gQ2015CullRejected;
    }
    return false;
}
bool Q2017StereoVisible(const GpuObject& object) {
    if (!gStereoMvpReady) return Q2015AabbVisible(object);
    if(object.minX>object.maxX || object.minY>object.maxY || object.minZ>object.maxZ)return true;
    Vec3 lo{},hi{};Q2400ObjectBounds(object,lo,hi);
    return Q223StereoBoundsVisible({lo.x,hi.x,lo.y,hi.y,lo.z,hi.z}) && !Q241Hidden(object);
}

bool Q2017ReflectionUseful(const GpuObject& object) {
    if (object.minX > object.maxX || object.minY > object.maxY ||
        object.minZ > object.maxZ) return true;
    if (object.decalQ1170 || object.q230NpcActor || object.q210PlayerBody ||
        object.q220LooseObject || object.maxY < gWaterReflectionPlaneYQ2090) return false;
    const float dx = (object.minX + object.maxX)*0.5f - gFo3EyePosition[0];
    const float dy = (object.minY + object.maxY)*0.5f - gFo3EyePosition[1];
    const float dz = (object.minZ + object.maxZ)*0.5f - gFo3EyePosition[2];
    const float extent = std::max({object.maxX-object.minX,
                                   object.maxY-object.minY, object.maxZ-object.minZ});
    // Keep silhouettes/large landmarks; discard sub-pixel clutter at 512px.
    return extent*extent >= (dx*dx+dy*dy+dz*dz)*0.000016f;
}

void DrawInstanceBatch(const Q2017FrameBatches& cache,const Q2017InstanceBatch& batch,bool environment) {
    gInstanceBufferQ2016 = cache.buffer;
    gInstanceMatrixBaseFloatQ2017 = batch.matrixBaseFloat;
    gInstanceCountQ2017 = batch.count;
    gInstancedDrawActiveQ2016 = true;
#ifdef FQ_ENABLE_VULKAN
    fqrender::DetailScope detailGroup(batch.detailTier);
    fqrender::DistantScope shading(batch.sceneryBlend);
    fqvk::instanceMatrices=cache.matrices.data()+batch.matrixBaseFloat;
    fqvk::instanceMatrixCount=batch.count;
#endif
    gInstanceProbeBounds=batch.hasProbeBounds?&batch.probeBounds:nullptr;
    DrawSceneObject(*batch.representative,environment);
    gInstanceProbeBounds=nullptr;
#ifdef FQ_ENABLE_VULKAN
    fqvk::instanceMatrices=nullptr;fqvk::instanceMatrixCount=0;
#endif
    gInstancedDrawActiveQ2016 = false;
    gInstanceMatrixBaseFloatQ2017=0;
    gInstanceCountQ2017=0;
}

// Keep decals in the singles stream. A run can replace its exact input span,
// but must never cross another material or move past ordinary instanced draws.
bool BatchableDecal(const GpuObject& o) {
    return o.decalQ1170 && o.q2017SharedGeometry && o.scriptVisible &&
        !o.nonvisualResident && !o.scriptAnimated && !o.q2400SwingDoor && !o.q220LooseObject &&
        !o.q230NpcActor && !o.q210PlayerBody && !o.physicalWeapon && !o.skinMode &&
        !o.geneScreen && !o.pipScreen && !o.alphaBlend && o.zBufferTestQ1200 && o.zBufferWriteQ1200 &&
        !o.externalEmittanceFlagQ1380 && !o.externalEmittanceEnabledQ1380 && !o.q1990NativeLod &&
        (o.baseRecordType=="STAT" || o.baseRecordType=="SCOL") && o.vao && o.vertexCount>0;
}
bool SameDecalMaterial(const GpuObject& a,const GpuObject& b) {
    // A shared VAO identifies the authored shape. Compare the live uniforms
    // as well because references can carry different fade flags or UV edits.
    auto state=[](const GpuObject& o) {
        return std::tie(o.vao,o.vbo,o.q236IndexBuffer,o.q236Indexed,o.vertexCount,
            o.diffuse,o.normal,o.glow,o.environmentCube,o.environmentMask,
            o.realNormal,o.realGlow,o.realEnvironmentMask,o.environmentEnabledQ2050,
            o.environmentMapScaleQ2050,o.alphaTest,o.alphaThreshold,o.materialAlpha,
            o.glossiness,o.emissiveMult,o.specularEnabled,o.noLighting,o.noLightingFalloff,
            o.useVertexColor,o.useVertexAlpha,o.stencilDrawModePresent,o.stencilDrawMode,
            o.q2024TerrainLod,o.q2025LandscapeRock,o.q2025VisibleWhenDistant,o.sceneryProbeGroup);
    };
    return a.q2016BatchKey==b.q2016BatchKey && state(a)==state(b) &&
        !std::memcmp(a.scriptDiffuseRows,b.scriptDiffuseRows,sizeof(a.scriptDiffuseRows)) &&
        !std::memcmp(a.specularColor,b.specularColor,sizeof(a.specularColor)) &&
        !std::memcmp(a.emissiveColor,b.emissiveColor,sizeof(a.emissiveColor)) &&
        !std::memcmp(a.noLightingFalloffParams,b.noLightingFalloffParams,sizeof(a.noLightingFalloffParams));
}
void PrepareDecalRuns(Q2017FrameBatches& cache) {
    cache.decalRuns.clear();
    if (gWaterReflectionPassQ2090 || !gExteriorStreamingActiveQ1890 ||
        gFo3Environment.interior || !StaticDecalBatchesEnabled()) return;
    for (size_t first=0;first<cache.singles.size();) {
        const auto& representative=*cache.singles[first];
        size_t end=first+1;
        if (BatchableDecal(representative)) {
            while (end<cache.singles.size() && BatchableDecal(*cache.singles[end]) &&
                   SameDecalMaterial(representative,*cache.singles[end])) ++end;
        }
        if (end-first>1) {
            const auto matrixBase=cache.matrices.size();
            for (size_t i=first;i<end;++i) {
                const float* m=cache.singles[i]->q2017RelativeMatrix;
                cache.matrices.insert(cache.matrices.end(),m,m+16);
            }
            cache.decalRuns.push_back({first,{&representative,matrixBase,GLsizei(end-first),-1}});
        }
        first=end;
    }
}

void Q2017RenderOpaqueDetailedInstanced() {
    const auto prepareStarted = fqopaque::Clock::now();
    auto& cache = gWaterReflectionPassQ2090 ? gMirrorBatches : gMainBatches;
    // Mirrors have their own visibility set and buffer; they cannot overwrite
    // the main stereo instance upload between the two eyes.
    const bool rebuild = gFo3VisualPublication.Revision() == 0 ||
        gWaterReflectionPassQ2090 || cache.frame != gStereoFrame ||
        cache.storage != gObjects.data() || cache.objectCount != gObjects.size() ||
        cache.visualRevision != gFo3VisualPublication.Revision();
    if (rebuild) {
        Q2017PrepareOpaqueOrder();
        cache.frame = gStereoFrame;
        cache.visualRevision = gFo3VisualPublication.Revision();
        cache.storage = gObjects.data(); cache.objectCount = gObjects.size();
        cache.candidates.clear(); cache.singles.clear(); cache.groupFallbacks.clear();
        cache.batches.clear(); cache.matrices.clear();
        if(!gWaterReflectionPassQ2090)cache.reflectiveBatchByObject.assign(gObjects.size(),-1);
        cache.candidates.reserve(gObjects.size()); cache.singles.reserve(gObjects.size());
        cache.groupFallbacks.reserve(gObjects.size()); cache.batches.reserve(gObjects.size());
        cache.matrices.reserve(gObjects.size()*16u);
        cache.visible = cache.instancedObjects = cache.largestBatch = 0;
        for (const auto* pointer : gOpaqueFrameOrder) {
            const auto& object = *pointer;
            if (object.alphaBlend ||
                (Fo3WorldReferenceHidden(object.refFormId)) ||
                !Q1970ShouldRenderFullDetail(object)) continue;
            if (gWaterReflectionPassQ2090) {
                if (!Q2017ReflectionUseful(object) || !Q2015AabbVisible(object)) continue;
            } else if (!Q2017StereoVisible(object)) continue;
            ++cache.visible;
            if (Q2017EligibleForInstancing(object)) cache.candidates.push_back(&object);
            else cache.singles.push_back(&object);
        }
        for (size_t first = 0; first < cache.candidates.size();) {
            const auto* representative = cache.candidates[first];
            size_t end = first+1;
            while (end < cache.candidates.size() &&
                   cache.candidates[end]->q2016BatchKey == representative->q2016BatchKey) ++end;
            const size_t matrixStart = cache.matrices.size();
            size_t validCount = 0;
            bool probe=fqperf::capture.recording && fqperf::capture.serial%64==4 && !gWaterReflectionPassQ2090;
            questrender::Bounds bounds{};
            int detailTier=2;
            float sceneryBlend=fqrender::distantShading?1.f:0.f;
            bool reflectiveBatch=!gWaterReflectionPassQ2090 && representative->environmentEnabledQ2050 &&
                representative->zBufferWriteQ1200 && !representative->alphaTest;
            const GpuObject* onlyValid = nullptr;
            for (size_t i = first; i < end; ++i) {
                const auto* target = cache.candidates[i];
                if (target->q2017SharedMeshKey != representative->q2017SharedMeshKey ||
                    target->vao != representative->vao || target->vbo != representative->vbo ||
                    target->vertexCount != representative->vertexCount ||
                    target->diffuse != representative->diffuse || target->normal != representative->normal ||
                    target->glow != representative->glow ||
                    target->environmentCube != representative->environmentCube ||
                    target->environmentMask != representative->environmentMask) {
                    cache.groupFallbacks.push_back(target); continue;
                }
                cache.matrices.insert(cache.matrices.end(), target->q2017RelativeMatrix,
                                      target->q2017RelativeMatrix+16);
#ifdef FQ_ENABLE_VULKAN
                detailTier=std::min(detailTier,SceneryGeometryTier(*target));
                // One shared shader per draw. Any nearby or ineligible member protects the batch.
                if(sceneryBlend>0.f)sceneryBlend=std::min(sceneryBlend,SceneryShadingBlend(*target));
#endif
                reflectiveBatch=reflectiveBatch && target->environmentEnabledQ2050 && target->scriptVisible &&
                    !target->geneScreen && !target->pipScreen && target->realEnvironmentMask==representative->realEnvironmentMask &&
                    target->environmentMapScaleQ2050==representative->environmentMapScaleQ2050 &&
                    target->q2025VisibleWhenDistant==representative->q2025VisibleWhenDistant &&
                    !std::memcmp(target->scriptDiffuseRows,representative->scriptDiffuseRows,sizeof(target->scriptDiffuseRows));
                if(probe){
                    probe=ProbeStatic(*target);
                    const questrender::Bounds b{target->minX,target->maxX,target->minY,target->maxY,target->minZ,target->maxZ};
                    probe=probe && std::isfinite(b.minX)&&std::isfinite(b.maxX)&&std::isfinite(b.minY)&&std::isfinite(b.maxY)&&
                        std::isfinite(b.minZ)&&std::isfinite(b.maxZ)&&b.minX<=b.maxX&&b.minY<=b.maxY&&b.minZ<=b.maxZ;
                    if(!validCount)bounds=b;
                    else bounds={std::min(bounds.minX,b.minX),std::max(bounds.maxX,b.maxX),
                        std::min(bounds.minY,b.minY),std::max(bounds.maxY,b.maxY),
                        std::min(bounds.minZ,b.minZ),std::max(bounds.maxZ,b.maxZ)};
                }
                onlyValid = target; ++validCount;
            }
            if (validCount < 2) {
                cache.matrices.resize(matrixStart);
                if (onlyValid) cache.groupFallbacks.push_back(onlyValid);
            } else {
                if(reflectiveBatch && validCount==end-first){
                    for(size_t i=first;i<end;++i)
                        cache.reflectiveBatchByObject[cache.candidates[i]-gObjects.data()]=int(cache.batches.size());
                }
                cache.batches.push_back({representative, matrixStart, static_cast<GLsizei>(validCount),detailTier,bounds,probe,sceneryBlend});
                cache.instancedObjects += validCount;
                cache.largestBatch = std::max(cache.largestBatch, validCount);
            }
            first = end;
        }
        PrepareDecalRuns(cache);
        if (!gWaterReflectionPassQ2090) fqopaque::preparationUs += fqopaque::Micros(prepareStarted);
        if (!cache.matrices.empty()) {
            fqopaque::SubmissionScope uploadScope;
            if (!cache.buffer) glGenBuffers(1, &cache.buffer);
            glBindBuffer(GL_ARRAY_BUFFER, cache.buffer);
            glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(cache.matrices.size()*sizeof(float)),
                         cache.matrices.data(), GL_STREAM_DRAW);
            glBindBuffer(GL_ARRAY_BUFFER, 0);
        }
    }
    if (!rebuild && !gWaterReflectionPassQ2090) fqopaque::preparationUs += fqopaque::Micros(prepareStarted);
    // DrawSceneObject binds this buffer for matrix attributes.
    gInstanceBufferQ2016 = cache.buffer;
    const auto& singles = cache.singles;
    const auto& groupFallbacks = cache.groupFallbacks;
    const auto& batches = cache.batches;
    const auto visible = cache.visible;
    const auto instancedObjects = cache.instancedObjects;
    const auto largestBatch = cache.largestBatch;

    size_t fallbackDraws = 0u;
    const bool previousPrevalidation=gQ230DetailedObjectPrevalidated;
    gQ230DetailedObjectPrevalidated=true;
    auto* profile = gWaterReflectionPassQ2090 ? nullptr : fqperf::capture.SampleFallback();
    size_t nextDecalRun=0, decalInstances=0, decalDraws=0;
    if (fqperf::capture.recording && !gWaterReflectionPassQ2090)
        fqperf::capture.current.decalBatchEnabled=StaticDecalBatchesEnabled();
    for (size_t i=0;i<singles.size();++i) {
        if (nextDecalRun<cache.decalRuns.size() && cache.decalRuns[nextDecalRun].first==i) {
            const auto& batch=cache.decalRuns[nextDecalRun++].batch;
            // The preparation is stereo-wide; retain the single-draw culling
            // result in this pass, falling back if any member fails.
            if (std::all_of(singles.begin()+i,singles.begin()+i+batch.count,[](const auto* o){
                    return o->scriptVisible && Q2015AabbVisible(*o) && !Q241Hidden(*o);
                })) {
                glEnable(GL_DEPTH_TEST);
                glDepthMask(GL_TRUE);
                const auto before=fqgl::counters.draws;
                DrawInstanceBatch(cache,batch,false);
                if (fqgl::counters.draws>before) {
                    ++decalDraws;
                    decalInstances+=batch.count;
                }
                i+=batch.count-1;
                continue;
            }
        }
        const auto* object=singles[i];
        if (!object) continue;
        if (object->zBufferTestQ1200) glEnable(GL_DEPTH_TEST);
        else glDisable(GL_DEPTH_TEST);
        glDepthMask(object->zBufferWriteQ1200 ? GL_TRUE : GL_FALSE);
        const auto before=fqgl::counters.draws;
        DrawSceneObject(*object);
        const auto emitted = fqgl::counters.draws-before;
        fallbackDraws += emitted;
        if (fqperf::capture.recording && !gWaterReflectionPassQ2090 && emitted) {
            fqperf::capture.current.fallbackIneligibleDraws += emitted;
            if (profile) {
                const char* reason=Q2017InstancingRejection(*object);
                profile->Add(reason ? reason : "eligibility-changed",object->baseRecordType,object->modelPath,emitted);
            }
            fqperf::capture.current.fallbackMergedExtraShapes += object->mergedExtraShapes;
        }
    }
    for (const GpuObject* object : groupFallbacks) {
        if (!object) continue;
        if (object->zBufferTestQ1200) glEnable(GL_DEPTH_TEST);
        else glDisable(GL_DEPTH_TEST);
        glDepthMask(object->zBufferWriteQ1200 ? GL_TRUE : GL_FALSE);
        const auto before=fqgl::counters.draws;
        DrawSceneObject(*object);
        const auto emitted = fqgl::counters.draws-before;
        fallbackDraws += emitted;
        if (fqperf::capture.recording && !gWaterReflectionPassQ2090 && emitted) {
            ++fqperf::capture.current.fallbackUnmatchedDraws;
            fqperf::capture.current.fallbackMergedExtraShapes += object->mergedExtraShapes;
        }
    }

    if (fqperf::capture.recording && !gWaterReflectionPassQ2090) {
        fqperf::capture.current.decalBatchDraws+=decalDraws;
        fqperf::capture.current.decalDrawsSaved+=decalInstances-decalDraws;
    }
    size_t actualInstancedDraws=decalDraws;
    for (const Q2017InstanceBatch& batch : batches) {
        if (!batch.representative || batch.count <= 0) continue;
        if (batch.representative->zBufferTestQ1200)
            glEnable(GL_DEPTH_TEST);
        else
            glDisable(GL_DEPTH_TEST);
        glDepthMask(
            batch.representative->zBufferWriteQ1200
                ? GL_TRUE : GL_FALSE);

        const auto before=fqgl::counters.draws;
        DrawInstanceBatch(cache,batch,false);
        actualInstancedDraws += fqgl::counters.draws-before;
    }

    if (fqopaque::measuring && !gWaterReflectionPassQ2090) {
        fqopaque::detailedWork = {visible, instancedObjects+decalInstances, actualInstancedDraws, fallbackDraws};
    }
    static uint64_t q2017EyePasses = 0u;
    ++q2017EyePasses;
    if ((q2017EyePasses % 240u) == 1u) {
        const size_t instancedDraws = batches.size();
        const size_t saved =
            instancedObjects > instancedDraws
                ? instancedObjects - instancedDraws : 0u;
        Q6H_LOGI("Q20.17 SHARED INSTANCING: visibleOpaque=%zu sharedMeshes=%zu cacheHits=%llu cacheMisses=%llu avoidedVboMB=%.2f instancedObjects=%zu instancedDraws=%zu fallbackDraws=%zu drawsSaved=%zu largestBatch=%zu matrixUploadOnRebuild=%d liveShapes=%zu orientationBasis=C*R*[X,Y,Z]",
                 visible, gQ2017SharedGeometry.size(),
                 static_cast<unsigned long long>(gQ2017SharedHits),
                 static_cast<unsigned long long>(gQ2017SharedMisses),
                 static_cast<double>(gQ2017SharedAvoidedBytes) /
                     (1024.0 * 1024.0),
                 instancedObjects, instancedDraws, fallbackDraws,
                 saved, largestBatch, rebuild ? 1 : 0, gObjects.size());
    }

    gQ230DetailedObjectPrevalidated=previousPrevalidation;
    gInstancedDrawActiveQ2016 = false;
    gInstanceMatrixBaseFloatQ2017 = 0u;
    gInstanceCountQ2017 = 0;
}

bool Q1030InitializeRenderProgramOnly() {
    if (gProgram) return true;
    gProgram = CreateQ6HProgram();
#ifdef FQ_ENABLE_VULKAN
    fqvk::Program(gProgram,false);
#endif
    if (!gProgram) {
        Q6H_LOGE("Q10.3 DIRECT BOOT FAILED: stage=renderer reason=shader-program");
        return false;
    }

    gFastMaterialLocation = glGetUniformLocation(gProgram, "uFastMaterial");
    gActorSkinMode=glGetUniformLocation(gProgram,"uActorSkinMode");
    gActorPalette=glGetUniformLocation(gProgram,"uActorPalette");
    gMvpLocation = glGetUniformLocation(gProgram, "uMvp");
    gInstancingEnabledLocationQ2016 =
        glGetUniformLocation(gProgram, "uInstancingEnabledQ2016");
    gObjectTransformEnabledLocationQ2017 =
        glGetUniformLocation(gProgram, "uObjectTransformEnabledQ2017");
    gObjectTransformLocationQ2017 =
        glGetUniformLocation(gProgram, "uObjectTransformQ2017");
    gDiffuseLocation = glGetUniformLocation(gProgram, "uDiffuse");
    gNormalLocation = glGetUniformLocation(gProgram, "uNormalGloss");
    gGlossinessLocation = glGetUniformLocation(gProgram, "uGlossiness");
    gNormalStrengthLocation = glGetUniformLocation(gProgram, "uNormalStrength");
    gMaterialAlphaLocation = glGetUniformLocation(gProgram, "uMaterialAlpha");
    gScriptDiffuseRowULocation=glGetUniformLocation(gProgram,"uScriptDiffuseRowU");
    gScriptDiffuseRowVLocation=glGetUniformLocation(gProgram,"uScriptDiffuseRowV");
    gAlphaTestLocation = glGetUniformLocation(gProgram, "uAlphaTest");
    gWeaponHeadClearanceLocation = glGetUniformLocation(gProgram, "uWeaponHeadClearance");
    gAlphaThresholdLocation = glGetUniformLocation(gProgram, "uAlphaThreshold");

    gAmbientColorLocationQ1000 = glGetUniformLocation(gProgram, "uAmbientColor");
    gSunlightColorLocationQ1000 = glGetUniformLocation(gProgram, "uSunlightColor");
    gSunDirectionLocationQ1000 = glGetUniformLocation(gProgram, "uSunDirection");

    gEyePositionLocationQ1010 = glGetUniformLocation(gProgram, "uEyePosition");
    gFogColorLocationQ1010 = glGetUniformLocation(gProgram, "uFogColor");
    gFogNearLocationQ1010 = glGetUniformLocation(gProgram, "uFogNear");
    gFogFarLocationQ1010 = glGetUniformLocation(gProgram, "uFogFar");
    gFogPowerLocationQ1410 = glGetUniformLocation(gProgram, "uFogPower");
    gFogNearVertexLocationQ1532 = glGetUniformLocation(gProgram, "uFogNearVertexQ1532");
    gFogFarVertexLocationQ1532 = glGetUniformLocation(gProgram, "uFogFarVertexQ1532");
    gFogPowerVertexLocationQ1532 = glGetUniformLocation(gProgram, "uFogPowerVertexQ1532");
    gSunDirectionVertexLocationQ1540 = glGetUniformLocation(gProgram, "uSunDirectionVertexQ1540");
    gEyePositionVertexLocationQ1630 = glGetUniformLocation(gProgram, "uEyePositionVertexQ1630");
    gInteriorModeLocation = glGetUniformLocation(gProgram, "uInteriorMode");
    gLocalLightCountLocationQ1010 = glGetUniformLocation(gProgram, "uLocalLightCount");
    gLocalLightPosRadiusLocationQ1010 = glGetUniformLocation(gProgram, "uLocalLightPosRadius[0]");
    gLocalLightColorFalloffLocationQ1010 = glGetUniformLocation(gProgram, "uLocalLightColorFalloff[0]");

    gGlowLocationQ1020 = glGetUniformLocation(gProgram, "uGlow");
    gNoLightingLocationQ1020 = glGetUniformLocation(gProgram, "uNoLighting");
    gPipGain=glGetUniformLocation(gProgram,"uPipScreenGain");
    gNoLightingFalloffLocationQ1160 = glGetUniformLocation(gProgram, "uNoLightingFalloff");
    gNoLightingFalloffParamsLocationQ1160 = glGetUniformLocation(gProgram, "uNoLightingFalloffParams");
    gUseVertexColorLocationQ1020 = glGetUniformLocation(gProgram, "uUseVertexColor");
    gUseVertexAlphaLocationQ1020 = glGetUniformLocation(gProgram, "uUseVertexAlpha");
    gSpecularEnabledLocationQ1020 = glGetUniformLocation(gProgram, "uSpecularEnabled");
    gSpecularColorLocationQ1020 = glGetUniformLocation(gProgram, "uSpecularColor");
    gEnvironmentCubeLocationQ2050 = glGetUniformLocation(gProgram, "uEnvironmentCubeQ2050");
    gEnvironmentMaskLocationQ2050 = glGetUniformLocation(gProgram, "uEnvironmentMaskQ2050");
    gEnvironmentPassLocationQ2050 = glGetUniformLocation(gProgram, "uEnvironmentPassQ2050");
    gEnvironmentScaleLocationQ2050 = glGetUniformLocation(gProgram, "uEnvironmentScaleQ2050");
    gEnvironmentCustomMaskLocationQ2050 = glGetUniformLocation(gProgram, "uEnvironmentCustomMaskQ2050");
    gEmissiveColorLocationQ1020 = glGetUniformLocation(gProgram, "uEmissiveColor");
    gEmissiveMultLocationQ1020 = glGetUniformLocation(gProgram, "uEmissiveMult");
    gGlowEnabledLocationQ1020 = glGetUniformLocation(gProgram, "uGlowEnabled");
    gExternalEmittanceEnabledLocationQ1380 =
        glGetUniformLocation(gProgram, "uExternalEmittanceEnabledQ1380");
    gExternalEmittanceColorLocationQ1380 =
        glGetUniformLocation(gProgram, "uExternalEmittanceColorQ1380");
    gNativeLodClipEnabledLocationQ1810 =
        glGetUniformLocation(gProgram, "uNativeLodClipEnabledQ1810");
    gLodFadeModeLocationQ2021 =
        glGetUniformLocation(gProgram, "uLodFadeModeQ2021");
    gTerrainLodModeLocationQ2024 =
        glGetUniformLocation(gProgram, "uTerrainLodModeQ2024");
    gLodFadePlayerLocationQ2021 =
        glGetUniformLocation(gProgram, "uLodFadePlayerQ2021");
    gLodFadeRangeLocationQ2021 =
        glGetUniformLocation(gProgram, "uLodFadeRangeQ2021");
    gNativeLodClipCellCountLocationQ1900 =
        glGetUniformLocation(gProgram, "uNativeLodClipCellCountQ1900");
    gNativeLodClipCellsLocationQ1900 =
        glGetUniformLocation(gProgram, "uNativeLodClipCellsQ1900[0]");
    gWaterReflectionClipEnabledLocationQ2090 =
        glGetUniformLocation(gProgram, "uWaterReflectionClipEnabledQ2090");
    gWaterReflectionPlaneYLocationQ2090 =
        glGetUniformLocation(gProgram, "uWaterReflectionPlaneYQ2090");
    gLightMvpLocationQ1050 = glGetUniformLocation(gProgram, "uLightMvp");
    gShadowMapLocationQ1050 = glGetUniformLocation(gProgram, "uShadowMap");
    gShadowTexelLocationQ1050 = glGetUniformLocation(gProgram, "uShadowTexelSize");
    gShadowsEnabledLocationQ1050 = glGetUniformLocation(gProgram, "uShadowsEnabled");

    // Only the transform and diffuse sampler are mandatory to build/draw the
    // scene. GLES may legally optimise optional material uniforms to -1.
    const bool coreReady = gMvpLocation >= 0 && gDiffuseLocation >= 0;
    Q6H_LOGI("Q10.3 RENDERER READY: program=%u core=%d mvp=%d diffuse=%d normal=%d ambient=%d sun=%d source=no-house-bootstrap",
             gProgram, coreReady ? 1 : 0, gMvpLocation, gDiffuseLocation,
             gNormalLocation, gAmbientColorLocationQ1000, gSunDirectionLocationQ1000);
    return coreReady;
}

bool Q1030BootMegatonOnRender() {
    if (gSceneReady) return true;
    if (gFo3Title.open) return false;
    if (gSceneLoad.bootAttempted) return false;
    gSceneLoad.bootAttempted = true;
    BeginFo3Loading(0u, 0u);
    if (!BeginFo3SceneLoad({}, true)) return false;
    return false; // The next frame compiles shaders after presentation starts.
}

struct Q1990NativeLodBlock {
    int32_t blockX = 0;
    int32_t blockY = 0;
    uint64_t lastUse = 0u;
    std::vector<GpuObject> terrain;
    std::vector<GpuObject> objects;
};

std::vector<Q1990NativeLodBlock> gQ1990NativeLodBlocks;

// Q20.23: Bethesda ships a real terrain pyramid (Level8/16/32) plus a
// sparse Level4.High VWD object set. Keep those caches separate from the
// proven Level4 near-LOD cache so the detailed/Level4 handoff stays intact.
enum class Q2023LodAssetKind : uint8_t {
    CoarseTerrain = 0,
    HighObjects = 1,
};

struct Q2023LodAsset {
    Q2023LodAssetKind kind = Q2023LodAssetKind::CoarseTerrain;
    std::string path;
    int levelCells = 0;
    int32_t blockX = 0;
    int32_t blockY = 0;
    bool loaded = false;
    bool pending = false;
};

struct Q2023CoarseTerrainTile {
    int levelCells = 0;
    int32_t blockX = 0;
    int32_t blockY = 0;
    std::vector<GpuObject> terrain;
};

struct Q2023HighObjectBlock {
    int32_t blockX = 0;
    int32_t blockY = 0;
    std::vector<GpuObject> objects;
};

std::vector<Q2023LodAsset> gQ2023LodAssets;
std::vector<Q2023CoarseTerrainTile> gQ2023CoarseTerrainTiles;
std::vector<Q2023HighObjectBlock> gQ2023HighObjectBlocks;
bool gQ2023LodAssetsDiscovered = false;
bool gQ2023LodDiscoveryLogged = false;

// Both the ready count and target must describe the same v244 window.
bool Q244HighObjectDesired(int32_t x, int32_t y, int32_t px, int32_t py);

void Q2024GetAuthoredWarmupState(size_t& level32Ready,
                                 size_t& level32Target,
                                 size_t& highReady,
                                 size_t& highTarget) {
    level32Ready = 0u;
    level32Target = 0u;
    highReady = 0u;
    highTarget = 0u;
    // Legacy output names retained for the loading gate. The required coarse
    // fallback is now Level16, not the intentionally omitted Level32 tier.
    const int32_t px=gQ1920LatestGridValid ? gQ1920LatestGridX : gExteriorWindowGridXQ1890;
    const int32_t py=gQ1920LatestGridValid ? gQ1920LatestGridY : gExteriorWindowGridYQ1890;
    for (const Q2023CoarseTerrainTile& tile : gQ2023CoarseTerrainTiles) {
        if (tile.levelCells == 16 &&
            fqquality::CoarseDesired(16,tile.blockX,tile.blockY,px,py)) ++level32Ready;
    }
    for (const Q2023HighObjectBlock& high : gQ2023HighObjectBlocks) {
        if (Q244HighObjectDesired(high.blockX,high.blockY,px,py)) ++highReady;
    }
    for (const Q2023LodAsset& asset : gQ2023LodAssets) {
        if (asset.kind == Q2023LodAssetKind::HighObjects) {
            if (Q244HighObjectDesired(asset.blockX,asset.blockY,px,py))
                ++highTarget;
        } else if (asset.kind == Q2023LodAssetKind::CoarseTerrain &&
                   asset.levelCells == 16 &&
                   fqquality::CoarseDesired(16,asset.blockX,asset.blockY,px,py)) {
            ++level32Target;
        }
    }
}

uint64_t gQ1990NativeLodSerial = 0u;
bool gQ1990NativeLodOriginValid = false;
float gQ1990NativeLodCenterX = 0.0f;
float gQ1990NativeLodCenterY = 0.0f;
float gQ1990NativeLodFloorZ = 0.0f;
int32_t gQ1990NativeLodCentreBlockX = 0;
int32_t gQ1990NativeLodCentreBlockY = 0;
bool gQ1990NativeLodDrawLogged = false;
// Q20.1: requested Level4 centre follows the player, while the visible centre
// advances only when an equally coherent shell is available. This avoids the
// horizon reshuffling at every four-CELL Level4 boundary.
bool gQ2010VisibleLodValid = false;
int32_t gQ2010VisibleLodCentreBlockX = 0;
int32_t gQ2010VisibleLodCentreBlockY = 0;
int gQ2010VisibleLodRing = -1;

int32_t Q1990FloorToLevel4Block(int32_t cell) {
    int32_t quotient = cell / 4;
    if (cell < 0 && (cell % 4) != 0) --quotient;
    return quotient * 4;
}

void Q1990DeleteLodGpu(GpuObject& object) {
    if (Q2017ReleaseSharedGeometry(object)) return;
    if (object.vbo) glDeleteBuffers(1, &object.vbo);
    if (object.q236IndexBuffer) glDeleteBuffers(1,&object.q236IndexBuffer);
    if (object.vao) glDeleteVertexArrays(1, &object.vao);
    object.vbo = 0u;
    object.vao = 0u;
}

void Q1990ClearNativeLodGeometry() {
    for (Q1990NativeLodBlock& block : gQ1990NativeLodBlocks) {
        for (GpuObject& object : block.terrain) Q1990DeleteLodGpu(object);
        for (GpuObject& object : block.objects) Q1990DeleteLodGpu(object);
    }
    for (Q2023CoarseTerrainTile& tile : gQ2023CoarseTerrainTiles) {
        for (GpuObject& object : tile.terrain) Q1990DeleteLodGpu(object);
    }
    for (Q2023HighObjectBlock& block : gQ2023HighObjectBlocks) {
        for (GpuObject& object : block.objects) Q1990DeleteLodGpu(object);
    }
    gQ1990NativeLodBlocks.clear();
    gQ2023CoarseTerrainTiles.clear();
    gQ2023HighObjectBlocks.clear();
    for (Q2023LodAsset& asset : gQ2023LodAssets) {
        asset.loaded = false;
        asset.pending = false;
    }
    gQ1990NativeLodDrawLogged = false;
    gQ2010VisibleLodValid = false;
    gQ2010VisibleLodCentreBlockX = 0;
    gQ2010VisibleLodCentreBlockY = 0;
    gQ2010VisibleLodRing = -1;
}

bool Q1990UploadNativeLodNif(const std::string& path,
                             float centerX, float centerY, float floorZ,
                             std::vector<GpuObject>& output,
                             size_t& outTriangles) {
    std::vector<Fo3StaticNifMesh> meshes;
    if (!LoadFo3StaticNifMeshes(path, meshes) || meshes.empty()) return false;
    bool any = false;
    for (Fo3StaticNifMesh& mesh : meshes) {
        const size_t vertexCount = mesh.positions.size() / 3u;
        if (vertexCount == 0u || mesh.indices.empty() ||
            mesh.normals.size() / 3u != vertexCount ||
            mesh.tangents.size() / 3u != vertexCount ||
            mesh.bitangents.size() / 3u != vertexCount ||
            mesh.texcoords.size() / 2u != vertexCount) {
            continue;
        }
        CpuObject cpu;
        cpu.q237ImmutableNativeLod = true;
        cpu.placement.refFormId = 0u;
        cpu.placement.baseFormId = 0u;
        cpu.placement.scale = 1.0f;
        cpu.placement.modelPath = path;
        cpu.mesh = std::move(mesh);
        cpu.positionsGame.reserve(vertexCount);
        cpu.normalsGame.reserve(vertexCount);
        cpu.tangentsGame.reserve(vertexCount);
        cpu.bitangentsGame.reserve(vertexCount);
        for (size_t i = 0u; i < vertexCount; ++i) {
            cpu.positionsGame.push_back(Vec3{
                cpu.mesh.positions[i * 3u], cpu.mesh.positions[i * 3u + 1u], cpu.mesh.positions[i * 3u + 2u]});
            cpu.normalsGame.push_back(Vec3{
                cpu.mesh.normals[i * 3u], cpu.mesh.normals[i * 3u + 1u], cpu.mesh.normals[i * 3u + 2u]});
            cpu.tangentsGame.push_back(Vec3{
                cpu.mesh.tangents[i * 3u], cpu.mesh.tangents[i * 3u + 1u], cpu.mesh.tangents[i * 3u + 2u]});
            cpu.bitangentsGame.push_back(Vec3{
                cpu.mesh.bitangents[i * 3u], cpu.mesh.bitangents[i * 3u + 1u], cpu.mesh.bitangents[i * 3u + 2u]});
        }
        GpuObject gpu;
        if (!UploadCpuObject(cpu, centerX, centerY, floorZ, gpu)) {
            Q1990DeleteLodGpu(gpu);
            continue;
        }
        gpu.q1990NativeLod = true;
        outTriangles += static_cast<size_t>(gpu.vertexCount / 3);
        output.push_back(std::move(gpu));
        any = true;
    }
    return any;
}

Q1990NativeLodBlock* Q1990FindLodBlock(int32_t blockX, int32_t blockY) {
    for (Q1990NativeLodBlock& block : gQ1990NativeLodBlocks)
        if (block.blockX == blockX && block.blockY == blockY) return &block;
    return nullptr;
}

constexpr int Q1840_LEVEL4_BLOCK_CELLS = 4;

bool Q2023ParseAxis(const std::string& path, const char* marker, int32_t& out) {
    const size_t markerPos = path.find(marker);
    if (markerPos == std::string::npos) return false;
    size_t p = markerPos + std::strlen(marker);
    bool negative = false;
    if (p < path.size() && path[p] == '-') {
        negative = true;
        ++p;
    }
    if (p >= path.size() || !std::isdigit(static_cast<unsigned char>(path[p])))
        return false;
    int32_t value = 0;
    while (p < path.size() &&
           std::isdigit(static_cast<unsigned char>(path[p]))) {
        value = value * 10 + static_cast<int32_t>(path[p] - '0');
        ++p;
    }
    out = negative ? -value : value;
    return true;
}

int Q2023ParseTerrainLevel(const std::string& path) {
    if (path.find(".level32.") != std::string::npos) return 32;
    if (path.find(".level16.") != std::string::npos) return 16;
    if (path.find(".level8.") != std::string::npos) return 8;
    if (path.find(".level4.") != std::string::npos) return 4;
    return 0;
}

bool Q2023EndsWith(const std::string& value, const char* suffix) {
    const size_t n = std::strlen(suffix);
    return value.size() >= n &&
           value.compare(value.size() - n, n, suffix) == 0;
}

bool Q2023DiscoverLodAssetsQ19() {
    if (gQ2023LodAssetsDiscovered) return true;

    std::vector<FalloutMeshIndexEntry> entries;
    if (!ListFalloutMeshFilesByPrefix(
            "Landscape\\LOD\\Wasteland\\", entries)) {
        return false;
    }

    size_t terrain8 = 0u, terrain16 = 0u, terrain32 = 0u;
    size_t high = 0u, postApocalypseSkipped = 0u, treeDtlDeferred = 0u;
    gQ2023LodAssets.clear();
    gQ2023LodAssets.reserve(384u);

    for (const FalloutMeshIndexEntry& entry : entries) {
        const std::string& path = entry.path;
        if (path.find("\\trees\\") != std::string::npos &&
            Q2023EndsWith(path, ".dtl")) {
            ++treeDtlDeferred;
            continue;
        }
        if (!Q2023EndsWith(path, ".nif")) continue;

        if (path.find(".postapocalypse.nif") != std::string::npos) {
            ++postApocalypseSkipped;
            continue;
        }

        int32_t x = 0, y = 0;
        if (!Q2023ParseAxis(path, ".x", x) ||
            !Q2023ParseAxis(path, ".y", y)) {
            continue;
        }

        const bool inBlocks =
            path.find("\\blocks\\") != std::string::npos;
        if (inBlocks &&
            path.find(".level4.high.") != std::string::npos) {
            Q2023LodAsset asset;
            asset.kind = Q2023LodAssetKind::HighObjects;
            asset.path = path;
            asset.levelCells = 4;
            asset.blockX = x;
            asset.blockY = y;
            gQ2023LodAssets.push_back(std::move(asset));
            ++high;
            continue;
        }

        if (inBlocks) continue;
        const int level = Q2023ParseTerrainLevel(path);
        if (level != 8 && level != 16) continue; // Q240: omit the outermost Level32 tier.

        Q2023LodAsset asset;
        asset.kind = Q2023LodAssetKind::CoarseTerrain;
        asset.path = path;
        asset.levelCells = level;
        asset.blockX = x;
        asset.blockY = y;
        gQ2023LodAssets.push_back(std::move(asset));
        if (level == 8) ++terrain8;
        else if (level == 16) ++terrain16;
        else ++terrain32;
    }

    gQ2023LodAssetsDiscovered = true;
    if (!gQ2023LodDiscoveryLogged) {
        gQ2023LodDiscoveryLogged = true;
        Q6H_LOGI("Q20.23 LOD PYRAMID DISCOVERED: assets=%zu terrain8=%zu terrain16=%zu terrain32=%zu highObjects=%zu postApocalypseSkipped=%zu treeDtlDeferred=%zu source=Fallout-Meshes.bsa-index",
                 gQ2023LodAssets.size(), terrain8, terrain16, terrain32,
                 high, postApocalypseSkipped, treeDtlDeferred);
    }
    return true;
}

bool Q2023TileDesiredQ19(
        int levelCells, int32_t blockX, int32_t blockY,
        int32_t playerCellX, int32_t playerCellY) {
    return fqquality::CoarseDesired(levelCells, blockX, blockY,
                                    playerCellX, playerCellY);
}

// Q244: authored High VWD landmarks are still real distant geometry; do not
// keep every discovered block active after shortening the Wasteland horizon.
constexpr int Q244_HIGH_OBJECT_RADIUS_CELLS = 20;
bool Q244HighObjectDesired(int32_t x, int32_t y, int32_t px, int32_t py) {
    return std::max(std::abs(x + 2 - px), std::abs(y + 2 - py)) <=
           Q244_HIGH_OBJECT_RADIUS_CELLS;
}
bool Q2023AssetDesiredQ19(
        const Q2023LodAsset& asset,
        int32_t playerCellX, int32_t playerCellY) {
    if (asset.kind == Q2023LodAssetKind::HighObjects)
        return Q244HighObjectDesired(asset.blockX, asset.blockY,
                                     playerCellX, playerCellY);
    return Q2023TileDesiredQ19(
        asset.levelCells, asset.blockX, asset.blockY,
        playerCellX, playerCellY);
}

Q2023CoarseTerrainTile* Q2023FindCoarseTerrainTileQ19(
        int levelCells, int32_t blockX, int32_t blockY) {
    for (Q2023CoarseTerrainTile& tile : gQ2023CoarseTerrainTiles) {
        if (tile.levelCells == levelCells &&
            tile.blockX == blockX && tile.blockY == blockY) {
            return &tile;
        }
    }
    return nullptr;
}

bool Q2023TileActiveQ19(
        int levelCells, int32_t blockX, int32_t blockY,
        int32_t playerCellX, int32_t playerCellY) {
    return Q2023TileDesiredQ19(
               levelCells, blockX, blockY,
               playerCellX, playerCellY) &&
           Q2023FindCoarseTerrainTileQ19(
               levelCells, blockX, blockY) != nullptr;
}

bool Q2023TileFullyRefinedQ19(
        int levelCells, int32_t blockX, int32_t blockY,
        int32_t playerCellX, int32_t playerCellY) {
    const int childLevel = levelCells / 2;
    if (childLevel < 4) return false;
    for (int dy = 0; dy < 2; ++dy) {
        for (int dx = 0; dx < 2; ++dx) {
            const int32_t childX = blockX + dx * childLevel;
            const int32_t childY = blockY + dy * childLevel;
            if (childLevel == 4) {
                Q1990NativeLodBlock* child =
                    Q1990FindLodBlock(childX, childY);
                if (!child || !Q1990TerrainLodBlockDesired(childX, childY))
                    return false;
            } else if (!Q2023TileActiveQ19(
                           childLevel, childX, childY,
                           playerCellX, playerCellY)) {
                return false;
            }
        }
    }
    return true;
}

// Q244 Quest 3S horizon: preserve the original 16 > 8 > 4 > LAND authored
// refinement chain but reduce both Level4 search windows. They must agree by
// default: the Level4 worker searches the object window and also uploads LAND.
constexpr int Q1840_DISTANT_GRID_RADIUS_CELLS = 16;
constexpr int Q1840_DISTANT_BLOCK_RADIUS =
    (Q1840_DISTANT_GRID_RADIUS_CELLS + Q1840_LEVEL4_BLOCK_CELLS - 1) /
    Q1840_LEVEL4_BLOCK_CELLS;
constexpr int Q1840_DISTANT_BLOCK_COORD_RADIUS =
    Q1840_DISTANT_BLOCK_RADIUS * Q1840_LEVEL4_BLOCK_CELLS;
constexpr size_t Q1840_DISTANT_TARGET_BLOCKS =
    static_cast<size_t>((Q1840_DISTANT_BLOCK_RADIUS * 2 + 1) *
                        (Q1840_DISTANT_BLOCK_RADIUS * 2 + 1));

// Legacy debug flag now expands the short Quest default to 20 for A/B testing.
int Q2024ObjectRadiusCells() { return fqopaque::Options().lodRadius20 ? 20 : 16; }
int Q2024ObjectBlockRadius() { return (Q2024ObjectRadiusCells()+3)/4; }
int Q2024ObjectCoordRadius() { return Q2024ObjectBlockRadius()*4; }
size_t Q2024ObjectTargetBlocks() {
    const int width=Q2024ObjectBlockRadius()*2+1;
    return static_cast<size_t>(width*width);
}
constexpr size_t Q1840_DISTANT_CACHE_BLOCKS = 324u;

bool Q1990TerrainLodBlockDesired(int32_t blockX, int32_t blockY) {
    return std::abs(blockX - gQ1990NativeLodCentreBlockX) <=
               Q1840_DISTANT_BLOCK_COORD_RADIUS &&
           std::abs(blockY - gQ1990NativeLodCentreBlockY) <=
               Q1840_DISTANT_BLOCK_COORD_RADIUS;
}

bool Q1990LodBlockDesired(int32_t blockX, int32_t blockY) {
    return std::abs(blockX - gQ1990NativeLodCentreBlockX) <=
               Q2024ObjectCoordRadius() &&
           std::abs(blockY - gQ1990NativeLodCentreBlockY) <=
               Q2024ObjectCoordRadius();
}

bool Q2013HasNativeObjectLodForCellQ19(int32_t cellX, int32_t cellY) {
    const int32_t blockX = Q1990FloorToLevel4Block(cellX);
    const int32_t blockY = Q1990FloorToLevel4Block(cellY);
    const Q1990NativeLodBlock* block = Q1990FindLodBlock(blockX, blockY);
    return block && !block->objects.empty();
}

size_t Q2013ProgressiveLodCountQ19() {
    size_t count = 0u;
    for (const Q1990NativeLodBlock& block : gQ1990NativeLodBlocks) {
        if (Q1990LodBlockDesired(block.blockX, block.blockY)) ++count;
    }
    return count;
}

bool Q2013NativeLodBootstrapReadyQ19(
        int32_t cellX, int32_t cellY, size_t* outReady) {
    const int32_t centreX = Q1990FloorToLevel4Block(cellX);
    const int32_t centreY = Q1990FloorToLevel4Block(cellY);
    size_t ready = 0u;
    for (int dy = -2; dy <= 2; ++dy) {
        for (int dx = -2; dx <= 2; ++dx) {
            if (Q1990FindLodBlock(
                    centreX + dx * Q1840_LEVEL4_BLOCK_CELLS,
                    centreY + dy * Q1840_LEVEL4_BLOCK_CELLS)) {
                ++ready;
            }
        }
    }
    if (outReady) *outReady = ready;
    return ready == 25u;
}

int Q2010NativeLodRingForBlockAround(
        int32_t blockX, int32_t blockY,
        int32_t centreBlockX, int32_t centreBlockY) {
    const int dx = std::abs(blockX - centreBlockX) /
                   Q1840_LEVEL4_BLOCK_CELLS;
    const int dy = std::abs(blockY - centreBlockY) /
                   Q1840_LEVEL4_BLOCK_CELLS;
    return std::max(dx, dy);
}

int Q2010CompleteNativeLodRingAround(
        int32_t centreBlockX, int32_t centreBlockY) {
    int completeRing = -1;
    for (int ring = 0; ring <= Q1840_DISTANT_BLOCK_RADIUS; ++ring) {
        bool complete = true;
        for (int dy = -ring; dy <= ring && complete; ++dy) {
            for (int dx = -ring; dx <= ring; ++dx) {
                if (std::max(std::abs(dx), std::abs(dy)) != ring) continue;
                const int32_t bx = centreBlockX +
                    dx * Q1840_LEVEL4_BLOCK_CELLS;
                const int32_t by = centreBlockY +
                    dy * Q1840_LEVEL4_BLOCK_CELLS;
                if (!Q1990FindLodBlock(bx, by)) {
                    complete = false;
                    break;
                }
            }
        }
        if (!complete) break;
        completeRing = ring;
    }
    return completeRing;
}

size_t Q2010NativeLodVisibleBlockCount(int completeRing) {
    if (completeRing < 0) return 0u;
    const int side = completeRing * 2 + 1;
    return static_cast<size_t>(side * side);
}

void Q2010AdvanceVisibleNativeLodWindow() {
    // Q20.13: no complete-ring publication barrier. Every completed authored
    // Level4 block is immediately eligible to draw.
    gQ2010VisibleLodCentreBlockX = gQ1990NativeLodCentreBlockX;
    gQ2010VisibleLodCentreBlockY = gQ1990NativeLodCentreBlockY;
    gQ2010VisibleLodValid = !gQ1990NativeLodBlocks.empty();
    gQ2010VisibleLodRing =
        gQ2010VisibleLodValid ? Q1840_DISTANT_BLOCK_RADIUS : -1;
}

void Q1990EnsureNativeLodForCell(int32_t cellX, int32_t cellY,
                                 float centerX, float centerY, float floorZ) {
    if(Fo3ResidentAssetLaneBlocked())return;
    const bool sameOrigin = gQ1990NativeLodOriginValid &&
        std::fabs(gQ1990NativeLodCenterX - centerX) < 0.01f &&
        std::fabs(gQ1990NativeLodCenterY - centerY) < 0.01f &&
        std::fabs(gQ1990NativeLodFloorZ - floorZ) < 0.01f;
    if (!sameOrigin) {
        Q1990ClearNativeLodGeometry();
        gQ1990NativeLodOriginValid = true;
        gQ1990NativeLodCenterX = centerX;
        gQ1990NativeLodCenterY = centerY;
        gQ1990NativeLodFloorZ = floorZ;
    }

    const int32_t centreBlockX = Q1990FloorToLevel4Block(cellX);
    const int32_t centreBlockY = Q1990FloorToLevel4Block(cellY);
    const bool centreChanged =
        !sameOrigin ||
        centreBlockX != gQ1990NativeLodCentreBlockX ||
        centreBlockY != gQ1990NativeLodCentreBlockY;

    if (centreChanged) {
        gQ1990NativeLodCentreBlockX = centreBlockX;
        gQ1990NativeLodCentreBlockY = centreBlockY;
        ++gQ1990NativeLodSerial;
        gQ1990NativeLodDrawLogged = false;
        for (Q1990NativeLodBlock& block : gQ1990NativeLodBlocks) {
            if (Q1990LodBlockDesired(block.blockX, block.blockY))
                block.lastUse = gQ1990NativeLodSerial;
        }
        Q6H_LOGI("Q20.24 NATIVE LOD HORIZON: playerCell=(%d,%d) centreBlock=(%d,%d) terrainRadiusCells=%d terrainBlocksRadius=%d terrainTarget=%zu objectRadiusCells=%d objectBlocksRadius=%d objectSearchTarget=%zu source=uGridDistantCount+fBlockLoadDistance125000",
                 cellX, cellY, centreBlockX, centreBlockY,
                 Q1840_DISTANT_GRID_RADIUS_CELLS,
                 Q1840_DISTANT_BLOCK_RADIUS,
                 Q1840_DISTANT_TARGET_BLOCKS,
                 Q2024ObjectRadiusCells(),
                 Q2024ObjectBlockRadius(),
                 Q2024ObjectTargetBlocks());
    }

    // Q19.7: Level4 extraction/parse/texture decode and GPU publication are
    // staged by the Q19 streamer. This call is bounded and never loads a full
    // authored macroblock synchronously on the VR thread.
    Q1970AdvanceNativeLodQ19(
        cellX, cellY, centerX, centerY, floorZ);

    while (gQ1990NativeLodBlocks.size() > Q1840_DISTANT_CACHE_BLOCKS) {
        size_t victim = gQ1990NativeLodBlocks.size();
        uint64_t oldest = UINT64_MAX;
        for (size_t i = 0u; i < gQ1990NativeLodBlocks.size(); ++i) {
            const Q1990NativeLodBlock& block = gQ1990NativeLodBlocks[i];
            if (Q1990LodBlockDesired(block.blockX, block.blockY)) continue;
            if (block.lastUse < oldest) {
                oldest = block.lastUse;
                victim = i;
            }
        }
        if (victim >= gQ1990NativeLodBlocks.size()) break;
        for (GpuObject& object : gQ1990NativeLodBlocks[victim].terrain)
            Q1990DeleteLodGpu(object);
        for (GpuObject& object : gQ1990NativeLodBlocks[victim].objects)
            Q1990DeleteLodGpu(object);
        gQ1990NativeLodBlocks.erase(
            gQ1990NativeLodBlocks.begin() +
            static_cast<std::ptrdiff_t>(victim));
    }

    size_t desiredLoaded = 0u;
    for (const Q1990NativeLodBlock& block : gQ1990NativeLodBlocks)
        if (Q1990LodBlockDesired(block.blockX, block.blockY))
            ++desiredLoaded;

    Q2010AdvanceVisibleNativeLodWindow();

    static size_t q1840LastLoggedLoaded = static_cast<size_t>(-1);
    static int32_t q1840LastLoggedCentreX = INT32_MIN;
    static int32_t q1840LastLoggedCentreY = INT32_MIN;
    if (desiredLoaded != q1840LastLoggedLoaded ||
        centreBlockX != q1840LastLoggedCentreX ||
        centreBlockY != q1840LastLoggedCentreY) {
        q1840LastLoggedLoaded = desiredLoaded;
        q1840LastLoggedCentreX = centreBlockX;
        q1840LastLoggedCentreY = centreBlockY;
        Q6H_LOGI("Q20.24 NATIVE LOD WINDOW: playerCell=(%d,%d) requestedCentre=(%d,%d) objectBlocksVisited=%zu/%zu cachedBlocks=%zu terrainRadiusCells=%d objectRadiusCells=%d progressiveVisibleBlocks=%zu publishPolicy=split-terrain-object-horizons",
                 cellX, cellY, centreBlockX, centreBlockY,
                 desiredLoaded, Q2024ObjectTargetBlocks(),
                 gQ1990NativeLodBlocks.size(),
                 Q1840_DISTANT_GRID_RADIUS_CELLS,
                 Q2024ObjectRadiusCells(),
                 Q2013ProgressiveLodCountQ19());
    }
}

// -----------------------------------------------------------------------------
// Q19.7: staged native Level4 LOD.
// CPU extraction/scenegraph/texture decode shares the serialized asset lane with
// CELL/collision work. GPU upload reuses Q19.6's resumable texture/VBO stages.
// -----------------------------------------------------------------------------
struct Q1970LodWorkerTaskQ19 {
    uint64_t contextSerial = 0u;
    int32_t blockX = 0;
    int32_t blockY = 0;
    int ring = 0;
    bool q2023AuthoredAsset = false;
    size_t q2023AssetIndex = static_cast<size_t>(-1);
    Q2023LodAssetKind q2023Kind = Q2023LodAssetKind::CoarseTerrain;
    int q2023LevelCells = 4;
    std::string q2023Path;
    float centerX = 0.0f;
    float centerY = 0.0f;
    float floorZ = 0.0f;
    std::vector<CpuObject> cpu;
    std::vector<Q1900TextureRequestQ19> textures;
    size_t terrainShapes = 0u;
    size_t objectShapes = 0u;
    size_t terrainTriangles = 0u;
    size_t objectTriangles = 0u;
    uint64_t workerUs = 0u;
    bool success = false;
    std::atomic<bool> ready{false};
};

constexpr size_t Q2013_LOD_WORKER_SLOTS = 4u;
constexpr size_t Q2014_LOD_UPLOAD_BACKLOG_LIMIT = 12u;
std::array<std::shared_ptr<Q1970LodWorkerTaskQ19>,
           Q2013_LOD_WORKER_SLOTS> gQ2013LodWorkersQ19;

struct Q1970LodUploadTaskQ2013 {
    std::unique_ptr<Q1900CellStateQ19> state;
    int32_t blockX = 0;
    int32_t blockY = 0;
    int ring = 0;
    bool q2023AuthoredAsset = false;
    size_t q2023AssetIndex = static_cast<size_t>(-1);
    Q2023LodAssetKind q2023Kind = Q2023LodAssetKind::CoarseTerrain;
    int q2023LevelCells = 4;
    uint64_t workerUs = 0u;
};
std::deque<Q1970LodUploadTaskQ2013> gQ2013LodUploadsQ19;

bool Q1970AnyLodWorkerQ19() {
    for (const auto& worker : gQ2013LodWorkersQ19) {
        if (worker) return true;
    }
    return false;
}

size_t Q2013ActiveLodWorkersQ19() {
    size_t active = 0u;
    for (const auto& worker : gQ2013LodWorkersQ19) {
        if (worker) ++active;
    }
    return active;
}

bool Q1970LodBlockPendingQ19(int32_t blockX, int32_t blockY) {
    for (const auto& worker : gQ2013LodWorkersQ19) {
        if (worker && worker->blockX == blockX &&
            worker->blockY == blockY) return true;
    }
    for (const auto& upload : gQ2013LodUploadsQ19) {
        if (upload.blockX == blockX && upload.blockY == blockY) return true;
    }
    return false;
}

bool Q1970NearDetailSafeQ19(int32_t actualGridX, int32_t actualGridY) {
    // Q20.12: LOD may prepare concurrently with outer detailed/prefetch work,
    // but never before the active 3x3 has real detailed coverage.
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            const auto found = gWorldStreaming.cells.find(
                Q1900CellKeyQ19(actualGridX + dx, actualGridY + dy));
            if (found == gWorldStreaming.cells.end() ||
                !found->second.visualReady) {
                return false;
            }
        }
    }
    return true;
}

bool Q1970AppendLodNifCpuQ19(
        const std::string& path,
        const std::shared_ptr<Q1970LodWorkerTaskQ19>& task,
        bool terrain,
        std::unordered_set<std::string>& textureSeen) {
    std::vector<Fo3StaticNifMesh> meshes;
    if (!LoadFo3StaticNifMeshes(path, meshes) || meshes.empty())
        return false;

    bool any = false;
    for (Fo3StaticNifMesh& mesh : meshes) {
        const size_t vertexCount = mesh.positions.size() / 3u;
        if (vertexCount == 0u || mesh.indices.empty() ||
            mesh.normals.size() / 3u != vertexCount ||
            mesh.tangents.size() / 3u != vertexCount ||
            mesh.bitangents.size() / 3u != vertexCount ||
            mesh.texcoords.size() / 2u != vertexCount) {
            continue;
        }

        CpuObject cpu;
        cpu.q237ImmutableNativeLod = true;
        cpu.placement.refFormId = 0u;
        cpu.placement.baseFormId = 0u;
        cpu.placement.scale = 1.0f;
        cpu.placement.modelPath = path;
        cpu.mesh = std::move(mesh);
        cpu.positionsGame.reserve(vertexCount);
        cpu.normalsGame.reserve(vertexCount);
        cpu.tangentsGame.reserve(vertexCount);
        cpu.bitangentsGame.reserve(vertexCount);
        for (size_t i = 0u; i < vertexCount; ++i) {
            cpu.positionsGame.push_back(Vec3{
                cpu.mesh.positions[i * 3u],
                cpu.mesh.positions[i * 3u + 1u],
                cpu.mesh.positions[i * 3u + 2u]});
            cpu.normalsGame.push_back(Vec3{
                cpu.mesh.normals[i * 3u],
                cpu.mesh.normals[i * 3u + 1u],
                cpu.mesh.normals[i * 3u + 2u]});
            cpu.tangentsGame.push_back(Vec3{
                cpu.mesh.tangents[i * 3u],
                cpu.mesh.tangents[i * 3u + 1u],
                cpu.mesh.tangents[i * 3u + 2u]});
            cpu.bitangentsGame.push_back(Vec3{
                cpu.mesh.bitangents[i * 3u],
                cpu.mesh.bitangents[i * 3u + 1u],
                cpu.mesh.bitangents[i * 3u + 2u]});
        }

        if (!PrepareExpandedVertexStreamQ1960(
                cpu, task->centerX, task->centerY, task->floorZ)) {
            continue;
        }

        Q1900AddTextureRequestQ19(
            task->textures, textureSeen,
            cpu.mesh.diffuseTexturePath, "DIFFUSE",
            {180u,180u,180u,255u});
        Q1900AddTextureRequestQ19(
            task->textures, textureSeen,
            cpu.mesh.normalTexturePath, "NORMAL",
            {128u,128u,255u,255u});
        Q1900AddTextureRequestQ19(
            task->textures, textureSeen,
            cpu.mesh.glowTexturePath, "GLOW",
            {0u,0u,0u,255u});
        Q1900AddTextureRequestQ19(
            task->textures, textureSeen,
            cpu.mesh.environmentMaskTexturePath, "ENV_MASK",
            {255u,255u,255u,255u});

        const size_t triangles = cpu.mesh.indices.size() / 3u;
        if (terrain) {
            ++task->terrainShapes;
            task->terrainTriangles += triangles;
        } else {
            ++task->objectShapes;
            task->objectTriangles += triangles;
        }
        task->cpu.push_back(std::move(cpu));
        any = true;
    }
    return any;
}

void Q1970RunLodWorkerQ19(
        const std::shared_ptr<Q1970LodWorkerTaskQ19>& task) {
    const auto started = std::chrono::steady_clock::now();
    std::unordered_set<std::string> textureSeen;

    bool terrainReady = false;
    bool objectsReady = false;
    if (task->q2023AuthoredAsset) {
        if (task->q2023Kind == Q2023LodAssetKind::CoarseTerrain) {
            terrainReady = Q1970AppendLodNifCpuQ19(
                task->q2023Path, task, true, textureSeen);
        } else {
            objectsReady = Q1970AppendLodNifCpuQ19(
                task->q2023Path, task, false, textureSeen);
        }
    } else {
        const std::string suffix =
            "Wasteland.Level4.X" + std::to_string(task->blockX) +
            ".Y" + std::to_string(task->blockY) + ".NIF";
        const std::string terrainPath =
            "Landscape\\LOD\\Wasteland\\" + suffix;
        const std::string objectPath =
            "Landscape\\LOD\\Wasteland\\Blocks\\" + suffix;
        if (Q1990TerrainLodBlockDesired(
                task->blockX, task->blockY)) {
            terrainReady = Q1970AppendLodNifCpuQ19(
                terrainPath, task, true, textureSeen);
        }
        objectsReady = Q1970AppendLodNifCpuQ19(
            objectPath, task, false, textureSeen);
    }

    for (const Q1900TextureRequestQ19& request : task->textures) {
        Q1900PrepareTextureCpuQ19(request.path);
    }

    task->success = terrainReady || objectsReady || task->cpu.empty();
    task->workerUs = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - started).count());
    task->ready.store(true, std::memory_order_release);
}

void Q1970ConsumeLodWorkersQ19() {
    if(Fo3ResidentAssetLaneBlocked())return;
    for (size_t slot = 0u; slot < Q2013_LOD_WORKER_SLOTS; ++slot) {
        auto& worker = gQ2013LodWorkersQ19[slot];
        if (!worker || !worker->ready.load(std::memory_order_acquire)) continue;

        const auto task = worker;
        worker.reset();
        const bool contextStale =
            task->contextSerial != gWorldStreaming.contextSerial ||
            std::fabs(task->centerX - gExteriorOriginXQ1890) > 0.01f ||
            std::fabs(task->centerY - gExteriorOriginYQ1890) > 0.01f ||
            std::fabs(task->floorZ - gExteriorOriginZQ1890) > 0.01f;
        const bool level4Stale =
            !task->q2023AuthoredAsset &&
            !Q1990LodBlockDesired(task->blockX, task->blockY);
        const bool level4Duplicate =
            !task->q2023AuthoredAsset &&
            Q1990FindLodBlock(task->blockX, task->blockY) != nullptr;
        const bool authoredDuplicate =
            task->q2023AuthoredAsset &&
            task->q2023AssetIndex < gQ2023LodAssets.size() &&
            gQ2023LodAssets[task->q2023AssetIndex].loaded;
        if (contextStale || level4Stale ||
            level4Duplicate || authoredDuplicate) {
            if (task->q2023AuthoredAsset &&
                task->q2023AssetIndex < gQ2023LodAssets.size()) {
                gQ2023LodAssets[task->q2023AssetIndex].pending = false;
            }
            Q6H_LOGI("Q20.23 LOD CPU STALE: slot=%zu block=(%d,%d) ring=%d authored=%d level=%d workerUs=%llu action=discard",
                     slot + 1u, task->blockX, task->blockY, task->ring,
                     task->q2023AuthoredAsset ? 1 : 0,
                     task->q2023LevelCells,
                     static_cast<unsigned long long>(task->workerUs));
            continue;
        }

        Q1970LodUploadTaskQ2013 upload;
        upload.state = std::make_unique<Q1900CellStateQ19>();
        upload.state->gridX = task->blockX;
        upload.state->gridY = task->blockY;
        upload.state->stage = Q1900CellStageQ19::Uploading;
        upload.state->textures = std::move(task->textures);
        upload.state->cpu = std::move(task->cpu);
        upload.blockX = task->blockX;
        upload.blockY = task->blockY;
        upload.ring = task->ring;
        upload.q2023AuthoredAsset = task->q2023AuthoredAsset;
        upload.q2023AssetIndex = task->q2023AssetIndex;
        upload.q2023Kind = task->q2023Kind;
        upload.q2023LevelCells = task->q2023LevelCells;
        upload.workerUs = task->workerUs;
        gQ2013LodUploadsQ19.push_back(std::move(upload));

        Q6H_LOGI("Q20.23 LOD CPU READY: slot=%zu block=(%d,%d) ring=%d authored=%d level=%d queuedUploads=%zu workerUs=%llu",
                 slot + 1u, task->blockX, task->blockY, task->ring,
                 task->q2023AuthoredAsset ? 1 : 0,
                 task->q2023LevelCells,
                 gQ2013LodUploadsQ19.size(),
                 static_cast<unsigned long long>(task->workerUs));
    }
}

void Q1970AdvanceLodGpuQ19() {
    if(Fo3ResidentAssetLaneBlocked())return;
    if (gQ2013LodUploadsQ19.empty()) return;

    // Drop work that fell outside the current authored horizon before it can
    // sit in front of newly-near blocks after a Level4 centre change.
    for (auto it = gQ2013LodUploadsQ19.begin();
         it != gQ2013LodUploadsQ19.end();) {
        const bool level4Drop =
            !it->q2023AuthoredAsset &&
            (!Q1990LodBlockDesired(it->blockX, it->blockY) ||
             Q1990FindLodBlock(it->blockX, it->blockY));
        const bool authoredDrop =
            it->q2023AuthoredAsset &&
            it->q2023AssetIndex < gQ2023LodAssets.size() &&
            gQ2023LodAssets[it->q2023AssetIndex].loaded;
        if (level4Drop || authoredDrop) {
            if (it->q2023AuthoredAsset &&
                it->q2023AssetIndex < gQ2023LodAssets.size()) {
                gQ2023LodAssets[it->q2023AssetIndex].pending = false;
            }
            it = gQ2013LodUploadsQ19.erase(it);
        } else {
            ++it;
        }
    }
    if (gQ2013LodUploadsQ19.empty()) return;

    // Always publish the currently-nearest completed block first rather than
    // preserving worker-completion FIFO order.
    auto best = std::min_element(
        gQ2013LodUploadsQ19.begin(), gQ2013LodUploadsQ19.end(),
        [](const Q1970LodUploadTaskQ2013& a,
           const Q1970LodUploadTaskQ2013& b) {
            auto priority = [](const Q1970LodUploadTaskQ2013& item) {
                // Q20.24: secure the immediate Level4 ring, establish the
                // authored horizon/landmarks, then fill refinement and the
                // farther object-LOD range.
                if (!item.q2023AuthoredAsset) {
                    if (item.ring <= 1) return 0;
                    if (item.ring <= 2) return 3;
                    return 6;
                }
                if (item.q2023LevelCells == 32) return 1;
                if (item.q2023Kind == Q2023LodAssetKind::HighObjects) return 2;
                if (item.q2023LevelCells == 16) return 4;
                return 5;
            };
            const int ap = priority(a);
            const int bp = priority(b);
            if (ap != bp) return ap < bp;
            const int am = std::abs(a.blockX - gQ1990NativeLodCentreBlockX) +
                           std::abs(a.blockY - gQ1990NativeLodCentreBlockY);
            const int bm = std::abs(b.blockX - gQ1990NativeLodCentreBlockX) +
                           std::abs(b.blockY - gQ1990NativeLodCentreBlockY);
            return am < bm;
        });
    if (best != gQ2013LodUploadsQ19.begin()) {
        std::iter_swap(best, gQ2013LodUploadsQ19.begin());
    }

    const bool q2015Loading = IsFo3LoadingVisible();
    const size_t q2015LodGpuBytes =
        q2015Loading ? 8u * 1024u * 1024u : 1024u * 1024u;
    const uint64_t q2015LodGpuBudgetUs =
        q2015Loading ? 6000u : 900u;
    const auto frameStarted = std::chrono::steady_clock::now();
    size_t bytesThisFrame = 0u;

    while (!gQ2013LodUploadsQ19.empty()) {
        Q1970LodUploadTaskQ2013& pending = gQ2013LodUploadsQ19.front();
        const bool level4Drop =
            !pending.q2023AuthoredAsset &&
            (!Q1990LodBlockDesired(pending.blockX, pending.blockY) ||
             Q1990FindLodBlock(pending.blockX, pending.blockY));
        const bool authoredDrop =
            pending.q2023AuthoredAsset &&
            pending.q2023AssetIndex < gQ2023LodAssets.size() &&
            gQ2023LodAssets[pending.q2023AssetIndex].loaded;
        if (level4Drop || authoredDrop) {
            if (pending.q2023AuthoredAsset &&
                pending.q2023AssetIndex < gQ2023LodAssets.size()) {
                gQ2023LodAssets[pending.q2023AssetIndex].pending = false;
            }
            gQ2013LodUploadsQ19.pop_front();
            continue;
        }

        Q1900CellStateQ19& state = *pending.state;
        while (state.textureCursor < state.textures.size()) {
            if(!fqloading::Allow())return;
            fqloading::WorkScope operation("lod-texture-step");
            Q1960AdvanceTextureQ19(state, bytesThisFrame);
            if (bytesThisFrame >= q2015LodGpuBytes ||
                Q1960ElapsedUsQ19(frameStarted) >= q2015LodGpuBudgetUs) {
                return;
            }
            // Q20.14: active means "more chunks remain", not "yield now".
            if (state.q1960TextureUpload.active) continue;
        }
        while (state.gpuCursor < state.cpu.size()) {
            if(!fqloading::Allow())return;
            fqloading::WorkScope operation("lod-shape-step");
            Q1960AdvanceShapeQ19(state, bytesThisFrame);
            if (bytesThisFrame >= q2015LodGpuBytes ||
                Q1960ElapsedUsQ19(frameStarted) >= q2015LodGpuBudgetUs) {
                return;
            }
            if (state.q1960ShapeUpload.active) continue;
        }
        if (state.textureCursor < state.textures.size() ||
            state.gpuCursor < state.cpu.size() ||
            state.q1960TextureUpload.active ||
            state.q1960ShapeUpload.active) return;

        size_t terrainTriangles = 0u;
        size_t objectTriangles = 0u;
        const int32_t readyX = pending.blockX;
        const int32_t readyY = pending.blockY;
        const int readyRing = pending.ring;
        const uint64_t workerUs = pending.workerUs;
        const uint64_t gpuUs = state.gpuUs;
        size_t publishedTerrainShapes = 0u;
        size_t publishedObjectShapes = 0u;

        if (!pending.q2023AuthoredAsset) {
            Q1990NativeLodBlock block;
            block.blockX = pending.blockX;
            block.blockY = pending.blockY;
            block.lastUse = gQ1990NativeLodSerial;
            for (GpuObject& gpu : state.stagedGpu) {
                gpu.q1990NativeLod = true;
                const std::string lower = TextureCacheKey(gpu.modelPath, "");
                const bool objectLod =
                    lower.find("landscape\\lod\\wasteland\\blocks\\") !=
                    std::string::npos;
                if (objectLod) {
                    objectTriangles += static_cast<size_t>(gpu.vertexCount / 3);
                    block.objects.push_back(std::move(gpu));
                } else {
                    gpu.q2024TerrainLod = true;
                    terrainTriangles += static_cast<size_t>(gpu.vertexCount / 3);
                    block.terrain.push_back(std::move(gpu));
                }
                gpu.vbo = 0u;
                gpu.vao = 0u;
            }
            publishedTerrainShapes = block.terrain.size();
            publishedObjectShapes = block.objects.size();
            gQ1990NativeLodBlocks.push_back(std::move(block));
            Q2010AdvanceVisibleNativeLodWindow();
        } else if (pending.q2023Kind == Q2023LodAssetKind::CoarseTerrain) {
            Q2023CoarseTerrainTile tile;
            tile.levelCells = pending.q2023LevelCells;
            tile.blockX = pending.blockX;
            tile.blockY = pending.blockY;
            for (GpuObject& gpu : state.stagedGpu) {
                gpu.q1990NativeLod = true;
                gpu.q2024TerrainLod = true;
                terrainTriangles += static_cast<size_t>(gpu.vertexCount / 3);
                tile.terrain.push_back(std::move(gpu));
                gpu.vbo = 0u;
                gpu.vao = 0u;
            }
            publishedTerrainShapes = tile.terrain.size();
            gQ2023CoarseTerrainTiles.push_back(std::move(tile));
        } else {
            Q2023HighObjectBlock block;
            block.blockX = pending.blockX;
            block.blockY = pending.blockY;
            for (GpuObject& gpu : state.stagedGpu) {
                gpu.q1990NativeLod = true;
                objectTriangles += static_cast<size_t>(gpu.vertexCount / 3);
                block.objects.push_back(std::move(gpu));
                gpu.vbo = 0u;
                gpu.vao = 0u;
            }
            publishedObjectShapes = block.objects.size();
            gQ2023HighObjectBlocks.push_back(std::move(block));
        }
        state.stagedGpu.clear();

        if (pending.q2023AuthoredAsset &&
            pending.q2023AssetIndex < gQ2023LodAssets.size()) {
            gQ2023LodAssets[pending.q2023AssetIndex].loaded = true;
            gQ2023LodAssets[pending.q2023AssetIndex].pending = false;
        }

        const bool publishedAuthored = pending.q2023AuthoredAsset;
        const int publishedLevel = pending.q2023LevelCells;
        const bool publishedHigh =
            pending.q2023AuthoredAsset &&
            pending.q2023Kind == Q2023LodAssetKind::HighObjects;
        gQ2013LodUploadsQ19.pop_front();
        gQ1990NativeLodDrawLogged = false;

        Q6H_LOGI("Q20.23 LOD BLOCK READY: block=(%d,%d) ring=%d authored=%d level=%d high=%d terrainShapes=%zu terrainTriangles=%zu objectShapes=%zu objectTriangles=%zu workerUs=%llu gpuUs=%llu remainingUploads=%zu level4VisibleBlocks=%zu coarseTiles=%zu highBlocks=%zu",
                 readyX, readyY, readyRing,
                 publishedAuthored ? 1 : 0, publishedLevel,
                 publishedHigh ? 1 : 0,
                 publishedTerrainShapes, terrainTriangles,
                 publishedObjectShapes, objectTriangles,
                 static_cast<unsigned long long>(workerUs),
                 static_cast<unsigned long long>(gpuUs),
                 gQ2013LodUploadsQ19.size(),
                 Q2013ProgressiveLodCountQ19(),
                 gQ2023CoarseTerrainTiles.size(),
                 gQ2023HighObjectBlocks.size());

        if (bytesThisFrame >= q2015LodGpuBytes ||
            Q1960ElapsedUsQ19(frameStarted) >= q2015LodGpuBudgetUs) return;
    }
}

bool Q1970ChooseMissingLodQ19(
        int32_t& nextBlockX, int32_t& nextBlockY, int& bestRing) {
    int bestManhattan = 1000000;
    bestRing = 1000000;
    bool foundMissing = false;
    for (int dy = -Q2024ObjectBlockRadius();
         dy <= Q2024ObjectBlockRadius(); ++dy) {
        for (int dx = -Q2024ObjectBlockRadius();
             dx <= Q2024ObjectBlockRadius(); ++dx) {
            const int32_t bx =
                gQ1990NativeLodCentreBlockX +
                dx * Q1840_LEVEL4_BLOCK_CELLS;
            const int32_t by =
                gQ1990NativeLodCentreBlockY +
                dy * Q1840_LEVEL4_BLOCK_CELLS;
            if (Q1990FindLodBlock(bx, by) ||
                Q1970LodBlockPendingQ19(bx, by)) continue;
            const int ring = std::max(std::abs(dx), std::abs(dy));
            const int manhattan = std::abs(dx) + std::abs(dy);
            if (!foundMissing || ring < bestRing ||
                (ring == bestRing && manhattan < bestManhattan)) {
                foundMissing = true;
                bestRing = ring;
                bestManhattan = manhattan;
                nextBlockX = bx;
                nextBlockY = by;
            }
        }
    }
    return foundMissing;
}

bool Q2023ChooseMissingAuthoredLodQ19(
        int32_t playerCellX, int32_t playerCellY,
        size_t& outAssetIndex) {
    if (!Q2023DiscoverLodAssetsQ19()) return false;

    bool found = false;
    int bestGroup = 100;
    int bestDistance = 1000000;
    for (size_t i = 0u; i < gQ2023LodAssets.size(); ++i) {
        Q2023LodAsset& asset = gQ2023LodAssets[i];
        if (asset.loaded || asset.pending ||
            !Q2023AssetDesiredQ19(asset, playerCellX, playerCellY)) {
            continue;
        }

        int group = 4;
        if (asset.kind == Q2023LodAssetKind::HighObjects) group = 1;
        else if (asset.levelCells == 32) group = 0;
        else if (asset.levelCells == 16) group = 2;
        else if (asset.levelCells == 8) group = 3;

        const int32_t centreX = asset.blockX + asset.levelCells / 2;
        const int32_t centreY = asset.blockY + asset.levelCells / 2;
        const int distance = std::max(
            std::abs(centreX - playerCellX),
            std::abs(centreY - playerCellY));
        if (!found || group < bestGroup ||
            (group == bestGroup && distance < bestDistance)) {
            found = true;
            bestGroup = group;
            bestDistance = distance;
            outAssetIndex = i;
        }
    }
    return found;
}

void Q1970AdvanceNativeLodQ19(int32_t cellX, int32_t cellY,
                              float centerX, float centerY, float floorZ) {
    if(Fo3ResidentAssetLaneBlocked())return;
    // Q20.23A: persistent gate telemetry. Previous LOD diagnostics were mostly
    // transition/change driven, so by the time logcat was inspected the useful
    // lines could already have rolled out of the buffer.
    static uint64_t q2023aGatePulse = 0u;
    ++q2023aGatePulse;
    const bool q2023aPulse =
        q2023aGatePulse == 1u || (q2023aGatePulse % 120u) == 0u;

    size_t q2023aNearReady = 0u;
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            const auto found = gWorldStreaming.cells.find(
                Q1900CellKeyQ19(cellX + dx, cellY + dy));
            if (found != gWorldStreaming.cells.end() &&
                found->second.visualReady) {
                ++q2023aNearReady;
            }
        }
    }
    const bool q2023aNearSafe = q2023aNearReady == 9u;
    const bool q2023aTerrainBusy =
        IsFo3TerrainStreamingCpuBusyQ2000();
    const bool q2023aCollisionBusy =
        static_cast<bool>(gWorldStreaming.collisionTask);
    size_t q2023aBootstrapReady = 0u;
    const bool q2023aBootstrapComplete =
        Q2013NativeLodBootstrapReadyQ19(
            cellX, cellY, &q2023aBootstrapReady);
    size_t q2023bLevel8 = 0u;
    size_t q2023bLevel16 = 0u;
    size_t q2023bLevel32 = 0u;
    size_t q2024FarObjectBlocks = 0u;
    size_t q2025TerrainShapes = 0u;
    size_t q2025TerrainRealDiffuse = 0u;
    size_t q2025TerrainVertexColor = 0u;
    for (const Q2023CoarseTerrainTile& tile : gQ2023CoarseTerrainTiles) {
        if (tile.levelCells == 8) ++q2023bLevel8;
        else if (tile.levelCells == 16) ++q2023bLevel16;
        else if (tile.levelCells == 32) ++q2023bLevel32;
    }
    for (const Q1990NativeLodBlock& block : gQ1990NativeLodBlocks) {
        if (!Q1990TerrainLodBlockDesired(block.blockX, block.blockY) &&
            !block.objects.empty()) {
            ++q2024FarObjectBlocks;
        }
        for (const GpuObject& object : block.terrain) {
            ++q2025TerrainShapes;
            if (object.realDiffuse) ++q2025TerrainRealDiffuse;
            if (object.useVertexColor) ++q2025TerrainVertexColor;
        }
    }
    for (const Q2023CoarseTerrainTile& tile : gQ2023CoarseTerrainTiles) {
        for (const GpuObject& object : tile.terrain) {
            ++q2025TerrainShapes;
            if (object.realDiffuse) ++q2025TerrainRealDiffuse;
            if (object.useVertexColor) ++q2025TerrainVertexColor;
        }
    }

    if (q2023aPulse) {
        Q6H_LOGI("Q20.25 LOD STATE: pulse=%llu cell=(%d,%d) contextReady=%d wasteland=%d collisionBusy=%d terrainBusy=%d near3x3Ready=%zu/9 nearSafe=%d bootstrapLevel4=%zu/25 bootstrapComplete=%d level4DesiredLoaded=%zu level8=%zu level16=%zu level32=%zu coarseTiles=%zu highBlocks=%zu farObjectBlocks=%zu terrainShapes=%zu terrainRealDiffuse=%zu terrainFallbackDiffuse=%zu terrainVertexColorStreams=%zu activeWorkers=%zu uploads=%zu assetsDiscovered=%d assets=%zu",
                 static_cast<unsigned long long>(q2023aGatePulse),
                 cellX, cellY,
                 gWorldStreaming.contextReady ? 1 : 0,
                 gExteriorWorldspaceQ1890 == 0x0000003Cu ? 1 : 0,
                 q2023aCollisionBusy ? 1 : 0,
                 q2023aTerrainBusy ? 1 : 0,
                 q2023aNearReady,
                 q2023aNearSafe ? 1 : 0,
                 q2023aBootstrapReady,
                 q2023aBootstrapComplete ? 1 : 0,
                 Q2013ProgressiveLodCountQ19(),
                 q2023bLevel8,
                 q2023bLevel16,
                 q2023bLevel32,
                 gQ2023CoarseTerrainTiles.size(),
                 gQ2023HighObjectBlocks.size(),
                 q2024FarObjectBlocks,
                 q2025TerrainShapes,
                 q2025TerrainRealDiffuse,
                 q2025TerrainShapes - q2025TerrainRealDiffuse,
                 q2025TerrainVertexColor,
                 Q2013ActiveLodWorkersQ19(),
                 gQ2013LodUploadsQ19.size(),
                 gQ2023LodAssetsDiscovered ? 1 : 0,
                 gQ2023LodAssets.size());
    }

    if (!gWorldStreaming.contextReady ||
        gExteriorWorldspaceQ1890 != 0x0000003Cu) return;

    Q1970ConsumeLodWorkersQ19();
    Q1970AdvanceLodGpuQ19();

    // Collision and terrain CPU work keep exclusive access to their mutable
    // caches; Level4 NIF work may coexist with detailed CELL workers.
    if (q2023aCollisionBusy ||
        q2023aTerrainBusy ||
        !q2023aNearSafe) return;

    if (gQ2013LodUploadsQ19.size() >= Q2014_LOD_UPLOAD_BACKLOG_LIMIT) {
        return;
    }

    for (size_t slot = 0u; slot < Q2013_LOD_WORKER_SLOTS; ++slot) {
        if (gQ2013LodWorkersQ19[slot]) continue;
        if (gQ2013LodUploadsQ19.size() + Q2013ActiveLodWorkersQ19() >=
            Q2014_LOD_UPLOAD_BACKLOG_LIMIT) {
            break;
        }

        size_t bootstrapReady = 0u;
        const bool bootstrapComplete =
            Q2013NativeLodBootstrapReadyQ19(
                cellX, cellY, &bootstrapReady);
        const bool authoredAllowed = bootstrapReady >= 9u;
        const bool q2024Loading = IsFo3LoadingVisible();
        const bool preferAuthored =
            authoredAllowed &&
            (q2024Loading ? slot != 0u : ((slot & 1u) != 0u));

        int32_t blockX = 0;
        int32_t blockY = 0;
        int ring = 0;
        size_t authoredIndex = static_cast<size_t>(-1);
        bool authored = false;

        if (preferAuthored) {
            authored = Q2023ChooseMissingAuthoredLodQ19(
                cellX, cellY, authoredIndex);
        }
        if (!authored &&
            !Q1970ChooseMissingLodQ19(blockX, blockY, ring)) {
            authored = authoredAllowed &&
                Q2023ChooseMissingAuthoredLodQ19(
                    cellX, cellY, authoredIndex);
            if (!authored) break;
        }

        auto task = std::make_shared<Q1970LodWorkerTaskQ19>();
        task->contextSerial = gWorldStreaming.contextSerial;
        task->centerX = centerX;
        task->centerY = centerY;
        task->floorZ = floorZ;

        if (authored) {
            Q2023LodAsset& asset = gQ2023LodAssets[authoredIndex];
            asset.pending = true;
            task->q2023AuthoredAsset = true;
            task->q2023AssetIndex = authoredIndex;
            task->q2023Kind = asset.kind;
            task->q2023LevelCells = asset.levelCells;
            task->q2023Path = asset.path;
            task->blockX = asset.blockX;
            task->blockY = asset.blockY;
            const int32_t centreX =
                asset.blockX + asset.levelCells / 2;
            const int32_t centreY =
                asset.blockY + asset.levelCells / 2;
            task->ring = std::max(
                std::abs(centreX - cellX),
                std::abs(centreY - cellY));
        } else {
            task->blockX = blockX;
            task->blockY = blockY;
            task->ring = ring;
            task->q2023LevelCells = 4;
        }

        gQ2013LodWorkersQ19[slot] = task;

        Q6H_LOGI("Q20.23 LOD CPU START: slot=%zu/%zu block=(%d,%d) ring=%d authored=%d level=%d high=%d activeWorkers=%zu uploadBacklog=%zu/%zu bootstrap=%zu/25",
                 slot + 1u, Q2013_LOD_WORKER_SLOTS,
                 task->blockX, task->blockY, task->ring,
                 task->q2023AuthoredAsset ? 1 : 0,
                 task->q2023LevelCells,
                 task->q2023AuthoredAsset &&
                     task->q2023Kind == Q2023LodAssetKind::HighObjects ? 1 : 0,
                 Q2013ActiveLodWorkersQ19(),
                 gQ2013LodUploadsQ19.size(),
                 Q2014_LOD_UPLOAD_BACKLOG_LIMIT,
                 bootstrapReady);
        std::thread([task]() { Q1970RunLodWorkerQ19(task); }).detach();
    }
}

fo3scene::ResidentAssetActivity CaptureFo3ResidentAssetActivity() {
    fo3scene::ResidentAssetActivity activity;
    for(const auto& worker:gWorldStreaming.workers)
        if(worker&&!worker->ready.load(std::memory_order_acquire))activity.cells=true;
    activity.collision=gWorldStreaming.collisionTask&&
        !gWorldStreaming.collisionTask->ready.load(std::memory_order_acquire);
    for(const auto& worker:gQ2013LodWorkersQ19)
        if(worker&&!worker->ready.load(std::memory_order_acquire))activity.lod=true;
    activity.terrain=!IsFo3TerrainStreamingCpuQuiescentQ2000();
    activity.npc=gQ230NpcArrival.active&&!gQ230NpcArrival.preparation.Ready();
    for(const auto& weak:gFo3LegacyMetadataWorkers) {
        const auto worker=weak.lock();
        if(worker&&!worker->ready.load(std::memory_order_acquire))activity.legacy=true;
    }
    return activity;
}

void Q1990RenderNativeLod(bool alphaPass) {
    const bool profile = fqopaque::measuring && !alphaPass && !gWaterReflectionPassQ2090;
    if (profile) fqopaque::nativeWork = {};
    if (gExteriorWorldspaceQ1890 != 0x0000003Cu) return;
    if (gQ1990NativeLodBlocks.empty() &&
        gQ2023CoarseTerrainTiles.empty() &&
        gQ2023HighObjectBlocks.empty()) return;

    const int32_t playerCellX =
        gQ1920LatestGridValid
            ? gQ1920LatestGridX
            : gExteriorWindowGridXQ1890;
    const int32_t playerCellY =
        gQ1920LatestGridValid
            ? gQ1920LatestGridY
            : gExteriorWindowGridYQ1890;

    fqopaque::collectingNative = profile;
    auto& work = fqopaque::nativeWork;
    if (profile) work.resident = gQ1990NativeLodBlocks.size()+gQ2023CoarseTerrainTiles.size()+gQ2023HighObjectBlocks.size();
    auto submit = [&](const GpuObject& object, bool objectLod, uint64_t& tier) {
        fqopaque::nativeObjectMaterial = objectLod;
        const auto before = fqgl::counters.draws;
        if (profile) ++work.eligibleShapes;
        DrawSceneObject(object);
        const bool drawn = fqgl::counters.draws != before;
        if (profile && drawn) {
            ++tier;
            if (object.q236Indexed) {
                ++work.indexedDraws;
                work.indexedCorners += object.vertexCount;
                work.uniqueVertices += object.q236UniqueVertices;
            } else work.legacyCorners += object.vertexCount;
        }
        return drawn;
    };
    auto finishBlock = [&](uint64_t eligible, uint64_t rejected) {
        if (profile && work.eligibleShapes > eligible &&
            work.eligibleShapes-eligible == work.frustumRejectedShapes-rejected) ++work.frustumRejectedBlocks;
    };
    size_t drawnShapes = 0u;
    size_t drawnTriangles = 0u;
    size_t drawnLevel8 = 0u;
    size_t drawnLevel16 = 0u;
    size_t drawnLevel32 = 0u;
    size_t drawnHigh = 0u;

    gNativeLodOffsetActive = true;
    glEnable(GL_POLYGON_OFFSET_FILL);

    // Q20.23: draw the coarsest authored fallback first. A parent tile remains
    // visible until all four desired children are resident, so streaming never
    // punches holes into the horizon. Finer tiers use progressively smaller
    // polygon offsets and naturally win the depth test at overlap seams.
    const int levels[] = {16, 8};
    for (int level : levels) {
        if (level == 32) { gNativeLodOffsetFactor=8.0f; gNativeLodOffsetUnits=14.0f; }
        else if (level == 16) { gNativeLodOffsetFactor=6.0f; gNativeLodOffsetUnits=11.0f; }
        else { gNativeLodOffsetFactor=4.0f; gNativeLodOffsetUnits=8.0f; }

        for (Q2023CoarseTerrainTile& tile : gQ2023CoarseTerrainTiles) {
            if (tile.levelCells != level) continue;
            if (profile) ++work.considered;
            if (!Q2023TileDesiredQ19(
                    tile.levelCells, tile.blockX, tile.blockY,
                    playerCellX, playerCellY)) {
                if (profile) ++work.windowRejected;
                continue;
            }
            if (Q2023TileFullyRefinedQ19(
                    tile.levelCells, tile.blockX, tile.blockY,
                    playerCellX, playerCellY)) {
                if (profile) ++work.refinementRejected;
                continue;
            }
            const auto eligible=work.eligibleShapes, rejected=work.frustumRejectedShapes;
            for (const GpuObject& object : tile.terrain) {
                if (object.alphaBlend != alphaPass) continue;
                if (!submit(object, false, level==32 ? work.level32 : level==16 ? work.level16 : work.level8)) continue;
                ++drawnShapes;
                drawnTriangles += static_cast<size_t>(object.vertexCount / 3);
                if (level == 8) ++drawnLevel8;
                else if (level == 16) ++drawnLevel16;
                else ++drawnLevel32;
            }
            finishBlock(eligible,rejected);
        }
    }

    gNativeLodOffsetFactor=2.0f; gNativeLodOffsetUnits=6.0f;
    for (Q1990NativeLodBlock& block : gQ1990NativeLodBlocks) {
        if (profile) ++work.considered;
        if (!Q1990LodBlockDesired(block.blockX, block.blockY)) {
            if (profile) ++work.windowRejected;
            continue;
        }
        const auto eligible=work.eligibleShapes, rejected=work.frustumRejectedShapes;
        if (Q1990TerrainLodBlockDesired(block.blockX, block.blockY) &&
            (block.blockX != gQ1990NativeLodCentreBlockX ||
             block.blockY != gQ1990NativeLodCentreBlockY)) {
            for (const GpuObject& object : block.terrain) {
                if (object.alphaBlend != alphaPass) continue;
                if (!submit(object, false, work.level4Terrain)) continue;
                ++drawnShapes;
                drawnTriangles += static_cast<size_t>(object.vertexCount / 3);
            }
        }
        for (const GpuObject& object : block.objects) {
            if (object.alphaBlend != alphaPass) continue;
            if (!submit(object, true, work.level4Objects)) continue;
            ++drawnShapes;
            drawnTriangles += static_cast<size_t>(object.vertexCount / 3);
        }
        finishBlock(eligible,rejected);
    }

    // The sparse .High VWD set is the long-distance landmark layer. Suppress a
    // high block whenever its normal Level4 object block is resident inside the
    // normal 20-cell horizon; outside that horizon the high mesh remains.
    for (Q2023HighObjectBlock& high : gQ2023HighObjectBlocks) {
        if (profile) ++work.considered;
        if (!Q244HighObjectDesired(high.blockX, high.blockY,
                                   playerCellX, playerCellY)) {
            if (profile) ++work.windowRejected;
            continue;
        }
        Q1990NativeLodBlock* normal =
            Q1990FindLodBlock(high.blockX, high.blockY);
        if (normal && !normal->objects.empty() &&
            Q1990LodBlockDesired(high.blockX, high.blockY)) {
            if (profile) ++work.refinementRejected;
            continue;
        }
        const auto eligible=work.eligibleShapes, rejected=work.frustumRejectedShapes;
        for (const GpuObject& object : high.objects) {
            if (object.alphaBlend != alphaPass) continue;
            if (!submit(object, true, work.high)) continue;
            ++drawnShapes;
            ++drawnHigh;
            drawnTriangles += static_cast<size_t>(object.vertexCount / 3);
        }
        finishBlock(eligible,rejected);
    }

    fqopaque::collectingNative = false;
    fqopaque::nativeObjectMaterial = false;
    if (profile) glUniform1f(gFastMaterialLocation, fqopaque::Options().fastMaterial ? 1.0f : 0.0f);
    gNativeLodOffsetActive = false;
    glDisable(GL_POLYGON_OFFSET_FILL);
    if (!alphaPass && !gQ1990NativeLodDrawLogged) {
        gQ1990NativeLodDrawLogged = true;
        Q6H_LOGI("Q20.23 NATIVE LOD DRAW: shapes=%zu triangles=%zu level32Shapes=%zu level16Shapes=%zu level8Shapes=%zu highShapes=%zu level4Loaded=%zu coarseTiles=%zu highBlocks=%zu playerCell=(%d,%d) hierarchy=16>8>4>detail refinement=no-holes treesDTL=deferred postApocalypse=deferred",
                 drawnShapes, drawnTriangles,
                 drawnLevel32, drawnLevel16, drawnLevel8, drawnHigh,
                 Q2013ProgressiveLodCountQ19(),
                 gQ2023CoarseTerrainTiles.size(),
                 gQ2023HighObjectBlocks.size(),
                 playerCellX, playerCellY);
    }
}

void SetFo3WaterSkyMvpQ2090(const float* skyMvp16) {
    if (!skyMvp16) {
        gWaterSkyMvpReadyQ2090 = false;
        return;
    }
    std::memcpy(gWaterSkyMvpQ2090, skyMvp16, 16u * sizeof(float));
    gWaterSkyMvpReadyQ2090 = true;
}

void Q2090MultiplyMatrix(const float a[16], const float b[16], float out[16]) {
    float result[16]{};
    for (int column = 0; column < 4; ++column) {
        for (int row = 0; row < 4; ++row) {
            float value = 0.0f;
            for (int k = 0; k < 4; ++k) {
                value += a[k * 4 + row] * b[column * 4 + k];
            }
            result[column * 4 + row] = value;
        }
    }
    std::memcpy(out, result, sizeof(result));
}

void Q2090BuildReflectionMatrix(float planeY, float out[16]) {
    // Column-vector OpenGL matrix for y' = 2h - y.
    const float reflection[16]{
        1.0f,  0.0f, 0.0f, 0.0f,
        0.0f, -1.0f, 0.0f, 0.0f,
        0.0f,  0.0f, 1.0f, 0.0f,
        0.0f, 2.0f * planeY, 0.0f, 1.0f
    };
    std::memcpy(out, reflection, sizeof(reflection));
}

bool Q2090EnsureReflectionTarget() {
    if (gWaterReflectionTargetReadyQ2090 &&
        gWaterReflectionFboQ2090 && gWaterReflectionColorQ2090 &&
        gWaterReflectionDepthQ2090) {
        return true;
    }

    if (!gWaterReflectionFboQ2090) glGenFramebuffers(1, &gWaterReflectionFboQ2090);
    if (!gWaterReflectionColorQ2090) glGenTextures(1, &gWaterReflectionColorQ2090);
    if (!gWaterReflectionDepthQ2090) glGenRenderbuffers(1, &gWaterReflectionDepthQ2090);

    GLint previousFbo = 0;
    GLint previousTexture = 0;
    GLint previousRenderbuffer = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFbo);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);
    glGetIntegerv(GL_RENDERBUFFER_BINDING, &previousRenderbuffer);

    glBindTexture(GL_TEXTURE_2D, gWaterReflectionColorQ2090);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    GLenum chosenFormat = GL_RGBA16F;
    glTexImage2D(GL_TEXTURE_2D, 0, chosenFormat,
                 Q2090_REFLECTION_SIZE, Q2090_REFLECTION_SIZE, 0,
                 GL_RGBA, GL_HALF_FLOAT, nullptr);

    glBindRenderbuffer(GL_RENDERBUFFER, gWaterReflectionDepthQ2090);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24,
                          Q2090_REFLECTION_SIZE, Q2090_REFLECTION_SIZE);

    glBindFramebuffer(GL_FRAMEBUFFER, gWaterReflectionFboQ2090);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, gWaterReflectionColorQ2090, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                              GL_RENDERBUFFER, gWaterReflectionDepthQ2090);

    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        chosenFormat = GL_RGBA8;
        glBindTexture(GL_TEXTURE_2D, gWaterReflectionColorQ2090);
        glTexImage2D(GL_TEXTURE_2D, 0, chosenFormat,
                     Q2090_REFLECTION_SIZE, Q2090_REFLECTION_SIZE, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glBindFramebuffer(GL_FRAMEBUFFER, gWaterReflectionFboQ2090);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D, gWaterReflectionColorQ2090, 0);
        status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    }

    gWaterReflectionHalfQ238=chosenFormat==GL_RGBA16F;
    gWaterReflectionTargetReadyQ2090 =
        status == GL_FRAMEBUFFER_COMPLETE;

    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(previousFbo));
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture));
    glBindRenderbuffer(GL_RENDERBUFFER, static_cast<GLuint>(previousRenderbuffer));

    if (!gWaterReflectionTargetLoggedQ2090) {
        gWaterReflectionTargetLoggedQ2090 = true;
        if (gWaterReflectionTargetReadyQ2090) {
            Q6H_LOGI("Q20.9 WATER MIRROR TARGET READY: size=512x512 color=%s depth=DEPTH_COMPONENT24 source=Quest-policy blur=pending",
                     chosenFormat == GL_RGBA16F ? "RGBA16F" : "RGBA8");
        } else {
            Q6H_LOGW("Q20.9 WATER MIRROR TARGET FAILED: size=512x512 status=0x%X fallback=WATER001-authored-reflection",
                     status);
        }
    }
    return gWaterReflectionTargetReadyQ2090;
}

bool Q2090AnyLoadedWaterAboveLand() {
    const auto& waters = GetFo3WaterCellsQ2070();
    if (waters.empty()) return false;
    const auto& terrain = GetFo3TerrainQ76();

    for (const Fo3WaterCellQ2070& water : waters) {
        const Fo3TerrainCellQ76* matchingLand = nullptr;
        for (const Fo3TerrainCellQ76& land : terrain) {
            if (land.cellFormId == water.cellFormId ||
                (land.gridX == water.gridX && land.gridY == water.gridY)) {
                matchingLand = &land;
                break;
            }
        }

        // A water CELL without local LAND can still expose water around
        // placed geometry, so do not suppress it merely because LAND is absent.
        if (!matchingLand || matchingLand->heights.empty()) return true;

        const float minLand =
            *std::min_element(matchingLand->heights.begin(),
                              matchingLand->heights.end());
        if (minLand < water.waterHeightGame) return true;
    }
    return false;
}

bool Q2090RenderWaterReflection(const float mainMvp[16],
                                float planeY,
                                float outReflectionMvp[16]) {
    const auto q2019ReflectionStarted =
        std::chrono::steady_clock::now();
    uint64_t q2019OpaqueUs = 0u;
    uint64_t q2019AlphaUs = 0u;
    uint64_t q2019EnvUs = 0u;
    uint64_t q2019LandUs = 0u;

    if (!mainMvp || !outReflectionMvp ||
        !gWaterSkyMvpReadyQ2090 ||
        !Q2090EnsureReflectionTarget()) {
        return false;
    }

    if (gStereoMvpReady) mainMvp = gStereoReflectionMvp;
    const float* reflectionEye = gStereoMvpReady ? gStereoReflectionEye : gFo3EyePosition;

    // Above-water WATER000 only. Underwater optics are a distinct renderer
    // state and remain a later milestone.
    if (reflectionEye[1] <= planeY + 0.001f) return false;

    static uint64_t cachedFrame = ~uint64_t{0};
    static uint32_t cachedCell = 0;
    static GLuint cachedTarget = 0;
    static const GpuObject* cachedStorage = nullptr;
    static uint64_t cachedVisualRevision = 0, cachedLightRevision = 0;
    static size_t cachedObjectCount = 0;
    static float cachedPlane = 0, cachedMain[16]{}, cachedReflection[16]{};
    static float cachedEye[3]{};
    float matrixDelta = 0, eyeDelta = 0;
    for (int i=0;i<16;++i) matrixDelta = std::max(matrixDelta, std::fabs(mainMvp[i]-cachedMain[i]));
    for (int i=0;i<3;++i) eyeDelta = std::max(eyeDelta, std::fabs(reflectionEye[i]-cachedEye[i]));
    if (questrender::ReuseReflection(gStereoFrame, cachedFrame,
            cachedCell == gCurrentCellFormId && cachedTarget == gWaterReflectionColorQ2090 &&
            cachedStorage == gObjects.data() && cachedObjectCount == gObjects.size() &&
            cachedVisualRevision != 0 && cachedVisualRevision == gFo3VisualPublication.Revision() &&
            cachedLightRevision != 0 && cachedLightRevision == gFo3LightPublication.Revision(),
            planeY-cachedPlane, matrixDelta, eyeDelta)) {
        std::copy(cachedReflection, cachedReflection+16, outReflectionMvp);
        return true;
    }

    fqperf::GpuScope gpuReflection(fqperf::GpuReflection);
    if(fqperf::capture.recording)++fqperf::capture.current.reflectionPasses;
    float reflection[16]{};
    Q2090BuildReflectionMatrix(planeY, reflection);
    Q2090MultiplyMatrix(mainMvp, reflection, outReflectionMvp);

    float skyFlip[16]{
        1.0f,  0.0f, 0.0f, 0.0f,
        0.0f, -1.0f, 0.0f, 0.0f,
        0.0f,  0.0f, 1.0f, 0.0f,
        0.0f,  0.0f, 0.0f, 1.0f
    };
    float reflectedSkyMvp[16]{};
    Q2090MultiplyMatrix(gStereoMvpReady ? gStereoReflectionSkyMvp : gWaterSkyMvpQ2090, skyFlip, reflectedSkyMvp);

    GLint previousFbo = 0;
    GLint previousViewport[4]{};
    GLint previousProgram = 0;
    GLint previousVao = 0;
    GLint previousDepthFunc = GL_LESS;
    GLint previousBlendSrcRgb = GL_ONE, previousBlendDstRgb = GL_ZERO;
    GLint previousBlendSrcAlpha = GL_ONE, previousBlendDstAlpha = GL_ZERO;
    GLfloat previousClearColor[4]{};
    GLboolean previousDepthMask = GL_TRUE;
    const GLboolean depthWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    const GLboolean blendWasEnabled = glIsEnabled(GL_BLEND);
    const GLboolean cullWasEnabled = glIsEnabled(GL_CULL_FACE);
    const GLboolean offsetWasEnabled = glIsEnabled(GL_POLYGON_OFFSET_FILL);
    GLint previousFront=GL_CCW, previousCull=GL_BACK;
    GLfloat previousOffsetFactor=0, previousOffsetUnits=0;
    glGetIntegerv(GL_FRONT_FACE, &previousFront);
    glGetIntegerv(GL_CULL_FACE_MODE, &previousCull);
    glGetFloatv(GL_POLYGON_OFFSET_FACTOR, &previousOffsetFactor);
    glGetFloatv(GL_POLYGON_OFFSET_UNITS, &previousOffsetUnits);
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFbo);
    glGetIntegerv(GL_VIEWPORT, previousViewport);
    glGetIntegerv(GL_CURRENT_PROGRAM, &previousProgram);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &previousVao);
    glGetIntegerv(GL_DEPTH_FUNC, &previousDepthFunc);
    glGetBooleanv(GL_DEPTH_WRITEMASK, &previousDepthMask);
    glGetIntegerv(GL_BLEND_SRC_RGB, &previousBlendSrcRgb);
    glGetIntegerv(GL_BLEND_DST_RGB, &previousBlendDstRgb);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &previousBlendSrcAlpha);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &previousBlendDstAlpha);
    glGetFloatv(GL_COLOR_CLEAR_VALUE, previousClearColor);

    const float originalEye[3]{
        gFo3EyePosition[0],
        gFo3EyePosition[1],
        gFo3EyePosition[2]
    };
    const float mirroredEye[3]{
        reflectionEye[0],
        2.0f * planeY - reflectionEye[1],
        reflectionEye[2]
    };

    glBindFramebuffer(GL_FRAMEBUFFER, gWaterReflectionFboQ2090);
    glViewport(0, 0, Q2090_REFLECTION_SIZE, Q2090_REFLECTION_SIZE);

    const Fo3Environment& env = GetFo3RenderEnvironment();
    if (env.valid) {
        glClearColor(env.horizon[0], env.horizon[1], env.horizon[2], 1.0f);
    } else {
        glClearColor(0.18f, 0.18f, 0.14f, 1.0f);
    }
    glDepthMask(GL_TRUE);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    gWaterReflectionPassQ2090 = true;
    gWaterReflectionPlaneYQ2090 = planeY;
    gFo3EyePosition[0] = mirroredEye[0];
    gFo3EyePosition[1] = mirroredEye[1];
    gFo3EyePosition[2] = mirroredEye[2];

    // PC sky is a direction-space background, so reflect only Y direction;
    // the water-plane translation belongs to world geometry, not the dome.
    RenderFo3PcSky(reflectedSkyMvp);

    glUseProgram(gProgram);
    glUniformMatrix4fv(gMvpLocation, 1, GL_FALSE, outReflectionMvp);
    if (gWaterReflectionClipEnabledLocationQ2090 >= 0) {
        glUniform1f(gWaterReflectionClipEnabledLocationQ2090, 1.0f);
    }
    if (gWaterReflectionPlaneYLocationQ2090 >= 0) {
        glUniform1f(gWaterReflectionPlaneYLocationQ2090, planeY);
    }
    if (gEyePositionLocationQ1010 >= 0)
        glUniform3fv(gEyePositionLocationQ1010, 1, mirroredEye);
    if (gEyePositionVertexLocationQ1630 >= 0)
        glUniform3fv(gEyePositionVertexLocationQ1630, 1, mirroredEye);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    // Q20.20: Q20.19 correctly instanced the mirror, but DrawSceneObject still
    // bypassed Q20.15 culling whenever gWaterReflectionPassQ2090 was true.
    // Install the reflected MVP as a nested frustum so native LOD, detailed
    // statics, alpha and environment passes only submit geometry the mirror
    // camera can actually see.
    Q2015FrustumCullScope q2020ReflectionFrustum(outReflectionMvp, 0.1f);

    const auto q2019ReflectionOpaqueStarted =
        std::chrono::steady_clock::now();
    const GLboolean q2021ReflectionA2cWas =
        glIsEnabled(GL_SAMPLE_ALPHA_TO_COVERAGE);
    if (q2060MsaaActive && q2060MsaaSamples > 1)
        glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    Q1990RenderNativeLod(false);
    // Q20.19: the planar mirror previously bypassed Q20.17 and submitted every
    // opaque detailed object one-by-one. Reuse the exact same shared-geometry
    // instancing path as the main eye. DrawSceneObject already flips winding
    // while gWaterReflectionPassQ2090 is true, so reflection semantics remain
    // unchanged while repeated STAT/SCOL/TREE geometry collapses to batches.
    Q2017RenderOpaqueDetailedInstanced();
    if (!q2021ReflectionA2cWas)
        glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    q2019OpaqueUs = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() -
            q2019ReflectionOpaqueStarted).count());

    const auto q2019ReflectionAlphaStarted =
        std::chrono::steady_clock::now();
    glEnable(GL_BLEND);
    Q1990RenderNativeLod(true);
    for (const GpuObject* alpha : gAlphaFrameOrder) {
        const GpuObject& object = *alpha;
        if (!Q2017ReflectionUseful(object) || !Q2015AabbVisible(object)) continue;
        if (object.zBufferTestQ1200) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
        glDepthMask(object.zBufferWriteQ1200 ? GL_TRUE : GL_FALSE);
        glBlendFunc(Q1150BlendFactor(object.alphaSourceBlend, true),
                    Q1150BlendFactor(object.alphaDestBlend, false));
        DrawSceneObject(object);
    }

    q2019AlphaUs = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() -
            q2019ReflectionAlphaStarted).count());

    const auto q2019ReflectionEnvStarted =
        std::chrono::steady_clock::now();
    // Keep authored water Fresnel/cubemap optics in the water shader, but
    // omit a secondary additive material-highlight pass inside the mirror.
    q2019EnvUs = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() -
            q2019ReflectionEnvStarted).count());

    const auto q2019ReflectionLandStarted =
        std::chrono::steady_clock::now();
    // LAND uses its own program, so arm the same water-plane clip there.
    SetFo3TerrainWaterReflectionClipQ2090(true, planeY);
    SetFo3TerrainColorFormatQ238(gWaterReflectionHalfQ238);
    {fqperf::GpuScope gpuTerrain(fqperf::GpuMirrorTerrain); RenderFo3CollisionOverlay(outReflectionMvp);}
    SetFo3TerrainWaterReflectionClipQ2090(false, planeY);
    q2019LandUs = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() -
            q2019ReflectionLandStarted).count());

    // Restore main-eye global/uniform state before the WATER000 draw.
    gFo3EyePosition[0] = originalEye[0];
    gFo3EyePosition[1] = originalEye[1];
    gFo3EyePosition[2] = originalEye[2];
    glUseProgram(gProgram);
    if (gWaterReflectionClipEnabledLocationQ2090 >= 0)
        glUniform1f(gWaterReflectionClipEnabledLocationQ2090, 0.0f);
    if (gEyePositionLocationQ1010 >= 0)
        glUniform3fv(gEyePositionLocationQ1010, 1, originalEye);
    if (gEyePositionVertexLocationQ1630 >= 0)
        glUniform3fv(gEyePositionVertexLocationQ1630, 1, originalEye);
    // The mirror depth buffer is never sampled or submitted.
    const GLenum transientDepth=GL_DEPTH_ATTACHMENT;
    glInvalidateFramebuffer(GL_FRAMEBUFFER,1,&transientDepth);
    gWaterReflectionPassQ2090 = false;

    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(previousFbo));
    glViewport(previousViewport[0], previousViewport[1],
               previousViewport[2], previousViewport[3]);
    glClearColor(previousClearColor[0], previousClearColor[1],
                 previousClearColor[2], previousClearColor[3]);
    glDepthFunc(static_cast<GLenum>(previousDepthFunc));
    glDepthMask(previousDepthMask);
    glBlendFuncSeparate(static_cast<GLenum>(previousBlendSrcRgb),
                        static_cast<GLenum>(previousBlendDstRgb),
                        static_cast<GLenum>(previousBlendSrcAlpha),
                        static_cast<GLenum>(previousBlendDstAlpha));
    if (depthWasEnabled) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
    if (blendWasEnabled) glEnable(GL_BLEND); else glDisable(GL_BLEND);
    if (cullWasEnabled) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
    glFrontFace(static_cast<GLenum>(previousFront));
    glCullFace(static_cast<GLenum>(previousCull));
    glPolygonOffset(previousOffsetFactor, previousOffsetUnits);
    if(offsetWasEnabled) glEnable(GL_POLYGON_OFFSET_FILL); else glDisable(GL_POLYGON_OFFSET_FILL);
    glBindVertexArray(static_cast<GLuint>(previousVao));
    glUseProgram(static_cast<GLuint>(previousProgram));

    ++gWaterReflectionFramesQ2090;
    const uint64_t q2019ReflectionTotalUs = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() -
            q2019ReflectionStarted).count());
    if (gWaterReflectionFramesQ2090 == 1u ||
        (gWaterReflectionFramesQ2090 % 120u) == 0u ||
        q2019ReflectionTotalUs >= 35000u) {
        Q6H_LOGI("Q20.19 WATER REFLECTION PHASES: totalUs=%llu opaqueUs=%llu alphaUs=%llu envUs=%llu landUs=%llu objects=%zu sharedMeshes=%zu target=512x512 instancedOpaque=1",
                 static_cast<unsigned long long>(q2019ReflectionTotalUs),
                 static_cast<unsigned long long>(q2019OpaqueUs),
                 static_cast<unsigned long long>(q2019AlphaUs),
                 static_cast<unsigned long long>(q2019EnvUs),
                 static_cast<unsigned long long>(q2019LandUs),
                 gObjects.size(), gQ2017SharedGeometry.size());
    }
    if (gWaterReflectionFramesQ2090 == 1u ||
        (gWaterReflectionFramesQ2090 % 600u) == 0u) {
        Q6H_LOGI("Q20.9 WATER MIRROR DRAW: frame=%llu planeY=%.5f eyeMain=(%.4f %.4f %.4f) eyeMirror=(%.4f %.4f %.4f) size=512x512 sky=PC-Q16.6 statics=%zu LAND=1 environmentPass=%d belowPlaneClip=1 stereoShared=1 blur=pending",
                 static_cast<unsigned long long>(gWaterReflectionFramesQ2090),
                 planeY,
                 originalEye[0], originalEye[1], originalEye[2],
                 mirroredEye[0], mirroredEye[1], mirroredEye[2],
                 gObjects.size(),
                 0);
    }
    cachedFrame = gStereoFrame; cachedCell = gCurrentCellFormId; cachedPlane = planeY;
    cachedTarget = gWaterReflectionColorQ2090;
    cachedStorage = gObjects.data(); cachedObjectCount = gObjects.size();
    cachedVisualRevision = gFo3VisualPublication.Revision();
    cachedLightRevision = gFo3LightPublication.Revision();
    std::copy(mainMvp, mainMvp+16, cachedMain);
    std::copy(outReflectionMvp, outReflectionMvp+16, cachedReflection);
    std::copy(reflectionEye, reflectionEye+3, cachedEye);
    return true;
}

struct Q1970RenderStallScopeQ19 {
    std::chrono::steady_clock::time_point started =
        std::chrono::steady_clock::now();
    ~Q1970RenderStallScopeQ19() {
        const uint64_t us = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() - started).count());
        if (us >= 50000u) {
            Q6H_LOGW("Q19.7 RENDER STALL: renderUs=%llu thresholdUs=50000 sceneObjects=%zu lodBlocks=%zu",
                     static_cast<unsigned long long>(us),
                     gObjects.size(), gQ1990NativeLodBlocks.size());
        }
    }
};


bool Q210EndsWithInsensitive(std::string value, std::string suffix) {
    for (char& ch : value) {
        if (ch == '/') ch = '\\';
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    for (char& ch : suffix) {
        if (ch == '/') ch = '\\';
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return value.size() >= suffix.size() &&
        value.compare(value.size() - suffix.size(), suffix.size(), suffix) == 0;
}


Vec3 Q211Add(Vec3 a, Vec3 b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}
Vec3 Q211Sub(Vec3 a, Vec3 b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
Vec3 Q211Mul(Vec3 v, float s) {
    return {v.x * s, v.y * s, v.z * s};
}
float Q211Dot(Vec3 a, Vec3 b) {
    return a.x*b.x + a.y*b.y + a.z*b.z;
}
Vec3 Q211Cross(Vec3 a, Vec3 b) {
    return {
        a.y*b.z - a.z*b.y,
        a.z*b.x - a.x*b.z,
        a.x*b.y - a.y*b.x
    };
}
float Q211Length(Vec3 v) {
    return std::sqrt(std::max(0.0f, Q211Dot(v, v)));
}
Vec3 Q211NormalizeSafe(Vec3 v, Vec3 fallback = {1.0f, 0.0f, 0.0f}) {
    const float len = Q211Length(v);
    return len > 1.0e-6f ? Q211Mul(v, 1.0f / len) : fallback;
}

bool Q220IsLooseRecordType(const std::string& type) {
    return type == "MISC" ||
           type == "WEAP" ||
           type == "ARMO" ||
           type == "AMMO" ||
           type == "ALCH" ||
           type == "BOOK" ||
           type == "KEYM" ||
           type == "INGR" ||
           type == "NOTE";
}

void Q220Identity(float out[16]) {
    std::fill(out, out + 16, 0.0f);
    out[0] = out[5] = out[10] = out[15] = 1.0f;
}

void Q220MulMat4(const float a[16], const float b[16], float out[16]) {
    float r[16]{};
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
            r[col*4 + row] =
                a[0*4 + row] * b[col*4 + 0] +
                a[1*4 + row] * b[col*4 + 1] +
                a[2*4 + row] * b[col*4 + 2] +
                a[3*4 + row] * b[col*4 + 3];
        }
    }
    std::copy(r, r + 16, out);
}

Vec3 Q220TransformPoint(const float m[16], Vec3 p) {
    return {
        m[0]*p.x + m[4]*p.y + m[8]*p.z + m[12],
        m[1]*p.x + m[5]*p.y + m[9]*p.z + m[13],
        m[2]*p.x + m[6]*p.y + m[10]*p.z + m[14]
    };
}

void Q220ControllerDeltaMatrix(
        Vec3 startPos, const float startQ[4],
        Vec3 currentPos, const float currentQ[4],
        float out[16]) {
    const float sx = -startQ[0], sy = -startQ[1],
                sz = -startQ[2], sw = startQ[3];
    const float cx = currentQ[0], cy = currentQ[1],
                cz = currentQ[2], cw = currentQ[3];

    float x = cw*sx + cx*sw + cy*sz - cz*sy;
    float y = cw*sy - cx*sz + cy*sw + cz*sx;
    float z = cw*sz + cx*sy - cy*sx + cz*sw;
    float w = cw*sw - cx*sx - cy*sy - cz*sz;
    const float len = std::sqrt(x*x + y*y + z*z + w*w);
    if (len > 1.0e-6f) {
        x /= len; y /= len; z /= len; w /= len;
    } else {
        x = y = z = 0.0f; w = 1.0f;
    }

    Q220Identity(out);
    out[0] = 1.0f - 2.0f*(y*y + z*z);
    out[1] = 2.0f*(x*y + z*w);
    out[2] = 2.0f*(x*z - y*w);
    out[4] = 2.0f*(x*y - z*w);
    out[5] = 1.0f - 2.0f*(x*x + z*z);
    out[6] = 2.0f*(y*z + x*w);
    out[8] = 2.0f*(x*z + y*w);
    out[9] = 2.0f*(y*z - x*w);
    out[10] = 1.0f - 2.0f*(x*x + y*y);

    const Vec3 rotatedStart{
        out[0]*startPos.x + out[4]*startPos.y + out[8]*startPos.z,
        out[1]*startPos.x + out[5]*startPos.y + out[9]*startPos.z,
        out[2]*startPos.x + out[6]*startPos.y + out[10]*startPos.z};
    out[12] = currentPos.x - rotatedStart.x;
    out[13] = currentPos.y - rotatedStart.y;
    out[14] = currentPos.z - rotatedStart.z;
}

struct Q223DynamicBody {
    uint32_t refFormId = 0u;
    bool initialized = false;
    bool held = false;
    bool dynamic = false;
    Vec3 authoredCenter{};
    float collisionRadius = 0.0f;
    Vec3 collisionHalfExtents{};
    bool sleeping = false;
    float sleepTimer = 0.0f;
    int motionSamples = 0;
    Vec3 linearVelocity{};
    Vec3 angularVelocity{};
    Vec3 lastPalm{};
    float lastPalmQuat[4]{0,0,0,1};
    Vec3 sampledLinearVelocity{};
    Vec3 sampledAngularVelocity{};
    std::chrono::steady_clock::time_point lastPalmSample{};
    std::chrono::steady_clock::time_point lastPhysicsStep{};
    uint64_t publishedRevision=UINT64_MAX;
    uint64_t residentRevision=UINT64_MAX;
    fo3rigid::M publishedPose{};
    std::string modelPath;
};

std::unordered_map<uint32_t, Q223DynamicBody> gQ223DynamicBodies;
#include "physics/fo3-destruction-runtime.inc"
void RetireFo3LooseBody(uint32_t reference){fo3rigid::Live().Remove(reference);gQ223DynamicBodies.erase(reference);}

struct Q220GrabState {
    bool active = false;
    uint32_t refFormId = 0u;
    fo3shoulder::MouthHold mouth;
    Vec3 startPalm{},startTracked{};
    float startQuat[4]{0,0,0,1};
    float baseTransform[16]{
        1,0,0,0,
        0,1,0,0,
        0,0,1,0,
        0,0,0,1
    };
    float previousGrip = 0.0f;
    double grabUntil=-1;
};

Q220GrabState gQ220Grab[2];
std::array<fo3shoulder::Gesture,2> gShoulderGesture;
fo3shoulder::Zone gLeftShoulderZone;
bool gGripButtonActive[2]{},gGripPositionTracked[2]{};
fo3shoulder::Zone gShoulderZone;
bool gShoulderFocused=false;


void Q220ResetGrabState() {
    gShoulderGesture={};
    gLeftShoulderZone.ready=gShoulderZone.ready=false;
    gQ220Grab[0] = {};
    gQ220Grab[1] = {};
    gQ223DynamicBodies.clear();
    fo3wreck::Clear();
    fo3rigid::Live().ClearBodies();
}

void Q220SetRefTransform(uint32_t refFormId, const float transform[16]) {
    for (GpuObject& object : gObjects) {
        if (!object.fragmentId && object.q220LooseObject &&
            object.refFormId == refFormId) {
            std::copy(transform, transform + 16,
                      object.q220DynamicTransform);
        }
    }
}

struct Q223BodyGeometry {
    Vec3 minimum{1e30f,1e30f,1e30f},maximum{-1e30f,-1e30f,-1e30f};
    const GpuObject* source=nullptr;
    const GpuObject* firstLoose=nullptr;
    const GpuObject* model=nullptr;
    void Include(const GpuObject& object){
        if(!source&&object.rigidBody)source=&object;
        if(!object.q220LooseObject)return;
        if(!firstLoose)firstLoose=&object;
        if(!model&&!object.modelPath.empty())model=&object;
        minimum.x=std::min(minimum.x,object.minX);maximum.x=std::max(maximum.x,object.maxX);
        minimum.y=std::min(minimum.y,object.minY);maximum.y=std::max(maximum.y,object.maxY);
        minimum.z=std::min(minimum.z,object.minZ);maximum.z=std::max(maximum.z,object.maxZ);
    }
};
Q223DynamicBody* Q223CreateBody(uint32_t refFormId,const Q223BodyGeometry& geometry){
    const auto* source=geometry.source;
    if(!source||!geometry.model)return nullptr;
    const auto& minimum=geometry.minimum;const auto& maximum=geometry.maximum;
    Q223DynamicBody body;body.refFormId=refFormId;body.initialized=true;
    body.authoredCenter=source->rigidCenter;body.modelPath=geometry.model->modelPath;
    auto initial=fo3rigid::Identity();initial[12]=body.authoredCenter.x;initial[13]=body.authoredCenter.y;initial[14]=body.authoredCenter.z;
    const auto* transform=geometry.firstLoose->q220DynamicTransform;
    float current[16];Q220MulMat4(transform,initial.data(),current);
    fo3rigid::M pose;std::copy(current,current+16,pose.begin());
    if(!fo3rigid::Live().Add(refFormId,source->rigidBody->asset,pose,source->baseRecordType=="MSTT"))return nullptr;

    body.collisionHalfExtents={(maximum.x-minimum.x)*.5f,(maximum.y-minimum.y)*.5f,(maximum.z-minimum.z)*.5f};
    body.collisionRadius=Q211Length(body.collisionHalfExtents);
    auto inserted =
        gQ223DynamicBodies.emplace(refFormId, std::move(body));
    return &inserted.first->second;
}

Q223DynamicBody* Q223EnsureDynamicBody(uint32_t refFormId){
    const auto existing=gQ223DynamicBodies.find(refFormId);
    if(existing!=gQ223DynamicBodies.end())return &existing->second;
    Q223BodyGeometry geometry;
    for(const auto& object:gObjects)if(!object.fragmentId&&object.refFormId==refFormId)geometry.Include(object);
    return Q223CreateBody(refFormId,geometry);
}

void Q223SampleHeldMotion(
        Q223DynamicBody& body,
        Vec3 palm,
        const float quat[4]) {
    const auto now = Fo3GameplayNow();
    if (body.lastPalmSample.time_since_epoch().count() != 0) {
        const float dt =
            std::chrono::duration<float>(
                now - body.lastPalmSample).count();
        if (dt >= 0.001f && dt <= 0.050f) {
            const Vec3 instantLinear =
                Q211Mul(
                    Q211Sub(palm, body.lastPalm),
                    1.0f / dt);
            if (body.motionSamples == 0) {
                body.sampledLinearVelocity = instantLinear;
            } else {
                body.sampledLinearVelocity =
                    Q211Add(
                        Q211Mul(body.sampledLinearVelocity,0.60f),
                        Q211Mul(instantLinear,0.40f));
            }

            const float sx = -body.lastPalmQuat[0];
            const float sy = -body.lastPalmQuat[1];
            const float sz = -body.lastPalmQuat[2];
            const float sw =  body.lastPalmQuat[3];
            const float cx = quat[0], cy = quat[1],
                        cz = quat[2], cw = quat[3];
            float qx = cw*sx + cx*sw + cy*sz - cz*sy;
            float qy = cw*sy - cx*sz + cy*sw + cz*sx;
            float qz = cw*sz + cx*sy - cy*sx + cz*sw;
            float qw = cw*sw - cx*sx - cy*sy - cz*sz;

            const float qlen =
                std::sqrt(
                    qx*qx + qy*qy + qz*qz + qw*qw);
            if (qlen > 1.0e-6f) {
                qx /= qlen; qy /= qlen;
                qz /= qlen; qw /= qlen;
            }
            if (qw < 0.0f) {
                qx = -qx; qy = -qy;
                qz = -qz; qw = -qw;
            }
            qw = std::clamp(qw, -1.0f, 1.0f);
            const float angle = 2.0f * std::acos(qw);
            const float sinHalf =
                std::sqrt(
                    std::max(0.0f, 1.0f - qw*qw));
            if (angle > 1.0e-5f &&
                sinHalf > 1.0e-5f) {
                const Vec3 axis{
                    qx / sinHalf,
                    qy / sinHalf,
                    qz / sinHalf};
                const Vec3 instantAngular =
                    Q211Mul(axis, angle / dt);
                if (body.motionSamples == 0) {
                    body.sampledAngularVelocity = instantAngular;
                } else {
                    body.sampledAngularVelocity =
                        Q211Add(
                            Q211Mul(body.sampledAngularVelocity,0.60f),
                            Q211Mul(instantAngular,0.40f));
                }
            } else if (body.motionSamples == 0) {
                body.sampledAngularVelocity = {};
            }
            ++body.motionSamples;
        }
    }

    body.lastPalm = palm;
    std::copy(quat, quat + 4, body.lastPalmQuat);
    body.lastPalmSample = now;
}

void Q223BuildMotionDelta(
        Vec3 currentCenter,
        Vec3 desiredCenter,
        Vec3 angularVelocity,
        float dt,
        float out[16]) {
    Q220Identity(out);

    const float omega = Q211Length(angularVelocity);
    if (omega > 1.0e-5f) {
        const Vec3 axis =
            Q211Mul(angularVelocity, 1.0f / omega);
        const float angle = omega * dt;
        const float c = std::cos(angle);
        const float s = std::sin(angle);
        const float t = 1.0f - c;
        const float x = axis.x, y = axis.y, z = axis.z;

        out[0] = t*x*x + c;
        out[1] = t*x*y + s*z;
        out[2] = t*x*z - s*y;
        out[4] = t*x*y - s*z;
        out[5] = t*y*y + c;
        out[6] = t*y*z + s*x;
        out[8] = t*x*z + s*y;
        out[9] = t*y*z - s*x;
        out[10] = t*z*z + c;
    }

    const Vec3 rotatedCenter{
        out[0]*currentCenter.x +
            out[4]*currentCenter.y +
            out[8]*currentCenter.z,
        out[1]*currentCenter.x +
            out[5]*currentCenter.y +
            out[9]*currentCenter.z,
        out[2]*currentCenter.x +
            out[6]*currentCenter.y +
            out[10]*currentCenter.z};
    out[12] = desiredCenter.x - rotatedCenter.x;
    out[13] = desiredCenter.y - rotatedCenter.y;
    out[14] = desiredCenter.z - rotatedCenter.z;
}

void Q223AdvanceDynamicBodies() {
    FQ_PERF_SCOPE(RigidWorldUpdate);
    static auto previous=Fo3GameplayNow();const auto now=Fo3GameplayNow();
    const float seconds=std::chrono::duration<float>(now-previous).count();previous=now;
    {
        FQ_PERF_SCOPE(RigidSync);
        SynchronizeFo3RigidWorld(gQ210Head[0],gQ210Head[2]);
    }
    auto& world=fo3rigid::Live();
    // Let new placements settle once collision is ready. Spread body creation
    // across frames and keep exterior admission near the streamed collision.
    static auto nextPropScan=now;
    if(now>=nextPropScan&&IsFo3PlayerCollisionReadyQ6G()){
        nextPropScan=now+std::chrono::milliseconds(150);
        unsigned added=0;
        for(const auto& o:gObjects){
            if(o.fragmentId||!o.q220LooseObject||!o.rigidBody||world.Has(o.refFormId)||
               Fo3WorldReferenceHidden(o.refFormId))continue;
            const auto& c=o.rigidCenter;
            if(gExteriorWorldspaceQ1890&&std::hypot(c.x-gQ210Head[0],c.y-gQ210Head[1],c.z-gQ210Head[2])>5.f)continue;
            if(Q223EnsureDynamicBody(o.refFormId)&&++added==2)break;
        }
    }
    for(auto i=gQ223DynamicBodies.begin();i!=gQ223DynamicBodies.end();){
        const auto revision=gFo3VisualPublication.Revision();
        const bool resident=i->second.residentRevision==revision||
            std::any_of(gObjects.begin(),gObjects.end(),[&](const GpuObject& o){return !o.fragmentId&&o.q220LooseObject&&o.refFormId==i->first;});
        i->second.residentRevision=revision;
        if(!resident||Fo3WorldReferenceHidden(i->first)){world.Remove(i->first);i=gQ223DynamicBodies.erase(i);}else ++i;
    }
    // Existing loose grips receive this frame's raw tracking target before
    // the shared step; late grab/release processing must not add a frame of lag.
    for(int hand=0;hand<2;++hand){
        const auto& grab=gQ220Grab[hand];
        if(!grab.active||!gWeaponPalmValid[hand]||world.Held(hand)!=grab.refFormId)continue;
        const float* tracked=hand==0?gQ210LeftHand:gQ210RightHand;
        const float* quat=hand==0?gQ218LeftHandQuat:gQ218RightHandQuat;
        float delta[16];Q220ControllerDeltaMatrix(grab.startTracked,grab.startQuat,{tracked[0],tracked[1],tracked[2]},quat,delta);
        const auto point=Q220TransformPoint(delta,grab.startPalm);
        auto palm=fo3rigid::Identity();const float identityQ[4]{0,0,0,1};
        Q220ControllerDeltaMatrix({},identityQ,point,quat,palm.data());world.Target(hand,palm);
    }
    {
        FQ_PERF_SCOPE(RagdollUpdate);
        fo3wreck::Prepare();
        if(IsFo3PlayerCollisionReadyQ6G())Q230PrepareRagdolls();
    }
    {
        FQ_PERF_SCOPE(RigidStep);
        world.Step(seconds);
    }
    {
        FQ_PERF_SCOPE(RagdollUpdate);
        Q230CaptureRagdolls();
        fo3wreck::Update();
    }
    for(auto& entry:gQ223DynamicBodies){
        auto& body=entry.second;fo3rigid::M pose;fo3rigid::V linear,angular;
        if(!world.Pose(entry.first,pose,&linear,&angular))continue;
        if(body.publishedRevision==gFo3VisualPublication.Revision()&&body.publishedPose==pose)continue;
        body.publishedRevision=gFo3VisualPublication.Revision();
        body.publishedPose=pose;
        body.linearVelocity={linear[0],linear[1],linear[2]};body.angularVelocity={angular[0],angular[1],angular[2]};
        auto inverse=fo3rigid::Identity();inverse[12]=-body.authoredCenter.x;inverse[13]=-body.authoredCenter.y;inverse[14]=-body.authoredCenter.z;
        float transform[16];Q220MulMat4(pose.data(),inverse.data(),transform);Q220SetRefTransform(entry.first,transform);
    }
}

bool Q220FindNearestLooseRef(
        Vec3 hand,
        uint32_t& outRef,
        Vec3& outCenter,
        float& outSurfaceDistance) {
    struct Aggregate {
        Vec3 minimum{1e30f,1e30f,1e30f};
        Vec3 maximum{-1e30f,-1e30f,-1e30f};
        const float* transform = nullptr;
    };
    std::unordered_map<uint32_t, Aggregate> refs;
    for (const GpuObject& object : gObjects) {
        if (object.fragmentId || !object.q220LooseObject ||
            (Fo3WorldReferenceHidden(object.refFormId)) ||
            object.refFormId == 0u) continue;
        Aggregate& a = refs[object.refFormId];
        a.minimum.x = std::min(a.minimum.x, object.minX);
        a.minimum.y = std::min(a.minimum.y, object.minY);
        a.minimum.z = std::min(a.minimum.z, object.minZ);
        a.maximum.x = std::max(a.maximum.x, object.maxX);
        a.maximum.y = std::max(a.maximum.y, object.maxY);
        a.maximum.z = std::max(a.maximum.z, object.maxZ);
        if (!a.transform)
            a.transform = object.q220DynamicTransform;
    }

    constexpr float Q220_GRAB_REACH = 0.10f;
    bool found=false;float best=Q220_GRAB_REACH;
    for(const auto& entry:refs){
        const auto& bounds=entry.second;const Vec3 original{(bounds.minimum.x+bounds.maximum.x)*.5f,(bounds.minimum.y+bounds.maximum.y)*.5f,(bounds.minimum.z+bounds.maximum.z)*.5f};
        const auto c=Q220TransformPoint(bounds.transform,original);
        const Vec3 half{(bounds.maximum.x-bounds.minimum.x)*.5f,(bounds.maximum.y-bounds.minimum.y)*.5f,(bounds.maximum.z-bounds.minimum.z)*.5f};
        if(Q211Length(Q211Sub(hand,c))>Q211Length(half)+Q220_GRAB_REACH)continue;
        fo3rigid::V point,normal;float distance;bool selected=false;
        if(fo3rigid::Live().Has(entry.first))selected=fo3rigid::Live().Closest(entry.first,{hand.x,hand.y,hand.z},point,normal,distance);
        else for(const auto& object:gObjects)if(object.refFormId==entry.first&&object.rigidBody){
            auto initial=fo3rigid::Identity();initial[12]=object.rigidCenter.x;initial[13]=object.rigidCenter.y;initial[14]=object.rigidCenter.z;
            fo3rigid::M current;Q220MulMat4(object.q220DynamicTransform,initial.data(),current.data());
            selected=fo3rigid::Surface(object.rigidBody->asset,current,{hand.x,hand.y,hand.z},point,normal,distance);break;
        }
        if(!selected)continue;
        if(distance<-.02f||distance>best)continue;
        if(HasFo3InteractionOccluder(hand.x,hand.y,hand.z,point[0]-hand.x,point[1]-hand.y,point[2]-hand.z,1,entry.first))continue;
        best=distance;outRef=entry.first;outCenter={point[0],point[1],point[2]};outSurfaceDistance=distance;found=true;
    }
    return found;
}

void Q220UpdateLooseGrab(
        int handIndex,
        bool handValid,
        Vec3 hand,
        const float quat[4],
        float grip,bool allowGestures=true) {
    auto& gesture=gShoulderGesture[handIndex];
    Q220GrabState& state = gQ220Grab[handIndex];
    const Vec3 tracked=handIndex==0?Vec3{gQ210LeftHand[0],gQ210LeftHand[1],gQ210LeftHand[2]}:Vec3{gQ210RightHand[0],gQ210RightHand[1],gQ210RightHand[2]};
    if(state.active){float delta[16];Q220ControllerDeltaMatrix(state.startTracked,state.startQuat,tracked,quat,delta);hand=Q220TransformPoint(delta,state.startPalm);}
    constexpr float PRESS = 0.65f;
    constexpr float RELEASE = 0.25f;

    // Retirement is independent of tracking: an unloaded/collected held REFR
    // must not stay latched merely because its controller is currently lost.
    if(state.active) {
        const auto ref=state.refFormId;
        const bool resident=std::any_of(gObjects.begin(),gObjects.end(),[&](const GpuObject& o){return o.q220LooseObject && o.refFormId==ref;});
        if(!resident || (Fo3WorldReferenceHidden(ref))) {
            fo3rigid::Live().Remove(ref);gQ223DynamicBodies.erase(ref);state={};
            gesture.Reset();
            return;
        }
    }
    if(Fo3LockpickInputBlocked()){state.grabUntil=-1;state.previousGrip=grip;return;}
    if (Fo3DialogueFocus()&&!state.active){state.grabUntil=-1;state.previousGrip=grip;return;}
    if (!handValid && !state.active) {
        state.grabUntil=-1;
        gesture.Reset();
        state.previousGrip = grip;
        return;
    }

    const double grabTime=std::chrono::duration<double>(Fo3GameplayNow().time_since_epoch()).count();
    if(grip<PRESS)state.grabUntil=-1;
    if(!state.active&&state.previousGrip<PRESS&&grip>=PRESS)state.grabUntil=grabTime+.12;
    if (!state.active && grabTime<=state.grabUntil) {
        // Reapply the authored palm offset to the tracked grip when arm IK
        // reaches its anatomical limit. Never extend through a solid surface.
        if(gVrSolvedArms[handIndex].valid){
            const auto palm=gVrSolvedArms[handIndex].palm;
            const auto solved=Q220TransformPoint(gQ210PlayerRoot,{palm.x,palm.y,palm.z});
            const auto delta=Q211Sub(tracked,solved);
            if(Q211Length(delta)<.25f&&!HasFo3InteractionOccluder(hand.x,hand.y,hand.z,delta.x,delta.y,delta.z,1,0))
                hand={hand.x+delta.x,hand.y+delta.y,hand.z+delta.z};
        }
        uint32_t ref = 0u;
        Vec3 center{};
        float distance = 0.0f;
        if (Q220FindNearestLooseRef(
                hand, ref, center, distance)) {
            if(gPlayerSession){
                const auto r=gPlayerSession->player.Definitions().references.find(ref);
                if(r!=gPlayerSession->player.Definitions().references.end()){
                    const auto i=gPlayerSession->player.Definitions().items.find(r->second.base);
                    if(i!=gPlayerSession->player.Definitions().items.end()&&i->second.weapon.Physical()){state.previousGrip=grip;return;}
                }
            }
            state.mouth = {};
            gesture.Reset();
            state.grabUntil=-1;state.active = true;
            state.refFormId = ref;
            state.startPalm = hand;
            state.startTracked = tracked;
            std::copy(quat, quat + 4, state.startQuat);

            if (Q223DynamicBody* body =
                    Q223EnsureDynamicBody(ref)) {
                body->held = true;
                body->dynamic = false;
                body->linearVelocity = {};
                body->angularVelocity = {};
                body->sampledLinearVelocity = {};
                body->sampledAngularVelocity = {};
                body->motionSamples = 0;
                body->sleeping = false;
                body->sleepTimer = 0.0f;
                body->lastPalmSample = {};
                body->lastPhysicsStep = {};
                Q223SampleHeldMotion(
                    *body, hand, quat);
            }

            auto palm=fo3rigid::Identity();
            // Quaternion orientation in XR axes, with the actual solved palm.
            const float identityQ[4]{0,0,0,1};Q220ControllerDeltaMatrix({},identityQ,hand,quat,palm.data());
            fo3rigid::V surface,normal;float gap;
            if(fo3rigid::Live().Closest(ref,{hand.x,hand.y,hand.z},surface,normal,gap)){
                state.startPalm={surface[0]+normal[0]*.015f,surface[1]+normal[1]*.015f,surface[2]+normal[2]*.015f};
                palm[12]=state.startPalm.x;palm[13]=state.startPalm.y;palm[14]=state.startPalm.z;hand=state.startPalm;
            }
            if(!fo3rigid::Live().Grab(ref,handIndex,palm,{center.x,center.y,center.z})){state.active=false;state.refFormId=0;}
            Q6H_LOGI("SURFACE GRAB hand=%d ref=%08X distance=%.3f point=(%.3f %.3f %.3f) centreSnap=0",handIndex,ref,distance,center.x,center.y,center.z);
        }
    }

    if(!state.active) gesture.Reset();
    if (state.active) {
        const auto ref=state.refFormId;
        const auto& zone=handIndex?gShoulderZone:gLeftShoulderZone;
        const bool eligible=allowGestures && gGripButtonActive[handIndex] && gShoulderFocused && gSceneReady &&
            !IsFo3LoadingVisible() && gPlayerSession && !gPlayerSession->saveBlocked && !Fo3DialogueFocus();
        const bool trackedPose=handValid&&gGripPositionTracked[handIndex];
        const bool canStow=eligible && (gPlayerSession->player.CanPickup(ref)||gPlayerSession->player.CanActivatePlacedItem(ref));
        const bool wasArmed=gesture.armed;
        const bool commit=gesture.Update(handIndex,ref,trackedPose,canStow,grip,zone,{tracked.x,tracked.y,tracked.z},grabTime);
        if(!wasArmed&&gesture.armed)gWeaponHaptic[handIndex]=std::max(gWeaponHaptic[handIndex],.25f);
        if(commit){
            const bool scripted=gPlayerSession->player.CanActivatePlacedItem(ref);
            if(scripted){fo3rigid::Live().Release(handIndex);state={};}
            if(CollectFo3WorldReference(ref)||scripted){state.previousGrip=grip;return;}
        }
        bool mouthContact=false;
        if(eligible && trackedPose && gVrHeadTracking.tracked && grip>RELEASE &&
           gPlayerSession->player.PlacedFoodOrDrink(ref)){
            fo3rigid::V surface,normal;
            float distance=0;
            const float scale=Fo3PlayerTrackingScale();
            const fo3rigid::V mouth{gQ210Head[0]-.055f*scale*std::sin(gQ210Head[3]),
                gQ210Head[1]-.10f*scale,gQ210Head[2]-.055f*scale*std::cos(gQ210Head[3])};
            mouthContact=fo3rigid::Live().Closest(ref,mouth,surface,normal,distance)&&distance<=.09f;
        }
        if(state.mouth.Update(mouthContact,grabTime)&&gPlayerSession->player.ConsumeHeldFood(ref)){
            const auto& defs=gPlayerSession->player.Definitions();
            fo3audio::SoundEvent(defs.pipboy.aid.at(defs.references.at(ref).base).sound);
            RetireFo3LooseBody(ref);RefreshFo3RemovedCollisionRefs();
            gWeaponHaptic[handIndex]=std::max(gWeaponHaptic[handIndex],.25f);
            state={};state.previousGrip=grip;gesture.Reset();FlushFo3PlayerState();return;
        }
        if(!handValid){
            if(gGripButtonActive[handIndex]&&grip<=RELEASE){fo3rigid::Live().Release(handIndex);state={};}
            state.previousGrip=grip;return;
        }
        if (Q223DynamicBody* body =
                Q223EnsureDynamicBody(state.refFormId)) {
            body->held = true;
            Q223SampleHeldMotion(*body, hand, quat);
        }

        if(grip<=RELEASE){
            fo3rigid::Live().Release(handIndex);state.active=false;state.refFormId=0;
        }else{
            auto palm=fo3rigid::Identity();const float identityQ[4]{0,0,0,1};
            Q220ControllerDeltaMatrix({},identityQ,hand,quat,palm.data());
            fo3rigid::V anchor;
            if(fo3rigid::Live().GripPoint(handIndex,anchor)&&
               Q211Length(Q211Sub(hand,{anchor[0],anchor[1],anchor[2]}))>.45f){
                fo3rigid::Live().Release(handIndex);state.active=false;state.refFormId=0;
            }else fo3rigid::Live().Target(handIndex,palm);
        }
    }

    state.previousGrip = grip;
}

void Q221UpdateLooseObjectsFromSolvedPalms(
        bool leftPalmValid,
        Vec3 leftPalmWorld,
        bool rightPalmValid,
        Vec3 rightPalmWorld) {
    if(Fo3GameplayBlocked()||gFo3GameplayInputSuppressed)return;
    Q223AdvanceDynamicBodies();
    Q220UpdateLooseGrab(
        0, leftPalmValid,
        leftPalmWorld, gQ218LeftHandQuat,
        gQ217FingerGrip[0]);
    Q220UpdateLooseGrab(
        1, rightPalmValid,
        rightPalmWorld, gQ218RightHandQuat,
        gQ217FingerGrip[1]);
}

std::string Q211Lower(std::string value) {
    for (char& ch : value)
        ch = static_cast<char>(
            std::tolower(static_cast<unsigned char>(ch)));
    return value;
}

int Q211FindPrimaryBone(
        const std::vector<Fo3NifSkinBone>& bones,
        const char* exactToken,
        const char* fallbackToken) {
    int fallback = -1;
    for (size_t i = 0u; i < bones.size(); ++i) {
        const std::string lower = Q211Lower(bones[i].name);
        if (lower.find(exactToken) != std::string::npos &&
            lower.find("twist") == std::string::npos) {
            return static_cast<int>(i);
        }
        if (fallback < 0 &&
            lower.find(fallbackToken) != std::string::npos &&
            lower.find("twist") == std::string::npos) {
            fallback = static_cast<int>(i);
        }
    }
    return fallback;
}


Vec3 Q211BindBonePoint(const Fo3NifSkinBone& bone);

Vec3 VrSkeletonPoint(int bone) {
    const auto& m=gVrSkeleton.bindGlobal[bone];
    return {m[12]/FO3_UNITS_PER_METRE,FLOOR_Y+m[14]/FO3_UNITS_PER_METRE,
            SCENE_FORWARD-m[13]/FO3_UNITS_PER_METRE};
}
bool Q211BuildAvatarHeadAnchor(Vec3& out) {
    if(!gVrEyeAnchorValid)return false;
    out=gVrEyeAnchor;return true;
}

int Q211BoneRole(const std::string& authoredName) {
    const auto n=Q211Lower(authoredName);
    const bool left=n.rfind("bip01 l",0)==0,right=n.rfind("bip01 r",0)==0;
    if(n=="bip01 neck"||n=="bip01 neck1"||n=="bip01 head")return 13;
    if(!left&&!right)return 0;
    if(n.find("clavicle")!=std::string::npos)return left?7:8;
    if(n.find("uparmtwist")!=std::string::npos)return left?9:10;
    if(n.find("foretwist")!=std::string::npos)return left?11:12;
    if(n.find("upperarm")!=std::string::npos)return left?1:4;
    if(n.find("forearm")!=std::string::npos)return left?2:5;
    if(n.find("hand")!=std::string::npos||n.find("finger")!=std::string::npos||n.find("thumb")!=std::string::npos)return left?3:6;
    return 0;
}

// Q22.2: grabbing needs the centre of the visible palm, not Q21's distal
// arm endpoint. Use only the exact Hand bone's authored vertex weights so
// fingers/thumb/forearm cannot pull the interaction anchor toward the wrist.
bool Q222ExactBoneGeometryAnchor(
        const Q211PlayerRigPart& part,
        int boneIndex,
        Vec3& out,
        float& outWeight) {
    constexpr size_t STRIDE = 18u;
    out = {};
    outWeight = 0.0f;
    if (boneIndex < 0 ||
        static_cast<size_t>(boneIndex) >= part.bones.size()) {
        return false;
    }

    const size_t vertices = part.bindExpanded.size() / STRIDE;
    if (part.expandedBoneIndices.size() != vertices * 4u ||
        part.expandedBoneWeights.size() != vertices * 4u) {
        return false;
    }

    for (size_t v = 0u; v < vertices; ++v) {
        float exactWeight = 0.0f;
        for (size_t slot = 0u; slot < 4u; ++slot) {
            const size_t at = v * 4u + slot;
            if (part.expandedBoneIndices[at] ==
                static_cast<uint16_t>(boneIndex)) {
                exactWeight += part.expandedBoneWeights[at];
            }
        }
        if (exactWeight <= 0.001f) continue;

        const size_t base = v * STRIDE;
        out.x += part.bindExpanded[base + 0u] * exactWeight;
        out.y += part.bindExpanded[base + 1u] * exactWeight;
        out.z += part.bindExpanded[base + 2u] * exactWeight;
        outWeight += exactWeight;
    }

    if (outWeight <= 0.001f) return false;
    const float inv = 1.0f / outWeight;
    out.x *= inv;
    out.y *= inv;
    out.z *= inv;
    return std::isfinite(out.x) &&
           std::isfinite(out.y) &&
           std::isfinite(out.z);
}

bool Q222BuildVisibleGrabPalmAnchor(
        bool left,
        Vec3& out,
        float& outWeight,
        std::string& outSource) {
    out = {};
    outWeight = 0.0f;
    outSource.clear();

    const char* preferred =
        left
            ? "characters\\_male\\lefthandpipboyglove.nif"
            : "characters\\_male\\righthand.nif";

    // Pass 0: exact visible hand/glove asset. Pass 1: any visible non-IK
    // player part that exposes the authored Hand bone.
    for (int pass = 0; pass < 2; ++pass) {
        Vec3 weighted{};
        float totalWeight = 0.0f;
        std::string sources;

        for (const Q211PlayerRigPart& part : gQ211PlayerRigParts) {
            const bool preferredMatch =
                Q210EndsWithInsensitive(
                    part.sourceModelPath, preferred);
            if (pass == 0 && !preferredMatch) continue;
            if (pass == 1) {
                if (preferredMatch) continue;
                if (Q210EndsWithInsensitive(
                        part.sourceModelPath,
                        "characters\\_male\\upperbody.nif")) {
                    continue;
                }
            }

            const int handBone =
                left ? part.leftHand : part.rightHand;
            Vec3 localAnchor{};
            float localWeight = 0.0f;
            if (!Q222ExactBoneGeometryAnchor(
                    part, handBone,
                    localAnchor, localWeight)) {
                continue;
            }

            weighted = Q211Add(
                weighted,
                Q211Mul(localAnchor, localWeight));
            totalWeight += localWeight;

            if (!sources.empty()) sources += ",";
            sources += part.sourceModelPath;
        }

        if (totalWeight > 0.001f) {
            out = Q211Mul(weighted, 1.0f / totalWeight);
            outWeight = totalWeight;
            outSource = sources;
            return true;
        }
    }

    return false;
}

bool Q222FindVisibleGrabPalmAnchor(bool left,Vec3& out,float& weight,std::string& source) {
    struct Cached { uint64_t revision=UINT64_MAX;Vec3 point{};float weight=0;std::string source;bool valid=false; };
    static Cached anchors[2];auto& a=anchors[left?0:1];
    if(a.revision!=gQ211RigRevision) {
        a.valid=Q222BuildVisibleGrabPalmAnchor(left,a.point,a.weight,a.source);a.revision=gQ211RigRevision;
    }
    out=a.point;weight=a.weight;source=a.source;return a.valid;
}

Vec3 Q211BindBonePoint(const Fo3NifSkinBone& bone) {
    // Same game->OpenXR conversion used by PrepareExpandedVertexStreamQ1960
    // for a player mesh placed at the local origin.
    return {
        bone.bindPosition[0] / FO3_UNITS_PER_METRE,
        FLOOR_Y + bone.bindPosition[2] / FO3_UNITS_PER_METRE,
        SCENE_FORWARD - bone.bindPosition[1] / FO3_UNITS_PER_METRE
    };
}

Vec3 Q211TransformPoint(const float m[16], Vec3 p) {
    return {
        m[0]*p.x + m[4]*p.y + m[8]*p.z + m[12],
        m[1]*p.x + m[5]*p.y + m[9]*p.z + m[13],
        m[2]*p.x + m[6]*p.y + m[10]*p.z + m[14]
    };
}

Vec3 Q218TransformVector(const float m[16], Vec3 v) {
    return {
        m[0]*v.x + m[4]*v.y + m[8]*v.z,
        m[1]*v.x + m[5]*v.y + m[9]*v.z,
        m[2]*v.x + m[6]*v.y + m[10]*v.z
    };
}

Vec3 Q218RotateQuaternion(const float q[4], Vec3 v) {
    const Vec3 u{q[0], q[1], q[2]};
    const float qw = q[3];
    return Q211Add(
        Q211Add(
            Q211Mul(u, 2.0f * Q211Dot(u, v)),
            Q211Mul(v, qw*qw - Q211Dot(u, u))),
        Q211Mul(Q211Cross(u, v), 2.0f * qw));
}

struct Q220HandBasis {
    Vec3 littleToThumb{0.0f, 0.0f, -1.0f};
    Vec3 intoPalm{0.0f, -1.0f, 0.0f};
    bool ready = false;
};

bool Q221FindGlobalBonePoint(
        bool left,
        const std::string& authoredSuffix,
        Vec3& outPoint,
        std::string& outName) {
    std::string suffix=authoredSuffix;
    if(!suffix.empty())suffix[0]=static_cast<char>(std::toupper(static_cast<unsigned char>(suffix[0])));
    const std::string exact=std::string("Bip01 ")+(left?"L ":"R ")+suffix;
    const int canonical=fo3anim::FindBone(gVrSkeleton,exact);
    if(canonical>=0){outPoint=VrSkeletonPoint(canonical);outName=exact;return true;}
    const std::string prefix =
        std::string("bip01 ") + (left ? "l " : "r ") + authoredSuffix;
    bool found = false;
    size_t bestLength = std::numeric_limits<size_t>::max();

    for (const Q211PlayerRigPart& part : gQ211PlayerRigParts) {
        for (const Fo3NifSkinBone& bone : part.bones) {
            const std::string lower = Q211Lower(bone.name);
            if (lower == prefix) {
                outPoint = Q211BindBonePoint(bone);
                outName = bone.name;
                return true;
            }
            if (lower.rfind(prefix, 0u) == 0u &&
                lower.size() < bestLength) {
                outPoint = Q211BindBonePoint(bone);
                outName = bone.name;
                bestLength = lower.size();
                found = true;
            }
        }
    }
    return found;
}

bool Q220BuildAuthoredHandBasis(bool left, Q220HandBasis& out) {
    out = {};

    Vec3 handPoint{}, middlePoint{}, littlePoint{};
    std::string handName, middleName, littleName;
    const bool handReady =
        Q221FindGlobalBonePoint(left, "hand", handPoint, handName);
    const bool middleReady =
        Q221FindGlobalBonePoint(left, "finger2", middlePoint, middleName);
    const bool littleReady =
        Q221FindGlobalBonePoint(left, "finger4", littlePoint, littleName);

    if (!handReady || !middleReady || !littleReady) {
        if ((gQ211TrackingSerial % 180u) == 1u) {
            Q6H_LOGI("Q21.13 HAND BONE LOOKUP: side=%s hand=%d(%s) middle2=%d(%s) little4=%d(%s)",
                     left ? "L" : "R",
                     handReady ? 1 : 0, handName.c_str(),
                     middleReady ? 1 : 0, middleName.c_str(),
                     littleReady ? 1 : 0, littleName.c_str());
        }
        return false;
    }

    Vec3 fingerForward =
        Q211Sub(middlePoint, handPoint);

    // Fallout does not expose Finger0 in these loaded hand partitions.
    // Finger4 is the little-finger chain and Finger2 is the middle chain, so
    // little -> middle is an authored approximation of OpenXR's required
    // little -> thumb (-Z) across-palm direction without inventing an offset.
    Vec3 littleToThumb =
        Q211Sub(middlePoint, littlePoint);

    if (Q211Length(fingerForward) < 0.02f ||
        Q211Length(littleToThumb) < 0.02f) {
        return false;
    }

    fingerForward = Q211NormalizeSafe(fingerForward);
    littleToThumb = Q211NormalizeSafe(littleToThumb);

    // In Fallout's authored T-pose the palm normal is perpendicular to the
    // finger direction and the across-palm direction.
    Vec3 intoPalm =
        Q211NormalizeSafe(Q211Cross(littleToThumb, fingerForward));

    // Q21.14: the authored across-hand axis is already correctly mirrored by
    // the Fallout skeleton, but the right-hand palm normal produced by the
    // same cross-product has the opposite anatomical sign. Mirror only this
    // normal; changing the across-hand axis would re-introduce the inversion.
    if (!left) intoPalm = Q211Mul(intoPalm, -1.0f);

    littleToThumb = Q211Sub(
        littleToThumb,
        Q211Mul(intoPalm, Q211Dot(littleToThumb, intoPalm)));
    if (Q211Length(littleToThumb) < 0.03f ||
        Q211Length(intoPalm) < 0.03f) {
        return false;
    }

    out.littleToThumb = Q211NormalizeSafe(littleToThumb);
    out.intoPalm = Q211NormalizeSafe(intoPalm);
    out.ready = true;

    if ((gQ211TrackingSerial % 180u) == 1u) {
        Q6H_LOGI("Q21.13 HAND BONE LOOKUP: side=%s hand=%s middle2=%s little4=%s handP=(%.3f %.3f %.3f) middleP=(%.3f %.3f %.3f) littleP=(%.3f %.3f %.3f)",
                 left ? "L" : "R",
                 handName.c_str(), middleName.c_str(), littleName.c_str(),
                 handPoint.x, handPoint.y, handPoint.z,
                 middlePoint.x, middlePoint.y, middlePoint.z,
                 littlePoint.x, littlePoint.y, littlePoint.z);
    }
    return true;
}

struct Q217FingerJoint {
    std::string name;
    Vec3 pivot{};
    int chain = -1;
    int depth = 0;
    bool thumb = false;
};

struct Q217FingerChain {
    int id = -1;
    std::vector<Q217FingerJoint> joints;
};

struct Q217FingerRig {
    bool attempted = false;
    bool ready = false;
    int indexChain = -1;
    float curlSign = 1.0f;
    Vec3 handPoint{};
    Vec3 fingerForward{};
    std::vector<Q217FingerChain> chains;
    std::vector<Q217FingerJoint> thumb;
    std::string summary;
};

Q217FingerRig gQ217FingerRig[2];

bool Q220FindAuthoredHandBasis(bool left,Q220HandBasis& out) {
    struct Cache { uint64_t revision=UINT64_MAX;Q220HandBasis basis;bool valid=false; };
    static Cache cached[2];auto& c=cached[left?0:1];
    if(c.revision!=gQ211RigRevision) { c.valid=Q220BuildAuthoredHandBasis(left,c.basis);c.revision=gQ211RigRevision; }
    out=c.basis;return c.valid;
}

struct Q211Delta {
    float r[9]{
        1,0,0,
        0,1,0,
        0,0,1
    };
    Vec3 t{0.0f, 0.0f, 0.0f};
    Vec3 stretchPivot{0.0f, 0.0f, 0.0f};
    Vec3 stretchAxis{1.0f, 0.0f, 0.0f};
    float axialScale = 1.0f;
    bool active = false;
};

void WeaponLeftFingerPose(std::unordered_map<std::string,Q211Delta>& fingers);

Vec3 Q211Rotate(const float r[9], Vec3 v) {
    return {
        r[0]*v.x + r[1]*v.y + r[2]*v.z,
        r[3]*v.x + r[4]*v.y + r[5]*v.z,
        r[6]*v.x + r[7]*v.y + r[8]*v.z
    };
}

void Q218AxisRotation(Vec3 axis, float angle, float out[9]) {
    axis = Q211NormalizeSafe(axis);
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    const float one = 1.0f - c;
    const float x = axis.x, y = axis.y, z = axis.z;
    out[0] = c + x*x*one;
    out[1] = x*y*one - z*s;
    out[2] = x*z*one + y*s;
    out[3] = y*x*one + z*s;
    out[4] = c + y*y*one;
    out[5] = y*z*one - x*s;
    out[6] = z*x*one - y*s;
    out[7] = z*y*one + x*s;
    out[8] = c + z*z*one;
}

Q211Delta Q218MakePivotRotation(Vec3 pivot, Vec3 axis, float angle) {
    Q211Delta out;
    Q218AxisRotation(axis, angle, out.r);
    out.t = Q211Sub(pivot, Q211Rotate(out.r, pivot));
    out.stretchPivot = pivot;
    out.active = true;
    return out;
}

Q211Delta Q218ComposeRigid(const Q211Delta& first, const Q211Delta& second) {
    if (!first.active) return second;
    if (!second.active) return first;
    Q211Delta out;
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            out.r[row*3 + col] =
                second.r[row*3 + 0] * first.r[0*3 + col] +
                second.r[row*3 + 1] * first.r[1*3 + col] +
                second.r[row*3 + 2] * first.r[2*3 + col];
        }
    }
    out.t = Q211Add(Q211Rotate(second.r, first.t), second.t);
    out.active = true;
    return out;
}

Vec3 Q211ApplyDelta(const Q211Delta& d, Vec3 p) {
    if (!d.active) return p;
    if (std::fabs(d.axialScale - 1.0f) > 0.0001f) {
        Vec3 rel = Q211Sub(p, d.stretchPivot);
        const float along = Q211Dot(rel, d.stretchAxis);
        rel = Q211Add(
            rel,
            Q211Mul(d.stretchAxis, along * (d.axialScale - 1.0f)));
        p = Q211Add(d.stretchPivot, rel);
    }
    return Q211Add(Q211Rotate(d.r, p), d.t);
}

Vec3 Q211ApplyDeltaVector(const Q211Delta& d, Vec3 v) {
    // Rotate normals/tangents with the segment but do not axially stretch them.
    return d.active ? Q211Rotate(d.r, v) : v;
}

bool Q220BasisRotation(Vec3 currentAcross,Vec3 currentIntoPalm,Vec3 targetAcross,Vec3 targetIntoPalm,float out[9]) {
    const fo3vr::V a{currentAcross.x,currentAcross.y,currentAcross.z},n{currentIntoPalm.x,currentIntoPalm.y,currentIntoPalm.z};
    const fo3vr::V b{targetAcross.x,targetAcross.y,targetAcross.z},m{targetIntoPalm.x,targetIntoPalm.y,targetIntoPalm.z};
    if(fo3vr::Length(fo3vr::Project(n,fo3vr::Unit(a)))<.03f||fo3vr::Length(fo3vr::Project(m,fo3vr::Unit(b)))<.03f)return false;
    const auto r=fo3vr::FrameRotation(a,n,b,m);std::copy(r.begin(),r.end(),out);return true;
}

bool Q218ParseDigitBoneName(
        const std::string& authoredName,
        bool left,
        int& outChain,
        int& outDepth,
        bool& outThumb) {
    const std::string lower = Q211Lower(authoredName);
    const std::string sideToken =
        std::string("bip01 ") + (left ? "l " : "r ");
    if (lower.find(sideToken) == std::string::npos) return false;

    outChain = -1;
    outDepth = 0;
    outThumb = false;

    const size_t thumbAt = lower.find("thumb");
    if (thumbAt != std::string::npos) {
        outThumb = true;
        size_t digitAt = thumbAt + 5u;
        while (digitAt < lower.size() &&
               (lower[digitAt] < '0' || lower[digitAt] > '9')) {
            ++digitAt;
        }
        int depth = 0;
        bool have = false;
        while (digitAt < lower.size() &&
               lower[digitAt] >= '0' && lower[digitAt] <= '9') {
            depth = depth * 10 + static_cast<int>(lower[digitAt] - '0');
            have = true;
            ++digitAt;
        }
        outDepth = have ? depth : 0;
        return true;
    }

    const size_t fingerAt = lower.find("finger");
    if (fingerAt == std::string::npos) return false;
    size_t digitAt = fingerAt + 6u;
    while (digitAt < lower.size() &&
           (lower[digitAt] < '0' || lower[digitAt] > '9')) {
        ++digitAt;
    }
    if (digitAt >= lower.size()) return false;

    std::string digits;
    while (digitAt < lower.size() &&
           lower[digitAt] >= '0' && lower[digitAt] <= '9') {
        digits.push_back(lower[digitAt]);
        ++digitAt;
    }
    if (digits.empty()) return false;

    outChain = static_cast<int>(digits[0] - '0');
    outThumb = outChain == 0;
    if (digits.size() > 1u) {
        int depth = 0;
        for (size_t i = 1u; i < digits.size(); ++i)
            depth = depth * 10 + static_cast<int>(digits[i] - '0');
        outDepth = depth;
    } else {
        outDepth = 0;
    }
    return true;
}

bool Q217EnsureFingerRig(
        bool left,
        const Q220HandBasis& basis) {
    Q217FingerRig& rig = gQ217FingerRig[left ? 0 : 1];
    if (rig.attempted) return rig.ready;
    rig.attempted = true;

    if (!basis.ready) return false;

    std::string handName;
    if (!Q221FindGlobalBonePoint(
            left, "hand", rig.handPoint, handName)) {
        return false;
    }

    Vec3 middlePoint{};
    std::string middleName;
    if (!Q221FindGlobalBonePoint(
            left, "finger2", middlePoint, middleName)) {
        return false;
    }
    rig.fingerForward = Q211NormalizeSafe(
        Q211Sub(middlePoint, rig.handPoint));
    if (Q211Length(rig.fingerForward) < 0.03f) return false;

    std::unordered_map<int, std::vector<Q217FingerJoint>> byChain;
    std::unordered_set<std::string> seen;

    for (const Q211PlayerRigPart& part : gQ211PlayerRigParts) {
        for (const Fo3NifSkinBone& bone : part.bones) {
            int chain = -1;
            int depth = 0;
            bool thumb = false;
            if (!Q218ParseDigitBoneName(
                    bone.name, left, chain, depth, thumb)) {
                continue;
            }

            const std::string lower = Q211Lower(bone.name);
            if (!seen.insert(lower).second) continue;

            Q217FingerJoint joint;
            joint.name = lower;
            joint.pivot = Q211BindBonePoint(bone);
            joint.chain = chain;
            joint.depth = depth;
            joint.thumb = thumb;
            if (thumb) rig.thumb.push_back(joint);
            else byChain[chain].push_back(joint);
        }
    }

    for (auto& entry : byChain) {
        Q217FingerChain chain;
        chain.id = entry.first;
        chain.joints = std::move(entry.second);
        std::sort(
            chain.joints.begin(), chain.joints.end(),
            [&](const Q217FingerJoint& a,
                const Q217FingerJoint& b) {
                if (a.depth != b.depth) return a.depth < b.depth;
                return Q211Length(Q211Sub(a.pivot, rig.handPoint)) <
                       Q211Length(Q211Sub(b.pivot, rig.handPoint));
            });
        rig.chains.push_back(std::move(chain));
    }

    std::sort(
        rig.thumb.begin(), rig.thumb.end(),
        [&](const Q217FingerJoint& a,
            const Q217FingerJoint& b) {
            if (a.depth != b.depth) return a.depth < b.depth;
            return Q211Length(Q211Sub(a.pivot, rig.handPoint)) <
                   Q211Length(Q211Sub(b.pivot, rig.handPoint));
        });

    // Choose the most thumbward authored non-thumb chain as the index finger.
    // No FingerN number is assumed to mean index.
    float bestAcross = -1.0e30f;
    for (const Q217FingerChain& chain : rig.chains) {
        if (chain.joints.empty()) continue;
        const float across = Q211Dot(
            Q211Sub(chain.joints.front().pivot, rig.handPoint),
            basis.littleToThumb);
        if (across > bestAcross) {
            bestAcross = across;
            rig.indexChain = chain.id;
        }
    }

    // Q21.18 no longer needs a mirrored curl sign. Each joint axis is built
    // from its own authored segment direction x palm-normal, so positive
    // rotation bends that segment toward the palm on both hands.
    rig.curlSign = 1.0f;

    rig.ready = rig.indexChain >= 0 && !rig.chains.empty();

    std::string summary;
    for (const Q217FingerChain& chain : rig.chains) {
        if (!summary.empty()) summary += " ";
        summary += "F";
        summary += std::to_string(chain.id);
        summary += chain.id == rig.indexChain ? "[INDEX]={" : "={";
        for (size_t i = 0u; i < chain.joints.size(); ++i) {
            if (i) summary += ",";
            summary += chain.joints[i].name;
        }
        summary += "}";
    }
    if (!rig.thumb.empty()) {
        summary += " THUMB={";
        for (size_t i = 0u; i < rig.thumb.size(); ++i) {
            if (i) summary += ",";
            summary += rig.thumb[i].name;
        }
        summary += "}";
    }
    rig.summary = summary;

    Q6H_LOGI("Q21.20 FINGER MAP: side=%s ready=%d indexChain=%d chains=%zu thumbBones=%zu order=authored-numeric-suffix bendAxis=segment-cross-palm bones=%s",
             left ? "L" : "R",
             rig.ready ? 1 : 0,
             rig.indexChain,
             rig.chains.size(),
             rig.thumb.size(),
             rig.summary.empty() ? "<none>" : rig.summary.c_str());
    return rig.ready;
}

const std::unordered_map<std::string, Q211Delta>& Q217BuildFingerPose(
        bool left,
        const Q220HandBasis& basis,
        float trigger,
        bool triggerTouched,
        float grip,
        bool thumbTouched,const Q211Delta& handDelta) {
    static std::unordered_map<std::string,Q211Delta> poses[2];
    auto& out=poses[left?0:1];
    for(auto& entry:out) entry.second=Q211Delta{};
    if (!Q217EnsureFingerRig(left, basis)) return out;

    Q217FingerRig& rig = gQ217FingerRig[left ? 0 : 1];
    out.reserve(
        rig.thumb.size() +
        [&]() {
            size_t n = 0u;
            for (const Q217FingerChain& c : rig.chains)
                n += c.joints.size();
            return n;
        }());

    static uint64_t revision[2]={UINT64_MAX,UINT64_MAX};
    if(revision[left?0:1]!=gQ211RigRevision) {
        out.clear();
        for(const auto& chain:rig.chains) for(const auto& joint:chain.joints) out.emplace(joint.name,Q211Delta{});
        for(const auto& joint:rig.thumb) out.emplace(joint.name,Q211Delta{});
        revision[left?0:1]=gQ211RigRevision;
    }

    const float indexCurl = std::clamp(
        std::max(trigger, triggerTouched ? 0.16f : 0.0f),
        0.0f, 1.0f);
    const float gripCurl = std::clamp(grip, 0.0f, 1.0f);

    constexpr float DEG = 0.01745329251994329577f;
    const float jointDegrees[3]{55.0f, 45.0f, 35.0f};

    const auto held=fo3rigid::Live().Held(left?0:1);
    for (const Q217FingerChain& chain : rig.chains) {
        const float curl =
            chain.id == rig.indexChain ? indexCurl : gripCurl;
        if (curl <= 0.0001f) continue;

        Q211Delta cumulative;
        for (size_t i = 0u; i < chain.joints.size(); ++i) {
            const Q217FingerJoint& joint = chain.joints[i];

            Vec3 segmentDirection = rig.fingerForward;
            if (i + 1u < chain.joints.size()) {
                segmentDirection = Q211Sub(
                    chain.joints[i + 1u].pivot,
                    joint.pivot);
            } else if (i > 0u) {
                segmentDirection = Q211Sub(
                    joint.pivot,
                    chain.joints[i - 1u].pivot);
            }
            if (Q211Length(segmentDirection) < 0.005f)
                segmentDirection = rig.fingerForward;
            segmentDirection = Q211NormalizeSafe(
                segmentDirection, rig.fingerForward);

            // Q21.19 headset verification showed the authored palm normal used
            // by the wrist basis has the opposite sign for finger flexion.
            // Keep the per-joint authored axis/order from Q21.18, but invert
            // only the four finger-chain bend angles. Thumb opposition below
            // is already correct and remains untouched.
            Vec3 restAxis =
                Q211Cross(segmentDirection, basis.intoPalm);
            if (Q211Length(restAxis) < 0.005f)
                restAxis = basis.littleToThumb;
            restAxis = Q211NormalizeSafe(
                restAxis, basis.littleToThumb);

            const Vec3 pivot = cumulative.active
                ? Q211ApplyDelta(cumulative, joint.pivot)
                : joint.pivot;
            const Vec3 axis = cumulative.active
                ? Q211NormalizeSafe(
                      Q211ApplyDeltaVector(cumulative, restAxis),
                      restAxis)
                : restAxis;
            const float degrees =
                jointDegrees[std::min<size_t>(i, 2u)];
            auto bendAt=[&](float fraction){return Q218ComposeRigid(cumulative,Q218MakePivotRotation(pivot,axis,-curl*degrees*DEG*fraction));};
            auto penetrates=[&](const Q211Delta& candidate){
                if(!held)return false;
                const Vec3 end=i+1<chain.joints.size()?chain.joints[i+1].pivot:Q211Add(joint.pivot,Q211Mul(segmentDirection,.022f));
                for(float f:{.25f,.5f,.75f,1.f}){
                    auto rest=Q211Add(joint.pivot,Q211Mul(Q211Sub(end,joint.pivot),f));
                    const auto p=Q211TransformPoint(gQ210PlayerRoot,Q211ApplyDelta(handDelta,Q211ApplyDelta(candidate,rest)));
                    if(fo3rigid::Live().Intersects(held,{p.x,p.y,p.z},.004f))return true;
                }return false;
            };
            const float fraction=held?fo3contact::Limit([&](float f){return penetrates(bendAt(f));}):1.f;
            cumulative = bendAt(fraction);
            out[joint.name] = cumulative;
        }
    }

    // Thumb opposition is a VR-specific controller pose. Its axis and sign are
    // still derived from Fallout's authored thumb position and palm frame.
    if (thumbTouched && !rig.thumb.empty()) {
        Vec3 thumbDirection{};
        if (rig.thumb.size() >= 2u) {
            thumbDirection = Q211Sub(
                rig.thumb[1].pivot, rig.thumb[0].pivot);
        } else {
            thumbDirection = Q211Sub(
                rig.thumb[0].pivot, rig.handPoint);
        }

        if (Q211Length(thumbDirection) > 0.01f) {
            thumbDirection = Q211NormalizeSafe(thumbDirection);
            const Vec3 targetDirection = Q211NormalizeSafe(
                Q211Add(
                    Q211Mul(basis.littleToThumb, -1.0f),
                    Q211Mul(basis.intoPalm, 0.35f)));
            Vec3 thumbAxis =
                Q211Cross(thumbDirection, targetDirection);
            if (Q211Length(thumbAxis) > 0.01f) {
                thumbAxis = Q211NormalizeSafe(thumbAxis);
                // Q21.20: thumb contact should flex from the thumb knuckle,
                // not fold the whole thumb down from its hand-side base.
                // Leave authored thumb[0] attached to the hand, start at the
                // first actual knuckle, and cap the total opposition more
                // gently than Q21.17-Q21.19.
                const float targetAngle = std::min(
                    std::acos(std::clamp(
                        Q211Dot(thumbDirection, targetDirection),
                        -1.0f, 1.0f)),
                    28.0f * DEG);

                Q211Delta cumulative;
                for (size_t i = 1u; i < rig.thumb.size(); ++i) {
                    const Q217FingerJoint& joint = rig.thumb[i];
                    const Vec3 pivot = cumulative.active
                        ? Q211ApplyDelta(cumulative, joint.pivot)
                        : joint.pivot;
                    const Vec3 axis = cumulative.active
                        ? Q211ApplyDeltaVector(cumulative, thumbAxis)
                        : thumbAxis;
                    const float weight =
                        i == 1u ? 0.70f : 0.30f;
                    auto at=[&](float f){return Q218ComposeRigid(cumulative,Q218MakePivotRotation(pivot,axis,targetAngle*weight*f));};
                    float fraction=1;
                    if(held)fraction=fo3contact::Limit([&](float f){
                        const auto pose=at(f);const Vec3 end=i+1<rig.thumb.size()?rig.thumb[i+1].pivot:Q211Add(joint.pivot,Q211Mul(thumbDirection,.02f));
                        for(float t:{.25f,.5f,.75f,1.f}){const auto rest=Q211Add(joint.pivot,Q211Mul(Q211Sub(end,joint.pivot),t));const auto p=Q211TransformPoint(gQ210PlayerRoot,Q211ApplyDelta(handDelta,Q211ApplyDelta(pose,rest)));if(fo3rigid::Live().Intersects(held,{p.x,p.y,p.z},.004f))return true;}return false;
                    });
                    cumulative = at(fraction);
                    out[joint.name] = cumulative;
                }
            }
        }
    }

    if(left)WeaponLeftFingerPose(out);
    return out;
}

float Q218WrapAngle(float angle) {
    constexpr float TWO_PI = 6.28318530718f;
    while (angle > 3.14159265359f) angle -= TWO_PI;
    while (angle < -3.14159265359f) angle += TWO_PI;
    return angle;
}

// Boundary adapter only: the mathematical solver lives in fo3-vr-body.h.
fo3vr::V VrPoint(Vec3 v){return {v.x,v.y,v.z};}
Vec3 RuntimePoint(fo3vr::V v){return {v.x,v.y,v.z};}
Q211Delta RuntimeDelta(const fo3vr::Delta& d){
    Q211Delta out;std::copy(d.rotation.begin(),d.rotation.end(),out.r);
    out.t=RuntimePoint(d.translation);out.stretchPivot=RuntimePoint(d.pivot);
    out.stretchAxis=RuntimePoint(d.axis);out.axialScale=d.scale;out.active=true;return out;
}
struct Q213ArmPose {
    Q211Delta clavicle,upper,upperTwist,fore,foreTwist,handDelta;
    Vec3 shoulder{},elbow{},hand{};
    bool solved=false;
};
#include "player/fo3-player-gait.inc"
void BuildVrAuthoredArms(){
    // Original rigid eye NIFs are Head-bone-local. Their bounding-box centres
    // locate the eyes, unlike the Head bone origin (near the skull base).
    const int head=fo3anim::FindBone(gVrSkeleton,"Bip01 Head");
    Vec3 eyes{};int eyeCount=0;
    for(const char* path:{"Characters\\Head\\EyeLeftHuman.NIF","Characters\\Head\\EyeRightHuman.NIF"}){
        std::vector<Fo3StaticNifMesh> meshes;
        if(head<0||!LoadFo3StaticNifMeshes(path,meshes))continue;
        for(const auto& mesh:meshes){
            if(mesh.positions.empty())continue;
            float lo[3]={INFINITY,INFINITY,INFINITY},hi[3]={-INFINITY,-INFINITY,-INFINITY};
            for(size_t i=0;i<mesh.positions.size();i++){const int c=i%3;lo[c]=std::min(lo[c],mesh.positions[i]);hi[c]=std::max(hi[c],mesh.positions[i]);}
            const auto eye=fo3anim::Point(gVrSkeleton.bindGlobal[head],{(lo[0]+hi[0])*.5f,(lo[1]+hi[1])*.5f,(lo[2]+hi[2])*.5f});
            eyes=Q211Add(eyes,{eye[0]/FO3_UNITS_PER_METRE,FLOOR_Y+eye[2]/FO3_UNITS_PER_METRE,SCENE_FORWARD-eye[1]/FO3_UNITS_PER_METRE});++eyeCount;
        }
    }
    const int neck=fo3anim::FindBone(gVrSkeleton,"Bip01 Neck");
    if(neck>=0)gVrNeckAnchor=VrSkeletonPoint(neck);
    gVrEyeAnchorValid=eyeCount==2;
    if(gVrEyeAnchorValid)gVrEyeAnchor=Q211Mul(eyes,.5f);
    else Q6H_LOGW("VR BODY: original human eye anchors missing; tracked body unavailable");
    for(int side=0;side<2;side++){
        auto& rig=gVrArms[side];rig={};rig.left=side==0;
        const std::string prefix=side==0?"Bip01 L ":"Bip01 R ";
        const int clav=fo3anim::FindBone(gVrSkeleton,prefix+"Clavicle");
        const int upper=fo3anim::FindBone(gVrSkeleton,prefix+"UpperArm");
        const int fore=fo3anim::FindBone(gVrSkeleton,prefix+"Forearm");
        const int hand=fo3anim::FindBone(gVrSkeleton,prefix+"Hand");
        if(clav<0||upper<0||fore<0||hand<0)continue;
        // Verify the original hierarchy, rather than interpreting names alone.
        if(gVrSkeleton.bones[upper].parent!=clav||gVrSkeleton.bones[fore].parent!=upper||gVrSkeleton.bones[hand].parent!=fore)continue;
        rig.clavicle=VrPoint(VrSkeletonPoint(clav));rig.shoulder=VrPoint(VrSkeletonPoint(upper));
        rig.elbow=VrPoint(VrSkeletonPoint(fore));rig.wrist=VrPoint(VrSkeletonPoint(hand));
        Vec3 palm{};float weight=0;std::string source;
        if(!Q222FindVisibleGrabPalmAnchor(rig.left,palm,weight,source))continue;
        rig.palm=VrPoint(palm);rig.valid=true;
        // Read only during rig construction. User measurement is stable across
        // equipment rebuilds and never inferred from the longest live reach.
#ifdef __ANDROID__
        char reachProperty[PROP_VALUE_MAX]{};
        if(__system_property_get("debug.falloutquest.wrist_reach_m",reachProperty)>0)
            rig.wristReach=fo3vr::WristReach(std::strtof(reachProperty,nullptr));
#endif
        Q6H_LOGI("VR RIG AUTHORED: side=%d upper=%.4f fore=%.4f palmOffset=%.4f source=%s",side,
            fo3vr::Length(rig.elbow-rig.shoulder),fo3vr::Length(rig.wrist-rig.elbow),fo3vr::Length(rig.palm-rig.wrist),source.c_str());
    }
}
Q213ArmPose Q213SolveMasterArm(bool left,Vec3 target,const Q220HandBasis& basis,
                              Vec3 across,Vec3 inward,bool orientationValid,bool weaponPose=false){
    Q213ArmPose pose;const int side=left?0:1;
    fo3vr::R hand=fo3vr::Identity();
    if(!orientationValid||!basis.ready){gVrArmState[side]={};return pose;}
    if(!Q220BasisRotation(basis.littleToThumb,basis.intoPalm,across,inward,hand.data()))return pose;
    auto palm=VrPoint(target);
    if(left&&weaponPose)WeaponLeftHandPose(palm,hand);
    const auto solved=fo3vr::SolveArm(gVrArms[side],palm,hand,gVrArmState[side],gVrPoseDt);
    gVrSolvedArms[side]=solved;
    if(!solved.valid)return pose;
    pose.clavicle=RuntimeDelta(solved.clavicle);pose.upper=RuntimeDelta(solved.upper);
    pose.upperTwist=RuntimeDelta(solved.upperTwist);pose.fore=RuntimeDelta(solved.fore);
    pose.foreTwist=RuntimeDelta(solved.foreTwist);pose.handDelta=RuntimeDelta(solved.hand);
    pose.shoulder=RuntimePoint(solved.shoulder);pose.elbow=RuntimePoint(solved.elbow);
    pose.hand=RuntimePoint(solved.palm);pose.solved=true;return pose;
}
void Q213AssignArmPoseToPart(const Q211PlayerRigPart& part,const Q213ArmPose& left,
                           const Q213ArmPose& right,std::vector<Q211Delta>& deltas){
    const Q211Delta neck=RuntimeDelta(gVrNeckPose);
    for(size_t i=0;i<part.bones.size();i++){
        switch(part.roles[i]){
            case 1:if(left.solved)deltas[i]=left.upper;break;
            case 2:if(left.solved)deltas[i]=left.fore;break;
            case 3:if(left.solved)deltas[i]=left.handDelta;break;
            case 4:if(right.solved)deltas[i]=right.upper;break;
            case 5:if(right.solved)deltas[i]=right.fore;break;
            case 6:if(right.solved)deltas[i]=right.handDelta;break;
            case 7:if(left.solved)deltas[i]=left.clavicle;break;
            case 8:if(right.solved)deltas[i]=right.clavicle;break;
            case 9:if(left.solved)deltas[i]=left.upperTwist;break;
            case 10:if(right.solved)deltas[i]=right.upperTwist;break;
            case 11:if(left.solved)deltas[i]=left.foreTwist;break;
            case 12:if(right.solved)deltas[i]=right.foreTwist;break;
            case 13:deltas[i]=neck;break;
        }
    }
}

bool Q211FindAvatarHeadAnchor(Vec3& out) {
    static uint64_t revision=UINT64_MAX;static Vec3 anchor;static bool valid=false;
    if(revision!=gQ211RigRevision) { valid=Q211BuildAvatarHeadAnchor(anchor);revision=gQ211RigRevision; }
    if(valid) out=anchor;
    return valid;
}

bool PlayerWearsFo3Pipboy(const fo3player::Player& player) {
    // Older gameplay saves carry the device without an equipped flag.
    const bool requireEquipped=player.Snapshot().inCharGen;
    for(const auto& stack:player.Snapshot().inventory) {
        const auto item=player.Definitions().items.find(stack.formId);
        if((stack.equipped||!requireEquipped)&&stack.count>0&&item!=player.Definitions().items.end()&&
           item->second.kind==fo3player::ItemKind::Armour&&
           (item->second.bipedMask&fo3appearance::PipboySlot))return true;
    }
    return false;
}
void SynchronizeFo3PipboyEquipment() {
  auto *session = GetFo3PlayerSession();
  if (!session)
    return;
  auto &player = session->player;
  if (gPipAppearanceRevision == player.Revision())
    return;
  std::string model;
  for (const auto &stack : player.Snapshot().inventory) {
    auto item = player.Definitions().items.find(stack.formId);
    if (stack.equipped && item != player.Definitions().items.end() &&
        item->second.kind == fo3player::ItemKind::Armour &&
        (item->second.bipedMask & 4u))
      model = player.PlayerFemale()&&!item->second.femaleModel.empty()?item->second.femaleModel:item->second.model;
  }
  const bool worn=PlayerWearsFo3Pipboy(player);
  if (gPipAppearanceRevision != UINT64_MAX && (model != gPipAppearanceModel||
      gPipAppearanceFemale!=player.PlayerFemale()||gPipAppearanceRace!=player.PlayerRace()||
      gPipAppearanceWorn!=worn)) {
    gPipEquipmentChanged = true;
    gQ210PlayerBodyAttempted = false;
    gQ210PlayerBodyReady = false;
  }
  gPipAppearanceModel = model;gPipAppearanceFemale=player.PlayerFemale();gPipAppearanceRace=player.PlayerRace();
  gPipAppearanceWorn=worn;
  gPipAppearanceRevision = player.Revision();
}
void UpdateFo3PipboyMount(const Q213ArmPose &pose) {
  gPipSolved = false;
  if (!gPipAppearanceWorn || !gPipAnchorReady || !gPipSurface.valid || !pose.solved)
    return;
  gPipShoulder = pose.shoulder;
  gPipHand = pose.hand;
  // The device is authored on Bip01 L ForeTwist, so use the same solved
  // forearm-twist transform as that bone. Keep the casing rigid while allowing
  // its centre to inherit any arm-length retarget.
  fo3vr::Delta mountBone;
  std::copy(pose.foreTwist.r,pose.foreTwist.r+9,mountBone.rotation.begin());
  mountBone.translation=VrPoint(pose.foreTwist.t);
  mountBone.pivot=VrPoint(pose.foreTwist.stretchPivot);
  mountBone.axis=VrPoint(pose.foreTwist.stretchAxis);mountBone.scale=pose.foreTwist.axialScale;
  Vec3 modelCenter{gPipSurface.center.x / FO3_UNITS_PER_METRE,
                   FLOOR_Y + gPipSurface.center.z / FO3_UNITS_PER_METRE,
                   SCENE_FORWARD - gPipSurface.center.y / FO3_UNITS_PER_METRE};
  const auto bindCenter = Q211TransformPoint(gPipBind.data(), modelCenter);
  const auto rigid=RuntimeDelta(fo3vr::RigidMount(mountBone,VrPoint(bindCenter)));
  auto delta = fo3anim::Identity();
  for (int c = 0; c < 3; ++c)
    for (int r = 0; r < 3; ++r)
      delta[c * 4 + r] = rigid.r[r * 3 + c];
  delta[12] = rigid.t.x;
  delta[13] = rigid.t.y;
  delta[14] = rigid.t.z;
  fo3anim::Matrix root;
  std::copy(gQ210PlayerRoot, gQ210PlayerRoot + 16, root.begin());
  gPipWorld = fo3anim::Multiply(root, fo3anim::Multiply(delta, gPipBind));
  gPipSolved = true;
}
#include "ui/pipboy/fo3-pipboy-runtime.inc"
// Player packages use the same original INAM/IDLA/KF data as NPC packages. Their
// skeletal pose can override avatar IK, but never the tracked OpenXR camera.
struct QScriptPlayerAnimation {
    const fo3player::Player* owner=nullptr;uint64_t generation=0,serial=UINT64_MAX;
    uint32_t package=0;double started=0;bool valid=false;
    fo3anim::Clip clip;fo3anim::Pose pose;
};
QScriptPlayerAnimation gScriptPlayerAnimation;
bool QPrepareScriptPlayerAnimation(){
    auto& state=gScriptPlayerAnimation;
    if(!gPlayerSession||gVrSkeleton.bones.empty())return false;
    auto& player=gPlayerSession->player;const auto& defs=player.Definitions().pipboy;
    const auto scripts=player.Snapshot().scriptPackages.find(fo3player::PlayerRef);
    uint32_t package=0;
    if(scripts!=player.Snapshot().scriptPackages.end())for(auto id:scripts->second){
        const auto found=defs.packages.find(id);if(found==defs.packages.end())continue;
        fo3dialogue::Context context;context.player=&player;std::string error;
        fo3dialogue::ReferenceContext(player,fo3player::PlayerRef,context.speaker);context.target=context.speaker;
        if(fo3dialogue::Conditions(found->second.conditions,context,error)){package=id;break;}
    }
    if(state.owner!=&player||state.generation!=player.ScriptRuntimeGeneration()||state.package!=package){
        state={};state.owner=&player;state.generation=player.ScriptRuntimeGeneration();state.package=package;
        state.started=player.ScriptRuntimeSeconds();
        if(package){const auto& definition=defs.packages.at(package);
            auto idles=definition.idleAnimations;
            if(definition.procedureIdles[0])idles.insert(idles.begin(),definition.procedureIdles[0]);
            for(auto idle:idles){const auto model=defs.idleModels.find(idle);std::vector<uint8_t> bytes;
                if(model!=defs.idleModels.end()&&LoadFalloutMeshFile(model->second,bytes)&&fo3anim::DecodeClip(bytes,state.clip)){
                    fo3anim::BindClip(gVrSkeleton,state.clip,state.pose);state.valid=true;break;
                }
            }
            Q6H_LOGI("PLAYER SCRIPT PACKAGE: package=%08X originalKf=%d trackedCameraUnchanged=1",package,state.valid?1:0);
        }
    }
    if(!state.valid)return false;
    if(state.serial!=gQ211TrackingSerial){
        state.serial=gQ211TrackingSerial;
        fo3anim::Sample(gVrSkeleton,state.clip,std::max(0.,player.ScriptRuntimeSeconds()-state.started),state.pose,nullptr,
                        fo3anim::RootPolicy::Furniture,nullptr,fo3anim::Playback::Clamp);
    }
    return true;
}
void Q211UpdatePlayerRig(bool finalPose=false) {
    // Interaction first uses current tracking. Rendering is solved after the
    // weapon/loose-body step, and is the only owner that publishes skin poses.
    static uint64_t preparedSerial=UINT64_MAX,preparedRevision=UINT64_MAX;
    static std::array<fo3vr::ArmState,2> beforeSolve;
    if(finalPose){
        if(gQ211LastSkinnedSerial==gQ211TrackingSerial)return;
        gQ211LastSkinnedSerial=gQ211TrackingSerial;
        if(preparedSerial==gQ211TrackingSerial&&preparedRevision==gQ211RigRevision){gVrArmState[0]=beforeSolve[0];gVrArmState[1]=beforeSolve[1];}
    }else{
        if(preparedSerial==gQ211TrackingSerial&&preparedRevision==gQ211RigRevision)return;
        preparedSerial=gQ211TrackingSerial;preparedRevision=gQ211RigRevision;beforeSolve={gVrArmState[0],gVrArmState[1]};
    }
    if (gQ211PlayerRigParts.empty()) return;

    const auto poseStarted=fqopaque::Clock::now();
    float invRoot[16]{};
    if (!Q2016InvertAffine(gQ210PlayerRoot, invRoot)) return;

    Vec3 leftTargetWorld{
        gQ210LeftHand[0], gQ210LeftHand[1], gQ210LeftHand[2]};
    Vec3 rightTargetWorld{
        gQ210RightHand[0], gQ210RightHand[1], gQ210RightHand[2]};

    auto contactHand=[&](int h,Vec3 target,bool valid){
        if(!finalPose)return target; // Never feed last frame's physical palm back into tracking targets.
        static fo3rigid::V previous[2]{};static bool ready[2]{};
        if(!valid){ready[h]=false;return target;}
        fo3rigid::M palm;
        if(fo3rigid::Live().GripPalm(h,palm)){previous[h]={palm[12],palm[13]-.035f,palm[14]};ready[h]=true;return Vec3{palm[12],palm[13],palm[14]};}
        const fo3rigid::V desired{target.x,target.y-.035f,target.z};
        fo3rigid::V resolved=desired,normal;
        if(ready[h]&&Q211Length(Q211Sub(target,{previous[h][0],previous[h][1]+.035f,previous[h][2]}))<.5f)
            fo3rigid::Live().SweepCapsule(previous[h],desired,.035f,.07f,resolved,normal,-1.f,gVrPoseDt);
        previous[h]=resolved;ready[h]=true;return Vec3{resolved[0],resolved[1]+.035f,resolved[2]};
    };
    leftTargetWorld=contactHand(0,leftTargetWorld,gQ210LeftHandValid);
    rightTargetWorld=contactHand(1,rightTargetWorld,gQ210RightHandValid);
    const Vec3 leftTarget=Q211TransformPoint(invRoot,leftTargetWorld);
    const Vec3 rightTarget=Q211TransformPoint(invRoot,rightTargetWorld);
    // The rendered hand follows the physical grip orientation; controller
    // targets remain raw and independent in both clutter and weapon drivers.
    float renderQuat[2][4];
    std::copy(gQ218LeftHandQuat,gQ218LeftHandQuat+4,renderQuat[0]);
    std::copy(gQ218RightHandQuat,gQ218RightHandQuat+4,renderQuat[1]);
    for(int h=0;h<2;++h){fo3rigid::M physical;
        if(!finalPose||!fo3rigid::Live().GripPalm(h,physical))continue;
        const float rotation[9]{physical[0],physical[4],physical[8],physical[1],physical[5],physical[9],physical[2],physical[6],physical[10]};
        const auto q=fo3anim::QuaternionFromMatrix(rotation);renderQuat[h][0]=q[1];renderQuat[h][1]=q[2];renderQuat[h][2]=q[3];renderQuat[h][3]=q[0];
    }
    // Q21.11: match the actual OpenXR grip basis exactly.
    // +X is away from the left palm / into the right palm.
    // -Z is the across-hand direction from little finger to thumb.
    const Vec3 leftIntoPalmWorld =
        Q218RotateQuaternion(renderQuat[0], Vec3{-1.0f, 0.0f, 0.0f});
    const Vec3 rightIntoPalmWorld =
        Q218RotateQuaternion(renderQuat[1], Vec3{1.0f, 0.0f, 0.0f});
    const Vec3 leftAcrossWorld =
        Q218RotateQuaternion(renderQuat[0], Vec3{0.0f, 0.0f, -1.0f});
    const Vec3 rightAcrossWorld =
        Q218RotateQuaternion(renderQuat[1], Vec3{0.0f, 0.0f, -1.0f});

    const Vec3 leftPalmRoot =
        Q211NormalizeSafe(Q218TransformVector(invRoot, leftIntoPalmWorld));
    const Vec3 rightPalmRoot =
        Q211NormalizeSafe(Q218TransformVector(invRoot, rightIntoPalmWorld));
    const Vec3 leftAcrossRoot =
        Q211NormalizeSafe(Q218TransformVector(invRoot, leftAcrossWorld));
    const Vec3 rightAcrossRoot =
        Q211NormalizeSafe(Q218TransformVector(invRoot, rightAcrossWorld));

    Q220HandBasis q220LeftAuthoredBasis;
    Q220HandBasis q220RightAuthoredBasis;
    const bool q220LeftBasisReady =
        Q220FindAuthoredHandBasis(true, q220LeftAuthoredBasis);
    const bool q220RightBasisReady =
        Q220FindAuthoredHandBasis(false, q220RightAuthoredBasis);

    Q213ArmPose q213LeftPose,q213RightPose;
    gVrSolvedArms[0]={};gVrSolvedArms[1]={};
    if(gQ210LeftHandValid)q213LeftPose=Q213SolveMasterArm(true,leftTarget,q220LeftAuthoredBasis,leftAcrossRoot,leftPalmRoot,q220LeftBasisReady,finalPose);
    else gVrArmState[0]={};
    if(gQ210RightHandValid)q213RightPose=Q213SolveMasterArm(false,rightTarget,q220RightAuthoredBasis,rightAcrossRoot,rightPalmRoot,q220RightBasisReady);
    else gVrArmState[1]={};

    UpdateFo3PipboyMount(q213LeftPose);
    fqactor::player.pose+=fqopaque::Micros(poseStarted);
    if(finalPose){
    const auto fingerStarted=fqopaque::Clock::now();
    static const std::unordered_map<std::string,Q211Delta> emptyFingerPose;
    const auto& q217LeftFingerPose =
        q213LeftPose.solved
            ? Q217BuildFingerPose(
                  true, q220LeftAuthoredBasis,
                  Fo3ClosedFist(0)?gQ217FingerGrip[0]:gQ217FingerTrigger[0], gQ217TriggerTouched[0],
                  gQ217FingerGrip[0], gQ217ThumbTouched[0],q213LeftPose.handDelta)
            : emptyFingerPose;
    const auto& q217RightFingerPose =
        q213RightPose.solved
            ? Q217BuildFingerPose(
                  false, q220RightAuthoredBasis,
                  Fo3ClosedFist(1)?gQ217FingerGrip[1]:gQ217FingerTrigger[1], gQ217TriggerTouched[1],
                  gQ217FingerGrip[1], gQ217ThumbTouched[1],q213RightPose.handDelta)
            : emptyFingerPose;

    fqactor::player.fingers+=fqopaque::Micros(fingerStarted);

    static std::vector<Q211Delta> deltas;
    const bool scriptedPlayer=QPrepareScriptPlayerAnimation();
    const bool podPose=gPlayerSeat.seated&&!gPlayerSeat.sitting.lowerBody.empty()&&!scriptedPlayer;
    fo3anim::Matrix seatFromWorld{};
    if(podPose)std::copy_n(invRoot,16,seatFromWorld.begin());
    std::array<fo3vr::CrouchLeg,2> legs{};
    for(int side=0;side<2&&!scriptedPlayer&&!podPose;++side){
        const auto& bones=gPlayerLegRig.bones[side];
        const auto offset=gPlayerLegRig.worldOffsets[side];
        if(bones[0]<0||bones[1]<0||bones[2]<0||
           (gPlayerSneakDrop<=.001f&&fo3vr::Length(gVrLean)<=.001f&&fo3vr::Length(offset)<=.001f))continue;
        const auto foot=VrPoint(VrSkeletonPoint(bones[2]));
        const auto step=fo3vr::Rotate(fo3vr::Axis({0,1,0},-gQ213TorsoYaw),offset);
        legs[side]=fo3vr::SolvePlantedLeg(VrPoint(VrSkeletonPoint(bones[0])),VrPoint(VrSkeletonPoint(bones[1])),
            foot,fo3vr::Rotate(gVrFootRotation,foot+step)+gVrFootOffset,gVrFootRotation);
    }
    for (Q211PlayerRigPart& part : gQ211PlayerRigParts) {
        if (part.gpuIndex >= gQ210PlayerBody.size() ||
            part.skin.palette.empty()) {
            continue;
        }

        const auto bonesStarted=fqopaque::Clock::now();
        deltas.resize(part.bones.size());std::fill(deltas.begin(),deltas.end(),Q211Delta{});
        Q213AssignArmPoseToPart(
            part, q213LeftPose, q213RightPose, deltas);

        for(int side=0;side<2;++side){
            const auto& pose=legs[side];
            if(!pose.valid)continue;
            const Q211Delta poseDeltas[]={RuntimeDelta(pose.thigh),RuntimeDelta(pose.calf),RuntimeDelta(pose.foot)};
            for(size_t joint=0;joint<3;++joint)
                for(size_t slot:part.legSlots[side][joint])deltas[slot]=poseDeltas[joint];
        }
        // Layer authored-finger-space curls before the already-solved hand
        // transform. Finger articulation cannot alter the canonical arm solve.
        for (size_t boneIndex = 0u;
             boneIndex < part.bones.size();
             ++boneIndex) {
            const std::string& lower =
                part.boneNames[boneIndex];
            const auto leftFinger =
                q217LeftFingerPose.find(lower);
            if (leftFinger != q217LeftFingerPose.end()) {
                deltas[boneIndex] = Q218ComposeRigid(
                    leftFinger->second, deltas[boneIndex]);
                continue;
            }
            const auto rightFinger =
                q217RightFingerPose.find(lower);
            if (rightFinger != q217RightFingerPose.end()) {
                deltas[boneIndex] = Q218ComposeRigid(
                    rightFinger->second, deltas[boneIndex]);
            }
        }

        // Position deltas retain axial stretch; directions retain the original
        // rotation-only policy. Evaluate affine matrices once per palette bone.
        for(size_t slot=0;slot<part.skin.mapping.sources.size();++slot) {
            const auto& delta=deltas[part.skin.mapping.sources[slot]];
            fqskin::Matrix position=fqskin::Identity(),direction=fqskin::Identity();
            const auto origin=Q211ApplyDelta(delta,{0,0,0});
            const Vec3 unit[3]={{1,0,0},{0,1,0},{0,0,1}};
            for(int c=0;c<3;++c) {
                const auto p=Q211Sub(Q211ApplyDelta(delta,unit[c]),origin);
                const auto d=Q211ApplyDeltaVector(delta,unit[c]);
                position[c*4]=p.x;position[c*4+1]=p.y;position[c*4+2]=p.z;
                direction[c*4]=d.x;direction[c*4+1]=d.y;direction[c*4+2]=d.z;
            }
            position[12]=origin.x;position[13]=origin.y;position[14]=origin.z;
            if(podPose){
                const auto source=part.skin.mapping.sources[slot];
                const auto bone=gPlayerSeat.sitting.lowerBody.find(part.bones[source].name);
                if(bone!=gPlayerSeat.sitting.lowerBody.end()){
                    position=fo3anim::Multiply(seatFromWorld,bone->second);
                    direction=position;direction[12]=direction[13]=direction[14]=0;
                }
            }
            if(scriptedPlayer){
                const auto source=part.skin.mapping.sources[slot];
                const int bone=fo3anim::FindBone(gVrSkeleton,part.bones[source].name);
                if(bone>=0&&size_t(bone)<gScriptPlayerAnimation.pose.delta.size()){
                    const float bindToScene[16]{1,0,0,0,0,1,0,0,0,0,1,0,0,FLOOR_Y,SCENE_FORWARD,1};
                    fo3anim::Matrix scene{};
                    if(fo3dooranim::ModelDeltaToScene(bindToScene,FO3_UNITS_PER_METRE,gScriptPlayerAnimation.pose.delta[size_t(bone)],scene)){
                        position=scene;direction=scene;direction[12]=direction[13]=direction[14]=0;
                    }
                }
            }
            fqskin::Pack(part.skin.palette[slot+1],position,direction);
        }
        fqactor::player.bones+=fqopaque::Micros(bonesStarted);
        QActorUploadSkin(gQ210PlayerBody[part.gpuIndex],part.skin,fqactor::player,true);
    }

    } // Publish fingers/palettes only for the final post-physics render pose.

    // Interaction uses the same exact Hand-weighted palm as the wrist solver,
    // transformed by the canonical hand delta. There is no second hand solve.
    Vec3 q222LeftGrabPalmRest{};
    Vec3 q222RightGrabPalmRest{};
    float q222LeftGrabPalmWeight = 0.0f;
    float q222RightGrabPalmWeight = 0.0f;
    static std::string q222LeftGrabPalmSource,q222RightGrabPalmSource;

    const bool q222LeftGrabAnchorReady =
        Q222FindVisibleGrabPalmAnchor(
            true,
            q222LeftGrabPalmRest,
            q222LeftGrabPalmWeight,
            q222LeftGrabPalmSource);
    const bool q222RightGrabAnchorReady =
        Q222FindVisibleGrabPalmAnchor(
            false,
            q222RightGrabPalmRest,
            q222RightGrabPalmWeight,
            q222RightGrabPalmSource);

    Vec3 q221LeftPalmWorld{};
    Vec3 q221RightPalmWorld{};
    const bool q221LeftPalmValid =
        gQ210LeftHandValid &&
        q213LeftPose.solved &&
        q222LeftGrabAnchorReady;
    const bool q221RightPalmValid =
        gQ210RightHandValid &&
        q213RightPose.solved &&
        q222RightGrabAnchorReady;

    if (q221LeftPalmValid) {
        const Vec3 posedPalmRoot =
            Q211ApplyDelta(
                q213LeftPose.handDelta,
                q222LeftGrabPalmRest);
        q221LeftPalmWorld =
            Q211TransformPoint(
                gQ210PlayerRoot,
                posedPalmRoot);
    }
    if (q221RightPalmValid) {
        const Vec3 posedPalmRoot =
            Q211ApplyDelta(
                q213RightPose.handDelta,
                q222RightGrabPalmRest);
        q221RightPalmWorld =
            Q211TransformPoint(
                gQ210PlayerRoot,
                posedPalmRoot);
    }

    // Gameplay shoulder zone shares the canonical shoulder/clavicle solution.
    gShoulderZone.ready=gVrArms[1].valid;
    if(gShoulderZone.ready) {
        const auto anchor=Q211TransformPoint(gQ210PlayerRoot,
            q213RightPose.solved?q213RightPose.shoulder:RuntimePoint(gVrArms[1].shoulder));
        gShoulderZone.shoulder={anchor.x,anchor.y,anchor.z};
        gShoulderZone.right={gQ210PlayerRoot[0]/Fo3PlayerTrackingScale(),0,gQ210PlayerRoot[2]/Fo3PlayerTrackingScale()};
        gShoulderZone.rear={gQ210PlayerRoot[8]/Fo3PlayerTrackingScale(),0,gQ210PlayerRoot[10]/Fo3PlayerTrackingScale()};
    }
    gLeftShoulderZone=gShoulderZone;
    gLeftShoulderZone.ready=gVrArms[0].valid&&gShoulderZone.ready;
    if(gLeftShoulderZone.ready){
        const auto anchor=Q211TransformPoint(gQ210PlayerRoot,
            q213LeftPose.solved?q213LeftPose.shoulder:RuntimePoint(gVrArms[0].shoulder));
        gLeftShoulderZone.shoulder={anchor.x,anchor.y,anchor.z};
    }
    gWeaponPalmValid[0]=q221LeftPalmValid;gWeaponPalm[0]=q221LeftPalmWorld;
    gWeaponPalmValid[1]=q221RightPalmValid;gWeaponPalm[1]=q221RightPalmWorld;


}

#include "weapons/fo3-weapon-runtime.inc"
#include "weapons/fo3-unarmed-runtime.inc"

void Q210DeletePlayerBody(bool equipmentChange=false) {
    ResetFo3Pipboy();gPipAnchorReady=false;gPipSurface={};
    for (GpuObject& object : gQ210PlayerBody) {
        QActorDeleteSkin(object);
        if (Q2017ReleaseSharedGeometry(object)) continue;
        if (object.vbo) glDeleteBuffers(1, &object.vbo);
        if (object.q236IndexBuffer) glDeleteBuffers(1,&object.q236IndexBuffer);
        if (object.vao) glDeleteVertexArrays(1, &object.vao);
        object.vbo = 0u;
        object.vao = 0u;
    }
    gQ210PlayerBody.clear();
    gQ211PlayerRigParts.clear();
    ++gQ211RigRevision;
    gQ211LastSkinnedSerial = ~0ull;
    gVrArms[0]={};gVrArms[1]={};gVrArmState[0]={};gVrArmState[1]={};gVrSkeleton={};gScriptPlayerAnimation={};gVrEyeAnchorValid=false;
    if(!equipmentChange){gVrTorso=fo3vr::TorsoState{};gQ213TorsoYawReady=false;}
    gQ217FingerRig[0] = {};
    gQ217FingerRig[1] = {};
    if(!equipmentChange)Q220ResetGrabState();
    gQ210PlayerBodyReady = false;
}

bool Q215IsDismemberCap(uint16_t bodyPart) {
    return (bodyPart >= 101u && bodyPart <= 113u) ||
           (bodyPart >= 201u && bodyPart <= 213u);
}

size_t Q215SuppressPlayerGoreCaps(Fo3StaticNifMesh& mesh) {
    return Fo3SuppressIntactGoreCaps(mesh);
}

void Q230DeleteNpcActors() {
    // Lane zero may belong to scripted speech across a same-cell refresh.
    if(Fo3DialogueFocus())EndFo3Dialogue("actor unload");
    for (auto& actor : gQ230NpcActors) {fo3rigid::Live().RemoveRagdoll(actor.source.refFormId);Q74DeleteGpuObjects(actor.objects);}
    gQ230NpcActors.clear();
    gPlayerDetectionShot=gPlayerDetectionStep={};
    gQ230HealthBars.Clear();
    fo3healthui::Shutdown();
}

void Q230ConvertBethesdaRotation(
        float rx, float ry, float rz,
        float& outRx, float& outRy, float& outRz) {
    // Exact conversion used by the existing Wasteland placement loader.
    const float sx=std::sin(rx), cx=std::cos(rx);
    const float sy=std::sin(ry), cy=std::cos(ry);
    const float sz=std::sin(rz), cz=std::cos(rz);
    const float m00=cy*cz;
    const float m01=sz*cy;
    const float m10=sx*sy*cz-sz*cx;
    const float m11=sx*sy*sz+cx*cz;
    const float m20=sx*sz+sy*cx*cz;
    const float m21=-sx*cz+sy*sz*cx;
    const float m22=cx*cy;
    outRy=std::asin(std::clamp(-m20,-1.0f,1.0f));
    const float cosY=std::cos(outRy);
    if(std::fabs(cosY)>1.0e-5f){
        outRx=std::atan2(m21,m22);
        outRz=std::atan2(m10,m00);
    } else {
        outRx=0.0f;
        outRz=std::atan2(-m01,m11);
    }
}

fo3anim::Matrix Q230PlacementMatrix(const Fo3WorldPlacement& placement);

bool Q230BuildNpcActor(const Fo3NpcActorQ230& source, Q230ActorVisual& visual,bool headOnly=false) {
    visual.source = source;
    visual.runtime.reference=source.refFormId;
    visual.runtime.authoredYaw=visual.runtime.yaw=visual.runtime.returnYaw=-source.rz;
    const Fo3NpcActorQ230* npc = &visual.source;
    std::vector<uint8_t> bytes;
    if (LoadFalloutMeshFile(source.skeletonModel, bytes) &&
        !fo3anim::DecodeSkeleton(bytes, visual.skeleton)) visual.skeleton = {};
    if(headOnly&&visual.skeleton.bones.empty())return false;
    const std::string idle=headOnly?std::string{}:Fo3ActorClipPath(source.skeletonModel,"mtidle",source.creature);
    if (!idle.empty() && LoadFalloutMeshFile(idle, bytes))
        fo3anim::DecodeClip(bytes, visual.clip);
    if(source.creature&&visual.clip.tracks.empty()){
        const auto nested=Fo3ActorClipPath(source.skeletonModel,"mtidle",false);
        if(LoadFalloutMeshFile(nested,bytes))fo3anim::DecodeClip(bytes,visual.clip);
    }
    if (!visual.skeleton.bones.empty() && !visual.clip.tracks.empty())
        fo3anim::BindClip(visual.skeleton, visual.clip, visual.pose);
    std::vector<std::string> models;
    std::vector<std::string> faceGenModels;
    auto samePath=[](const std::string& a,const std::string& b){
        return a.size()==b.size() && Q210EndsWithInsensitive(a,b);
    };
    auto addModel=[&](const std::string& path){
        if(path.empty()) return;
        for(const std::string& existing:models)
            if(samePath(existing,path)) return;
        models.push_back(path);
    };
    auto addFaceGenModel=[&](const std::string& path){
        if(path.empty()) return;
        addModel(path);
        for(const std::string& existing:faceGenModels)
            if(samePath(existing,path)) return;
        faceGenModels.push_back(path);
    };

    for(const auto& path:npc->creatureModels)addModel(path);
    uint32_t q236EquippedMask=0u;
    std::vector<const Fo3NpcVisualItemQ230*> equippedItems;
    std::unordered_set<std::string> equippedModels;
    for(const Fo3NpcVisualItemQ230& item:npc->inventory){
        if(item.recordType=="ARMO" && item.count>0 && !item.modelPath.empty() &&
           (q236EquippedMask & item.bipedMask)==0u){
            equippedItems.push_back(&item);
            equippedModels.insert(item.modelPath);
            if(item.bipedMask & fo3appearance::HeadEquipmentMask) addFaceGenModel(item.modelPath);
            else addModel(item.modelPath);
            q236EquippedMask|=item.bipedMask;
        }
    }

    if(!headOnly){
        // Explicit equipment has priority over add-on slots supplied by another item.
        for(const auto* item:equippedItems){
            for(const auto& part:item->addons){
                if(part.slots&q236EquippedMask)continue;
                addModel(part.model);
                q236EquippedMask|=part.slots;
            }
        }
    }
    if(!npc->raceHeadModels.empty()){
        for(const std::string& path:npc->raceHeadModels)
            addFaceGenModel(path);
    } else {
        addFaceGenModel(npc->raceHeadModel);
    }
    if((q236EquippedMask & 2u)==0u||(q236EquippedMask & 0x400u)) addFaceGenModel(npc->hairModel);
    for(const std::string& path:npc->headPartModels)
        addFaceGenModel(path);

    // Fallout equipment slots: 0x4 Upper Body, 0x8 Left Hand,
    // 0x10 Right Hand. Only add uncovered RACE body pieces.
    if(!headOnly && npc->raceBodyModels.size()>0u &&
       (q236EquippedMask & 0x00000004u)==0u)
        addFaceGenModel(npc->raceBodyModels[0u]);
    if(!headOnly && npc->raceBodyModels.size()>1u &&
       (q236EquippedMask & 0x00000008u)==0u)
        addFaceGenModel(npc->raceBodyModels[1u]);
    if(!headOnly && npc->raceBodyModels.size()>2u &&
       (q236EquippedMask & 0x00000010u)==0u)
        addFaceGenModel(npc->raceBodyModels[2u]);

    auto isArmorModel=[&](const std::string& path){
        for(const Fo3NpcVisualItemQ230& item:npc->inventory)
            if(item.recordType=="ARMO" &&
               equippedModels.count(item.modelPath)!=0u &&
               samePath(path,item.modelPath)) return true;
        return false;
    };
    auto isRaceBodyModel=[&](const std::string& path)->int {
        for(size_t slot=0u;slot<npc->raceBodyModels.size() && slot<3u;++slot)
            if(!npc->raceBodyModels[slot].empty() &&
               samePath(path,npc->raceBodyModels[slot]))
                return static_cast<int>(slot);
        return -1;
    };

    auto isFaceGenModel=[&](const std::string& path){
        for(const std::string& candidate:faceGenModels)
            if(samePath(path,candidate)) return true;
        return false;
    };
    auto isEyeModel=[&](const std::string& path){
        if(npc->raceHeadModels.size()<8u) return false;
        return (!npc->raceHeadModels[6].empty() &&
                samePath(path,npc->raceHeadModels[6])) ||
               (!npc->raceHeadModels[7].empty() &&
                samePath(path,npc->raceHeadModels[7]));
    };

    auto isHairTintModel=[&](const std::string& path){
        if(!npc->hairModel.empty() && samePath(path,npc->hairModel))
            return true;
        for(const std::string& hp:npc->headPartModels)
            if(!hp.empty() && samePath(path,hp)) return true;
        return false;
    };

    // Q23.5: Fallout's RACE head table owns the head-part texture selection.
    // Do not depend on the texture string embedded inside a generic NIF.  In
    // AfricanAmerican, HeadHuman.NIF owns both the Head and Ear face-data
    // parts: shape 0 uses INDX 0 HeadHuman.dds and shape 1 uses INDX 1
    // EarsHuman.dds. The remaining model-bearing slots map one-to-one.
    auto q235RaceTextureForPart =
        [&](const std::string& path, uint32_t shapeIndex)->std::string {
            if(npc->raceHeadModels.empty() ||
               npc->raceHeadTextures.empty()) return {};

            if(npc->raceHeadModels.size()>0u &&
               !npc->raceHeadModels[0].empty() &&
               samePath(path,npc->raceHeadModels[0])){
                if(shapeIndex==0u &&
                   npc->raceHeadTextures.size()>0u)
                    return npc->raceHeadTextures[0];
                if(shapeIndex==1u &&
                   npc->raceHeadTextures.size()>1u)
                    return npc->raceHeadTextures[1];
                return {};
            }

            for(size_t slot=2u;
                slot<npc->raceHeadModels.size() &&
                slot<npc->raceHeadTextures.size();
                ++slot){
                if(!npc->raceHeadModels[slot].empty() &&
                   samePath(path,npc->raceHeadModels[slot]))
                    return npc->raceHeadTextures[slot];
            }
            return {};
        };
    auto combineFaceGen=[](const std::vector<float>& race,
                           const std::vector<float>& npc){
        const size_t count=std::max(race.size(),npc.size());
        std::vector<float> out(count,0.0f);
        for(size_t i=0u;i<count;++i){
            if(i<race.size()) out[i]+=race[i];
            if(i<npc.size()) out[i]+=npc[i];
        }
        return out;
    };

    const std::vector<float> q234FaceSym=
        combineFaceGen(npc->raceFaceGenGeometrySymmetric,
                       npc->faceGenGeometrySymmetric);
    const std::vector<float> q234FaceAsym=
        combineFaceGen(npc->raceFaceGenGeometryAsymmetric,
                       npc->faceGenGeometryAsymmetric);
    const std::vector<float> q234FaceTex=
        combineFaceGen(npc->raceFaceGenTextureSymmetric,
                       npc->faceGenTextureSymmetric);

    // Q23.7: evaluate the RACE Body Texture Model (.egt) against each
    // authored body/hand base map. FaceGen body statistics are designed to be
    // effectively constant below the neck, so the same body SCM coordinate is
    // valid across the actor's exposed skin maps.
    std::vector<std::string> q237RaceBodyGeneratedKeys(
        npc->raceBodyTextures.size());
    size_t q237BodyEgtTextures=0u;
    size_t q237BodyEgtPixels=0u;
    if(!headOnly&&!npc->raceBodyTextureModel.empty() && !q234FaceTex.empty()){
        for(size_t slot=0u;
            slot<npc->raceBodyTextures.size() && slot<3u;
            ++slot){
            const std::string& base=npc->raceBodyTextures[slot];
            if(base.empty()) continue;
            Fo3FaceGenTextureQ234 generated;
            if(!LoadFo3FaceGenTextureQ234(
                    npc->raceBodyTextureModel,
                    base,q234FaceTex,generated)) continue;

            const std::string key=
                "__q237_bodyfacegen__/"+
                std::to_string(npc->baseFormId)+"/"+
                std::to_string(slot)+".dds";
            Fo3RgbaTexture rgba;
            rgba.width=generated.width;
            rgba.height=generated.height;
            rgba.rgba=std::move(generated.rgba);
            rgba.sourcePath=
                generated.baseTexturePath+" + "+generated.egtPath;
            rgba.format="Q23.7-RaceBody-EGT";
            q237BodyEgtPixels+=
                static_cast<size_t>(rgba.width)*
                static_cast<size_t>(rgba.height);
            visual.generatedTextures[key]=std::move(rgba);
            q237RaceBodyGeneratedKeys[slot]=key;
            ++q237BodyEgtTextures;
        }
    }

    bool q237HeadAnchorReady=false;
    size_t q237RigidHeadAttachedShapes=0u;

    size_t cpuShapes=0u;
    size_t gpuShapes=0u;
    size_t triangles=0u;
    size_t faceGenEgmAssets=0u;
    size_t faceGenMorphedShapes=0u;
    size_t faceGenMorphedVertices=0u;
    size_t faceGenTextureShapes=0u;
    size_t faceGenTexturePixels=0u;
    size_t eyeTextureOverrides=0u;
    size_t hairTextureOverrides=0u;
    size_t hairTintShapes=0u;
    size_t raceBodyTextureOverrides=0u;
    size_t armorSkinFallbackOverrides=0u;
    float rx=0.0f, ry=0.0f, rz=0.0f;
    Q230ConvertBethesdaRotation(
        npc->rx,npc->ry,npc->rz,rx,ry,rz);

    auto q233RebuildBasis=[](CpuObject& part){
        const size_t vertexCount=part.positionsGame.size();
        if(vertexCount==0u) return;
        std::vector<Vec3> normals(vertexCount);
        std::vector<Vec3> tangents(vertexCount);
        std::vector<Vec3> bitangents(vertexCount);
        const size_t triCount=part.mesh.indices.size()/3u;
        for(size_t tri=0u;tri<triCount;++tri){
            const uint32_t ia=part.mesh.indices[tri*3u+0u];
            const uint32_t ib=part.mesh.indices[tri*3u+1u];
            const uint32_t ic=part.mesh.indices[tri*3u+2u];
            if(ia>=vertexCount||ib>=vertexCount||ic>=vertexCount) continue;
            const Vec3 a=part.positionsGame[ia];
            const Vec3 b=part.positionsGame[ib];
            const Vec3 c=part.positionsGame[ic];
            const Vec3 e1=Q211Sub(b,a);
            const Vec3 e2=Q211Sub(c,a);
            const Vec3 n=Q211Cross(e1,e2);
            normals[ia]=Q211Add(normals[ia],n);
            normals[ib]=Q211Add(normals[ib],n);
            normals[ic]=Q211Add(normals[ic],n);

            if(part.mesh.texcoords.size()==vertexCount*2u){
                const float u0=part.mesh.texcoords[ia*2u+0u];
                const float v0=part.mesh.texcoords[ia*2u+1u];
                const float u1=part.mesh.texcoords[ib*2u+0u];
                const float v1=part.mesh.texcoords[ib*2u+1u];
                const float u2=part.mesh.texcoords[ic*2u+0u];
                const float v2=part.mesh.texcoords[ic*2u+1u];
                const float du1=u1-u0, dv1=v1-v0;
                const float du2=u2-u0, dv2=v2-v0;
                const float det=du1*dv2-du2*dv1;
                if(std::fabs(det)>1.0e-8f){
                    const float inv=1.0f/det;
                    const Vec3 t={
                        (e1.x*dv2-e2.x*dv1)*inv,
                        (e1.y*dv2-e2.y*dv1)*inv,
                        (e1.z*dv2-e2.z*dv1)*inv};
                    const Vec3 bt={
                        (e2.x*du1-e1.x*du2)*inv,
                        (e2.y*du1-e1.y*du2)*inv,
                        (e2.z*du1-e1.z*du2)*inv};
                    tangents[ia]=Q211Add(tangents[ia],t);
                    tangents[ib]=Q211Add(tangents[ib],t);
                    tangents[ic]=Q211Add(tangents[ic],t);
                    bitangents[ia]=Q211Add(bitangents[ia],bt);
                    bitangents[ib]=Q211Add(bitangents[ib],bt);
                    bitangents[ic]=Q211Add(bitangents[ic],bt);
                }
            }
        }
        for(size_t i=0u;i<vertexCount;++i){
            const Vec3 n=Q211NormalizeSafe(normals[i],{0.0f,1.0f,0.0f});
            Vec3 t=tangents[i];
            t=Q211Sub(t,Q211Mul(n,Q211Dot(n,t)));
            t=Q211NormalizeSafe(t,{1.0f,0.0f,0.0f});
            Vec3 bt=Q211NormalizeSafe(Q211Cross(n,t),{0.0f,0.0f,1.0f});
            if(Q211Dot(bt,bitangents[i])<0.0f) bt=Q211Mul(bt,-1.0f);
            part.normalsGame[i]=n;
            part.tangentsGame[i]=t;
            part.bitangentsGame[i]=bt;
        }
    };

    auto q233ApplyMorph=[&](CpuObject& part,
                            const Fo3FaceGenMorphQ233& morph,
                            const fo3face::Tri* tri=nullptr){
        const size_t vertexCount=part.positionsGame.size();
        // EGM includes the TRI's absolute modifier vertices after its
        // rendered vertices. Only the base range belongs in the NIF.
        const size_t modifierVertices=tri&&tri->vertices==vertexCount?tri->modifierVertices:0;
        if(morph.vertexCount!=vertexCount+modifierVertices&&morph.vertexCount!=vertexCount)return false;
        if(morph.deltaXYZ.size()!=size_t(morph.vertexCount)*3u)return false;
        const float* m=part.mesh.geometryDeltaToModel;
        for(size_t i=0u;i<vertexCount;++i){
            const float dx=morph.deltaXYZ[i*3u+0u];
            const float dy=morph.deltaXYZ[i*3u+1u];
            const float dz=morph.deltaXYZ[i*3u+2u];
            Vec3 deltaModel{
                m[0]*dx+m[1]*dy+m[2]*dz,
                m[3]*dx+m[4]*dy+m[5]*dz,
                m[6]*dx+m[7]*dy+m[8]*dz};
            deltaModel=Q211Mul(deltaModel,part.placement.scale);
            deltaModel=ApplyEsmRotation(deltaModel,part.placement);
            part.positionsGame[i]=Q211Add(part.positionsGame[i],deltaModel);
        }
        q233RebuildBasis(part);
        return true;
    };

    auto attachRigidPart=[&](CpuObject& part){
        if(part.mesh.skinned)return false;
        const std::string bone=part.mesh.attachmentBone.empty()?"Bip01 Head":part.mesh.attachmentBone;
        const bool head=fo3appearance::SameModel(bone,"Bip01 Head");
        const bool boneLocal=!head||fo3appearance::BoneLocalFacePart(*npc,part.placement.modelPath,part.mesh.attachmentBone);
        fo3anim::Matrix transform;
        if(!fo3appearance::AttachmentBindTransform(visual.skeleton,
                Q230PlacementMatrix(part.placement),bone,transform,boneLocal))return false;
        if(head)q237HeadAnchorReady=true;
        auto apply=[&](Vec3 value,bool direction){
            const auto v=fo3anim::Point(transform,{value.x,value.y,value.z},direction);
            return Vec3{v[0],v[1],v[2]};
        };
        for(Vec3& p:part.positionsGame) p=apply(p,false);
        for(Vec3& n:part.normalsGame) n=Normalize(apply(n,true));
        for(Vec3& t:part.tangentsGame) t=Normalize(apply(t,true));
        for(Vec3& b:part.bitangentsGame) b=Normalize(apply(b,true));
        return true;
    };

    for(const std::string& path:models){
        Fo3WorldPlacement placement;
        placement.refFormId=npc->refFormId;
        placement.baseFormId=npc->baseFormId;
        placement.baseRecordType=npc->creature?"CREA":"NPC_";
        placement.editorId=npc->editorId;
        placement.modelPath=path;
        placement.x=npc->x;
        placement.y=npc->y;
        placement.z=npc->z;
        placement.rx=rx;
        placement.ry=ry;
        placement.rz=rz;
        placement.scale=npc->scale;

        std::vector<CpuObject> parts;
        if(!BuildCpuObjects(placement,parts)){
            Q6H_LOGW("Q23.7 NPC PART MISS: actor=%s model=%s stage=cpu",
                     npc->editorId.c_str(),path.c_str());
            continue;
        }
        cpuShapes+=parts.size();

        Fo3FaceGenMorphQ233 morph;
        const bool faceGenCandidate=isFaceGenModel(path);
        const bool haveMorph=
            faceGenCandidate &&
            LoadFo3FaceGenMorphQ233(
                path,q234FaceSym,q234FaceAsym,morph);
        if(haveMorph) ++faceGenEgmAssets;

        std::shared_ptr<fo3face::Tri> tri;
        const auto dot=path.rfind('.');
        if(dot!=std::string::npos&&fo3appearance::HeadPart(*npc,path)&&
           LoadFalloutMeshFile(path.substr(0,dot)+".tri",bytes)){
            auto decoded=std::make_shared<fo3face::Tri>();
            std::string error;
            if(fo3face::DecodeTri(bytes,*decoded,error,haveMorph?&morph.deltaXYZ:nullptr)){
                tri=std::move(decoded);
                visual.facialAssets.emplace(path,tri);
            }else Q6H_LOGW("NPC TRI INVALID actor=%08X path=%s reason=%s",source.refFormId,path.c_str(),error.c_str());
        }

        for(CpuObject& part:parts){
            if(!fo3appearance::PipboySleeveShape(part.mesh.shapeName,q236EquippedMask&fo3appearance::PipboySlot))
                continue;
            const bool hair = samePath(path,npc->hairModel);
            if(hair && !fo3appearance::RenderHairShape(part.mesh.shapeName,q236EquippedMask))
                continue;
            Fo3FaceGenMorphQ233 hairMorph;
            const bool haveHairMorph = hair && LoadFo3FaceGenMorphQ233(
                fo3appearance::HairMorphModel(path,part.mesh.shapeName),
                q234FaceSym,q234FaceAsym,hairMorph);
            if((haveHairMorph&&q233ApplyMorph(part,hairMorph))||
               (haveMorph&&q233ApplyMorph(part,morph,tri.get()))){
                ++faceGenMorphedShapes;
                faceGenMorphedVertices+=part.positionsGame.size();
            }

            if(!part.mesh.skinned&&(fo3appearance::HeadPart(*npc,path)||!part.mesh.attachmentBone.empty())) {
                if(attachRigidPart(part)){
                    if(part.mesh.attachmentBone.empty()||fo3appearance::SameModel(part.mesh.attachmentBone,"Bip01 Head"))
                        ++q237RigidHeadAttachedShapes;
                }else if(!part.mesh.attachmentBone.empty())continue;
            }

            const std::string q235RaceTexture=
                q235RaceTextureForPart(path,part.q2016ShapeIndex);
            if(!q235RaceTexture.empty()){
                part.mesh.diffuseTexturePath=q235RaceTexture;
            }
            const auto alternate=npc->headPartDiffuse.find(path);
            if(alternate!=npc->headPartDiffuse.end())
                part.mesh.diffuseTexturePath=alternate->second;

            const int q236BodySlot=isRaceBodyModel(path);
            if(q236BodySlot>=0 &&
               static_cast<size_t>(q236BodySlot)<npc->raceBodyTextures.size() &&
               !npc->raceBodyTextures[static_cast<size_t>(q236BodySlot)].empty()){
                const size_t slot=static_cast<size_t>(q236BodySlot);
                if(slot<q237RaceBodyGeneratedKeys.size() &&
                   !q237RaceBodyGeneratedKeys[slot].empty())
                    part.mesh.diffuseTexturePath=
                        q237RaceBodyGeneratedKeys[slot];
                else
                    part.mesh.diffuseTexturePath=
                        npc->raceBodyTextures[slot];
                ++raceBodyTextureOverrides;
            }

            // Equipped upper-body NIFs can contain exposed-skin shapes whose
            // texture is supplied dynamically by the actor race rather than
            // authored in the armor NIF. Skin shader type/FaceGen flags identify
            // these shapes even when a generic diffuse texture is present.
            if(isArmorModel(path) &&
               !npc->raceBodyTextures.empty() &&
               !npc->raceBodyTextures[0u].empty()){
                const bool q237BaseSkin=
                    !part.mesh.diffuseTexturePath.empty() &&
                    samePath(part.mesh.diffuseTexturePath,
                             npc->raceBodyTextures[0u]);
                if(fo3appearance::SkinMaterial(part.mesh.shaderType,part.mesh.shaderFlags1) || q237BaseSkin){
                    if(!q237RaceBodyGeneratedKeys.empty() &&
                       !q237RaceBodyGeneratedKeys[0u].empty())
                        part.mesh.diffuseTexturePath=
                            q237RaceBodyGeneratedKeys[0u];
                    else
                        part.mesh.diffuseTexturePath=
                            npc->raceBodyTextures[0u];
                    ++armorSkinFallbackOverrides;
                }
            }

            if(isEyeModel(path) && !npc->eyeTexturePath.empty()){
                part.mesh.diffuseTexturePath=npc->eyeTexturePath;
                ++eyeTextureOverrides;
            }

            if(!npc->hairModel.empty() &&
               samePath(path,npc->hairModel) &&
               !npc->hairTexturePath.empty()){
                part.mesh.diffuseTexturePath=npc->hairTexturePath;
                ++hairTextureOverrides;
            }

            // Apply FGTS to the actual RACE Head slot, regardless of whatever
            // generic/default texture the NIF happened to contain internally.
            const bool q235PrimaryHeadShape=
                !npc->raceHeadModels.empty() &&
                !npc->raceHeadModels[0].empty() &&
                samePath(path,npc->raceHeadModels[0]) &&
                part.q2016ShapeIndex==0u &&
                !npc->raceHeadTextures.empty() &&
                !npc->raceHeadTextures[0].empty();
            if(q235PrimaryHeadShape&&!part.mesh.normalTexturePath.empty()){
                auto normal=fo3appearance::FaceNormalMap(npc->raceHeadTextures[0]);
                if(HasFalloutTexture(normal))part.mesh.normalTexturePath=std::move(normal);
            }
            if(q235PrimaryHeadShape && !q234FaceTex.empty()){
                const std::string& q235BaseHeadTexture=
                    npc->raceHeadTextures[0];
                Fo3FaceGenTextureQ234 generated;
                if(LoadFo3FaceGenTextureQ234(
                        path,q235BaseHeadTexture,
                        q234FaceTex,generated)){
                    const std::string key=
                        "__q235_facegen__/"+
                        std::to_string(npc->baseFormId)+"/head.dds";
                    Fo3RgbaTexture rgba;
                    rgba.width=generated.width;
                    rgba.height=generated.height;
                    rgba.rgba=std::move(generated.rgba);
                    rgba.sourcePath=
                        generated.baseTexturePath+" + "+generated.egtPath;
                    rgba.format="Q23.5-FaceGen-EGT";
                    visual.generatedTextures[key]=std::move(rgba);
                    part.mesh.diffuseTexturePath=key;
                    ++faceGenTextureShapes;
                    faceGenTexturePixels+=
                        static_cast<size_t>(generated.width)*
                        static_cast<size_t>(generated.height);
                }
            }

            if(isHairTintModel(path)&&fo3appearance::HairMaterial(part.mesh.shaderFlags1)){
                const size_t vertexCount=part.positionsGame.size();
                if(part.mesh.vertexColors.size()!=vertexCount*4u){
                    part.mesh.vertexColors.assign(vertexCount*4u,1.0f);
                }
                for(size_t i=0u;i<vertexCount;++i){
                    const float mask=part.mesh.vertexColors[i*4u+1u];
                    for(size_t channel=0;channel<3;++channel)
                        part.mesh.vertexColors[i*4u+channel]=
                            fo3appearance::HairTintMultiplier(npc->hairColor[channel],mask);
                }
                ++hairTintShapes;
            }

            Q215SuppressPlayerGoreCaps(part.mesh);
            triangles += part.mesh.indices.size()/3u;
            visual.parts.push_back(std::move(part));
        }
    }

    const bool ready=triangles>0;
    if(!ready)Q6H_LOGW("NPC VISUAL EMPTY ref=%08X base=%08X skeleton=%s modelParts=%zu reason=no-visible-authored-triangles",source.refFormId,source.baseFormId,source.skeletonModel.c_str(),models.size());
    Q6H_LOGI("Q23.7 NPC ASSEMBLY READY: ready=%d actor=%s ref=%08X base=%08X assets=%zu cpuShapes=%zu gpuShapes=%zu triangles=%zu raceHeadParts=%zu egmAssets=%zu morphedShapes=%zu morphedVertices=%zu faceTextureShapes=%zu faceTexturePixels=%zu eyeTextureOverrides=%zu hairTextureOverrides=%zu hairTintShapes=%zu raceBodyTextureOverrides=%zu armorSkinFallbackOverrides=%zu bodyEgtTextures=%zu bodyEgtPixels=%zu rigidHeadAttachedShapes=%zu headAnchorReady=%d equippedMask=%08X faceGenGeometryApplied=%d faceGenTextureApplied=%d combinedCoeffs=(%zu,%zu,%zu) npcCoeffs=(%zu,%zu,%zu) raceCoeffs=(%zu,%zu,%zu) hairRGB=(%u,%u,%u) pose=cpu-prepared source=RACE-head/body-slots+BMDT+BodyEGT+HeadBindAttach+RACE-baseline+NPC-FaceGen+EGM/EGT+HCLR",
             ready?1:0,
             npc->fullName.empty()?npc->editorId.c_str():npc->fullName.c_str(),
             npc->refFormId,npc->baseFormId,
             models.size(),cpuShapes,gpuShapes,triangles,
             npc->raceHeadModels.size(),
             faceGenEgmAssets,faceGenMorphedShapes,faceGenMorphedVertices,
             faceGenTextureShapes,faceGenTexturePixels,
             eyeTextureOverrides,hairTextureOverrides,hairTintShapes,
             raceBodyTextureOverrides,armorSkinFallbackOverrides,
             q237BodyEgtTextures,q237BodyEgtPixels,
             q237RigidHeadAttachedShapes,q237HeadAnchorReady?1:0,
             q236EquippedMask,
             faceGenMorphedShapes>0u?1:0,
             faceGenTextureShapes>0u?1:0,
             q234FaceSym.size(),q234FaceAsym.size(),q234FaceTex.size(),
             npc->faceGenGeometrySymmetric.size(),
             npc->faceGenGeometryAsymmetric.size(),
             npc->faceGenTextureSymmetric.size(),
             npc->raceFaceGenGeometrySymmetric.size(),
             npc->raceFaceGenGeometryAsymmetric.size(),
             npc->raceFaceGenTextureSymmetric.size(),
             static_cast<unsigned>(npc->hairColor[0]),
             static_cast<unsigned>(npc->hairColor[1]),
             static_cast<unsigned>(npc->hairColor[2]));
    Q6H_LOGI("ACTOR CPU READY: actor=%s shapes=%zu skeletonBones=%zu tracks=%zu compressed=%zu ignoredCosmeticControllers=%zu animation=%s",
        source.editorId.c_str(), visual.parts.size(), visual.skeleton.bones.size(),
        visual.clip.tracks.size(), visual.clip.compressedTracks,
        visual.clip.ignoredControllers, visual.clip.tracks.empty()?"bind-fallback":"original-idle");
    return ready;
}

// Forward declarations: resident package execution precedes player-dialogue
// runtime inclusion, but its conversation owner is resolved later in this TU.
static bool Q230ChatEligible(const Q230ActorVisual&,uint32_t,uint32_t=0);
static bool Q230ChatBegin(uint32_t,uint32_t,double);
static void Q230ChatStop(const char*);
static void Q230ChatTick(double);
static bool Q230ChatSpeaking(uint32_t);
static fo3face::Weights Q230ChatWeights(uint32_t);
static bool Q230ChatLook(uint32_t,std::array<float,3>&);
// CPU light proxy from the same authored ambient/directional/placed lights.
// Native screen-space light detection is unavailable; this Quest sampling policy
// excludes tone mapping/bloom and bounds local-light work with the renderer budget.
static float Q230PlayerLightLevel(const std::array<float,3>& point,double now){
 // All observers share one player/light sample per simulation frame.
 static double sampled=-1;static uint32_t cell=0;static float cached=0;
 if(sampled==now&&cell==gCurrentCellFormId)return cached;sampled=now;cell=gCurrentCellFormId;
 float light=0;for(int c=0;c<3;++c)light=std::max(light,gFo3Environment.ambient[c]+gFo3Environment.sunlight[c]);
 if(gFo3Environment.interior){const auto selected=fo3interior::Select(gFo3InteriorLighting.lights,point,point);for(int n=0;n<selected.count;++n){const auto& l=gFo3InteriorLighting.lights[selected.indices[n]];float distance=0;for(int c=0;c<3;++c)distance+=(l.position[c]-point[c])*(l.position[c]-point[c]);const float attenuation=fo3interior::Attenuation(std::sqrt(distance),l.radius);light+=std::max({l.colour[0],l.colour[1],l.colour[2]})*attenuation*l.fade;}}
 return cached=std::clamp(light*100,0.f,100.f);
}
#include "npc/fo3-npc-ragdoll-cache.inc"
#include "fo3-npc-runtime.inc"
#include "ui/chargen/fo3-appearance-preview.inc"
static bool Q230CollisionCoversRoot(const fo3rigid::V& root){
    if(!gExteriorStreamingActiveQ1890)return true;
    if(!gWorldStreaming.contextReady||gWorldStreaming.worldspace!=gExteriorWorldspaceQ1890||
       !gWorldStreaming.collisionCentreValid)return false;
    const float x=gSceneCenterXQ1730+root[0]*FO3_UNITS_PER_METRE;
    const float y=gSceneCenterYQ1730-(root[2]-SCENE_FORWARD)*FO3_UNITS_PER_METRE;
    return std::abs(std::floor(x/Q1890_EXTERIOR_CELL_SIZE)-gWorldStreaming.collisionCentreX)<=Q1900_COLLISION_RADIUS &&
           std::abs(std::floor(y/Q1890_EXTERIOR_CELL_SIZE)-gWorldStreaming.collisionCentreY)<=Q1900_COLLISION_RADIUS;
}
#include "npc/fo3-npc-ragdoll-runtime.inc"

bool Q210EnsurePlayerBody() {
    if (gQ210PlayerBodyReady) return true;
    if (gQ210PlayerBodyAttempted) return false;
    if(!gQ210PlayerBody.empty())Q210DeletePlayerBody(true);
    gQ210PlayerBodyAttempted = true;

    std::vector<FalloutMeshIndexEntry> maleEntries;
    ListFalloutMeshFilesByPrefix("Characters\\_Male\\", maleEntries);

    auto q215FindMesh = [](const char* prefix, const char* suffix) {
        std::vector<FalloutMeshIndexEntry> entries;
        ListFalloutMeshFilesByPrefix(prefix, entries);
        for (const FalloutMeshIndexEntry& entry : entries) {
            if (Q210EndsWithInsensitive(entry.path, suffix))
                return entry.path;
        }
        return std::string{};
    };

    // Q21.15: exact Fallout3.esm equipment models for the local male player.
    // VaultSuit101 MODL -> Armor\\VaultSuit\\M\\Outfit.NIF
    // PipBoy MODL      -> PipBoy3000\\PipBoyArm.NIF
    // PipBoyGlove MODL -> Characters\\_Male\\LeftHandPipboyGlove.NIF
    std::vector<std::string> bodyPaths;
    std::string q216UpperBodyIk = q215FindMesh(
        "Characters\\_Male\\",
        "characters\\_male\\upperbody.nif");
    std::string q215Vault101 = q215FindMesh(
        "Armor\\VaultSuit\\M\\",
        "armor\\vaultsuit\\m\\outfit.nif");
    std::string q215PipBoyGlove = q215FindMesh(
        "Characters\\_Male\\",
        "characters\\_male\\lefthandpipboyglove.nif");
    std::string q215RightHand = q215FindMesh(
        "Characters\\_Male\\",
        "characters\\_male\\righthand.nif");
    const std::string q215PipBoy = q215FindMesh(
        "PipBoy3000\\",
        "pipboy3000\\pipboyarm.nif");

    if(gPlayerSession){const auto& player=gPlayerSession->player;
        const auto torso=player.PlayerBodyModel(0),hand=player.PlayerBodyModel(2);
        if(!torso.empty())q216UpperBodyIk=torso;
        if(!hand.empty())q215RightHand=hand;
        if(player.PlayerFemale())q215PipBoyGlove=player.PlayerBodyModel(1);
    }
    // Canonical equipped torso armour replaces the previous fixed Vault outfit.
    // Unequipping through ITEMS exposes the authored body; no invented stack.
    if(auto* player=GetFo3PlayerSession()) {
        std::string equipped;
        for(const auto& stack:player->player.Snapshot().inventory) {
            auto item=player->player.Definitions().items.find(stack.formId);
            if(stack.equipped&&item!=player->player.Definitions().items.end()&&item->second.kind==fo3player::ItemKind::Armour&&(item->second.bipedMask&4u))equipped=player->player.PlayerFemale()&&!item->second.femaleModel.empty()?item->second.femaleModel:item->second.model;
        }
        if(!equipped.empty()||gPipEquipmentChanged||player->player.Snapshot().inCharGen)q215Vault101=equipped;
    }
    // Put the hidden canonical body first: master-arm selection is intentionally
    // first-valid, preserving the exact Q21.14 authored arm lengths/pivots.
    for (const std::string* path :
         std::array<const std::string*,5>{&q216UpperBodyIk, &q215Vault101, &q215PipBoyGlove,
          &q215RightHand, &q215PipBoy}) {
        if (!path->empty()) bodyPaths.push_back(*path);
    }

    std::string skeletonPath = "Characters\\_Male\\Skeleton.NIF";
    for (const FalloutMeshIndexEntry& entry : maleEntries) {
        if (Q210EndsWithInsensitive(
                entry.path, "characters\\_male\\skeleton.nif")) {
            skeletonPath = entry.path;
            break;
        }
    }

    std::string q212BodyAssetSummary;
    for (const std::string& bodyPath : bodyPaths) {
        if (!q212BodyAssetSummary.empty()) q212BodyAssetSummary += ",";
        q212BodyAssetSummary += bodyPath;
    }
    Q6H_LOGI("Q21.16 PLAYER EQUIPMENT ASSETS: found=%zu expected=5 ikUpperBody=%d vault101=%d pipGlove=%d rightHand=%d pipBoy=%d paths=%s",
             bodyPaths.size(),
             q216UpperBodyIk.empty() ? 0 : 1,
             q215Vault101.empty() ? 0 : 1,
             q215PipBoyGlove.empty() ? 0 : 1,
             q215RightHand.empty() ? 0 : 1,
             q215PipBoy.empty() ? 0 : 1,
             q212BodyAssetSummary.empty()
                 ? "<none>"
                 : q212BodyAssetSummary.c_str());

    Fo3NifSkinProbe skeletonProbe;
    ProbeFo3NifSkin(skeletonPath, skeletonProbe);
    std::vector<uint8_t> skeletonBytes;auto& pipSkeleton=gVrSkeleton;
    if(LoadFalloutMeshFile(skeletonPath,skeletonBytes)&&fo3anim::DecodeSkeleton(skeletonBytes,pipSkeleton)) {
        const int bone=fo3anim::FindBone(pipSkeleton,"Bip01 L ForeTwist");
        if(bone>=0){gPipBind=fo3pip::BindInRenderCoordinates(pipSkeleton.bindGlobal[bone],FO3_UNITS_PER_METRE,FLOOR_Y,SCENE_FORWARD);gPipAnchorReady=true;}
    }


    size_t cpuShapes = 0u;
    size_t gpuShapes = 0u;
    size_t triangles = 0u;
    size_t skinInstances = 0u;
    size_t referencedBones = 0u;

    for (const std::string& path : bodyPaths) {
        Fo3NifSkinProbe probe;
        ProbeFo3NifSkin(path, probe);
        skinInstances += probe.skinInstances;
        referencedBones += probe.referencedBones;

        Fo3WorldPlacement placement;
        placement.modelPath = path;
        placement.baseRecordType = "NPC_";
        placement.editorId = "FalloutQuestPlayerBodyQ210";
        placement.scale = 1.0f;

        std::vector<CpuObject> parts;
        if (!BuildCpuObjects(placement, parts)) {
            Q6H_LOGW("Q21.0 PLAYER BODY PART MISS: model=%s stage=cpu",
                     path.c_str());
            continue;
        }
        cpuShapes += parts.size();

        size_t q215CapsRemovedForModel = 0u;
        for (CpuObject& part : parts) {
            if(!fo3appearance::PipboySleeveShape(part.mesh.shapeName,gPipAppearanceWorn))continue;
            const bool pipboy=Q210EndsWithInsensitive(path,"pipboy3000\\pipboyarm.nif");
            const bool screen=pipboy&&fo3pip::Screen(part.mesh);
            if(screen){gPipSurface=fo3pip::Inspect(part.mesh);fo3pip::ScreenUvs(part.mesh,gPipSurface);
                Q6H_LOGI("PIPBOY ASSET: model=%s screenBlock=%u screenName=%s texture=%s uv=(%.6f %.6f)-(%.6f %.6f) rigid=1 anchor=Bip01 L ForeTwist controllers=0",path.c_str(),part.mesh.shapeBlock,part.mesh.shapeName.c_str(),part.mesh.diffuseTexturePath.c_str(),gPipSurface.lo[0],gPipSurface.lo[1],gPipSurface.hi[0],gPipSurface.hi[1]);}
            q215CapsRemovedForModel +=
                Q215SuppressPlayerGoreCaps(part.mesh);
            std::vector<float> q211BindExpanded;
            if (part.mesh.skinned &&
                PrepareExpandedVertexStreamQ1960(
                    part, 0.0f, 0.0f, 0.0f)) {
                q211BindExpanded = part.q1960ExpandedVertices;
            }

            GpuObject gpu;
            if (!UploadCpuObject(part, 0.0f, 0.0f, 0.0f, gpu)) {
                Q6H_LOGW("Q21.0 PLAYER BODY PART MISS: model=%s stage=gpu",
                         path.c_str());
                continue;
            }
            gpu.q210PlayerBody = true;
            gpu.pipboy=pipboy;gpu.pipScreen=screen;
            if(pipboy&&!part.mesh.positions.empty()){
                const auto& name=part.mesh.shapeName;
                const int dial=fo3appearance::SameModel(name,"TabKnob:0")?0:
                    fo3appearance::SameModel(name,"ScrollKnob:0")?1:
                    (fo3appearance::SameModel(name,"RadNeedle:0")||fo3appearance::SameModel(name,"RadNeedle:1"))?2:-1;
                if(dial>=0){
                    const auto& pos=part.mesh.positions;
                    const auto& origin=part.mesh.parentOriginInModel;
                    // Skip variants with a detached pivot rather than revolving the whole part around the arm.
                    const auto axis=fo3pip::DialAxis(part.mesh,dial);
                    if(fo3pip::Length(axis)>.9f&&pos.size()>=3&&Q211Length({pos[0]-origin[0],pos[1]-origin[1],pos[2]-origin[2]})<4.f){
                        gpu.pipDial=dial;
                        gWristDials[dial].axis={axis.x,axis.z,-axis.y};
                        gWristDials[dial].pivot={origin[0]/FO3_UNITS_PER_METRE,FLOOR_Y+origin[2]/FO3_UNITS_PER_METRE,
                                                 SCENE_FORWARD-origin[1]/FO3_UNITS_PER_METRE};
                    }
                }
            }
            gpu.pipEffect=pipboy&&fo3appearance::SameModel(part.mesh.shapeName,"PipboyLightEffect:0");
            if(pipboy){for(int i=0;i<3;++i)if(fo3appearance::SameModel(part.mesh.shapeName,i==0?"StatsGlow:0":i==1?"ItemsGlow:0":"DataGlow:0"))gpu.pipButton=i;}

            gpu.q215IkReferenceOnly = !q215Vault101.empty() &&
                fo3appearance::SameModel(path,q216UpperBodyIk);
            triangles += static_cast<size_t>(gpu.vertexCount / 3);

            const size_t q211GpuIndex = gQ210PlayerBody.size();
            gQ210PlayerBody.push_back(std::move(gpu));

            if (part.mesh.skinned &&
                !q211BindExpanded.empty() &&
                part.mesh.skinBoneIndices.size() ==
                    part.positionsGame.size() * 4u &&
                part.mesh.skinBoneWeights.size() ==
                    part.positionsGame.size() * 4u) {
                Q211PlayerRigPart rig;
                rig.gpuIndex = q211GpuIndex;
                rig.sourceModelPath = path;
                rig.bindExpanded = std::move(q211BindExpanded);

                rig.bones = part.mesh.skinBones;
                for(const auto& bone:rig.bones) { rig.roles.push_back(Q211BoneRole(bone.name));rig.boneNames.push_back(Q211Lower(bone.name)); }

                for(int side=0;side<2;++side){
                    const std::string prefix=side?"bip01 r ":"bip01 l ";
                    for(size_t b=0;b<rig.boneNames.size();++b){
                        const auto& name=rig.boneNames[b];
                        if(name==prefix+"thigh")rig.legSlots[side][0].push_back(b);
                        else if(name==prefix+"calf")rig.legSlots[side][1].push_back(b);
                        else if(name==prefix+"foot"||name.rfind(prefix+"toe",0)==0)rig.legSlots[side][2].push_back(b);
                    }
                }
                rig.expandedBoneIndices.reserve(
                    part.mesh.indices.size() * 4u);
                rig.expandedBoneWeights.reserve(
                    part.mesh.indices.size() * 4u);

                for (uint32_t sourceVertex : part.mesh.indices) {
                    if (sourceVertex >= part.positionsGame.size()) continue;
                    for (size_t slot = 0u; slot < 4u; ++slot) {
                        const size_t at =
                            static_cast<size_t>(sourceVertex) * 4u + slot;
                        rig.expandedBoneIndices.push_back(
                            part.mesh.skinBoneIndices[at]);
                        rig.expandedBoneWeights.push_back(
                            part.mesh.skinBoneWeights[at]);
                    }
                }

                rig.leftHand = Q211FindPrimaryBone(rig.bones,"bip01 l hand","l hand");
                rig.rightHand = Q211FindPrimaryBone(rig.bones,"bip01 r hand","r hand");

                if (rig.expandedBoneIndices.size() ==
                        (rig.bindExpanded.size() / 18u) * 4u) {
                    QActorCreateSkin(gQ210PlayerBody[q211GpuIndex],rig.skin,rig.expandedBoneIndices,
                        rig.expandedBoneWeights,rig.bones.size(),true,rig.bindExpanded);
                    gQ211PlayerRigParts.push_back(std::move(rig));
                }
            }
            ++gpuShapes;
        }

        Q6H_LOGI("Q21.16 PLAYER PART: model=%s ikReferenceOnly=%d capTrianglesRemoved=%zu mode=BSDismember-authored-caps-only",
                 path.c_str(),
                 Q210EndsWithInsensitive(
                     path, "characters\\_male\\upperbody.nif") ? 1 : 0,
                 q215CapsRemovedForModel);
    }

    BuildVrAuthoredArms();
    gPlayerLegRig.Bind();
    gQ210PlayerBodyReady = !gQ210PlayerBody.empty() && gVrEyeAnchorValid && gVrArms[0].valid && gVrArms[1].valid;
    Q6H_LOGI("Q21.16 PLAYER BODY READY: ready=%d archiveMaleEntries=%zu bodyPartsFound=%zu cpuShapes=%zu gpuShapes=%zu rigParts=%zu triangles=%zu skinInstances=%zu referencedBonesAcrossParts=%zu skeletonNodes=%u skeletonNamedNodes=%zu mode=real-FO3-weighted-skinning armIK=two-bone",
             gQ210PlayerBodyReady ? 1 : 0,
             maleEntries.size(), bodyPaths.size(),
             cpuShapes, gpuShapes, gQ211PlayerRigParts.size(), triangles,
             skinInstances, referencedBones,
             skeletonProbe.nodes, skeletonProbe.nodeNames.size());
    if (!gQ210PlayerBodyReady) Q210DeletePlayerBody();
    return gQ210PlayerBodyReady;
}


void Q210RenderPlayerBody(bool alphaPass) {
    if(gPlayerSession&&fo3player::EarlyFirstPerson(gPlayerSession->player))return;
    WeaponRender(alphaPass);
    if (!gQ210PlayerBodyReady) return;
    const auto drawStarted=fqopaque::Clock::now();
    const auto* clearance=WeaponHeld()?&gFirstPersonEyeClearance:nullptr;
    if(clearance)glUniform4fv(gWeaponHeadClearanceLocation,1,clearance->data());
    for (const GpuObject& object : gQ210PlayerBody) {
        if (object.q215IkReferenceOnly) continue;
        if(object.pipboy && (!gPipAppearanceWorn||!gPipAnchorReady||!gPipSurface.valid))continue;
        if(object.pipEffect)continue; // The local LIGH pass supplies the illumination.
        if(object.pipButton>=0&&(!Fo3PipboyFocus()||object.pipButton!=int(gPipMenu.tab)))continue;
        if (object.alphaBlend != alphaPass) continue;
        if (object.zBufferTestQ1200) glEnable(GL_DEPTH_TEST);
        else glDisable(GL_DEPTH_TEST);
        glDepthMask(object.zBufferWriteQ1200 ? GL_TRUE : GL_FALSE);
        if (alphaPass) {
            glEnable(GL_BLEND);
            glBlendFunc(Q1150BlendFactor(object.alphaSourceBlend, true),
                        Q1150BlendFactor(object.alphaDestBlend, false));
        }
        const auto screenQueries=fqgl::counters.queries;
        const auto screenStarted=object.pipScreen?fqopaque::Clock::now():fqopaque::Clock::time_point{};
        if(object.pipDial>=0){
            const auto& dial=gWristDials[object.pipDial];
            const auto turn=Q218MakePivotRotation(dial.pivot,dial.axis,dial.angle);
            auto delta=fo3anim::Identity();
            for(int c=0;c<3;++c)for(int row=0;row<3;++row)delta[c*4+row]=turn.r[row*3+c];
            delta[12]=turn.t.x;delta[13]=turn.t.y;delta[14]=turn.t.z;
            const auto wrist=gPipWorld;
            gPipWorld=fo3anim::Multiply(wrist,delta);
            DrawSceneObject(object,false,{},clearance);
            gPipWorld=wrist;
        }else DrawSceneObject(object,false,{},clearance);
        if(object.pipScreen){gPipScreenDrawUs+=fqopaque::Micros(screenStarted);gPipScreenQueries+=fqgl::counters.queries-screenQueries;}
    }

    if(clearance)glUniform4f(gWeaponHeadClearanceLocation,0,0,0,0);
    fqactor::player.draw+=fqopaque::Micros(drawStarted);
    ++gQ210PlayerBodyFrames;
    if ((gQ210PlayerBodyFrames % 360u) == 1u) {
        Q6H_LOGI("Q21.0B PLAYER BODY HEARTBEAT: shapes=%zu head=(%.3f %.3f %.3f yaw=%.1fdeg) rootY=%.3f left=(%d %.3f %.3f %.3f) right=(%d %.3f %.3f %.3f) pose=bind rootFollowsHMDXZ=1 rootFollowsFloorY=1",
                 gQ210PlayerBody.size(),
                 gQ210Head[0], gQ210Head[1], gQ210Head[2],
                 gQ210Head[3] * 57.2957795f,
                 gQ210PlayerRoot[13],
                 gQ210LeftHandValid ? 1 : 0,
                 gQ210LeftHand[0], gQ210LeftHand[1], gQ210LeftHand[2],
                 gQ210RightHandValid ? 1 : 0,
                 gQ210RightHand[0], gQ210RightHand[1], gQ210RightHand[2]);
    }
}

void PrepareFo3InteriorObjectLights(GpuObject& object, const QActorSkin* skin=nullptr) {
    if (!gFo3Environment.interior) return;
    if (!skin && !object.q220LooseObject && !object.physicalWeapon && !object.q210PlayerBody && object.interiorLightFrame != UINT64_MAX &&
        object.interiorLightRevision!=0&&object.interiorLightRevision==gFo3LightPublication.Revision()) return;
    std::array<float,3> mn{object.minX,object.minY,object.minZ},mx{object.maxX,object.maxY,object.maxZ};
    if (skin || object.q220LooseObject || object.physicalWeapon || object.q210PlayerBody) {
        std::array<float,3> lower{INFINITY,INFINITY,INFINITY},upper{-INFINITY,-INFINITY,-INFINITY};
        const size_t bones=skin ? skin->palette.size() : 1;
        for(size_t bone=0;bone<bones;++bone) for(int corner=0;corner<8;++corner) {
            float p[3]{(corner&1)?mx[0]:mn[0],(corner&2)?mx[1]:mn[1],(corner&4)?mx[2]:mn[2]};
            std::array<float,3> v{p[0],p[1],p[2]};
            if(skin) v=fqskin::Transform(skin->palette[bone].data(),p,false);
            const float* root=object.q210PlayerBody ? (object.pipboy?gPipWorld.data():gQ210PlayerRoot) :
                ((object.q220LooseObject || object.physicalWeapon) ? object.q220DynamicTransform : nullptr);
            if(root)v=fqskin::Transform(root,v.data(),false);
            for(int c=0;c<3;++c){lower[c]=std::min(lower[c],v[c]);upper[c]=std::max(upper[c],v[c]);}
        }
        mn=lower;mx=upper;
    }
    object.interiorLights=fo3interior::Select(gFo3InteriorLighting.lights,mn,mx);
    object.interiorLightFrame=gStereoFrame;
    object.interiorLightRevision=gFo3LightPublication.Revision();
}

void PrepareFo3InteriorSceneLights() {
    if (gFo3Environment.interior) {
        for(auto& object:gObjects) PrepareFo3InteriorObjectLights(object);
        for(auto& object:gQ210PlayerBody) PrepareFo3InteriorObjectLights(object);
        for(auto& rig:gQ211PlayerRigParts) if(rig.gpuIndex<gQ210PlayerBody.size())
            PrepareFo3InteriorObjectLights(gQ210PlayerBody[rig.gpuIndex],&rig.skin);
        for(auto& actor:gQ230NpcActors) {
            for(auto& object:actor.objects) PrepareFo3InteriorObjectLights(object);
            for(auto& rig:actor.rigs) if(rig.gpuIndex<actor.objects.size())
                PrepareFo3InteriorObjectLights(actor.objects[rig.gpuIndex],&rig.skin);
        }
    }
}

// v187: Advance *tracked* nonresident actors only when the existing game
// clock reaches a new minute. No off-scene scene graph, animation or NAVM.
static void Q230TickUnloadedActors(float hour) {
    FQ_PERF_SCOPE(Unloaded);
    if(!gPlayerSession||gPlayerSession->saveBlocked||IsFo3LoadingVisible())return;
    const auto index=Q230NpcXtelIndex();
    if(!index)return;
    auto& player=gPlayerSession->player;
    const auto& defs=player.Definitions().pipboy;
    fo3unloaded::Callbacks cb;
    cb.packages=[&](uint32_t base) {
        const auto* actor=fo3pipdata::ActorCategory(defs,base,16);
        return actor?actor->packages:std::vector<uint32_t>{};
    };
    cb.alive=[&](uint32_t actor) {bool disabled=true;std::string error;return player.ReferenceDisabled(actor,disabled,error)&&!disabled&&player.ActorHealth(actor)>0;};
    cb.canUseDoor=[&](uint32_t actor,uint32_t door) {
        const auto ref=defs.targets.find(door);
        return ref!=defs.targets.end()&&!ref->second.parent&&
            player.CanActorOpenDoor(actor,door);
    };
    cb.isResidentCell=[&](uint32_t cell,uint32_t world){
        for(const auto& actor:gQ230NpcActors){const auto s=player.Snapshot().actors.find(actor.source.refFormId);
            if(!actor.runtime.offScene&&s!=player.Snapshot().actors.end()&&s->second.cell==cell&&s->second.world==world)return true;}
        return fo3npc::SceneOwnsCell(gCurrentCellFormId,gExteriorWorldspaceQ1890,
                                    cell,world,defs.cellWorlds);
    };
    cb.eligible=[&](uint32_t actor,uint32_t base,
                    const fo3player::ActorState& saved,
                    const fo3pipdata::PackageDefinition& p,float atHour) {
        fo3dialogue::Context ctx;ctx.player=&player;
        ctx.speaker={actor,base,saved.cell,saved.world,saved.package,
            saved.position[0],saved.position[1],saved.position[2],false,saved.package!=0};
        ctx.target={0x14,7,gCurrentCellFormId,gExteriorWorldspaceQ1890,0,
            gSceneCenterXQ1730+gQ210Head[0]*FO3_UNITS_PER_METRE,
            gSceneCenterYQ1730-(gQ210Head[2]-SCENE_FORWARD)*FO3_UNITS_PER_METRE,
            gSceneFloorZQ1730+(gQ210Head[1]-FLOOR_Y)*FO3_UNITS_PER_METRE,false,false};
        const uint32_t minute=uint32_t(fo3tod::WrapHour(atHour)*60.f);
        ctx.randomPercent=float((actor*2654435761u^minute*3266489917u)%100u);
        std::string error;
        return fo3dialogue::Conditions(p.conditions,ctx,error)&&error.empty();
    };
    cb.persist=[&](uint32_t actor,const fo3player::ActorState& state){
        // Enqueue only successful off-scene -> active-scene XTEL arrivals.
        // The queued actor is subsequently prepared on a CPU worker and
        // uploaded on the render thread, never spawned on this scheduler call.
        const auto old=player.Snapshot().actors.find(actor);
        const bool wasResident=old!=player.Snapshot().actors.end()&&
            fo3npc::SceneOwnsCell(gCurrentCellFormId,gExteriorWorldspaceQ1890,
              old->second.cell,old->second.world,defs.cellWorlds);
        const bool isResident=fo3npc::SceneOwnsCell(
            gCurrentCellFormId,gExteriorWorldspaceQ1890,state.cell,state.world,defs.cellWorlds);
        if(!player.UpdateActor(actor,state))return false;
        if(isResident&&!wasResident){
            gQ230NpcArrival.doorArrivals[actor]=state.position;
            gQ230NpcArrival.pending.insert(actor);
            Q6H_LOGI("NPC LIVE ARRIVAL QUEUED actor=%08X cell=%08X world=%08X pending=%zu",
              actor,state.cell,state.world,gQ230NpcArrival.pending.size());
        }
        return true;
    };
    const auto& clock=player.Snapshot();
    const auto report=gQ230UnloadedScheduler.Tick(hour,gCurrentCellFormId,
        gExteriorWorldspaceQ1890,clock.actors,defs,*index,cb,
        {int(clock.gameYear),int(clock.gameMonth),int(clock.gameDay)});
    if(report.doorHops||report.packageChanges||report.blocked)
        Q6H_LOGI("NPC UNLOADED TICK visited=%zu packageChanged=%zu doorHops=%zu blocked=%zu unsupported=%zu residentSkipped=%zu",
            report.visited,report.packageChanges,report.doorHops,report.blocked,
            report.unsupported,report.residentSkipped);
}


// New NPC residents are built from original ACHR, NPC_, race, outfit, NIF,
// NAVM, KF and furniture data off-thread. Do not touch OpenGL or gQ230NpcActors
// in the worker: all GPU upload and vector publication stay on the main frame.
static bool Q230ActorResident(const fo3player::ActorState& s){
    if(!gPlayerSession)return false;
    const auto& worlds=gPlayerSession->player.Definitions().pipboy.worlds;
    const auto world=worlds.find(gExteriorWorldspaceQ1890);
    const bool small=world!=worlds.end()&&(world->second.flags&1);
    return fo3npc::Resident(gCurrentCellFormId,gExteriorWorldspaceQ1890,small,
        gSceneCenterXQ1730+gQ210Head[0]*FO3_UNITS_PER_METRE,
        gSceneCenterYQ1730-(gQ210Head[2]-SCENE_FORWARD)*FO3_UNITS_PER_METRE,
        s.cell,s.world,s.position);
}
void Q230PumpNpcArrivals(){
    FQ_PERF_SCOPE(Arrivals);
    if(Fo3ResidentAssetLaneBlocked())return;
    if(!gSceneReady||gSceneLoad.active||!gPlayerSession||
       gPlayerSession->saveBlocked||IsFo3LoadingVisible())return;
    auto& work=gQ230NpcArrival;
    if(work.active && !Fo3AcceptsScenePublication(work.publication)) {
        // Do not stall a render frame joining asset work. Reclaim only once the
        // worker is ready, before any further part uploads or actor registration.
        if(!work.preparation.Ready())return;
        auto doors=std::move(work.doorArrivals);
        auto pending=std::move(work.pending);
        pending.insert(work.requested.begin(),work.requested.end());
        Q230ResetNpcArrivals();
        work.pending=std::move(pending);
        work.doorArrivals=std::move(doors);
        return;
    }
    if(!Fo3AcceptsScenePublication(gFo3ScenePublication.Stamp()))return;
    auto& player=gPlayerSession->player;
    const auto isResident=[&](uint32_t ref,const fo3player::ActorState& s){
        return (!s.dead||s.corpse||player.Definitions().AuthoredCorpse(ref))&&Q230ActorResident(s);
    };
    const auto enabled=[&](uint32_t id){bool disabled=true;std::string error;return player.ReferenceDisabled(id,disabled,error)&&!disabled;};
    const auto alreadyVisible=[&](uint32_t id){
        return std::any_of(gQ230NpcActors.begin(),gQ230NpcActors.end(),
            [id](const Q230ActorVisual& v){return v.source.refFormId==id;});
    };
    auto occupiedDoor=[&](uint32_t id,const fo3player::ActorState& state){
        const auto arrival=work.doorArrivals.find(id);
        if(arrival==work.doorArrivals.end()||state.dead||state.position!=arrival->second)return false;
        for(const auto& other:gQ230NpcActors){
            if(other.runtime.offScene||!other.runtime.Alive()||other.source.refFormId==id)continue;
            const auto feet=Q240CrowdPosition(other);
            if(std::abs(feet[2]-state.position[2])<90&&Q240PlanarDistance(feet,state.position)<70)return true;
        }
        return false;
    };
    static double reconciled=-1;
    static std::unordered_map<uint32_t,double> retryAfter;
    const double now=std::chrono::duration<double>(Fo3GameplayNow().time_since_epoch()).count();
    if(now-reconciled>=.5||now<reconciled){
        reconciled=now;
        for(auto i=gQ230NpcActors.begin();i!=gQ230NpcActors.end();){
            const auto saved=player.Snapshot().actors.find(i->source.refFormId);
            // Corpses stay while in range. Disabled/off-window actors release GPU residency only.
            const bool inRange=saved!=player.Snapshot().actors.end()&&Q230ActorResident(saved->second);
            if(!inRange||!enabled(i->source.refFormId)){
                fo3rigid::Live().RemoveRagdoll(i->source.refFormId);i->runtime.furniture.Clear();Q74DeleteGpuObjects(i->objects);i=gQ230NpcActors.erase(i);++gQ230NpcResidenceRevision;
            }else ++i;
        }
        for(const auto& entry:player.Snapshot().actors)
            if(isResident(entry.first,entry.second)&&enabled(entry.first)&&!alreadyVisible(entry.first)&&
               !work.requested.count(entry.first)&&retryAfter[entry.first]<=now)work.pending.insert(entry.first);
    }
    if(work.active){
        if(!work.preparation.Ready())return;
        if(!work.preparation.Successful()){
            Q6H_LOGI("NPC LIVE ARRIVAL FAILED cell=%08X world=%08X reason=cpu-worker",work.cell,work.world);
            Q230ResetNpcArrivals();return;
        }
        auto& actors=work.preparation.Get().actors;
        if(work.actorIndex<actors.size()){
            auto& actor=actors[work.actorIndex];
            const auto saved=player.Snapshot().actors.find(actor.source.refFormId);
            if(saved==player.Snapshot().actors.end()||!isResident(actor.source.refFormId,saved->second)||!enabled(actor.source.refFormId)||
                alreadyVisible(actor.source.refFormId)){
                Q74DeleteGpuObjects(actor.objects);
                for(const auto& entry:actor.generatedTextures)
                    gQ234GeneratedTextures.erase(entry.first);
                Q6H_LOGI("NPC LIVE ARRIVAL SKIP actor=%08X reason=departed-or-already-present",
                    actor.source.refFormId);
                ++work.actorIndex;work.partIndex=0;
                return;
            }
            if(work.partIndex==0)
                for(auto& entry:actor.generatedTextures)
                    gQ234GeneratedTextures[entry.first]=std::move(entry.second);
            if(work.partIndex<actor.parts.size()){
                auto& part=actor.parts[work.partIndex++];
                // Move only this part's decoded images into the existing upload
                // path. GL handles are still created exclusively on this thread.
                auto& staged=work.preparation.Get().stagedTextures;
                for(const std::string* path:{
                    &part.mesh.diffuseTexturePath,&part.mesh.normalTexturePath,
                    &part.mesh.glowTexturePath,&part.mesh.environmentMaskTexturePath}) {
                    if(path->empty())continue;
                    const auto key=TextureCacheKey(*path,"");
                    auto found=staged.find(key);
                    if(found==staged.end())continue;
                    {
                        std::lock_guard<std::mutex> lock(gQ1900TextureCpuMutexQ19);
                        if(!gQ1900KnownGpuTextureKeysQ19.count(key) &&
                           !gQ1900PreparedTexturesQ19.count(key))
                            gQ1900PreparedTexturesQ19.emplace(key,std::move(found->second));
                    }
                    staged.erase(found);
                }
                const auto q226UploadStart=fqopaque::Clock::now();
                { FQ_PERF_SCOPE(NpcArrivalPart);
                  Q230UploadActorPart(actor,part,gSceneCenterXQ1730,
                    gSceneCenterYQ1730,gSceneFloorZQ1730);
                }
                const double q226UploadUs=fqopaque::Micros(q226UploadStart);
                if(q226UploadUs>16000.0)
                    Q6H_LOGI("Q226 NPC ARRIVAL PART SLOW actor=%08X part=%zu model=%s uploadMs=%.1f",
                        actor.source.refFormId,work.partIndex-1,
                        part.placement.modelPath.c_str(),q226UploadUs/1000.0);
                part=CpuObject{};
                return; // Bound GPU work to one NPC part per frame.
            }
            for(const auto& entry:actor.generatedTextures)
                gQ234GeneratedTextures.erase(entry.first);
            actor.generatedTextures.clear();actor.parts.clear();
            if(!actor.objects.empty()&&!actor.rigs.empty()){
                // Publish at the original XTEL arrival only after the previous
                // resident has cleared it. No invented spawn offsets and no
                // simultaneous actors on the exact same door root.
                if(occupiedDoor(actor.source.refFormId,saved->second)){
                    Q74DeleteGpuObjects(actor.objects);
                    retryAfter[actor.source.refFormId]=now+.5;
                    ++work.actorIndex;work.partIndex=0;
                    return;
                }
                work.doorArrivals.erase(actor.source.refFormId);
                for(const auto& resident:gQ230NpcActors)if(resident.runtime.furniture.Pool()){
                    fo3furniture::JoinResidentActivities(actor.runtime.furniture,resident.runtime.furniture);break;
                }
                actor.animationStart=Fo3GameplayNow();
                const uint32_t id=actor.source.refFormId;
                if(gPlayerSeat.scene&&actor.runtime.furniture.scene)actor.runtime.furniture.residentReservations=gPlayerSeat.scene->reservations;
                gQ230NpcActors.push_back(std::move(actor));++gQ230NpcResidenceRevision;
                Q6H_LOGI("NPC LIVE ARRIVAL READY actor=%08X cell=%08X world=%08X actors=%zu",
                    id,saved->second.cell,saved->second.world,gQ230NpcActors.size());
            }else {
                Q74DeleteGpuObjects(actor.objects);
                Q6H_LOGI("NPC LIVE ARRIVAL FAILED actor=%08X reason=no-renderable-rig",
                    actor.source.refFormId);
            }
            ++work.actorIndex;work.partIndex=0;
            return;
        }
        Q6H_LOGI("NPC LIVE ARRIVAL COMPLETE cell=%08X actors=%zu",
            work.cell,actors.size());
        work.preparation.Reset();
        work.actorIndex=work.partIndex=0;work.active=false;
        work.requested.clear();
        return;
    }
    if(work.pending.empty())return;
    // Freeze *only* requested, newly resident actor states. This snapshot
    // prevents the asset worker reading mutable player state while the game
    // clock advances on the main thread.
    fo3player::PagedStateMap<fo3player::ActorState> saved;
    std::unordered_set<uint32_t> refs;
    for(uint32_t id:work.pending){
        const auto it=player.Snapshot().actors.find(id);
        if(it==player.Snapshot().actors.end()||!isResident(id,it->second)||!enabled(id)||alreadyVisible(id))continue;
        if(occupiedDoor(id,it->second)){retryAfter[id]=now+.5;continue;}
        if(!player.RealizeActor(id)){retryAfter[id]=now+30.;continue;}
        saved.emplace(id,it->second);refs.insert(id);retryAfter[id]=now+30.;
    }
    work.pending.clear();
    if(refs.empty())return;
    const uint32_t cell=gCurrentCellFormId,world=gExteriorWorldspaceQ1890;
    const float centreX=gSceneCenterXQ1730,centreY=gSceneCenterYQ1730,floorZ=gSceneFloorZQ1730;
    const float residentX=centreX+gQ210Head[0]*FO3_UNITS_PER_METRE;
    const float residentY=centreY-(gQ210Head[2]-SCENE_FORWARD)*FO3_UNITS_PER_METRE;
    const size_t count=refs.size();
    auto requested=refs;
    auto choices=player.Snapshot().actorTemplateChoices;
    if(work.preparation.Start([cell,world,centreX,centreY,floorZ,residentX,residentY,choices=std::move(choices),saved=std::move(saved),refs=std::move(refs)](
            Q230NpcArrivalBatch& batch,const std::atomic<bool>& cancelled){
        Q230PrepareActors(cell,world,batch.actors,cancelled,&saved,&refs,nullptr,residentX,residentY,&choices);
        if(cancelled.load(std::memory_order_acquire))return false;
        // The immutable catalog remains alive until scene teardown drains us.
        const auto* catalog=gPlayerSession?&gPlayerSession->player.Definitions():nullptr;
        if(!catalog)return false;
        for(auto& actor:batch.actors){
            if(cancelled.load(std::memory_order_acquire))return false;
            Q230CacheDialogueAnimations(actor,&catalog->pipboy);
            Q230CacheCombat(actor,catalog,&choices);
        }
        // Q229: expensive expanded static vertex streams and DDS decoding run
        // on the existing NPC worker, not on a frame that must submit both eyes.
        // Do not retain more than 32 MiB of decoded image staging, and never
        // stage FaceGen-generated paths: they belong to the original actor.
        constexpr size_t maxStagedBytes=32u*1024u*1024u;
        constexpr size_t maxStagedTextures=24u;
        std::unordered_set<std::string> seenPaths;
        for(auto& actor:batch.actors)for(auto& part:actor.parts) {
            if(cancelled.load(std::memory_order_acquire))return false;
            if(PrepareExpandedVertexStreamQ1960(part,centreX,centreY,floorZ))
                ++batch.expandedParts;
            for(const std::string* path:{
                &part.mesh.diffuseTexturePath,&part.mesh.normalTexturePath,
                &part.mesh.glowTexturePath,&part.mesh.environmentMaskTexturePath}) {
                if(path->empty()||actor.generatedTextures.count(*path))continue;
                const auto key=TextureCacheKey(*path,"");
                if(!seenPaths.insert(key).second)continue;
                if(batch.stagedTextures.size()>=maxStagedTextures||
                   batch.stagedBytes>=maxStagedBytes||Q1900GpuTextureKnownQ19(*path))
                    continue;
                Q1900PreparedTextureQ19 decoded;
                {
                    // Same guarded DDS/BSA decoder used by CELL prefetch.
                    std::lock_guard<std::mutex> decode(gQ2012TextureDecodeMutexQ19);
                    decoded.real=LoadFalloutTextureRgba(*path,decoded.texture);
                }
                if(cancelled.load(std::memory_order_acquire))return false;
                const size_t bytes=decoded.texture.rgba.size();
                if(bytes<=maxStagedBytes-batch.stagedBytes) {
                    batch.stagedBytes+=bytes;
                    batch.stagedTextures.emplace(key,std::move(decoded));
                }
            }
        }
        Q6H_LOGI("Q229 NPC ARRIVAL CPU PREPARED expandedParts=%zu stagedTextures=%zu stagedMiB=%.2f",
                 batch.expandedParts,batch.stagedTextures.size(),
                 double(batch.stagedBytes)/(1024.0*1024.0));
        return true;
    })){
        work.publication=gFo3ScenePublication.Stamp();
        work.requested=std::move(requested);
        work.active=true;work.cell=cell;work.world=world;
        Q6H_LOGI("NPC LIVE ARRIVAL PREPARE cell=%08X world=%08X requested=%zu",
            cell,world,count);
    }else Q6H_LOGI("NPC LIVE ARRIVAL FAILED reason=worker-start requested=%zu",count);
}

#include "world/fo3-resident-reconcile-runtime.inc"

static bool Q230PoseBoundsEnabled() {
#ifdef __ANDROID__
    static const bool enabled=[]{
        char value[PROP_VALUE_MAX]{};
        __system_property_get("debug.falloutquest.npc_bounds",value);
        return std::strcmp(value,"0")!=0;
    }();
    return enabled;
#else
    return true;
#endif
}

static bool Q230RenderPoseBounds(Q230ActorVisual& actor,questrender::Bounds& bounds) {
    if(!actor.poseReady||!Q230CacheLiveBox(actor))return false;
    if(gPlayerSession){
        // An attached effect can extend outside the skin.
        const auto& effects=gPlayerSession->player.Snapshot().magicShaders;
        const auto it=effects.lower_bound({actor.source.refFormId,0});
        if(it!=effects.end()&&it->first.first==actor.source.refFormId)return false;
    }
    auto box=actor.liveBox;
    const auto identity=fo3anim::Identity();
    fo3anim::Matrix weapon{};
    bool haveWeapon=false;
    size_t nextRig=0;
    for(size_t i=0;i<actor.objects.size();++i){
        const auto& object=actor.objects[i];
        if(nextRig<actor.rigs.size()&&actor.rigs[nextRig].gpuIndex==i){
            const auto& rig=actor.rigs[nextRig++];
            if(!rig.facialBind.empty()){
                // Bound both the current expression and the last successful
                // publication in case a malformed face cannot be updated.
                float margin=0;
                for(size_t c=0;c<rig.facialRadius.size();++c)
                    margin+=rig.facialRadius[c]*std::max(std::abs(actor.facialWeights[c]),std::abs(rig.facialPublished[c]));
                if(!std::isfinite(margin)||(margin>0&&!Q230ExtendRigBox(rig,box,margin)))return false;
            }
            if(!rig.hasUnweighted)continue;
            // Unweighted vertices can use the identity in the vertex shader
            // and slot zero in the CPU fallback. Include both positions.
        }
        if(object.physicalWeapon&&!haveWeapon){
            weapon=Q230PosedWeaponMatrix(actor);
            haveWeapon=true;
        }
        if(!box.Extend((object.physicalWeapon?weapon:identity).data(),
            {object.minX,object.minY,object.minZ},{object.maxX,object.maxY,object.maxZ}))return false;
    }
    if(nextRig!=actor.rigs.size())return false;
    bounds={box.lo[0],box.hi[0],box.lo[1],box.hi[1],box.lo[2],box.hi[2]};
    return true;
}

static void Q230PrepareNpcGraphics(bool frozen) {
    if(frozen&&(!gSceneReady||IsFo3LoadingVisible()))return;
    const bool enabled=Q230PoseBoundsEnabled();
    const bool focus=Fo3DialogueFocus()||Fo3VatsFocus();
    for(auto& actor:gQ230NpcActors) {
        const auto& b=actor.renderBounds;
        questrender::Bounds bounds{b.minX,b.maxX,b.minY,b.maxY,b.minZ,b.maxZ};
        if(actor.renderBoundsReady&&!actor.rigs.empty()) {
            const auto& origin=actor.rigs[0].scenePlacement;
            const float dx=actor.runtime.position[0]-origin[12],
                        dy=actor.runtime.position[1]-origin[13],
                        dz=actor.runtime.position[2]-origin[14];
            bounds.minX+=dx;bounds.maxX+=dx;bounds.minY+=dy;bounds.maxY+=dy;bounds.minZ+=dz;bounds.maxZ+=dz;
        }
        if(actor.ragdollStarted)Q230RagdollBounds(actor,bounds);
        actor.renderVisible=!actor.runtime.offScene&&(!gStereoMvpReady || !actor.renderBoundsReady || Q223StereoBoundsVisible(bounds));
        const bool candidate=actor.renderVisible;
        if(candidate&&!frozen)Q230UpdateActor(actor);
        // The clip envelope is a cheap first pass and the fallback for missing
        // poses. Refine only when both eyes and every visual part are covered.
        const bool refined=candidate&&enabled&&gStereoMvpReady&&!focus&&
            !actor.ragdollStarted&&Q230RenderPoseBounds(actor,bounds);
        if(refined)actor.renderVisible=Q223StereoBoundsVisible(bounds);
        if(fqperf::capture.recording) {
            auto& f=fqperf::capture.current;
            f.npcPoseBoundsEnabled=enabled;
            f.npcBoundsCandidates+=candidate;
            f.npcBoundsRefined+=refined;
            f.npcBoundsCulled+=refined&&!actor.renderVisible;
            if(!actor.renderVisible&&actor.skinPending&&actor.lastFrame==gStereoFrame)f.npcDeferredParts+=actor.rigs.size();
            fqperf::capture.current.residents+=!actor.runtime.offScene;
            fqperf::capture.current.rigParts+=actor.runtime.offScene?0:actor.rigs.size();
            fqperf::capture.current.visible+=actor.renderVisible;
            fqperf::capture.current.combat+=actor.runtime.activity==fo3npc::Activity::Combat;
        }
#ifdef FQ_ENABLE_VULKAN
        const float actorDistance=actor.renderBoundsReady && !focus
            ? fqdetail::Distance(gQ210Head,bounds.minX,bounds.maxX,bounds.minY,bounds.maxY,bounds.minZ,bounds.maxZ) : -1.f;
        actor.geometryTier=DistantActorsEnabled()
            ? fqdetail::DistantActorTier(actorDistance,actor.geometryTier)
            : fqdetail::Tier(actorDistance,actor.geometryTier);
        if(fqperf::capture.recording)fqperf::capture.current.distantActorEnabled=DistantActorsEnabled();
#endif
        Q230PublishActor(actor);
    }
}

void QActorPrepareStereoFrame() {
    FQ_PERF_SCOPE(ActorPrep);
    // Keep the last NPC poses. No AI, package events, persistence or unloaded
    // actor scheduling may mutate the canonical candidate's source state.
    if(Fo3GameplayBlocked()){Q230PrepareNpcGraphics(true);PrepareFo3InteriorSceneLights();return;}
    const auto started=fqopaque::Clock::now();
    const auto setupStarted=fqopaque::Clock::now();
    SynchronizeFo3PipboyEquipment();
    const bool ready=Q210EnsurePlayerBody();
    const double setupUs=fqopaque::Micros(setupStarted);
    if(ready)Q211UpdatePlayerRig(true);
    if(Fo3ScriptMessageFocus()){Q230PrepareNpcGraphics(true);PrepareFo3InteriorSceneLights();return;}
    const double npcNow=std::chrono::duration<double>(Fo3GameplayNow().time_since_epoch()).count();
    static double motionAt=-1;static std::array<float,3> oldHead{};static uint32_t motionCell=0;
    const float motionDt=float(npcNow-motionAt),travel=std::hypot(gQ210Head[0]-oldHead[0],gQ210Head[2]-oldHead[2]);
    gPlayerDetectionSpeed=motionAt>=0&&motionCell==gCurrentCellFormId&&motionDt>.001f&&motionDt<.1f&&travel<1?travel/motionDt:0;
    oldHead={gQ210Head[0],gQ210Head[1],gQ210Head[2]};motionAt=npcNow;motionCell=gCurrentCellFormId;

    const uint32_t pathQueriesBefore=gQ240PathsPlanned;
    const uint32_t pathExpandedBefore=gQ240PathNodesExpanded;
    const auto evaluationsBefore=gQ280PackageEvaluations,doorBuildsBefore=gQ280DoorGraphBuilds,
      doorScansBefore=gQ280DoorGoalScans,doorFloodsBefore=gQ280DoorFloods,doorHitsBefore=gQ280DoorCacheHits,cellRoutesBefore=gQ280CellRouteBuilds;
    double npcAiUs=0.;
    double npcSimulationUs=0.,npcPersistenceUs=0.;
    for(auto& actor:gQ230NpcActors) {
        // Script MoveTo publishes canonical actor state transactionally. Apply
        // its discontinuity before simulation, package routing or persistence
        // can overwrite it with the previous frame's resident pose.
        if(gPlayerSession){
            const auto epoch=gPlayerSession->player.ScriptActorMoveEpoch(actor.source.refFormId);
            if(epoch&&epoch!=actor.scriptMoveEpoch){
                const auto moved=gPlayerSession->player.Snapshot().actors.find(actor.source.refFormId);
                if(moved!=gPlayerSession->player.Snapshot().actors.end()){
                    const auto& saved=moved->second;
                    actor.runtime.Relocate(Q240ScenePosition(saved.position),saved.yaw,Q230ActorResident(saved));
                    actor.playerDetection={};gPlayerSession->player.SetScriptActorDetectedPlayer(actor.source.refFormId,false);
                    actor.aiPackage=actor.runtime.package=saved.package;actor.aiSequence=saved.sequence;
                    actor.aiPathGame.clear();actor.aiPathSurfaces.clear();actor.aiPathIndex=0;
                    actor.aiLastUpdate=npcNow;actor.aiRepathAt=npcNow;
                    // Keep first-resident restoration pending: it also prepares inventory.
                    actor.scriptMoveEpoch=epoch;actor.lastFrame=UINT64_MAX;actor.ragdollMotionAt=-1;
                    actor.ragdollParked=false;
                    // A teleport has no preceding motion sample, for either renderer.
                    for(auto& object:actor.objects)object.motionIdentity=0;
                    ++gQ230NpcResidenceRevision;
                    Q6H_LOGI("SCRIPT ACTOR MOVETO actor=%08X cell=%08X world=%08X resident=%d",
                        actor.source.refFormId,saved.cell,saved.world,!actor.runtime.offScene);
                }
            }
        }
        Q230TrackRagdollMotion(actor,npcNow);
        Q230StartRagdoll(actor);
        const auto simulationStarted=fqopaque::Clock::now();
        Q230SimulateActor(actor,npcNow);
        npcSimulationUs+=fqopaque::Micros(simulationStarted);
        const auto npcAiStart=fqopaque::Clock::now();
        Q240UpdateNpcPackage(actor,npcNow);
        npcAiUs+=fqopaque::Micros(npcAiStart);
        const auto persistenceStarted=fqopaque::Clock::now();
        Q230PersistActor(actor);
        npcPersistenceUs+=fqopaque::Micros(persistenceStarted);
        // Sample canonical damage once per stereo frame, never during each eye.
        // For actors, previous damage plus current HP reconstructs the original
        // maximum derived by ActorHealth (NPC_ stats + level/endurance rules).
        if(gPlayerSession){
            const auto& player=gPlayerSession->player;
            const auto health=player.ActorHealth(actor.source.refFormId);
            if(health>=0){
                float maxHealth=health;
                const auto damage=player.Snapshot().actorDamage.find(actor.source.refFormId);
                if(damage!=player.Snapshot().actorDamage.end())
                    maxHealth+=std::max(0.f,damage->second);
                if(health==0){
                    const auto* previous=gQ230HealthBars.Actor(actor.source.refFormId);
                    if(previous&&previous->valid)maxHealth=previous->maximum;
                }
                gQ230HealthBars.ObserveActor(actor.source.refFormId,health,maxHealth,npcNow);
            }
        }
    }
    Q230PrepareNpcGraphics(false);
    gPlayerSneakIndicator=fo3sneak::Indicator::Hidden;
    for(const auto& actor:gQ230NpcActors)if(!actor.runtime.offScene&&actor.runtime.Alive())gPlayerSneakIndicator=fo3sneak::Strongest(gPlayerSneakIndicator,actor.playerDetection.Hud());
    if(gPlayerSession)
        gQ230HealthBars.player.Observe(gPlayerSession->player.Health(),
                                      gPlayerSession->player.MaxHealth(),npcNow);
    const auto unloadedStarted=fqopaque::Clock::now();
    Q230TickUnloadedActors(GetFo3TimeOfDayHour());
    const double unloadedUs=fqopaque::Micros(unloadedStarted);
    const auto arrivalsStarted=fqopaque::Clock::now();
    Q230PumpNpcArrivals();
    const double arrivalsUs=fqopaque::Micros(arrivalsStarted);
    const auto npcPaths=gQ240PathsPlanned-pathQueriesBefore;
    const auto npcExpanded=gQ240PathNodesExpanded-pathExpandedBefore;
    if(fqperf::capture.recording) {
        auto& f=fqperf::capture.current;
        f.parts=fqactor::npc.parts;
        f.us[fqperf::Clip]=fqactor::npc.clip;f.us[fqperf::Pose]=fqactor::npc.pose;
        f.paletteBytes=fqactor::npc.paletteBytes;f.vertices=fqactor::npc.gpuVertices+fqactor::npc.vertices;
        f.paths=npcPaths;f.expanded=npcExpanded;
        f.npcPackageEvaluations=unsigned(gQ280PackageEvaluations-evaluationsBefore);
    }
    // Separates AI route spikes from actor skinning, uploads and GPU draw.
    if(gStereoFrame%60==0||(npcPaths>=4&&npcAiUs>2000.))
        Q6H_LOGI("NPC AI PERF frame=%llu residents=%zu packageUs=%.0f paths=%u expanded=%u simulationUs=%.0f persistenceUs=%.0f unloadedUs=%.0f arrivalsUs=%.0f packageEvaluations=%llu doorGraphBuilds=%llu doorGoalScans=%llu doorFloods=%llu doorCacheHits=%llu cellRouteBuilds=%llu",
            (unsigned long long)gStereoFrame,gQ230NpcActors.size(),npcAiUs,
            unsigned(npcPaths),unsigned(npcExpanded),npcSimulationUs,npcPersistenceUs,unloadedUs,arrivalsUs,
            (unsigned long long)(gQ280PackageEvaluations-evaluationsBefore),
            (unsigned long long)(gQ280DoorGraphBuilds-doorBuildsBefore),
            (unsigned long long)(gQ280DoorGoalScans-doorScansBefore),
            (unsigned long long)(gQ280DoorFloods-doorFloodsBefore),
            (unsigned long long)(gQ280DoorCacheHits-doorHitsBefore),
            (unsigned long long)(gQ280CellRouteBuilds-cellRoutesBefore));
    PrepareFo3InteriorSceneLights();
    fqactor::framePrep.Add(fqopaque::Micros(started));
    if(gStereoFrame%60==0) Q6H_LOGI("ACTOR FRAME PREP frame=%llu playerPoseUs=%.1f fingersUs=%.1f playerBoneUs=%.1f playerSkinCpuUs=%.1f playerDirectionsUs=%.1f npcClipUs=%.1f npcPoseUs=%.1f npcBoneUs=%.1f npcSkinCpuUs=%.1f npcDirectionsUs=%.1f animatedUploadCpuUs=%.1f totalActorPrepUs=%.1f setupUs=%.1f animatedVertexUploadBytes=%llu animatedVboUploads=%llu bonePaletteUploadBytes=%llu playerParts=%llu npcParts=%llu actors=%llu cpuReference=%d",
        (unsigned long long)gStereoFrame,fqactor::player.pose,fqactor::player.fingers,fqactor::player.bones,
        fqactor::player.skin,fqactor::player.directions,fqactor::npc.clip,fqactor::npc.pose,fqactor::npc.bones,
        fqactor::npc.skin,fqactor::npc.directions,fqactor::player.upload+fqactor::npc.upload,
        fqopaque::Micros(started),setupUs,
        (unsigned long long)(fqactor::player.vertexBytes+fqactor::npc.vertexBytes),
        (unsigned long long)(fqactor::player.vboUploads+fqactor::npc.vboUploads),
        (unsigned long long)(fqactor::player.paletteBytes+fqactor::npc.paletteBytes),
        (unsigned long long)fqactor::player.parts,(unsigned long long)fqactor::npc.parts,
        (unsigned long long)fqactor::npc.actors,fqactor::CpuReference());
}
void QActorReportFrame(double workUs,double cadenceUs) {
    fqactor::frameWork.Add(workUs);fqactor::frameCadence.Add(cadenceUs);
    fqactor::playerRolling.Add(fqactor::player);fqactor::npcRolling.Add(fqactor::npc);
    if(gStereoFrame%60!=0) return;
    const auto log=[](const char* name,const fqactor::Cost& c,unsigned phase) {
        const auto& a=fqopaque::timer.eyeGpu[0][phase];const auto& b=fqopaque::timer.eyeGpu[1][phase];
        const auto& r=phase==fqopaque::Player ? fqactor::playerRolling : fqactor::npcRolling;
        Q6H_LOGI("%s PERF ROLLING frames=%u poseCpuUs=%.1f fingerCpuUs=%.1f boneCpuUs=%.1f clipCpuUs=%.1f skinCpuUs=%.1f directionCpuUs=%.1f uploadCpuUs=%.1f drawCpuUs=%.1f",name,r.pose.count,r.pose.Mean(),r.fingers.Mean(),r.bones.Mean(),r.clip.Mean(),r.skin.Mean(),r.directions.Mean(),r.upload.Mean(),r.draw.Mean());
        Q6H_LOGI("%s PERF frame=%llu actors=%llu poseCpuUs=%.1f fingerCpuUs=%.1f boneCpuUs=%.1f clipCpuUs=%.1f skinCpuUs=%.1f directionCpuUs=%.1f uploadCpuUs=%.1f drawCpuUs=%.1f skinnedVertices=%llu gpuPreparedVertices=%llu referenceFullMeshBytes=%llu parts=%llu animatedVertexUploadBytes=%llu animatedVboUploads=%llu bonePaletteUploadBytes=%llu gpuLeftUs=%.1f gpuRightUs=%.1f gpuSamplesLeft=%u gpuSamplesRight=%u",
            name,(unsigned long long)gStereoFrame,(unsigned long long)c.actors,c.pose,c.fingers,c.bones,c.clip,c.skin,c.directions,c.upload,c.draw,
            (unsigned long long)c.vertices,(unsigned long long)c.gpuVertices,(unsigned long long)c.referenceBytes,(unsigned long long)c.parts,(unsigned long long)c.vertexBytes,
            (unsigned long long)c.vboUploads,(unsigned long long)c.paletteBytes,
            a.count ? a.Mean() : -1.0,b.count ? b.Mean() : -1.0,a.count,b.count);
    };
    log("PLAYER",fqactor::player,fqopaque::Player);log("NPC",fqactor::npc,fqopaque::Npc);
    Q6H_LOGI("APPLICATION FRAME PERF frame=%llu workCpuUs=%.1f rollingWorkCpuUs=%.1f cadenceUs=%.1f rollingCadenceUs=%.1f observedFrameRate=%.2f actorPrepRollingUs=%.1f includes=actions+tracking+streaming+actorPrep+bothEyes+endFrame excludes=xrWaitFrame",
        (unsigned long long)gStereoFrame,workUs,fqactor::frameWork.Mean(),cadenceUs,fqactor::frameCadence.Mean(),
        fqactor::frameCadence.Mean()>0 ? 1e6/fqactor::frameCadence.Mean() : 0,fqactor::framePrep.Mean());
}

// Damage-only HUD from Fallout's own HP values. No new damage authority,
// scripted target health or persistent per-actor HUD state.
void Q230RenderHealthHud(const float* mvp) {
    if(!mvp||!gPlayerSession||gPlayerSession->saveBlocked)return;
    const double now=std::chrono::duration<double>(Fo3GameplayNow().time_since_epoch()).count();
    const std::array<float,3> eye{gQ210Head[0],gQ210Head[1],gQ210Head[2]};
    for(const auto& actor:gQ230NpcActors){
        const auto* bar=gQ230HealthBars.Actor(actor.source.refFormId);
        if(!bar||bar->Alpha(now)<=0||!actor.renderVisible||actor.runtime.offScene||actor.rigs.empty())continue;
        std::array<float,3> anchor{};
        if(Q230LiveBone(actor,actor.headBone,anchor))
            anchor[1]+=.20f; // VR: clear the animated authored head mesh.
        else if(actor.renderBoundsReady){
            const float oldY=actor.rigs[0].scenePlacement[13];
            anchor={actor.runtime.position[0],
                actor.runtime.position[1]+std::max(0.f,actor.renderBounds.maxY-oldY)+.12f,
                actor.runtime.position[2]};
        }else continue;
        fo3healthui::RenderBar(mvp,anchor,eye,.28f,*bar,now,true,fo3healthui::Style::Enemy);
    }
    // The left hand is tracked in world metres; hide when tracking drops or
    // when the physical Pip-Boy is in focus to avoid covering its controls.
    if(gQ210LeftHandValid&&!Fo3PipboyFocus()){
        const auto anchor=std::array<float,3>{gQ210LeftHand[0],gQ210LeftHand[1]+.16f,gQ210LeftHand[2]};
        fo3healthui::RenderBar(mvp,anchor,eye,.18f,gQ230HealthBars.player,now,false,fo3healthui::Style::Player);
    }
}
// The main target is allocated/bound by RenderEye, but its first draw is
// deferred until all independent offscreen reflection work has completed.
// Q234: water and ordinary post-world UI do not modify depth after the
// refraction snapshot. Retain the first resolved depth for XR composition.
bool q234PreWaterDepthResolved = false;
uint64_t q234ElidedDepthResolves = 0u;
uint64_t q234RetainedDepthResolves = 0u;

void Q238SelectMainTarget(bool allowRtt);
bool Q238HalfFloatTarget();

void Q233BeginMainEyeWorld() {
    fqperf::BeginHdrPass();
    GLboolean depthWrite=GL_TRUE;glGetBooleanv(GL_DEPTH_WRITEMASK,&depthWrite);
    glDepthMask(GL_TRUE);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glDepthMask(depthWrite);
    if (!IsFo3LoadingVisible() && !gFo3Environment.interior && gWaterSkyMvpReadyQ2090) {
        fqperf::GpuScope gpuSky(fqperf::GpuSky);
        RenderFo3PcSky(gWaterSkyMvpQ2090);
    }
}

#include "rendering/mesh/fo3-world-bursts.inc"
#include "rendering/mesh/fo3-actor-effect-render.inc"
void RenderScene(const float* mvp) {
    Q1970RenderStallScopeQ19 q1970RenderStallScope;
    if (!gSceneReady) Q1030BootMegatonOnRender();
    ProcessQ74TransitionRequest();

    // A loading eye is replaced completely: skip invisible world draws, shadow
    // map rebuilds, reflections, terrain and actors while preparation advances.
    if (IsFo3LoadingVisible()) {Q233BeginMainEyeWorld();return;}
    if (!gSceneReady || !gProgram || gObjects.empty()) {Q233BeginMainEyeWorld();return;}

    static uint64_t q209aWaterHeartbeatFrame = 0u;
    ++q209aWaterHeartbeatFrame;
    if (q209aWaterHeartbeatFrame == 1u ||
        (q209aWaterHeartbeatFrame % 300u) == 0u) {
        Q6H_LOGI("Q20.9A WATER HEARTBEAT: build=Q20.9A exteriorStreaming=%d worldspace=%08X currentCell=%08X grid=(%d,%d) nearbyWaterCells=%zu sceneObjects=%zu",
                 gExteriorStreamingActiveQ1890 ? 1 : 0,
                 gExteriorWorldspaceQ1890,
                 gCurrentCellFormId,
                 gExteriorWindowGridXQ1890,
                 gExteriorWindowGridYQ1890,
                 GetFo3WaterCellsQ2070().size(),
                 gObjects.size());
    }

    GLint mainProgram = 0, mainVao = 0, previousActiveTexture = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &mainProgram);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &mainVao);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &previousActiveTexture);
    if (mainProgram == 0) {Q233BeginMainEyeWorld();return;}

    Q2015FrustumCullScope q2015FrustumScope(mvp);
    Q2017PrepareOpaqueOrder();
    q241::Prepare();

    GLint previousTexture0 = 0, previousTexture1 = 0, previousTexture2 = 0, previousTexture3 = 0;
    GLint previousTexture4CubeQ2050 = 0, previousTexture5Q2050 = 0;
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture0);
    glActiveTexture(GL_TEXTURE1);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture1);
    glActiveTexture(GL_TEXTURE2);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture2);
    glActiveTexture(GL_TEXTURE3);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture3);
    glActiveTexture(GL_TEXTURE4);
    glGetIntegerv(GL_TEXTURE_BINDING_CUBE_MAP, &previousTexture4CubeQ2050);
    glActiveTexture(GL_TEXTURE5);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture5Q2050);
    glActiveTexture(GL_TEXTURE0);

    const GLboolean cullWasEnabled = glIsEnabled(GL_CULL_FACE);
    const GLboolean offsetWasEnabled = glIsEnabled(GL_POLYGON_OFFSET_FILL);
    GLint previousFront = GL_CCW, previousCull = GL_BACK;
    GLfloat previousOffsetFactor=0, previousOffsetUnits=0;
    glGetIntegerv(GL_FRONT_FACE, &previousFront);
    glGetIntegerv(GL_CULL_FACE_MODE, &previousCull);
    glGetFloatv(GL_POLYGON_OFFSET_FACTOR, &previousOffsetFactor);
    glGetFloatv(GL_POLYGON_OFFSET_UNITS, &previousOffsetUnits);
    const GLboolean blendWasEnabled = glIsEnabled(GL_BLEND);
    const GLboolean depthTestWasEnabledQ1200 = glIsEnabled(GL_DEPTH_TEST);
    GLboolean previousDepthMask = GL_TRUE;
    glGetBooleanv(GL_DEPTH_WRITEMASK, &previousDepthMask);
    GLint previousDepthFuncQ2050 = GL_LESS;
    glGetIntegerv(GL_DEPTH_FUNC, &previousDepthFuncQ2050);
    GLint previousBlendSrcRgb = GL_ONE, previousBlendDstRgb = GL_ZERO;
    GLint previousBlendSrcAlpha = GL_ONE, previousBlendDstAlpha = GL_ZERO;
    glGetIntegerv(GL_BLEND_SRC_RGB, &previousBlendSrcRgb);
    glGetIntegerv(GL_BLEND_DST_RGB, &previousBlendDstRgb);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &previousBlendSrcAlpha);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &previousBlendDstAlpha);

    glUseProgram(gProgram);
    glUniformMatrix4fv(gMvpLocation, 1, GL_FALSE, mvp);
    glUniform2f(gLodFadePlayerLocationQ2021, gQ2021PlayerSceneX, gQ2021PlayerSceneZ);
    gOpaqueLodClipCount = Q1900BuildNativeLodClipCells(gOpaqueLodClipCells, false);
    if (gOpaqueLodClipCount > 0)
        glUniform4fv(gNativeLodClipCellsLocationQ1900, gOpaqueLodClipCount, gOpaqueLodClipCells);
    glUniform1f(gFastMaterialLocation, 0.0f);
    if (gWaterReflectionClipEnabledLocationQ2090 >= 0) {
        glUniform1f(gWaterReflectionClipEnabledLocationQ2090, 0.0f);
    }
    glUniform1i(gDiffuseLocation, 0);
    glUniform1i(gNormalLocation, 1);
    glUniform1i(gGlowLocationQ1020, 2);
    if (gEnvironmentCubeLocationQ2050 >= 0)
        glUniform1i(gEnvironmentCubeLocationQ2050, 4);
    if (gEnvironmentMaskLocationQ2050 >= 0)
        glUniform1i(gEnvironmentMaskLocationQ2050, 5);
    const Fo3Environment& q1000Env = GetFo3RenderEnvironment();
    float q203dPcLightDirection[3]{0.35f, 0.85f, 0.40f};
    const bool q203dPcLightReady =
        !q1000Env.interior && GetFo3PcLightDirection(q203dPcLightDirection);
    glUniform1i(gInteriorModeLocation, q1000Env.interior ? 1 : 0);
    if (q1000Env.valid) {
        float q1500Ambient[3]{q1000Env.ambient[0], q1000Env.ambient[1], q1000Env.ambient[2]};
        glUniform3fv(gAmbientColorLocationQ1000, 1, q1500Ambient);
        glUniform3fv(gSunlightColorLocationQ1000, 1, q1000Env.sunlight);
        glUniform3fv(gSunDirectionLocationQ1000, 1,
                     q203dPcLightReady ? q203dPcLightDirection : q1000Env.sunDirection);
    } else {
        glUniform3f(gAmbientColorLocationQ1000, 0.34f, 0.34f, 0.34f);
        glUniform3f(gSunlightColorLocationQ1000, 0.66f, 0.66f, 0.66f);
        glUniform3f(gSunDirectionLocationQ1000, 0.35f, 0.85f, 0.40f);
    }


    glUniform3fv(gEyePositionLocationQ1010, 1, gFo3EyePosition);
    {
        float positions[FO3_SHADER_LIGHTS*4],colours[FO3_SHADER_LIGHTS*4];
        std::copy_n(gFo3SelectedLightPosRadius,FO3_SHADER_LIGHTS*4,positions);
        std::copy_n(gFo3SelectedLightColorFalloff,FO3_SHADER_LIGHTS*4,colours);
        glUniform1i(gLocalLightCountLocationQ1010,WithPipLight(gFo3SelectedLightCount,positions,colours));
        glUniform4fv(gLocalLightPosRadiusLocationQ1010,FO3_SHADER_LIGHTS,positions);
        glUniform4fv(gLocalLightColorFalloffLocationQ1010,FO3_SHADER_LIGHTS,colours);
    }
    if (gFogPowerLocationQ1410 >= 0) glUniform1f(gFogPowerLocationQ1410, GetFo3FogPower());
    if (!q1000Env.interior) Q1590UploadPcSp17LightConstants();

    const float q1532StaticFogNear =
        (q1000Env.valid && q1000Env.fogFar > q1000Env.fogNear + 1.0f)
            ? std::max(0.0f, q1000Env.fogNear / FO3_UNITS_PER_METRE)
            : 10000.0f;
    const float q1532StaticFogFar =
        (q1000Env.valid && q1000Env.fogFar > q1000Env.fogNear + 1.0f)
            ? std::max(0.1f, q1000Env.fogFar / FO3_UNITS_PER_METRE)
            : 10001.0f;
    if (gFogNearVertexLocationQ1532 >= 0)
        glUniform1f(gFogNearVertexLocationQ1532, q1532StaticFogNear);
    if (gFogFarVertexLocationQ1532 >= 0)
        glUniform1f(gFogFarVertexLocationQ1532, q1532StaticFogFar);
    if (gFogPowerVertexLocationQ1532 >= 0)
        glUniform1f(gFogPowerVertexLocationQ1532, GetFo3FogPower());
    if (gSunDirectionVertexLocationQ1540 >= 0) {
        if (q203dPcLightReady) {
            glUniform3fv(gSunDirectionVertexLocationQ1540, 1, q203dPcLightDirection);
        } else if (q1000Env.valid) {
            glUniform3fv(gSunDirectionVertexLocationQ1540, 1, q1000Env.sunDirection);
        } else {
            glUniform3f(gSunDirectionVertexLocationQ1540, 0.35f, 0.85f, 0.40f);
        }
    }

    static int q203dLastLightHourBucket = -1;
    const int q203dLightHourBucket =
        static_cast<int>(std::floor(GetFo3TimeOfDayHour() * 10.0f));
    if (q203dPcLightReady && q203dLightHourBucket != q203dLastLightHourBucket) {
        q203dLastLightHourBucket = q203dLightHourBucket;
        Q6H_LOGI(
            "Q20.3D LIGHTDATA: hour=%.2f pcLightOpenXR=(%.7f %.7f %.7f) oldSynthetic=(%.7f %.7f %.7f) source=PC_LAND_c18 anchors=00,12,18 interpolation=SLERP bridge=explicit staticSP17=1 LAND=1 skySun=unchanged",
            GetFo3TimeOfDayHour(),
            q203dPcLightDirection[0], q203dPcLightDirection[1], q203dPcLightDirection[2],
            q1000Env.sunDirection[0], q1000Env.sunDirection[1], q1000Env.sunDirection[2]);
    }
    if (gEyePositionVertexLocationQ1630 >= 0) {
        glUniform3fv(gEyePositionVertexLocationQ1630, 1, gFo3EyePosition);
    }
    if (q1000Env.valid && q1000Env.fogFar > q1000Env.fogNear + 1.0f) {
        glUniform3fv(gFogColorLocationQ1010, 1, q1000Env.fog);
        glUniform1f(gFogNearLocationQ1010, std::max(0.0f, q1000Env.fogNear / FO3_UNITS_PER_METRE));
        glUniform1f(gFogFarLocationQ1010, std::max(0.1f, q1000Env.fogFar / FO3_UNITS_PER_METRE));
    } else {
        glUniform3f(gFogColorLocationQ1010, 0.0f, 0.0f, 0.0f);
        glUniform1f(gFogNearLocationQ1010, 10000.0f);
        glUniform1f(gFogFarLocationQ1010, 10001.0f);
    }

    const bool q1050ShadowActive = false;
    static bool q1430Logged = false;
    if (!q1430Logged) {
        q1430Logged = true;
        Q6H_LOGI("Q14.3 VANILLA EXTERIOR SHADOWS: staticArchCast=0 landCast=0 directionalLambert=1 actorShadowScope=unchanged q1050WorldShadowMap=disabled tint=none source=FO3-default-render-semantics");
    }
    if (gLightMvpLocationQ1050 >= 0) glUniformMatrix4fv(gLightMvpLocationQ1050,1,GL_FALSE,gLightMvpQ1050);
    if (gShadowMapLocationQ1050 >= 0) glUniform1i(gShadowMapLocationQ1050,3);
    if (gShadowTexelLocationQ1050 >= 0) glUniform2f(gShadowTexelLocationQ1050,1.0f/Q1050_SHADOW_SIZE,1.0f/Q1050_SHADOW_SIZE);
    if (gShadowsEnabledLocationQ1050 >= 0) glUniform1f(gShadowsEnabledLocationQ1050,q1050ShadowActive?1.0f:0.0f);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D,q1050ShadowActive?gShadowDepthQ1050:0u);
    glActiveTexture(GL_TEXTURE0);
    float q2090PlaneY = 0.0f;
    float q2090HeightGame = 0.0f;
    uint32_t q2090PlaneCell = 0u, q2090PlaneType = 0u;
    bool q2090HavePlane=false, q209bWaterInFrustum=false, q2090ReflectionReady=false;
    float q2090ReflectionMvp[16]{};
    size_t q209bExposedCells=0;
    uint64_t q2019WaterReflectionCallUs=0;
    if (gExteriorStreamingActiveQ1890 && gExteriorWorldspaceQ1890 != 0u) {
        // Keep authored WATR water and its refraction, but skip the costly
        // mirrored-world planar reflection pass on standalone Quest (Q244).
        q2090HavePlane = GetFo3DominantWaterPlaneQ2070(
            gFo3EyePosition[0], gFo3EyePosition[2],
            gExteriorOriginXQ1890, gExteriorOriginYQ1890,
            gExteriorOriginZQ1890, FLOOR_Y, SCENE_FORWARD,
            FO3_UNITS_PER_METRE,
            &q2090PlaneY, &q2090HeightGame,
            &q2090PlaneCell, &q2090PlaneType);

        q209bExposedCells = GetFo3ExposedWaterCellCountQ209B();
        q209bWaterInFrustum =
            q2090HavePlane && q209bExposedCells > 0u &&
            IsFo3WaterPotentiallyVisibleQ209B(
                mvp,
                gExteriorOriginXQ1890,
                gExteriorOriginYQ1890,
                gExteriorOriginZQ1890,
                FLOOR_Y,
                SCENE_FORWARD,
                FO3_UNITS_PER_METRE);
        // Q244: No reflection FBO, no reflected sky or world submission.
        // The water shader falls back to authored WATR reflection colour;
        // underlying colour/depth refraction and gameplay water remain intact.
        q2090ReflectionReady = false;
        q2019WaterReflectionCallUs = 0u;

        static uint32_t q2090LastPlaneCellLogged = 0u;
        static int q209bLastExposedLogged = -1;
        static int q209bLastFrustumLogged = -1;
        if ((q2090HavePlane && q2090PlaneCell != q2090LastPlaneCellLogged) ||
            static_cast<int>(q209bExposedCells) != q209bLastExposedLogged ||
            (q209bWaterInFrustum ? 1 : 0) != q209bLastFrustumLogged) {
            q2090LastPlaneCellLogged = q2090PlaneCell;
            q209bLastExposedLogged = static_cast<int>(q209bExposedCells);
            q209bLastFrustumLogged = q209bWaterInFrustum ? 1 : 0;
            Q6H_LOGI("Q20.9B WATER VISIBILITY: worldspace=%08X loaded=%zu exposed=%zu frustumVisible=%d dominantCell=%08X WATR=%08X heightGame=%.3f planeSceneY=%.5f reflectionReady=%d policy=LAND-min<water+homogeneous-frustum",
                     gExteriorWorldspaceQ1890,
                     GetFo3WaterCellsQ2070().size(),
                     q209bExposedCells,
                     q209bWaterInFrustum ? 1 : 0,
                     q2090PlaneCell, q2090PlaneType,
                     q2090HeightGame, q2090PlaneY,
                     q2090ReflectionReady ? 1 : 0);
        }

    }
    // No main-eye colour/depth has been drawn yet: the mirror cannot interrupt
    // an in-flight HDR scene. Restore the main camera after the mirror shader.
    Q238SelectMainTarget(!q209bWaterInFrustum);
    Q233BeginMainEyeWorld();
    fqmotion::eye.Main();
    glUseProgram(gProgram);
    glUniformMatrix4fv(gMvpLocation,1,GL_FALSE,mvp);
    const GLboolean q2021MainA2cWas = glIsEnabled(GL_SAMPLE_ALPHA_TO_COVERAGE);
    fqopaque::Begin(gStereoFrame);
    const auto q2017OpaqueStarted = std::chrono::steady_clock::now();
    glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE); glDepthFunc(GL_LEQUAL);
    glEnable(GL_CULL_FACE); glCullFace(GL_BACK); glFrontFace(GL_CCW);
    glDisable(GL_BLEND); glDisable(GL_POLYGON_OFFSET_FILL);
    glUniform1f(gFastMaterialLocation, fqopaque::Options().fastMaterial ? 1.0f : 0.0f);
    glDisable(GL_BLEND);
    if (q2060MsaaActive && q2060MsaaSamples > 1)
        glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    {
    fqfoveation::Scope foveation;
    { fqperf::GpuScope gpuPass(fqperf::GpuNative); fqopaque::PhaseScope scope(fqopaque::NativeLod,gStereoFrame); Q1990RenderNativeLod(false); }
    { fqperf::GpuScope gpuPass(fqperf::GpuDetailed); fqopaque::PhaseScope scope(fqopaque::DetailedWorld,gStereoFrame); Q2017RenderOpaqueDetailedInstanced(); }
    } // Restore full shading before actors, hands and alpha/UI passes.
    { fqperf::GpuScope gpuPass(fqperf::GpuNpc); fqopaque::PhaseScope scope(fqopaque::Npc,gStereoFrame); Q230RenderNpcActors(false); }
    { fqperf::GpuScope gpuPass(fqperf::GpuPlayer); fqopaque::PhaseScope scope(fqopaque::Player,gStereoFrame); Q210RenderPlayerBody(false); }
    if (!q2021MainA2cWas)
        glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    const uint64_t q2017OpaqueUs = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() -
            q2017OpaqueStarted).count());

    fqopaque::End(static_cast<double>(q2017OpaqueUs), gMainBatches.visible);
    glUniform1f(gFastMaterialLocation, 0.0f);
    if ((fqopaque::passes % 120u) == 1u) {
        Q6H_LOGI("OPAQUE PERF rollingEyePasses=%u totalCpuUs=%.1f prepCpuUs=%.1f submitCpuUs=%.1f otherCpuUs=%.1f gpuQueryMeanUs=%.1f gpuSamples=%u gpuSupported=%d gpuDisjoint=%llu gpuDropped=%llu draws=%.1f states=%.1f uniforms=%.1f textures=%.1f vaos=%.1f stateQueries=%.1f visibleDetailed=%.1f vertices=%.0f triangles=%.0f fastMaterial=%d renderScale=%.2f",
            fqopaque::submission.count, fqopaque::totalCpu.Mean(), fqopaque::preparation.Mean(), fqopaque::submission.Mean(), fqopaque::otherCpu.Mean(),
            fqopaque::timer.gpu.Mean(), fqopaque::timer.gpu.count, fqopaque::timer.supported,
            (unsigned long long)fqopaque::timer.disjoints, (unsigned long long)fqopaque::timer.dropped,
            fqopaque::drawCalls.Mean(), fqopaque::stateChanges.Mean(), fqopaque::uniformUploads.Mean(),
            fqopaque::textureBinds.Mean(), fqopaque::vaoBinds.Mean(), fqopaque::stateQueries.Mean(),
            fqopaque::visible.Mean(), fqopaque::vertices.Mean(), fqopaque::vertices.Mean()/3.0,
            fqopaque::Options().fastMaterial, fqopaque::Options().scale);
    }

    // Emit a matched pair of per-eye snapshots every 60 stereo frames.
    // CPU and geometry are from this pass; GPU means are delayed independent samples.
    if (gStereoFrame % 60u == 0u) {
        const auto& p=fqopaque::phases[fqopaque::eye];
        const auto& gpu=fqopaque::timer.eyeGpu[fqopaque::eye];
        const auto& lod=fqopaque::nativeWork;
        const auto& detail=fqopaque::detailedWork;
        Q6H_LOGI("Q237 NATIVE INDEX: eye=%u indexedDraws=%llu indexedCorners=%llu uniqueVertices=%llu legacyCorners=%llu source=original-NIF-indices",
            fqopaque::eye, (unsigned long long)lod.indexedDraws,
            (unsigned long long)lod.indexedCorners, (unsigned long long)lod.uniqueVertices,
            (unsigned long long)lod.legacyCorners);
        Q6H_LOGI("OPAQUE BREAKDOWN frame=%llu eye=%u nativeLodUs=%.1f detailedWorldUs=%.1f npcUs=%.1f playerUs=%.1f totalUs=%llu nativeLodCpuUs=%.1f nativeLodGpuUs=%.1f nativeGpuSamples=%u detailedCpuUs=%.1f detailedGpuUs=%.1f detailedGpuSamples=%u gpuSupported=%d gpuDisjoint=%llu gpuDropped=%llu gpuWindow=delayed-rolling-per-eye cpuWindow=current-eye",
            (unsigned long long)gStereoFrame,fqopaque::eye,
            p[0].lastCpu,p[1].lastCpu,p[2].lastCpu,p[3].lastCpu,(unsigned long long)q2017OpaqueUs,
            p[0].lastCpu,gpu[0].count ? gpu[0].Mean() : -1.0,gpu[0].count,
            p[1].lastCpu,gpu[1].count ? gpu[1].Mean() : -1.0,gpu[1].count,
            fqopaque::timer.supported,(unsigned long long)fqopaque::timer.disjoints,(unsigned long long)fqopaque::timer.dropped);
        Q6H_LOGI("NATIVE LOD WORK frame=%llu eye=%u level32Terrain=%llu level16Terrain=%llu level8Terrain=%llu level4Terrain=%llu level4Objects=%llu highVwd=%llu draws=%llu vertices=%llu triangles=%llu residentLevel4=%zu residentCoarse=%zu residentHigh=%zu residentBlocks=%llu consideredBlocks=%llu windowRejectedBlocks=%llu refinementRejectedBlocks=%llu frustumRejectedBlocks=%llu frustumRejectedShapes=%llu eligibleShapes=%llu radiusCells=%d blockRadius=%d targetBlocks=%zu radiusMode=%s minimalObjectMaterial=%d clipBypass=%d",
            (unsigned long long)gStereoFrame,fqopaque::eye,
            (unsigned long long)lod.level32,(unsigned long long)lod.level16,(unsigned long long)lod.level8,
            (unsigned long long)lod.level4Terrain,(unsigned long long)lod.level4Objects,(unsigned long long)lod.high,
            (unsigned long long)p[0].lastDraws,(unsigned long long)p[0].lastVertices,(unsigned long long)(p[0].lastVertices/3),
            gQ1990NativeLodBlocks.size(),gQ2023CoarseTerrainTiles.size(),gQ2023HighObjectBlocks.size(),
            (unsigned long long)lod.resident,(unsigned long long)lod.considered,(unsigned long long)lod.windowRejected,
            (unsigned long long)lod.refinementRejected,(unsigned long long)lod.frustumRejectedBlocks,
            (unsigned long long)lod.frustumRejectedShapes,(unsigned long long)lod.eligibleShapes,
            Q2024ObjectRadiusCells(),Q2024ObjectBlockRadius(),Q2024ObjectTargetBlocks(),
            fqopaque::Options().lodRadius20 ? "diagnostic20" : "authored31",
            fqopaque::Options().lodMinimal,fqopaque::Options().lodClipBypass);
        Q6H_LOGI("DETAILED WORLD WORK frame=%llu eye=%u visibleObjects=%zu instancedObjects=%zu instancedDraws=%zu fallbackDraws=%zu draws=%llu vertices=%llu triangles=%llu",
            (unsigned long long)gStereoFrame,fqopaque::eye,detail.visible,detail.instanced,detail.instancedDraws,detail.fallbackDraws,
            (unsigned long long)p[1].lastDraws,(unsigned long long)p[1].lastVertices,(unsigned long long)(p[1].lastVertices/3));
    }

    fqperf::GpuScope gpuAlpha(fqperf::GpuAlpha);
    const auto q2017AlphaStarted = std::chrono::steady_clock::now();
    glEnable(GL_BLEND);
    Q1990RenderNativeLod(true);
    Q230RenderNpcActors(true);
    Q210RenderPlayerBody(true);
    for (const GpuObject* alpha : gAlphaFrameOrder) {
        const GpuObject& object = *alpha;
        if (object.zBufferTestQ1200) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
        glDepthMask(object.zBufferWriteQ1200 ? GL_TRUE : GL_FALSE);
        glBlendFunc(Q1150BlendFactor(object.alphaSourceBlend, true),
                    Q1150BlendFactor(object.alphaDestBlend, false));
        DrawSceneObject(object);
    }
    if(fqperf::capture.recording&&!gWaterReflectionPassQ2090&&q241::frame==gStereoFrame){
        auto& f=fqperf::capture.current;
        f.stereoTested=q241::tested;f.stereoHidden=q241::hidden;
        f.wallHidden=q241::wallHidden;f.stereoHiddenCorners=q241::hiddenCorners;
        f.stereoCullUs=uint64_t(q241::buildUs+q241::testUs);
    }
    fo3addonrenderer::DrawAddons();
    fo3worldfx::Draw(mvp);
    const uint64_t q2017AlphaUs = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() -
            q2017AlphaStarted).count());

    gpuAlpha.Finish();
    fqperf::GpuScope gpuEnvironment(fqperf::GpuEnvironment);
    const auto q2017EnvStarted = std::chrono::steady_clock::now();
    // Q20.5 PC apitrace calls 14054-14061: Fallout switches to a
    // dedicated environment pass with ZWRITE=FALSE, ZFUNC=EQUAL and
    // additive ONE/ONE blending. Re-draw only authored reflective shapes.
    size_t q2050EnvironmentDraws = 0u;
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_EQUAL);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    if (gEnvironmentPassEnabledQ205A) {
        for (const GpuObject* reflective : gEnvironmentFrameOrder) {
            const GpuObject& object = *reflective;
            const int batchIndex=gMainBatches.reflectiveBatchByObject[reflective-gObjects.data()];
            if(batchIndex>=0){
                const auto& batch=gMainBatches.batches[size_t(batchIndex)];
                if(batch.representative!=reflective)continue;
                DrawInstanceBatch(gMainBatches,batch,true);
                if(fqperf::capture.recording)
                    fqperf::capture.current.reflectiveBatchSavings+=batch.count-1;
            }else DrawSceneObject(object, true);
            ++q2050EnvironmentDraws;
        }
    }
    static bool q2050PassLogged = false;
    if (!q2050PassLogged) {
        q2050PassLogged = true;
        Q6H_LOGI("Q20.5 ENV PASS READY: draws=%zu source=SP17-SLS2057/2058+nif-slots4,5 pcTraceCalls=14054-14114 blend=ONE+ONE depthFunc=EQUAL depthWrite=0 cube=authored customMask=authored envScale=authored globalPost=Q20.4F-unchanged pcPerObjectFade=pending",
                 q2050EnvironmentDraws);
    }
    ++gEnvironmentHeartbeatFrameQ205A;
    if ((gEnvironmentHeartbeatFrameQ205A % 300u) == 1u) {
        Q6H_LOGI("Q20.5A ENV HEARTBEAT: passEnabled=%d drawsThisEye=%zu candidatesSeen=%zu enabledMaterials=%zu cubeFailures=%zu maskFailures=%zu objects=%zu",
                 gEnvironmentPassEnabledQ205A ? 1 : 0,
                 q2050EnvironmentDraws,
                 gEnvironmentCandidatesQ205A,
                 gEnvironmentEnabledMaterialsQ205A,
                 gEnvironmentCubeFailuresQ205A,
                 gEnvironmentMaskFailuresQ205A,
                 gObjects.size());
    }

    glDepthFunc(static_cast<GLenum>(previousDepthFuncQ2050));
    glDepthMask(previousDepthMask);
    if (depthTestWasEnabledQ1200) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
    glBlendFuncSeparate(static_cast<GLenum>(previousBlendSrcRgb),
                        static_cast<GLenum>(previousBlendDstRgb),
                        static_cast<GLenum>(previousBlendSrcAlpha),
                        static_cast<GLenum>(previousBlendDstAlpha));
    if (blendWasEnabled) glEnable(GL_BLEND); else glDisable(GL_BLEND);
    const uint64_t q2017EnvUs = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() -
            q2017EnvStarted).count());

    gpuEnvironment.Finish();
    static uint64_t q2017PhaseEye = 0u;
    ++q2017PhaseEye;
    if ((q2017PhaseEye % 240u) == 1u ||
        q2017AlphaUs >= 12000u ||
        q2017EnvUs >= 12000u) {
        Q6H_LOGI("Q20.17 RENDER PHASES: opaqueUs=%llu alphaUs=%llu envUs=%llu sceneObjects=%zu lodBlocks=%zu",
                 static_cast<unsigned long long>(q2017OpaqueUs),
                 static_cast<unsigned long long>(q2017AlphaUs),
                 static_cast<unsigned long long>(q2017EnvUs),
                 gObjects.size(), gQ1990NativeLodBlocks.size());
    }

    // Q20.7B: LAND must be present in the depth buffer before water.
    // RenderFo3CollisionOverlay is the historical hook name but currently
    // dispatches the real LAND terrain renderer. Q20.7A drew water first with
    // depthWrite=0, so LAND painted over nearly the entire water plane.
    glFrontFace(static_cast<GLenum>(previousFront));
    glCullFace(static_cast<GLenum>(previousCull));
    if(cullWasEnabled) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
    glPolygonOffset(previousOffsetFactor, previousOffsetUnits);
    if(offsetWasEnabled) glEnable(GL_POLYGON_OFFSET_FILL); else glDisable(GL_POLYGON_OFFSET_FILL);
    SetFo3TerrainColorFormatQ238(Q238HalfFloatTarget());
    {fqfoveation::Scope foveation; fqperf::GpuScope gpuTerrain(fqperf::GpuTerrain); RenderFo3CollisionOverlay(mvp);}

    if (gExteriorStreamingActiveQ1890 && gExteriorWorldspaceQ1890 != 0u) {
        const auto q2019WaterPostStarted =
            std::chrono::steady_clock::now();
        const bool q2080SceneSnapshotReady =
            q209bWaterInFrustum && q2060MsaaActive && q2060MsaaSamples > 1 &&
            q2060MsaaFbo != 0u && q1280PostFbo != 0u &&
            q1280PostColor != 0u && q1370PostDepth != 0u &&
            q1280PostWidth > 0 && q1280PostHeight > 0;
        if (q2080SceneSnapshotReady) {
            // Refraction still receives original colour AND depth.
            Q2060ResolveEyeMsaaQ2060();
            q234PreWaterDepthResolved = true;
            if(fqperf::capture.recording)++fqperf::capture.current.waterSnapshots;
            fqperf::ContinueHdrPass();
            glBindFramebuffer(GL_FRAMEBUFFER, q2060MsaaFbo);
            glViewport(0, 0, q1280PostWidth, q1280PostHeight);
        }

        const float q2080FallbackSunDirection[3]{0.35f, 0.85f, 0.40f};
        const float q2080FallbackSunColor[3]{1.0f, 1.0f, 1.0f};
        const float q2080FallbackFogColor[3]{0.0f, 0.0f, 0.0f};
        const float* q2080SunDirection = q203dPcLightReady
            ? q203dPcLightDirection
            : (q1000Env.valid ? q1000Env.sunDirection : q2080FallbackSunDirection);
        const float* q2080SunColor = q1000Env.valid
            ? q1000Env.sunlight : q2080FallbackSunColor;
        const float* q2080FogColor = q1000Env.valid
            ? q1000Env.fog : q2080FallbackFogColor;
        constexpr float q2080NearClipMetres = 0.04f;
        constexpr float q2080FarClipMetres =
            125000.0f / FO3_UNITS_PER_METRE;

        const auto q2019WaterDrawStarted =
            std::chrono::steady_clock::now();
        fqperf::GpuScope gpuWater(fqperf::GpuWater);
        if(q209bWaterInFrustum)fqmotion::eye.Block(fqmotion::Water);
        RenderFo3WaterSurfaceQ2070(
            mvp,
            gExteriorOriginXQ1890,
            gExteriorOriginYQ1890,
            gExteriorOriginZQ1890,
            FLOOR_Y,
            SCENE_FORWARD,
            FO3_UNITS_PER_METRE,
            q2080SceneSnapshotReady ? q1280PostColor : 0u,
            q2080SceneSnapshotReady ? q1370PostDepth : 0u,
            q1280PostWidth,
            q1280PostHeight,
            q2080SceneSnapshotReady,
            gFo3EyePosition,
            q2080SunDirection,
            q2080SunColor,
            q2080FogColor,
            q1532StaticFogNear,
            q1532StaticFogFar,
            GetFo3FogPower(),
            q2080NearClipMetres,
            q2080FarClipMetres,
            q2090ReflectionReady ? gWaterReflectionColorQ2090 : 0u,
            q2090ReflectionReady,
            q2090ReflectionReady ? q2090ReflectionMvp : nullptr);
        gpuWater.Finish();
        const uint64_t q2019WaterDrawUs = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() -
                q2019WaterDrawStarted).count());
        const uint64_t q2019WaterPostUs = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() -
                q2019WaterPostStarted).count());
        static uint64_t q2019WaterEyePasses = 0u;
        ++q2019WaterEyePasses;
        if ((q2019WaterEyePasses % 120u) == 1u ||
            q2019WaterReflectionCallUs >= 35000u ||
            q2019WaterPostUs >= 12000u) {
            Q6H_LOGI("Q20.19 WATER OUTSIDE PHASES: reflectionUs=%llu postAndWaterUs=%llu waterDrawUs=%llu reflectionReady=%d waterInFrustum=%d exposedCells=%zu snapshotReady=%d",
                     static_cast<unsigned long long>(q2019WaterReflectionCallUs),
                     static_cast<unsigned long long>(q2019WaterPostUs),
                     static_cast<unsigned long long>(q2019WaterDrawUs),
                     q2090ReflectionReady ? 1 : 0,
                     q209bWaterInFrustum ? 1 : 0,
                     q209bExposedCells,
                     q2080SceneSnapshotReady ? 1 : 0);
        }
    }

    fqmotion::eye.collecting=false;
    glActiveTexture(GL_TEXTURE5);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture5Q2050));
    glActiveTexture(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_CUBE_MAP, static_cast<GLuint>(previousTexture4CubeQ2050));
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture3));
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture2));
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture3));
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture2));
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture1));
    glActiveTexture(GL_TEXTURE0);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture3));
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture2));
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture1));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture0));
    glActiveTexture(static_cast<GLenum>(previousActiveTexture));
    glBindVertexArray(static_cast<GLuint>(mainVao));
    glUseProgram(static_cast<GLuint>(mainProgram));

    if (!gLoggedFirstDraw) {
        gLoggedFirstDraw = true;
        Q6H_LOGI("Q6H VISIBLE: %zu Bethesda-placed Megaton objects submitted to both-eye OpenXR render path using ESM transforms",
                 gObjects.size());
    }
}


void Q6HGenFramebuffers(GLsizei n, GLuint* framebuffers) {
    glGenFramebuffers(n, framebuffers);
    static bool logged = false;
    if (!logged) {
        logged = true;
        Q6H_LOGI("Q10.3 FRAMEBUFFER READY: exteriorBoot=deferred-to-first-render bootstrapCell=NONE");
    }
}

GLuint q1280PostFbo = 0u;
GLuint q1280PostColor = 0u;
GLuint q1370PostDepth = 0u;

// Quest policy: 2x MSAA rather than the PC 8x preference. The Quest scene renders through an
// off-screen HDR target before post processing, so multisampling must live
// here rather than on the final OpenXR full-screen composite.
GLuint q2060MsaaFbo = 0u;
GLuint q2060MsaaColor = 0u;
GLuint q2060MsaaDepth = 0u;
GLsizei q2060MsaaWidth = 0;
GLsizei q2060MsaaHeight = 0;
GLsizei q2060MsaaSamples = 1;
GLint q2060GlMaxSamples = 1;
bool q2060MsaaActive = false;
bool q2060MsaaAttempted = false;
uint64_t q2060MsaaHeartbeatFrame = 0u;
uint32_t q2060OpenXrRecommendedSamples = 0u;
uint32_t q2060OpenXrMaxSamples = 0u;
constexpr GLsizei Q2060_QUEST_REQUESTED_MSAA = 2;

void Q2060SetOpenXrSampleInfo(uint32_t recommendedSamples, uint32_t maxSamples) {
    q2060OpenXrRecommendedSamples = recommendedSamples;
    q2060OpenXrMaxSamples = maxSamples;
    Q6H_LOGI("Q20.6 OPENXR SAMPLE INFO: recommended=%u max=%u sceneMsaaPolicy=Quest2x",
             recommendedSamples, maxSamples);
}

GLuint q1280PostProgram = 0u;
GLuint q1280PostVao = 0u;
GLsizei q1280PostWidth = 0;
GLsizei q1280PostHeight = 0;
GLenum q1280PostInternalFormat = GL_RGBA8;
bool q1280PostActive = false;
fqhdr::RttTarget q238Rtt;
bool q238RttActive=false;
bool Q238HalfFloatTarget(){return q1280PostActive&&q1280PostInternalFormat==GL_RGBA16F;}
void Q238SelectMainTarget(bool allowRtt){
    if(!fqopaque::Options().hdrRtt||!allowRtt||!q1280PostActive||!q2060MsaaActive||q2060MsaaSamples!=2)return;
    const bool first=!q238Rtt.attempted;
    q238RttActive=q238Rtt.Ensure(q1280PostWidth,q1280PostHeight,q1280PostColor,q1280PostInternalFormat,q1280PostFbo);
    if(first)Q6H_LOGI("Q238 HDR RTT: requested=1 ready=%d scope=no-visible-water samples=2 depth=explicit-renderbuffer-copy colour=implicit-EXT",q238RttActive);
    glBindFramebuffer(GL_FRAMEBUFFER,q238RttActive?q238Rtt.fbo:q2060MsaaFbo);
    if(q238RttActive&&fqperf::capture.recording)++fqperf::capture.current.hdrRttEyes;
}
bool q1280PostLoggedGpu = false;

GLint q1280SceneLocation = -1;
GLint q1280FlagsLocation = -1;
GLint q1280SaturationLocation = -1;
GLint q1280ContrastAvgLocation = -1;
GLint q1280ContrastLocation = -1;
GLint q1280BrightnessLocation = -1;
GLint q1280TintColorLocation = -1;
GLint q1280TintValueLocation = -1;
GLint scriptFadeLocation=-1,scriptTintLocation=-1,scriptGradeLocation=-1,scriptBlurLocation=-1;
GLint gammaLocation=-1,turnVignetteLocation=-1;
GLint q1280InteriorModeLocation = -1;
GLint q1280BloomRadiusLocation = -1;
GLint q1280BloomScaleLocation = -1;
GLint q1280BloomThresholdLocation = -1;
GLint q1280BloomAlphaLocation = -1;
GLint q1350ExposureLocation = -1;
GLint q1520TargetLumLocation = -1;
GLint q1670PcBloomLocation = -1;
GLint q1670PcBloomReadyLocation = -1;

GLuint q1350AdaptProgram = 0u;
GLuint q1350AdaptVao = 0u;
GLuint q1350AdaptFbo = 0u;
GLuint q1350AdaptTexture[2]{0u, 0u};
int q1350AdaptIndex = 0;
uint64_t q1350AdaptFrame = 0u;
bool q1350AdaptLoggedReady = false;

GLint q1350AdaptSceneLocation = -1;
GLint q1350AdaptPrevLocation = -1;
GLint q1350AdaptTargetLocation = -1;
GLint q1350AdaptSpeedLocation = -1;
GLint q1350AdaptFirstLocation = -1;

GLuint Q1280CompilePostShader(GLenum type, const char* source) {
    const GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok != GL_TRUE) {
        char log[1024]{};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        Q6H_LOGE("Q12.8 POST shader compile failed: %s", log);
        glDeleteShader(shader);
        return 0u;
    }
    return shader;
}

bool Q1350EnsureAdaptationQ1350() {
    if (q1350AdaptProgram && q1350AdaptVao && q1350AdaptFbo &&
        q1350AdaptTexture[0] && q1350AdaptTexture[1]) return true;

    static const char* adaptVertex = R"(
        #version 300 es
        precision highp float;
        out vec2 vUv;
        void main() {
            vec2 p;
            if (gl_VertexID == 0) p = vec2(-1.0, -1.0);
            else if (gl_VertexID == 1) p = vec2(3.0, -1.0);
            else p = vec2(-1.0, 3.0);
            vUv = p * 0.5 + 0.5;
            gl_Position = vec4(p, 0.0, 1.0);
        }
    )";

    static const char* adaptFragment = R"(
        #version 300 es
        precision highp float;
        uniform sampler2D uScene;
        uniform sampler2D uPrev;
        uniform float uTargetLum;
        uniform float uEyeAdaptSpeed;
        uniform int uFirstFrame;
        out vec4 fragColor;

        float Q1350Lum(vec3 c) {
            return dot(max(c, vec3(0.0)), vec3(0.2126, 0.7152, 0.0722));
        }

        float Q1350UnpackExposure(vec2 rg) {
            return (rg.r + rg.g / 255.0) * 4.0;
        }

        vec2 Q1350PackExposure(float exposure) {
            float normalized = clamp(exposure / 4.0, 0.0, 1.0);
            float scaled = normalized * 255.0;
            float highByte = floor(scaled);
            float lowByte = fract(scaled);
            return vec2(highByte / 255.0, lowByte);
        }

        void main() {
            vec3 currentAverageQ1520 = vec3(0.0);
            for (int y = 0; y < 4; ++y) {
                for (int x = 0; x < 4; ++x) {
                    vec2 uv = (vec2(float(x), float(y)) + vec2(0.5)) / 4.0;
                    currentAverageQ1520 += max(texture(uScene, uv).rgb, vec3(0.0));
                }
            }
            currentAverageQ1520 *= (1.0 / 16.0);

            vec3 previousAverageQ1520 = max(texture(uPrev, vec2(0.5)).rgb, vec3(0.0));

            // ISHDRADAPT uses p = pow(EyeAdaptSpeed, TimingData.z), then
            // (1-p)*previous + p*current. Q15.2 uses one settled comparison step
            // per stereo frame while TimingData.z's CPU feed is traced; steady
            // state is identical and that is the visual target of this build.
            float pQ1520 = clamp(uEyeAdaptSpeed, 0.0, 1.0);
            vec3 adaptedQ1520 = (uFirstFrame != 0)
                ? currentAverageQ1520
                : mix(previousAverageQ1520, currentAverageQ1520, pQ1520);

            float adaptedMagnitudeQ1520 = length(adaptedQ1520);
            float safeMagnitudeQ1520 = max(0.01, adaptedMagnitudeQ1520);
            float clampedMagnitudeQ1520 = min(safeMagnitudeQ1520, max(uTargetLum, 0.01));
            adaptedQ1520 *= clampedMagnitudeQ1520 / safeMagnitudeQ1520;

            // RGB is the adapted/clamped vector itself, matching ISHDRADAPT.
            // Alpha carries current magnitude only for diagnostics.
            fragColor = vec4(adaptedQ1520,
                             clamp(length(currentAverageQ1520) * 0.25, 0.0, 1.0));
        }
    )";

    const GLuint vs = Q1280CompilePostShader(GL_VERTEX_SHADER, adaptVertex);
    const GLuint fs = Q1280CompilePostShader(GL_FRAGMENT_SHADER, adaptFragment);
    if (!vs || !fs) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        return false;
    }

    q1350AdaptProgram = glCreateProgram();
    glAttachShader(q1350AdaptProgram, vs);
    glAttachShader(q1350AdaptProgram, fs);
    glLinkProgram(q1350AdaptProgram);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint linked = GL_FALSE;
    glGetProgramiv(q1350AdaptProgram, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        char log[1024]{};
        glGetProgramInfoLog(q1350AdaptProgram, sizeof(log), nullptr, log);
        Q6H_LOGE("Q13.5 HDR ADAPT program link failed: %s", log);
        glDeleteProgram(q1350AdaptProgram);
        q1350AdaptProgram = 0u;
        return false;
    }

    glGenVertexArrays(1, &q1350AdaptVao);
    glGenFramebuffers(1, &q1350AdaptFbo);
    glGenTextures(2, q1350AdaptTexture);

    // Initial packed exposure = 1.0. Pack(exposure/4 = .25) -> bytes 63,191.
    const uint8_t initialPixel[4]{0u, 0u, 0u, 255u};
    for (GLuint tex : q1350AdaptTexture) {
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, initialPixel);
    }

    q1350AdaptSceneLocation = glGetUniformLocation(q1350AdaptProgram, "uScene");
    q1350AdaptPrevLocation = glGetUniformLocation(q1350AdaptProgram, "uPrev");
    q1350AdaptTargetLocation = glGetUniformLocation(q1350AdaptProgram, "uTargetLum");
    q1350AdaptSpeedLocation = glGetUniformLocation(q1350AdaptProgram, "uEyeAdaptSpeed");
    q1350AdaptFirstLocation = glGetUniformLocation(q1350AdaptProgram, "uFirstFrame");

    if (q1350AdaptSceneLocation < 0 || q1350AdaptPrevLocation < 0 ||
        q1350AdaptTargetLocation < 0 || q1350AdaptSpeedLocation < 0 ||
        q1350AdaptFirstLocation < 0) {
        Q6H_LOGE("Q13.5 HDR ADAPT missing shader uniforms");
        return false;
    }

    q1350AdaptIndex = 0;
    q1350AdaptFrame = 0u;
    if (!q1350AdaptLoggedReady) {
        q1350AdaptLoggedReady = true;
        Q6H_LOGI("Q15.2 SP17 HDR ADAPT READY: probe=4x4-log-average history=RGBA8-packed16 gpuOnly=1 update=eye0-once-per-stereo-frame exposureClamp=0.750..1.350 semantics=eyeAdapt-retention targetLumBridge=quarter-scale sqrtResponse=1");
    }
    return true;
}

void ResetFo3InteriorExposureHistory() { q1350AdaptFrame = 0u;
#ifdef FQ_ENABLE_VULKAN
    fqvk::ResetExposure();
#endif
}

void Q1350UpdateExposureQ1350() {
    if (!q1280PostColor || !Q1350EnsureAdaptationQ1350()) return;
    fqperf::GpuScope gpuExposure(fqperf::GpuExposure);

    GLint oldFramebuffer = 0, oldProgram = 0, oldVao = 0, oldActiveTexture = 0;
    GLint oldTexture0 = 0, oldTexture1 = 0;
    GLint oldViewport[4]{};
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &oldFramebuffer);
    glGetIntegerv(GL_CURRENT_PROGRAM, &oldProgram);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &oldVao);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &oldActiveTexture);
    glGetIntegerv(GL_VIEWPORT, oldViewport);
    const GLboolean oldDepth = glIsEnabled(GL_DEPTH_TEST);
    const GLboolean oldBlend = glIsEnabled(GL_BLEND);
    GLboolean oldDepthMask = GL_TRUE;
    glGetBooleanv(GL_DEPTH_WRITEMASK, &oldDepthMask);

    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &oldTexture0);
    glActiveTexture(GL_TEXTURE1);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &oldTexture1);

    const int nextIndex = 1 - q1350AdaptIndex;
    glBindFramebuffer(GL_FRAMEBUFFER, q1350AdaptFbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, q1350AdaptTexture[nextIndex], 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        Q6H_LOGE("Q13.5 HDR ADAPT FBO incomplete");
        glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(oldFramebuffer));
        return;
    }

    glViewport(0, 0, 1, 1);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDepthMask(GL_FALSE);
    glUseProgram(q1350AdaptProgram);
    glBindVertexArray(q1350AdaptVao);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, q1280PostColor);
    glUniform1i(q1350AdaptSceneLocation, 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, q1350AdaptTexture[q1350AdaptIndex]);
    glUniform1i(q1350AdaptPrevLocation, 1);

    const Fo3ImageSpace& image = GetFo3ImageSpace();
    const float upperLum = image.valid ? std::clamp(image.hdrUpperLumClamp, 0.01f, 4.0f) : 1.0f;
    const float eyeSpeed = image.valid ? std::clamp(image.hdrEyeAdaptSpeed, 0.0f, 1.0f) : 0.5f;
    glUniform1f(q1350AdaptTargetLocation, upperLum);
    glUniform1f(q1350AdaptSpeedLocation, eyeSpeed);
    glUniform1i(q1350AdaptFirstLocation, q1350AdaptFrame == 0u ? 1 : 0);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    q1350AdaptIndex = nextIndex;
    ++q1350AdaptFrame;

    // Adaptation stays entirely on the GPU. The former diagnostic glReadPixels
    // drained all queued world/resolve work every 144 frames (and first use).
    // FQPerf and runtime GPU telemetry observe performance without that stall.

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(oldTexture1));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(oldTexture0));
    glActiveTexture(static_cast<GLenum>(oldActiveTexture));
    glBindVertexArray(static_cast<GLuint>(oldVao));
    glUseProgram(static_cast<GLuint>(oldProgram));
    glDepthMask(oldDepthMask);
    if (oldDepth) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
    if (oldBlend) glEnable(GL_BLEND); else glDisable(GL_BLEND);
    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(oldFramebuffer));
    glViewport(oldViewport[0], oldViewport[1], oldViewport[2], oldViewport[3]);
}

GLint q1670BrightThresholdLocation = -1, q1670BrightScaleLocation = -1;
GLuint q1670BloomFbo = 0u;
GLuint q1670BloomVao = 0u;
GLuint q1670CopyProgram = 0u;
GLuint q1670BrightVerticalProgram = 0u;
GLuint q1670HorizontalProgram = 0u;
GLuint q1670BloomTexture[3]{0u, 0u, 0u}; // 640x256, 256 source/final, 256 vertical
GLenum q1670BloomFormat = 0u;
bool q1670Logged = false;

GLint q1670CopySrcLocation = -1;
GLint q1670BrightSrcLocation = -1;
GLint q1670BrightAvgLocation = -1;
GLint q1670HorizontalSrcLocation = -1;

GLuint Q1670CreateProgramQ1670(const char* fragmentSource) {
    static const char* vertexSource = R"(
        #version 300 es
        precision highp float;
        out vec2 vUv;
        void main() {
            vec2 p;
            if (gl_VertexID == 0) p = vec2(-1.0, -1.0);
            else if (gl_VertexID == 1) p = vec2(3.0, -1.0);
            else p = vec2(-1.0, 3.0);
            vUv = p * 0.5 + 0.5;
            gl_Position = vec4(p, 0.0, 1.0);
        }
    )";

    const GLuint vs = Q1280CompilePostShader(GL_VERTEX_SHADER, vertexSource);
    const GLuint fs = Q1280CompilePostShader(GL_FRAGMENT_SHADER, fragmentSource);
    if (!vs || !fs) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        return 0u;
    }
    const GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        char log[1024]{};
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        Q6H_LOGE("Q15.17 PC BLOOM program link failed: %s", log);
        glDeleteProgram(program);
        return 0u;
    }
    return program;
}

bool Q1670EnsureProgramsQ1670() {
    if (q1670CopyProgram && q1670BrightVerticalProgram &&
        q1670HorizontalProgram && q1670BloomVao) return true;

    static const char* copyFragment = R"(
        #version 300 es
        precision highp float;
        in vec2 vUv;
        uniform sampler2D uSrc;
        out vec4 fragColor;
        void main() { fragColor = texture(uSrc, vUv); }
    )";

    // shaderpackage017 ISBPBLUR15, captured call 4618165. The PC shader
    // thresholds each tap BEFORE Gaussian accumulation, not the final average.
    static const char* brightVerticalFragment = R"(
        #version 300 es
        precision highp float;
        in vec2 vUv;
        uniform sampler2D uSrc;
        uniform sampler2D uAvgLum;
        uniform float uBrightThreshold;
        uniform float uBrightScale;
        out vec4 fragColor;

        vec3 q1670Tap(float y, float w) {
            vec3 c = texture(uSrc, vUv + vec2(0.0, y * 0.00390625)).rgb;
            return max(c - vec3(uBrightThreshold), vec3(0.0)) * w * uBrightScale;
        }

        void main() {
            vec3 sum = vec3(0.0);
            sum += q1670Tap(-7.0, 0.01592836);
            sum += q1670Tap(-6.0, 0.02707780);
            sum += q1670Tap(-5.0, 0.04242321);
            sum += q1670Tap(-4.0, 0.06125478);
            sum += q1670Tap(-3.0, 0.08151247);
            sum += q1670Tap(-2.0, 0.09996681);
            sum += q1670Tap(-1.0, 0.11298860);
            sum += q1670Tap( 0.0, 0.11769580);
            sum += q1670Tap( 1.0, 0.11298860);
            sum += q1670Tap( 2.0, 0.09996681);
            sum += q1670Tap( 3.0, 0.08151247);
            sum += q1670Tap( 4.0, 0.06125478);
            sum += q1670Tap( 5.0, 0.04242321);
            sum += q1670Tap( 6.0, 0.02707780);
            sum += q1670Tap( 7.0, 0.01592836);

            // ISBPBLUR15: dp3 output alpha against (1,1,1). The final captured
            // 256x256 Src0 therefore carries one shared adapted-RGB sum in A.
            float adaptedSum = dot(texture(uAvgLum, vec2(0.5)).rgb, vec3(1.0));
            fragColor = vec4(sum, adaptedSum);
        }
    )";

    // shaderpackage017 ISBLUR15, captured call 4618189.
    static const char* horizontalFragment = R"(
        #version 300 es
        precision highp float;
        in vec2 vUv;
        uniform sampler2D uSrc;
        out vec4 fragColor;

        vec3 q1670Tap(float x, float w) {
            return texture(uSrc, vUv + vec2(x * 0.00390625, 0.0)).rgb * w;
        }

        void main() {
            vec3 sum = vec3(0.0);
            sum += q1670Tap(-7.0, 0.01592836);
            sum += q1670Tap(-6.0, 0.02707780);
            sum += q1670Tap(-5.0, 0.04242321);
            sum += q1670Tap(-4.0, 0.06125478);
            sum += q1670Tap(-3.0, 0.08151247);
            sum += q1670Tap(-2.0, 0.09996681);
            sum += q1670Tap(-1.0, 0.11298860);
            sum += q1670Tap( 0.0, 0.11769580);
            sum += q1670Tap( 1.0, 0.11298860);
            sum += q1670Tap( 2.0, 0.09996681);
            sum += q1670Tap( 3.0, 0.08151247);
            sum += q1670Tap( 4.0, 0.06125478);
            sum += q1670Tap( 5.0, 0.04242321);
            sum += q1670Tap( 6.0, 0.02707780);
            sum += q1670Tap( 7.0, 0.01592836);
            // Vertical alpha is spatially constant, so ISBLUR15 preserving one
            // sampled alpha is equivalent to the captured shader.
            fragColor = vec4(sum, texture(uSrc, vUv).a);
        }
    )";

    q1670CopyProgram = Q1670CreateProgramQ1670(copyFragment);
    q1670BrightVerticalProgram = Q1670CreateProgramQ1670(brightVerticalFragment);
    q1670HorizontalProgram = Q1670CreateProgramQ1670(horizontalFragment);
    if (!q1670CopyProgram || !q1670BrightVerticalProgram || !q1670HorizontalProgram) {
        return false;
    }
    q1670BrightThresholdLocation=glGetUniformLocation(q1670BrightVerticalProgram,"uBrightThreshold");
    q1670BrightScaleLocation=glGetUniformLocation(q1670BrightVerticalProgram,"uBrightScale");
    glGenVertexArrays(1, &q1670BloomVao);

    q1670CopySrcLocation = glGetUniformLocation(q1670CopyProgram, "uSrc");
    q1670BrightSrcLocation = glGetUniformLocation(q1670BrightVerticalProgram, "uSrc");
    q1670BrightAvgLocation = glGetUniformLocation(q1670BrightVerticalProgram, "uAvgLum");
    q1670HorizontalSrcLocation = glGetUniformLocation(q1670HorizontalProgram, "uSrc");
    return q1670CopySrcLocation >= 0 && q1670BrightSrcLocation >= 0 &&
           q1670BrightAvgLocation >= 0 && q1670HorizontalSrcLocation >= 0;
}

bool Q1670AllocateTargetsQ1670() {
    const GLenum wantedFormat = q1280PostInternalFormat == GL_RGBA16F
        ? GL_RGBA16F : GL_RGBA8;
    if (q1670BloomTexture[0] && q1670BloomTexture[1] && q1670BloomTexture[2] &&
        q1670BloomFbo && q1670BloomFormat == wantedFormat) return true;

    if (q1670BloomTexture[0] || q1670BloomTexture[1] || q1670BloomTexture[2]) {
        glDeleteTextures(3, q1670BloomTexture);
        q1670BloomTexture[0] = q1670BloomTexture[1] = q1670BloomTexture[2] = 0u;
    }
    if (!q1670BloomFbo) glGenFramebuffers(1, &q1670BloomFbo);
    glGenTextures(3, q1670BloomTexture);

    const GLenum pixelType = wantedFormat == GL_RGBA16F ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE;
    const GLsizei widths[3]{640, 256, 256};
    const GLsizei heights[3]{256, 256, 256};
    for (int i = 0; i < 3; ++i) {
        glBindTexture(GL_TEXTURE_2D, q1670BloomTexture[i]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, wantedFormat,
                     widths[i], heights[i], 0, GL_RGBA, pixelType, nullptr);
        glBindFramebuffer(GL_FRAMEBUFFER, q1670BloomFbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D, q1670BloomTexture[i], 0);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            Q6H_LOGE("Q15.17 PC BLOOM target incomplete: index=%d format=0x%X", i,
                     static_cast<unsigned>(wantedFormat));
            return false;
        }
    }
    q1670BloomFormat = wantedFormat;
    return true;
}

bool Q1670RenderPcBloomQ1670() {
    if (!q1280PostColor) return false;
    fqperf::GpuScope gpuBloom(fqperf::GpuBloom);

    GLint oldFramebuffer = 0, oldProgram = 0, oldVao = 0, oldActiveTexture = 0;
    GLint oldTexture0 = 0, oldTexture1 = 0;
    GLint oldViewport[4]{};
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &oldFramebuffer);
    glGetIntegerv(GL_CURRENT_PROGRAM, &oldProgram);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &oldVao);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &oldActiveTexture);
    glGetIntegerv(GL_VIEWPORT, oldViewport);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &oldTexture0);
    glActiveTexture(GL_TEXTURE1);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &oldTexture1);
    const GLboolean oldDepth = glIsEnabled(GL_DEPTH_TEST);
    const GLboolean oldBlend = glIsEnabled(GL_BLEND);
    GLboolean oldDepthMask = GL_TRUE;
    glGetBooleanv(GL_DEPTH_WRITEMASK, &oldDepthMask);

    bool ok = Q1670EnsureProgramsQ1670() && Q1670AllocateTargetsQ1670() &&
              Q1350EnsureAdaptationQ1350();
    if (ok) {
        glBindFramebuffer(GL_FRAMEBUFFER, q1670BloomFbo);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
        glDepthMask(GL_FALSE);
        glBindVertexArray(q1670BloomVao);

        // 4618022: 1280x720 scene -> 640x256 with linear filtering.
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D, q1670BloomTexture[0], 0);
        glViewport(0, 0, 640, 256);
        glUseProgram(q1670CopyProgram);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, q1280PostColor);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glUniform1i(q1670CopySrcLocation, 0);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        // 4618043: 640x256 -> 256x256 with point filtering.
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D, q1670BloomTexture[1], 0);
        glViewport(0, 0, 256, 256);
        glBindTexture(GL_TEXTURE_2D, q1670BloomTexture[0]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glUniform1i(q1670CopySrcLocation, 0);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        // 4618165 / ISBPBLUR15: point-sampled vertical bright Gaussian.
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D, q1670BloomTexture[2], 0);
        glUseProgram(q1670BrightVerticalProgram);
        glUniform1f(q1670BrightThresholdLocation,
            gFo3Environment.interior ? (gFo3ImageSpace.valid ? gFo3ImageSpace.hdrBrightClamp : 0.225f) : 0.55f);
        glUniform1f(q1670BrightScaleLocation, gFo3Environment.interior
            ? (gFo3ImageSpace.valid ? gFo3ImageSpace.hdrBrightScale : 0.0f) : 1.0f);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, q1670BloomTexture[1]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glUniform1i(q1670BrightSrcLocation, 0);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, q1350AdaptTexture[q1350AdaptIndex]);
        glUniform1i(q1670BrightAvgLocation, 1);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        // 4618189 / ISBLUR15: point-sampled horizontal Gaussian back into the
        // 256x256 source slot. This is the Src0 texture used by final 4618221.
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D, q1670BloomTexture[1], 0);
        glUseProgram(q1670HorizontalProgram);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, q1670BloomTexture[2]);
        glUniform1i(q1670HorizontalSrcLocation, 0);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        // Final PC sampler is linear at call 4618221.
        glBindTexture(GL_TEXTURE_2D, q1670BloomTexture[1]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        if (!q1670Logged) {
            q1670Logged = true;
            Q6H_LOGI("Q15.17 PC HDR BLOOM: calls=4618022,4618043,4618165,4618189 source=scene stretch=640x256-linear->256x256-point vertical=ISBPBLUR15 horizontal=ISBLUR15 threshold=0.550 scale=1.000 taps=15 radius=7 centerWeight=0.1176958 finalSample=linear format=%s capturedRgbMae=0.000063",
                     q1670BloomFormat == GL_RGBA16F ? "RGBA16F" : "RGBA8-fallback");
        }
    }

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(oldTexture1));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(oldTexture0));
    glActiveTexture(static_cast<GLenum>(oldActiveTexture));
    glBindVertexArray(static_cast<GLuint>(oldVao));
    glUseProgram(static_cast<GLuint>(oldProgram));
    glDepthMask(oldDepthMask);
    if (oldDepth) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
    if (oldBlend) glEnable(GL_BLEND); else glDisable(GL_BLEND);
    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(oldFramebuffer));
    glViewport(oldViewport[0], oldViewport[1], oldViewport[2], oldViewport[3]);
    return ok;
}

void Q1670ShutdownPcBloomQ1670() {
    if (q1670BloomTexture[0] || q1670BloomTexture[1] || q1670BloomTexture[2]) {
        glDeleteTextures(3, q1670BloomTexture);
    }
    if (q1670BloomFbo) glDeleteFramebuffers(1, &q1670BloomFbo);
    if (q1670BloomVao) glDeleteVertexArrays(1, &q1670BloomVao);
    if (q1670CopyProgram) glDeleteProgram(q1670CopyProgram);
    if (q1670BrightVerticalProgram) glDeleteProgram(q1670BrightVerticalProgram);
    if (q1670HorizontalProgram) glDeleteProgram(q1670HorizontalProgram);
    q1670BloomTexture[0] = q1670BloomTexture[1] = q1670BloomTexture[2] = 0u;
    q1670BloomFbo = q1670BloomVao = 0u;
    q1670CopyProgram = q1670BrightVerticalProgram = q1670HorizontalProgram = 0u;
    q1670BloomFormat = 0u;
    q1670Logged = false;
}

bool Q1280EnsurePostProgram() {
    if (q1280PostProgram && q1280PostVao) return true;

    static const char* vertexSource = R"(
        #version 300 es
        precision highp float;
        out vec2 vUv;
        void main() {
            vec2 p;
            if (gl_VertexID == 0) p = vec2(-1.0, -1.0);
            else if (gl_VertexID == 1) p = vec2(3.0, -1.0);
            else p = vec2(-1.0, 3.0);
            vUv = p * 0.5 + 0.5;
            gl_Position = vec4(p, 0.0, 1.0);
        }
    )";

    static const char* fragmentSource = R"(
        #version 300 es
        precision mediump float;
        in vec2 vUv;
        uniform sampler2D uScene;
        uniform int uFlags;
        uniform float uSaturation;
        uniform float uContrastAvg;
        uniform float uContrast;
        uniform float uBrightness;
        uniform vec3 uTintColor;
        uniform float uTintValue;
        uniform vec4 uScriptFade;
        uniform vec4 uScriptTint;
        uniform vec3 uScriptGrade;
        uniform float uScriptBlur;
        uniform float uDisplayGamma;
        uniform float uTurnVignette;
        uniform int uInteriorMode;
        uniform float uBloomRadius;
        uniform float uBloomScale;
        uniform float uBloomThreshold;
        uniform float uBloomAlpha;
        uniform sampler2D uExposureQ1350;
        uniform float uTargetLumQ1520;
        uniform sampler2D uPcBloomQ1670;
        uniform float uPcBloomReadyQ1670;
        out vec4 fragColor;

        vec3 Q1340LinearToSrgb(vec3 c) {
            c = max(c, vec3(0.0));
            bvec3 low = lessThanEqual(c, vec3(0.0031308));
            vec3 lo = c * 12.92;
            vec3 hi = 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055;
            return mix(hi, lo, vec3(low));
        }

        vec3 Q1340SrgbToLinear(vec3 c) {
            c = max(c, vec3(0.0));
            bvec3 low = lessThanEqual(c, vec3(0.04045));
            vec3 lo = c / 12.92;
            vec3 hi = pow((c + 0.055) / 1.055, vec3(2.4));
            return mix(hi, lo, vec3(low));
        }


        void main() {
            vec3 colour = texture(uScene, vUv).rgb;
            if(uScriptBlur>0.001){
                vec2 pixel=vec2(uScriptBlur)/vec2(textureSize(uScene,0));
                colour*=0.2;
                colour+=0.2*texture(uScene,vUv+vec2(pixel.x,0.0)).rgb;
                colour+=0.2*texture(uScene,vUv-vec2(pixel.x,0.0)).rgb;
                colour+=0.2*texture(uScene,vUv+vec2(0.0,pixel.y)).rgb;
                colour+=0.2*texture(uScene,vUv-vec2(0.0,pixel.y)).rgb;
            }


            // Q15.17 / PC calls 4618165 + 4618189: Src0 is already the
            // 256x256 bright-pass Gaussian result. Final call 4618221 samples it
            // linearly at the presentation UV.
            vec3 q1520HdrBright = uPcBloomReadyQ1670 > 0.5
                ? texture(uPcBloomQ1670, vUv).rgb
                : vec3(0.0);

            // Q13.4: Fallout's cinematic controls are final-frame controls. Do
            // not run them against raw linear HDR radiance: contrast around an
            // authored average luminance near 1.0 can otherwise send ordinary
            // dark surfaces negative and the old final max() turns them black.
            // Keep bloom/lighting linear, temporarily enter display transfer
            // space for the film controls, then return to linear for the sRGB
            // OpenXR target.

            // shaderpackage017 / ISHDRBLENDINSHADER(CIN): Src0.a in vanilla
            // carries the adapted HDR magnitude through the blur chain. Quest
            // samples the retained adapted RGB history and reconstructs that
            // same magnitude directly.
            vec3 adaptedRgbQ1520 = max(texture(uExposureQ1350, vec2(0.5)).rgb,
                                       vec3(0.0));
            float adaptedMagnitudeQ1520 = max(length(adaptedRgbQ1520), 0.01);
            float targetLumQ1520 = max(uTargetLumQ1520, 0.001);
            float denomQ1520 = max(adaptedMagnitudeQ1520, targetLumQ1520);
            float bloomWeightQ1520 = 0.5 / denomQ1520;
            float sceneWeightQ1520 = targetLumQ1520 / denomQ1520;
            colour = max(q1520HdrBright * bloomWeightQ1520, vec3(0.0)) +
                     colour * sceneWeightQ1520;

            // Q15.14 / PC call 4618221: literal captured final-film arithmetic.
            // The PC performs this directly on the FP16 HDR-combined values.
            vec3 q1640PcOutput = colour;
            float q1640Lum = dot(q1640PcOutput,
                                 vec3(0.298999995, 0.587000012, 0.114));

            // lrp r1.xyz, c19.x, r0, r0.w ; c19.x = 0.875 saturation
            q1640PcOutput = mix(vec3(q1640Lum), q1640PcOutput, uInteriorMode != 0 ? ((uFlags & 1) != 0 ? uSaturation : 1.0) : 0.875);

            // mad/mad tint pair with c20 =
            // (0.7399142, 0.5749559, 0.3128335, 0.6).
            vec3 q1640TintTarget = q1640Lum *
                (uInteriorMode != 0 ? uTintColor : vec3(0.7399142, 0.5749559, 0.3128335));
            q1640PcOutput = mix(q1640PcOutput, q1640TintTarget, uInteriorMode != 0 ? ((uFlags & 4) != 0 ? uTintValue : 0.0) : 0.6);

            // c19.w brightness=1.1, c19.y contrastAverage=0,
            // c19.z contrast=1.02. Fade c22=(0,0,0,0), so Fade is identity.
            q1640PcOutput = uInteriorMode != 0
                ? (q1640PcOutput*((uFlags & 8) != 0 ? uBrightness : 1.0)-vec3(uContrastAvg))*((uFlags & 2) != 0 ? uContrast : 1.0)+vec3(uContrastAvg)
                : (q1640PcOutput * 1.1 - vec3(0.0)) * 1.02 + vec3(0.0);

            // X8R8G8B8 clamps AND quantises the final shader result to an
            // 8-bit display code before the D3D9 gamma ramp is applied.
            float scriptLum=dot(q1640PcOutput,vec3(0.299,0.587,0.114));
            q1640PcOutput=mix(vec3(scriptLum),q1640PcOutput,uScriptGrade.x);
            q1640PcOutput=(q1640PcOutput*uScriptGrade.y-vec3(0.5))*uScriptGrade.z+vec3(0.5);
            q1640PcOutput=mix(q1640PcOutput,q1640PcOutput*uScriptTint.rgb,clamp(uScriptTint.a,0.0,1.0));
            q1640PcOutput=mix(q1640PcOutput,uScriptFade.rgb,clamp(uScriptFade.a,0.0,1.0));
            q1640PcOutput = clamp(q1640PcOutput, vec3(0.0), vec3(1.0));
            vec3 q204fPcBackbufferCode =
                floor(q1640PcOutput * 255.0 + 0.5) / 255.0;

            // Q20.4F / apitrace call 39178:
            // IDirect3DDevice9::SetGammaRamp(... D3DSGR_CALIBRATE ...)
            // captured with FalloutPrefs fGamma=0.7600. R/G/B are identical
            // and the 256-entry WORD16 ramp is the game's x^0.76 curve
            // (to capture precision; only one entry differs by one 16-bit LSB).
            // Apply this AFTER the X8R8G8B8 quantisation, matching the PC's
            // scanout order rather than treating gamma as another film grade.
            vec3 q204fPcPresentedCode =
                pow(q204fPcBackbufferCode, vec3(uDisplayGamma>0.0?uDisplayGamma:0.76));

            // PC: X8R8G8B8 + D3DRS_SRGBWRITEENABLE=0 stores the shader
            // numeric value directly. The hardware gamma ramp then maps that
            // stored code to q204fPcPresentedCode. Quest uses a GL_RGBA8
            // OpenXR swapchain whose values are linear, so decode the *post-
            // gamma-ramp PC display code* to linear before submission. The
            // compositor presentation transfer then lands on the same code.
            colour = Q1340SrgbToLinear(q204fPcPresentedCode);
            if(uTurnVignette>0.0)
                colour *= 1.0-uTurnVignette*smoothstep(.25,.50,length(vUv-vec2(.5)));
            fragColor = vec4(max(colour, vec3(0.0)), 1.0);
        }
    )";

    const GLuint vs = Q1280CompilePostShader(GL_VERTEX_SHADER, vertexSource);
    const GLuint fs = Q1280CompilePostShader(GL_FRAGMENT_SHADER, fragmentSource);
    if (!vs || !fs) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        return false;
    }

    q1280PostProgram = glCreateProgram();
    glAttachShader(q1280PostProgram, vs);
    glAttachShader(q1280PostProgram, fs);
    glLinkProgram(q1280PostProgram);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint linked = GL_FALSE;
    glGetProgramiv(q1280PostProgram, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        char log[1024]{};
        glGetProgramInfoLog(q1280PostProgram, sizeof(log), nullptr, log);
        Q6H_LOGE("Q12.8 POST program link failed: %s", log);
        glDeleteProgram(q1280PostProgram);
        q1280PostProgram = 0u;
        return false;
    }

    glGenVertexArrays(1, &q1280PostVao);
    q1280SceneLocation = glGetUniformLocation(q1280PostProgram, "uScene");
    q1280FlagsLocation = glGetUniformLocation(q1280PostProgram, "uFlags");
    q1280SaturationLocation = glGetUniformLocation(q1280PostProgram, "uSaturation");
    q1280ContrastAvgLocation = glGetUniformLocation(q1280PostProgram, "uContrastAvg");
    q1280ContrastLocation = glGetUniformLocation(q1280PostProgram, "uContrast");
    q1280BrightnessLocation = glGetUniformLocation(q1280PostProgram, "uBrightness");
    q1280TintColorLocation = glGetUniformLocation(q1280PostProgram, "uTintColor");
    q1280TintValueLocation = glGetUniformLocation(q1280PostProgram, "uTintValue");
    scriptFadeLocation=glGetUniformLocation(q1280PostProgram,"uScriptFade");
    scriptTintLocation=glGetUniformLocation(q1280PostProgram,"uScriptTint");
    scriptGradeLocation=glGetUniformLocation(q1280PostProgram,"uScriptGrade");
    gammaLocation=glGetUniformLocation(q1280PostProgram,"uDisplayGamma");
    turnVignetteLocation=glGetUniformLocation(q1280PostProgram,"uTurnVignette");
    scriptBlurLocation=glGetUniformLocation(q1280PostProgram,"uScriptBlur");
    q1280InteriorModeLocation = glGetUniformLocation(q1280PostProgram, "uInteriorMode");
    q1280BloomRadiusLocation = glGetUniformLocation(q1280PostProgram, "uBloomRadius");
    q1280BloomScaleLocation = glGetUniformLocation(q1280PostProgram, "uBloomScale");
    q1280BloomThresholdLocation = glGetUniformLocation(q1280PostProgram, "uBloomThreshold");
    q1280BloomAlphaLocation = glGetUniformLocation(q1280PostProgram, "uBloomAlpha");
    q1350ExposureLocation = glGetUniformLocation(q1280PostProgram, "uExposureQ1350");
    q1520TargetLumLocation = glGetUniformLocation(q1280PostProgram, "uTargetLumQ1520");
    q1670PcBloomLocation = glGetUniformLocation(q1280PostProgram, "uPcBloomQ1670");
    q1670PcBloomReadyLocation = glGetUniformLocation(q1280PostProgram, "uPcBloomReadyQ1670");
    return q1280SceneLocation >= 0 &&
           q1350ExposureLocation >= 0 &&
           q1520TargetLumLocation >= 0 &&
           q1670PcBloomLocation >= 0 && q1670PcBloomReadyLocation >= 0;
}

bool Q1280DriverSupportsHalfFloatTarget() {
    // Native initialization already validates and creates the FP16 world target.
    // Preserve terrain/material HDR semantics without querying GLES extensions.
    if(fqrender::nativeOnly)return true;
    const char* extensions = reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS));
    if (!extensions) return false;
    return std::strstr(extensions, "GL_EXT_color_buffer_half_float") != nullptr ||
           std::strstr(extensions, "GL_EXT_color_buffer_float") != nullptr;
}

bool Q2060AllocateMsaaTargetQ2060(GLsizei width, GLsizei height,
                                  GLenum colorFormat) {
    q2060MsaaActive = false;
    q2060MsaaSamples = 1;
    q2060MsaaAttempted = true;
    if (width <= 0 || height <= 0) {
        Q6H_LOGW("Q20.6 MSAA ALLOCATE ENTER: size=%dx%d valid=0", width, height);
        return false;
    }

    Q6H_LOGI("Q20.6 MSAA ALLOCATE ENTER: size=%dx%d color=%s xrRecommended=%u xrMax=%u",
             width, height,
             colorFormat == GL_RGBA16F ? "RGBA16F" : "RGBA8",
             q2060OpenXrRecommendedSamples, q2060OpenXrMaxSamples);

    glGetIntegerv(GL_MAX_SAMPLES, &q2060GlMaxSamples);
    q2060GlMaxSamples = std::max(q2060GlMaxSamples, 1);

    if (!q2060MsaaFbo) glGenFramebuffers(1, &q2060MsaaFbo);
    if (!q2060MsaaColor) glGenRenderbuffers(1, &q2060MsaaColor);
    if (!q2060MsaaDepth) glGenRenderbuffers(1, &q2060MsaaDepth);

    const GLsizei capped =
        std::min<GLsizei>(Q2060_QUEST_REQUESTED_MSAA,
                          static_cast<GLsizei>(q2060GlMaxSamples));
    const GLsizei candidates[] = {2};
    GLenum finalStatus = 0u;

    for (GLsizei samples : candidates) {
        if (samples > capped) continue;

        while (glGetError() != GL_NO_ERROR) {}

        glBindFramebuffer(GL_FRAMEBUFFER, q2060MsaaFbo);

        glBindRenderbuffer(GL_RENDERBUFFER, q2060MsaaColor);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples,
                                         colorFormat, width, height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                                  GL_RENDERBUFFER, q2060MsaaColor);

        glBindRenderbuffer(GL_RENDERBUFFER, q2060MsaaDepth);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples,
                                         GL_DEPTH_COMPONENT24, width, height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                                  GL_RENDERBUFFER, q2060MsaaDepth);

        finalStatus = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        const GLenum error = glGetError();
        if (finalStatus == GL_FRAMEBUFFER_COMPLETE && error == GL_NO_ERROR) {
            q2060MsaaSamples = samples;
            q2060MsaaWidth = width;
            q2060MsaaHeight = height;
            q2060MsaaActive = true;
            Q6H_LOGI("Q20.6 MSAA READY: questRequested=%dx glMax=%d chosen=%dx size=%dx%d color=%s depth=DEPTH_COMPONENT24 sceneTarget=multisample-renderbuffer resolve=COLOR+DEPTH postPipeline=unchanged swapchainSamples=1 transparencyMsaa=pending",
                     Q2060_QUEST_REQUESTED_MSAA, q2060GlMaxSamples,
                     q2060MsaaSamples, width, height,
                     colorFormat == GL_RGBA16F ? "RGBA16F" : "RGBA8");
            return true;
        }
    }

    q2060MsaaWidth = width;
    q2060MsaaHeight = height;
    Q6H_LOGW("Q20.6 MSAA FALLBACK: questRequested=%dx glMax=%d chosen=1x status=0x%X color=%s reason=no-complete-multisample-target",
             Q2060_QUEST_REQUESTED_MSAA, q2060GlMaxSamples, finalStatus,
             colorFormat == GL_RGBA16F ? "RGBA16F" : "RGBA8");
    return true;
}

void Q2060ResolveEyeMsaaQ2060(GLbitfield mask) {
    if (!q2060MsaaActive || q2060MsaaSamples <= 1 ||
        !q2060MsaaFbo || !q1280PostFbo) return;
    fqperf::GpuScope gpuResolve(fqperf::GpuResolve);
    if(q238RttActive)mask&=~GL_COLOR_BUFFER_BIT;
    if(fqperf::capture.recording){
        const uint64_t pixels=uint64_t(q1280PostWidth)*uint64_t(q1280PostHeight);
        if(mask & GL_COLOR_BUFFER_BIT)fqperf::capture.current.colorResolvePixels+=pixels;
        if(mask & GL_DEPTH_BUFFER_BIT)fqperf::capture.current.depthResolvePixels+=pixels;
    }

    glBindFramebuffer(GL_READ_FRAMEBUFFER, q238RttActive?q238Rtt.fbo:q2060MsaaFbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, q1280PostFbo);
    glBlitFramebuffer(0, 0, q1280PostWidth, q1280PostHeight,
                      0, 0, q1280PostWidth, q1280PostHeight,
                      mask,
                      GL_NEAREST);
}

bool Q1280AllocatePostTarget(GLsizei width, GLsizei height) {
    if (width <= 0 || height <= 0) return false;
    if (!q1280PostFbo) glGenFramebuffers(1, &q1280PostFbo);
    if (!q1280PostColor) glGenTextures(1, &q1280PostColor);
    if (!q1370PostDepth) glGenTextures(1, &q1370PostDepth);

    if (q1280PostWidth == width && q1280PostHeight == height &&
        q1280PostColor && q1370PostDepth) {
        // Q20.6A: an already-valid single-sample HDR target must not bypass
        // multisample initialisation. This path can be reached by subsequent
        // eye/setup passes before the new MSAA state has been established.
        if (!q2060MsaaAttempted ||
            q2060MsaaWidth != width || q2060MsaaHeight != height) {
            Q6H_LOGI("Q20.6A MSAA ENSURE FROM POST CACHE: post=%dx%d attempted=%d active=%d",
                     width, height, q2060MsaaAttempted ? 1 : 0,
                     q2060MsaaActive ? 1 : 0);
            Q2060AllocateMsaaTargetQ2060(width, height, q1280PostInternalFormat);
        }
        return true;
    }

    glBindTexture(GL_TEXTURE_2D, q1280PostColor);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    const bool preferHalf = Q1280DriverSupportsHalfFloatTarget();
    q1280PostInternalFormat = preferHalf ? GL_RGBA16F : GL_RGBA8;
    glTexImage2D(GL_TEXTURE_2D, 0, q1280PostInternalFormat,
                 width, height, 0, GL_RGBA,
                 preferHalf ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE, nullptr);

    glBindFramebuffer(GL_FRAMEBUFFER, q1280PostFbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, q1280PostColor, 0);
    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE && preferHalf) {
        q1280PostInternalFormat = GL_RGBA8;
        glBindTexture(GL_TEXTURE_2D, q1280PostColor);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8,
                     width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glBindFramebuffer(GL_FRAMEBUFFER, q1280PostFbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D, q1280PostColor, 0);
        status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    }

    glBindTexture(GL_TEXTURE_2D, q1370PostDepth);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24,
                 width, height, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
    glBindFramebuffer(GL_FRAMEBUFFER, q1280PostFbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                           GL_TEXTURE_2D, q1370PostDepth, 0);
    status = glCheckFramebufferStatus(GL_FRAMEBUFFER);

    if (status != GL_FRAMEBUFFER_COMPLETE) {
        Q6H_LOGE("Q12.8 POST target incomplete: status=0x%X size=%dx%d",
                 status, width, height);
        return false;
    }

    q1280PostWidth = width;
    q1280PostHeight = height;
    Q2060AllocateMsaaTargetQ2060(width, height, q1280PostInternalFormat);
    if (!q1280PostLoggedGpu) {
        q1280PostLoggedGpu = true;
        Q6H_LOGI("Q12.8 POST GPU READY: size=%dx%d format=%s pcBloom=Q15.17-640x256-256x256-15tapV-15tapH stereoSequential=1",
                 width, height,
                 q1280PostInternalFormat == GL_RGBA16F ? "RGBA16F" : "RGBA8");
    }
    return true;
}

bool Q1280BeginEyePostQ1280(GLuint swapchainFbo, GLsizei width, GLsizei height) {
    q1280PostActive = false;
    q238RttActive = false;
    q234PreWaterDepthResolved = false; // Per-eye only; never reuse another eye's depth.
    if (!Q1280EnsurePostProgram() || !Q1280AllocatePostTarget(width, height)) {
        glBindFramebuffer(GL_FRAMEBUFFER, swapchainFbo);
        return false;
    }
    glBindFramebuffer(GL_FRAMEBUFFER,
                      q2060MsaaActive ? q2060MsaaFbo : q1280PostFbo);
    q1280PostActive = true;
    return true;
}

void Q1280CompositeEyePostQ1280(GLuint swapchainFbo, GLsizei width, GLsizei height) {
    if (!q1280PostActive || !q1280PostProgram || !q1280PostColor) return;
    fqperf::GpuScope gpuPost(fqperf::GpuPost);

    GLint previousProgram = 0, previousVao = 0, previousActiveTexture = 0;
    GLint previousTexture0 = 0, previousTexture1 = 0, previousTexture2 = 0, previousTexture3 = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &previousProgram);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &previousVao);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &previousActiveTexture);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture0);
    glActiveTexture(GL_TEXTURE1);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture1);
    glActiveTexture(GL_TEXTURE2);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture2);
    glActiveTexture(GL_TEXTURE3);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture3);
    glActiveTexture(GL_TEXTURE0);
    const GLboolean depthWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    const GLboolean blendWasEnabled = glIsEnabled(GL_BLEND);
    GLboolean previousDepthMask = GL_TRUE;
    glGetBooleanv(GL_DEPTH_WRITEMASK, &previousDepthMask);

    const bool q1670BloomReadyQ1670 = Q1670RenderPcBloomQ1670();

    glBindFramebuffer(GL_FRAMEBUFFER, swapchainFbo);
    glViewport(0, 0, width, height);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDepthMask(GL_FALSE);
    glUseProgram(q1280PostProgram);
    glBindVertexArray(q1280PostVao);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, q1280PostColor);
    glUniform1i(q1280SceneLocation, 0);
    if (Q1350EnsureAdaptationQ1350()) {
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, q1350AdaptTexture[q1350AdaptIndex]);
        glUniform1i(q1350ExposureLocation, 1);
        glActiveTexture(GL_TEXTURE0);
    }
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, q1670BloomTexture[1]);
    glUniform1i(q1670PcBloomLocation, 3);
    glUniform1f(q1670PcBloomReadyLocation, q1670BloomReadyQ1670 ? 1.0f : 0.0f);
    glActiveTexture(GL_TEXTURE0);
    const Fo3ImageSpace& image = GetFo3ImageSpace();
    auto scriptImage=fo3worldscript::Presentation();
    if (!gFo3Environment.interior && image.valid && image.weatherReplacesSaturation)
        scriptImage.saturation *= image.cinematicSaturation;
    if(Fo3PlayerDead()){
        scriptImage={};
        scriptImage.saturation=0;
    }
    glUniform4fv(scriptFadeLocation,1,scriptImage.fade.data());
    glUniform4fv(scriptTintLocation,1,scriptImage.tint.data());
    glUniform3f(scriptGradeLocation,scriptImage.saturation,scriptImage.brightness,scriptImage.contrast);
    glUniform1f(scriptBlurLocation,scriptImage.blur);
    glUniform1f(gammaLocation,fqsettings::Gamma());
    glUniform1f(turnVignetteLocation,std::max(fqsettings::vignette,gConcussionShade));
    glUniform1i(q1280InteriorModeLocation, gFo3Environment.interior ? 1 : 0);
    glUniform1f(q1520TargetLumLocation, gFo3Environment.interior
        ? (image.valid ? image.hdrTargetLum : 1.0f) : 1.2f);
    const int flags = image.valid
        ? static_cast<int>(image.cinematicFlags)
        : 0;
    glUniform1i(q1280FlagsLocation, flags);
    glUniform1f(q1280SaturationLocation, image.valid ? image.cinematicSaturation : 1.0f);
    glUniform1f(q1280ContrastAvgLocation, image.valid ? image.cinematicContrastAvgLum : 0.5f);
    glUniform1f(q1280ContrastLocation, image.valid ? image.cinematicContrast : 1.0f);
    glUniform1f(q1280BrightnessLocation, image.valid ? image.cinematicBrightness : 1.0f);
    glUniform3fv(q1280TintColorLocation, 1,
                 image.valid ? image.cinematicTint : Fo3ImageSpace{}.cinematicTint);
    glUniform1f(q1280TintValueLocation, image.valid ? image.cinematicTintValue : 0.0f);

    const float authoredRadius = image.valid
        ? std::max(image.hdrBlurRadius, image.bloomBlurRadius) : 1.0f;
    const float bloomAlpha = image.valid
        ? std::clamp(gFo3Environment.interior ? image.bloomAlphaInterior : image.bloomAlphaExterior, 0.0f, 1.0f) : 0.0f;
    glUniform1f(q1280BloomRadiusLocation, authoredRadius);
    glUniform1f(q1280BloomScaleLocation,
                image.valid ? std::clamp(image.hdrBrightScale, 0.0f, 4.0f) : 0.0f);
    glUniform1f(q1280BloomThresholdLocation,
                image.valid ? std::clamp(image.hdrBrightClamp, 0.05f, 0.98f) : 0.98f);
    // Full Bethesda bloom is multi-pass; keep the first Quest pass conservative
    // while still scaling from the authored exterior alpha.
    glUniform1f(q1280BloomAlphaLocation, bloomAlpha * 0.35f);
#ifdef FQ_ENABLE_VULKAN
    fqvk::PostSettings nativePost;
    std::copy(scriptImage.fade.begin(),scriptImage.fade.end(),nativePost.scriptFade);
    std::copy(scriptImage.tint.begin(),scriptImage.tint.end(),nativePost.scriptTint);
    nativePost.scriptGrade[0]=scriptImage.saturation;nativePost.scriptGrade[1]=scriptImage.brightness;nativePost.scriptGrade[2]=scriptImage.contrast;
    nativePost.scriptBlur=scriptImage.blur;
    nativePost.displayGamma=fqsettings::Gamma();
    nativePost.turnVignette=std::max(fqsettings::vignette,gConcussionShade);
    nativePost.interior=gFo3Environment.interior?1:0;nativePost.flags=flags;
    nativePost.saturation=image.valid?image.cinematicSaturation:1.0f;
    nativePost.contrastAvg=image.valid?image.cinematicContrastAvgLum:.5f;
    nativePost.contrast=image.valid?image.cinematicContrast:1.0f;
    nativePost.brightness=image.valid?image.cinematicBrightness:1.0f;
    const Fo3ImageSpace defaults;
    std::copy_n(image.valid?image.cinematicTint:defaults.cinematicTint,3,nativePost.tint);
    nativePost.tintValue=image.valid?image.cinematicTintValue:0.0f;
    nativePost.targetLum=gFo3Environment.interior?(image.valid?image.hdrTargetLum:1.0f):1.2f;
    nativePost.upperLum=image.valid?std::clamp(image.hdrUpperLumClamp,.01f,4.0f):1.0f;
    nativePost.eyeSpeed=image.valid?std::clamp(image.hdrEyeAdaptSpeed,0.0f,1.0f):.5f;
    nativePost.brightThreshold=gFo3Environment.interior?(image.valid?image.hdrBrightClamp:.225f):.55f;
    nativePost.brightScale=gFo3Environment.interior?(image.valid?image.hdrBrightScale:0.0f):1.0f;
    fqvk::PostProcess(nativePost);
#endif

    glDrawArrays(GL_TRIANGLES, 0, 3);

    static bool q1640Logged = false;
    if (!q1640Logged) {
        q1640Logged = true;
        Q6H_LOGI("Q20.4F PC PRESENTATION: finalPassCall=4618221 gammaRampCall=39178 targetLum=1.200 saturation=0.875 tint=(0.739914 0.574956 0.312834) tintValue=0.600 contrastAvg=0.000 contrast=1.020 brightness=1.100 pcTarget=X8R8G8B8 backbufferQuantise=8bit gammaExponent=0.760000 gammaRGBIdentical=1 pcSrgbWrite=0 questSwapchain=GL_RGBA8 postGammaCodeToLinear=SRGB_DECODE");
    }

    static uint32_t lastLoggedImageSpace = 0xFFFFFFFFu;
    const uint32_t currentImageSpace = image.valid ? image.imageSpaceFormId : 0u;
    if (lastLoggedImageSpace != currentImageSpace) {
        lastLoggedImageSpace = currentImageSpace;
        Q6H_LOGI("Q13.4 HDR POST ACTIVE: IMGS=%08X flags=0x%02X saturation=%.3f contrastAvg=%.3f contrast=%.3f brightness=%.3f tintValue=%.3f bloomExterior=%.3f bloomApplied=%.3f targetLum=%.3f upperLum=%.3f eyeAdaptSpeed=%.3f cinematicDomain=vanilla-native isc=ISCinematic weights=0.299/0.587/0.114 order=sat-tint-brightness-contrast fade=neutral eyeAdapt=q152-sp17-rgb-vector",
                 currentImageSpace, image.valid ? image.cinematicFlags : 0u,
                 image.valid ? image.cinematicSaturation : 1.0f,
                 image.valid ? image.cinematicContrastAvgLum : 0.5f,
                 image.valid ? image.cinematicContrast : 1.0f,
                 image.valid ? image.cinematicBrightness : 1.0f,
                 image.valid ? image.cinematicTintValue : 0.0f,
                 image.valid ? image.bloomAlphaExterior : 0.0f,
                 bloomAlpha * 0.35f,
                 image.valid ? image.hdrTargetLum : 1.0f,
                 image.valid ? image.hdrUpperLumClamp : 1.0f,
                 image.valid ? image.hdrEyeAdaptSpeed : 0.5f);
    }

    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture3));
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture2));
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture1));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture0));
    glActiveTexture(static_cast<GLenum>(previousActiveTexture));
    glBindVertexArray(static_cast<GLuint>(previousVao));
    glUseProgram(static_cast<GLuint>(previousProgram));
    glDepthMask(previousDepthMask);
    if (depthWasEnabled) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
    if (blendWasEnabled) glEnable(GL_BLEND); else glDisable(GL_BLEND);
    q1280PostActive = false;
}

void Q1350CompositeEyePostQ1350(uint32_t eyeIndex, GLuint swapchainFbo,
                                GLsizei width, GLsizei height,
                                bool lateDepthWritesPossible) {
    // The pre-water snapshot already contains the exact opaque-world depth.
    // WATER001 writes only colour (depth mask FALSE), as do ordinary HUD
    // overlays. Lockpicking may clear depth; there we still resolve both.
    // Final colour is ALWAYS resolved after water, with 2x MSAA unchanged.
    const bool reusePreWaterDepth=q234PreWaterDepthResolved&&!lateDepthWritesPossible;
    const GLbitfield q234FinalResolveMask=GL_COLOR_BUFFER_BIT |
        (reusePreWaterDepth?0u:GL_DEPTH_BUFFER_BIT);
    Q2060ResolveEyeMsaaQ2060(q234FinalResolveMask);
    if(q2060MsaaActive&&q2060MsaaSamples>1&&q1280PostActive){
        if(reusePreWaterDepth)++q234ElidedDepthResolves;
        else ++q234RetainedDepthResolves;
        const uint64_t total=q234ElidedDepthResolves+q234RetainedDepthResolves;
        if((total%240u)==1u)Q6H_LOGI(
            "Q234 DEPTH REUSE: avoided=%llu full=%llu snapshot=%d lateDepthPossible=%d msaa=%dx postDepth=retained",
            (unsigned long long)q234ElidedDepthResolves,
            (unsigned long long)q234RetainedDepthResolves,
            q234PreWaterDepthResolved?1:0,lateDepthWritesPossible?1:0,q2060MsaaSamples);
    }
    q234PreWaterDepthResolved=false;
    fqperf::EndHdrPass();
    if(q238RttActive){
        // Only depth is transient. The colour texture IS the final HDR image.
        const GLenum depthOnly=GL_DEPTH_ATTACHMENT;
        glInvalidateFramebuffer(GL_READ_FRAMEBUFFER,1,&depthOnly);
        glBindFramebuffer(GL_FRAMEBUFFER,q1280PostFbo);
        if(fqperf::capture.recording)fqperf::capture.current.implicitColorResolvePixels+=uint64_t(q1280PostWidth)*uint64_t(q1280PostHeight);
    }else if(q2060MsaaActive && q2060MsaaFbo && q1280PostFbo) {
        // Resolve has consumed these samples. No later pass reads them before
        // the next eye clears them. Keep the resolved colour/depth textures.
        const GLenum transientAttachments[]={GL_COLOR_ATTACHMENT0,GL_DEPTH_ATTACHMENT};
        glInvalidateFramebuffer(GL_READ_FRAMEBUFFER,2,transientAttachments);
    }
    ++q2060MsaaHeartbeatFrame;
    if ((q2060MsaaHeartbeatFrame % 300u) == 1u) {
        Q6H_LOGI("Q20.6A MSAA HEARTBEAT: attempted=%d active=%d chosen=%dx glMax=%d xrRecommended=%u xrMax=%u size=%dx%d msaaFbo=%u postFbo=%u",
                 q2060MsaaAttempted ? 1 : 0,
                 q2060MsaaActive ? 1 : 0,
                 q2060MsaaSamples, q2060GlMaxSamples,
                 q2060OpenXrRecommendedSamples, q2060OpenXrMaxSamples,
                 q2060MsaaWidth, q2060MsaaHeight,
                 q2060MsaaFbo, q1280PostFbo);
    }
    if (eyeIndex == 0u) Q1350UpdateExposureQ1350();
    Q1280CompositeEyePostQ1280(swapchainFbo, width, height);
}

void Q1280ShutdownPostQ1280() {
    q238Rtt.Reset();q238RttActive=false;
    Q1670ShutdownPcBloomQ1670();

    if (gWaterReflectionDepthQ2090)
        glDeleteRenderbuffers(1, &gWaterReflectionDepthQ2090);
    if (gWaterReflectionColorQ2090)
        glDeleteTextures(1, &gWaterReflectionColorQ2090);
    if (gWaterReflectionFboQ2090)
        glDeleteFramebuffers(1, &gWaterReflectionFboQ2090);
    gWaterReflectionDepthQ2090 = 0u;
    gWaterReflectionColorQ2090 = 0u;
    gWaterReflectionFboQ2090 = 0u;
    gWaterReflectionTargetReadyQ2090 = false;
    gWaterReflectionTargetLoggedQ2090 = false;
    gWaterReflectionFramesQ2090 = 0u;
    gWaterSkyMvpReadyQ2090 = false;
    if (q2060MsaaColor) glDeleteRenderbuffers(1, &q2060MsaaColor);
    if (q2060MsaaDepth) glDeleteRenderbuffers(1, &q2060MsaaDepth);
    if (q2060MsaaFbo) glDeleteFramebuffers(1, &q2060MsaaFbo);
    q2060MsaaColor = q2060MsaaDepth = q2060MsaaFbo = 0u;
    q2060MsaaWidth = q2060MsaaHeight = 0;
    q2060MsaaSamples = 1;
    q2060MsaaActive = false;
    q2060MsaaAttempted = false;
    q2060MsaaHeartbeatFrame = 0u;
    q234PreWaterDepthResolved = false;
    q234ElidedDepthResolves = q234RetainedDepthResolves = 0u;
    if (q1370PostDepth) glDeleteTextures(1, &q1370PostDepth);
    q1370PostDepth = 0u;
    if (q1350AdaptTexture[0] || q1350AdaptTexture[1]) glDeleteTextures(2, q1350AdaptTexture);
    if (q1350AdaptFbo) glDeleteFramebuffers(1, &q1350AdaptFbo);
    if (q1350AdaptVao) glDeleteVertexArrays(1, &q1350AdaptVao);
    if (q1350AdaptProgram) glDeleteProgram(q1350AdaptProgram);
    q1350AdaptTexture[0] = q1350AdaptTexture[1] = 0u;
    q1350AdaptFbo = q1350AdaptVao = q1350AdaptProgram = 0u;
    q1350AdaptFrame = 0u;
    q1350AdaptIndex = 0;

    if (q1280PostColor) glDeleteTextures(1, &q1280PostColor);
    if (q1280PostFbo) glDeleteFramebuffers(1, &q1280PostFbo);
    if (q1280PostVao) glDeleteVertexArrays(1, &q1280PostVao);
    if (q1280PostProgram) glDeleteProgram(q1280PostProgram);
    q1280PostColor = 0u;
    q1280PostFbo = 0u;
    q1280PostVao = 0u;
    q1280PostProgram = 0u;
    q1280PostWidth = 0;
    q1280PostHeight = 0;
    q1280PostActive = false;
}

bool ShutdownFo3SceneGpu() {
    // Release staged/displaced ownership while this GL context and its shared
    // geometry/texture caches are still alive.
    if(!ShutdownFo3ResidentWorkflow())return false;
    DiscardFo3ResidentGpuStage();
    DiscardFo3ResidentVisualPlan();
    DiscardFo3ResidentLightPlan();
    DiscardFo3ResidentDoorInteractionPlan();
    FlushFo3PlayerState();
    ShutdownFo3Movie();
    ShutdownFo3AppearancePreview();
    gSceneLoad.collisionPreparation.Reset();
    if (gSceneLoad.preparation.Ready()) {
        for (auto& actor : gSceneLoad.preparation.Get().actors)
            Q74DeleteGpuObjects(actor.objects);
    }
    gSceneLoad.preparation.Reset();
    Q74DeleteGpuObjects(gSceneLoad.replacement);
    gSceneLoad.active = false;
    gSceneLoad.bootAttempted = false;
    CancelFo3Loading();
    gSceneLoad.texturePreparation.Reset();gSceneLoad.imageTransfer.Cancel();
    gSceneLoad.texture={};gSceneLoad.textureKey.clear();gSceneLoad.missingTextures.clear();
    gSceneLoad.vertexTransfer.clear();gSceneLoad.vertexPending=false;
    if(gLoadingUploadFence){glDeleteSync(gLoadingUploadFence);gLoadingUploadFence=nullptr;}
    gLoadingGpuTimer.Shutdown();
    fqopaque::timer.Shutdown();
    fqperf::Complete("shutdown");
    fqperf::gpu.Shutdown();
    Q1280ShutdownPostQ1280();
    ShutdownFo3WaterQ2070();
    WeaponShutdown();
    ShutdownFo3CollisionOverlay();
    gFo3VisualPublication.Changed();
    // These owners survive cell transitions, but their names cannot survive
    // destruction of the GLES context or native Vulkan resource registry.
    Q210DeletePlayerBody();gQ210PlayerBodyAttempted=false;
    Q1990ClearNativeLodGeometry();gQ1990NativeLodOriginValid=false;
    ShutdownFo3TerrainGpuSession();
    fo3pcsky::ShutdownGpu();ResetFo3Environment();
    for (GpuObject& object : gObjects) {
        Q1900DeleteGpuShape(object);
    }
    gObjects.clear();
    Q230ResetNpcArrivals();
    Q230DeleteNpcActors();
    Q1910DrainDeferredGpuDeletesQ19(true);
    Q2017ForceClearSharedGeometry();
    for (auto* cache : {&gMainBatches, &gMirrorBatches}) {
        if (cache->buffer) glDeleteBuffers(1, &cache->buffer);
        *cache = Q2017FrameBatches{};
    }
    gInstanceBufferQ2016 = 0u;
    gStereoMvpReady = false;
    gOpaqueFrameOrder.clear(); gOpaqueOrderFrame = ~uint64_t{0};
    for (auto* cache : {&gTextureCache, &gCubeTextureCacheQ2050}) {
        for (const auto& entry : *cache) {
            const GLuint id = entry.second.id;
            if (id) glDeleteTextures(1, &id);
        }
        cache->clear();
    }
    {
        std::lock_guard<std::mutex> lock(gQ1900TextureCpuMutexQ19);
        gQ1900KnownGpuTextureKeysQ19.clear();
    }
    if (gShadowProgramQ1050) glDeleteProgram(gShadowProgramQ1050);
    if (gShadowDepthQ1050) glDeleteTextures(1,&gShadowDepthQ1050);
    if (gShadowFboQ1050) glDeleteFramebuffers(1,&gShadowFboQ1050);
    gShadowProgramQ1050=0; gShadowDepthQ1050=0; gShadowFboQ1050=0;
    gShadowReadyQ1050=false; gShadowDirtyQ1050=true;
    SetFo3TerrainShadowQ1050(0,nullptr,false);
    if (gProgram) glDeleteProgram(gProgram);
    if (gDepthRenderbuffer) glDeleteRenderbuffers(1, &gDepthRenderbuffer);
    gProgram = 0;
    gDepthRenderbuffer = 0;
    gSceneReady = false;
    gLoggedFirstDraw = false;
    gQ1380ExternalFlagShapes = 0u;
    gQ1380ExternalResolvedShapes = 0u;
    gQ1380ExternalFixedShapes = 0u;
    gQ1380ExternalRegionShapes = 0u;
    ResetFo3ExternalEmittance();
    Q6H_LOGI("FQ GPU SESSION scene released: player=0 lod=0 sky=0 worldTextures=0 cubeTextures=0");
    return true;
}

void Q6HDeleteFramebuffers(GLsizei n, const GLuint* framebuffers) {
    glDeleteFramebuffers(n, framebuffers);
}

void Q6HViewport(GLint x, GLint y, GLsizei width, GLsizei height) {
    glViewport(x, y, width, height);
    if (width <= 0 || height <= 0) return;
    GLint q1370CurrentFbo = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &q1370CurrentFbo);
    if (q1280PostFbo != 0u && q1370PostDepth != 0u &&
        q1370CurrentFbo == static_cast<GLint>(q1280PostFbo)) {
        // Q13.7 depth texture was already attached during target allocation.
        return;
    }
    if (q238RttActive&&q1370CurrentFbo==static_cast<GLint>(q238Rtt.fbo)) return;
    if (q2060MsaaActive && q2060MsaaFbo != 0u &&
        q1370CurrentFbo == static_cast<GLint>(q2060MsaaFbo)) {
        // Q20.6 multisampled colour/depth renderbuffers are already attached.
        // Do not replace the depth attachment with the legacy single-sample RB.
        return;
    }
    if (!gDepthRenderbuffer) glGenRenderbuffers(1, &gDepthRenderbuffer);
    GLint previous = 0;
    glGetIntegerv(GL_RENDERBUFFER_BINDING, &previous);
    glBindRenderbuffer(GL_RENDERBUFFER, gDepthRenderbuffer);
    if (gDepthWidth != width || gDepthHeight != height) {
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
        gDepthWidth = width;
        gDepthHeight = height;
    }
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                              GL_RENDERBUFFER, gDepthRenderbuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, static_cast<GLuint>(previous));
}

void Q6HDisable(GLenum cap) {
    if (cap == GL_DEPTH_TEST) {
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);
        return;
    }
    glDisable(cap);
}

void Q6HClear(GLbitfield mask) {
    glClear(mask | GL_DEPTH_BUFFER_BIT);
}



#define FO3_NPC_CHAT_RUNTIME 1
// The regular scene loader can rebuild an exterior and retain the equipped
// weapon. It takes ownership of pending streaming and actor arrivals at load.
static bool CanRefreshFo3ScriptScene(){
    auto activity=CaptureFo3SceneRefreshActivity();
    activity.dialogue=false;
    return activity.Idle()&&!Fo3ResidentFrameBlocked()&&
        !gFo3ResidentVisualPlan&&!gFo3ResidentInteractionAdmission&&!gFo3ResidentReferencePublicationPlan&&
        Fo3AcceptsScenePublication(gFo3ScenePublication.Stamp());
}
bool CanDeferFo3DialogueResult(){
    auto activity=CaptureFo3ResidentInteractionActivity();activity.dialogue=false;
    return activity.Idle()&& gPlayerSession&&gSceneReady&&!gSceneLoad.active&&!gPlayerSession->saveBlocked&&
        !gFo3ResidentWorkflow.Active()&&!Fo3ResidentAssetLaneBlocked()&&!gQ230NpcArrival.active&&
        !gFo3ResidentVisualPlan&&!gFo3ResidentInteractionAdmission&&!gFo3ResidentReferencePublicationPlan&&
        !Fo3ResidentLegacyStreamActive()&&gFo3VisualPublication.Revision()&&
        Fo3AcceptsScenePublication(gFo3ScenePublication.Stamp());
}
uint64_t DeferFo3DialogueResult(std::unique_ptr<fo3player::ScriptTransactionPlan> plan,std::string& error){
    if(!CanDeferFo3DialogueResult()){error="dialogue world publication busy";return 0;}
    gFo3DialogueResultAdmission=true;
    const auto ticket=BeginFo3ResidentPreparedWorkflow({},std::move(plan));
    gFo3DialogueResultAdmission=false;
    if(!ticket){error="dialogue world preparation unavailable";return 0;}
    gFo3DialogueResultTicket=gFo3ResidentGameplayTicket=ticket;return ticket;
}
int Fo3DialogueResultStatus(uint64_t ticket){
    if(ticket&&ticket==gFo3DialogueCompletedTicket)return gFo3DialogueCompletedStatus;
    return ticket&&ticket==gFo3DialogueResultTicket?0:-1;
}
#include "dialogue/fo3-dialogue-scene-refresh.inc"
#include "dialogue/fo3-dialogue-runtime.inc"
bool Fo3DialogueResultOwnsAdmission(){
    return (gDialogue.phase==fo3dialogue::Phase::Results&&
      (gFo3DialogueResultAdmission||(gFo3DialogueResultTicket&&gDialogue.resultTicket==gFo3DialogueResultTicket)))||
      fo3worldscript::OwnsSpeechResultAdmission(gFo3DialogueResultAdmission,gFo3DialogueResultTicket);
}
#undef FO3_NPC_CHAT_RUNTIME
#include "npc/fo3-npc-chat-runtime.inc"
#include "world/fo3-resident-interaction-runtime.inc"
} // namespace

void SetFo3ShoulderInteractionFocused(bool focused) {
    gShoulderFocused=focused;
    if(!focused){gShoulderGesture={};for(auto& grab:gQ220Grab)grab.mouth={};}
}

fo3player::Session* GetFo3PlayerSession() { return gPlayerSession.get(); }

#include "ui/lockpick/fo3-lockpick-runtime.inc"
#include "ui/terminal/fo3-terminal-runtime.inc"
#include "world/interaction/fo3-interaction-runtime.inc"
#include "player/fo3-player-seat-runtime.inc"
#include "world/interaction/fo3-script-default-activation.inc"
static void UpdateFo3AnimatedLight(uint32_t reference,const std::array<float,3>& position){
    const auto light=std::find_if(gFo3InteriorLighting.lights.begin(),gFo3InteriorLighting.lights.end(),
        [reference](const auto& value){return value.ref==reference;});
    if(light==gFo3InteriorLighting.lights.end()||light->position==position)return;
    light->position=position;gFo3LightPublication.Changed();
}
#include "scripting/fo3-world-script-runtime.inc"
#include "world/interaction/fo3-levelup-runtime.inc"
bool StartFo3DebugQuestEntry(fo3player::Player& player,uint32_t quest,std::string& error){
    auto plan=fo3script::PrepareQuestEntry(player,quest,error,fo3player::ScriptProgramCapture::EnteredPrograms);
    if(!plan)return false;
    if(!plan->HasReferenceChanges())return player.CommitScriptTransaction(*plan);
    if(PublishFo3DialogueReferences(player,*plan,error))return true;
    const auto ticket=BeginFo3ResidentPreparedWorkflow({},std::move(plan));
    if(!ticket){if(error.empty())error="Quest entry could not reserve world publication";return false;}
    gFo3ResidentGameplayTicket=ticket;return true;
}
#include "ui/pause/fo3-pause-runtime.inc"
#include "ui/title/fo3-title-renderer.h"
#include "audio/fo3-audio-assets.h"
#include "ui/title/fo3-title-runtime.inc"
#include "ui/video/fo3-movie-runtime.inc"
namespace {
#include "weapons/fo3-vats-runtime.inc"
}

void SetFo3PlayerBodyTrackingQ210(
        float headX, float headY, float headZ, float headYaw,
        float bodyYaw,
        float localHeadY,
        bool leftValid, float leftX, float leftY, float leftZ,
        float leftQx, float leftQy, float leftQz, float leftQw,
        bool rightValid, float rightX, float rightY, float rightZ,
        float rightQx, float rightQy, float rightQz, float rightQw,
        float leftTrigger, float leftGrip,
        bool leftTriggerTouched, bool leftThumbTouched,
        float rightTrigger, float rightGrip,
        bool rightTriggerTouched, bool rightThumbTouched) {
    gQ210Head[0] = headX;
    gQ210Head[1] = headY;
    gQ210Head[2] = headZ;
    gQ210Head[3] = headYaw;
    gQ210LeftHandValid = leftValid;
    gQ210RightHandValid = rightValid;
    gQ210LeftHand[0] = leftX;
    gQ210LeftHand[1] = leftY;
    gQ210LeftHand[2] = leftZ;
    gQ218LeftHandQuat[0] = leftQx;
    gQ218LeftHandQuat[1] = leftQy;
    gQ218LeftHandQuat[2] = leftQz;
    gQ218LeftHandQuat[3] = leftQw;
    gQ210RightHand[0] = rightX;
    gQ210RightHand[1] = rightY;
    gQ210RightHand[2] = rightZ;
    gQ218RightHandQuat[0] = rightQx;
    gQ218RightHandQuat[1] = rightQy;
    gQ218RightHandQuat[2] = rightQz;
    gQ218RightHandQuat[3] = rightQw;

    gQ217FingerTrigger[0] =
        std::clamp(leftTrigger, 0.0f, 1.0f);
    gQ217FingerTrigger[1] =
        std::clamp(rightTrigger, 0.0f, 1.0f);
    gQ217FingerGrip[0] =
        std::clamp(leftGrip, 0.0f, 1.0f);
    gQ217FingerGrip[1] =
        std::clamp(rightGrip, 0.0f, 1.0f);
    gQ217TriggerTouched[0] = leftTriggerTouched;
    gQ217TriggerTouched[1] = rightTriggerTouched;
    gQ217ThumbTouched[0] = leftThumbTouched;
    gQ217ThumbTouched[1] = rightThumbTouched;

    ++gQ211TrackingSerial;

    static auto lastTracking=fqopaque::Clock::now();const auto now=fqopaque::Clock::now();
    gVrPoseDt=std::clamp(std::chrono::duration<float>(now-lastTracking).count(),0.001f,0.05f);lastTracking=now;
    const fo3vr::V hands[2]={{leftX,leftY,leftZ},{rightX,rightY,rightZ}};
    const bool valid[2]={leftValid,rightValid};
    gQ213TorsoYaw=fo3vr::SolveTorso(gVrTorso,{headX,headY,headZ},headYaw,bodyYaw,hands,valid,gVrPoseDt);
    gQ213TorsoYawReady=true;

    Vec3 anchor{};const bool anchorReady=Q211FindAvatarHeadAnchor(anchor);
    // Align the FINAL neck-posed eye midpoint in XYZ before solving arms.
    gVrNeckPose=fo3vr::NeckPose(VrPoint(gVrNeckAnchor),fo3vr::Wrap(headYaw-gQ213TorsoYaw));
    const float playerScale=Fo3PlayerTrackingScale();
    const auto eyes=gVrNeckPose.Point(VrPoint(anchor));
    const auto yaw=fo3vr::Axis({0,1,0},gQ213TorsoYaw);
    const auto lean=fo3vr::Rotate(fo3vr::Transpose(yaw),gVrLean)*(1.f/playerScale);
    const int pelvis=fo3anim::FindBone(gVrSkeleton,"Bip01 Pelvis");
    const float spine=pelvis>=0?eyes.y-VrSkeletonPoint(pelvis).y:0;
    const auto hinge=anchorReady&&spine>.1f?
        fo3vr::Axis(fo3vr::Cross({0,1,0},lean),std::min(.65f,std::atan2(fo3vr::Length(lean),spine))):
        fo3vr::Identity();
    const auto rotation=fo3vr::Multiply(yaw,hinge);
    const auto translation=fo3vr::V{headX,headY,headZ}-fo3vr::Rotate(rotation,eyes*playerScale);
    gVrFootRotation=fo3vr::Transpose(hinge);
    gVrFootOffset=eyes+fo3vr::Rotate(gVrFootRotation,fo3vr::V{0,gPlayerSneakDrop,0}-lean-eyes);
    const float rootX=translation.x,rootZ=translation.z;
    const float q217RootY=anchorReady?translation.y:headY-localHeadY+FLOOR_Y*(1-playerScale);
    std::fill(gQ210PlayerRoot,gQ210PlayerRoot+16,0.f);
    for(int row=0;row<3;++row)for(int col=0;col<3;++col)
        gQ210PlayerRoot[col*4+row]=rotation[row*3+col]*playerScale;
    gQ210PlayerRoot[12] = rootX;
    gQ210PlayerRoot[13] = q217RootY;
    gQ210PlayerRoot[14] = rootZ;
    gQ210PlayerRoot[15] = 1.0f;


}

bool QueryFo3DoorAimQ1700(float originX, float originY, float originZ,
                          float dirX, float dirY, float dirZ,
                          Fo3DoorAimQ1700* outAim) {
    return QueryDoorInternalQ1700(originX, originY, originZ,
                                  dirX, dirY, dirZ, outAim);
}

bool ActivateFo3DoorQ1700(float originX, float originY, float originZ,
                          float dirX, float dirY, float dirZ) {
    return ActivateDoorInternalQ1700(originX, originY, originZ,
                                     dirX, dirY, dirZ);
}

bool GetFo3PcLightDirection(float out[3]) {
    return fo3tod::GetPcLightDirection(fo3tod::gTestHour, out);
}

// Loading owns its GL state and depth target. Compile it before legacy world
// GL interception macros (notably forced depth-test and framebuffer teardown).
#include "ui/loading/fo3-loading-vr.h"
#include "ui/title/fo3-title-projector.h"
#include "ui/title/fo3-gles-save-preview.h"

#define glGenFramebuffers Q6HGenFramebuffers
#define glDeleteFramebuffers Q6HDeleteFramebuffers
#define glViewport Q6HViewport
#undef glDisable
#define glDisable Q6HDisable
#define glClear Q6HClear
#include "fo3-runtime-loop.inc"
#undef glClear
#undef glDisable
#undef glViewport
#undef glDeleteFramebuffers
#undef glGenFramebuffers

// Q16.15 XTEL CACHE: verified by PrimeFo3AuthoredDoorAnchorsQ1870 live hook.
