// Adapted 2026-12-16 from Modmee/modmee-character-editor a6634d8 skin.inc + plugin.cpp. GPL-3.0-or-later, see third_party/modmee/. Direct per-actor sort only, no hooks.
const Site S_SK_SORT{0x027BF6C0,
                     {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xec, 0x78, 0x07, 0x00, 0x00}};
const Site S_SK_FIND{0x00ECA500, {0x44, 0x8b, 0x05, 0x69, 0xbe, 0xb0, 0x09, 0x45, 0x85, 0xc0, 0x74, 0x29, 0x89, 0xc8, 0x31, 0xd2}};
const Site S_SK_ALLOC16{0x04F97130, {0xba, 0x10, 0x00, 0x00, 0x00, 0xe9, 0x36, 0x50, 0xe0, 0xff}};  // mov edx,16; jmp alloc(size, align)
constexpr uintptr_t RVA_SK_BUCKETS = 0x0A9D6368, RVA_SK_NBUCKETS = 0x0A9D6370, RVA_SK_COUNT = 0x0A9D6378, RVA_SK_RECORDS = 0x0A9D7548;
constexpr size_t SK_PRE = 0x58, SK_REF = 0x80, SK_LAY = 0x60, SK_MAT = 0xB0;
constexpr int SK_ZONES = 5;
constexpr int SK_KINDS = 2;      // 0 darker, 1 lighter
constexpr int SK_N = SK_ZONES * SK_KINDS;
constexpr int SK_SLOT = 13;      // the game's second mode-4 slot (12 = flush, 13 = pigment; group 12..14 holds 3 per zone)
constexpr float SK_DMEL = 0.5f;  // melanin shift at 100 %: 0.5 is the whole width of the shader's melanin axis
constexpr uint32_t SK_TEMPLATE = 0xA4EEE66A;  // a game preset: zone 0, one mode-4 layer in slot 12 (flush)

// ---- the permanent block (outside this DLL: survives core rebuilds) ----------------------------------------
constexpr uint64_t SK_BLOCK_MAGIC = 0x314B534545444F4DULL;  // "MODEESK1"
struct SkBlock {
    uint64_t magic;
    uint64_t size;
    uintptr_t rec_base;  // the game's record array base when our presets were placed
    uint32_t hash[SK_N];          // our preset names
    uint32_t lay_hash[SK_N], mat_hash[SK_N];
    uint32_t placed;              // 1 = records written
    uint32_t pad;
    uintptr_t pre[SK_N];          // where our preset records are (index-aligned to the game's array)
    alignas(16) uint8_t ref[SK_N][SK_REF];
    alignas(16) uint8_t lay[SK_N][SK_LAY];
    alignas(16) uint8_t mat[SK_N][SK_MAT];
    alignas(16) uint8_t area[1];  // preset records go here (placed at base + k * 0x58)
};
SkBlock* g_skb = nullptr;
SkBlock* g_warm = nullptr;
// Keep the original block layout across reloads. Tone and warmth travel together
// as one atomic value. A plain tone from an older save still means neutral warmth.
int sk_pair(int tone, int warmth) {
    return std::clamp(tone,-100,100) + 256*std::clamp(warmth,-100,100);
}
int sk_warm(int pair) {
    const int v=std::clamp(pair,-25700,25700);
    return (v+(v>=0?128:-128))/256;
}
int sk_tone(int pair) { return std::clamp(pair-sk_warm(pair)*256,-100,100); }

constexpr size_t SK_BLOCK_BYTES = 0x10000;
constexpr int SK_ZMASK = 0x17;  // zones we add to: 0 head, 1 upper, 2 lower, 4 (3 is hair and the like: it went grey)
std::atomic<int> g_sk_zmask{SK_ZMASK};
std::atomic<int> g_sk_on{0};
std::atomic<int> g_sk_log{0};
std::atomic<int> g_sk_first{1};  // ours ahead of the game's own presets (0 = behind them, as it was: for comparing)
std::atomic<int> g_sk_order{1};  // in a zone the game's own tint layers fill: the weakest gives way to ours (0 = whichever comes last, as it was: for comparing)
std::atomic<uint32_t> g_sk_calls{0}, g_sk_adds{0}, g_sk_faults{0}, g_sk_full{0}, g_sk_ordered{0};
int sk_zpack(const int (&z)[3])
{
    int out = 0;
    for (int i = 0; i < 3; ++i)
        out |= (std::clamp(z[i], -100, 100) & 0xFF) << (8 * i);
    return out;
}
int sk_zof(int packed, int i) { return static_cast<int>(static_cast<int8_t>((packed >> (8 * i)) & 0xFF)); }
int sk_zone_extra(int zones, int zone)
{
    return !zones ? 0 : zone == 0 ? sk_zof(zones, 0) : zone == 1 || zone == 4 ? sk_zof(zones, 1) : zone == 2 ? sk_zof(zones, 2) : 0;
}
int sk_zone_tone(int tone, int shift, int zone, int zones = 0)
{
    // One correction for the entire body. Leave the head and hair alone (bodysteal: a skin match's own amount per zone).
    const int t = zone == 1 || zone == 2 || zone == 4 ? tone + shift : tone;
    return zones || t != tone ? std::clamp(t + sk_zone_extra(zones, zone), -100, 100) : tone;
}

struct SkList {
    uint32_t cap, count;
    uint32_t* data;
};

uintptr_t sk_find(uint32_t h)
{
    if (!site_ok(S_SK_FIND))
        return 0;
    __try {
        return reinterpret_cast<uintptr_t (*)(uint32_t)>(g_base + S_SK_FIND.rva)(h);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}
int sk_zone_of(uintptr_t pre)
{
    uint8_t z = 0xFF;
    return rd(pre + 0x50, z) ? z : -1;
}
struct SkTint {
    int layers = 0;        // tint layers
    bool only = false;     // it has a layer in no other slot (so its place in the list matters to the tint places only)
    bool pigment = false;  // a layer shifts melanin or its blend (a tan); otherwise hemoglobin only (a flush)
    float weight = 0;      // how far its strongest layer moves the skin at this strength, in the shader's own axes
};
constexpr int SK_ORD_MAX = 16;    // tint-only presets of one zone looked at; a zone with more keeps the game's order
constexpr uint32_t SK_ORD_LIST = 1024;  // a preset list longer than this is not looked at
bool sk_tint_of(uintptr_t pre, uint32_t pct, SkTint& t)  // false: the record cannot be read
{
    int8_t slot[29] = {};
    uintptr_t refs = 0;
    t = SkTint{};
    if (!safe_read(pre + 0x18, slot, sizeof slot) || !rd(pre + 0x40, refs))
        return false;
    t.only = true;
    const float share = static_cast<float>(std::min<uint32_t>(pct, 100)) / 100.0f;
    for (int s = 0; s < 29; ++s) {
        const int8_t i = slot[s];
        if (i < 0)
            continue;
        if (s < 12 || s > 14) {
            t.only = false;
            continue;
        }
        uint8_t on = 0;
        uintptr_t lay = 0, mat = 0;
        if (refs < 0x10000 || !rd(refs + size_t(i) * SK_REF + 0x75, on) || !rd(refs + size_t(i) * SK_REF + 0x60, lay))
            return false;
        if (on != 1 || !lay)
            continue;
        if (!rd(lay + 0x40, mat))
            return false;
        if (!mat)
            continue;
        float opa = 1.0f, d[3] = {};  // the ref's opacity; the material's melanin, melanin blend and hemoglobin shifts
        if (!rd(refs + size_t(i) * SK_REF + 0x6C, opa) || !safe_read(mat + 0x80, d, sizeof d))
            return false;
        if (!std::isfinite(opa) || !std::isfinite(d[0]) || !std::isfinite(d[1]) || !std::isfinite(d[2]))
            return false;
        const float k = share * std::clamp(opa, 0.0f, 1.0f);
        // the shader reads its table at (2 x melanin, blend, hemoglobin), each held to 0..1
        const float u = std::clamp(2.0f * d[0] * k, -1.0f, 1.0f), v = std::clamp(d[1] * k, -1.0f, 1.0f), w = std::clamp(d[2] * k, -1.0f, 1.0f);
        t.weight = std::max(t.weight, std::sqrt(u * u + v * v + w * w));
        t.pigment = t.pigment || d[0] != 0.0f || d[1] != 0.0f;
        ++t.layers;
    }
    return true;
}
// The first n entries of a preset list with its percents, for the zones in 'zones' (bits): in a zone whose own presets
// bring three tint layers or more, the tint-only presets change places among themselves - pigment first, then by weight,
// equals in the order they came - so the sorter, which fills a zone's three tint places in list order, leaves out the
// weakest. Nothing else moves: every other entry keeps its index, and a zone with a record that cannot be read, or with
// more tint-only presets than SK_ORD_MAX, stays as it came. Returns the zones (bits) where something changed place.
// The caller owns both lists and has made sure each holds n entries.
uint8_t sk_order_tints(SkList* pres, SkList* ops, uint32_t n, int zones, int reserve)
{
    struct Ent {
        uint32_t at, hash, pct;
        float weight;
        bool pigment;
    };
    if (!n || n > SK_ORD_LIST || !zones)
        return 0;
    Ent e[SK_ZONES][SK_ORD_MAX];
    int cnt[SK_ZONES] = {}, layers[SK_ZONES] = {};
    bool skip[SK_ZONES] = {};
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t h = pres->data[i];
        const uintptr_t pre = h ? sk_find(h) : 0;
        if (!pre)
            continue;  // not in the game's table: the sorter finds nothing either
        const int z = sk_zone_of(pre);
        if (z < 0 || z >= SK_ZONES || !(zones & (1 << z)) || skip[z])
            continue;
        SkTint t;
        if (!sk_tint_of(pre, ops->data[i], t)) {
            skip[z] = true;
            continue;
        }
        if (!t.layers)
            continue;
        layers[z] += t.layers;
        if (!t.only)
            continue;  // it brings other layers too: it keeps its place, and its tint layers count
        if (cnt[z] == SK_ORD_MAX) {
            skip[z] = true;
            continue;
        }
        e[z][cnt[z]++] = Ent{i, h, ops->data[i], t.weight, t.pigment};
    }
    uint8_t changed = 0;
    for (int z = 0; z < SK_ZONES; ++z) {
        const int c = cnt[z];
        if (skip[z] || layers[z] <= 3 - reserve || c < 2)
            continue;
        uint32_t at[SK_ORD_MAX];  // the places these presets hold in the list, rising
        for (int i = 0; i < c; ++i)
            at[i] = e[z][i].at;
        for (int i = 1; i < c; ++i) {  // insertion sort: equals keep their order
            const Ent x = e[z][i];
            int j = i;
            while (j > 0 && (x.pigment != e[z][j - 1].pigment ? x.pigment : x.weight > e[z][j - 1].weight)) {
                e[z][j] = e[z][j - 1];
                --j;
            }
            e[z][j] = x;
        }
        bool moved = false;
        for (int i = 0; i < c; ++i)
            moved = moved || e[z][i].at != at[i];
        if (!moved)
            continue;
        for (int i = 0; i < c; ++i) {
            pres->data[at[i]] = e[z][i].hash;
            ops->data[at[i]] = e[z][i].pct;
        }
        changed |= static_cast<uint8_t>(1 << z);
    }
    return changed;
}

// ---- on game threads: the sorter is about to sort one appearance's presets ------------------------------------------
// r[0] r9 = percents, r[1] r8 = presets, r[2] rdx = group percents, r[3] rcx = groups, r[4] return address,
// r[9] = the texture list (item + 0x240), r[10] = model value, r[11] = where the 5 stacks go (appearance + 0x220)
SkBlock* sk_block_find(bool warm=false)
{
    char v[40] = {};
    if (!GetEnvironmentVariableA(warm ? "LMPROTO_WARM_BLOCK" : "LMPROTO_SKIN_BLOCK", v, sizeof v))
        return nullptr;
    const auto a = static_cast<uintptr_t>(_strtoui64(v, nullptr, 16));
    uint64_t m = 0;
    if (a < 0x10000 || !readable(a, SK_BLOCK_BYTES) || !rd(a, m) || m != SK_BLOCK_MAGIC)
        return nullptr;
    return reinterpret_cast<SkBlock*>(a);
}
// The game finds a preset as records + index * 0x58 with a 32-bit index: our records must sit above the array, at a
// whole number of records from it, within 0x58 * 4G. A free 64 KB region above the array is taken for that.
SkBlock* sk_block_alloc(uintptr_t base)
{
    MEMORY_BASIC_INFORMATION mbi{};
    uintptr_t a = (base + 0x100000 + 0xFFFF) & ~uintptr_t(0xFFFF);
    const uintptr_t limit = base + uintptr_t(0x58) * 0xFFFF0000ull;
    for (int n = 0; n < 200000 && a < limit; ++n) {
        if (!VirtualQuery(reinterpret_cast<const void*>(a), &mbi, sizeof mbi))
            return nullptr;
        const uintptr_t rb = reinterpret_cast<uintptr_t>(mbi.BaseAddress), re = rb + mbi.RegionSize;
        if (mbi.State == MEM_FREE) {
            const uintptr_t s = (std::max(a, rb) + 0xFFFF) & ~uintptr_t(0xFFFF);
            if (s + SK_BLOCK_BYTES <= re)
                if (void* p = VirtualAlloc(reinterpret_cast<void*>(s), SK_BLOCK_BYTES, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE))
                    return static_cast<SkBlock*>(p);
        }
        if (re <= a)
            break;
        a = re;
    }
    return nullptr;
}
uint32_t sk_name(const char* what, int i)
{
    char b[64];
    snprintf(b, sizeof b, "lmproto_skin_%s_%d", what, i);
    return morph::hash(b);
}
uintptr_t sk_game_alloc(size_t n)  // the game's own allocator (16-aligned), as its table code uses for nodes
{
    __try {
        return reinterpret_cast<uintptr_t (*)(size_t)>(g_base + S_SK_ALLOC16.rva)(n);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}
// Write our records from the template (one of the game's own mode-4 presets) and enter them in the game's table.
std::string sk_register_block(SkBlock*& block, bool warm)
{
    if (!site_ok(S_SK_FIND) || !site_ok(S_SK_ALLOC16))
        return "the preset look-up is not what this build expects";
    uintptr_t base = 0, buckets = 0;
    uint32_t nb = 0, cnt = 0;
    if (!rd(g_base + RVA_SK_RECORDS, base) || !rd(g_base + RVA_SK_BUCKETS, buckets) || !rd(g_base + RVA_SK_NBUCKETS, nb) ||
        !rd(g_base + RVA_SK_COUNT, cnt) || base < 0x10000 || buckets < 0x10000 || nb == 0 || nb > 0x100000)
        return "the preset table is not filled yet";
    const uintptr_t tp = sk_find(SK_TEMPLATE);
    if (!tp || !readable(tp, SK_PRE))
        return "the template preset is not in the table";
    int8_t slots[29];
    uintptr_t refs = 0;
    if (!safe_read(tp + 0x18, slots, sizeof slots) || slots[12] < 0 || !rd(tp + 0x40, refs) || !readable(refs + size_t(slots[12]) * SK_REF, SK_REF))
        return "the template preset has no layer in slot 12";
    const uintptr_t tref = refs + size_t(slots[12]) * SK_REF;
    uintptr_t tlay = 0, tmat = 0;
    if (!rd(tref + 0x60, tlay) || !readable(tlay, SK_LAY) || !rd(tlay + 0x40, tmat) || !readable(tmat, SK_MAT))
        return "the template's layer or material is not readable";
    if (!block)
        block = sk_block_find(warm);
    if (!block) {
        block = sk_block_alloc(base);
        if (!block)
            return "no free memory above the game's preset array";
        memset(block, 0, SK_BLOCK_BYTES);
        block->magic = SK_BLOCK_MAGIC;
        block->size = SK_BLOCK_BYTES;
        char v[40];
        snprintf(v, sizeof v, "%llx", static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(block)));
        SetEnvironmentVariableA(warm ? "LMPROTO_WARM_BLOCK" : "LMPROTO_SKIN_BLOCK", v);
    }
    SkBlock& B = *block;
    // place the preset records: base + k * 0x58, inside our area (a new spot when the game's array moved)
    const bool write = !B.placed || B.rec_base != base;  // records already written stay as they are (builds may read them)
    if (write) {
        const uintptr_t area = reinterpret_cast<uintptr_t>(B.area), end = reinterpret_cast<uintptr_t>(block) + SK_BLOCK_BYTES;
        uintptr_t from = area;
        if (B.placed)  // keep the old copies as they are (built stacks may point at them): place after them
            from = B.pre[SK_N - 1] + SK_PRE;
        if (from <= base)
            return "our block is below the game's array";
        uintptr_t k = (from - base + SK_PRE - 1) / SK_PRE;
        uintptr_t first = base + k * SK_PRE;
        if ((first & 7) != 0) {  // the array's records are 8-aligned; keep ours so too
            for (int i = 0; i < 8 && (first & 7); ++i)
                first = base + (++k) * SK_PRE;
        }
        if ((first & 7) || first + SK_N * SK_PRE > end || k + SK_N > 0xFFFFFFFFull)
            return "no index-aligned room for our presets";
        for (int i = 0; i < SK_N; ++i)
            B.pre[i] = first + size_t(i) * SK_PRE;
        B.rec_base = base;
    }
    for (int z = 0; z < SK_ZONES && write; ++z)
        for (int kind = 0; kind < SK_KINDS; ++kind) {
            const int i = z * SK_KINDS + kind;
            B.hash[i] = sk_name(warm ? (kind ? "cool" : "warm") : kind ? "light" : "dark", z);
            B.lay_hash[i] = sk_name(warm ? (kind ? "cool_layer" : "warm_layer") : kind ? "light_layer" : "dark_layer", z);
            B.mat_hash[i] = sk_name(warm ? (kind ? "cool_mat" : "warm_mat") : kind ? "light_mat" : "dark_mat", z);
            uint8_t* m = B.mat[i];
            uint8_t* l = B.lay[i];
            uint8_t* f = B.ref[i];
            auto* p = reinterpret_cast<uint8_t*>(B.pre[i]);
            if (!safe_read(tmat, m, SK_MAT) || !safe_read(tlay, l, SK_LAY) || !safe_read(tref, f, SK_REF) || !safe_read(tp, p, SK_PRE))
                return "the template could not be copied";
            // material: no textures, our melanin shift, full strength, mode 4
            for (int t = 0; t < 3; ++t) {
                memset(m + t * 0x10, 0, 8);  // texture name
                m[t * 0x10 + 8] = 0;         // enable
            }
            const float flush = warm ? (kind ? -0.15f : 0.15f) : 0.f;
            const float dmel = warm ? 0.f : kind ? -SK_DMEL : SK_DMEL, zero = 0.f, one = 1.f;
            memcpy(m + 0x74, &B.mat_hash[i], 4);
            memcpy(m + 0x78, &one, 4);
            memcpy(m + 0x7C, &zero, 4);
            memcpy(m + 0x80, &dmel, 4);
            memcpy(m + 0x84, &zero, 4);
            memcpy(m + 0x88, &flush, 4);
            memcpy(m + 0xA0, &one, 4);
            m[0xA8] = 4;
            // layer: mask off, our material
            memset(l + 0x00, 0, 8);
            l[0x08] = 0;
            const uintptr_t mp = reinterpret_cast<uintptr_t>(m);
            memcpy(l + 0x40, &mp, 8);
            memcpy(l + 0x48, &B.lay_hash[i], 4);
            memcpy(l + 0x4C, &B.mat_hash[i], 4);
            memcpy(l + 0x50, &one, 4);
            l[0x5C] = 4;
            l[0x5D] = static_cast<uint8_t>(z);
            // layer entry of the preset: no mask override, our layer, full strength, our slot, on
            memset(f + 0x18, 0, 8);
            f[0x20] = 0;
            const uintptr_t lp = reinterpret_cast<uintptr_t>(l);
            memcpy(f + 0x60, &lp, 8);
            memcpy(f + 0x68, &B.lay_hash[i], 4);
            memcpy(f + 0x6C, &one, 4);
            const uint8_t slot = warm ? 12 : SK_SLOT;
            f[0x74] = slot;
            f[0x75] = 1;
            // preset: one entry, in our slot, our name and zone
            memset(p + 0x18, 0xFF, 29);
            p[0x18 + slot] = 0;
            const uint32_t one_u = 1;
            memcpy(p + 0x38, &one_u, 4);
            memcpy(p + 0x3C, &one_u, 4);
            const uintptr_t fp = reinterpret_cast<uintptr_t>(f);
            memcpy(p + 0x40, &fp, 8);
            memcpy(p + 0x48, &B.hash[i], 4);
            p[0x50] = static_cast<uint8_t>(z);
        }
    B.placed = 1;
    // enter the ones the game's look-up does not find yet (new node at the head of its bucket: readers see the old
    // list or the new one, never a half node; the game's own allocator, so the game's clear frees them as its own)
    int added = 0, there = 0;
    for (int i = 0; i < SK_N; ++i) {
        const uintptr_t got = sk_find(B.hash[i]);
        if (got == B.pre[i]) {
            ++there;
            continue;
        }
        if (got)
            return "one of our names is taken by a game preset";
        const uint64_t k = (B.pre[i] - base) / SK_PRE;
        const uintptr_t node = sk_game_alloc(0x10);
        if (!node)
            return "the game's allocator gave no node";
        const uint32_t b = B.hash[i] % nb;
        uintptr_t head = 0;
        if (!rd(buckets + size_t(b) * 8, head))
            return "the bucket array is not readable";
        *reinterpret_cast<uint32_t*>(node) = B.hash[i];
        *reinterpret_cast<uint32_t*>(node + 4) = static_cast<uint32_t>(k);
        *reinterpret_cast<uintptr_t*>(node + 8) = head;
        _mm_sfence();
        InterlockedExchangePointer(reinterpret_cast<void* volatile*>(buckets + size_t(b) * 8), reinterpret_cast<void*>(node));
        InterlockedIncrement(reinterpret_cast<volatile LONG*>(g_base + RVA_SK_COUNT));
        ++added;
        if (sk_find(B.hash[i]) != B.pre[i])
            return "entered, but the look-up does not return our record";
    }
    logf("skin: %d presets entered, %d were there (table %u buckets, %u entries; array %p; ours from %p, block %p)", added, there, nb,
         cnt + added, reinterpret_cast<void*>(base), reinterpret_cast<void*>(B.pre[0]), static_cast<void*>(block));
    return "";
}


std::string sk_register() {
    const auto why=sk_register_block(g_skb,false);
    if (!why.empty()) return why;
    return sk_register_block(g_warm,true);
}

// ---- building a person's appearance again (script thread) -----------------------------------------------------------
using SkSortFn = void (*)(SkList*, SkList*, SkList*, SkList*, uint64_t, uint64_t, uintptr_t*);
bool sk_call_sort(SkList* g, SkList* gp, SkList* p, SkList* o, uint64_t tex, uint64_t model, uintptr_t* out)
{
    __try {
        reinterpret_cast<SkSortFn>(g_base + S_SK_SORT.rva)(g, gp, p, o, tex, model, out);  // through our stub: ours is added
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
SkList g_sk_notex{0, 0, nullptr};  // no texture list: enough for a build that holds only our layer (it has no mask)
std::atomic<uint32_t> g_sk_swaps{0}, g_sk_old{0}, g_sk_crowd{0};

bool sk_is_ours(uint32_t h, int& idx)
{
    if (!g_skb || !h)
        return false;
    for (int i = 0; i < SK_N; ++i)
        if (g_warm && g_warm->hash[i] == h) {
            idx = SK_N+i;
            return true;
        } else if (g_skb->hash[i] == h) {
            idx = i;
            return true;
        }
    return false;
}
// What an appearance holds now, read from its built stacks: the game's own presets with their strengths (in the order the
// game sorted them) and our tone if it is there. A stack holds {preset record, strength} per entry, 16 bytes each, the
// count at +0x1D0, at most 29 (0x10D5320).
constexpr int SK_GAME_MAX = 150;
struct SkAppRead {
    uintptr_t stacks[SK_ZONES] = {};
    uint32_t pre[SK_GAME_MAX] = {}, op[SK_GAME_MAX] = {};
    int n = 0;           // the game's own entries
    int dirty = 0;  // zones with a missing, wrong or duplicate layer
    int tints[SK_ZONES] = {};  // tint layers the game's own presets bring to each zone (three fit)
    int desired[SK_ZONES][2] = {};
    int left_out = 0;          // zones (bits) where ours stands behind three of those: the game left it out there
};
// How many tint layers (the game's slots 12-14) a preset brings to its zone's stack, as 0x51EE7B0 counts them: the slot
// has a layer ref, the ref is on, and it has its layer and that its material. -1: the record cannot be read.
int sk_tints_of(uintptr_t pre)
{
    int8_t slot[3] = {};
    uintptr_t refs = 0;
    if (!safe_read(pre + 0x18 + 12, slot, sizeof slot) || !rd(pre + 0x40, refs))
        return -1;
    int n = 0;
    for (int8_t i : slot) {
        if (i < 0)
            continue;
        uint8_t on = 0;
        uintptr_t lay = 0, mat = 0;
        if (refs < 0x10000 || !rd(refs + size_t(i) * SK_REF + 0x75, on) || !rd(refs + size_t(i) * SK_REF + 0x60, lay))
            return -1;
        if (on != 1 || !lay)
            continue;
        if (!rd(lay + 0x40, mat))
            return -1;
        if (mat)
            ++n;
    }
    return n;
}
bool sk_read_app(uintptr_t app, SkAppRead& a, int want, int shift, int zones = 0, int warmZones = 0, bool protectNative=false)
{
    a = SkAppRead{};
    if (!safe_read(app + 0x220, a.stacks, sizeof a.stacks))
        return false;
    const int zm = g_sk_zmask.load();
    for (int z = 0; z < SK_ZONES; ++z) {
        const uintptr_t s = a.stacks[z];
        const bool enabled = (zm & (1 << z)) != 0;
        auto& expected=a.desired[z];
        expected[0]=enabled ? sk_zone_tone(sk_tone(want), shift, z, zones) : 0;
        expected[1]=enabled ? std::clamp(sk_warm(want)+sk_zone_extra(warmZones,z),-100,100) : 0;
        bool found[2] = {};
        int observed[2] = {};
        if (!s) {
            if (expected[0] || expected[1]) a.dirty |= 1 << z;
            continue;
        }
        int32_t cnt = 0;
        if (s < 0x10000 || !rd(s + 0x1D0, cnt) || cnt < 0 || cnt > 29)
            return false;
        int taken = 0;  // tint places of this zone filled so far, in the order the game fills them (three in all)
        for (int i = 0; i < cnt; ++i) {
            uintptr_t p = 0;
            float o = 0;
            uint32_t h = 0;
            if (!rd(s + size_t(i) * 16, p) || !rd(s + size_t(i) * 16 + 8, o) || p < 0x10000 || !rd(p + 0x48, h) || !std::isfinite(o))
                return false;
            const int pc = static_cast<int>(std::lround(std::clamp(o, 0.f, 1.f) * 100.f));
            int k = -1;
            if (sk_is_ours(h, k)) {
                const int v = k % SK_KINDS ? -pc : pc;
                const int channel=k/SK_N;
                if ((k%SK_N) / SK_KINDS != z || found[channel])
                    a.dirty |= 1 << z;
                found[channel] = true;
                observed[channel]=v;
                if (taken >= 3)
                    a.left_out |= 1 << z;
                else
                    ++taken;
                continue;
            }
            if (const int t = sk_tints_of(p); t > 0) {
                a.tints[z] += t;
                taken = std::min(3, taken + t);
            }
            if (a.n >= SK_GAME_MAX)
                return false;
            a.pre[a.n] = h;
            a.op[a.n] = static_cast<uint32_t>(pc);
            ++a.n;
        }
        if(protectNative){
            const int free=std::max(0,3-a.tints[z]);
            if(!free)expected[0]=expected[1]=0;
            else if(free==1&&expected[0])expected[1]=0;
        }
        for (int ch = 0; ch < 2; ++ch)
            if (found[ch] != (expected[ch] != 0) || (found[ch]&&observed[ch]!=expected[ch])) a.dirty |= 1 << z;
    }
    return true;
}
// The texture list the appearance was built with (the masks of the game's own layers are looked up in it): the build's
// note of (appearance, entity, item) in the appearance (0x27BE7F0) or in the handler (0x1183200), else what the stub saw.
// The list must still hold as many entries as the appearance took from it.
uint64_t sk_tex_of(uintptr_t ent, uintptr_t h, uintptr_t app)
{
    uint32_t want_n = 0;
    if (!rd(app + 0x2BC, want_n) || want_n > 4096)
        return 0;
    auto ok = [&](uint64_t tex) -> bool {
        uint32_t n = 0;
        uintptr_t d = 0;
        return tex > 0x10000 && rd(tex + 4, n) && n == want_n && rd(tex + 8, d) && (!n || (d > 0x10000 && readable(d, size_t(n) * 4)));
    };
    uintptr_t c[3] = {};
    if (safe_read((app + 0x317) & ~uintptr_t(0xF), c, sizeof c) && c[0] == app && c[1] == ent && c[2] > 0x10000 && ok(c[2] + 0x240))
        return c[2] + 0x240;
    if (safe_read((h + 0x9E7) & ~uintptr_t(0xF), c, sizeof c) && c[0] == h && c[1] == ent && c[2] > 0x10000 && ok(c[2] + 0x240))
        return c[2] + 0x240;
    return 0;
}
// Per appearance: at most one build every 0.12 s (a slider being dragged), and the same tone at most 3 times in 10 s (one
// that does not stay is left alone, and said once).
struct SkLim {
    uintptr_t app = 0;
    int want = 0, shift = 0, n = 0;
    double t0 = 0, last = -1e9;
    bool said = false;
};
SkLim g_sk_lim[48];
int sk_limit(uintptr_t app, int want, int shift)  // 0 go, 1 wait a moment, 2 given up for now
{
    SkLim* e = nullptr;
    for (auto& x : g_sk_lim)
        if (x.app == app)
            e = &x;
    if (!e) {
        e = &g_sk_lim[0];
        for (auto& x : g_sk_lim)
            if (x.last < e->last)
                e = &x;
        *e = SkLim{};
        e->app = app, e->want = want, e->t0 = g_now;
    }
    if (e->want != want || e->shift != shift || g_now - e->t0 > 10.0)
        e->want = want, e->shift = shift, e->n = 0, e->t0 = g_now, e->said = false;
    if (g_now - e->last < 0.12)
        return 1;
    if (e->n >= 3) {
        if (!e->said) {
            e->said = true;
            logf("skin tone: appearance %p does not keep the tone %d %% (built 3 times) - left alone for now", reinterpret_cast<void*>(app), sk_tone(want));
        }
        return 2;
    }
    ++e->n;
    e->last = g_now;
    return 0;
}
enum SkRes { SK_OK, SK_DONE, SK_NOAPP, SK_BUSY, SK_UNREAD, SK_NOTEX, SK_WAIT, SK_GAVEUP, SK_FAULT, SK_MOVED };
// The person's appearance as they show it now gets the tone 'want' (0: the game's own): built again from what it holds,
// with ours added, and the new stacks put in - each only if the game did not put another there meanwhile. The old stacks
// are not freed (the renderer may still hold them this frame): a few KB per change.
int sk_apply(uintptr_t ent, uint64_t model, int want, int shift = 0, int zones = 0, int warmZones = 0, bool protectNative=false)
{
    uintptr_t h = 0, app = 0;
    if (!rd(ent + 0x28, h) || h < 0x10000 || !rd(h + 0x150, app) || app < 0x10000)
        return SK_NOAPP;
    uint8_t st = 0;
    if (!rd(app + 0x3A2, st) || !(st & 2))
        return SK_BUSY;  // its overlay stage has not run yet: the stub adds ours when it does
    static SkAppRead a;  // script thread only
    if (!sk_read_app(app, a, want, shift, zones,warmZones,protectNative))
        return SK_UNREAD;
    const bool left_out = !protectNative && a.left_out && g_sk_first.load(std::memory_order_relaxed);
    if (left_out) a.dirty |= a.left_out;
    if (!a.dirty)
        return SK_OK;
    uint64_t tex = 0;
    if (a.n) {  // the game's own layers have masks: the list they were built with
        tex = sk_tex_of(ent, h, app);
        if (!tex)
            return SK_NOTEX;
    } else
        tex = reinterpret_cast<uint64_t>(&g_sk_notex);
    if (const int l = sk_limit(app, want, static_cast<int>(uint32_t(shift^zones)+31u*uint32_t(warmZones))))
        return l == 1 ? SK_WAIT : SK_GAVEUP;
    static uint32_t pre[SK_GAME_MAX + 16], op[SK_GAME_MAX + 16], grp[4], gp[4];
    memcpy(pre, a.pre, size_t(a.n) * 4);
    memcpy(op, a.op, size_t(a.n) * 4);
    SkList P{SK_GAME_MAX + 16, static_cast<uint32_t>(a.n), pre}, O{SK_GAME_MAX + 16, static_cast<uint32_t>(a.n), op}, G{4, 0, grp}, GP{4, 0, gp};
    uintptr_t out[SK_ZONES] = {};
    uint32_t count=0;
    for(int z:{0,1,2,4}){
        const int v=a.desired[z][0], warmth=a.desired[z][1];
        if(!protectNative&&(v||warmth)) sk_order_tints(&P,&O,a.n,1<<z,int(v!=0)+int(warmth!=0));
    }
    uint32_t ids[8],power[8];
    for(int z:{0,1,2,4}){
        const int v=a.desired[z][0], warmth=a.desired[z][1];
        if(v){ids[count]=g_skb->hash[2*z+(v<0)];power[count++]=abs(v);}
        if(warmth){ids[count]=g_warm->hash[2*z+(warmth<0)];power[count++]=abs(warmth);}
    }
    if(!protectNative){
        memmove(pre+count,pre,a.n*4);
        memmove(op+count,op,a.n*4);
    }
    const int writeAt=protectNative?a.n:0;
    memcpy(pre+writeAt,ids,count*4);
    memcpy(op+writeAt,power,count*4);
    P.count=O.count=a.n+count;
    const bool ok=sk_call_sort(&G,&GP,&P,&O,tex,model,out);
    for(int z:{0,1,2,4})if((a.dirty&(1<<z))&&!out[z]&&(a.desired[z][0]||a.desired[z][1]))return SK_FAULT;    if (!ok) {
        g_sk_faults.fetch_add(1);
        return SK_FAULT;
    }
    uintptr_t now_app = 0;
    if (!rd(h + 0x150, now_app) || now_app != app)
        return SK_MOVED;  // a new appearance came meanwhile (built through the stub: it has ours)
    int put = 0;
    for (int z = 0; z < SK_ZONES; ++z) {
        if (!(a.dirty & (1 << z))) { ++put; continue; }
        auto* slot = reinterpret_cast<void* volatile*>(app + 0x220 + size_t(z) * 8);
        void* const was = reinterpret_cast<void*>(a.stacks[z]);
        if (InterlockedCompareExchangePointer(slot, reinterpret_cast<void*>(out[z]), was) == was) {
            ++put;
            if (was)
                g_sk_old.fetch_add(1);
        }
    }
    g_sk_swaps.fetch_add(1);
    if (left_out && put == SK_ZONES)
        g_sk_crowd.fetch_add(1);
    return put == SK_ZONES ? SK_DONE : SK_MOVED;
}
uint64_t sk_model_of(uintptr_t ent)
{
    uintptr_t arch = 0;
    uint64_t m = 0;
    return ent && rd(ent + 0x20, arch) && arch > 0x10000 && rd(arch + 0x60, m) ? m : 0;
}
struct RawPool {
    uintptr_t storage;
    uint32_t stride;
    uint32_t capacity;
    uint32_t used;
    uint32_t reserved;
    uintptr_t pages;
    uint64_t free_head;
    uintptr_t slots;
    uint32_t mask;
    uint32_t padding;
};
static_assert(sizeof(RawPool) == 0x38);
Entity entity_guid(uintptr_t ent)
{
    alignas(16) Entity out{};
    __try {
        reinterpret_cast<void (*)(void*, Entity*, int)>(g_base + S_ENTITY_TO_GUID.rva)(reinterpret_cast<void*>(ent), &out, 2);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return {};
    }
    return out;
}
uintptr_t ped_ptr_by_handle(Entity h)
{
    uintptr_t pp = 0;
    RawPool raw{};
    if (!h.valid() || !rd(g_base + RVA_PED_POOL, pp) || pp < 0x10000 || !rd(pp, raw) || raw.storage < 0x10000 || raw.slots < 0x10000 ||
        raw.stride < 0x40 || raw.stride > 0x4000 || !raw.capacity || raw.capacity > 16384 || !raw.mask)
        return 0;
    std::vector<uint32_t> st(raw.capacity);
    if (!readable(raw.slots, st.size() * 4) || !safe_read(raw.slots, st.data(), st.size() * 4))
        return 0;
    for (size_t i = 0; i < st.size(); ++i) {
        if ((st[i] & raw.mask) != raw.mask)
            continue;
        const uintptr_t p = raw.storage + i * raw.stride;
        uintptr_t arch = 0;
        if (!rd(p + 0x20, arch) || arch < 0x10000)
            continue;
        const auto g = entity_guid(p);
        if (g == h)
            return p;
    }
    return 0;
}