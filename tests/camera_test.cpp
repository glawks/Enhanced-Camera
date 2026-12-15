#include "camera.hpp"
#include "openrac/openrac_mod.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); std::exit(1); } } while(0)
extern "C" int openrac_mod_load(const openrac_api*, openrac_mod*);
using Hook = void(*)(uint32_t,uint32_t,uint32_t);
static Hook callback;
static openrac_ui_fn ui;
static openrac_frame_fn settings;
static void *ui_user, *settings_user;
static int stored = 50, saves = 0, originals = 0;
static bool refuse_page = false;
static bool trace_on = false;
static std::vector<std::string> logs;
static std::string value; 
static unsigned char memory[256];
static float original_turn = -0.5f, original_tilt = 0.4f;
static void put(uint32_t a, float v) { std::memcpy(memory+a, &v, sizeof(v)); }
static float get(uint32_t a) { float v; std::memcpy(&v, memory+a, sizeof(v)); return v; }
static void original(uint32_t, uint32_t turn, uint32_t tilt) {
    ++originals; put(turn, original_turn); put(tilt, original_tilt);
}
static int register_hook(openrac_mod*, const char* name, const char* sig, void* fn, void** orig) {
    CHECK(std::string(name) == "rac2.camera.follow.read_stick"); 
    CHECK(std::string(sig) == "void(u32,u32,u32)");
    callback = reinterpret_cast<Hook>(fn); *orig = reinterpret_cast<void*>(original); return OPENRAC_HOOK_OK;
}
static int setup_page(openrac_mod*, uint32_t, openrac_ui_fn fn, void* user) {
    ui = fn; ui_user = user; return 0;
}
static int set_page(openrac_mod*, int page, const openrac_ui_content* c) {
    CHECK(page == 0); CHECK(c->item_count == 4);
    for (unsigned i=0; i<2; ++i) {
        CHECK(c->items[i].choice == 1 && c->items[i].choice_count == 3);
        CHECK(c->items[i].kind == OPENRAC_UI_CHOICE);
    }
    value = c->items[0].choices[1];
    CHECK(value == c->items[1].choices[1]);
    return OPENRAC_HOOK_OK;
}
static void event(uint32_t kind, int item=-1, int v=0) {
    openrac_ui_event e{}; e.size=sizeof(e); e.kind=kind; e.item=item; e.value=v;
    ui(ui_user, 0, &e);
}
static void turn(float expected) {
    int old=originals; callback(64, 4, 8);
    CHECK(originals == old + 1); CHECK(std::fabs(get(4)-expected) < 0.00001f); CHECK(get(8)==original_tilt);
}
int main(int argc, char**) {
    using namespace enhanced_camera;
    CHECK(multiplier(1)==0.25f && multiplier(50)==1.0f && multiplier(100)==3.0f);
    for (int i=1; i<100; ++i) CHECK(multiplier(i)<multiplier(i+1));
    CHECK(stepped_speed(1,0,1)==1 && stepped_speed(100,2,1)==100);
    CHECK(std::isnan(scaled_turn(std::numeric_limits<float>::quiet_NaN(), 100)));
    refuse_page = argc>1;
    openrac_api api{};
    api.size=sizeof(api); api.api_major=1; api.api_minor=42;
    api.game="rac2"; api.version="ntsc"; api.memory=memory;
    api.log=[](openrac_mod*, int, const char* s){logs.emplace_back(s);};
    api.setting_bool=[](openrac_mod*,const char* k)->int{CHECK(std::string(k)=="camera_trace"); return trace_on;};
    api.fail=[](openrac_mod*, const char* s){std::fprintf(stderr,"%s\n",s);};
    api.hook=register_hook;
    api.setting_int=[](openrac_mod*,const char*)->int64_t{return stored;};
    api.setting_set_int=[](openrac_mod*,const char*,int64_t v){stored=static_cast<int>(v); ++saves; return OPENRAC_HOOK_OK;};
    api.ui_page=setup_page; api.ui_set=set_page;
    api.ui_pause_item=[](openrac_mod*,const char* label,int page){CHECK(std::string(label)=="Enhanced Camera"); CHECK(page==0); return refuse_page ? OPENRAC_HOOK_UNKNOWN : OPENRAC_HOOK_OK;};
    api.on_settings=[](openrac_mod*,openrac_frame_fn fn,void* user){settings=fn;settings_user=user;return OPENRAC_HOOK_OK;};
    CHECK(openrac_mod_load(&api,nullptr)==0);
    turn(-0.5f);
    if (!refuse_page) {
        event(OPENRAC_UI_SHOW); CHECK(value=="50");
        for(int i=0;i<50;++i) event(OPENRAC_UI_CHANGE,0,2);
        CHECK(value=="100"); turn(-1.5f); CHECK(saves==0);
        event(OPENRAC_UI_CHANGE,0,2); CHECK(value=="100");
        event(OPENRAC_UI_HIDE); CHECK(stored==100 && saves==1);
        event(OPENRAC_UI_SHOW);
        for(int i=0;i<10;++i) event(OPENRAC_UI_CHANGE,1,0);
        CHECK(value=="1"); turn(-0.125f);
        event(OPENRAC_UI_CHANGE,0,0); CHECK(value=="1");
        event(OPENRAC_UI_CHOOSE,3); CHECK(value=="50"); turn(-0.5f);
        event(OPENRAC_UI_HIDE); CHECK(stored==50 && saves==2);
    }
    stored=75; settings(settings_user); turn(-1.0f);
    original_turn=0; turn(0);

    // Trace off: no stick lines.
    auto traces=[]{ int n=0; for (auto& l: logs) n += l.rfind("Camera trace: ",0)==0; return n; };
    CHECK(traces()==0);
    // Trace on through the settings callback: a line every 15 moving reads,
    // and one on release, with the raw (unscaled) values.
    trace_on=true; settings(settings_user);
    original_turn=-0.5f; original_tilt=0.25f;
    for (int i=0;i<30;++i) turn(-1.0f);
    CHECK(traces()==2);
    CHECK(logs.back().find("turn=-0.50000 tilt=0.25000 scaled_turn=-1.00000")!=std::string::npos);
    original_turn=0; original_tilt=0; turn(0);
    CHECK(traces()==3 && logs.back().find("(stick released)")!=std::string::npos);
    turn(0); CHECK(traces()==3);
    // Tilt held while turn is released still counts as moving.
    original_tilt=0.3f; for (int i=0;i<15;++i) turn(0);
    CHECK(traces()==4 && logs.back().find("tilt=0.30000")!=std::string::npos);
    trace_on=false; settings(settings_user); turn(0); CHECK(traces()==4);
    std::puts("Camera hook, menu, bounds and settings tests passed");
}
