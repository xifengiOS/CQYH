#pragma once
#include "mysql_owner.h"
#include "../../ws_role_slots.h"
#include <cstring>

namespace cqyh::slots {
// One connection per DB worker. Lock all live and pending rows using the
// database's own username collation and hold next-key locks until commit.
class Transaction {
    MYSQL* mysql_;
    bool open_ = false;
    MysqlStmtPtr stmt_;
    bool read(const char* name, unsigned group, List& out) {
        static constexpr char query[] =
            "SELECT RoleID,COALESCE(UNIX_TIMESTAMP(DeleteTime),0) FROM role "
            "WHERE UserName=? AND GroupID=? AND RoleDeleted=0 ORDER BY RoleID FOR UPDATE";
        if (!stmt_) {
            stmt_.reset(mysql_stmt_init(mysql_));
            if (!stmt_ || mysql_stmt_prepare(stmt_.get(),query,sizeof(query)-1)) return false;
        }
        auto* q=stmt_.get();
        MYSQL_BIND in[2]{}, result[2]{};
        unsigned long len=static_cast<unsigned long>(std::strlen(name));
        if (!len) return false;
        in[0].buffer_type=MYSQL_TYPE_STRING;
        in[0].buffer=const_cast<char*>(name);
        in[0].buffer_length=len; in[0].length=&len;
        in[1].buffer_type=MYSQL_TYPE_LONG; in[1].buffer=&group; in[1].is_unsigned=true;
        unsigned id=0, deleted=0;
        for (auto& r : result) { r.buffer_type=MYSQL_TYPE_LONG; r.is_unsigned=true; }
        result[0].buffer=&id; result[1].buffer=&deleted;
        if (mysql_stmt_bind_param(q,in) || mysql_stmt_execute(q) ||
            mysql_stmt_bind_result(q,result) || mysql_stmt_store_result(q)) return false;
        int status=0;
        bool complete=true;
        while ((status=mysql_stmt_fetch(q))==0)
            if (!out.add(id,deleted)) complete=false;
        return !mysql_stmt_free_result(q) && status==MYSQL_NO_DATA && complete;
    }
public:
    explicit Transaction(MYSQL* mysql):mysql_(mysql){}
    ~Transaction() { if (open_) mysql_rollback(mysql_); }
    enum class Result { Ok, Limit, Stale, Error };
    template<class Write>
    Result run(const char* name, unsigned group, Op op, unsigned id, unsigned stamp,
               const List& cached, Write write) {
        if (mysql_query(mysql_,"SET TRANSACTION ISOLATION LEVEL REPEATABLE READ") ||
            mysql_query(mysql_,"START TRANSACTION")) return Result::Error;
        open_=true;
        List expected, after;
        if (!read(name,group,expected)) return Result::Error;
        if (!(expected==cached)) return Result::Stale;
        if (!expected.change(op,id,stamp)) return Result::Limit;
        if (!write() || !read(name,group,after) || !(after==expected)) return Result::Error;
        if (mysql_commit(mysql_)) return Result::Error;
        open_=false;
        return Result::Ok;
    }
};
} // namespace cqyh::slots
