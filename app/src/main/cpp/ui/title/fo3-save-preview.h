#pragma once
#include "fo3-title-save-pose.h"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <future>
#include <limits>
#include <vector>

// Optional sidecars only. A damaged or missing preview never gates loading.
namespace fqpreview {
using Identity = std::array<unsigned char,20>;
struct Details {
    uint32_t magic=0x31505146; // FQP1
    Identity id{};
    uint32_t number=0, level=0;
    float karma=0;
    uint32_t seconds=0,partial=0;
    char name[64]{},location[192]{};
};
inline std::string Location(const std::string& cell,uint32_t world,const std::string& worldName) {
    if(!cell.empty())return cell;
    // CapitalWastelandBorderRegion.RDMP, rather than the internal WRLD name.
    return world==0x3c ? "The Capital Wasteland" : worldName;
}
inline bool Valid(const Details& d) {
    return d.magic==0x31505146 && d.number && d.number<1000000000 &&
        d.level>=1 && d.level<=20 && std::isfinite(d.karma) &&
        d.partial<=1 && !d.name[sizeof(d.name)-1] && !d.location[sizeof(d.location)-1];
}
inline bool Read(const std::string& path, Details& out) {
    Identity id{};
    if(!fo3title::SaveIdentity(path,id))return false;
    FILE* f=std::fopen((path+".preview").c_str(),"rb");
    if(!f)return false;
    Details d{};
    bool ok=std::fread(&d,1,sizeof(d),f)==sizeof(d) && std::fgetc(f)==EOF &&
            d.id==id && Valid(d);
    std::fclose(f);
    if(ok)out=d;
    return ok;
}
inline bool Commit(const std::string& path,const char* suffix,const Details& d,
                   const void* data=nullptr,size_t bytes=0) {
    if(!Valid(d))return false;
    const std::string dest=path+suffix,tmp=dest+".tmp";
    FILE* f=std::fopen(tmp.c_str(),"wb");
    if(!f)return false;
    bool ok=std::fwrite(&d,1,sizeof(d),f)==sizeof(d) &&
            (!bytes || std::fwrite(data,1,bytes,f)==bytes);
    if(std::fclose(f))ok=false;
    Identity current{};
    if(ok && fo3title::SaveIdentity(path,current) && current==d.id &&
       std::rename(tmp.c_str(),dest.c_str())==0)return true;
    std::remove(tmp.c_str());
    return false;
}
inline std::string Time(const Details& d) {
    if(!d.number)return "Play Time: --";
    char result[64];
    std::snprintf(result,sizeof(result),"%s%u.%02u.%02u",
                  d.partial?"Play Time since upgrade: ":"Play Time: ",
                  d.seconds/3600,d.seconds/60%60,d.seconds%60);
    return result;
}
struct Clock {
    double elapsed=0,last=-1;
    bool partial=false;
    void Restore(const std::string& path,bool fresh) {
        Details d;
        bool saved=!fresh && Read(path,d);
        partial=!fresh && (!saved || d.partial);
        elapsed=saved?d.seconds:0;
        last=-1;
    }
    void Tick(double now,bool active) {
        if(active && last>=0 && now>last)elapsed+=now-last;
        last=active?now:-1;
    }
};
inline Clock clock;
inline uint32_t latest=0;
constexpr uint32_t Width=384,Height=216;
constexpr size_t Pixels=Width*Height;
struct Shot {
    std::string path;
    Details details{};
    uint64_t generation=0;
    explicit operator bool()const{return !path.empty();}
};
// Only the render thread hands off requests. The worker owns its pixels.
inline Shot pending;
inline bool eligible=false;
inline std::future<void> writer;
inline void Queue(const Shot& shot){
    pending=shot;
    eligible=false;
}
inline void Frame(uint64_t generation,bool visible) {
    if(pending && generation!=pending.generation)pending={};
    eligible=visible && bool(pending);
}
inline bool Requested(){
    return eligible && pending && (!writer.valid() ||
        writer.wait_for(std::chrono::seconds(0))==std::future_status::ready);
}
inline Shot Take(){
    Shot result=std::move(pending);pending={};eligible=false;return result;
}
inline bool WriteImage(const Shot& shot,const std::vector<uint8_t>& rgb) {
    Details saved;
    return rgb.size()==Pixels*3 && Read(shot.path,saved) &&
        saved.id==shot.details.id && saved.number==shot.details.number &&
        Commit(shot.path,".thumbnail",saved,rgb.data(),rgb.size());
}
// The film pass outputs linear light. Store ordinary display RGB just like
// the other images uploaded by the menu renderer.
inline uint8_t Display(float v) {
    v=std::clamp(std::isfinite(v)?v:0.f,0.f,1.f);
    return uint8_t(0.5f+255.f*(v<=.0031308f?12.92f*v:1.055f*std::pow(v,1.f/2.4f)-.055f));
}
inline std::vector<uint8_t> Image(const std::string& path,const Details& d) {
    Identity id{};
    if(!d.number || !fo3title::SaveIdentity(path,id) || id!=d.id)return {};
    FILE* file=std::fopen((path+".thumbnail").c_str(),"rb");
    if(!file)return {};
    Details stored;
    std::vector<uint8_t> rgb(Pixels*3);
    bool ok=std::fread(&stored,1,sizeof(stored),file)==sizeof(stored) &&
        stored.id==d.id && stored.number==d.number && Valid(stored) &&
        std::fread(rgb.data(),1,rgb.size(),file)==rgb.size() && std::fgetc(file)==EOF;
    std::fclose(file);
    if(!ok)return {};
    std::vector<uint8_t> rgba(Pixels*4,255);
    for(size_t i=0;i<Pixels;++i)std::memcpy(&rgba[i*4],&rgb[i*3],3);
    return rgba;
}
} // namespace fqpreview
