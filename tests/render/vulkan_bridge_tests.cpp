#define FQ_ENABLE_VULKAN 1
#include "rendering/gl-state-cache.h"
#include <cassert>
#include <limits>
#include "rendering/distant-shading.h"
static void TestDistantShading() {
    const float head[3]{};
    questrender::Bounds b{64,200,-5,5,-5,5};
    using fqdetail::DistantBlend;
    assert(DistantBlend(b,head,nullptr,0)==0.f);
    b.minX=72;assert(DistantBlend(b,head,nullptr,0)==.5f);
    b.minX=80;assert(DistantBlend(b,head,nullptr,0)==1.f);
    float lights[]{0,0,0,1,70,0,0,10};
    assert(DistantBlend(b,head,lights,2)==0.f);
    lights[4]=66;float t=DistantBlend(b,head,lights,2);assert(t>.49f&&t<.51f);
    lights[4]=60;assert(DistantBlend(b,head,lights,2)==1.f);
    b.minX=201;assert(DistantBlend(b,head,nullptr,0)==0.f);
    b.minX=std::numeric_limits<float>::quiet_NaN();assert(DistantBlend(b,head,nullptr,0)==0.f);
    fqrender::DrawCommand queued;
    { fqrender::DistantScope far(1.f);
      { fqrender::DistantScope near(0.f);assert(fqrender::DrawCommand{}.sceneryBlend==0.f); }
      queued=fqrender::DrawCommand{};
    }
    assert(queued.sceneryBlend==1.f && fqrender::DrawCommand{}.sceneryBlend==0.f);
}
#include <cstring>
static void TestWorldMaterial() {
    struct Sample {
        float glossiness=42,materialAlpha=.7f,alphaThreshold=.3f,environmentMapScaleQ2050=.1f,emissiveMult=2;
        float noLightingFalloffParams[4]{1,2,3,4},specularColor[3]{5,6,7},emissiveColor[3]{8,9,10};
        float externalEmittanceColorQ1380[3]{11,12,13},scriptDiffuseRows[2][4]{{14,15,16,17},{18,19,20,21}};
        bool alphaTest=true,noLighting=false,noLightingFalloff=true,realNormal=true,realGlow=true;
        bool specularEnabled=false,useVertexColor=true,useVertexAlpha=true,q2024TerrainLod=false;
        bool realEnvironmentMask=false,externalEmittanceEnabledQ1380=true;
    } o;
    auto packet=fqvk::WorldMaterial::From(o,true,false,.85f);
    assert(packet.surface.unlit[0]==1 && !packet.surface.vertexColor[0] && packet.surface.vertexAlpha[0]);
    assert(packet.surface.pipGain[0]==.85f && packet.surface.externalColor[2]==13);
    std::array<uint8_t,21*16> surface{};
    std::array<uint8_t,32> script{};
    assert(packet.Apply(surface.data(),script.data()));
    assert(!packet.Apply(surface.data(),script.data()));
    script[4]^=1;
    assert(packet.Apply(surface.data(),script.data()));
    assert(!std::memcmp(&packet.script,script.data(),script.size()));
    o.q2024TerrainLod=true;o.specularEnabled=true;
    packet=fqvk::WorldMaterial::From(o,false,true,1.f);
    assert(!packet.surface.vertexAlpha[0] && !packet.surface.vertexColor[0]);
    assert(packet.surface.specular[0] && packet.surface.environment[0] && packet.script.v[3]==21);
    assert(packet.Apply(surface.data(),script.data()));
}
int main() {
    TestWorldMaterial();TestDistantShading();
    fqgl::Reset();driverCalls.clear();unsigned writes=0,draws=0;
    static unsigned* uniformWrites=&writes;static unsigned* drawWrites=&draws;
    fqvk::hooks.uniform=[](uint32_t program,int location,int,int bytes,const void* data){
        assert(program==7&&location==3&&bytes==4);float value=0;std::memcpy(&value,data,4);assert(value==.5f);++*uniformWrites;
    };
    fqvk::hooks.draw=[](const fqrender::DrawCommand& command){assert(command.program==7&&command.mesh==9&&command.first==0&&command.count==6&&command.instances==1);++*drawWrites;};
    glUseProgram(7);glBindVertexArray(9);
    glUniform1f(3,.5f);glUniform1f(3,.5f);
    assert(writes==2&&driverCalls["glUniform1f"]==1); // mirror sees cache hits too.
    glDrawArrays(GL_TRIANGLES,0,6);assert(draws==0);
    fqvk::recording=true;glDrawArrays(GL_TRIANGLES,0,6);assert(draws==1);
    fqvk::gameplayPresentation=true;
    glDrawArrays(GL_TRIANGLES,0,6);assert(draws==2&&driverCalls["glDrawArrays"]==2);
    fqvk::gameplayPresentation=false;
    fqvk::recording=false;fqvk::hooks={};glDrawArrays(GL_TRIANGLES,0,6);
    assert(draws==2&&driverCalls["glDrawArrays"]==3); // GLES remains usable in all modes.
}
