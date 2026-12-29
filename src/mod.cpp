// Shamblers and walkers become runners. Crawlers stay as they are.
#include <windows.h>
#include "sdk/unchained.h"
#include "sdk/game.h"
#include "kinds.h"

extern char* Unchained_Image;  // the game; tests point it at a stand-in

namespace runners {
static const UnchainedApi* g_api;
static void* g_self;
static bool g_on;
static void* g_table;
static int g_index;  // its number in the game's list of objects
static std::vector<kinds::Change> g_changes;

static char* Base() {
    static char* b = reinterpret_cast<char*>(GetModuleHandleW(nullptr));
    return Unchained_Image ? Unchained_Image : b;
}

template <class T>
static T& At(void* p, size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}

static uint64_t Name(const char* s) {
    uint64_t n = 0;
    reinterpret_cast<void* (*)(uint64_t*, const char*, int)>(Base() + off::FNameCtor)(&n, s, 1);
    return n;
}

static void* Object(int i) {
    char** chunks = At<char**>(Base(), off::ObjectChunks);
    char* chunk = chunks && i < At<int>(Base(), off::ObjectCount) ? chunks[i >> 16] : nullptr;
    if (!chunk) return nullptr;
    char* item = chunk + 0x18ull * (i & 0xffff);
    return At<int>(item, 8) & off::ObjectDead ? nullptr : At<void*>(item, 0);
}

static kinds::Rows& Rows() { return At<kinds::Rows>(g_table, off::TableRows); }

static bool Known() { return g_table && Object(g_index) == g_table; }

static void Find() {
    const int n = At<int>(Base(), off::ObjectCount);
    if (!n) return;
    static const uint64_t table = Name("CDT_AIArchetypes"), plain = Name("DataTable"),
                          merged = Name("CompositeDataTable");
    for (int i = 0; i < n; ++i) {
        void* o = Object(i);
        if (!o || At<uint64_t>(o, off::ObjectName) != table) continue;
        void* c = At<void*>(o, off::ObjectClass);
        const uint64_t type = c ? At<uint64_t>(c, off::ObjectName) : 0;
        if (type != plain && type != merged) continue;
        g_table = o;
        g_index = i;
        return;
    }
}

static void Apply() {
    if (Known() && !g_changes.empty()) return;
    g_changes.clear();
    g_table = nullptr;
    if (*g_api->current_map()) Find();  // the menus lack it
    if (!g_table) return;
    g_changes = kinds::Swap(g_table, Rows(), Name);
    if (!g_changes.empty()) g_api->log(g_self, "runners only");
}

bool Load(const UnchainedApi* api, void* self) {
    g_api = api;
    g_self = self;
    return true;
}

bool Event(int event, intptr_t) {
    switch (event) {
        case UC_ENABLE:
            g_on = true;
            Apply();
            break;
        case UC_DISABLE:
            g_on = false;
            if (Known()) kinds::Undo(Rows(), g_changes);
            g_changes.clear();
            break;
        case UC_TICK:
            if (g_on) Apply();
            break;
    }
    return false;
}
}  // namespace runners

#include "sdk/native.h"
UNCHAINED_NATIVE(runners)
