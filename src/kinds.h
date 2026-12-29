// The game's table of zombie kinds. Whatever spawns a zombie names a kind; its row picks other rows by weight, down to
// one that names a body. We make slow kinds pick runners.
#pragma once
#include <cstdint>
#include <string_view>
#include <vector>

namespace kinds {
struct Pick {
    uint8_t type;  // 0: another row, 1: a body
    void* table;
    uint64_t row;
    void* bodies;
    uint64_t body;
    float weight;
};

static_assert(sizeof(Pick) == 48);

template <class T>
struct Array {
    T* data;
    int num, max;
};

struct Row {
    void* type;
    Array<Pick> picks;
};

struct Entry {
    uint64_t name;
    Row* row;
    int next, slot;
};

using Rows = Array<Entry>;

struct Change {
    uint64_t row;
    int at;
    Pick was;
};

constexpr const char* kSlow[] = {"Shambler_Any",         "Shambler_Adult",      "Shambler_Adult_M",
                                 "Shambler_Adult_F",     "Walker_Any",          "Walker_Adult",
                                 "Walker_Adult_Male",    "Walker_Adult_Female", "Walker_Adult_Prime",
                                 "Walker_Adult_M_Prime", "Walker_Adult_F_Prime"};

inline Array<Pick>* Picks(Rows& rows, uint64_t name) {
    for (int i = 0; i < rows.num && i < 1000; ++i)
        if (rows.data[i].name == name && rows.data[i].row) return &rows.data[i].row->picks;
    return nullptr;
}

// name: turns text into the game's number for it.
template <class F>
std::vector<Change> Swap(void* table, Rows& rows, F name) {
    std::vector<Change> r;
    const uint64_t any = name("Runner_Any"), prime = name("Runner_Adult_Prime");
    if (!Picks(rows, any)) return r;
    for (const char* slow : kSlow) {
        const uint64_t row = name(slow),
                       to = std::string_view(slow).ends_with("_Prime") && Picks(rows, prime) ? prime : any;
        auto* p = Picks(rows, row);
        for (int i = 0; p && i < p->num && i < 100; ++i) {
            Pick& x = p->data[i];
            r.push_back({row, i, x});
            x.type = 0;
            x.table = table;
            x.row = to;
        }
    }
    return r;
}

inline void Undo(Rows& rows, const std::vector<Change>& all) {
    for (auto& c : all)
        if (auto* p = Picks(rows, c.row); p && c.at < p->num) p->data[c.at] = c.was;
}
}  // namespace kinds
