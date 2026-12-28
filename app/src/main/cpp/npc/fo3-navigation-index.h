#pragma once
#include "fo3-npc.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <limits>

namespace fo3npc {
// Reachability follows the authored directed links in edge order. Include
// centres outside a package radius in traversal, even when they cannot be
// destinations themselves. Never prune a portal based on distance.
struct RoamTriangle {
    uint32_t mesh=0,triangle=0;
    uint32_t neighbors[3]{UINT32_MAX,UINT32_MAX,UINT32_MAX};
    float minX=0,maxX=0,minY=0,maxY=0;
    bool Outside(float x,float y,float radius)const {
        return x+radius<minX||x-radius>maxX||y+radius<minY||y-radius>maxY;
    }
};

// Immutable NAVM broad phase. Built on the scene worker and shared by all
// residents. The final distance is always the original point/triangle test.
class NavigationIndex {
    using Point=std::array<float,3>;
    struct Entry {uint32_t mesh,triangle;};
    struct Box {
        Point lo{INFINITY,INFINITY,INFINITY},hi{-INFINITY,-INFINITY,-INFINITY};
        void Add(const Point& p){
            for(size_t i=0;i<3;++i){lo[i]=std::min(lo[i],p[i]);hi[i]=std::max(hi[i],p[i]);}
        }
        float Distance2(const Point& p)const{
            float result=0;
            for(size_t i=0;i<3;++i){
                const float d=std::max({0.f,lo[i]-p[i],p[i]-hi[i]});
                result+=d*d;
            }
            return result;
        }
    };
    struct Node {Box box;size_t begin=0,end=0,left=0,right=0;};
    struct BuildEntry {Box box;Entry ref;};
    std::vector<Node> nodes;
    std::vector<Entry> entries;

    size_t Split(std::vector<BuildEntry>& items,size_t begin,size_t end){
        const size_t index=nodes.size();
        nodes.emplace_back();
        Node node;node.begin=begin;node.end=end;
        for(size_t i=begin;i<end;++i){
            node.box.Add(items[i].box.lo);node.box.Add(items[i].box.hi);
        }
        if(end-begin>12){
            size_t axis=0;
            const auto span=[&](size_t a){return node.box.hi[a]-node.box.lo[a];};
            for(size_t i=1;i<3;++i)if(span(i)>span(axis))axis=i;
            const size_t mid=begin+(end-begin)/2;
            std::nth_element(items.begin()+begin,items.begin()+mid,items.begin()+end,
                [axis](const BuildEntry& a,const BuildEntry& b){
                    return a.box.lo[axis]+a.box.hi[axis]<b.box.lo[axis]+b.box.hi[axis];
                });
            node.left=Split(items,begin,mid);
            node.right=Split(items,mid,end);
        }
        nodes[index]=node;
        return index;
    }
    template<class Visit>
    void Query(size_t index,const Point& p,const float& best,Visit& visit)const{
        const auto& node=nodes[index];
        if(!node.left){
            for(size_t i=node.begin;i<node.end;++i)visit(entries[i].mesh,entries[i].triangle);
            return;
        }
        auto a=node.left,b=node.right;
        float da=nodes[a].box.Distance2(p),db=nodes[b].box.Distance2(p);
        if(db<da){std::swap(a,b);std::swap(da,db);}
        if(da<=best)Query(a,p,best,visit);
        if(db<=best)Query(b,p,best,visit);
    }
public:
    void Build(const std::vector<std::shared_ptr<const Fo3NpcNavMeshQ240>>& meshes){
        nodes.clear();entries.clear();
        std::vector<BuildEntry> items;
        for(size_t m=0;m<meshes.size();++m){
            const auto& mesh=*meshes[m];
            for(size_t i=0;i<mesh.triangles.size();++i){
                Box box;
                for(auto v:mesh.triangles[i].vertex){
                    if(size_t(v)>=mesh.vertices.size())return;
                    for(float f:mesh.vertices[v])if(!std::isfinite(f))return;
                    box.Add(mesh.vertices[v]);
                }
                // Conservative slack for barycentric reconstruction in game units.
                for(size_t j=0;j<3;++j){
                    const float pad=1e-3f+16*std::numeric_limits<float>::epsilon()*
                        std::max(std::abs(box.lo[j]),std::abs(box.hi[j]));
                    box.lo[j]-=pad;box.hi[j]+=pad;
                }
                items.push_back({box,{uint32_t(m),uint32_t(i)}});
            }
        }
        if(items.empty())return;
        Split(items,0,items.size());
        entries.reserve(items.size());
        for(const auto& item:items)entries.push_back(item.ref);
    }
    template<class Visit>
    bool Nearest(const Point& p,const float& best,Visit&& visit)const{
        if(nodes.empty())return false;
        Query(0,p,best,visit);
        return true;
    }
};
} // namespace fo3npc
