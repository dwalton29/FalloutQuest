#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace fo3interaction {
using Point = std::array<float, 3>;
inline bool Box(const Point &o, const Point &d, const Point &lo,
                const Point &hi, float limit, float &distance) {
  float entryDistance = 0, exitDistance = limit;
  for (int i = 0; i < 3; ++i) {
    if (!std::isfinite(o[i]) || !std::isfinite(d[i]) || !std::isfinite(lo[i]) ||
        !std::isfinite(hi[i]) || lo[i] > hi[i])
      return false;
    if (std::fabs(d[i]) < 1e-6f) {
      if (o[i] < lo[i] || o[i] > hi[i])
        return false;
    } else {
      float a = (lo[i] - o[i]) / d[i], b = (hi[i] - o[i]) / d[i];
      if (a > b)
        std::swap(a, b);
      entryDistance = std::max(entryDistance, a);
      exitDistance = std::min(exitDistance, b);
      if (entryDistance > exitDistance)
        return false;
    }
  }
  distance = entryDistance;
  return exitDistance >= 0 && entryDistance <= limit;
}
inline Point Sub(const Point &a, const Point &b) {
  return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
}
inline Point Cross(const Point &a, const Point &b) {
  return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2],
          a[0] * b[1] - a[1] * b[0]};
}
inline float Dot(const Point &a, const Point &b) {
  return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}
// Exact first-surface parameter, also used by swept projectiles.
inline bool Surface(const Point& o,const Point& d,const Point& a,const Point& b,const Point& c,float& limit){
  const auto e1=Sub(b,a),e2=Sub(c,a),p=Cross(d,e2);const float det=Dot(e1,p);
  if(std::fabs(det)<1e-7f)return false;
  const auto t=Sub(o,a);const float u=Dot(t,p)/det;if(u<0||u>1)return false;
  const auto q=Cross(t,e1);const float v=Dot(d,q)/det;if(v<0||u+v>1)return false;
  const float distance=Dot(e2,q)/det;
  if(!std::isfinite(distance)||distance<0||distance>limit)return false;
  limit=distance;return true;
}
inline bool Triangle(const Point &o, const Point &d, const Point &a,
                     const Point &b, const Point &c, float limit) {
  const auto e1 = Sub(b, a), e2 = Sub(c, a), p = Cross(d, e2);
  const float determinant = Dot(e1, p);
  if (std::fabs(determinant) < 1e-7f)
    return false;
  const auto t = Sub(o, a);
  const float u = Dot(t, p) / determinant;
  if (u < 0 || u > 1)
    return false;
  const auto q = Cross(t, e1);
  const float v = Dot(d, q) / determinant;
  if (v < 0 || u + v > 1)
    return false;
  const float hit = Dot(e2, q) / determinant;
  return std::isfinite(hit) && hit > 0.005f && hit < limit - 0.01f;
}
// Visit only grid cells crossed by the finite sight segment. Clip Z to
// each X slab in double precision. Include both neighbours at a corner.
// Short and axis-aligned queries avoid a divide altogether.
template<class Visit>
inline bool SightCells(float ox,float oz,float endX,float endZ,float cell,Visit&& visit){
  const auto coord=[&](float x){return int(std::floor(x/cell));};
  const int x0=coord(std::min(ox,endX)),x1=coord(std::max(ox,endX));
  const int z0=coord(std::min(oz,endZ)),z1=coord(std::max(oz,endZ));
  const bool clip=x0!=x1&&z0!=z1;
  const double slope=clip?(double(endZ)-oz)/(double(endX)-ox):0;
  for(int x=x0;x<=x1;++x){
    int first=z0,last=z1;
    if(clip){
      const double a=std::max(double(std::min(ox,endX)),x*double(cell));
      const double b=std::min(double(std::max(ox,endX)),(x+1)*double(cell));
      const double za=oz+(a-ox)*slope,zb=oz+(b-ox)*slope;
      first=std::max(z0,coord(float(std::min(za,zb)-.001)));
      last=std::min(z1,coord(float(std::max(za,zb)+.001)));
    }
    for(int z=first;z<=last;++z)if(visit(x,z))return true;
  }
  return false;
}
} // namespace fo3interaction
