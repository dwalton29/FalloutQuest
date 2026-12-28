#pragma once
#include "fo3-save-preview.h"
#include <fcntl.h>
#include <cerrno>
#include <sys/stat.h>
#include <unistd.h>

namespace fo3slots {
// Each slot has two banks. Only an atomic replacement of its small index
// publishes a complete FQPS, pose and details. Images are optional and late.
struct Slot {
    std::string index, path, checkpoint;
    unsigned bank=0;
};
inline bool AutoName(const std::string& name) {
    return name=="player-state.fqps" ||
        (name.rfind("playthrough-",0)==0 && name.size()>17 &&
         name.substr(name.size()-5)==".fqps" && name.find_first_of("/\\\n\r")==std::string::npos);
}
inline std::string Bank(const std::string& index,unsigned bank) {
    return index+"."+std::to_string(bank)+".fqps";
}
inline bool Read(const std::string& index,Slot& result) {
    const auto slash=index.rfind('/');
    if(slash==std::string::npos)return false;
    const auto file=index.substr(slash+1);
    if(file.rfind("manual-",0)!=0 || file.size()<13 ||
       file.find_first_not_of("0123456789",7)!=file.size()-5 || file.substr(file.size()-5)!=".slot")return false;
    FILE* f=std::fopen(index.c_str(),"rb");
    if(!f)return false;
    char text[300]{};
    const auto bytes=std::fread(text,1,sizeof(text)-1,f);
    const bool complete=std::fgetc(f)==EOF && !std::ferror(f);
    std::fclose(f);
    if(!complete || bytes<4 || std::strlen(text)!=bytes || (text[0]!='0' && text[0]!='1') ||
        text[1]!='\n' || !AutoName(text+2))return false;
    const auto bank=unsigned(text[0]-'0');
    result={index,Bank(index,bank),index.substr(0,slash+1)+(text+2),bank};
    return true;
}
inline std::string Checkpoint(const std::string& path) {
    const auto name=path.substr(path.rfind('/')+1);
    if(AutoName(name))return path;
    Slot slot;
    if(path.size()>7 && Read(path.substr(0,path.size()-7),slot) && slot.path==path)
        return slot.checkpoint;
    return {};
}
inline bool Publish(const Slot& s) {
    const auto tmp=s.index+".tmp";
    const auto record=std::to_string(s.bank)+"\n"+s.checkpoint.substr(s.checkpoint.rfind('/')+1);
    const int dir=open(s.index.substr(0,s.index.rfind('/')).c_str(),O_RDONLY|O_DIRECTORY);
    if(dir<0)return false;
    FILE* f=std::fopen(tmp.c_str(),"wb");
    bool ok=false;
    if(f){
        ok=std::fwrite(record.data(),1,record.size(),f)==record.size() &&
           std::fflush(f)==0 && fsync(fileno(f))==0 && fsync(dir)==0;
        if(std::fclose(f))ok=false;
        if(ok)ok=std::rename(tmp.c_str(),s.index.c_str())==0;
        if(ok)fsync(dir);else std::remove(tmp.c_str());
    }
    close(dir);
    return ok;
}
template<class Write>
inline bool Save(const std::string& checkpoint,const std::string& overwrite,
                 const fo3title::Pose& pose,fqpreview::Details details,
                 uint64_t generation,Write write,std::string& committed) {
    if(!pose.valid || !pose.cell || !std::isfinite(pose.x) || !std::isfinite(pose.y) ||
       !std::isfinite(pose.z) || !std::isfinite(pose.yaw) || checkpoint.empty() ||
       Checkpoint(checkpoint)!=checkpoint || !fqpreview::Valid(details))return false;
    Slot next;
    const auto root=checkpoint.substr(0,checkpoint.rfind('/')+1);
    if(overwrite.empty()){
        struct stat st{};
        for(uint32_t n=details.number;n<1000000000;++n){
            const auto path=root+"manual-"+std::to_string(n)+".slot";
            if(lstat(path.c_str(),&st)==0)continue;
            if(errno!=ENOENT)return false;
            next.index=path;
            break;
        }
        if(next.index.empty())return false;
    }else{
        Slot current;
        if(overwrite.size()<=7 || !Read(overwrite.substr(0,overwrite.size()-7),current) ||
           current.path!=overwrite || current.index.substr(0,current.index.rfind('/')+1)!=root)return false;
        next.index=current.index;
        next.bank=1-current.bank;
    }
    next.path=Bank(next.index,next.bank);
    next.checkpoint=checkpoint;
    if(!write(next.path) || !fo3title::WritePose(next.path,pose) ||
       !fo3title::SaveIdentity(next.path,details.id) ||
       !fqpreview::Commit(next.path,".preview",details))return false;
    for(const char* suffix:{".arrival",".preview"}){
        int fd=open((next.path+suffix).c_str(),O_RDONLY);
        if(fd<0)return false;
        const bool synced=fsync(fd)==0;
        close(fd);
        if(!synced)return false;
    }
    std::remove((next.path+".thumbnail").c_str());
    if(!Publish(next))return false;
    committed=next.path;
    fqpreview::Queue({next.path,details,generation});
    return true;
}
}
