#pragma once
// Render-thread owned, bounded session capture. No allocation, locks or file I/O
// during normal timing. Sampled scenery diagnostics allocate on first sight of a model. Parent scopes include children; never sum them blindly.
#include "spacewarp/fo3-history-rejection.h"
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include "fallback-profile.h"

namespace fqperf {
using Clock=std::chrono::steady_clock;
inline double Us(Clock::time_point t) {return std::chrono::duration<double,std::micro>(Clock::now()-t).count();}
inline double ThreadUs() {
#if defined(CLOCK_THREAD_CPUTIME_ID)
    timespec t{};
    if(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t)==0)return t.tv_sec*1e6+t.tv_nsec/1000.0;
#endif
    return -1;
}
enum Metric : unsigned {
    Wait,Begin,Input,Gameplay,Streaming,ActorPrep,Simulation,Packages,Persistence,
    Unloaded,Arrivals,Animation,Facial,Palette,Upload,Target,Sight,Path,Movement,
    WeaponChoice,Eye0,Eye1,End,Work,Cadence,ScenePrep,Clip,Pose,
    Native0,Native1,Detail0,Detail1,NpcDraw0,NpcDraw1,PlayerDraw0,PlayerDraw1,Swapchain,Scripts,Motion,Interaction,NpcGround,NpcPortal,NpcObstruction,NpcCrowd,NpcArrivalPart,
    VrInteractionUpdate,PlayerRigUpdate,VatsUpdate,MenuUpdate,PipboyUpdate,DialogueUpdate,
    WeaponUpdate,RigidWorldUpdate,RigidSync,RigidStep,RagdollUpdate,LooseGrab,UnarmedUpdate,ScriptSounds,
    ObjectUpload,DoorResolve,RigidTick,RigidSolve,RigidBodySweep,UploadFenceWait,PlayerGround,PlayerSweep,PlayerStepRecovery,CollisionIndexBuild,CollisionSync,PlayerGravity,PlayerClearance,PlayerHeldMotion,PlayerFootstep,StaticSceneSync,TerrainSync,BulletConstraints,BulletPredictive,Count
};
inline constexpr const char* names[]={"xrWaitUs","xrBeginUs","inputTrackingUs","gameplayUs",
    "streamingUs","actorPrepUs","npcSimulationUs","npcPackagesUs","npcPersistenceUs",
    "npcUnloadedUs","npcArrivalsUs","npcAnimationUs","npcFacialUs","npcPaletteUs",
    "npcUploadUs","npcTargetUs","npcSightUs","npcPathUs","npcMovementUs",
    "npcWeaponChoiceUs","eye0CpuUs","eye1CpuUs","xrEndUs","workUs","cadenceUs",
    "scenePrepUs","npcClipUs","npcPoseUs","native0CpuUs","native1CpuUs",
    "detail0CpuUs","detail1CpuUs","npcDraw0CpuUs","npcDraw1CpuUs","playerDraw0CpuUs","playerDraw1CpuUs","swapchainAcquireWaitUs","scriptsUs","playerMotionUs","interactionUs",
    "npcGroundUs","npcPortalUs","npcObstructionUs","npcCrowdUs","npcArrivalPartUs",
    "vrInteractionUpdateUs","playerRigUpdateUs","vatsUpdateUs","menuUpdateUs","pipboyUpdateUs","dialogueUpdateUs",
    "weaponUpdateUs","rigidWorldUpdateUs","rigidSyncUs","rigidStepUs","ragdollUpdateUs","looseGrabUs",
    "unarmedUpdateUs","scriptSoundsUs","objectUploadUs","doorResolveUs","rigidTickUs","rigidSolveUs","rigidBodySweepUs","vkUploadFenceWaitUs","playerGroundUs","playerSweepUs","playerStepRecoveryUs","collisionIndexBuildUs","collisionSyncUs","playerGravityUs","playerClearanceUs","playerHeldMotionUs","playerFootstepUs","staticSceneSyncUs","terrainSyncUs","bulletConstraintsUs","bulletPredictiveUs"};
static_assert(sizeof(names)/sizeof(*names)==Count);
enum GpuPass : unsigned { GpuNative, GpuDetailed, GpuNpc, GpuPlayer,
    GpuAlpha, GpuEnvironment, GpuTerrain, GpuReflection, GpuWater,
    GpuResolve, GpuExposure, GpuPost, GpuBloom, GpuDepthCopy, GpuSky, GpuMirrorTerrain, GpuHdrFirst, GpuHdrContinuation, GpuPassCount,
    GpuEyeTotal=GpuPassCount };
inline constexpr const char* gpuPassNames[]={"native","detailed","npc","player",
    "alpha","environment","terrain","reflection","water","resolve","exposure",
    "post","bloom","depthCopy","sky","mirrorTerrain","hdrFirstPass","hdrContinuation"};
static_assert(sizeof(gpuPassNames)/sizeof(*gpuPassNames)==GpuPassCount);
inline constexpr const char* vkPassNames[]={"scene","sceneResume","ui","adapt","bloom","film","output","snapshot","depthCopy","overlay","motion","composition","motionGeometry","bodyPose"};
inline constexpr unsigned VkPassCount=sizeof(vkPassNames)/sizeof(*vkPassNames);
struct BulletTick {
    uint32_t awakeBodies=0,awakeDebris=0,awakeLimbs=0,contactManifolds=0,contactPoints=0,ragdollJoints=0;
    uint32_t supportedDebris=0,quietDebris=0,activeRigs=0,supportedRigs=0,quietRigs=0;
    double stepUs=0;
};
struct Frame {
    uint64_t serial=0;
    std::array<double,Count> us{};
    std::array<uint32_t,Count> calls{};
    std::array<double,Count> maxUs{};
    double threadCpuUs=-1,elapsedUs=0,slowObjectUs=0;
    uint32_t slowObjectRef=0,slowObjectMetric=0;
    // Per-frame peak subdivision requests; bone indices refer to the actor's ragdoll definition.
    uint32_t ragdollRequested=0,ragdollRequestActor=0,ragdollRequestBone=0;
    uint32_t ragdollApplied=0,ragdollApplyActor=0,ragdollApplyBone=0;
    uint32_t paletteStagedCopies=0,paletteStagingPages=0,npcGroundFullScans=0;
    uint64_t npcGroundScannedTriangles=0;
    fqspacewarp::HistoryRejection motionRejection{};
    bool distantShadingEnabled=false;
    uint64_t farDraws=0,farCorners=0,transitionDraws=0;
    uint64_t vkActualCorners=0;std::array<uint64_t,3> geometrySaved{};
    uint32_t staticReused=0,staticBuilt=0,staticRemoved=0,bulletTickCount=0;
    std::array<BulletTick,4> bulletTicks{};
    uint32_t physicsDiscardedTicks=0,propSweepsSkipped=0;
    std::array<uint64_t,4> submittedCorners{};
    uint32_t reflectiveBatchSavings=0;
    int sharedHdrActive=-1;
    unsigned hdrWorldCopies=0,bodyPoseVertices=0,bodyPoseHits=0;
    uint64_t bodyPoseCorners=0;
    int depthProbeSample=0;
    unsigned depthProbeDraws=0,depthProbeProjected=0,depthProbeHidden=0;
    uint64_t depthProbeCorners=0,depthProbeHiddenCorners=0;
    int sceneVelocityActive=-1;
    uint32_t motionDrawsAvoided=0;
    int distantActorEnabled=-1;
    int npcPoseBoundsEnabled=-1;
    unsigned gameModeQuests=0,gameModeReferences=0,gameModeReadOnly=0,gameModeTransactions=0;
    uint64_t gameModePumpUs=0;
    unsigned npcPackageEvaluations=0,worldSetLookups=0,worldSetHits=0;
    unsigned inlineFaceDraws=0,inlineCutoutDraws=0,motionPaletteReuses=0,posedSetHits=0;
    unsigned stereoTested=0,stereoHidden=0,wallHidden=0;
    unsigned npcRoamSearches=0,ragdollBoundedSleeps=0,ragdollSleepRef=0;
    uint64_t npcRoamVisited=0,npcRoamSkipped=0,npcRoamUs=0;
    uint64_t poseVerticesSkipped=0,stereoHiddenCorners=0,stereoCullUs=0;
    unsigned npcBoundsCandidates=0,npcBoundsRefined=0,npcBoundsCulled=0,npcDeferredParts=0;
    std::array<uint64_t,4> actorPartCorners{},actorPartSaved{};
    std::array<uint64_t,3> actorDistanceCorners{};
    uint64_t actorMotionSaved=0;
    int decalBatchEnabled=-1;
    uint32_t decalBatchDraws=0,decalDrawsSaved=0;
    uint32_t fallbackIneligibleDraws=0,fallbackUnmatchedDraws=0,fallbackMergedExtraShapes=0;
    uint64_t opaqueNifCorners=0,compactNifCorners=0;
    uint32_t opaqueSetupDraws=0,opaqueTextureReuses=0,opaquePipelineReuses=0,opaqueUniformReuses=0;
    int sceneryProbePhase=-1; // 0 = unchanged, 1 = omit tire piles, 2 = omit straight sandbags
    std::array<uint64_t,2> sceneryProbeInput{};
    uint64_t exactActorCorners=0,exactMotionCorners=0;
    uint64_t motionReplayCorners=0,motionDetailSaved=0,largestWorldInput=0;
    uint32_t largestWorldRef=0,largestWorldMesh=0;
    std::array<char,160> largestWorldModel{};
    uint32_t motionReplayPasses=0,motionReplayDraws=0;
    bool spacewarp=false,focused=false;
    double vkWorldUs=0,vkUiUs=0;
    std::array<double,VkPassCount> vkPassUs{};
    uint32_t vkExpected=0,vkReceived=0,vkTimed=0,vkCpuTimed=0,vkTimingDropped=0;
    double vkRecordUs=0,vkUploadUs=0,vkDrawUs=0,vkQueueUs=0,vkReuseWaitUs=0,vkFinishWaitUs=0,vkXrWaitUs=0;
    double gpuEyesUs=-1,periodUs=0;
    double gpuEyeUs[2]{-1,-1};
    std::array<std::array<double,GpuPassCount>,2> gpuPassUs{};
    std::array<std::array<unsigned,GpuPassCount>,2> gpuExpected{},gpuReceived{};
    Frame(){for(auto& eye:gpuPassUs)eye.fill(-1);}

    uint32_t cell=0,world=0,residents=0,visible=0,animated=0,combat=0,parts=0,rigParts=0,paths=0,expanded=0,sceneSamples=1;
    uint64_t paletteBytes=0,vertices=0,draws=0,states=0,uniforms=0,textures=0,npcDraws=0,paletteSkipped=0,submittedVertices=0;
    uint64_t colorResolvePixels=0,depthResolvePixels=0;
    uint32_t reflectionPasses=0,waterSnapshots=0;
    uint32_t hdrRttEyes=0;
    uint64_t implicitColorResolvePixels=0;
    bool loading=false,blocked=false,rendered=false,submitted=false,streaming=false;
};
inline constexpr size_t Capacity=4096;
struct Session {
    std::array<Frame,Capacity> frames{};
    Frame current;
    char configuration[768]{};
    char graphics[384]{};
    size_t size=0;
    uint64_t id=0,serial=0;
    bool active=false,recording=false,sceneryProbe=false;
    Clock::time_point started{};
    std::map<size_t,FallbackProfile> fallbackProfiles;
    FallbackProfile* SampleFallback() {
        // Offset from the GPU timestamp frames (serial % 8 == 0).
        return recording && serial % 32 == 3 ? &fallbackProfiles[size] : nullptr;
    }
    void Start(uint64_t token,bool probe=false) {fallbackProfiles.clear();sceneryProbe=probe;configuration[0]=graphics[0]=0;size=0;id=token;active=true;recording=false;started=Clock::now();}
    void BeginFrame() {++serial;recording=active&&size<Capacity;if(recording){
        current={};current.serial=serial;
        constexpr int phases[]{0,1,0,2,0,2,0,1};
        if(sceneryProbe)current.sceneryProbePhase=phases[(size/32)%8];
    }}
    void FinishFrame() {if(recording){current.elapsedUs=Us(started);frames[size++]=current;}recording=false;}
    Frame* Find(uint64_t token,uint64_t frame) {
        if(!active||token!=id)return nullptr;
        if(recording&&current.serial==frame)return &current;
        for(size_t i=size;i>0;--i){if(frames[i-1].serial==frame)return &frames[i-1];if(frames[i-1].serial<frame)break;}
        return nullptr;
    }
    void Gpu(uint64_t frame,unsigned eye,double us) {
        if(!active || eye>1)return;
        for(size_t i=size;i>0;--i) {
            if(frames[i-1].serial==frame){
                auto& f=frames[i-1];f.gpuEyeUs[eye]=us;
                if(f.gpuEyeUs[0]>=0&&f.gpuEyeUs[1]>=0)f.gpuEyesUs=f.gpuEyeUs[0]+f.gpuEyeUs[1];
                return;
            }
            if(frames[i-1].serial<frame)break;
        }
    }
    void GpuStage(uint64_t frame,unsigned eye,unsigned pass,double us) {
        if(pass==GpuEyeTotal){Gpu(frame,eye,us);return;}
        if(!active||eye>1||pass>=GpuPassCount)return;
        for(size_t i=size;i>0;--i){
            if(frames[i-1].serial==frame){
                ++frames[i-1].gpuReceived[eye][pass];
                auto& value=frames[i-1].gpuPassUs[eye][pass];
                value=value<0?us:value+us;return;
            }
            if(frames[i-1].serial<frame)break;
        }
    }
    bool Write(const char* path) const {
        FILE* f=std::fopen(path,"w");if(!f)return false;
        std::fprintf(f,"# format=351 gpuBackend=renderer-specific gpuSampleStride=8 gpuScopes=whole-passes shaderAttribution=unreliable-on-tilers session=%llu gpuEyesUs=GLES-only vkGpu=completed-submissions missing=-1 parent-scopes-include-children threadCpu=render-thread-only compositor-drops=unavailable %s %s\n",(unsigned long long)id,configuration,graphics);
        std::fprintf(f,"serial,loading,blocked,rendered,submitted,streaming,cell,world,periodUs,residents,visible,animated,combat,parts,rigParts,paths,expanded,paletteBytes,vertices,draws,states,uniforms,textures,npcDraws,paletteSkipped,gpuEyesUs,gpuEye0Us,gpuEye1Us");
        for(auto name:names)std::fprintf(f,",%s",name);
        std::fprintf(f,",sceneSamples,submittedVertices");
        for(unsigned eye=0;eye<2;++eye)for(auto name:gpuPassNames)std::fprintf(f,",gpu%u_%sUs",eye,name);
        std::fprintf(f,",reflectionPasses,waterSnapshots,colorResolvePixels,depthResolvePixels,hdrRttEyes,implicitColorResolvePixels");
        std::fprintf(f,",elapsedUs,threadCpuUs,spacewarp,focused,slowObjectUs,slowObjectRef,slowObjectMetric,vkSubmissions,vkCompleted,vkTimed,vkTimingDropped,vkWorldGpuUs,vkUiGpuUs");
        for(auto name:vkPassNames)std::fprintf(f,",vk_%sUs",name);
        std::fprintf(f,",vkRecordUs,vkUploadUs,vkDrawUs,vkQueueUs,vkReuseWaitUs,vkFinishWaitUs,vkXrWaitUs");
        for(auto name:names)std::fprintf(f,",%sCalls,%sMaxUs",name,name);
        std::fprintf(f,",ragdollRequested,ragdollRequestActor,ragdollRequestBone,ragdollApplied,ragdollApplyActor,ragdollApplyBone,paletteStagedCopies,paletteStagingPages,npcGroundFullScans,npcGroundScannedTriangles,motionReplayPasses,motionReplayDraws,motionRejectReason,motionRejectObject,motionRejectRef,motionRejectMesh,motionRejectObjects,motionRejectUsedBytes,motionRejectRecordBytes,vkActualCorners,lodScenerySaved,lodTerrainSaved,lodActorsSaved,physicsDiscardedTicks,propSweepsSkipped,vkWorldShaderCorners,vkTerrainCorners,vkSkinnedCorners,vkOtherCorners,motionReplayCorners,motionDetailSaved,largestWorldInput,largestWorldRef,largestWorldMesh,largestWorldModel,staticReused,staticBuilt,staticRemoved,bulletTickCount");
        for(unsigned i=0;i<current.bulletTicks.size();++i)
            for(const auto* name:{"StepMs","AwakeBodies","AwakeDebris","AwakeLimbs","ContactManifolds","ContactPoints","RagdollJoints","SupportedDebris","QuietDebris","ActiveRigs","SupportedRigs","QuietRigs"})
                std::fprintf(f,",bulletTick%u%s",i+1,name);
        std::fprintf(f,",exactActorCorners,exactMotionCorners,sceneryProbePhase,tireInputCorners,sandbagInputCorners,reflectiveBatchSavings,opaqueSetupDraws,opaqueTextureReuses,opaquePipelineReuses,opaqueUniformReuses,opaqueNifCorners,compactNifCorners,fallbackIneligibleDraws,fallbackUnmatchedDraws,fallbackMergedExtraShapes,decalBatchEnabled,decalBatchDraws,decalDrawsSaved,distantActorEnabled,actorBodyCorners,actorHeadCorners,actorCutoutCorners,actorOtherCorners,actorBodySaved,actorHeadSaved,actorCutoutSaved,actorOtherSaved,actorFullOrNearCorners,actorMidCorners,actorFarCorners,actorMotionSaved,sceneVelocityActive,motionDrawsAvoided,sharedHdrActive,hdrWorldCopies,bodyPoseVertices,bodyPoseHits,bodyPoseCorners,depthProbeSample,depthProbeDraws,depthProbeProjected,depthProbeHidden,depthProbeCorners,depthProbeHiddenCorners,distantShadingEnabled,transitionDraws,farDraws,farCorners,npcPoseBoundsEnabled,npcBoundsCandidates,npcBoundsRefined,npcBoundsCulled,npcDeferredParts,gameModeQuests,gameModeReferences,gameModeReadOnly,gameModeTransactions,gameModePumpUs,npcPackageEvaluations,worldSetLookups,worldSetHits,inlineFaceDraws,inlineCutoutDraws,motionPaletteReuses,posedSetHits,poseVerticesSkipped,stereoTested,stereoHidden,wallHidden,stereoHiddenCorners,stereoCullUs,npcRoamSearches,npcRoamVisited,npcRoamSkipped,npcRoamUs,ragdollBoundedSleeps,ragdollSleepRef,fallbackProfile\n");
        for(size_t i=0;i<size;++i) {
            const auto& v=frames[i];
            std::fprintf(f,"%llu,%d,%d,%d,%d,%d,%u,%u,%.3f,%u,%u,%u,%u,%u,%u,%u,%u,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%.3f,%.3f,%.3f",
                (unsigned long long)v.serial,v.loading,v.blocked,v.rendered,v.submitted,v.streaming,v.cell,v.world,v.periodUs,
                v.residents,v.visible,v.animated,v.combat,v.parts,v.rigParts,v.paths,v.expanded,
                (unsigned long long)v.paletteBytes,(unsigned long long)v.vertices,(unsigned long long)v.draws,
                (unsigned long long)v.states,(unsigned long long)v.uniforms,(unsigned long long)v.textures,(unsigned long long)v.npcDraws,(unsigned long long)v.paletteSkipped,
                v.gpuEyesUs,v.gpuEyeUs[0],v.gpuEyeUs[1]);
            for(double us:v.us)std::fprintf(f,",%.3f",us);
            std::fprintf(f,",%u,%llu",v.sceneSamples,(unsigned long long)v.submittedVertices);
            for(unsigned eye=0;eye<2;++eye)for(unsigned pass=0;pass<GpuPassCount;++pass){
                const bool complete=v.gpuExpected[eye][pass]>0&&v.gpuExpected[eye][pass]==v.gpuReceived[eye][pass];
                std::fprintf(f,",%.3f",complete?v.gpuPassUs[eye][pass]:-1.0);
            }
            std::fprintf(f,",%u,%u,%llu,%llu,%u,%llu",v.reflectionPasses,v.waterSnapshots,(unsigned long long)v.colorResolvePixels,(unsigned long long)v.depthResolvePixels,v.hdrRttEyes,(unsigned long long)v.implicitColorResolvePixels);
            const bool vkComplete=v.vkExpected>0&&v.vkExpected==v.vkReceived;
            const bool vkPassComplete=vkComplete&&v.vkTimed==v.vkExpected&&!v.vkTimingDropped;
            std::fprintf(f,",%.3f,%.3f,%d,%d,%.3f,%u,%u,%u,%u,%u,%u,%.3f,%.3f",v.elapsedUs,v.threadCpuUs,v.spacewarp,v.focused,v.slowObjectUs,v.slowObjectRef,v.slowObjectMetric,v.vkExpected,v.vkReceived,v.vkTimed,v.vkTimingDropped,vkComplete?v.vkWorldUs:-1,vkComplete?v.vkUiUs:-1);
            for(double value:v.vkPassUs)std::fprintf(f,",%.3f",vkPassComplete?value:-1);
            const bool vkCpuComplete=v.vkExpected>0&&v.vkCpuTimed==v.vkExpected;
            std::fprintf(f,",%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f",v.vkExpected?v.vkRecordUs:-1,vkCpuComplete?v.vkUploadUs:-1,vkCpuComplete?v.vkDrawUs:-1,vkCpuComplete?v.vkQueueUs:-1,v.vkExpected?v.vkReuseWaitUs:-1,v.vkExpected?v.vkFinishWaitUs:-1,vkComplete?v.vkXrWaitUs:-1);
            for(unsigned m=0;m<Count;++m)std::fprintf(f,",%u,%.3f",v.calls[m],v.maxUs[m]);
            std::fprintf(f,",%u,%u,%u,%u,%u,%u,%u,%u,%u,%llu,%u,%u",v.ragdollRequested,v.ragdollRequestActor,v.ragdollRequestBone,
                v.ragdollApplied,v.ragdollApplyActor,v.ragdollApplyBone,v.paletteStagedCopies,v.paletteStagingPages,v.npcGroundFullScans,
                (unsigned long long)v.npcGroundScannedTriangles,v.motionReplayPasses,v.motionReplayDraws);
            const auto& reject=v.motionRejection;
            std::fprintf(f,",%s,%llu,%u,%u,%zu,%zu,%zu",reject.reason?reject.reason:"none",
                (unsigned long long)reject.identity,reject.reference,reject.mesh,reject.objects,reject.usedBytes,reject.recordBytes);
            std::fprintf(f,",%llu,%llu,%llu,%llu",(unsigned long long)v.vkActualCorners,(unsigned long long)v.geometrySaved[0],
                (unsigned long long)v.geometrySaved[1],(unsigned long long)v.geometrySaved[2]);
            std::fprintf(f,",%u,%u",v.physicsDiscardedTicks,v.propSweepsSkipped);
            for(auto corners:v.submittedCorners)std::fprintf(f,",%llu",(unsigned long long)corners);
            std::fprintf(f,",%llu,%llu,%llu,%u,%u,\"", (unsigned long long)v.motionReplayCorners,
                (unsigned long long)v.motionDetailSaved,(unsigned long long)v.largestWorldInput,v.largestWorldRef,v.largestWorldMesh);
            for(char c:v.largestWorldModel){
                if(!c)break;
                if(c=='"')std::fputc('"',f);
                std::fputc(c=='\n'||c=='\r'?' ':c,f);
            }
            std::fprintf(f,"\",%u,%u,%u,%u",v.staticReused,v.staticBuilt,v.staticRemoved,v.bulletTickCount);
            for(const auto& tick:v.bulletTicks)
                std::fprintf(f,",%.4f,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u",tick.stepUs/1000,tick.awakeBodies,tick.awakeDebris,
                    tick.awakeLimbs,tick.contactManifolds,tick.contactPoints,tick.ragdollJoints,
                    tick.supportedDebris,tick.quietDebris,tick.activeRigs,tick.supportedRigs,tick.quietRigs);
            std::fprintf(f,",%llu,%llu,%d,%llu,%llu,%u,%u,%u,%u,%u,%llu,%llu,%u,%u,%u,",(unsigned long long)v.exactActorCorners,(unsigned long long)v.exactMotionCorners,
                v.sceneryProbePhase,(unsigned long long)v.sceneryProbeInput[0],(unsigned long long)v.sceneryProbeInput[1],v.reflectiveBatchSavings,v.opaqueSetupDraws,
                v.opaqueTextureReuses,v.opaquePipelineReuses,v.opaqueUniformReuses,(unsigned long long)v.opaqueNifCorners,(unsigned long long)v.compactNifCorners,
                v.fallbackIneligibleDraws,v.fallbackUnmatchedDraws,v.fallbackMergedExtraShapes);
            std::fprintf(f,"%d,%u,%u,",v.decalBatchEnabled,v.decalBatchDraws,v.decalDrawsSaved);
            std::fprintf(f,"%d,",v.distantActorEnabled);
            for(auto n:v.actorPartCorners)std::fprintf(f,"%llu,",(unsigned long long)n);
            for(auto n:v.actorPartSaved)std::fprintf(f,"%llu,",(unsigned long long)n);
            for(auto n:v.actorDistanceCorners)std::fprintf(f,"%llu,",(unsigned long long)n);
            std::fprintf(f,"%llu,",(unsigned long long)v.actorMotionSaved);
            std::fprintf(f,"%d,%u,%d,%u,%u,%u,%llu,",v.sceneVelocityActive,v.motionDrawsAvoided,v.sharedHdrActive,v.hdrWorldCopies,v.bodyPoseVertices,v.bodyPoseHits,(unsigned long long)v.bodyPoseCorners);
            std::fprintf(f,"%d,%u,%u,%u,%llu,%llu,",v.depthProbeSample,v.depthProbeDraws,v.depthProbeProjected,v.depthProbeHidden,
                (unsigned long long)v.depthProbeCorners,(unsigned long long)v.depthProbeHiddenCorners);
            std::fprintf(f,"%d,%llu,%llu,%llu,",v.distantShadingEnabled,(unsigned long long)v.transitionDraws,
                (unsigned long long)v.farDraws,(unsigned long long)v.farCorners);
            std::fprintf(f,"%d,%u,%u,%u,%u,",v.npcPoseBoundsEnabled,v.npcBoundsCandidates,
                v.npcBoundsRefined,v.npcBoundsCulled,v.npcDeferredParts);
            std::fprintf(f,"%u,%u,%u,%u,%llu,%u,%u,%u,",v.gameModeQuests,v.gameModeReferences,
                v.gameModeReadOnly,v.gameModeTransactions,(unsigned long long)v.gameModePumpUs,
                v.npcPackageEvaluations,v.worldSetLookups,v.worldSetHits);
            std::fprintf(f,"%u,%u,%u,%u,%llu,%u,%u,%u,%llu,%llu,",v.inlineFaceDraws,v.inlineCutoutDraws,
                v.motionPaletteReuses,v.posedSetHits,(unsigned long long)v.poseVerticesSkipped,
                v.stereoTested,v.stereoHidden,v.wallHidden,(unsigned long long)v.stereoHiddenCorners,
                (unsigned long long)v.stereoCullUs);
            std::fprintf(f,"%u,%llu,%llu,%llu,%u,%u,",v.npcRoamSearches,
                (unsigned long long)v.npcRoamVisited,(unsigned long long)v.npcRoamSkipped,
                (unsigned long long)v.npcRoamUs,v.ragdollBoundedSleeps,v.ragdollSleepRef);
            auto sample=fallbackProfiles.find(i);
            if(sample!=fallbackProfiles.end())sample->second.Write(f);
            std::fputc('\n',f);
        }
        const bool ok=std::ferror(f)==0;
        return std::fclose(f)==0&&ok;
    }
};
inline Session capture;
struct Scope {
    Metric metric;
    bool active=capture.recording;
    Clock::time_point start=active?Clock::now():Clock::time_point{};
    uint64_t token=capture.id,frame=capture.serial;
    uint32_t ref=0;
    explicit Scope(Metric m,uint32_t objectRef=0):metric(m),ref(objectRef){}
    Scope(const Scope&)=delete;
    Scope& operator=(const Scope&)=delete;
    void Finish() {
        if(active&&capture.recording&&token==capture.id&&frame==capture.serial){
            const double elapsed=Us(start);auto& v=capture.current;
            v.us[metric]+=elapsed;++v.calls[metric];
            if(elapsed>v.maxUs[metric])v.maxUs[metric]=elapsed;
            if(ref&&elapsed>v.slowObjectUs){v.slowObjectUs=elapsed;v.slowObjectRef=ref;v.slowObjectMetric=metric;}
        }
        active=false;
    }
    ~Scope(){Finish();}
};
struct FrameGuard {~FrameGuard(){capture.FinishFrame();}};
} // namespace fqperf
#define FQ_PERF_JOIN_(a,b) a##b
#define FQ_PERF_JOIN(a,b) FQ_PERF_JOIN_(a,b)
#define FQ_PERF_SCOPE(metric) fqperf::Scope FQ_PERF_JOIN(perfScope_,__LINE__)(fqperf::metric)
