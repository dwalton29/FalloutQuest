#pragma once
#include "fo3-interaction-hud-renderer.h"
#include "ui/fo3-system-colour.h"
#include "weapons/fo3-reload-guide.h"

namespace fo3reloadui {
// One world anchor per frame, shared by both eyes. Geometry changes only when
// the instruction changes. The eye pass supplies the current view projection.
struct Guide {
  GLuint vao=0,vbo=0,halo=0;
  GLsizei letters=0;
  std::string text;
  fo3vr::V point{};
  bool visible=false,marker=false;
  float radius=0,opacity=0;
};
inline Guide& Get(){static Guide guide;return guide;}
inline void Hide(){Get().visible=false;}

inline GLuint HaloTexture(){
  // A translucent VR reach target. Keep the centre clear over the moving prop.
  constexpr int n=96;
  std::array<uint8_t,n*n*4> pixels;
  pixels.fill(255);
  for(int y=0;y<n;++y)for(int x=0;x<n;++x){
    const float r=std::hypot(x+.5f-n*.5f,y+.5f-n*.5f)/(n*.5f);
    const float d=r-.53f;
    const float a=.72f*std::exp(-650*d*d)+.35f*std::exp(-20*d*d)+.12f*std::max(0.f,1-r);
    pixels[(y*n+x)*4+3]=uint8_t(255*std::min(1.f,a));
  }
  return fo3hudassets::UploadTexture(n,n,pixels.data());
}
inline void Prepare(fo3weapon::ReloadHint hint,fo3vr::V point,double time){
  auto& s=Get();s.visible=false;
  if(!*hint.text)return;
  s.marker=hint.target!=fo3weapon::ReloadTarget::None&&fo3vr::Finite(point);
  s.point=point;
  s.radius=hint.target==fo3weapon::ReloadTarget::Pouch?.12f:.055f;
  s.opacity=.82f+.16f*float(std::sin(time*5.));
  if(s.text!=hint.text){
    fo3hudrenderer::CachedStateGuard guard;
    if(!fo3hudrenderer::EnsureResources())return;
    glActiveTexture(GL_TEXTURE0);
    if(!s.halo)s.halo=HaloTexture();
    if(!s.vao)glGenVertexArrays(1,&s.vao);
    if(!s.vbo)glGenBuffers(1,&s.vbo);
    if(!s.vao||!s.vbo||!s.halo)return;
    auto& font=fo3hudrenderer::State();
    // Unit billboard followed by a compact caption above the compass.
    std::vector<fo3hudassets::Vertex> v;
    auto quad=[&](float l,float t,float r,float b,float z,float u,float a,float w,float h){
      v.insert(v.end(),{{l,t,z,u,a},{r,t,z,w,a},{l,b,z,u,h},{l,b,z,u,h},{r,t,z,w,a},{r,b,z,w,h}});
    };
    quad(-1,1,1,-1,0,0,0,1,1);
    const float width=fo3font::MeasureText(font,hint.text);
    const float unit=std::min(.00115f,.72f/std::max(1.f,width));
    const float edge=.5f*width*unit+.022f;
    // The brightest texel of the ring also serves as a solid backing.
    quad(-edge,-.192f,edge,-.265f,-1.12f,.765f,.5f,.765f,.5f);
    fo3font::AppendText(font,hint.text,-width*.5f,0,[&](uint8_t,const fo3font::Glyph& glyph,const fo3font::Quad& q){
      const auto& uv=glyph.uv;
      quad(q.left*unit,-.207f-q.top*unit,q.right*unit,-.207f-q.bottom*unit,-1.12f,
           uv[0],uv[1],uv[6],uv[7]);
    });
    glBindVertexArray(s.vao);glBindBuffer(GL_ARRAY_BUFFER,s.vbo);
    glBufferData(GL_ARRAY_BUFFER,v.size()*sizeof(v.front()),v.data(),GL_DYNAMIC_DRAW);
    fo3hudassets::UploadVertices(s.vao,v.data(),v.size());
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(v.front()),nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(v.front()),reinterpret_cast<void*>(3*sizeof(float)));
    s.letters=GLsizei(v.size()-12);s.text=hint.text;
  }
  s.visible=s.letters>0;
}
inline void Render(const float* headMvp,const float* markerMvp){
  const auto& s=Get();const auto& font=fo3hudrenderer::State();
  if(!s.visible||!font.ready)return;
  fo3hudrenderer::CachedStateGuard guard;
  glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glDisable(GL_CULL_FACE);
  glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
  glUseProgram(font.program);glBindVertexArray(s.vao);
  glUniform1i(font.texLoc,0);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,s.halo);
  const auto* c=fo3uicolor::Hud();const float alpha=fqsettings::Alpha();
  if(s.marker){
    glUniformMatrix4fv(font.mvpLoc,1,GL_FALSE,markerMvp);
    glUniform4f(font.tintLoc,c[0],c[1],c[2],alpha*s.opacity);
    glDrawArrays(GL_TRIANGLES,0,6);
  }
  glUniformMatrix4fv(font.mvpLoc,1,GL_FALSE,headMvp);
  glUniform4f(font.tintLoc,0,0,0,.76f*alpha);glDrawArrays(GL_TRIANGLES,6,6);
  glBindTexture(GL_TEXTURE_2D,font.fontTexture);
  glUniform4f(font.tintLoc,c[0],c[1],c[2],alpha);glDrawArrays(GL_TRIANGLES,12,s.letters);
}
inline void Shutdown(){
  auto& s=Get();
  if(s.halo)glDeleteTextures(1,&s.halo);
  if(s.vao)glDeleteVertexArrays(1,&s.vao);
  if(s.vbo)glDeleteBuffers(1,&s.vbo);
  s={};
}
}
