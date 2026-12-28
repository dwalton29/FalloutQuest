#include "physics/fo3-rigid-world.h"
#include "rendering/performance-capture.h"
#include "../../app/src/main/cpp/rendering/mesh/fo3-static-nif.cpp"
bool LoadFalloutMeshFile(const std::string&,std::vector<uint8_t>&,std::string*){return false;}
#include "npc/fo3-ragdoll-pose.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace fo3rigid;
static M At(float x,float y,float z){auto m=Identity();m[12]=x;m[13]=y;m[14]=z;return m;}
static std::vector<Triangle> Floor(){return {{{-10,0,-10},{10,0,10},{10,0,-10}},{{-10,0,-10},{-10,0,10},{10,0,10}}};}
static void Verify(World& w,uint32_t id,const fo3rag::Definition& d,float scale,bool initial=false,const std::vector<float>& scales={}){
 std::vector<M> pose;assert(w.RagdollPose(id,pose));
 for(const auto& p:pose){for(float v:p)assert(std::isfinite(v));assert(std::abs(p[12])<8&&p[13]>-.5f&&p[13]<4&&std::abs(p[14])<8);}
 for(const auto& j:d.joints){auto a=j.frameA,b=j.frameB;for(int k=0;k<3;++k){a[12+k]*=scales.empty()?scale:scales[j.a];b[12+k]*=scales.empty()?scale:scales[j.b];}
  const auto pa=fo3anim::Point(fo3anim::Multiply(pose[j.a],a),{}),pb=fo3anim::Point(fo3anim::Multiply(pose[j.b],b),{});
  float distance=0;for(int k=0;k<3;++k)distance+=(pa[k]-pb[k])*(pa[k]-pb[k]);if(distance>=(initial?.035f*.035f:.025f*.025f))std::cerr<<"joint drift actor="<<id<<" a="<<d.bodies[j.a].bone<<" b="<<d.bodies[j.b].bone<<" metres="<<std::sqrt(distance)<<std::endl;assert(distance<(initial?.035f*.035f:.025f*.025f));
 }
}
static void VerifySubsteps(const fo3rag::Definition& rig){
 constexpr float tick=1.f/120.f;
 constexpr uint32_t actor=200;
 World w;
 w.Static(1,Floor());
 auto spawn=[&](float height,V velocity){
  w.ClearBodies();
  assert(w.AddRagdoll(actor,rig,{At(0,height,0),At(0,height+.4f,0)},1,velocity));
 };
 auto& capture=fqperf::capture;
 auto step=[&](float seconds){
  capture.BeginFrame();
  w.Step(seconds);
  capture.FinishFrame();
  return capture.frames[capture.size-1];
 };
 capture.Start(1);
 spawn(50,{0,-45,0});
 for(int i=0;i<2;++i){
  const auto f=step(.064f);
  assert(f.calls[fqperf::RigidTick]==4);
  assert(f.physicsDiscardedTicks==unsigned(3+i));
  assert(f.bulletTickCount==4);
  for(const auto& sample:f.bulletTicks){
   assert(sample.awakeLimbs==2&&sample.awakeBodies==2&&sample.ragdollJoints==1);
  }
  assert(f.calls[fqperf::RigidSolve]==f.calls[fqperf::RigidTick]);
  assert(f.ragdollRequested==8&&f.ragdollRequestActor==actor&&f.ragdollApplied==1);
 }
 // Neither an imminent impact nor articulation can increase the world tick count.
 spawn(2,{0,-45,0});
 const auto approach=step(tick);
 assert(approach.calls[fqperf::RigidSolve]==1);
 // The next fast fall starts within one tick of a single-sided floor.
 spawn(.5f,{0,-45,0});
 const auto impact=step(tick);
 assert(impact.calls[fqperf::RigidSolve]==1);
 for(int i=0;i<180;++i){w.Step(tick);Verify(w,actor,rig,1);}
 // Two approaching rigs are separated at the start. Both swept bounds matter.
 spawn(20,{18,0,0});
 assert(w.AddRagdoll(201,rig,{At(.43f,20,0),At(.43f,20.4f,0)},1,{-18,0,0}));
 const auto approaching=step(tick);
 assert(approaching.calls[fqperf::RigidSolve]==1);
 for(int i=0;i<4;++i)w.Step(tick);
 std::vector<M> left,right;
 assert(w.RagdollPose(actor,left)&&w.RagdollPose(201,right));
 assert(left[0][12]<right[0][12]); // Incoming bodies cannot pass through each other.
 // A fast articulated limb cannot force extra world steps.
 spawn(20,{});
 assert(w.SetRagdollMotion(actor,{{},{}},{{},{0,100,0}}));
 const auto turning=step(tick);
 assert(turning.calls[fqperf::RigidSolve]==1);
 capture.active=false;
}
// Replay a small alternating twist on the distal capsule. Its end motion
// exceeds the ordinary quiet tolerance on every tick. A slow slide must
// still reset the longer window, as must losing the floor.
static void VerifySupportedJitter(const fo3rag::Definition& rig){
 constexpr float dt=1.f/120.f;
 constexpr uint32_t actor=201;
 constexpr uint64_t first=(uint64_t{1}<<62)|(uint64_t(actor)<<8);
 World w;
 w.Static(1,Floor());
 assert(w.AddRagdoll(actor,rig,{At(0,.23f,0),At(0,.63f,0)},1));
 auto& capture=fqperf::capture;
 capture.Start(1);
 auto tick=[&](int i,float x){
  const float angle=i%2?.085f:-.085f;
  auto limb=At(x,.63f,0);
  limb[0]=limb[10]=std::cos(angle);limb[2]=-std::sin(angle);limb[8]=std::sin(angle);
  w.Place(first,At(x,.23f,0));w.Place(first+1,limb);
  capture.BeginFrame();w.Step(dt);capture.FinishFrame();
 };
 for(int i=0;i<400;++i){tick(i,i*.001f);assert(!w.RagdollSleeping(actor));}
 w.RemoveStatic(1);
 for(int i=0;i<360;++i){tick(i,0);assert(!w.RagdollSleeping(actor));}
 w.Static(1,Floor());
 for(int i=0;i<360&&!w.RagdollSleeping(actor);++i)tick(i,0);
 assert(w.RagdollSleeping(actor));
 const auto& frame=capture.frames[capture.size-1];
 assert(frame.ragdollBoundedSleeps==1&&frame.ragdollSleepRef==actor);
 assert(w.SetRagdollMotion(actor,{{0,3,0},{0,3,0}},{{},{}}));
 assert(!w.RagdollSleeping(actor));
 w.Step(dt);V root,velocity;
 assert(w.RagdollRoot(actor,root,velocity)&&velocity[1]>1);
 capture.active=false;
}
int main(int argc,char** argv){
 fo3rag::Definition d;for(int i=0;i<2;++i){fo3rag::Body b;b.bone=std::to_string(i);b.a={0,-.15f,0};b.b={0,.15f,0};b.radius=.08f;b.mass=3;b.friction=.5f;b.linearDamping=.1f;b.angularDamping=.05f;d.bodies.push_back(b);}
 fo3rag::Joint joint;joint.a=0;joint.b=1;joint.frameA=At(0,.2f,0);joint.frameB=At(0,-.2f,0);joint.minimum={-.5f,-.5f,-.5f};joint.maximum={.5f,.5f,.5f};d.joints.push_back(joint);
 VerifySubsteps(d);
 VerifySupportedJitter(d);
 {
  World escaped;escaped.Static(1,Floor());
  assert(escaped.AddRagdoll(40,d,{At(0,-12,0),At(0,-11.6f,0)},1,{0,-40,0}));
  // A lower floor is a valid destination. A legacy pose below the whole
  // published world can be recovered once its real floor is available.
  auto lower=Floor();for(auto& triangle:lower)for(auto* point:{&triangle.a,&triangle.b,&triangle.c})(*point)[1]-=15;
  escaped.Static(2,lower);assert(!escaped.RecoverRagdollBelowWorld(40,{0,0,0}));
  escaped.RemoveStatic(2);assert(escaped.RecoverRagdollBelowWorld(40,{0,0,0}));
  for(int i=0;i<1800;++i)escaped.Step(1.f/120);
  V root,velocity;assert(escaped.RagdollRoot(40,root,velocity)&&root[1]>0&&escaped.RagdollSleeping(40));
 }

 World w;w.Static(1,Floor());assert(w.AddRagdoll(50,d,{At(0,1,0),At(0,1.4f,0)},1));
 for(int i=0;i<1800;++i){w.Step(1.f/120);Verify(w,50,d,1);}
 std::vector<M> settled;bool sleeping=false;assert(w.RagdollPose(50,settled,&sleeping)&&sleeping);
 w.Static(2,{{{100,0,100},{101,0,101},{101,0,100}}});assert(w.RagdollPose(50,settled,&sleeping)&&sleeping);
 // Stream a mesh with a wide empty gap around the settled rig and debris.
 Asset fragment;fragment.hulls.resize(1);
 for(float x:{-.1f,.1f})for(float y:{-.1f,.1f})for(float z:{-.1f,.1f})
  fragment.hulls.front().push_back({x,y,z});
 assert(w.Add(901,fragment,At(2,1,0),World::PropKind::Debris));
 for(int tick=0;tick<720;++tick)w.Step(1.f/120);
 std::vector<Triangle> distant={{{-8,0,-2},{-8,2,2},{-7,0,2}},{{7,0,-2},{7,2,2},{8,0,2}}};
 for(int repeat=0;repeat<3;++repeat){
  w.Static(3,distant);
  assert(w.RagdollSleeping(50));
  auto& trace=fqperf::capture;trace.Start(1);trace.BeginFrame();
  w.Step(1.f/120);trace.FinishFrame();assert(trace.frames[0].bulletTickCount==0);trace.active=false;
  w.RemoveStatic(3);assert(w.RagdollSleeping(50));
 }
 // Removing the actual support must wake both and let them fall.
 M before,after;assert(w.Pose(901,before));w.RemoveStatic(1);
 assert(!w.RagdollSleeping(50));for(int i=0;i<12;++i)w.Step(1.f/120);
 assert(w.Pose(901,after)&&after[13]<before[13]-.02f);
 w.Remove(901);w.RemoveRagdoll(50);w.Static(1,Floor());
 assert(w.AddRagdoll(50,d,settled,1));
 for(int i=0;i<1200;++i)w.Step(1.f/120);
 assert(w.RagdollPose(50,settled,&sleeping)&&sleeping);
 // A sleeping corpse remains a physical collider and wakes under an impact.
 assert(w.RagdollSleeping(50));Asset box;box.hulls.resize(1);for(float x:{-.08f,.08f})for(float y:{-.08f,.08f})for(float z:{-.08f,.08f})box.hulls[0].push_back({x,y,z});
 assert(w.Add(900,box,At(settled[0][12],settled[0][13]+.8f,settled[0][14])));bool woke=false;
 for(int tick=0;tick<240;++tick){w.Step(1.f/120);woke|=!w.RagdollSleeping(50);}assert(woke);w.Remove(900);
 for(int tick=0;tick<1200;++tick)w.Step(1.f/120);
 assert(w.RagdollPose(50,settled,&sleeping)&&sleeping);
 w.RemoveRagdoll(50);assert(!w.HasRagdoll(50));assert(w.AddRagdoll(50,d,settled,1));w.SleepRagdoll(50);assert(w.RagdollPose(50,settled,&sleeping)&&sleeping);w.ClearBodies();assert(w.RagdollActors().empty());
 // Fast falling capsules must not tunnel through a one-sided terrain mesh.
 assert(w.AddRagdoll(52,d,{At(2,2,0),At(2,2.4f,0)},1,{0,-20,0}));
 for(int i=0;i<600;++i){w.Step(1.f/120);std::vector<M> falling;assert(w.RagdollPose(52,falling));for(const auto& m:falling)assert(m[13]>-.15f);}
 w.ClearBodies();
 // Child attachment propagation and rigid conversion are shared with rendering.
 fo3anim::Skeleton sk;sk.bones.resize(3);sk.bones[0].name="0";sk.bones[1].name="1";sk.bones[1].parent=0;sk.bones[2].name="eye";sk.bones[2].parent=1;sk.bones[2].bind.translation={0,.1f,0};assert(fo3anim::FinalizeSkeleton(sk));
 fo3anim::Pose p;fo3anim::BindClip(sk,{},p);assert(fo3anim::Sample(sk,{},0,p));fo3player::CorpsePose corpse;corpse.model="test.nif";corpse.bones={{"0",At(1,2,3)},{"1",At(1,2.4f,3)}};assert(fo3rag::ApplyPose(sk,p,corpse));assert(std::abs(p.global[2][13]-2.5f)<1e-5f);
 if(argc>1){
  std::ifstream f(argv[1],std::ios::binary);std::vector<uint8_t> bytes(std::istreambuf_iterator<char>(f),{});std::string error;assert(fo3rag::Read(bytes,d,error));assert(d.bodies.size()==18&&d.joints.size()==17);
  assert(fo3anim::DecodeSkeleton(bytes,sk));std::vector<M> original;std::vector<float> scales;auto scene=Identity();scene[0]=scene[9]=1.f/70;scene[6]=-1.f/70;scene[5]=scene[10]=0;scene[13]=.25f;
  for(const auto& body:d.bodies){const int bone=fo3anim::FindBone(sk,body.bone);assert(bone>=0);auto m=fo3anim::Multiply(scene,sk.bindGlobal[bone]);float length=0;for(int r=0;r<3;++r)length+=m[r]*m[r];scales.push_back(std::sqrt(length));assert(fo3rag::Rigid(m));original.push_back(m);}
  assert(w.AddRagdoll(51,d,original,1.f/70,{},scales));std::cerr<<"original initial bind verification"<<std::endl;Verify(w,51,d,1.f/70,true,scales);std::cerr<<"original dynamic verification"<<std::endl;
  for(int i=0;i<2400;++i){w.Step(1.f/120);Verify(w,51,d,1.f/70,i<30,scales);}
  assert(w.RagdollPose(51,settled,&sleeping));std::cout<<"original rig 18 bodies/17 joints sleeping="<<sleeping<<" pelvisY="<<settled[0][13]<<"\n";assert(sleeping&&settled[0][13]<.6f);
  // Original capsules on a real triangle tread/riser, not a height clamp.
  w.ClearBodies();w.ClearStatics();w.Static(1,Floor());w.Static(2,{{{0,.3f,-10},{10,.3f,10},{10,.3f,-10}},{{0,.3f,-10},{0,.3f,10},{10,.3f,10}},{{0,0,-10},{0,.3f,10},{0,.3f,-10}},{{0,0,-10},{0,0,10},{0,.3f,10}}});
  for(auto& m:original)m[13]+=1.25f;
  assert(w.AddRagdoll(51,d,original,1.f/70,{0,-4,0},scales));
  for(int i=0;i<3600;++i){w.Step(1.f/120);Verify(w,51,d,1.f/70,i<30,scales);}
  assert(w.RagdollPose(51,settled,&sleeping)&&sleeping&&settled[0][13]<1);
  std::cout<<"original rig stair/riser fall settled\n";
  w.ClearBodies();w.ClearStatics();w.Static(1,Floor());
  for(uint32_t actor=60;actor<63;++actor){auto group=original;for(auto& m:group)m[12]+=float(int(actor)-61)*2.f;assert(w.AddRagdoll(actor,d,group,1.f/70,{},scales));}
  for(int tick=0;tick<2400;++tick)w.Step(1.f/120);
  for(uint32_t actor=60;actor<63;++actor)assert(w.RagdollSleeping(actor));
  std::cout<<"Three original human ragdolls settle concurrently and retain sleeping collision islands\n";
  for(size_t size:{size_t(0),size_t(30),bytes.size()/2,bytes.size()-1}){auto cut=bytes;cut.resize(size);fo3rag::Definition invalid;assert(!fo3rag::Read(cut,invalid,error));}
 }
 std::cout<<"ragdoll tests passed\n";
}
