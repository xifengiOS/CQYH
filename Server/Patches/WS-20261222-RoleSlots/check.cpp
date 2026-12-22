#include "dbserver/db/role_slot_transaction.h"
#ifdef NDEBUG
#error Enable assertions for the isolated role-slot regression test
#endif
#include <cassert>
#include <cstdlib>
#include <atomic>
#include <thread>
#include <cstdio>
#include <string>
using namespace cqyh::slots;
using R=Transaction::Result;
const char* cfg;
unsigned port;
auto connectFixture() {
    auto c=cqyh::MakeMysql();
    assert(c && !mysql_options(c.get(),MYSQL_READ_DEFAULT_FILE,cfg));
    assert(mysql_real_connect(c.get(),"127.0.0.1","root",nullptr,"slot_fixture",port,nullptr,0));
    return c;
}
void query(MYSQL* c,const std::string& s) {
    if(mysql_query(c,s.c_str())) {fprintf(stderr,"mysql errno %u\n",mysql_errno(c));std::abort();}
}
List fetch(MYSQL* c) {
    List list;
    query(c,"SELECT RoleID,COALESCE(UNIX_TIMESTAMP(DeleteTime),0) FROM role WHERE UserName='fixture' AND GroupID=1 AND RoleDeleted=0");
    auto res=mysql_store_result(c);
    assert(res);
    while (auto v=mysql_fetch_row(res)) assert(list.add(std::stoul(v[0]),std::stoul(v[1])));
    mysql_free_result(res);
    return list;
}
std::string create(unsigned id){
    auto key=std::to_string(id);
    return "INSERT INTO role VALUES(1,"+key+",'f"+key+"','fixture',NOW(),NULL,NOW(),0,'base','save')";
}
R attempt(MYSQL* c,List view,Op op,unsigned id,bool forceRollback=false) {
    const unsigned t=1797868800;
    Transaction tx(c);
    return tx.run("FiXtUrE",1,op,id,t,view,[&]{
        auto s=op==Op::Create?create(id):std::string("UPDATE role SET ")+
            (op==Op::Restore?"DeleteTime=NULL":op==Op::Purge?"RoleDeleted=1":"DeleteTime=FROM_UNIXTIME(1797868800)")+
            " WHERE RoleID="+std::to_string(id);
        query(c,s);
        return !forceRollback;
    });
}
int main(int argc,char** argv) {
    assert(argc==4 && (std::string(argv[3])=="run" || std::string(argv[3])=="verify"));
    cfg=argv[1];port=std::stoul(argv[2]);auto db=connectFixture();auto c=db.get();
    if (std::string(argv[3])=="verify") {
        auto list=fetch(c);assert(list.valid() && list.size==4 && list.find(3)<4);
        puts("PASS after database restart: 4 usable");return 0;
    }
    assert(fetch(c).size==0);
    List initial;
    for (unsigned i=1;i<=4;++i) {
        assert(attempt(c,fetch(c),Op::Create,i)==R::Ok);
        assert(initial.add(i,0));
    }
    assert(attempt(c,initial,Op::Create,5)==R::Limit);
    assert(attempt(c,initial,Op::Mark,3,true)==R::Error && fetch(c)==initial);
    {Transaction tx(c);
     assert(tx.run("fixture",1,Op::Mark,3,1797868800,initial,[]{return true;})==R::Error);}
    assert(fetch(c)==initial);
    for(unsigned i=100;i<200;++i){
        auto cur=fetch(c);
        assert(cur==initial);
        assert(attempt(c,cur,Op::Mark,4)==R::Ok);
        auto old=fetch(c);
        assert(attempt(c,old,Op::Create,i)==R::Ok);
        assert(attempt(c,old,Op::Create,i+1000)==R::Stale);
        assert(attempt(c,fetch(c),Op::Restore,4)==R::Limit);
        assert(attempt(c,fetch(c),Op::Mark,i)==R::Ok);
        assert(attempt(c,fetch(c),Op::Purge,i,true)==R::Error);
        assert(attempt(c,fetch(c),Op::Purge,i)==R::Ok);
        assert(attempt(c,fetch(c),Op::Restore,4)==R::Ok);
        assert(fetch(c)==initial);
    }
    puts("PASS 100 create/mark/restore/purge cycles, 100 stale requests, failed writes and full slots");
    assert(attempt(c,initial,Op::Mark,4)==R::Ok);
    auto before=fetch(c);
    std::atomic<unsigned> count{0};
    auto race=[&](unsigned id){
        auto x=connectFixture();
        if(attempt(x.get(),before,Op::Create,id)==R::Ok) ++count;
    };
    std::thread a(race,201),b(race,202);a.join();b.join();
    assert(count==1 && fetch(c).valid());
    auto list=fetch(c);
    assert(attempt(c,list,Op::Purge,4)==R::Ok);
    for(unsigned i=300;i<303;++i){
        assert(attempt(c,fetch(c),Op::Mark,1)==R::Ok);
        assert(attempt(c,fetch(c),Op::Create,i)==R::Ok);
        assert(attempt(c,fetch(c),Op::Mark,i)==R::Ok);
        assert(attempt(c,fetch(c),Op::Restore,1)==R::Ok);

    }
    assert(attempt(c,fetch(c),Op::Mark,1)==R::Ok);
    assert(attempt(c,fetch(c),Op::Mark,2)==R::Limit);
    assert(attempt(c,fetch(c),Op::Restore,1)==R::Ok);
    for(unsigned i=300;i<303;++i)assert(attempt(c,fetch(c),Op::Purge,i)==R::Ok);
    puts("PASS concurrent last slot, pending limit, case-insensitive username");
    for(int live=0;live<=8;++live)for(int pending=0;pending<=8;++pending){
        Counts output;
        for(int j=0;j<live;++j) assert(output.take(false)==(j<4));
        for(int j=0;j<pending;++j) assert(output.take(true)==(j<4));
        assert(output.live<=4&&output.pending<=4);
    }
    puts("PASS 81 list projections");
}
