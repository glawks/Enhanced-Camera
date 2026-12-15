#include "camera.hpp"
#include "openrac/mod.hpp"
#include "openrac/games/rac2.hpp"
#include <cstdint>
#include <cstdio>
#include <string>

namespace {
using namespace enhanced_camera;
constexpr const char* key = "camera_speed";
constexpr const char* trace_key = "camera_trace";
// Log at most every this many stick reads (about four lines a second at 60 ticks).
constexpr int trace_every = 15;
int speed = default_speed;
bool dirty = false;
bool shown = false;
bool traced = false;
bool trace = false;
bool trace_moving = false;
int trace_calls = 0;

// Diagnostic for a future vertical speed setting: log the raw turn and tilt
// the game produced, so we can see whether tilt is a per-tick rate (back to 0
// when the stick is released) or a target angle (held while released).
void trace_stick(const openrac::Mod& mod, float turn, float tilt, float scaled) noexcept {
    ++trace_calls;
    const bool moving = turn != 0.0f || tilt != 0.0f;
    // One line on release too, so a held nonzero tilt shows up.
    if ((moving && trace_calls >= trace_every) || (!moving && trace_moving)) {
        trace_calls = 0;
        char line[128];
        std::snprintf(line, sizeof line, "Camera trace: turn=%.5f tilt=%.5f scaled_turn=%.5f%s",
                      turn, tilt, scaled, moving ? "" : " (stick released)");
        try { mod.info(line); } catch (...) {}
    }
    trace_moving = moving;
}

int read_setting(const openrac::Mod& mod) {
    return static_cast<int>(std::clamp<std::int64_t>(mod.setting<std::int64_t>(key), 1, 100));
}
void read_trace(const openrac::Mod& mod) {
    const bool next = mod.setting<bool>(trace_key);
    if (next && !trace) mod.info("Camera trace on: move the right stick, then release it.");
    trace = next;
    trace_calls = 0;
    trace_moving = false;
}
openrac::UiItem speed_row(const char* label, int step) {
    // Recenter three choices after each change. The SDK caps choices at 64;
    // duplicate endpoint values keep left/right from wrapping 1 to 100.
    return openrac::UiItem::choice_of(label, {
        std::to_string(clamp_speed(speed-step)), std::to_string(speed),
        std::to_string(clamp_speed(speed+step))}, 1);
}
void render(const openrac::UiPage& page) {
    openrac::UiContent content;
    content.title = "Enhanced Camera";
    content.items = {
        speed_row("Camera speed", 1),
        speed_row("Adjust by 10", 10),
        openrac::UiItem::text("Speed: " + std::to_string(static_cast<int>(std::lround(multiplier(speed)*100))) + "% of native"),
        openrac::UiItem::button("Reset to native speed")
    };
    content.footer = {"Left / Right: Adjust", OPENRAC_UI_TRIANGLE " Back"};
    page.set(content);
}
void persist(const openrac::Mod& mod) {
    if (!dirty) return;
    if (mod.set_setting(key, speed)) {
        dirty = false;
        mod.info("Camera speed saved: " + std::to_string(speed));
    } else {
        mod.warn("Could not persist camera speed; current session keeps the new value.");
    }
}
void load(openrac::Mod& mod) {
    if (mod.game() != "rac2") throw openrac::Error("Enhanced Camera is for RAC2");
    speed = read_setting(mod);
    dirty = shown = traced = trace = false;
    read_trace(mod);
    mod.hook<openrac::rac2::FollowCamera_ReadStick>(
        [&mod](auto original, std::uint32_t camera, std::uint32_t turn, std::uint32_t tilt) {
            original(camera, turn, tilt);
            // The game supplies the addresses of two float outputs. Yaw is a
            // spring input; tilt may be a target angle, so leave tilt alone.
            if (turn == 0) return;
            const auto mem = mod.memory();
            const float before = mem.read<float>(turn);
            const float after = scaled_turn(before, speed);
            if (trace) trace_stick(mod, before, tilt ? mem.read<float>(tilt) : 0.0f, after);
            if (speed == default_speed) return;
            if (std::isfinite(before) && after != before) {
                mem.write<float>(turn, after);
                if (!traced) {
                    traced = true;
                    // Diagnostic only; do not log on every tick.
                    // No allocation or exception may escape after original().
                    try { mod.info("Enhanced Camera: first nonzero turn scaled"); } catch (...) {}
                }
            }
        });
    try {
        auto page = mod.ui_page([&mod](const openrac::UiPage& self, const openrac::UiEvent& event) {
            if (event.is(OPENRAC_UI_SHOW)) {
                shown = true;
                if (!dirty) speed = read_setting(mod);
                render(self);
            } else if (event.is(OPENRAC_UI_HIDE)) {
                shown = false;
                persist(mod);
            } else if (event.is(OPENRAC_UI_CHANGE) && (event.item() == 0 || event.item() == 1)) {
                const int next = stepped_speed(speed, event.value(), event.item() == 0 ? 1 : 10);
                dirty = dirty || next != speed;
                speed = next;
                render(self);
            } else if (event.is(OPENRAC_UI_CHOOSE) && event.item() == 3) {
                dirty = dirty || speed != default_speed;
                speed = default_speed;
                render(self);
            }
        });
        render(page);
        mod.ui_pause_item("Enhanced Camera", page);
        mod.on_settings([&mod, page] {
            // Preserve local edits until leaving the menu. External changes
            // otherwise take effect without restarting.
            read_trace(mod);
            if (!dirty) {
                speed = read_setting(mod);
                if (shown) render(page);
            }
        });
    } catch (const std::exception& e) {
        mod.warn(std::string("Native settings page unavailable; launcher setting remains usable: ") + e.what());
        // Still listen for launcher edits if the port refused the menu slot.
        mod.on_settings([&mod] { read_trace(mod); if (!dirty) speed = read_setting(mod); });
    }
    mod.info("Enhanced Camera loaded. Speed: " + std::to_string(speed));
}
}
OPENRAC_MOD_CPP("rac2-enhanced-camera", "0.1.0-dev.2", load)
