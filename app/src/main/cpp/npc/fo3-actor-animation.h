#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace fo3anim {
using Matrix =
    std::array<float, 16>; // column-major affine, game/NIF coordinates
struct Transform {
  std::array<float, 3> translation{0, 0, 0};
  std::array<float, 4> rotation{1, 0, 0, 0}; // Gamebryo quaternion: w,x,y,z
  float scale = 1;
};
struct Bone {
  std::string name;
  int parent = -1;
  Transform bind;
  bool visible=true;
  bool collisionOwner=false;
  int billboardMode=-1; // NiBillboardNode mode, or an ordinary transform node.
};
struct Skeleton {
  std::vector<Bone> bones;
  std::vector<Matrix> bindGlobal, inverseBind;
};
struct Key {
  float time = 0;
  std::array<float, 4> value{}, forward{}, backward{};
};
struct Channel {
  uint32_t interpolation = 1;
  int dimensions = 0;
  std::vector<Key> keys;
  std::vector<float> controls; // expanded signed-short or float control points
};
// Resolve Tension/Bias/Continuity keys into cubic control points at load.
void PrepareTcbKeys(Channel&,const std::vector<std::array<float,3>>&,bool quaternion);
struct Track {
  std::string bone;
  uint8_t priority = 0; // NiControllerSequence controlled-block priority.
  Transform base;
  bool hasTranslation = false, hasRotation = false, hasScale = false;
  float start = 0, stop = 0;
  Channel translation, rotation, scale;
  std::array<Channel, 3> xyzRotation;
};
enum class PropertyKind { Visibility, Alpha, Emissive, Specular,EmitterRate,EmitterActive,DiffuseOffsetU,DiffuseOffsetV,DiffuseScaleU,DiffuseScaleV,DiffuseRotation,EmissiveMultiplier };
struct DiffuseTransform {
  std::array<float,2> offset{}, scale{1,1}, center{};
  float rotation=0;
  uint32_t method=1;
  void ShaderRows(float (&rows)[2][4]) const;
};
struct PropertyTrack {
  DiffuseTransform diffuse;
  std::string bone;
  PropertyKind kind=PropertyKind::Visibility;
  std::array<float,4> base{};
  Channel values;
};
struct PropertyValue {int bone=-1;PropertyKind kind=PropertyKind::Visibility;std::array<float,4> value{}; DiffuseTransform diffuse;};
struct TextKey {
  float time = 0;
  std::string text;
};
// Direct NiTimeControllers have independent periods even on the same shape.
struct ControllerClock {
  float frequency=1, phase=0, start=0, stop=0;
  float LoopTime(double elapsed) const;
};
struct Clip {
  std::string name, accumulationRoot;
  float start = 0, stop = 0, frequency = 1;
  float weight = 1; // Authored NiControllerSequence weight.
  uint32_t cycle = 0;
  std::vector<Track> tracks;
  std::vector<PropertyTrack> properties;
  std::vector<TextKey> textKeys;
  std::vector<ControllerClock> transformClocks, propertyClocks;
  bool DirectControllers() const {return !transformClocks.empty()||!propertyClocks.empty();}
  size_t compressedTracks = 0, ignoredControllers = 0;
};
// A response sequence that authors the accumulation root owns actor motion
// until that sequence finishes. Gesture-only responses do not block locomotion.
inline bool ControlsAccumulationRoot(const Clip& clip){
  if(clip.accumulationRoot.empty())return false;
  for(const auto& track:clip.tracks)if(track.bone==clip.accumulationRoot&&(track.hasTranslation||track.hasRotation))return true;
  return false;
}
struct SampleTimings { double clipUs=0,skeletonUs=0; };
struct Pose {
  const Skeleton* boundSkeleton=nullptr;
  const Clip* boundClip=nullptr;
  int accumulation=-1;
  std::string accumulationRoot;
  std::vector<Transform> local;
  std::vector<Matrix> global, delta;
  std::vector<int> trackBones,propertyBones;
  std::vector<PropertyValue> properties;
  std::vector<uint8_t> evaluated;
  std::vector<uint8_t> priorities, channels;
};
void DiffuseRowsForBone(const Pose&,int bone,float (&rows)[2][4]);
Matrix Identity();
Matrix Multiply(const Matrix &a, const Matrix &b);
Matrix ToMatrix(const Transform &t);
bool Inverse(const Matrix &a, Matrix &inverse);
std::array<float, 4> QuaternionFromMatrix(const float *rowMajor);
std::array<float, 3> Point(const Matrix &m, const std::array<float, 3> &p,
                           bool direction = false);
bool FinalizeSkeleton(Skeleton &skeleton);
// Compose independently authored upper/lower pose branches. Root/world motion
// stays with navigation; the source skeleton supplies the branch topology.
bool OverlayBranch(const Skeleton&,Pose& base,const Pose& overlay,int branch);
Transform MixTransform(const Transform&,const Transform&,float weight);
// Only authored channels participate; lower-priority weapon leg tracks cannot
// replace locomotion. Equal-priority tie order is an explicit Quest policy.
bool OverlayPriority(const Skeleton&,Pose& base,const Clip&,const Pose& overlay,float weight=1);
bool ApplyAimDelta(Pose& weapon,const Pose& neutral,const Pose& direction,float weight);
int FindBone(const Skeleton &skeleton, const std::string &name);
void BindClip(const Skeleton &skeleton, const Clip &clip, Pose &pose);
enum class RootPolicy { Locomotion, Furniture, SeatedAnchor };
enum class Playback { Sequence, Clamp };
// Absolute sequence sampling; actor root motion is not applied to world
// placement.
bool Sample(const Skeleton &skeleton, const Clip &clip, double elapsed,
            Pose &pose, SampleTimings* timings=nullptr, RootPolicy rootPolicy=RootPolicy::Locomotion,
            const Transform* retainedRoot=nullptr, Playback playback=Playback::Sequence);
// Rebuild after local animation blending; one canonical skeleton composition.
bool ComposePose(const Skeleton&,Pose&);
void LookYaw(const Skeleton&,Pose&,int bone,float radians);
bool DecodeSkeleton(const std::vector<uint8_t> &bytes, Skeleton &out);
// Static model AVObject hierarchy, including geometry block mapping. Unlike
// DecodeUiAnimation, no embedded controller sequence is required or evaluated.
bool DecodeModelHierarchy(const std::vector<uint8_t> &bytes, Skeleton &out,
                          std::vector<int> &blockBones);
bool DecodeClip(const std::vector<uint8_t> &bytes, Clip &out);
// UI NIFs embed multiple sequences and animate an AVObject hierarchy, including
// geometry. blockBones maps original NIF block IDs to that hierarchy.
// World objects also retain visibility, material and emitter controller channels.
bool DecodeObjectAnimation(const std::vector<uint8_t>&, Skeleton&,std::vector<int>&,std::vector<Clip>&,bool allowOptionalEffects=false);
bool DecodeUiAnimation(const std::vector<uint8_t> &bytes, Skeleton &hierarchy,
                       std::vector<int> &blockBones, std::vector<Clip> &clips);
} // namespace fo3anim
