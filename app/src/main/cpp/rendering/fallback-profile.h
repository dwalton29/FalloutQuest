#pragma once
#include <algorithm>
#include <cstdio>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace fqperf {
// Sample complete frames. Own the keys because streamed objects can disappear
// before the capture is saved. Lookup of a previously seen path allocates nothing.
struct FallbackProfile {
    struct Group {std::string reason, type; uint64_t draws;};
    std::map<std::string,std::vector<Group>> models;
    void Add(const char* reason,const std::string& type,const std::string& model,uint64_t draws) {
        auto& groups=models[model];
        for(auto& group:groups) {
            if(group.reason==reason && group.type==type){group.draws+=draws;return;}
        }
        groups.push_back({reason,type,draws});
    }
    // One quoted CSV field containing JSON; decode with an ordinary CSV reader
    // followed by a JSON parser. Escape JSON first and then double CSV quotes.
    static void JsonString(FILE* f,const std::string& s) {
        std::fputs("\"\"",f);
        for(unsigned char c:s) {
            if(c=='"')std::fputs("\\\"\"",f);
            else if(c=='\\')std::fputs("\\\\",f);
            else if(c<32)std::fprintf(f,"\\u%04x",unsigned(c));
            else std::fputc(c,f);
        }
        std::fputs("\"\"",f);
    }
    auto Ranked() const {
        std::vector<std::pair<const std::string*,const Group*>> ranked;
        for(const auto& [model,groups]:models)
            for(const auto& group:groups)ranked.emplace_back(&model,&group);
        std::stable_sort(ranked.begin(),ranked.end(),[](auto a,auto b){return a.second->draws>b.second->draws;});
        return ranked;
    }
    void Write(FILE* f) const {
        std::fputs("\"[",f);
        bool first=true;
        for(const auto& [model,group]:Ranked()) {
            if(!first)std::fputc(',',f);
            first=false;
            std::fputc('[',f);JsonString(f,group->reason);
            std::fputc(',',f);JsonString(f,group->type);
            std::fputc(',',f);JsonString(f,*model);
            std::fprintf(f,",%llu]",(unsigned long long)group->draws);
        }
        std::fputs("]\"",f);
    }
};
}
