#pragma once
// Shared CPU rendering contract. No GLES, EGL, Vulkan or OpenXR dependency.
#include "quest-render-policy.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>
namespace fqrender {
using Handle=uint32_t;
inline bool nativeOnly=false;
inline bool synthesisOverlayDraw=false;
struct SynthesisOverlayScope {
    bool previous;
    explicit SynthesisOverlayScope(bool overlay):previous(synthesisOverlayDraw){synthesisOverlayDraw=overlay;}
    ~SynthesisOverlayScope(){synthesisOverlayDraw=previous;}
};
struct Capabilities {int textureSize=0,vertexAttributes=0,vertexTextures=0;};
inline Capabilities capabilities;
inline Handle nextHandle=1;
inline uint64_t driverCalls=0;
inline std::unordered_map<Handle,std::unordered_map<std::string,int>> uniformNames;
inline Handle Allocate(){return nextHandle++;}
inline int UniformLocation(Handle program,const char* name) {
    if(!program||!name)return -1;
    std::string key=name;int element=0;
    const auto bracket=key.find('[');
    if(bracket!=std::string::npos){element=std::stoi(key.substr(bracket+1));key.resize(bracket);}
    auto& names=uniformNames[program];auto found=names.find(key);
    if(found==names.end())found=names.emplace(key,int(names.size()*64)).first;
    return found->second+element;
}
struct DrawState {
    bool synthesisOverlay=false;
    bool depth=true,write=true,blend=false,cull=false,clockwise=false,offset=false;
    uint32_t depthFunc=0x0201,cullFace=0x0405,src=1,dst=0,srcAlpha=1,dstAlpha=0,equation=0x8006,equationAlpha=0x8006;
    float offsetUnits=0,offsetFactor=0;
    std::array<Handle,16> textures{},cubes{};
};
inline int detailTier=-1;
struct DetailScope {
    int previous;
    explicit DetailScope(int tier):previous(detailTier){detailTier=tier;}
    ~DetailScope(){detailTier=previous;}
};
inline bool distantShading=true;
inline float distantBlend=0.f;
struct DistantScope {
    float prior=distantBlend;
    explicit DistantScope(float blend){distantBlend=blend;}
    ~DistantScope(){distantBlend=prior;}
};
inline uint64_t actorMotionIdentity=0;
// Set only while recording a sampled main-scene scenery draw.
inline const questrender::Bounds* probeBounds=nullptr;
struct ProbeBoundsScope {
    const questrender::Bounds* previous=probeBounds;
    explicit ProbeBoundsScope(const questrender::Bounds* b){probeBounds=b;}
    ~ProbeBoundsScope(){probeBounds=previous;}
};
struct DrawCommand {
    float sceneryBlend=fqrender::distantBlend;
    bool hasProbeBounds=probeBounds!=nullptr;
    questrender::Bounds bounds=probeBounds?*probeBounds:questrender::Bounds{};
    uint64_t actorMotion=fqrender::actorMotionIdentity;
    int detailTier=fqrender::detailTier;
    Handle program=0,mesh=0;
    uint32_t topology=0,indexType=0;
    int first=0,count=0,instances=1;
    size_t indexOffset=0;
    DrawState state;
    std::vector<float> transforms;
};
using LocationLookup=int(*)(Handle,const char*);
inline LocationLookup locationLookup=nullptr;
}
