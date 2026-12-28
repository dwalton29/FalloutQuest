#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace fqdetail {
enum class Family : unsigned { Scenery, Terrain, Actor };
enum class ActorPart : unsigned { Body, Head, Cutout, Other, None };
struct Range { uint32_t first=0, count=0; };
struct Levels {
    std::array<Range,3> ranges{};
    Range exact{};
    std::vector<uint32_t> indices;
    Family family=Family::Scenery;
    ActorPart actorPart=ActorPart::None;
};

// A full-detail wall can lose triangles to simplification. Only use a
// triangle for occlusion if every generated level retains its winding.
inline bool RetainedTriangle(const Levels& levels,const std::vector<uint32_t>& source,
                             size_t first,bool expanded){
    if(first>=source.size()||source.size()-first<3)return false;
    for(const auto range:levels.ranges){
        if(!range.count)continue;
        if(range.first>levels.indices.size()||range.count>levels.indices.size()-range.first||range.count%3)return false;
        bool found=false;
        for(size_t i=range.first;i<size_t(range.first)+range.count;i+=3){
            auto at=[&](size_t k){
                const auto v=levels.indices[i+k];
                return expanded?(v<source.size()?source[v]:UINT32_MAX):v;
            };
            const auto a=at(0),b=at(1),c=at(2);
            const auto u=source[first],v=source[first+1],w=source[first+2];
            if((a==u&&b==v&&c==w)||(a==v&&b==w&&c==u)||(a==w&&b==u&&c==v)){found=true;break;}
        }
        if(!found)return false;
    }
    return true;
}

// The pose buffer is shared by colour, velocity and future LOD transitions.
// Compute the union once at mesh registration. Preserve original slot numbers,
// including splits at seams. No exact index range means a dense fallback.
inline std::vector<uint32_t> PoseSlots(const Levels& levels,uint32_t vertices) {
    if(levels.actorPart!=ActorPart::Body || !vertices || vertices>0x1000000u ||
       levels.exact.count!=vertices || levels.indices.size()<vertices)return {};
    std::vector<unsigned char> seen(vertices);
    auto include=[&](Range r){
        if(!r.count)return true;
        if(r.first>levels.indices.size() || r.count>levels.indices.size()-r.first)return false;
        for(size_t i=r.first;i<size_t(r.first)+r.count;++i){
            const auto v=levels.indices[i];
            if(v>=vertices)return false;
            seen[v]=1;
        }
        return true;
    };
    if(!include(levels.exact))return {};
    for(const auto& range:levels.ranges)if(!include(range))return {};
    std::vector<uint32_t> slots;
    for(uint32_t i=0;i<vertices;++i)if(seen[i])slots.push_back(i);
    if(slots.size()*8>size_t(vertices)*7)return {};
    return slots;
}

// Reuse full-detail actor corners only when both the NIF source vertex
// (skin/morph identity) and all submitted vertex attributes match.
void AppendExactActorIndices(Levels&,const std::vector<float>&,const std::vector<uint32_t>&);

// Distance to the nearest point, including the case where the viewer is inside.
inline float Distance(const float* eye, float x0,float x1,float y0,float y1,float z0,float z1) {
    const float lo[]{x0,y0,z0},hi[]{x1,y1,z1};
    float squared=0;
    for(unsigned axis=0;axis<3;++axis) {
        if(!std::isfinite(eye[axis])||!std::isfinite(lo[axis])||!std::isfinite(hi[axis])||lo[axis]>hi[axis])return -1;
        const float d=std::max({lo[axis]-eye[axis],0.f,eye[axis]-hi[axis]});
        squared+=d*d;
    }
    return std::sqrt(squared);
}
inline int Tier(float distance,int previous) {
    if(!std::isfinite(distance)||distance<0)return -1;
    if(distance>=(previous==2?55.f:60.f))return 2;
    if(distance>=(previous>=1?11.f:12.f))return 1;
    return 0;
}

// Use the nearest actor bound for both eyes. Hysteresis avoids repeated mesh
// switches when the player stands near a distance threshold.
inline int DistantActorTier(float distance,int previous) {
    if (!std::isfinite(distance) || distance<0) return -1;
    if (distance >= (previous==2 ? 27.f : 30.f)) return 2;
    if (distance >= (previous>=1 ? 11.f : 12.f)) return 1;
    return -1;
}

// sourceCorners maps each expanded NIF triangle corner to its original NIF vertex.
// The generated indices always address the existing GPU position and skin streams.
Levels Build(Family family,const float* vertices,size_t count,size_t stride,
             const std::vector<uint32_t>& sourceCorners,bool expanded,
             const std::vector<uint16_t>* bones=nullptr,const std::vector<float>* weights=nullptr,bool distantActor=false);
}
