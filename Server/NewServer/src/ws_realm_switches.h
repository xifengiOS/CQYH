#pragma once
#include <chrono>
#include <cstdio>
#include <cstring>
#include <cstdint>

namespace cqyh::realm {
constexpr int GuildTier(unsigned node){return node<1?1:node>5?5:int(node);}
struct Switches {
    unsigned node = 7;
    bool talents = true;
    bool charms = true;
    bool refine = true;
};
inline bool Parse(const char* bytes, Switches& out) {
    if (std::strlen(bytes) != 20 || std::strncmp(bytes,"WS_SWITCH_V1 ",13)!=0 ||
        bytes[13]<'0' || bytes[13]>'7' || bytes[14]!=' ' || bytes[16]!=' ' ||
        (bytes[15]!='1' && bytes[15]!='0') || (bytes[17]!='1' && bytes[17]!='0') ||
        bytes[18]!=' ' || (bytes[19]!='1' && bytes[19]!='0')) return false;
    out = {unsigned(bytes[13]-'0'),bytes[15]=='1',bytes[17]=='1',bytes[19]=='1'};
    return true;
}
inline std::uint64_t Millis() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
inline Switches Current() {
    // Gate and game use the same realm working directory. Publish a complete
    // file atomically. A partial read must never turn a disabled function on.
    thread_local Switches last;
    thread_local std::uint64_t next = 0;
    auto now = Millis();
    if (now >= next) {
        next = now + 250;
        if (auto* file = std::fopen("ws-live-switches.txt","rb")) {
            char data[48]{};
            const auto n = std::fread(data,1,sizeof(data)-1,file);
            if (!std::ferror(file) && n<sizeof(data)-1 && !std::memchr(data,0,n)) {
                auto end=n;
                while(end && (data[end-1]=='\r' || data[end-1]=='\n')) --end;
                data[end]=0;
                Parse(data,last);
            }
            std::fclose(file);
        }
    }
    return last;
}
struct OnlineMinute {
    std::uint64_t due=0;
    bool Ready(bool eligible,std::uint64_t now) {
        if(!eligible){due=0;return false;}
        if(!due)due=now+60000;
        return now>=due;
    }
    void Paid(std::uint64_t now){due=(now-due>=60000?now:due)+60000;}
};
}
