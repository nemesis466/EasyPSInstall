#include <time.h>
#include <SDL.h>
#include <orbis/libkernel.h>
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
constexpr int kVisibleRows = 9;

#define PAD_OPTIONS  0x0008
#define PAD_UP       0x0010
#define PAD_DOWN     0x0040
#define PAD_TRIANGLE 0x1000
#define PAD_CIRCLE   0x2000
#define PAD_CROSS    0x4000
#define PAD_SQUARE   0x8000

struct Color { Uint8 r, g, b, a; };

constexpr Color BG       {  8, 13, 24, 255 };
constexpr Color PANEL    { 16, 25, 42, 255 };
constexpr Color PANEL2   { 21, 33, 53, 255 };
constexpr Color LINE     { 39, 57, 82, 255 };
constexpr Color TEXT     {232, 240, 252, 255 };
constexpr Color MUTED    {126, 147, 176, 255 };
constexpr Color CYAN     { 73, 207, 225, 255 };
constexpr Color BLUE     { 75, 135, 232, 255 };
constexpr Color GREEN    { 92, 211, 158, 255 };
constexpr Color RED      {244, 117, 117, 255 };
constexpr Color AMBER    {245, 190, 105, 255 };

enum class SortMode { Name, Size, Source };

const char* sortModeLabel(SortMode mode) {
    switch (mode) {
        case SortMode::Name:   return "SORT: NAME";
        case SortMode::Size:   return "SORT: SIZE";
        case SortMode::Source: return "SORT: SOURCE";
    }
    return "SORT: NAME";
}

void sortPackages(std::vector<easyps::PkgFile>& packages, SortMode mode) {
    switch (mode) {
        case SortMode::Name:
            std::sort(packages.begin(), packages.end(),
                [](const easyps::PkgFile& a, const easyps::PkgFile& b) {
                    return a.name < b.name;
                });
            break;
        case SortMode::Size:
            std::sort(packages.begin(), packages.end(),
                [](const easyps::PkgFile& a, const easyps::PkgFile& b) {
                    return a.sizeBytes > b.sizeBytes; // сначала большие
                });
            break;
        case SortMode::Source:
            std::sort(packages.begin(), packages.end(),
                [](const easyps::PkgFile& a, const easyps::PkgFile& b) {
                    if (a.source != b.source) return a.source < b.source;
                    return a.name < b.name;
                });
            break;
    }
}

void fill(SDL_Renderer* renderer, int x, int y, int w, int h, Color color) {
    SDL_Rect rect{x, y, w, h};
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderFillRect(renderer, &rect);
}

void outline(SDL_Renderer* renderer, int x, int y, int w, int h, Color color) {
    SDL_Rect rect{x, y, w, h};
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderDrawRect(renderer, &rect);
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
    if (maxChars <= 3) return name.substr(0, maxChars);
    return name.substr(0, maxChars - 3) + "...";
}

std::string toUpper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}

void drawChip(SDL_Renderer* r, int x, int y, const char* key,
              const char* label, Color accent) {
    fill(r, x, y, 42, 34, PANEL2);
    outline(r, x, y, 42, 34, accent);
    drawText(r, x + 12, y + 10, key, 2, accent);
    drawText(r, x + 54, y + 10, label, 2, TEXT);
}
}

int main(int, char**) {
    sceUserServiceInitialize(NULL);
    int userId = 0;
    sceUserServiceGetInitialUser(&userId);

    scePadInit();
    int pad = scePadOpen(userId, 0, 0, NULL);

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
    SortMode sortMode = SortMode::Name;
    sortPackages(packages, sortMode);

    std::size_t selected = 0;
    std::size_t scrollTop = 0;
    bool running = true;
    bool showInfo = false;

    unsigned prev = 0;
    int hold = 0;

    while (running) {
        OrbisPadData d;
        std::memset(&d, 0, sizeof d);
        if (pad >= 0) scePadReadState(pad, &d);
        unsigned now = d.buttons;
        unsigned pressed = now & ~prev;
        prev = now;

        int step = 0;
        if (pressed & (PAD_UP | PAD_DOWN)) {
            hold = 0;
            step = (pressed & PAD_DOWN) ? 1 : -1;
        } else if (now & (PAD_UP | PAD_DOWN)) {
            if (++hold > 20 && hold % 3 == 0)
                step = (now & PAD_DOWN) ? 1 : -1;
        } else {
            hold = 0;
        }

        if (step < 0 && selected > 0) --selected;
        if (step > 0 && selected + 1 < packages.size()) ++selected;

        if (pressed & PAD_CROSS) showInfo = true;
        if (pressed & PAD_CIRCLE) {
            if (showInfo) showInfo = false;
            else running = false;
        }
        if (pressed & PAD_TRIANGLE) {
            packages = scanner.scan();
            sortPackages(packages, sortMode);
            selected = 0;
            scrollTop = 0;
        }
        if (pressed & PAD_SQUARE) {
            // Переключение сортировки
            if (sortMode == SortMode::Name) sortMode = SortMode::Size;
            else if (sortMode == SortMode::Size) sortMode = SortMode::Source;
            else sortMode = SortMode::Name;
            sortPackages(packages, sortMode);
            selected = 0;
            scrollTop = 0;
        }
        if (pressed & PAD_OPTIONS) {
            packages = scanner.scan();
            sortPackages(packages, sortMode);
            selected = 0;
            scrollTop = 0;
        }

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
            if (event.type == SDL_KEYDOWN) {
                switch (event.key.keysym.sym) {
                    case SDLK_UP: if (selected > 0) --selected; break;
                    case SDLK_DOWN: if (selected + 1 < packages.size()) ++selected; break;
                    case SDLK_r: packages = scanner.scan(); sortPackages(packages, sortMode); selected = 0; scrollTop = 0; break;
                    case SDLK_ESCAPE: running = false; break;
                    case SDLK_RETURN: showInfo = true; break;
                    default: break;
                }
            }
        }

        // --- Корректный оконный скролл ---
        if (selected < scrollTop) scrollTop = selected;
        if (selected >= scrollTop + kVisibleRows)
            scrollTop = selected - kVisibleRows + 1;

        // Background and subtle header accent.
        SDL_SetRenderDrawColor(renderer, BG.r, BG.g, BG.b, BG.a);
        SDL_RenderClear(renderer);
        fill(renderer, 0, 0, kScreenWidth, 8, CYAN);
        fill(renderer, 0, 8, kScreenWidth, 104, PANEL);
        fill(renderer, 52, 29, 58, 58, BLUE);
        outline(renderer, 52, 29, 58, 58, CYAN);
        drawText(renderer, 66, 52, "E", 5, TEXT);
        drawText(renderer, 132, 38, "EASYPSINSTALL", 5, TEXT);
        drawText(renderer, 135, 78, "PLAYSTATION 4 PACKAGE MANAGER", 2, MUTED);
        fill(renderer, 1510, 42, 14, 14, GREEN);
        drawText(renderer, 1540, 43, "CONTROLLER READY", 2, GREEN);
        drawText(renderer, 1740, 43, "V0.1.0", 2, MUTED);

        // Main left library panel.
        fill(renderer, 52, 145, 1160, 790, PANEL);
        outline(renderer, 52, 145, 1160, 790, LINE);
        drawText(renderer, 88, 184, "PKG LIBRARY", 4, CYAN);
        drawText(renderer, 88, 230, "SCANNED LOCATIONS", 2, MUTED);
        drawText(renderer, 88, 267, "USB0  /  USB1  /  DATA/PKG", 2, TEXT);

        // Режим сортировки
        drawText(renderer, 720, 184, sortModeLabel(sortMode), 2, AMBER);

        // Счётчик N / M
        if (!packages.empty()) {
            char counter[64];
            std::snprintf(counter, sizeof(counter), "%u / %u",
                          static_cast<unsigned>(selected + 1),
                          static_cast<unsigned>(packages.size()));
            drawText(renderer, 1120, 184, counter, 2, CYAN);
        } else {
            drawText(renderer, 1120, 184, "0 / 0", 2, MUTED);
        }

        fill(renderer, 88, 303, 1088, 2, LINE);
        drawText(renderer, 90, 328, "PACKAGE", 2, MUTED);
        drawText(renderer, 1030, 328, "FORMAT", 2, MUTED);
        drawText(renderer, 1120, 328, "STATUS", 2, MUTED);
        fill(renderer, 88, 358, 1088, 1, LINE);

        if (packages.empty()) {
            fill(renderer, 120, 420, 1024, 360, PANEL2);
            outline(renderer, 120, 420, 1024, 360, LINE);
            fill(renderer, 570, 475, 120, 5, CYAN);
            drawText(renderer, 390, 540, "NO PACKAGE FILES FOUND", 4, TEXT);
            drawText(renderer, 270, 610, "CONNECT A USB DRIVE OR ADD FILES TO DATA/PKG", 2, MUTED);
            drawText(renderer, 440, 680, "PRESS TRIANGLE TO SCAN AGAIN", 2, CYAN);
        } else {
            const std::size_t end = std::min(packages.size(), scrollTop + kVisibleRows);
            int y = 382;
            for (std::size_t i = scrollTop; i < end; ++i, y += 58) {
                const bool active = i == selected;
                if (active) {
                    fill(renderer, 76, y - 7, 1112, 48, {28, 57, 91, 255});
                    fill(renderer, 76, y - 7, 5, 48, CYAN);
                    outline(renderer, 76, y - 7, 1112, 48, {52, 104, 151, 255});
                }
                drawText(renderer, 104, y + 6, shortName(packages[i].name, 46), 2,
                         active ? TEXT : Color{177,192,215,255});
                drawText(renderer, 1030, y + 6, "PKG", 2, MUTED);
                drawText(renderer, 1120, y + 6,
                         packages[i].validHeader ? "VALID" : "CHECK",
                         2, packages[i].validHeader ? GREEN : RED);
            }

            // Индикатор прокрутки (тонкая полоса справа от списка)
            if (packages.size() > kVisibleRows) {
                const int trackX = 1190;
                const int trackY = 382;
                const int trackH = kVisibleRows * 58 - 10;
                fill(renderer, trackX, trackY, 4, trackH, LINE);
                const float ratio = static_cast<float>(kVisibleRows) /
                                    static_cast<float>(packages.size());
                const int thumbH = std::max(20, static_cast<int>(trackH * ratio));
                const int maxScroll = static_cast<int>(packages.size() - kVisibleRows);
                const int thumbY = trackY + (maxScroll > 0
                    ? static_cast<int>((trackH - thumbH) *
                        (static_cast<float>(scrollTop) / maxScroll))
                    : 0);
                fill(renderer, trackX, thumbY, 4, thumbH, CYAN);
            }
        }

        // Right-side information panel.
        fill(renderer, 1240, 145, 628, 790, PANEL);
        outline(renderer, 1240, 145, 628, 790, LINE);
        drawText(renderer, 1280, 184, "PACKAGE DETAILS", 3, CYAN);
        fill(renderer, 1280, 230, 548, 2, LINE);
        if (!packages.empty() && selected < packages.size()) {
            const auto& item = packages[selected];
            drawText(renderer, 1280, 275, "SELECTED FILE", 2, MUTED);
            drawText(renderer, 1280, 320, shortName(item.name, 42), 3, TEXT);
            fill(renderer, 1280, 385, 548, 1, LINE);
            drawText(renderer, 1280, 425, "FILE SIZE", 2, MUTED);
            drawText(renderer, 1280, 463, item.sizeText, 3, TEXT);
            drawText(renderer, 1280, 535, "SOURCE", 2, MUTED);
            drawText(renderer, 1280, 573, shortName(item.source, 42), 2, TEXT);
            drawText(renderer, 1280, 605, "PATH", 2, MUTED);
            drawText(renderer, 1280, 637, shortName(item.path, 40), 2, TEXT);
            drawText(renderer, 1280, 700, "HEADER CHECK", 2, MUTED);
            fill(renderer, 1280, 735, 230, 42, item.validHeader ? Color{20,65,57,255} : Color{75,38,43,255});
            drawText(renderer, 1300, 749, item.validHeader ? "VALID PKG MAGIC" : "UNKNOWN HEADER",
                     2, item.validHeader ? GREEN : RED);
            drawText(renderer, 1280, 830, "HEADER CHECK IS NOT A FULL", 2, MUTED);
            drawText(renderer, 1280, 860, "INSTALLATION OR LICENSE CHECK.", 2, MUTED);
        } else {
            drawText(renderer, 1280, 330, "NOTHING SELECTED", 3, MUTED);
            drawText(renderer, 1280, 390, "PACKAGE DETAILS WILL", 2, MUTED);
            drawText(renderer, 1280, 420, "APPEAR HERE AFTER SCAN.", 2, MUTED);
        }

        // Footer: clear controller hints.
        fill(renderer, 52, 960, 1816, 2, LINE);
        drawChip(renderer, 72, 990, "UP", "MOVE", CYAN);
        drawChip(renderer, 250, 990, "X", "DETAILS", BLUE);
        drawChip(renderer, 470, 990, "TRI", "RESCAN", GREEN);
        drawChip(renderer, 700, 990, "SQ", "SORT", AMBER);
        drawChip(renderer, 930, 990, "O", "BACK / EXIT", RED);
        drawText(renderer, 1510, 1002, "EASYPSINSTALL  /  HOMEBREW", 2, MUTED);

        if (showInfo) {
            fill(renderer, 0, 0, kScreenWidth, kScreenHeight, {0,0,0,155});
            fill(renderer, 390, 345, 1140, 390, PANEL2);
            outline(renderer, 390, 345, 1140, 390, CYAN);
            fill(renderer, 390, 345, 1140, 7, CYAN);
            drawText(renderer, 470, 405, "ABOUT EASYPSINSTALL", 4, TEXT);
            drawText(renderer, 470, 485, "THIS VERSION SCANS PKG FILES AND CHECKS BASIC HEADERS.", 2, MUTED);
            drawText(renderer, 470, 535, "PACKAGE INSTALLATION IS NOT IMPLEMENTED YET.", 2, AMBER);
            drawText(renderer, 470, 635, "PRESS CIRCLE TO CLOSE", 2, CYAN);
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(1000 / 60);
    }

    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
