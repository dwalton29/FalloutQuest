#pragma once
#include "geometry-detail.h"
#include "quest-render-policy.h"

namespace fqdetail {
// Metres to the closest point on the placement. Fade to the cheaper lighting
// model before switching pipelines. The same result serves both eyes.
inline float DistantBlend(const questrender::Bounds& bounds, const float* head,
                          const float* lights, int count) {
    auto distance=[&](const float* point){
        return Distance(point,bounds.minX,bounds.maxX,bounds.minY,bounds.maxY,bounds.minZ,bounds.maxZ);
    };
    const float nearest=distance(head);
    if(!std::isfinite(nearest) || nearest<=64.f || count<0 || count>8 || (count && !lights))return 0.f;
    float t=std::min(1.f,(nearest-64.f)/16.f);
    // Keep full shading anywhere an active point light can contribute.
    // Ease back to full detail before a moving light reaches the box.
    for(int i=0;i<count;++i) {
        const float* light=lights+4*i;
        const float d=distance(light), radius=light[3];
        if(!std::isfinite(d)||!std::isfinite(radius)||radius<0.f||d<=radius+0.01f)return 0.f;
        t=std::min(t,(d-radius-0.01f)/8.f);
    }
    return t*t*(3.f-2.f*t);
}

template<class Object>
inline bool DistantStatic(const Object& o) {
    return !o.alphaBlend && !o.decalQ1170 && o.zBufferTestQ1200 && o.zBufferWriteQ1200 &&
        !o.q2024TerrainLod && !o.noLighting && !o.noLightingFalloff && !o.environmentEnabledQ2050 &&
        !o.scriptAnimated && !o.q2400SwingDoor && !o.q220LooseObject && !o.physicalWeapon &&
        !o.q230NpcActor && !o.q210PlayerBody && !o.skinMode && !o.pipScreen && !o.geneScreen &&
        (o.q1990NativeLod || o.baseRecordType=="STAT" || o.baseRecordType=="SCOL" || o.baseRecordType=="TREE");
}
}
