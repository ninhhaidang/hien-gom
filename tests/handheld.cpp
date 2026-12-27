#include "handheld.hpp"
#include <iostream>
using namespace hg;
#define REQUIRE(c)                                                                                      \
    do {                                                                                                \
        if (!(c))                                                                                       \
            throw std::runtime_error(#c);                                                               \
    } while (false)

int main() {
    REQUIRE(SDL_Init(SDL_INIT_GAMECONTROLLER) == 0);
    SDL_VirtualJoystickDesc desc{};
    desc.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
    desc.vendor_id = 1234;
    desc.product_id = 5678;
    desc.name = "Handheld test";
    desc.naxes = 2;
    desc.nbuttons = 10;
    desc.nhats = 1;
    int index = SDL_JoystickAttachVirtualEx(&desc);
    REQUIRE(index >= 0);
    auto *stick = SDL_JoystickOpen(index);
    REQUIRE(stick);
    auto device = SDL_JoystickInstanceID(stick);
    PadSetup setup;
    SDL_Event e{};
    e.type = SDL_JOYHATMOTION;
    e.jhat.which = device;
    for (int v : {0, 3, 1, 1}) {
        e.jhat.value = v;
        setup.read(e, device);
    }
    REQUIRE(setup.bindings.empty());
    for (int v : {1, 4, 8, 2}) {
        e.jhat.value = v;
        setup.read(e, device);
    }
    e.type = SDL_JOYBUTTONDOWN;
    e.jbutton.which = device;
    for (int i = 0; i < 10; ++i) {
        e.jbutton.button = i;
        setup.read(e, device);
    }
    REQUIRE(setup.bindings.size() == std::size(PadSetup::keys));
    auto mapping = setup.mapping(SDL_JoystickGetGUID(stick));
    REQUIRE(SDL_GameControllerAddMapping(mapping.c_str()) >= 0);
    auto *pad = SDL_GameControllerOpen(index);
    if (!pad)
        std::cerr << mapping << " " << SDL_GetError() << "\n";
    REQUIRE(pad);
    for (int i = 0; i < 10; ++i) {
        REQUIRE(SDL_JoystickSetVirtualButton(stick, i, 1) == 0);
        SDL_GameControllerUpdate();
        if (i == 6 || i == 7) {
            auto axis = i == 6 ? SDL_CONTROLLER_AXIS_TRIGGERLEFT : SDL_CONTROLLER_AXIS_TRIGGERRIGHT;
            REQUIRE(SDL_GameControllerGetAxis(pad, axis) > 16000);
        } else {
            auto key = SDL_GameControllerGetButtonFromString(PadSetup::keys[i + 4]);
            REQUIRE(SDL_GameControllerGetButton(pad, key));
        }
        SDL_JoystickSetVirtualButton(stick, i, 0);
        SDL_GameControllerUpdate();
    }
    int hat[] = {1, 4, 8, 2};
    for (int i = 0; i < 4; i++) {
        SDL_JoystickSetVirtualHat(stick, 0, hat[i]);
        SDL_GameControllerUpdate();
        REQUIRE(
            SDL_GameControllerGetButton(pad, SDL_GameControllerGetButtonFromString(PadSetup::keys[i])));
    }
    SDL_GameControllerClose(pad);
    SDL_JoystickClose(stick);
    SDL_JoystickDetachVirtual(index);
    SDL_Quit();
    std::cout << "All 14 handheld bindings passed with an SDL virtual joystick.\n";
}
