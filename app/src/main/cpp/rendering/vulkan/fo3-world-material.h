#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace fqvk {
// Same 16-byte slots as the generated std140 world block. These two spans
// deliberately exclude frame, weather, camera, transform and animation state.
struct WorldMaterial {
    using Slot = std::array<float,4>;
    struct Surface {
        Slot gloss, normalStrength, alpha, alphaTest, threshold;
        Slot unlit, pipGain, falloff, falloffParams, vertexColor, vertexAlpha;
        Slot specular, specularColor, environment, environmentScale, customMask;
        Slot emission, emissionScale, glow, external, externalColor;
    } surface;
    struct Script { Slot u,v; } script;

    template<class Object>
    static WorldMaterial From(const Object& o, bool preview, bool environmentPass, float pipGain) {
        auto rgb=[](const float* v)->Slot {return {v[0],v[1],v[2],0};};
        auto rgba=[](const float* v)->Slot {return {v[0],v[1],v[2],v[3]};};
        return {{
            {o.glossiness}, {float(o.realNormal)}, {o.materialAlpha},
            {float(o.alphaTest)}, {o.alphaThreshold}, {float(o.noLighting||preview)},
            {pipGain}, {float(o.noLightingFalloff)}, rgba(o.noLightingFalloffParams),
            {float(o.useVertexColor && !o.q2024TerrainLod && !preview)},
            {float(o.useVertexAlpha && !o.q2024TerrainLod)},
            {float(o.specularEnabled)}, rgb(o.specularColor), {float(environmentPass)},
            {o.environmentMapScaleQ2050}, {float(o.realEnvironmentMask)},
            rgb(o.emissiveColor), {o.emissiveMult}, {float(o.realGlow)},
            {float(o.externalEmittanceEnabledQ1380)}, rgb(o.externalEmittanceColorQ1380)
        }, {rgba(o.scriptDiffuseRows[0]),rgba(o.scriptDiffuseRows[1])}};
    }
    // Compare against the actual uniform image. Script and special-pass
    // writes through the scalar API may have modified it between draws.
    bool Apply(uint8_t* dstSurface,uint8_t* dstScript) const {
        bool changed=false;
        if(std::memcmp(dstSurface,&surface,sizeof(surface))) {
            std::memcpy(dstSurface,&surface,sizeof(surface));
            changed=true;
        }
        if(std::memcmp(dstScript,&script,sizeof(script))) {
            std::memcpy(dstScript,&script,sizeof(script));
            changed=true;
        }
        return changed;
    }
};
static_assert(sizeof(WorldMaterial::Surface)==21*16 && sizeof(WorldMaterial::Script)==2*16);
}
