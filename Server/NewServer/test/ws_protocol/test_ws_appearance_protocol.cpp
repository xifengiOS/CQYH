#include <Windows.h>
#include "std_type.h"
#include "g2c_message.h"
#include "ws_appearance_protocol.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace cqyh::ws;
unsigned checks=0;void Check(bool value,const char* text){++checks;if(!value){std::printf("FAIL: %s\n",text);std::exit(1);}}
std::uint32_t Get(const std::vector<std::uint8_t>& b,unsigned off,unsigned n){std::uint32_t v=0;for(unsigned i=0;i<n;++i)v|=static_cast<std::uint32_t>(b[off+i])<<(8*i);return v;}
template<class T>auto Bytes(const T& t){return std::span(reinterpret_cast<const std::uint8_t*>(&t),sizeof(t));}
int main(){
 // The native SwornMain menu requests state for the selected role only.
 for(unsigned id : {526u,527u,528u}){
   std::vector<std::uint8_t> request{138,3,6,0,static_cast<std::uint8_t>(id),2};
   auto q=DecodeAppearanceInbound(request);
   Check(q.status==Status::Ok&&q.bytes.size()==8&&Get(q.bytes,6,2)==id,"brother enter/detail");
   request.push_back(1);request[2]++;
   Check(DecodeAppearanceInbound(request).status==Status::Malformed,"no requester-supplied role");
 }
 auto sworn=[](unsigned op,unsigned size){
    std::vector<std::uint8_t> buf(size+8);
    auto put=[&](unsigned off,unsigned v){buf[off]=static_cast<std::uint8_t>(v);buf[off+1]=static_cast<std::uint8_t>(v>>8);};
    put(0,511);put(2,size+8);put(4,907);put(6,op);return buf;
 };
 for(unsigned n : {1u,2u,10u}){
    auto x=sworn(721,33+48*n);x[8]='A';x[37]=static_cast<std::uint8_t>(n);
    for(unsigned j=0;j<n;++j){
       unsigned at=41+48*j;x[at]=x[at+8]=static_cast<std::uint8_t>(j+1);x[at+16]='B';
    }
    auto packet=EncodeAppearanceCarrier(x);
    Check(packet.status==Status::Ok&&packet.bytes.size()==x.size()-2&&Get(packet.bytes,4,2)==721,"packed brother roster");
    if(n>1){
      x[89]=1;Check(EncodeAppearanceCarrier(x).status==Status::Malformed,"duplicate brother");x[89]=2;
    }
    x[37]=0;Check(EncodeAppearanceCarrier(x).status==Status::Malformed,"reject empty roster");
    x[37]=static_cast<std::uint8_t>(n);x.back()='x';
    Check(EncodeAppearanceCarrier(x).status==Status::Malformed,"unterminated member name");
 }
 auto invite=sworn(723,61);invite[8]=17;invite[12]='A';invite[44]='B';
 Check(EncodeAppearanceCarrier(invite).status==Status::Ok,"native oath invite");
 invite.back()='x';Check(EncodeAppearanceCarrier(invite).status==Status::Malformed,"reject missing society terminator");
 for(unsigned id:{329u,330u,331u,332u,670u,671u,672u,673u,675u,676u}){
   unsigned len=id<332?18:id==332?8:id==676?11:(id==671||id==672)?6:10;
   std::vector<std::uint8_t> v(len,0);
   v[0]=138;v[1]=3;v[2]=len;v[4]=id&255;v[5]=id>>8;
   if(len>6)v[6]=1;
   if(id==676)v[7]=3;
   Check(DecodeAppearanceInbound(v).status==Status::Ok,"sworn panel action");
   v.pop_back();v[2]--;
   Check(DecodeAppearanceInbound(v).status==Status::Malformed,"sworn panel short");
 }
 auto flags=sworn(416,24);flags[8]=1;flags[16]=2;flags[24]=3;
 Check(EncodeAppearanceCarrier(flags).status==Status::Ok,"three unowned brother flags");
 flags[24]=2;Check(EncodeAppearanceCarrier(flags).status==Status::Malformed,"duplicate brother flag");
 auto single=sworn(414,26);single[8]=231;single[9]=3;single[10]=4;
 Check(EncodeAppearanceCarrier(single).status==Status::Ok,"personal progress");
 ++single[8];Check(EncodeAppearanceCarrier(single).status==Status::Malformed,"progress overflow");
 auto week=sworn(725,8);week[12]=232;week[13]=3;
 Check(EncodeAppearanceCarrier(week).status==Status::Ok,"weekly progress");
 week[9]=4;Check(EncodeAppearanceCarrier(week).status==Status::Malformed,"weekly overflow");

 ExternalMessage::G2C_WING_INFO w{};w.wMsg=ExternalMessage::g2c_wing_info;w.nWingLevel=42;w.dwOwnedMask=(1u<<0)|(1u<<9)|(1u<<30);w.wCurrentWing=kNativeWingIdBase+9;
 auto a=EncodeAppearanceOutbound(Bytes(w),{true});Check(a.status==Status::Ok&&a.bytes.size()==20&&Get(a.bytes,0,2)==27&&Get(a.bytes,2,2)==20,"WS27 variable size");
 Check(Get(a.bytes,4,4)==1&&Get(a.bytes,8,4)==39510&&Get(a.bytes,12,2)==42,"true setting,current,level values");Check(Get(a.bytes,14,2)==39501&&Get(a.bytes,16,2)==39510&&Get(a.bytes,18,2)==39531,"mask maps actual ID basis including high valid bit");
 auto disabled=EncodeAppearanceOutbound(Bytes(w),{false});Check(disabled.status==Status::Ok&&Get(disabled.bytes,4,4)==0&&Get(disabled.bytes,8,4)==39510,"enabled flag comes from caller, never inferred from equipment");
 w.wCurrentWing=0;w.dwOwnedMask=0;w.nWingLevel=0;auto empty=EncodeAppearanceOutbound(Bytes(w),{true});Check(empty.status==Status::Ok&&empty.bytes.size()==14&&Get(empty.bytes,4,4)==1&&Get(empty.bytes,8,4)==0,"actual zero ownership is legitimate, not fake panel data");
 w.nWingLevel=65535;Check(Get(EncodeAppearanceOutbound(Bytes(w),{true}).bytes,12,2)==65535,"max level width retained");w.nWingLevel=65536;Check(EncodeAppearanceOutbound(Bytes(w),{true}).status==Status::Malformed,"level overflow rejected");w.nWingLevel=-1;Check(EncodeAppearanceOutbound(Bytes(w),{true}).status==Status::Malformed,"negative level rejected");w.nWingLevel=1;
 w.dwOwnedMask=1u<<31;Check(EncodeAppearanceOutbound(Bytes(w),{true}).status==Status::Malformed,"reserved mask bit rejected");w.dwOwnedMask=1;w.wCurrentWing=kNativeWingIdBase+1;Check(EncodeAppearanceOutbound(Bytes(w),{true}).status==Status::Malformed,"cannot report unowned current wing");w.wCurrentWing=kNativeWingIdBase;w.byUpgraded=2;Check(EncodeAppearanceOutbound(Bytes(w),{true}).status==Status::Malformed,"invalid upgrade bool rejected");w.byUpgraded=1;Check(EncodeAppearanceOutbound(Bytes(w),{true}).status==Status::Ok,"real upgrade snapshot accepted");
 for(std::size_t n=0;n<sizeof(w);++n)Check(EncodeAppearanceOutbound(Bytes(w).first(n),{true}).status==Status::Malformed,"truncated native wing rejected");
 auto oversized=std::vector<std::uint8_t>(Bytes(w).begin(),Bytes(w).end());oversized.push_back(0);Check(EncodeAppearanceOutbound(oversized,{true}).status==Status::Malformed,"trailing byte rejected");w.wMsg=27;Check(EncodeAppearanceOutbound(Bytes(w),{true}).status==Status::Unsupported,"native27 spirit must not become WS27 wing");
 std::vector<std::uint8_t> query{138,3,6,0,40,1};auto q=DecodeAppearanceInbound(query);
 Check(q.status==Status::Ok&&q.bytes.size()==8&&Get(q.bytes,0,2)==511&&Get(q.bytes,4,2)==906&&Get(q.bytes,6,2)==296,"current wings query routed to real server handler");
 for(unsigned n=0;n<query.size();++n)Check(DecodeAppearanceInbound(std::span(query).first(n)).status!=Status::Ok,"truncated appearance query rejected");
 query.push_back(0);Check(DecodeAppearanceInbound(query).status==Status::Malformed,"appearance declared length and shape enforced");
 std::vector<std::uint8_t> upgrade{138,3,6,0,37,1};Check(DecodeAppearanceInbound(upgrade).status==Status::Ok,"actual native293 upgrade request supported");
 std::vector<std::uint8_t> slot{138,3,14,0,38,1,79,154,0,0,255,255,255,255};auto removed=DecodeAppearanceInbound(slot);Check(removed.status==Status::Ok&&Get(removed.bytes,12,4)==0xffffffffu,"actual294 removal minus-one preserved for server authorization");
 std::vector<std::uint8_t> native(36,0);native[0]=255;native[1]=1;native[2]=36;native[4]=139;native[5]=3;native[6]=136;native[7]=1;
 auto carrier=EncodeAppearanceCarrier(native);Check(carrier.status==Status::Ok&&carrier.bytes.size()==34&&Get(carrier.bytes,0,2)==907&&Get(carrier.bytes,2,2)==34&&Get(carrier.bytes,4,2)==392,"real server wing carrier retains unsigned clear state for owned bridge signing");
 native[8+24]=32;Check(EncodeAppearanceCarrier(native).status==Status::Malformed,"wing count bound rejects corrupted carrier");
 native[4]=66;native[5]=1;Check(EncodeAppearanceCarrier(native).status==Status::Unsupported,"unrelated native511 remains another codec's ownership");
 std::vector<std::uint8_t> activated{255,1,12,0,139,3,139,1,82,154,0,0};auto grant=EncodeAppearanceCarrier(activated);
 Check(grant.status==Status::Ok&&grant.bytes.size()==10&&Get(grant.bytes,4,2)==395&&Get(grant.bytes,6,4)==39506,"real first-grant395 retains exactly one authoritative wingID DWORD");
 activated[8]=0;activated[9]=0;Check(EncodeAppearanceCarrier(activated).status==Status::Malformed,"invalid activation template rejected");
 activated[8]=82;activated[9]=154;activated[6]=138;Check(EncodeAppearanceCarrier(activated).status==Status::Malformed,"unused394 is not substituted for395");
 activated[6]=139;activated.push_back(0);activated[2]=13;Check(EncodeAppearanceCarrier(activated).status==Status::Malformed,"activation trailing byte rejected");
 std::printf("%u appearance boundary checks passed\n",checks);
}
