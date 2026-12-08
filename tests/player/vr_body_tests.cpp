#include "player/fo3-vr-body.h"
#include "player/fo3-vr-tracking.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace fo3vr;
static bool Near(V a,V b,float eps=2e-4f){return Length(a-b)<eps;}
static V Mirror(V a){return {-a.x,a.y,a.z};}
// Measured bind origins from the supplied original _male/Skeleton.NIF,
// converted with the production 70 units/metre, -1.55m mesh floor transform.
static ArmRig Rig(bool left){
 float sign=left?-1.f:1.f;
 ArmRig r;r.left=left;r.valid=true;
 r.clavicle={sign*3.01861f/70,105.232f/70-1.55f,.91254f/70};
 r.shoulder={sign*13.7437f/70,102.595f/70-1.55f,2.9865f/70};
 r.elbow={sign*29.0237f/70,94.3773f/70-1.55f,3.68005f/70};
 r.wrist={sign*44.3271f/70,85.2929f/70-1.55f,.226509f/70};
 // Fixture palm offset. Asset test separately exercises measured hand mesh.
 r.palm=r.wrist+V{sign*.04f,0,0};return r;
}
static void Check(const ArmRig&r,const ArmPose&p){
 assert(p.valid&&Finite(p.elbow)&&Finite(p.wrist)&&Finite(p.palm));
 assert(std::fabs(Length(p.elbow-p.shoulder)-Length(r.elbow-r.shoulder)*p.armScale*p.stretch)<2e-4f);
 assert(std::fabs(Length(p.wrist-p.elbow)-Length(r.wrist-r.elbow)*p.armScale*p.stretch)<2e-4f);
 assert(p.stretch>=1&&p.stretch<=1.03001f);
 assert(Near(p.upper.Point(r.elbow),p.elbow));
 assert(Near(p.fore.Point(r.wrist),p.wrist));
 assert(Near(p.foreTwist.Point(r.wrist),p.wrist));
 assert(Near(p.hand.Point(r.wrist),p.wrist));
 assert(Near(p.clavicle.Point(r.shoulder),p.shoulder));
 for(const auto*d:{&p.upper,&p.upperTwist,&p.fore,&p.foreTwist,&p.hand}){
  const auto ortho=Multiply(d->rotation,Transpose(d->rotation));
  for(int i=0;i<9;i++)assert(std::fabs(ortho[i]-Identity()[i])<2e-4f);
 }
}
int main(){
 auto r=Rig(false),l=Rig(true);ArmState state;
 // Relaxed, forward, extended, elbow bent, beside head, Pip-Boy viewing,
 // cross chest, behind shoulder, and near the minimum reach singularity.
 V targets[]={{.2f,-.45f,.04f},{.2f,-.1f,-.32f},{.63f,-.1f,0},
              {.3f,-.22f,-.2f},{.12f,.03f,-.1f},{.1f,-.1f,-.2f},
              {-.1f,-.15f,-.15f},{.23f,-.04f,.15f},{.2f,.4f,-.15f},{.2f,-.6f,-.05f},r.shoulder};
 for(V target:targets){auto p=SolveArm(r,target,Identity(),state,1.f/72);Check(r,p);
  if(Length(target-r.shoulder)>.1f)assert(p.error<2e-4f);
 }
 // Exact elbow-prior singularity on the first pose, without any history.
 for(bool left:{false,true}){
  auto rig=Rig(left);ArmState initial;
  V wrist=rig.shoulder+Unit({left?-.45f:.45f,-1,.35f})*.3f;
  auto p=SolveArm(rig,wrist+rig.palm-rig.wrist,Identity(),initial,.014f);Check(rig,p);
  assert(Near(p.wrist,wrist));
 }
 // Palm compensation is independent of the wrist pivot and hand rotation.
 for(float angle:{-Pi,-Pi/2,0.f,Pi/2,Pi}){
  R hand=Multiply(Axis({0,0,1},angle),Axis({0,1,0},.3f));
  V target{.22f,-.1f,-.25f};auto p=SolveArm(r,target,hand,state,1.f/72);Check(r,p);
  assert(Near(p.palm,target));assert(Near(p.hand.Point(r.palm),target));
  for(int i=0;i<9;i++)assert(std::fabs(p.hand.rotation[i]-hand[i])<1e-6f);
 }
 // Symmetric inputs produce mirrored elbows, shoulders and equal reach.
 for(V t:targets){ArmState a,b;auto rp=SolveArm(r,t,Identity(),a,.014f);
  auto lp=SolveArm(l,Mirror(t),Identity(),b,.014f);Check(r,rp);Check(l,lp);
  assert(Near(Mirror(rp.elbow),lp.elbow));assert(Near(Mirror(rp.shoulder),lp.shoulder));
  assert(std::fabs(rp.stretch-lp.stretch)<1e-6f);
 }
 // Continuous sweeps through down/up and full extension, including 180 degrees
 // from the authored arm. Poles must remain on the same transported hemisphere.
 state={};V last{};bool have=false;
 for(int i=0;i<1440;i++){
  float t=i*2*Pi/1440;V target=r.shoulder+V{.015f,.48f*std::sin(t),-.48f*std::cos(t)};
  auto p=SolveArm(r,target,Identity(),state,1.f/72);Check(r,p);
  if(have)assert(Length(p.elbow-last)<.025f);
  last=p.elbow;have=true;
 }
 // No cumulative scale state, even after an extreme tracked reach.
 for(int i=0;i<100;i++)SolveArm(r,{2,0,0},Identity(),state,.014f);
 auto normal=SolveArm(r,{.22f,-.1f,-.25f},Identity(),state,.014f);
 assert(normal.stretch==1);assert(Near(normal.shoulder,r.shoulder));
 // Axial quaternion decomposition ignores wrist flex; wrap has no roll jump.
 for(int i=-360;i<=360;i++){
  float angle=i*Pi/180;R rotation=Multiply(Axis({1,0,0},angle),Axis({0,1,0},.4f));
  float roll=AxialRoll(rotation,{1,0,0},angle);assert(std::fabs(roll-angle)<1e-4f);
 }
 // Forearm/twist share roll once and keep the same wrist endpoint. For this
 // fixture orient hand by pure pronation relative to the solved bend plane.
 state={};V wristTarget{.3f,-.15f,-.2f};
 auto base=SolveArm(r,wristTarget+Rotate(Identity(),r.palm-r.wrist),Identity(),state,.014f);
 V axis=Unit(base.wrist-base.elbow);R unrolled=Multiply(Axis(axis,-base.roll),base.foreTwist.rotation);
 R hand=Multiply(Axis(axis,1.2f),unrolled);
 state={};auto rolled=SolveArm(r,wristTarget+Rotate(hand,r.palm-r.wrist),hand,state,.014f);Check(r,rolled);
 assert(std::fabs(rolled.roll-1.2f)<1e-3f);
 assert(Near(base.elbow,rolled.elbow)); // wrist roll never drives the elbow
 R relative=Multiply(rolled.foreTwist.rotation,Transpose(rolled.fore.rotation));
 assert(std::fabs(AxialRoll(relative,Unit(rolled.wrist-rolled.elbow),.6f)-.6f)<1e-3f);
 // Pose quality is distinct from endpoint accuracy. A representative
 // face target gives a ~90deg triangle at calibrated .62m wrist reach;
 // the plane should lift/abduct rather than droop under that triangle.
 for(bool left:{false,true}){
  auto rig=Rig(left);float side=left?-1.f:1.f;
  V wrist=rig.shoulder+V{-side*.12f,.12f,-.40f};ArmState fresh;
  auto face=SolveArm(rig,wrist+rig.palm-rig.wrist,Identity(),fresh,.014f);Check(rig,face);
  assert(face.error<2e-4f);
  assert(face.elbow.y>face.shoulder.y-.05f);
  assert(wrist.y-face.elbow.y<.15f);
  assert(side*(face.elbow.x-face.shoulder.x)>.10f);
  assert(face.flex>65*Pi/180&&face.flex<115*Pi/180);
  std::cout<<"Raised side="<<left<<" elbowHeight="<<face.elbow.y-face.shoulder.y
      <<" outward="<<side*(face.elbow.x-face.shoulder.x)<<" wristGap="<<wrist.y-face.elbow.y
      <<" bend="<<face.flex*180/Pi<<"\n";
  // Shoulder-height, above, cross-body and opposite-shoulder poses: each
  // keeps the elbow raised while reaching, without assigning an exact point.
  for(V offset:{V{-side*.05f,0,-.35f},V{-side*.08f,.25f,-.3f},V{-side*.35f,.07f,-.25f},V{-side*.38f,.03f,-.12f}}){
   fresh={};auto p=SolveArm(rig,rig.shoulder+offset+rig.palm-rig.wrist,Identity(),fresh,.014f);Check(rig,p);
   assert(p.error<2e-4f&&p.elbow.y>=p.shoulder.y-.08f);
  }
  // Same wrist location, whole pronation/supination sweep: no elbow shift.
  V axis=Unit(face.wrist-face.elbow);
  for(int i=-180;i<=180;i++){
   R rot=Axis(axis,i*Pi/180);fresh={};
   auto p=SolveArm(rig,wrist+Rotate(rot,rig.palm-rig.wrist),rot,fresh,.014f);
   assert(Near(p.elbow,face.elbow));
  }
  // Fixed physical palm, rather than fixed wrist: rotating the authored
  // palm offset moves the anatomical wrist, but must not yank the elbow.
  fresh={};V fixedPalm=wrist+rig.palm-rig.wrist;
  auto held=SolveArm(rig,fixedPalm,Identity(),fresh,.014f);
  V previousRollElbow=held.elbow;
  for(int n=0;n<=360;n++){
   R rot=Axis(axis,n*Pi/180);
   auto p=SolveArm(rig,fixedPalm,rot,fresh,1.f/72);
   assert(p.error<2e-4f);
   assert(Length(p.elbow-held.elbow)<.06f);
   assert(Length(p.elbow-previousRollElbow)<.015f);previousRollElbow=p.elbow;
  }
  // Low -> forward -> face -> slightly across -> forward -> low at 72Hz.
  V path[]={rig.shoulder+V{0,-.50f,0},rig.shoulder+V{0,-.1f,-.35f},wrist,
            wrist+V{-side*.05f,.03f,.02f},rig.shoulder+V{0,-.1f,-.35f},rig.shoulder+V{0,-.50f,0}};
  fresh={};V previous{};bool seen=false;
  for(int segment=0;segment<5;segment++)for(int n=0;n<180;n++){
   float t=float(n)/179;V w=path[segment]*(1-t)+path[segment+1]*t;
   auto p=SolveArm(rig,w+rig.palm-rig.wrist,Identity(),fresh,1.f/72);Check(rig,p);
   if(seen)assert(Length(p.elbow-previous)<.015f);
   if(segment==0&&n==0)assert(p.elbow.y<p.shoulder.y-.2f);
   previous=p.elbow;seen=true;
  }
  // Settled sweep isolates anatomical prior from deliberate continuity lag.
  float last=-10;
  for(int n=0;n<=100;n++){
   V w=rig.shoulder+V{-side*.1f,-.25f+n*.005f,-.35f};fresh={};
   auto p=SolveArm(rig,w+rig.palm-rig.wrist,Identity(),fresh,.014f);
   assert(p.elbow.y>=last-.002f);last=p.elbow.y;
  }
 }
 // Small independent looks preserve shoulders. Sustained large turns follow
 // with identical results under independent/missing controller evidence.
 V head{0,1.6f,0},hands[2]={{-.2f,1.3f,-.3f},{.2f,1.3f,-.3f}};
 bool valid[2]={true,true};TorsoState torso;
 for(int i=0;i<100;i++)assert(std::fabs(SolveTorso(torso,head,.5f,0,hands,valid,.014f))<1e-5f);
 for(float speed:{.3f,2.f})for(int mode=0;mode<4;mode++){
  torso={};bool tracked[2]={mode<3,mode<2};float old=0;
  for(int i=0;i<400;i++){
   float yaw=std::min(1.8f,i*.014f*speed);
   V gesture[2]={{std::sin(i*.1f),1.4f,-.1f},{.1f,1+std::cos(i*.2f)*.2f,-.3f}};
   float now=SolveTorso(torso,head,yaw,0,gesture,tracked,.014f);
   assert(std::fabs(Wrap(now-old))<=Pi*.0141f);old=now;
  }
  for(int i=0;i<100;i++)SolveTorso(torso,head,1.8f,0,hands,tracked,.014f);
  assert(std::fabs(Wrap(1.8f-torso.yaw))<.66f);
  float before=torso.yaw;for(int i=0;i<100;i++)SolveTorso(torso,head,before,0,hands,tracked,.014f);
  assert(std::fabs(torso.yaw-before)<1e-5f); // returning to torso centre
 }
 torso={};SolveTorso(torso,head,0,0,hands,valid,.014f);
 float snap=Pi/4;
 assert(std::fabs(SolveTorso(torso,head,snap,snap,hands,valid,.014f)-snap)<1e-5f);
 for(int i=0;i<100;i++)assert(std::fabs(SolveTorso(torso,head,snap,snap,hands,valid,.014f)-snap)<1e-5f);
 // Real adult controller workspace, not only a short authored extension.
 // Orient the measured palm offset along reach, then require precise tracking
 // through the calibrated limit; only beyond emergency reach may clamp.
 for(bool left:{false,true}){
  auto rig=Rig(left);ArmState history;float side=left?-1.f:1.f;
  R orientation=FrameRotation({side,0,0},{0,1,0},{0,0,-1},{0,1,0});
  float palmOffset=Length(rig.palm-rig.wrist);
  for(float distance:{.50f,.55f,.60f,.65f,rig.wristReach+palmOffset}){
   V target=rig.shoulder+V{0,0,-distance};
   auto p=SolveArm(rig,target,orientation,history,.014f);Check(rig,p);
   assert(p.error<2e-4f&&!p.clamped);assert(p.stretch<1.0001f);
   assert(std::fabs(p.armScale-rig.wristReach/(Length(rig.elbow-rig.shoulder)+Length(rig.wrist-rig.elbow)))<1e-6f);
  }
  auto justBeyond=SolveArm(rig,rig.shoulder+V{0,0,-(rig.wristReach+palmOffset+.01f)},orientation,history,.014f);
  Check(rig,justBeyond);assert(justBeyond.error<2e-4f&&!justBeyond.clamped);
  float scale=rig.wristReach/(Length(rig.elbow-rig.shoulder)+Length(rig.wrist-rig.elbow));
  auto extreme=SolveArm(rig,rig.shoulder+V{0,0,-(rig.wristReach+palmOffset+.12f)},orientation,history,.014f);
  Check(rig,extreme);assert(extreme.clamped&&extreme.stretch==1.03f);
  auto returned=SolveArm(rig,rig.shoulder+V{0,0,-.50f},orientation,history,.014f);
  assert(returned.stretch==1&&std::fabs(returned.armScale-scale)<1e-6f&&returned.error<2e-4f);
 }
 // Explicit deliberate calibration changes both sides identically and is
 // independent of any tracking history; invalid measurements use the default.
 assert(WristReach(-1)==DefaultWristReach);
 for(float measured:{.50f,.62f,.70f}){
  auto right=Rig(false),left=Rig(true);right.wristReach=left.wristReach=measured;
  ArmState rs,ls;V target=right.shoulder+V{.15f,-.1f,-.3f};
  auto rp=SolveArm(right,target,Identity(),rs,.014f);
  auto lp=SolveArm(left,Mirror(target),Identity(),ls,.014f);
  Check(right,rp);Check(left,lp);assert(Near(Mirror(rp.elbow),lp.elbow));
  assert(rp.normalReach==measured&&rp.armScale==lp.armScale);
 }
 // Runtime availability is now temporal and requires the canonical valid
 // grip even when tracked aim supplies same-controller tracking evidence.
 constexpr uint64_t validity=3,tracking=12;
 auto yes=LocationTracking(15,validity,tracking),inferred=LocationTracking(3,validity,tracking);
 PipboyTracking evidence;
 assert(evidence.Step(true,false,true,yes,yes,{},0));
 assert(evidence.source==TrackingSource::Grip);
 assert(evidence.Step(true,false,true,yes,inferred,yes,.1));
 assert(evidence.source==TrackingSource::AimEvidence);
 assert(evidence.Step(true,false,true,yes,inferred,{},.299));
 assert(evidence.source==TrackingSource::Grace);
 assert(!evidence.Step(true,false,true,yes,inferred,{},.301));
 assert(!evidence.Step(true,false,true,yes,inferred,{},.302));
 assert(!evidence.Step(true,false,true,yes,{},yes,.303));
 assert(evidence.Step(true,false,true,yes,yes,{},.4));
 assert(!evidence.Step(true,false,true,inferred,yes,yes,.41));
 assert(!evidence.Step(true,false,false,yes,yes,yes,.42));
 assert(!evidence.Step(true,true,true,yes,yes,yes,.43));
 assert(!evidence.Step(true,false,true,yes,inferred,{},.44));
 // Midpoint is symmetric, unit, and invariant to quaternion hemisphere.
 Q a{0,std::sin(.1f),0,std::cos(.1f)},b{0,-std::sin(.1f),0,std::cos(.1f)};
 auto centre=CentreOrientation(a,b),reverse=CentreOrientation(b,a);
 assert(std::fabs(centre.y)<1e-6f&&std::fabs(centre.w-1)<1e-6f);
 assert(std::fabs(reverse.y-centre.y)<1e-6f);
 b={-b.x,-b.y,-b.z,-b.w};centre=CentreOrientation(a,b);
 assert(std::fabs(centre.y)<1e-6f&&std::fabs(centre.w-1)<1e-6f);
 // Invalid inputs never overwrite continuity history or produce an active pose.
 assert(!SolveArm(r,{std::numeric_limits<float>::quiet_NaN(),0,0},Identity(),state,.014f).valid);
 // Production body-root mapping aligns all three eye coordinates and applies
 // locomotion yaw once to bones, controller targets, and authored mounts.
 V eyes{0,.162266f,-.0975711f},hmd{2,1.65f,3};
 for(float yaw:{-Pi,-Pi/2,0.f,Pi/4,Pi}){
  Delta root=BodyRoot(eyes,hmd,yaw);assert(Near(root.Point(eyes),hmd));
  for(float neckYaw:{-Pi/2,-Pi/3,-Pi/6,0.f,Pi/6,Pi/3,Pi/2}){
   auto neck=NeckPose({0,.03f,-.04f},neckYaw);
   auto posedRoot=PosedBodyRoot(eyes,hmd,yaw,neck);
   assert(Near(posedRoot.Point(neck.Point(eyes)),hmd,1e-6f));
  }
  V controller=root.Point(normal.palm);
  V local=Rotate(Transpose(root.rotation),controller-root.translation);
  assert(Near(local,normal.palm));
 }
 // A planted knee must keep bending forwards on both halves of a stride.
 // The bend-plane normal also controls the roll of the skinned boot and shin.
 const V hip{0,.9f,0},knee{0,.45f,-.04f},ankle{};
 for(float advance:{-.2f,0.f,.2f})for(float drop:{.12f,.4f,.6f}){
  const V target{0,drop,advance};
  const auto leg=SolvePlantedLeg(hip,knee,ankle,target,Identity());
  assert(leg.valid&&Near(leg.calf.Point(ankle),target));
  assert(Near(leg.thigh.Point(knee),leg.calf.Point(knee)));
  assert(leg.knee.z<(hip.z+target.z)*.5f);
  assert(Rotate(leg.thigh.rotation,{1,0,0}).x>.99f);
 }
 std::cout<<"VR body pose, lengths, symmetry, continuity, roll and torso tests passed\n";
}
