#include <time.h>
#include <SDL.h>
#include <orbis/UserService.h>
#include <orbis/Pad.h>
#include "core/scanner.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {
constexpr int kScreenWidth = 1920;
constexpr int kScreenHeight = 1080;

// Native DualShock 4 button masks from Orbis Pad API.
constexpr unsigned kPadUp       = 0x0010;
constexpr unsigned kPadDown     = 0x0040;
constexpr unsigned kPadTriangle = 0x1000;
constexpr unsigned kPadCircle   = 0x2000;
constexpr unsigned kPadCross    = 0x4000;
constexpr unsigned kPadSquare   = 0x8000;
constexpr unsigned kPadOptions  = 0x0008;

struct Color { Uint8 r, g, b, a; };

void fill(SDL_Renderer* renderer, int x, int y, int w, int h, Color color) {
    SDL_Rect rect{x, y, w, h};
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderFillRect(renderer, &rect);
}

void drawText(SDL_Renderer* renderer, int x, int y, const std::string& value,
              int scale, Color color) {
    static const char* alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-./:";
    static const Uint8 glyphs[][7] = {
        {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
        {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
        {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
        {7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
        {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
        {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
        {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
        {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
        {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
        {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
        {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
        {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
        {14,17,17,15,1,1,14},
        {0,0,0,31,0,0,0},{0,0,0,0,0,0,4},{0,1,2,4,8,16,0},
        {0,0,0,4,0,0,0}
    };

    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    int cursor = x;
    for (char ch : value) {
        if (ch == ' ') { cursor += 6 * scale; continue; }
        const char* found = std::strchr(alphabet, ch);
        if (!found) { cursor += 6 * scale; continue; }
        const std::size_t index = static_cast<std::size_t>(found - alphabet);
        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 5; ++col) {
                if ((glyphs[index][row] & (1u << (4 - col))) != 0) {
                    SDL_Rect pixel{cursor + col * scale, y + row * scale, scale, scale};
                    SDL_RenderFillRect(renderer, &pixel);
                }
            }
        }
        cursor += 6 * scale;
    }
}

std::string shortName(const std::string& name, std::size_t maxChars) {
    if (name.size() <= maxChars) return name;
    return name.substr(0, maxChars - 3) + "...";
}
}

int main(int, char**) {
    // Initialize the native PS4 user and controller services before SDL.
    const int userServiceResult = sceUserServiceInitialize(nullptr);
    if (userServiceResult < 0) {
        std::fprintf(stderr, "sceUserServiceInitialize failed: %d\n", userServiceResult);
    }

    int userId = 0;
    const int userResult = sceUserServiceGetInitialUser(&userId);
    if (userResult < 0) {
        std::fprintf(stderr, "sceUserServiceGetInitialUser failed: %d\n", userResult);
    }

    const int padInitResult = scePadInit();
    if (padInitResult < 0) {
        std::fprintf(stderr, "scePadInit failed: %d\n", padInitResult);
    }

    int pad = -1;
    if (userResult >= 0 && padInitResult >= 0) {
        pad = scePadOpen(userId, 0, 0, nullptr);
        if (pad < 0) std::fprintf(stderr, "scePadOpen failed: %d\n", pad);
    }

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow("EasyPSInstall",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        kScreenWidth, kScreenHeight, SDL_WINDOW_SHOWN);
    if (!window) {
        std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 2;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    if (!renderer) {
        std::fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 3;
    }

    easyps::Scanner scanner;
    std::vector<easyps::PkgFile> packages = scanner.scan();
    std::size_t selected = 0;
    bool running = true;
    bool showInfo = false;

    unsigned previousButtons = 0;
    int dpadHoldFrames = 0;

    while (running) {
        // Read DualShock 4 directly through the PS4 Orbis Pad API.
        OrbisPadData padData;
        std::memset(&padData, 0, sizeof(padData));
        if (pad >= 0) {
            const int readResult = scePadReadState(pad, &padData);
            if (readResult < 0) {
                std::fprintf(stderr, "scePadReadState failed: %d\n", readResult);
            }
        }

        const unsigned buttons = padData.buttons;
        const unsigned pressed = buttons & ~previousButtons;
        previousButtons = buttons;

        int navigationStep = 0;
        if (pressed & (kPadUp | kPadDown)) {
            dpadHoldFrames = 0;
            navigationStep = (pressed & kPadDown) ? 1 : -1;
        } else if (buttons & (kPadUp | kPadDown)) {
            ++dpadHoldFrames;
            if (dpadHoldFrames > 20 && dpadHoldFrames % 3 == 0)
                navigationStep = (buttons & kPadDown) ? 1 : -1;
        } else {
            dpadHoldFrames = 0;
        }

        if (navigationStep < 0 && selected > 0) --selected;
        if (navigationStep > 0 && selected + 1 < packages.size()) ++selected;

        if (pressed & kPadCross) showInfo = true;
        if (pressed & kPadCircle) {
            if (showInfo) showInfo = false;
            else running = false;
        }
        if (pressed & kPadTriangle) {
            packages = scanner.scan();
            selected = 0;
        }
        if (pressed & kPadSquare) showInfo = !showInfo;
        if (pressed & kPadOptions) {
            packages = scanner.scan();
            selected = 0;
        }

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
            if (event.type == SDL_KEYDOWN) {
                switch (event.key.keysym.sym) {
                    case SDLK_UP: if (selected > 0) --selected; break;
                    case SDLK_DOWN: if (selected + 1 < packages.size()) ++selected; break;
                    case SDLK_r: packages = scanner.scan(); selected = 0; break;
                    case SDLK_ESCAPE: running = false; break;
                    case SDLK_RETURN: showInfo = true; break;
                    default: break;
                }
            }
        }

        SDL_SetRenderDrawColor(renderer, 10, 15, 27, 255);
        SDL_RenderClear(renderer);
        fill(renderer, 0, 0, kScreenWidth, 112, {17, 27, 45, 255});
        drawText(renderer, 64, 42, "EASYPSINSTALL", 5, {235, 242, 255, 255});
        drawText(renderer, 64, 150, "PKG LIBRARY", 4, {126, 177, 255, 255});
        drawText(renderer, 64, 205, "USB0 USB1 DATA PKG", 2, {150, 164, 188, 255});
        fill(renderer, 64, 270, 1130, 2, {49, 65, 91, 255});

        if (packages.empty()) {
            drawText(renderer, 96, 340, "NO PKG FILES FOUND", 4, {220, 228, 242, 255});
            drawText(renderer, 96, 410, "CONNECT USB OR COPY FILES TO DATA PKG", 2,
                     {145, 159, 183, 255});
        } else {
            const std::size_t start = selected > 7 ? selected - 7 : 0;
            const std::size_t end = std::min(packages.size(), start + 10);
            int y = 310;
            for (std::size_t i = start; i < end; ++i, y += 66) {
                if (i == selected) fill(renderer, 64, y - 10, 1128, 54, {34, 69, 119, 255});
                drawText(renderer, 88, y, shortName(packages[i].name, 43), 3,
                         i == selected ? Color{255,255,255,255} : Color{188,200,220,255});
                drawText(renderer, 1040, y + 5, packages[i].validHeader ? "PKG" : "INVALID", 2,
                         packages[i].validHeader ? Color{112,220,167,255} : Color{255,130,130,255});
            }
        }

        fill(renderer, 1240, 150, 616, 820, {19, 28, 44, 255});
        drawText(renderer, 1290, 205, "PACKAGE DETAILS", 3, {126,177,255,255});
        if (!packages.empty() && selected < packages.size()) {
            const auto& item = packages[selected];
            drawText(renderer, 1290, 290, shortName(item.name, 28), 2, {238,243,250,255});
            drawText(renderer, 1290, 350, "SIZE", 2, {130,147,173,255});
            drawText(renderer, 1290, 385, item.sizeText, 3, {238,243,250,255});
            drawText(renderer, 1290, 455, "SOURCE", 2, {130,147,173,255});
            drawText(renderer, 1290, 490, item.source, 3, {238,243,250,255});
            drawText(renderer, 1290, 560, "HEADER", 2, {130,147,173,255});
            drawText(renderer, 1290, 595, item.validHeader ? "VALID MAGIC" : "UNKNOWN FORMAT",
                     2, item.validHeader ? Color{112,220,167,255} : Color{255,130,130,255});
        }

        fill(renderer, 64, 980, 1792, 2, {49,65,91,255});
        drawText(renderer, 64, 1010, "DPAD SELECT   CROSS DETAILS   TRIANGLE RESCAN   CIRCLE EXIT", 2,
                 {160,174,197,255});
        if (showInfo) {
            fill(renderer, 420, 390, 1080, 300, {28, 42, 64, 255});
            drawText(renderer, 490, 445, "INSTALLER IS NOT ENABLED YET", 3,
                     {255,220,150,255});
            drawText(renderer, 490, 515, "THIS BUILD SCANS AND VALIDATES PKG HEADERS", 2,
                     {225,233,245,255});
            drawText(renderer, 490, 575, "PRESS CIRCLE TO CLOSE", 2, {150,180,220,255});
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(1000 / 60);
    }

    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
