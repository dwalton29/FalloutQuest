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
