#pragma once
#include "fo3-save-preview.h"
#include "data/fo3-esm-reader.h"
#include <map>
#include <memory>
#include <zlib.h>

namespace fqpreview {
// Read the existing FQPS prefix without opening a player session or running
// scripts. Never search for an extension tag inside arbitrary payload bytes.
struct Cursor {
    const uint8_t *p;
    size_t left;
    bool ok=true;
    void skip(uint64_t n){
        if(n>left){ok=false;return;}
        p+=n;left-=n;
    }
    uint32_t u32(){
        if(left<4){ok=false;return 0;}
        auto n=fo3esm::ReadU32(p);skip(4);return n;
    }
    void tag(uint32_t magic){if(u32()!=magic)ok=false;}
    void array(uint64_t stride){skip(stride*u32());}
    template<class Fn> void repeat(Fn fn){
        auto count=u32();
        if(count>100000){ok=false;return;}
        for(uint32_t i=0;ok && i<count;++i)fn();
    }
};
inline bool Legacy(const std::string& path,Details& out,uint32_t cell,uint32_t& overrideName){
    std::unique_ptr<FILE,int(*)(FILE*)> f(std::fopen(path.c_str(),"rb"),std::fclose);
    if(!f)return false;
    const auto size=fo3esm::FileSize(f.get());
    if(size<40 || size>4*1024*1024 || std::fseek(f.get(),0,SEEK_SET))return false;
    std::vector<uint8_t> bytes(size_t(size),0);
    if(!fo3esm::ReadExact(f.get(),bytes.data(),bytes.size()))return false;
    Cursor c{bytes.data(),bytes.size()};
    c.tag(0x53505146);const auto v=c.u32();c.skip(4);
    if(!c.ok || !v || v>52 || c.u32()!=bytes.size()-20)return false;
    auto checksum=c.u32();
    if(crc32(0,c.p,static_cast<uInt>(c.left))!=checksum)return false;
    Details d;
    d.level=1;
    uint32_t message=0;
    c.skip(16);c.array(21); // Stack records.
    if(v>=2){c.skip(4);c.array(4);}
    if(v>=3){c.skip(4);c.repeat([&]{c.skip(4);c.array(20);});}
    if(v>=5){c.array(1);c.tag(0x57504e35);c.skip(4);c.array(12);c.array(80);}
    if(v>=6)c.array(8);
    if(v>=7)c.array(v>=9?56:v>=8?52:48);
    if(v>=10)c.skip(8);
    if(v>=11)c.skip(12);
    if(v>=12){auto bits=c.u32();std::memcpy(&d.karma,&bits,4);c.array(5);}
    if(v>=13)c.array(20);
    if(v>=14){c.skip(4);c.array(8);}
    if(v>=15){c.tag(0x31454652);c.array(5);c.tag(0x31545350);c.skip(21);}
    if(v>=16){c.tag(0x31524d42);c.array(12);c.tag(0x31524442);c.array(8);}
    if(v>=17){
        c.tag(0x314e4d43);
        c.repeat([&]{auto id=c.u32();auto name=c.u32();if(id==cell)message=name;});
        c.array(4);
    }
    if(v>=18){c.tag(0x3150564c);d.level=c.u32();}
    if(v>=29){
        c.tag(0x31504244);c.skip(4);c.tag(0x31535244);c.array(5);
        c.tag(0x31564141);c.array(44);c.array(8);c.array(12);
        c.tag(0x3149414e);c.array(12);c.tag(0x314c4451);c.array(8);
        c.tag(0x31434146);c.array(9);c.tag(0x31535345);c.array(5);
        c.tag(0x314b5053);c.repeat([&]{c.skip(4);c.array(4);});
        c.tag(0x31494144);c.array(12);
        c.tag(0x31504752);
        c.repeat([&]{
            c.skip(4);c.array(1);c.skip(4);
            c.repeat([&]{c.array(1);c.skip(88);});
        });
        c.tag(0x31564442);c.skip(28);c.array(4);
        c.tag(0x314b5246);c.repeat([&]{c.skip(4);c.array(5);});
        c.tag(0x31564550);c.array(9);
        c.tag(0x31474e43);c.skip(44);
        c.tag(0x314e4449);c.skip(8);
        auto length=c.u32();
        if(!c.ok || length>32 || c.left<length)return false;
        std::memcpy(d.name,c.p,length);
    }
    if(!c.ok || !std::isfinite(d.karma) || !d.level || d.level>20)return false;
    overrideName=message;out=d;return true;
}

// One read-only walk for the requested FULL names. Skip all reference groups,
// landscape and actor children. Run on the title metadata worker only.
using Names=std::map<uint32_t,std::string>;
inline void Resolve(const std::string& master,Names& wanted){
    if(wanted.empty())return;
    std::unique_ptr<FILE,int(*)(FILE*)> f(std::fopen(master.c_str(),"rb"),std::fclose);
    if(!f)return;
    const int64_t end=fo3esm::FileSize(f.get());
    size_t remain=wanted.size();
    for(int64_t offset=0;remain && offset<=end-24;){
        uint8_t h[24];
        if(fseeko(f.get(),offset,SEEK_SET)||!fo3esm::ReadExact(f.get(),h,sizeof h))break;
        auto type=fo3esm::FourCC(h);
        const auto size=fo3esm::ReadU32(h+4),id=fo3esm::ReadU32(h+12);
        if(type=="GRUP"){
            if(size<24 || size>end-offset)break;
            const auto label=fo3esm::FourCC(h+8);
            bool enter=id==0?(label=="CELL"||label=="WRLD"||label=="MESG"||label=="NPC_"):id<=5;
            offset+=enter?24:size;
            continue;
        }
        offset+=24;
        if(size>end-offset)break;
        if(wanted.count(id)){
            std::vector<uint8_t> data;
            if(fo3esm::ReadPayloadCurrent(f.get(),size,fo3esm::ReadU32(h+8),data))
                fo3esm::WalkSubrecords(data,[&](const char* tag,const uint8_t* p,uint32_t n){
                    if(!std::memcmp(tag,"FULL",4)&&wanted[id].empty())wanted[id]=fo3esm::ZString(p,n);
                });
            --remain;
        }
        offset+=size;
    }
}
} // namespace fqpreview
