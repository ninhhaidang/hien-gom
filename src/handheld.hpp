#pragma once
#include "porcelain.hpp"
#include <cstdlib>

namespace hg {
// A firmware may expose the same controls as buttons, a hat, or signed axes.
// Keep a calibration inside this game's save directory, never in Batocera's database.
struct PadSetup {
    static constexpr const char *keys[] = {
        "dpup",         "dpdown",        "dpleft",      "dpright",      "a",    "b",    "x", "y",
        "leftshoulder", "rightshoulder", "lefttrigger", "righttrigger", "back", "start"};
    static constexpr const char *labels[] = {"Lên", "Xuống", "Trái", "Phải", "A",  "B",      "X",
                                             "Y",   "L1",    "R1",   "L2",   "R2", "Select", "Start"};
    vector<string> bindings;

    // Ignore diagonal hats, repeats, axis noise and release events.
    void read(const SDL_Event &e, SDL_JoystickID device) {
        string binding;
        if (e.type == SDL_JOYBUTTONDOWN && e.jbutton.which == device)
            binding = "b" + std::to_string(e.jbutton.button);
        if (e.type == SDL_JOYHATMOTION && e.jhat.which == device) {
            int hat = e.jhat.value;
            if (hat && !(hat & (hat - 1)))
                binding = "h" + std::to_string(e.jhat.hat) + "." + std::to_string(hat);
        }
        if (e.type == SDL_JOYAXISMOTION && e.jaxis.which == device &&
            std::abs(int(e.jaxis.value)) > 24000) {
            if (bindings.size() < 4 ||
                ((bindings.size() == 10 || bindings.size() == 11) && e.jaxis.value > 0))
                binding = string(e.jaxis.value > 0 ? "+a" : "-a") + std::to_string(e.jaxis.axis);
        }
        if (binding.empty())
            return;
        if (!bindings.empty() && bindings.back() == binding)
            bindings.pop_back();
        else if (bindings.size() < std::size(keys) &&
                 std::find(bindings.begin(), bindings.end(), binding) == bindings.end())
            bindings.push_back(binding);
    }
    string mapping(SDL_JoystickGUID id) const {
        char guid[33];
        SDL_JoystickGetGUIDString(id, guid, sizeof(guid));
        string result = string(guid) + ",Hien Gom,";
        for (size_t i = 0; i < bindings.size(); ++i)
            result += string(keys[i]) + ":" + bindings[i] + ",";
        return result;
    }
};

inline bool mapHandheld(Paint &g, const fs::path &dir) {
    auto local = dir / "controller.txt";
    std::ifstream saved(local);
    string line;
    if (std::getline(saved, line))
        SDL_GameControllerAddMapping(line.c_str());
    int device = -1;
    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        const char *name = SDL_JoystickNameForIndex(i);
        SDL_Log("Input %d: %s, mapped=%d", i, name ? name : "?", int(SDL_IsGameController(i)));
        string lower = name ? name : "";
        for (auto &c : lower)
            c = char(SDL_tolower(static_cast<unsigned char>(c)));
        if (lower.find("deeplay") != string::npos || lower.find("anbernic") != string::npos ||
            lower.find("rg35xx") != string::npos) {
            device = i;
            break;
        }
        if (device < 0 && SDL_JoystickGetDeviceType(i) != SDL_JOYSTICK_TYPE_UNKNOWN)
            device = i;
    }
    if (device < 0 && SDL_NumJoysticks() > 0)
        device = 0;
    if (device < 0) {
        SDL_Log("No joystick at startup. Waiting for controller or keyboard.");
        return true;
    }
    if (!std::getenv("HIENGOM_REMAP") && SDL_IsGameController(device)) {
        auto *pad = SDL_GameControllerOpen(device);
        if (pad) {
            bool ok = true;
            for (auto button :
                 {SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_X,
                  SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_START, SDL_CONTROLLER_BUTTON_BACK,
                  SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN,
                  SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT,
                  SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER})
                ok = ok && SDL_GameControllerHasButton(pad, button);
            ok = ok && SDL_GameControllerHasAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERLEFT) &&
                 SDL_GameControllerHasAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT);
            SDL_GameControllerClose(pad);
            if (ok)
                return true;
        }
    }
    auto *stick = SDL_JoystickOpen(device);
    if (!stick) {
        SDL_Log("Joystick: %s", SDL_GetError());
        return true;
    }
    auto instance = SDL_JoystickInstanceID(stick);
    PadSetup setup;
    // Let initial axis states settle before learning the first direction.
    SDL_Delay(150);
    SDL_PumpEvents();
    SDL_FlushEvents(SDL_JOYAXISMOTION, SDL_JOYBUTTONUP);
    while (setup.bindings.size() < std::size(PadSetup::keys)) {
        size_t i = setup.bindings.size();
        g.blit(g.washi, {0, 0, 640, 480});
        g.text(Face::Heading, "Gán nút cho Hiên Gốm", 320, 108, 33, Porcelain::ink);
        g.text(Face::Board, "Nhấn rồi thả từng nút theo hướng dẫn", 320, 155, 17, Porcelain::ink);
        g.text(Face::Heading, PadSetup::labels[i], 320, 245, 50, Porcelain::rust);
        g.text(Face::Board, std::to_string(i + 1) + " / " + std::to_string(std::size(PadSetup::keys)),
               320, 318, 16, Porcelain::ink);
        g.text(Face::Board, "Nhấn lại nút trước đó để lùi một bước.", 320, 383, 14, Porcelain::ink);
        SDL_RenderPresent(g.r);
        SDL_Event event;
        if (!SDL_WaitEventTimeout(&event, 30000) || event.type == SDL_QUIT ||
            (event.type == SDL_JOYDEVICEREMOVED && event.jdevice.which == instance)) {
            SDL_JoystickClose(stick);
            return false;
        }
        setup.read(event, instance);
    }
    string mapping = setup.mapping(SDL_JoystickGetGUID(stick));
    SDL_JoystickClose(stick);
    if (SDL_GameControllerAddMapping(mapping.c_str()) < 0) {
        SDL_Log("Mapping: %s", SDL_GetError());
        return false;
    }
    std::ofstream out(local);
    out << mapping << "\n";
    if (!out)
        SDL_Log("Could not write controller.txt");
    SDL_FlushEvents(SDL_CONTROLLERBUTTONDOWN, SDL_CONTROLLERBUTTONUP);
    return true;
}
} // namespace hg
