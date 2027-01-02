#pragma once
#include "fo3-npc-appearance.h"
#include "fo3-pipboy-state.h"
#include "rendering/mesh/fo3-static-nif.h"
#include <array>
#include <limits>
namespace fo3pip {
// Conjugate authored game rotation into the exact mesh upload coordinate frame,
// including the renderer's floor offset. Units affect translations only.
inline fo3anim::Matrix BindInRenderCoordinates(fo3anim::Matrix bind,
                                               float units, float floor,
                                               float forward) {
  for (int i = 0; i < 3; ++i)
    bind[12 + i] /= units;
  auto c = fo3anim::Identity();
  c[5] = 0;
  c[6] = -1;
  c[9] = 1;
  c[10] = 0;
  c[13] = floor;
  c[14] = forward;
  fo3anim::Matrix inverse;
  fo3anim::Inverse(c, inverse);
  return fo3anim::Multiply(c, fo3anim::Multiply(bind, inverse));
}
// The NIF basis is row-major. The scroll wheel spins about local X, the
// needle about local Z. The tab knob has a tilted cap baked into the mesh.
inline V DialAxis(const Fo3StaticNifMesh& m, int dial) {
  const auto& basis=m.geometryDeltaToModel;
  const int column=dial==1?0:2;
  V axis=Unit({basis[column],basis[3+column],basis[6+column]});
  if(dial!=0 || m.positions.size()>3*512 || m.indices.size()>4096)return axis;
  auto point=[&](size_t i){return V{m.positions[3*i],m.positions[3*i+1],m.positions[3*i+2]};};
  const auto& o=m.parentOriginInModel;
  const V pivot{o[0],o[1],o[2]};
  size_t best=5;
  V cap=axis;
  // Once on asset load, find the broadest planar face in front of the hub.
  const size_t count=m.positions.size()/3;
  for(size_t i=0;i+2<m.indices.size();i+=3){
    const auto a=m.indices[i],b=m.indices[i+1],c=m.indices[i+2];
    if(a>=count||b>=count||c>=count)continue;
    const auto p=point(a),u=Sub(point(b),p),v=Sub(point(c),p);
    V face=Unit({u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x});
    if(Dot(face,axis)<0)face={-face.x,-face.y,-face.z};
    if(Dot(face,axis)<.75f||Dot(face,Sub(p,pivot))<=.01f)continue;
    size_t hits=0;
    for(size_t j=0;j<count;++j)if(std::abs(Dot(face,Sub(point(j),p)))<.001f)++hits;
    if(hits>best){best=hits;cap=face;}
  }
  return cap;
}
inline bool Screen(const Fo3StaticNifMesh &m) {
  return fo3appearance::SameModel(m.shapeName, "pipboyscreen:0") &&
         fo3appearance::SameModel(m.diffuseTexturePath,
                                  "textures/pipboy3000/screen.dds") &&
         m.noLighting && !m.alphaBlend;
}
struct Surface {
  V center{}, normal{};
  std::array<float, 2> lo{}, hi{};
  bool valid = false;
};
inline Surface Inspect(const Fo3StaticNifMesh &m) {
  Surface s;
  if (!Screen(m) || m.positions.empty() ||
      m.texcoords.size() * 3 != m.positions.size() * 2 ||
      m.normals.size() != m.positions.size())
    return s;
  s.lo = {INFINITY, INFINITY};
  s.hi = {-INFINITY, -INFINITY};
  size_t n = m.positions.size() / 3;
  for (size_t i = 0; i < n; ++i) {
    s.center.x += m.positions[i * 3];
    s.center.y += m.positions[i * 3 + 1];
    s.center.z += m.positions[i * 3 + 2];
    s.normal.x += m.normals[i * 3];
    s.normal.y += m.normals[i * 3 + 1];
    s.normal.z += m.normals[i * 3 + 2];
    for (int c = 0; c < 2; ++c) {
      s.lo[c] = std::min(s.lo[c], m.texcoords[i * 2 + c]);
      s.hi[c] = std::max(s.hi[c], m.texcoords[i * 2 + c]);
    }
  }
  s.center = {s.center.x / n, s.center.y / n, s.center.z / n};
  s.normal = Unit(s.normal);
  s.valid = s.hi[0] > s.lo[0] && s.hi[1] > s.lo[1] && Length(s.normal) > .9f;
  return s;
}
inline void ScreenUvs(Fo3StaticNifMesh &m, const Surface &s) {
  if (!s.valid)
    return;
  for (size_t i = 0; i < m.texcoords.size() / 2; ++i) {
    m.texcoords[i * 2] = (m.texcoords[i * 2] - s.lo[0]) / (s.hi[0] - s.lo[0]);
    m.texcoords[i * 2 + 1] =
        (s.hi[1] - m.texcoords[i * 2 + 1]) / (s.hi[1] - s.lo[1]);
  }
}
} // namespace fo3pip
