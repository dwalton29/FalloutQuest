#include "rendering/fo3-visual-admission.h"
#include "../../app/src/main/cpp/rendering/mesh/fo3-static-nif.cpp"
#include "world/interaction/fo3-door-nif-animation.h"
#include "world/interaction/fo3-door-activation.h"
#include "audio/fo3-animation-sounds.h"
#include <cassert>
#include <fstream>
#include <iostream>
static std::vector<uint8_t> overrideBytes;
bool LoadFalloutMeshFile(const std::string& path,std::vector<uint8_t>& bytes,std::string* resolved){if(!overrideBytes.empty()){bytes=overrideBytes;return true;}std::ifstream file(path,std::ios::binary);bytes.assign(std::istreambuf_iterator<char>(file),{});if(resolved)*resolved=path;return !bytes.empty();}
// Synthetic graph tests exercise admission without shipping original NIF bytes.
static void VisibilityAdmissionTests(){
 auto u32=[](std::vector<uint8_t>& b,uint32_t n){for(int i=0;i<4;++i)b.push_back(uint8_t(n>>(8*i)));};
 auto base=[&](bool hidden){std::vector<uint8_t> b;u32(b,INVALID_REF);u32(b,0);u32(b,INVALID_REF);
   u32(b,hidden?1:0);for(int i=0;i<13;++i)u32(b,0);u32(b,0);u32(b,INVALID_REF);return b;};
 auto node=[&](bool hidden,bool sw,uint32_t active){auto b=base(hidden);u32(b,2);u32(b,1);u32(b,2);u32(b,0);
   if(sw){b.push_back(0);b.push_back(0);u32(b,active);}return b;};
 auto check=[&](bool hidden,bool sw,uint32_t active,bool includeHidden,size_t expected){
   NifHeader h;h.userVersion=11;h.bsVersion=34;h.numBlocks=3;h.blockTypes={sw?"NiSwitchNode":"NiNode","NiTriShape"};h.blockTypeIndices={0,1,1};
   std::vector<uint8_t> bytes;for(const auto& b:{node(hidden,sw,active),base(false),base(false)}){h.blockOffsets.push_back(bytes.size());h.blockSizes.push_back(b.size());bytes.insert(bytes.end(),b.begin(),b.end());}
   std::vector<uint8_t> selected;Q970SceneStats stats;assert(Q970BuildRenderableSet(bytes,h,selected,stats,includeHidden));
   assert(stats.selectedShapes==expected&&!stats.fallbackAll);
 };
 check(true,false,0,false,0);check(false,true,INVALID_REF,false,0);
 check(false,true,0,false,1);check(false,true,1,false,1);
 check(true,false,0,true,2);check(false,true,0,true,1);check(false,true,INVALID_REF,true,0);
 // BSX editor markers must stay hidden even when animated visibility opts
 // into hidden geometry. Activation can explicitly request the authored proxy.
 for(bool flagged:{false,true})for(bool includeHidden:{false,true})for(bool includeEditor:{false,true}){
   NifHeader h;h.userVersion=11;h.bsVersion=34;h.numBlocks=5;h.strings={"Scene Root","EditorMarker","BSX"};h.blockTypes={"NiNode","NiTriShape","BSXFlags"};h.blockTypeIndices={0,0,1,1,2};
   auto root=node(false,false,0);root[4]=1;root.insert(root.begin()+8,{4,0,0,0});
   auto editor=base(false);editor[0]=1;editor[1]=editor[2]=editor[3]=0;u32(editor,1);u32(editor,3);u32(editor,0);
   auto flags=std::vector<uint8_t>{};u32(flags,2);u32(flags,flagged?32:0);
   std::vector<uint8_t> bytes;for(const auto& b:{root,editor,base(false),base(false),flags}){h.blockOffsets.push_back(bytes.size());h.blockSizes.push_back(b.size());bytes.insert(bytes.end(),b.begin(),b.end());}
   std::vector<uint8_t> selected;Q970SceneStats stats;assert(Q970BuildRenderableSet(bytes,h,selected,stats,includeHidden,includeEditor));
   assert(stats.selectedShapes==((flagged&&!includeEditor)?1u:2u)&&!stats.fallbackAll);
 }
 assert(Fo3IsTriggerHelperModel("Triggers\\TrigActorBox03.NIF"));
 assert(Fo3IsTriggerHelperModel("TRIGGERS/TrigActorBox03.nif"));
 assert(!Fo3IsTriggerHelperModel("Architecture\\Wasteland\\SuperDuperMart01.NIF"));
}
int main(int argc,char** argv){
  VisibilityAdmissionTests();
  if(argc==3&&std::string(argv[1])=="--gear-door"){
    std::vector<uint8_t> bytes;assert(LoadFalloutMeshFile(argv[2],bytes,nullptr));
    fo3dooranim::Asset a;fo3anim::Skeleton h;std::vector<int> blocks;std::vector<fo3anim::Clip> clips;
    assert(fo3anim::DecodeObjectAnimation(bytes,h,blocks,clips,true));
    assert(fo3dooranim::Configure(std::move(h),std::move(blocks),std::move(clips),a,true));
    for(bool opening:{true,false}){
      fo3anim::Pose start,mid,end;double duration=fo3dooranim::Duration(a,opening);
      assert(duration>0 && fo3dooranim::Sample(a,opening,0,start) &&
             fo3dooranim::Sample(a,opening,duration*.5,mid) && fo3dooranim::Sample(a,opening,duration,end));
      assert(start.delta!=mid.delta && mid.delta!=end.delta);
      std::cout<<fo3dooranim::Sequence(a,opening)->name<<" duration "<<duration<<" seconds\n";
    }
    return 0;
  }
  if(argc==3&&std::string(argv[1])=="--secret-door"){
    std::vector<uint8_t> bytes;assert(LoadFalloutMeshFile(argv[2],bytes,nullptr));
    fo3anim::Skeleton hierarchy;std::vector<int> blocks;std::vector<fo3anim::Clip> clips;
    assert(fo3anim::DecodeUiAnimation(bytes,hierarchy,blocks,clips));
    fo3dooranim::Asset door;assert(fo3dooranim::Configure(std::move(hierarchy),std::move(blocks),std::move(clips),door,true));
    fo3anim::Pose closed,middle,open;
    const auto duration=fo3dooranim::Duration(door,true);assert(duration>2.6&&duration<2.7);
    assert(fo3dooranim::Sample(door,true,0,closed)&&fo3dooranim::Sample(door,true,duration*.5,middle)&&fo3dooranim::Sample(door,true,duration,open));
    const auto& clip=*fo3dooranim::Sequence(door,true);assert(clip.tracks.size()==1);
    const auto bone=fo3anim::FindBone(door.hierarchy,clip.tracks.front().bone);assert(bone>=0);
    assert(closed.delta[bone]!=middle.delta[bone]&&middle.delta[bone]!=open.delta[bone]);
    std::cout<<"Original tunnel secret door: authored Open/Close decode and intermediate/final node motion passed\n";return 0;
  }
  fo3pipdata::Definitions audio;
  audio.formNames["originaldoor"]=42;audio.sounds[42]="sound/original.wav";
  assert(fo3animsound::Resolve(audio,"sound: OriginalDoor SoundNodeMainDoor")==42);
  assert(fo3animsound::Resolve(audio,"OriginalDoor")==42);
  assert(!fo3animsound::Resolve(audio,"sound: OriginalDoor unsupported argument"));

  if(argc==3&&std::string(argv[1])=="--doors"){
    const std::string root=argv[2];std::vector<Fo3StaticNifMesh> visible,proxy;
    const auto generic=root+"/gendoor01.nif";
    assert(LoadFo3StaticNifMeshes(generic,visible,false,true,true));
    assert(LoadFo3StaticNifMeshes(generic,proxy,false,true,true,true));
    assert(visible.size()==1&&proxy.size()==2);
    for(const auto& name:{"gendoor01.nif","bld12door01.nif","metroentrancedoor01.nif","metrotunneltransdoorload01.nif","gnrbuildingdoor01.nif"}){
      assert(LoadFo3StaticNifMeshes(root+"/"+name,proxy,false,true,true,true));
      assert(fo3doorpick::FromShapes(proxy).valid);
    }
    std::cout<<"Original generic door editor branch hidden; ruined/metro/GNR activation geometry retained\n";return 0;
  }
  if(argc==3&&std::string(argv[1])=="--cake"){
    const std::string root=argv[2];std::vector<uint8_t> bytes;
    assert(LoadFalloutMeshFile(root+"/birthdaycake01fx.nif",bytes,nullptr));
    fo3anim::Skeleton hierarchy;std::vector<int> blocks;std::vector<fo3anim::Clip> clips;
    assert(!fo3anim::DecodeObjectAnimation(bytes,hierarchy,blocks,clips));
    assert(fo3anim::DecodeObjectAnimation(bytes,hierarchy,blocks,clips,true)&&clips.size()==1);
    const auto& clip=clips.front();assert(clip.name=="Forward"&&clip.cycle==2);
    fo3anim::Pose start,end;assert(fo3anim::Sample(hierarchy,clip,0,start));
    assert(fo3anim::Sample(hierarchy,clip,(clip.stop-clip.start)/clip.frequency,end));
    assert(start.global!=end.global);
    const auto visible=std::find_if(clip.properties.begin(),clip.properties.end(),[](const auto& track){
      return track.kind==fo3anim::PropertyKind::Visibility&&track.values.keys.size()>1;
    });
    assert(visible!=clip.properties.end());
    std::vector<Fo3StaticNifMesh> meshes;
    assert(LoadFo3StaticNifMeshes(root+"/birthdaycake01fx.nif",meshes,false,false,true)&&meshes.size()>1);
    assert(LoadFalloutMeshFile(root+"/specialidle_cutcake.kf",bytes,nullptr));
    fo3anim::Clip cutting;assert(fo3anim::DecodeClip(bytes,cutting)&&!cutting.tracks.empty()&&cutting.stop>cutting.start);
    std::cout<<"Original cake rigid transforms and visibility, plus Andy's cutting KF, decode and sample\n";
    return 0;
  }
  if(argc==3&&std::string(argv[1])=="--escape-doors"){
    const std::string root=argv[2];
    const std::pair<const char*,const char*> doors[]={
      {"vrmoverseerdesk01.nif","FloorChunk"},{"vgeardoor01.nif","VGearDoor01b"}
    };
    for(const auto& [model,node]:doors){
      const auto path=root+"/"+model;std::vector<uint8_t> bytes;
      assert(LoadFalloutMeshFile(path,bytes,nullptr));
      fo3anim::Skeleton hierarchy;std::vector<int> blocks;std::vector<fo3anim::Clip> clips;
      assert(fo3anim::DecodeObjectAnimation(bytes,hierarchy,blocks,clips,true));
      fo3dooranim::Asset door;
      assert(fo3dooranim::Configure(std::move(hierarchy),std::move(blocks),std::move(clips),door,true));
      fo3anim::Pose open,closed;
      assert(fo3dooranim::Sample(door,true,fo3dooranim::Duration(door,true),open));
      assert(fo3dooranim::Sample(door,false,fo3dooranim::Duration(door,false),closed));
      const auto bone=fo3anim::FindBone(door.hierarchy,node);
      assert(bone>=0&&open.delta[bone]!=closed.delta[bone]);
    }
    std::cout<<"Original desk and vault gear motion passed\n";
    return 0;
  }
  if(argc==3&&std::string(argv[1])=="--vault"){
    const std::string root=argv[2];
    std::vector<uint8_t> bytes;
    assert(LoadFalloutMeshFile(root+"/vdoorsliding01.nif",bytes,nullptr));
    fo3anim::Skeleton hierarchy;std::vector<int> blocks;std::vector<fo3anim::Clip> clips;
    assert(fo3anim::DecodeUiAnimation(bytes,hierarchy,blocks,clips));
    fo3dooranim::Asset door;
    assert(fo3dooranim::Configure(std::move(hierarchy),std::move(blocks),std::move(clips),door,true));
    fo3anim::Pose open,closed;
    assert(fo3dooranim::Sample(door,true,fo3dooranim::Duration(door,true),open));
    assert(fo3dooranim::Sample(door,false,fo3dooranim::Duration(door,false),closed));
    const auto top=fo3anim::FindBone(door.hierarchy,"VDoorTop01");
    const auto bottom=fo3anim::FindBone(door.hierarchy,"VDoorBottom01");
    assert(top>=0&&bottom>=0&&open.delta[top][14]>0&&open.delta[bottom][14]<0);
    assert(std::abs(closed.delta[top][14])<.01f&&std::abs(closed.delta[bottom][14])<.01f);
    assert(LoadFalloutMeshFile(root+"/vdoor01.nif",bytes,nullptr));
    fo3anim::Skeleton hingedHierarchy;std::vector<int> hingedBlocks;std::vector<fo3anim::Clip> hingedClips;
    assert(fo3anim::DecodeUiAnimation(bytes,hingedHierarchy,hingedBlocks,hingedClips));
    fo3dooranim::Asset hinged;
    assert(fo3dooranim::Configure(std::move(hingedHierarchy),std::move(hingedBlocks),std::move(hingedClips),hinged,true));
    const auto* opening=fo3dooranim::Sequence(hinged,true);
    assert(opening&&opening->tracks.size()==13);
    assert(std::any_of(opening->tracks.begin(),opening->tracks.end(),[](const auto& track){return track.rotation.interpolation==3;}));
    fo3anim::Pose hingeStart,hingeMiddle,hingeEnd;
    const auto duration=fo3dooranim::Duration(hinged,true);
    assert(fo3dooranim::Sample(hinged,true,0,hingeStart));
    assert(fo3dooranim::Sample(hinged,true,duration*.5,hingeMiddle));
    assert(fo3dooranim::Sample(hinged,true,duration,hingeEnd));
    const auto hinge=fo3anim::FindBone(hinged.hierarchy,"VDoorHinge02");
    assert(hinge>=0&&hingeStart.global[hinge]!=hingeMiddle.global[hinge]&&
           hingeStart.global[hinge]!=hingeEnd.global[hinge]);
    std::vector<Fo3StaticNifMesh> parts;
    for(const auto& model:{"pipboyarmnpc.nif","pipboyarmfemalenpc.nif"}){
        assert(LoadFo3StaticNifMeshes(root+"/"+model,parts));
        assert(!parts.empty());
        for(const auto& mesh:parts)assert(!mesh.skinned&&mesh.attachmentBone=="Bip01 L ForeTwist");
    }
    for(const auto& model:{"vaultsuitboy.nif","vaultsuitgirl.nif"}){
        assert(LoadFo3StaticNifMeshes(root+"/"+model,parts));
        bool on=false,off=false;
        for(const auto& mesh:parts){on|=mesh.shapeName=="pipboyon";off|=mesh.shapeName=="pipboyoff";}
        assert(on&&off);
    }
    assert(LoadFo3StaticNifMeshes(root+"/hairchildf03.nif",parts)&&parts.size()==2);
    assert(LoadFo3StaticNifMeshes(root+"/teethlowerhumanchild.nif",parts));
    assert(!parts.empty()&&parts.front().attachmentBone=="Bip01 Head");
    std::cout<<"Original Vault sliding panels, sleeve variants and rigid attachments passed\n";
    return 0;
  }
  using namespace fo3anim;
  Skeleton s;Bone root;root.name="root";s.bones.push_back(root);assert(FinalizeSkeleton(s));
  Clip c;c.stop=2;c.cycle=2;PropertyTrack property;property.bone="root";property.kind=PropertyKind::Visibility;
  property.base[0]=0;property.values.dimensions=1;property.values.keys={{0,{0,0,0,0},{},{}},{1,{1,0,0,0},{},{}}};c.properties.push_back(property);
  Pose p;assert(Sample(s,c,.99,p)&&p.properties[0].value[0]==0);assert(Sample(s,c,1,p)&&p.properties[0].value[0]==1);
  c.properties[0].kind=PropertyKind::Alpha;c.properties[0].values.interpolation=1;
  assert(Sample(s,c,.5,p)&&std::abs(p.properties[0].value[0]-.5)<1e-5);
  // Optional integration with the unmodified original multi-controller NIF.
  if(argc>1){std::ifstream file(argv[1],std::ios::binary);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});
    std::vector<int> mapping;std::vector<Clip> clips;assert(DecodeObjectAnimation(bytes,s,mapping,clips));
    const Clip *opening=nullptr,*idle=nullptr;for(const auto& clip:clips){assert(!clip.ignoredControllers);if(clip.name=="Forward")opening=&clip;if(clip.name=="Left")idle=&clip;}
    assert(opening&&idle&&opening->cycle==2&&idle->cycle==0&&opening->stop-opening->start==15);
    Pose first,middle,last,settled;assert(Sample(s,*opening,0,first)&&Sample(s,*opening,7.5,middle)&&Sample(s,*opening,15,last)&&Sample(s,*idle,0,settled));
    size_t moved=0;for(size_t i=0;i<first.global.size();++i){if(first.global[i]!=last.global[i])++moved;}
    assert(moved>5);bool vis=false,alpha=false,emissive=false,emitter=false;
    for(const auto& channel:opening->properties){vis|=channel.kind==PropertyKind::Visibility;alpha|=channel.kind==PropertyKind::Alpha;emissive|=channel.kind==PropertyKind::Emissive;emitter|=channel.kind==PropertyKind::EmitterActive;}
    assert(vis&&alpha&&emissive&&emitter);
    std::vector<Fo3StaticNifMesh> ordinary,animated;
    assert(LoadFo3StaticNifMeshes(argv[1],ordinary,false,true));
    assert(LoadFo3StaticNifMeshes(argv[1],animated,false,true,true));
    assert(animated.size()>=ordinary.size());
    // Perturb one shape's hidden flag in memory to verify the static loader
    // retains a resource that a later visibility controller may reveal.
    NifHeader header;assert(ParseHeader(bytes,header));const auto block=ordinary.front().shapeBlock;
    Cursor objectNet(BlockData(bytes,header,block),header.blockSizes[block]);assert(ParseObjectNetPrefix(objectNet));
    overrideBytes=bytes;overrideBytes[header.blockOffsets[block]+objectNet.offset()]|=1;
    assert(LoadFo3StaticNifMeshes(argv[1],ordinary,false,true));
    assert(LoadFo3StaticNifMeshes(argv[1],animated,false,true,true));
    assert(animated.size()>ordinary.size());overrideBytes.clear();
    assert(!DecodeUiAnimation(bytes,s,mapping,clips)); // UI adapters remain strict.
    std::cout<<"Original world NIF transform/material/visibility/emitter channels passed\n";
  }
  std::cout<<"World controller sampling passed\n";
}
