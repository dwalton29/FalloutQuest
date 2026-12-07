#pragma once
#include "conservative-occlusion.h"
#include <vector>

namespace fqprobe {
struct Candidate {
    fo3occ::Rect eyes[2];
    uint64_t corners=0;
    bool projected=false;
};

// Every tile includes every sample in its rectangle, including uncovered pixels.
// Extending the query to whole tiles may lose opportunities around silhouettes.
template<class Frame>
void Measure(const float* depth,unsigned w,unsigned h,const std::vector<Candidate>& candidates,Frame& frame){
    constexpr unsigned tile=8;
    const unsigned cols=(w+tile-1)/tile,rows=(h+tile-1)/tile;
    const size_t stride=size_t(cols)*rows;
    std::vector<float> farthest(stride*2,0.f);
    for(unsigned eye=0;eye<2;++eye)
        for(unsigned y=0;y<h;++y)
            for(unsigned x=0;x<w;++x){
                const float z=depth[(size_t(eye)*h+y)*w+x];
                auto& maximum=farthest[eye*stride+size_t(y/tile)*cols+x/tile];
                maximum=std::max(maximum,z>=0.f&&z<=1.f?z:1.f);
            }
    frame.depthProbeSample=1;
    for(const auto& c:candidates){
        ++frame.depthProbeDraws;frame.depthProbeCorners+=c.corners;
        if(!c.projected)continue;
        ++frame.depthProbeProjected;
        bool hidden=true;
        for(unsigned eye=0;eye<2&&hidden;++eye){
            const auto& r=c.eyes[eye];
            // World shaders invert clip Y and map OpenGL depth to [0,1].
            auto pixel=[](float t,unsigned extent,int pad){
                return unsigned(std::clamp(int(std::floor(t*extent))+pad,0,int(extent)-1));
            };
            const auto left=pixel((1+r.left)*.5f,w,-1)/tile,right=pixel((1+r.right)*.5f,w,1)/tile;
            const auto top=pixel((1-r.top)*.5f,h,-1)/tile,bottom=pixel((1-r.bottom)*.5f,h,1)/tile;
            const float limit=(1+r.nearZ)*.5f-.000005f;
            for(unsigned y=top;y<=bottom&&hidden;++y)
                for(unsigned x=left;x<=right;++x)
                    if(farthest[eye*stride+y*cols+x]>=limit){hidden=false;break;}
        }
        if(hidden){++frame.depthProbeHidden;frame.depthProbeHiddenCorners+=c.corners;}
    }
}
}
