// control_menu - SHVI plugin
//
// One in-game menu (F5) for two other mods:
//   - first_person_native: first person on / off, first person in vehicles, and the
//     first- and third-person FOV multipliers. It publishes its state as
//     FIRST_PERSON_NATIVE_* environment variables and takes changes from
//     FIRST_PERSON_NATIVE_SET_*.
//   - a VIctory runtime with steering-wheel support: centering, damping, impact,
//     steering sensitivity and anti dead zone, handed over as VICTORY_WHEEL_*
//     environment variables, which that runtime reads again every half second.
// Both live in the same process as this plugin. Wheel settings are saved to
// control_menu.ini next to the plugin and handed over again at every start.
//
// Keys: F5 open / close, arrow keys or Numpad 8 / 2 move, Left / Right (Numpad 4 / 6)
// change a value, Enter selects, Backspace goes back.

#include <shvi/shvi.hpp>
#include <shvi/ui.hpp>
#include <shvi/vi_ui.hpp>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <cwchar>
#include <string>

namespace {

namespace ui = shvi::ui;

void Log(const char* fmt, ...) {
    char buf[256];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    shvi::api()->log(buf);
}

ui::KeyMap Keys() {
    ui::KeyMap k;
    k.open = {0x74};  // F5
    return k;
}
ui::InputQueue g_input{Keys()};

std::wstring IniPath() {
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&IniPath), &self);
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(self, path, MAX_PATH);
    std::wstring p(path);
    const auto slash = p.find_last_of(L"\\/");
    return (slash == std::wstring::npos ? std::wstring() : p.substr(0, slash + 1)) + L"control_menu.ini";
}

bool EnvText(const wchar_t* name, wchar_t* out, DWORD size) { return GetEnvironmentVariableW(name, out, size) != 0; }

float EnvFloat(const wchar_t* name, float fallback) {
    wchar_t v[32];
    return EnvText(name, v, 32) ? static_cast<float>(_wtof(v)) : fallback;
}

int EnvInt(const wchar_t* name, int fallback) {
    wchar_t v[32];
    return EnvText(name, v, 32) ? _wtoi(v) : fallback;
}

void SetEnv(const wchar_t* name, float value, bool isFloat) {
    wchar_t v[32];
    if (isFloat) std::swprintf(v, 32, L"%.2f", value);
    else std::swprintf(v, 32, L"%d", static_cast<int>(value));
    SetEnvironmentVariableW(name, v);
}

struct View {
    bool firstPerson = false, inVehicles = true;
    float fovFirst = 1.0f, fovThird = 1.0f;
    bool linked = false;  // first_person_native answered
};

// first_person_native's state, as it publishes it.
View ReadView() {
    View v;
    wchar_t t[16];
    v.linked = EnvText(L"FIRST_PERSON_NATIVE_FOV_FIRST", t, 16);
    v.firstPerson = EnvInt(L"FIRST_PERSON_NATIVE_ENABLED", 0) != 0;
    v.inVehicles = EnvInt(L"FIRST_PERSON_NATIVE_IN_VEHICLES", 1) != 0;
    v.fovFirst = EnvFloat(L"FIRST_PERSON_NATIVE_FOV_FIRST", 1.0f);
    v.fovThird = EnvFloat(L"FIRST_PERSON_NATIVE_FOV_THIRD", 1.0f);
    return v;
}

struct Wheel {
    int spring = 35, floor = 50, damper = 20, rumble = 60;
    float gain = 2.0f, antiDead = 0.2f;
};

void ScriptMain(void*) {
    const std::wstring ini = IniPath();
    auto iniFloat = [&](const wchar_t* key, float fallback) {
        wchar_t buf[32] = {};
        GetPrivateProfileStringW(L"wheel", key, L"", buf, 32, ini.c_str());
        return buf[0] ? static_cast<float>(_wtof(buf)) : fallback;
    };
    // Saved values first, else what the runtime was started with, else defaults.
    Wheel wheel;
    wheel.spring = static_cast<int>(iniFloat(L"spring", static_cast<float>(EnvInt(L"VICTORY_WHEEL_SPRING", wheel.spring))));
    wheel.floor = static_cast<int>(iniFloat(L"spring_floor", static_cast<float>(EnvInt(L"VICTORY_WHEEL_SPRING_FLOOR", wheel.floor))));
    wheel.damper = static_cast<int>(iniFloat(L"damper", static_cast<float>(EnvInt(L"VICTORY_WHEEL_DAMPER", wheel.damper))));
    wheel.rumble = static_cast<int>(iniFloat(L"rumble", static_cast<float>(EnvInt(L"VICTORY_WHEEL_RUMBLE", wheel.rumble))));
    wheel.gain = iniFloat(L"gain", EnvFloat(L"VICTORY_WHEEL_GAIN", wheel.gain));
    wheel.antiDead = iniFloat(L"anti_deadzone", EnvFloat(L"VICTORY_WHEEL_ANTIDEADZONE", wheel.antiDead));
    auto applyWheel = [&](bool save) {
        const struct { const wchar_t* env; const wchar_t* key; bool isFloat; float value; } items[] = {
            {L"VICTORY_WHEEL_SPRING", L"spring", false, static_cast<float>(wheel.spring)},
            {L"VICTORY_WHEEL_SPRING_FLOOR", L"spring_floor", false, static_cast<float>(wheel.floor)},
            {L"VICTORY_WHEEL_DAMPER", L"damper", false, static_cast<float>(wheel.damper)},
            {L"VICTORY_WHEEL_RUMBLE", L"rumble", false, static_cast<float>(wheel.rumble)},
            {L"VICTORY_WHEEL_GAIN", L"gain", true, wheel.gain},
            {L"VICTORY_WHEEL_ANTIDEADZONE", L"anti_deadzone", true, wheel.antiDead},
        };
        for (const auto& it : items) {
            SetEnv(it.env, it.value, it.isFloat);
            if (save) {
                wchar_t v[32];
                if (it.isFloat) std::swprintf(v, 32, L"%.2f", it.value);
                else std::swprintf(v, 32, L"%d", static_cast<int>(it.value));
                WritePrivateProfileStringW(L"wheel", it.key, v, ini.c_str());
            }
        }
    };
    applyWheel(false);

    View view = ReadView();
    auto sendFov = [&] {
        SetEnv(L"FIRST_PERSON_NATIVE_SET_FOV_FIRST", view.fovFirst, true);
        SetEnv(L"FIRST_PERSON_NATIVE_SET_FOV_THIRD", view.fovThird, true);
    };

    ui::Style style;
    style.rootCaption = "F5 CLOSE";
    // Dark blue, light blue rows.
    style.header = {10, 24, 58, 245};
    style.accent = {40, 90, 190, 255};
    style.highlight = {120, 180, 250, 240};
    style.text = {175, 210, 255, 255};
    style.textSelected = {8, 22, 56, 255};
    style.sectionText = {110, 160, 240, 255};
    style.switchOn = {70, 140, 235, 255};
    style.background = {6, 12, 28, 210};
    style.sub = {4, 10, 26, 230};
    style.footer = {4, 10, 26, 235};

    ui::Menu menu("VIEW & WHEEL");
    ui::Page& viewPage = menu.AddPage("VIEW");
    ui::Page& wheelPage = menu.AddPage("STEERING WHEEL");
    menu.Root().Submenu("View / FOV", viewPage).Submenu("Steering wheel", wheelPage);
    viewPage
        .Toggle("First person", &view.firstPerson,
                [&] { SetEnvironmentVariableW(L"FIRST_PERSON_NATIVE_SET_ENABLED", view.firstPerson ? L"1" : L"0"); })
        .Toggle("First person in vehicles", &view.inVehicles,
                [&] { SetEnvironmentVariableW(L"FIRST_PERSON_NATIVE_SET_IN_VEHICLES", view.inVehicles ? L"1" : L"0"); })
        .Float("FOV first person", &view.fovFirst, 0.5f, 2.0f, 0.1f, 1, sendFov)
        .Float("FOV third person", &view.fovThird, 0.5f, 2.0f, 0.1f, 1, sendFov);
    wheelPage.Int("Centering force %", &wheel.spring, 0, 100, 5, [&] { applyWheel(true); })
        .Int("Centering at small turns %", &wheel.floor, 0, 100, 10, [&] { applyWheel(true); })
        .Int("Damping %", &wheel.damper, 0, 100, 5, [&] { applyWheel(true); })
        .Int("Impact / rumble %", &wheel.rumble, 0, 100, 5, [&] { applyWheel(true); })
        .Float("Steering sensitivity", &wheel.gain, 0.5f, 4.0f, 0.1f, 1, [&] { applyWheel(true); })
        .Float("Anti dead zone", &wheel.antiDead, 0.0f, 0.5f, 0.05f, 2, [&] { applyWheel(true); });

    shvi::vi::EngineBackend backend;
    Log("control_menu: F5 opens the view and wheel menu");
    bool wasOpen = false;
    for (;;) {
        for (ui::Action a; (a = g_input.Pop()) != ui::Action::None;) {
            // Opening shows first_person_native's current values (F6, its FOV keys or
            // its ini may have changed them since).
            if (a == ui::Action::Open && !menu.IsOpen()) {
                const View now = ReadView();
                view.firstPerson = now.firstPerson;
                view.inVehicles = now.inVehicles;
                view.fovFirst = now.fovFirst;
                view.fovThird = now.fovThird;
            }
            menu.Handle(a);
        }
        const bool open = menu.IsOpen();
        if (open && !wasOpen && !ReadView().linked) {
            Log("control_menu: first_person_native is not running; the view page has no effect");
        }
        wasOpen = open;
        if (open) {
            shvi::vi::DisableMenuControls();
            ui::Submit(backend, menu.Layout(style));
        }
        shvi::wait(0);
    }
}

}  // namespace

extern "C" SHVI_PLUGIN_EXPORT int shvi_plugin_load(const shvi_api* api) {
    if (!api || api->abi_major != SHVI_ABI_MAJOR || !SHVI_API_HAS(api, keyboard_register)) return SHVI_E_ABI_MISMATCH;
    shvi::api() = api;
    api->keyboard_register(&ui::InputQueue::OnKey, &g_input);
    return api->script_register(SHVI_THIS_MODULE, &ScriptMain, nullptr);
}
