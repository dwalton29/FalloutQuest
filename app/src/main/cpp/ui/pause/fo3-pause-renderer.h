#pragma once
#include "ui/pause/fo3-debug-menu.h"
#include "ui/interaction/fo3-interaction-hud-renderer.h"
#include "rendering/mesh/fo3-static-nif.h"

namespace fo3pauseui {
// The StartMenu text is rendered by fo3titleui. Only the original PauseScreen
// scene belongs here. Its X/Z plane maps to the same 1280-wide menu canvas.
struct Resources {
    struct Draw { GLint first; GLsizei count; GLuint texture; GLenum src,dst; float alpha; };
    GLuint vao=0,vbo=0;
    bool attempted=false;
    std::vector<Draw> draws;
};
inline Resources& State(){static Resources r;return r;}
inline void Shutdown(){
    auto& r=State();
    if(r.vbo)glDeleteBuffers(1,&r.vbo);
    if(r.vao)glDeleteVertexArrays(1,&r.vao);
    for(auto& draw:r.draws)glDeleteTextures(1,&draw.texture);
    r={};
}
inline GLenum Blend(int factor,GLenum fallback){
    switch(factor){
        case 0:return GL_ONE;
        case 1:return GL_ZERO;
        case 2:return GL_SRC_COLOR;
        case 6:return GL_SRC_ALPHA;
        case 7:return GL_ONE_MINUS_SRC_ALPHA;
        default:return fallback;
    }
}
inline void Prepare(){
    auto& r=State();
    if(r.attempted)return;
    fo3hudrenderer::GlStateGuard guard;
    if(!fo3hudrenderer::EnsureResources())return;
    r.attempted=true;
    std::vector<Fo3StaticNifMesh> layers;
    if(!LoadFo3StaticNifMeshes("Interface\\PauseScreen\\PauseScreen01.NIF",layers))return;
    // Preserve authored Y depth order and mirrored UVs without giving the
    // overlay different disparities in each eye. Missing artwork is optional.
    auto depth=[](const auto& m){return m.positions.size()>=3?m.positions[1]:0.f;};
    std::stable_sort(layers.begin(),layers.end(),[&](const auto& a,const auto& b){
        return depth(a)>depth(b);
    });
    glGenVertexArrays(1,&r.vao);
    glGenBuffers(1,&r.vbo);
    if(!r.vao||!r.vbo)return;
    std::vector<fo3hudassets::Vertex> v;
    for(const auto& m:layers){
        if(m.indices.empty()||m.indices.size()%3)continue;
        const size_t n=std::min(m.positions.size()/3,m.texcoords.size()/2);
        if(*std::max_element(m.indices.begin(),m.indices.end())>=n)continue;
        Fo3RgbaTexture image;
        if(!LoadFalloutTextureRgba(m.diffuseTexturePath,image))continue;
        const GLuint tex=fo3hudassets::UploadTexture(image.width,image.height,image.rgba.data());
        if(!tex)continue;
        r.draws.push_back({GLint(v.size()),GLsizei(m.indices.size()),tex,
            Blend(m.alphaSourceBlend,GL_SRC_ALPHA),Blend(m.alphaDestBlend,GL_ONE_MINUS_SRC_ALPHA),m.alpha});
        for(size_t i:m.indices)
            v.push_back({m.positions[3*i]*.001f,m.positions[3*i+2]*.001f,0,
                         m.texcoords[2*i],m.texcoords[2*i+1]});
    }
    if(v.empty())return;
    glBindVertexArray(r.vao);glBindBuffer(GL_ARRAY_BUFFER,r.vbo);
    glBufferData(GL_ARRAY_BUFFER,v.size()*sizeof(fo3hudassets::Vertex),v.data(),GL_STATIC_DRAW);
    fo3hudassets::UploadVertices(r.vao,v.data(),v.size());
    glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(fo3hudassets::Vertex),nullptr);
    glEnableVertexAttribArray(1);glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(fo3hudassets::Vertex),reinterpret_cast<const void*>(3*sizeof(float)));
}
inline void Render(const float* mvp){
    const auto& r=State();const auto& shader=fo3hudrenderer::State();
    if(!shader.ready||r.draws.empty())return;
    fo3hudrenderer::GlStateGuard guard;
    glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);glBlendEquationSeparate(GL_FUNC_ADD,GL_FUNC_ADD);
    glUseProgram(shader.program);glUniformMatrix4fv(shader.mvpLoc,1,GL_FALSE,mvp);
    glUniform1i(shader.texLoc,0);glActiveTexture(GL_TEXTURE0);glBindVertexArray(r.vao);
    for(const auto& draw:r.draws){
        glBlendFuncSeparate(draw.src,draw.dst,GL_ZERO,GL_ONE);
        glBindTexture(GL_TEXTURE_2D,draw.texture);
        glUniform4f(shader.tintLoc,1,1,1,draw.alpha);
        glDrawArrays(GL_TRIANGLES,draw.first,draw.count);
    }
}
} // namespace fo3pauseui
