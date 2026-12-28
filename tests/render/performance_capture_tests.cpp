#include "rendering/performance-capture.h"
#include <cassert>
#include <fstream>
#include <string>
int main() {
    using namespace fqperf;
    static Session s;
    s.BeginFrame();s.FinishFrame();assert(s.size==0);
    s.Start(222,true);
    const int phases[]{0,1,0,2,0,2,0,1};
    for(unsigned i=0;i<512;++i){
        s.BeginFrame();assert(s.current.sceneryProbePhase==phases[(i/32)%8]);s.FinishFrame();
    }
    s.Start(223);
    for(unsigned i=0;i<Capacity+10;++i) {
        s.BeginFrame();assert(s.current.sceneryProbePhase==-1);s.current.us[Work]=1000+i;s.current.sceneSamples=i?2:1;s.FinishFrame();
    }
    assert(s.size==Capacity);
    auto serial=s.frames[0].serial;
    s.Gpu(serial,0,100);assert(s.frames[0].gpuEyesUs<0);
    s.Gpu(serial,1,150);assert(s.frames[0].gpuEyesUs==250);
    s.Gpu(serial,9,100);assert(s.frames[0].gpuEyesUs==250);
    s.Gpu(serial-1,1,200);assert(s.size==Capacity); // stale completion ignored
    s.frames[0].gpuExpected[0][GpuTerrain]=2;
    s.frames[0].gpuExpected[1][GpuReflection]=2; // only one completion: export missing
    s.GpuStage(serial,0,GpuTerrain,100);
    s.GpuStage(serial,0,GpuTerrain,50);
    s.GpuStage(serial,1,GpuReflection,200);
    assert(s.frames[0].gpuPassUs[0][GpuTerrain]==150);
    assert(s.frames[0].gpuPassUs[1][GpuReflection]==200);
    assert(s.frames[0].gpuPassUs[1][GpuTerrain]==-1);
    s.GpuStage(serial,2,GpuTerrain,999);
    s.GpuStage(serial-1,0,GpuTerrain,999);
    assert(s.frames[0].gpuPassUs[0][GpuTerrain]==150);
    s.frames[0].hdrRttEyes=2;s.frames[0].implicitColorResolvePixels=123456;
    s.frames[0].us[VrInteractionUpdate]=48000;
    s.frames[0].us[RigidStep]=29000;
    s.frames[0].motionRejection={"byte-limit",0x100000001ULL,0x1234,7,12,8000000,400000};
    s.frames[0].distantShadingEnabled=true;s.frames[0].farDraws=15;
    s.frames[0].transitionDraws=4;s.frames[0].farCorners=900;
    s.frames[0].npcPoseBoundsEnabled=1;s.frames[0].npcBoundsCandidates=52;
    s.frames[0].npcBoundsRefined=50;s.frames[0].npcBoundsCulled=32;s.frames[0].npcDeferredParts=300;
    s.frames[0].gameModeQuests=45;s.frames[0].gameModeReferences=25;
    s.frames[0].gameModeReadOnly=36;s.frames[0].gameModeTransactions=23;s.frames[0].gameModePumpUs=6190;
    s.frames[0].npcPackageEvaluations=12;s.frames[0].worldSetLookups=940;s.frames[0].worldSetHits=190;
    s.frames[0].poseVerticesSkipped=8192;s.frames[0].inlineFaceDraws=9;s.frames[0].inlineCutoutDraws=13;
    s.frames[0].posedSetHits=17;s.frames[0].motionPaletteReuses=3;
    s.frames[0].stereoTested=91;s.frames[0].stereoHidden=16;s.frames[0].wallHidden=8;
    s.frames[0].stereoHiddenCorners=4000;s.frames[0].stereoCullUs=850;
    s.frames[0].npcRoamSearches=2;s.frames[0].npcRoamVisited=700;s.frames[0].npcRoamSkipped=643;
    s.frames[0].npcRoamUs=700;s.frames[0].ragdollBoundedSleeps=1;s.frames[0].ragdollSleepRef=0x42;
    assert(s.Write("/tmp/fq-perf-test.csv"));
    std::ifstream in("/tmp/fq-perf-test.csv");std::string line;
    unsigned lines=0;while(std::getline(in,line)){
        if(lines==0)assert(line.find("format=351")!=std::string::npos);
        if(lines==1)assert(line.find(",sceneSamples,submittedVertices")!=std::string::npos);
        if(lines==2)assert(line.find(",1,0,-1.000")!=std::string::npos);
        if(lines==3)assert(line.find(",2,0,-1.000")!=std::string::npos);
        ++lines;
    }
    assert(lines==Capacity+2);
    assert(!s.Write("/does-not-exist/fq-perf.csv"));
#ifdef __linux__
    assert(!s.Write("/dev/full")); // Buffered writes must report disk-full too.
#endif
    s.Start(224);assert(s.size==0);
    s.Gpu(serial,0,999);assert(s.size==0); // previous session queries cannot populate this one
    capture.Start(1);capture.BeginFrame();
    auto* current=capture.Find(1,capture.serial);
    assert(current==&capture.current);
    assert(!capture.Find(2,capture.serial));
    {Scope scope(Sight);}
    assert(capture.current.us[Sight]>=0);
    assert(capture.current.calls[Sight]==1);
    assert(capture.current.maxUs[Sight]==capture.current.us[Sight]);
    double measured=0;
    {
        Scope weapon(WeaponUpdate);
        weapon.Finish();
        measured=capture.current.us[WeaponUpdate];
        weapon.Finish();
    }
    assert(capture.current.us[WeaponUpdate]==measured);
    assert(capture.current.calls[WeaponUpdate]==1);
    {Scope door(DoorResolve,0x1234);}
    assert(capture.current.slowObjectRef==0x1234);
    assert(capture.current.slowObjectMetric==DoorResolve);
    capture.FinishFrame();assert(capture.size==1);
    assert(capture.Find(1,capture.serial)==&capture.frames[0]);
    capture.BeginFrame();
    Scope stale(Animation);
    capture.FinishFrame();capture.BeginFrame();stale.Finish();
    assert(capture.current.calls[Animation]==0);
    {FrameGuard guard;}
    assert(!capture.recording&&capture.size==3);
    capture.active=false;
    assert(!capture.Find(1,capture.serial));
    const double cpu=ThreadUs();
    assert(cpu==-1||cpu>=0);
}
