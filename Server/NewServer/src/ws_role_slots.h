#pragma once
#include <cstdint>
#include "role_def.h"

namespace cqyh::slots {
enum class Op { Create, Mark, Restore, Purge };
struct Counts {
    unsigned live = 0, pending = 0;
    bool take(bool removed) {
        auto& n = removed ? pending : live;
        if (n >= (removed ? MAX_DELETE_ROLE_PER_USER : MAX_USABLE_ROLE_PER_USER))
            return false;
        ++n;
        return true;
    }
};

// Also checks the identities behind the counts. A stale session must not
// mutate a different list just because the two lists have the same size.
struct List {
    struct Row { unsigned id, deleted; };
    Row rows[MAX_ROLE_PER_USER]{};
    unsigned size = 0;
    unsigned find(unsigned id) const {
        for (unsigned i=0; i<size; ++i) if (rows[i].id==id) return i;
        return size;
    }
    bool add(unsigned id, unsigned deleted) {
        if (!id || size>=MAX_ROLE_PER_USER || find(id)!=size) return false;
        rows[size++] = {id,deleted};
        return true;
    }
    bool operator==(const List& other) const {
        if (other.size!=size) return false;
        for (unsigned i=0; i<size; ++i) {
            unsigned j=other.find(rows[i].id);
            if (j==size || rows[i].deleted!=other.rows[j].deleted) return false;
        }
        return true;
    }
    bool valid() const {
        Counts c;
        for (unsigned i=0; i<size; ++i) if (!c.take(rows[i].deleted!=0)) return false;
        return true;
    }
    bool change(Op op, unsigned id, unsigned stamp) {
        if (!valid()) return false;
        unsigned i=find(id);
        if (op==Op::Create) return add(id,0) && valid();
        if (i==size) return false;
        if (op==Op::Mark) {
            if (rows[i].deleted || !stamp) return false;
            rows[i].deleted=stamp;
        } else {
            if (!rows[i].deleted) return false;
            if (op==Op::Restore) rows[i].deleted=0;
            else if (op==Op::Purge) rows[i]=rows[--size];
            else return false;
        }
        return valid();
    }
};
} // namespace cqyh::slots
