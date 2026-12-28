#include <GLES3/gl3.h>
inline void glGenVertexArrays(GLsizei,GLuint* id){*id=40;}
inline void glGenBuffers(GLsizei,GLuint* id){*id=50;}
inline void glGenTextures(GLsizei,GLuint* id){static GLuint next=60;*id=next++;}
#include "ui/pause/fo3-pause-renderer.h"
#include <cassert>
#include <iostream>
static int reads=0;
bool LoadFalloutTextureRgba(const std::string&,Fo3RgbaTexture& image){
  ++reads;image.width=image.height=1;image.rgba={255,255,255,255};return true;
}
bool LoadFo3StaticNifMeshes(const std::string& path,std::vector<Fo3StaticNifMesh>& out,
                           bool,bool,bool,bool,int){
  assert(path=="Interface\\PauseScreen\\PauseScreen01.NIF");
  for(int i:{1,2,0}){
    Fo3StaticNifMesh m;
    m.positions={-640,float(982-13*i),363,640,0,363,640,0,-363};
    m.texcoords={1,0,0,0,0,1};m.indices={0,1,2};
    m.alphaSourceBlend=i==1?1:6;m.alphaDestBlend=i==1?2:0;
    out.push_back(m);
  }
  return true;
}
namespace fo3assets {bool LoadTextureFile(const std::string&,std::vector<uint8_t>&,BsaFileInfo*,size_t){assert(false&&"warm pause must not load font files");return false;}}
int main(){
  auto& font=fo3hudrenderer::State();font.attempted=font.ready=true; font.program=30;font.fontTexture=31;font.textureCount=1;font.baseLine=20;
  for(auto& glyph:font.glyphs){glyph.width=10;glyph.height=20;glyph.uv={0,0,1,0,0,1,1,1};}
  auto& r=fo3pauseui::State();
  fqgl::Invalidate();glUseProgram(91);glBindVertexArray(92);glBindBuffer(GL_ARRAY_BUFFER,93);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,94);
  glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glDisable(GL_BLEND);glDepthMask(GL_TRUE);
  fo3pauseui::Prepare();const auto uploads=driverCalls["glBufferData"];assert(uploads>0&&r.draws.size()==3);
  assert(r.draws[0].src==GL_SRC_ALPHA&&r.draws[0].dst==GL_ONE);
  assert(r.draws[1].src==GL_ZERO&&r.draws[1].dst==GL_SRC_COLOR);
  assert(r.draws[2].src==GL_SRC_ALPHA&&r.draws[2].dst==GL_ONE);
  const float mvp[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
  fo3pauseui::Prepare();
  for(int eye=0;eye<2;++eye){fo3pauseui::Render(mvp);assert(fqgl::state.program.value==91&&fqgl::state.vao.value==92&&fqgl::state.texture2d[0].value==94);assert(fqgl::state.depth.value&&fqgl::state.depthWrite.value&&fqgl::state.cull.value&&!fqgl::state.blend.value);}
  assert(driverCalls["glBufferData"]==uploads&&reads==3);
  fo3pauseui::Shutdown();assert(!r.attempted&&r.draws.empty());
  std::cout<<"Pause stereo reuse and GL state restoration passed\n";
}
