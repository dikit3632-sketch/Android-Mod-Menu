#include "Hack.hpp"
#include <dlfcn.h>
#include <android/log.h>
#include <imgui.h>
#include <cmath>
#include <vector>
#include <string>
#include <cstring>
#include <cstdio>
#include <cctype>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,  "BRMenu", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "BRMenu", __VA_ARGS__)

namespace Hack {

bool  esp_on = false, esp_box = true, esp_name = true, esp_dist_txt = true, esp_line = false, esp_hp = true;
float esp_dist = 400.f;
float col[4] = { 0.15f, 1.0f, 0.35f, 1.0f };

bool  speed_on = false, freeze_on = false, fly_on = false, god_on = false, inf_jump = false;
float speed_val = 2.0f, fly_val = 6.0f;

bool  veh_esp_on = false, veh_name = true;
int   veh_idx = 0;
std::string veh_status = "-";

bool  fov_on = false, time_on = false, gravity_on = false;
float fov_val = 90.f, time_val = 1.0f, grav_val = -9.81f;

int   class_idx = 0;
std::string status = "boot";
bool  have_saved = false;
float saved[3] = { 0, 0, 0 };

struct Vec3 { float x, y, z; };
struct Il2CppString { void* klass; void* monitor; int32_t length; uint16_t chars[1]; };
struct Il2CppArray  { void* klass; void* monitor; void* bounds; size_t max_length; void* vector[1]; };

// ================= il2cpp ABI =================
typedef void*        (*t_domain_get)();
typedef const void** (*t_domain_asm)(void*, size_t*);
typedef void*        (*t_asm_image)(const void*);
typedef const char*  (*t_image_name)(void*);
typedef size_t       (*t_image_cnt)(void*);
typedef void*        (*t_image_class)(void*, size_t);
typedef const char*  (*t_class_name)(void*);
typedef void*        (*t_class_type)(void*);
typedef void*        (*t_asm_open)(void*, const char*);
typedef void*        (*t_class_from)(void*, const char*, const char*);
typedef void*        (*t_method)(void*, const char*, int);
typedef void*        (*t_invoke)(void*, void*, void**, void**);
typedef void*        (*t_attach)(void*);
typedef void*        (*t_field)(void*, const char*);
typedef void         (*t_field_get)(void*, void*, void*);
typedef void         (*t_field_set)(void*, void*, void*);
typedef void         (*t_field_sget)(void*, void*);
typedef size_t       (*t_field_off)(void*);

static t_domain_get p_domain_get;  static t_domain_asm p_domain_asm;
static t_asm_image  p_asm_image;   static t_image_name p_image_name;
static t_image_cnt  p_image_cnt;   static t_image_class p_image_class;
static t_class_name p_class_name;  static t_class_type p_class_type;
static t_asm_open   p_asm_open;    static t_class_from p_class_from;
static t_method     p_method;      static t_invoke p_invoke;
static t_attach     p_attach;
static t_field      p_class_field; static t_field_get p_fget;
static t_field_set  p_fset;        static t_field_sget p_fsget;
static t_field_off  p_foffset;

static void* g_domain = nullptr;
static void* g_core = nullptr;     // UnityEngine.CoreModule.dll
static void* g_game = nullptr;     // Assembly-CSharp.dll
static bool  g_ready = false;

static std::vector<std::string> g_cands;
static void* g_player_class = nullptr;
static void* g_me = nullptr;

static void* sym(void* h, const char* n) {
    void* p = dlsym(h, n);
    if (!p) LOGE("miss %s", n);
    return p;
}

static bool init() {
    if (g_ready) return true;
    void* h = dlopen("libil2cpp.so", RTLD_NOW);
    if (!h) { status = "no libil2cpp"; return false; }

    p_domain_get  = (t_domain_get)  sym(h, "il2cpp_domain_get");
    p_domain_asm  = (t_domain_asm)  sym(h, "il2cpp_domain_get_assemblies");
    p_asm_image   = (t_asm_image)   sym(h, "il2cpp_assembly_get_image");
    p_image_name  = (t_image_name)  sym(h, "il2cpp_image_get_name");
    p_image_cnt   = (t_image_cnt)   sym(h, "il2cpp_image_get_class_count");
    p_image_class = (t_image_class) sym(h, "il2cpp_image_get_class");
    p_class_name  = (t_class_name)  sym(h, "il2cpp_class_get_name");
    p_class_type  = (t_class_type)  sym(h, "il2cpp_class_get_type");
    p_asm_open    = (t_asm_open)    sym(h, "il2cpp_domain_assembly_open");
    p_class_from  = (t_class_from)  sym(h, "il2cpp_class_from_name");
    p_method      = (t_method)      sym(h, "il2cpp_class_get_method_from_name");
    p_invoke      = (t_invoke)      sym(h, "il2cpp_runtime_invoke");
    p_attach      = (t_attach)      sym(h, "il2cpp_thread_attach");
    p_class_field = (t_field)       sym(h, "il2cpp_class_get_field_from_name");
    p_fget        = (t_field_get)   sym(h, "il2cpp_field_get_value");
    p_fset        = (t_field_set)   sym(h, "il2cpp_field_set_value");
    p_fsget       = (t_field_sget)  sym(h, "il2cpp_field_static_get_value");
    p_foffset     = (t_field_off)   sym(h, "il2cpp_field_get_offset");

    if (!p_domain_get || !p_asm_open || !p_method || !p_invoke) {
        status = "il2cpp symbols missing"; return false;
    }
    g_domain = p_domain_get();
    if (!g_domain) { status = "no domain"; return false; }
    if (p_attach) p_attach(g_domain);

    g_core = p_asm_open(g_domain, "UnityEngine.CoreModule.dll");
    if (!g_core) g_core = p_asm_open(g_domain, "UnityEngine.dll");
    g_game = p_asm_open(g_domain, "Assembly-CSharp.dll");

    g_ready = true;
    status = "il2cpp ready";
    LOGI("domain=%p core=%p game=%p", g_domain, g_core, g_game);
    return true;
}

static void* invoke(void* mth, void* obj, void** params = nullptr) {
    if (!mth || !p_invoke) return nullptr;
    void* exc = nullptr;
    return p_invoke(mth, obj, params, &exc);
}

static void* class_core(const char* name) {
    if (!init() || !g_core) return nullptr;
    return p_class_from(g_core, "UnityEngine", name);
}

static std::string lower(std::string s) {
    for (auto& c : s) c = (char)tolower((unsigned char)c);
    return s;
}

static bool has(const std::string& l, const char* w) {
    return l.find(w) != std::string::npos;
}

static bool match_player(const std::string& s) {
    std::string l = lower(s);
    return has(l, "player") || has(l, "actor") || has(l, "ped") ||
           has(l, "unit")   || has(l, "hero")  || has(l, "character");
}

static bool match_veh(const std::string& s) {
    std::string l = lower(s);
    return has(l, "vehicle") || has(l, "car") || has(l, "truck") ||
           has(l, "bike")    || has(l, "transport") || has(l, "helicopter");
}

// ================= scan =================
static void scan(bool vehicles) {
    if (vehicles) g_cands.clear();
    if (!init() || !p_domain_asm) return;
    size_t n = 0;
    const void** asms = p_domain_asm(g_domain, &n);
    for (size_t a = 0; a < n && g_cands.size() < 96; ++a) {
        void* img = p_asm_image(asms[a]);
        if (!img) continue;
        const char* in = p_image_name(img);
        size_t cnt = p_image_cnt ? p_image_cnt(img) : 0;
        for (size_t i = 0; i < cnt && g_cands.size() < 96; ++i) {
            void* k = p_image_class(img, i);
            if (!k) continue;
            const char* cn = p_class_name(k);
            if (!cn) continue;
            bool ok = vehicles ? match_veh(cn) : match_player(cn);
            if (!ok) continue;
            g_cands.push_back(std::string(in ? in : "?") + " :: " + cn);
        }
    }
    LOGI("scan %s: %zu", vehicles ? "veh" : "player", g_cands.size());
    for (auto& c : g_cands) LOGI("cand %s", c.c_str());
}

static void* resolve(bool vehicles, int idx) {
    if (!init()) return nullptr;
    size_t n = 0;
    const void** asms = p_domain_asm(g_domain, &n);
    int seen = 0;
    for (size_t a = 0; a < n; ++a) {
        void* img = p_asm_image(asms[a]);
        if (!img) continue;
        size_t cnt = p_image_cnt ? p_image_cnt(img) : 0;
        for (size_t i = 0; i < cnt; ++i) {
            void* k = p_image_class(img, i);
            if (!k) continue;
            const char* cn = p_class_name(k);
            if (!cn) continue;
            bool ok = vehicles ? match_veh(cn) : match_player(cn);
            if (!ok) continue;
            if (seen == idx) return k;
            ++seen;
        }
    }
    return nullptr;
}

int candidates() { if (g_cands.empty()) scan(false); return (int)g_cands.size(); }
std::string candidate(int i) {
    if (i < 0 || i >= (int)g_cands.size()) return "";
    return g_cands[i];
}
void DumpClasses() { scan(false); status = "dumped"; }
void DumpVehicles() { scan(true); veh_status = "dumped"; }
int vehCount() { if (g_cands.empty()) scan(true); return (int)g_cands.size(); }
std::string vehName(int i) {
    if (i < 0 || i >= (int)g_cands.size()) return "";
    return g_cands[i];
}

// ================= unity helpers =================
static void* get_camera() {
    static void* mth = nullptr;
    if (!mth) { void* c = class_core("Camera"); if (!c) return nullptr; mth = p_method(c, "get_main", 0); }
    return invoke(mth, nullptr);
}

static void* get_transform(void* obj) {
    static void* mth = nullptr;
    if (!mth) { void* c = class_core("Component"); if (!c) return nullptr; mth = p_method(c, "get_transform", 0); }
    return invoke(mth, obj);
}

static bool pos_of(void* obj, Vec3& out) {
    if (!obj) return false;
    void* tr = get_transform(obj);
    if (!tr) return false;
    static void* mth = nullptr;
    if (!mth) { void* c = class_core("Transform"); if (!c) return false; mth = p_method(c, "get_position", 0); }
    Vec3* v = (Vec3*)invoke(mth, tr);
    if (!v) return false;
    out = *v;
    return true;
}

static bool set_pos(void* obj, Vec3 v) {
    if (!obj) return false;
    void* tr = get_transform(obj);
    if (!tr) return false;
    static void* mth = nullptr;
    if (!mth) { void* c = class_core("Transform"); if (!c) return false; mth = p_method(c, "set_position", 1); }
    void* p[1] = { &v };
    return invoke(mth, tr, p) != nullptr;
}

static bool cam_fwd(Vec3& out) {
    void* cam = get_camera();
    if (!cam) return false;
    void* tr = get_transform(cam);
    if (!tr) return false;
    static void* mth = nullptr;
    if (!mth) { void* c = class_core("Transform"); if (!c) return false; mth = p_method(c, "get_forward", 0); }
    Vec3* v = (Vec3*)invoke(mth, tr);
    if (!v) return false;
    out = *v;
    return true;
}

static void* find_objects(void* klass) {
    if (!klass || !init()) return nullptr;
    static void* mth = nullptr;
    if (!mth) {
        void* c = class_core("Object");
        if (!c) return nullptr;
        mth = p_method(c, "FindObjectsOfType", 1);
        if (!mth) mth = p_method(c, "FindObjectsOfTypeAll", 1);
    }
    void* type = p_class_type(klass);
    void* p[1] = { type };
    return invoke(mth, nullptr, p);
}

static bool w2s(void* cam, Vec3 world, float sw, float sh, Vec3& out) {
    if (!cam) return false;
    static void* mth = nullptr;
    if (!mth) { void* c = class_core("Camera"); if (!c) return false; mth = p_method(c, "WorldToScreenPoint", 1); }
    void* p[1] = { &world };
    Vec3* r = (Vec3*)invoke(mth, cam, p);
    if (!r || r->z <= 0.f) return false;
    out.x = r->x;
    out.y = sh - r->y;
    out.z = r->z;
    return out.x > -400 && out.x < sw + 400 && out.y > -400 && out.y < sh + 400;
}

// ---- field read/write by name ----
static bool read_float(void* klass, void* obj, const char* fname, float& out) {
    if (!klass || !obj || !p_class_field || !p_fget) return false;
    void* f = p_class_field(klass, fname);
    if (!f) return false;
    float v = 0.f;
    p_fget(f, obj, &v);
    out = v;
    return true;
}

static bool write_float(void* klass, void* obj, const char* fname, float v) {
    if (!klass || !obj || !p_class_field || !p_fset) return false;
    void* f = p_class_field(klass, fname);
    if (!f) return false;
    p_fset(f, obj, &v);
    return true;
}

static bool write_float_any(void* klass, void* obj, const char* const* names, int n, float v) {
    for (int i = 0; i < n; ++i) if (write_float(klass, obj, names[i], v)) return true;
    return false;
}

static void* name_mth() {
    static void* m = nullptr;
    if (!m) { void* c = class_core("Object"); if (!c) return nullptr; m = p_method(c, "get_name", 0); }
    return m;
}

static std::string utf8(Il2CppString* s) {
    if (!s || s->length <= 0) return "";
    std::string o; o.reserve((size_t)s->length);
    for (int i = 0; i < s->length; ++i) {
        uint16_t c = s->chars[i];
        o.push_back(c < 0x80 ? (char)c : '?');
    }
    return o;
}

// ================= me =================
void SetMe() {
    if (!init()) return;
    if (!g_player_class) g_player_class = resolve(false, class_idx);
    if (!g_player_class) { status = "no class"; return; }
    Il2CppArray* a = (Il2CppArray*)find_objects(g_player_class);
    if (!a || a->max_length == 0 || a->max_length > 512) { status = "no instances"; return; }
    void* cam = get_camera();
    Vec3 cp{};
    bool have_cam = cam && pos_of(cam, cp);
    void* best = nullptr; float bestd = 1e18f;
    for (size_t i = 0; i < a->max_length; ++i) {
        void* o = a->vector[i];
        Vec3 p{};
        if (!pos_of(o, p)) continue;
        float d = have_cam ? (p.x-cp.x)*(p.x-cp.x)+(p.y-cp.y)*(p.y-cp.y)+(p.z-cp.z)*(p.z-cp.z) : 0.f;
        if (!best || d < bestd) { best = o; bestd = d; }
    }
    g_me = best;
    status = g_me ? "me locked" : "me not found";
    LOGI("me=%p", g_me);
}

bool HaveMe() { return g_me != nullptr; }

void SavePos() {
    if (!g_me) SetMe();
    Vec3 p{};
    if (g_me && pos_of(g_me, p)) { saved[0]=p.x; saved[1]=p.y; saved[2]=p.z; have_saved = true; status = "pos saved"; }
    else status = "save failed";
}

void LoadPos() {
    if (!g_me) SetMe();
    if (!g_me || !have_saved) { status = "nothing to load"; return; }
    Vec3 p{ saved[0], saved[1], saved[2] };
    status = set_pos(g_me, p) ? "teleported" : "tp failed";
}

void TpToVehicle() {
    if (!g_me) SetMe();
    void* vc = resolve(true, veh_idx);
    if (!vc || !g_me) { veh_status = "no vehicle"; return; }
    Il2CppArray* a = (Il2CppArray*)find_objects(vc);
    if (!a || a->max_length == 0 || a->max_length > 512) { veh_status = "no instances"; return; }
    Vec3 p{};
    for (size_t i = 0; i < a->max_length; ++i) {
        if (pos_of(a->vector[i], p)) {
            set_pos(g_me, p);
            veh_status = "tp to vehicle";
            return;
        }
    }
    veh_status = "tp failed";
}

// ================= tick =================
static void apply_world() {
    if (fov_on) {
        void* cam = get_camera();
        static void* mth = nullptr;
        if (cam) {
            if (!mth) { void* c = class_core("Camera"); if (c) mth = p_method(c, "set_fieldOfView", 1); }
            float v = fov_val; void* p[1] = { &v };
            invoke(mth, cam, p);
        }
    }
    {
        static void* mth = nullptr;
        if (!mth) { void* c = class_core("Time"); if (c) mth = p_method(c, "set_timeScale", 1); }
        float v = freeze_on ? 0.f : (time_on ? time_val : 1.f);
        void* p[1] = { &v };
        invoke(mth, nullptr, p);
    }
    if (gravity_on) {
        static void* mth = nullptr;
        if (!mth) { void* c = class_core("Physics"); if (c) mth = p_method(c, "set_gravity", 1); }
        Vec3 g{ 0.f, grav_val, 0.f };
        void* p[1] = { &g };
        invoke(mth, nullptr, p);
    }
}

static void apply_player() {
    if (!g_player_class) return;
    if (!g_me) SetMe();
    if (!g_me) return;

    if (speed_on) {
        static const char* names[] = { "speed", "moveSpeed", "walkSpeed", "runSpeed", "Speed", "MoveSpeed" };
        write_float_any(g_player_class, g_me, names, 6, speed_val * 5.f);
    }
    if (god_on) {
        static const char* names[] = { "health", "hp", "Health", "HP", "life" };
        write_float_any(g_player_class, g_me, names, 5, 99999.f);
    }
    if (inf_jump) {
        static const char* names[] = { "jumpForce", "jumpPower", "JumpForce" };
        write_float_any(g_player_class, g_me, names, 3, 30.f);
    }
    if (fly_on) {
        Vec3 cam{}, fwd{};
        if (pos_of(get_camera(), cam) && cam_fwd(fwd)) {
            Vec3 t{ cam.x + fwd.x * fly_val, cam.y + fwd.y * fly_val, cam.z + fwd.z * fly_val };
            set_pos(g_me, t);
        }
    }
}

static void draw_targets(void* klass, bool is_veh) {
    Il2CppArray* a = (Il2CppArray*)find_objects(klass);
    if (!a || a->max_length == 0 || a->max_length > 512) return;
    void* cam = get_camera();
    if (!cam) return;
    Vec3 cp{}; bool have_cam = pos_of(cam, cp);
    ImGuiIO& io = ImGui::GetIO();
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    void* nm = name_mth();
    ImU32 cbox = IM_COL32((int)(col[0]*255), (int)(col[1]*255), (int)(col[2]*255), (int)(col[3]*255));
    int drawn = 0;

    for (size_t i = 0; i < a->max_length && drawn < 128; ++i) {
        void* obj = a->vector[i];
        if (obj == g_me) continue;
        Vec3 wp{};
        if (!pos_of(obj, wp)) continue;
        float d = have_cam ? std::sqrt((wp.x-cp.x)*(wp.x-cp.x)+(wp.y-cp.y)*(wp.y-cp.y)+(wp.z-cp.z)*(wp.z-cp.z)) : 0.f;
        if (have_cam && d > esp_dist) continue;
        Vec3 sp{};
        if (!w2s(cam, wp, io.DisplaySize.x, io.DisplaySize.y, sp)) continue;

        float h = have_cam ? 1400.f / (d + 1.f) : 60.f;
        if (h < 22.f) h = 22.f;
        if (h > 240.f) h = 240.f;
        float w = h * 0.45f;

        if (esp_box)
            dl->AddRect(ImVec2(sp.x - w*.5f, sp.y - h), ImVec2(sp.x + w*.5f, sp.y), cbox, 0.f, 0, 1.5f);
        if (esp_line)
            dl->AddLine(ImVec2(io.DisplaySize.x*.5f, 0.f), ImVec2(sp.x, sp.y - h), cbox, 1.f);

        if (esp_hp && klass) {
            float hp = 0.f, maxhp = 0.f;
            static const char* hn[] = { "health", "hp", "Health", "HP" };
            static const char* mn[] = { "maxHealth", "maxHp", "MaxHealth" };
            bool ok1 = false, ok2 = false;
            for (auto n : hn) if (read_float(klass, obj, n, hp)) { ok1 = true; break; }
            for (auto n : mn) if (read_float(klass, obj, n, maxhp)) { ok2 = true; break; }
            if (ok1 && ok2 && maxhp > 0.f) {
                float r = hp / maxhp; if (r < 0.f) r = 0.f; if (r > 1.f) r = 1.f;
                dl->AddRectFilled(ImVec2(sp.x - w*.5f - 6.f, sp.y - h), ImVec2(sp.x - w*.5f - 2.f, sp.y),
                                  IM_COL32(40, 40, 40, 200));
                dl->AddRectFilled(ImVec2(sp.x - w*.5f - 6.f, sp.y - h * r), ImVec2(sp.x - w*.5f - 2.f, sp.y),
                                  IM_COL32((int)(255*(1-r)), (int)(255*r), 0, 230));
            }
        }

        if (esp_name && nm) {
            std::string n = utf8((Il2CppString*)invoke(nm, obj));
            if (is_veh && !veh_name) n = "vehicle";
            dl->AddText(ImVec2(sp.x - w*.5f, sp.y - h - 15.f), IM_COL32_WHITE, n.c_str());
        }
        if (esp_dist_txt && have_cam) {
            char buf[32];
            snprintf(buf, sizeof buf, "%dm", (int)d);
            dl->AddText(ImVec2(sp.x - w*.5f, sp.y + 2.f), IM_COL32(200, 255, 200, 230), buf);
        }
        ++drawn;
    }
}

void Tick() {
    static bool tried = false;
    if (!g_ready) {
        if (!tried) { tried = true; init(); }
        if (!g_ready) return;
    }
    apply_world();
    apply_player();

    if (!g_player_class) g_player_class = resolve(false, class_idx);
    if (esp_on && g_player_class) draw_targets(g_player_class, false);

    if (veh_esp_on) {
        void* vc = resolve(true, veh_idx);
        if (vc) draw_targets(vc, true);
    }
}

} // namespace Hack
