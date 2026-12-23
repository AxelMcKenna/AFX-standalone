#include "Window.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fontconfig/fontconfig.h>

namespace deck {
View look(const Control& control, const rmx::Engine& engine) {
    const auto get = [&](Param p) { return engine.params.get(p); };
    View view;
    view.page = control.page();
    view.scene = static_cast<int>(get(Param::SceneType));
    view.sceneOn = get(Param::SceneOn) > .5f;
    view.pad = control.selectedPad();
    view.step = static_cast<int>(get(Param::XRoll));
    view.rolling = control.rolling();
    view.bank = get(Param::SampleSource) > .5f ? static_cast<int>(get(Param::Bank)) + 1 : 0;
    view.bassKilled = control.bassKilled();
    view.releaseType = static_cast<int>(get(Param::ReleaseType));
    view.release = get(Param::ReleaseAmount);
    view.power = control.powerHeld();
    if (view.page == Page::Menu)
        view.bpm = static_cast<int>(std::lround(engine.meters.tempo.load() * 10));
    for (size_t i = 0; i < items.size(); ++i) {
        view.pressed[i] = control.held(items[i]);
        if (items[i].param != Param::Count) {
            const auto& info = rmx::parameters[static_cast<size_t>(items[i].param)];
            view.values[i] = (get(items[i].param) - info.min) / (info.max - info.min);
        }
    }
    return view;
}

namespace {
constexpr float kCorner = 16;

std::string upper(std::string_view s) {
    std::string out(s);
    std::transform(out.begin(), out.end(), out.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return out;
}

std::string fontFile(const char* style) {
    FcPattern* wanted = FcNameParse(reinterpret_cast<const FcChar8*>(style));
    FcConfigSubstitute(nullptr, wanted, FcMatchPattern);
    FcDefaultSubstitute(wanted);
    FcResult result;
    FcPattern* found = FcFontMatch(nullptr, wanted, &result);
    FcChar8* path = nullptr;
    std::string file;
    if (found && FcPatternGetString(found, FC_FILE, 0, &path) == FcResultMatch)
        file = reinterpret_cast<const char*>(path);
    if (found)
        FcPatternDestroy(found);
    FcPatternDestroy(wanted);
    return file;
}
} // namespace

bool Window::open(bool windowed) {
    overlay = !windowed;
    // Only X11 lets the panel choose its own place over Mixxx.
    if (overlay) {
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "x11");
        // Without a window manager's help, so that Mixxx keeps the focus. It
        // ignores BROWSE when another window has it.
        SDL_SetHint(SDL_HINT_X11_FORCE_OVERRIDE_REDIRECT, "1");
        SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_RAISED, "0");
        SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, "0");
    }
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "0");
    const SDL_WindowFlags flags =
        overlay ? SDL_WINDOW_BORDERLESS | SDL_WINDOW_ALWAYS_ON_TOP | SDL_WINDOW_NOT_FOCUSABLE : 0;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_CreateWindowAndRenderer("AFX", static_cast<int>(kPanelWidth), static_cast<int>(kPanelHeight),
                                     flags, &window, &renderer)) {
        std::fprintf(stderr, "cannot open the panel: %s\n", SDL_GetError());
        return false;
    }
    SDL_SetRenderVSync(renderer, 1);

    // One white disc, stretched from its middle, draws every rounded box.
    constexpr int size = static_cast<int>(kCorner) * 2;
    SDL_Surface* disc = SDL_CreateSurface(size, size, SDL_PIXELFORMAT_RGBA32);
    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x) {
            const float distance =
                std::hypot(static_cast<float>(x) + .5f - kCorner, static_cast<float>(y) + .5f - kCorner);
            const float alpha = std::clamp(kCorner - distance + .5f, 0.f, 1.f);
            SDL_WriteSurfacePixel(disc, x, y, 255, 255, 255, static_cast<Uint8>(alpha * 255));
        }
    corner = SDL_CreateTextureFromSurface(renderer, disc);
    SDL_DestroySurface(disc);

    const std::array styles{"Inter Display:medium", "Inter Display:semibold", "Inter Display:bold"};
    if (FT_Init_FreeType(&freetype))
        return false;
    for (size_t i = 0; i < styles.size(); ++i)
        if (FT_New_Face(freetype, fontFile(styles[i]).c_str(), 0, &faces[i])) {
            std::fprintf(stderr, "cannot load a font for %s\n", styles[i]);
            return false;
        }
    return true;
}

Window::~Window() {
    for (auto& [name, item] : labels)
        SDL_DestroyTexture(item.texture);
    if (freetype)
        FT_Done_FreeType(freetype);
    SDL_DestroyTexture(corner);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

void Window::place(Page page) {
    if (placed == page)
        return;
    const bool wasNarrow = placed == Page::Library, narrow = page == Page::Library;
    const bool first = placed == Page::Every;
    placed = page;
    if (!first && narrow == wasNarrow)
        return;
    // Uncover Mixxx's library, but keep Bass Kill, Menu and Release in place.
    const int left = narrow ? static_cast<int>(kSideLeft) : 0;
    int x = 0, y = static_cast<int>(kPanelTop);
    if (!overlay && !first) {
        SDL_GetWindowPosition(window, &x, &y);
        x += narrow ? static_cast<int>(kSideLeft) : -static_cast<int>(kSideLeft);
    } else if (overlay) {
        x = left;
    }
    SDL_SetWindowSize(window, static_cast<int>(kPanelWidth) - left, static_cast<int>(kPanelHeight));
    if (overlay || !first)
        SDL_SetWindowPosition(window, x, y);
    SDL_SyncWindow(window);
}

bool Window::handleInput(Control& control, int milliseconds, double (*clock)()) {
    constexpr uint64_t mouse = 0;
    // Fingers are reported relative to the window, which is narrow over the library.
    const float left = placed == Page::Library ? kSideLeft : 0;
    const auto panelX = [&](float x) { return left + x * (kPanelWidth - left); };
    const auto panelY = [](float y) { return y * kPanelHeight; };
    // SDL finger numbers start at 1 on X11 but that is not promised.
    const auto finger = [](const SDL_TouchFingerEvent& e) { return e.fingerID + 1; };

    SDL_Event event;
    if (!SDL_WaitEventTimeout(&event, milliseconds))
        return true;
    do {
        switch (event.type) {
        case SDL_EVENT_QUIT:
            control.liftAll();
            return false;
        case SDL_EVENT_FINGER_DOWN:
            // From here on, X11's imitation mouse clicks would press things twice.
            if (!touchSeen)
                control.up(mouse);
            touchSeen = true;
            control.down(finger(event.tfinger), panelX(event.tfinger.x), panelY(event.tfinger.y), clock());
            break;
        case SDL_EVENT_FINGER_MOTION:
            control.move(finger(event.tfinger), panelX(event.tfinger.x), panelY(event.tfinger.y));
            break;
        case SDL_EVENT_FINGER_UP:
        case SDL_EVENT_FINGER_CANCELED:
            control.up(finger(event.tfinger));
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (!touchSeen && event.button.button == SDL_BUTTON_LEFT) {
                SDL_CaptureMouse(true);
                control.down(mouse, left + event.button.x, event.button.y, clock());
            }
            break;
        case SDL_EVENT_MOUSE_MOTION:
            control.move(mouse, left + event.motion.x, event.motion.y);
            break;
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (event.button.button == SDL_BUTTON_LEFT) {
                SDL_CaptureMouse(false);
                control.up(mouse);
            }
            break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
        case SDL_EVENT_WINDOW_HIDDEN:
        case SDL_EVENT_WINDOW_MINIMIZED:
            control.liftAll();
            break;
        case SDL_EVENT_WINDOW_EXPOSED:
            damaged = true;
            break;
        default:
            break;
        }
    } while (SDL_PollEvent(&event));
    return true;
}

const Window::Label& Window::label(std::string_view s, int size, Weight weight) {
    auto [entry, added] = labels.try_emplace({std::string(s), size, weight});
    if (!added)
        return entry->second;
    const FT_Face face = faces[static_cast<size_t>(weight)];
    FT_Set_Pixel_Sizes(face, 0, static_cast<FT_UInt>(size));
    int width = 0;
    for (const char c : s)
        if (!FT_Load_Char(face, static_cast<unsigned char>(c), FT_LOAD_DEFAULT))
            width += static_cast<int>(face->glyph->advance.x >> 6);
    const int ascent = size, height = size + size / 2;
    SDL_Surface* surface = SDL_CreateSurface(std::max(1, width + 2), height, SDL_PIXELFORMAT_RGBA32);
    SDL_ClearSurface(surface, 1, 1, 1, 0);
    int pen = 0;
    for (const char c : s) {
        if (FT_Load_Char(face, static_cast<unsigned char>(c), FT_LOAD_RENDER))
            continue;
        const FT_GlyphSlot glyph = face->glyph;
        for (int y = 0; y < static_cast<int>(glyph->bitmap.rows); ++y)
            for (int x = 0; x < static_cast<int>(glyph->bitmap.width); ++x) {
                const int atX = pen + glyph->bitmap_left + x, atY = ascent - glyph->bitmap_top + y;
                const Uint8 value = glyph->bitmap.buffer[y * glyph->bitmap.pitch + x];
                if (value && atX >= 0 && atX < surface->w && atY >= 0 && atY < surface->h)
                    SDL_WriteSurfacePixel(surface, atX, atY, 255, 255, 255, value);
            }
        pen += static_cast<int>(glyph->advance.x >> 6);
    }
    entry->second = {SDL_CreateTextureFromSurface(renderer, surface), static_cast<float>(surface->w),
                     static_cast<float>(surface->h)};
    SDL_DestroySurface(surface);
    return entry->second;
}

void Window::text(float x, float y, std::string_view s, int size, Colour c, bool centred, Weight weight) {
    if (s.empty())
        return;
    const Label& item = label(s, size, weight);
    SDL_SetTextureColorMod(item.texture, c.r, c.g, c.b);
    // Centre on the capitals: Inter's are 0.73 of the size, above a baseline at `size`.
    const float top = y - static_cast<float>(size) * (1 - .73f / 2);
    const SDL_FRect at{std::round(centred ? x - item.w / 2 : x), std::round(top), item.w, item.h};
    SDL_RenderTexture(renderer, item.texture, nullptr, &at);
}

void Window::box(Rect r, Colour c, float radius) {
    if (r.w <= 0 || r.h <= 0)
        return;
    const SDL_FRect at{r.x, r.y, r.w, r.h};
    radius = std::min({radius, r.w / 2, r.h / 2});
    SDL_SetTextureColorMod(corner, c.r, c.g, c.b);
    SDL_RenderTexture9Grid(renderer, corner, nullptr, kCorner - .5f, kCorner - .5f, kCorner - .5f,
                           kCorner - .5f, radius / kCorner, &at);
}

namespace {
// Buttons are graphite. A lit one is lighter with a bar under its name: white is
// selected, yellow is changing the sound now. Red is only for clipping.
constexpr Colour kBackground{9, 9, 10}, kCard{20, 21, 23}, kKey{42, 44, 48}, kWell{29, 30, 33},
    kLit{78, 81, 88}, kLine{74, 74, 80}, kInk{240, 240, 238}, kDim{146, 146, 152}, kLive{255, 208, 40},
    kRed{255, 74, 64};
} // namespace

void Window::slider(const Item& item, float value) {
    const auto& [x, y, w, h] = item.rect;
    box(item.rect, kWell);
    box({x, y, w * value, h}, kLit);
    box({x + 14, y + h - 8, w * value - 28, 4}, kLive, 2);
    text(x + 14, y + 21, item.label, 14, kInk, false);
    text(x + 14, y + h - 28, std::to_string(std::lround(value * 100)), 24, kInk, false, Weight::Bold);
}

void Window::key(const Item& item, const View& view, size_t index) {
    enum { Off, Selected, Live } state = Off;
    std::string name(item.label);
    int size = 15;
    switch (item.kind) {
    case Kind::Scene:
        state = view.scene != item.value ? Off : view.sceneOn ? Live : Selected;
        size = 17;
        break;
    case Kind::Pad:
        state = view.pad == item.value ? Selected : Off;
        size = 17;
        break;
    case Kind::Toggle:
        state = view.values[index] < .5f                                      ? Off
                : item.param == Param::Overdub || item.param == Param::Bypass ? Live
                                                                              : Selected;
        break;
    case Kind::Bank:
        name = view.bank ? "BANK " + std::to_string(view.bank) : "BANK\nBUILT-IN";
        break;
    case Kind::BassKill:
        state = view.bassKilled ? Live : Off;
        size = 20;
        break;
    case Kind::Menu:
        state = view.page == Page::Effects ? Off : Selected;
        name = view.page != Page::Effects ? "BACK"
               : view.clipping            ? "CLIP"
               : view.attention           ? "CHECK"
                                          : "MENU";
        size = 14;
        break;
    case Kind::ReleaseType:
        state = view.releaseType == item.value ? Selected : Off;
        break;
    default:
        break;
    }
    const auto& [x, y, w, h] = item.rect;
    box(item.rect, state != Off || view.pressed[index] ? kLit : kKey);
    if (item.kind == Kind::Power)
        box({x, y, w * view.power, h}, kRed);
    const auto split = name.find('\n');
    const float middle = y + h / 2, gap = static_cast<float>(size + 3) / 2;
    if (split == std::string::npos) {
        text(x + w / 2, middle, name, size, kInk);
    } else {
        text(x + w / 2, middle - gap, name.substr(0, split), size, kInk);
        text(x + w / 2, middle + gap, name.substr(split + 1), size, kInk);
    }
    const bool clip = item.kind == Kind::Menu && view.clipping;
    if (state != Off || clip)
        box({x + w / 2 - 16, y + h - 12, 32, 5}, clip ? kRed : state == Live ? kLive : kInk, 2);
}

void Window::draw(const View& view) {
    place(view.page);
    damaged = false;
    SDL_SetRenderDrawColor(renderer, kBackground.r, kBackground.g, kBackground.b, 255);
    SDL_RenderClear(renderer);
    // Draw in panel coordinates even when the window only covers the right side.
    const int left = view.page == Page::Library ? static_cast<int>(kSideLeft) : 0;
    const SDL_Rect viewport{-left, 0, static_cast<int>(kPanelWidth), static_cast<int>(kPanelHeight)};
    SDL_SetRenderViewport(renderer, &viewport);

    const auto heading = [&](float x, std::string_view name, std::string_view note = {}) {
        text(x, 21, name, 13, kDim, false, Weight::Bold);
        text(x + 74, 21, note, 13, kLive, false, Weight::Bold);
    };
    box({1078, 6, 98, 374}, kCard, 10);
    text(1127, 21, "MIX", 13, kDim, true, Weight::Bold);
    box({1182, 6, 98, 374}, kCard, 10);
    text(1231, 21, "RELEASE", 13, kDim, true, Weight::Bold);
    if (view.page != Page::Library) {
        box({0, 6, 490, 374}, kCard, 10);
        box({496, 6, 576, 374}, kCard, 10);
    }
    if (view.page == Page::Effects) {
        heading(14, "EFFECTS", view.sceneOn ? upper(rmx::sceneNames[static_cast<size_t>(view.scene)]) : "");
        std::array<float, rmx::parameterCount> defaults{};
        for (size_t i = 0; i < defaults.size(); ++i)
            defaults[i] = rmx::parameters[i].initial;
        const auto beat = [&](int step) {
            const auto name = rmx::xPadBeatNames[rmx::xPadBeatChoice(defaults, static_cast<float>(step))];
            // The engine writes whole beats as 4/1.
            return std::string(name.ends_with("/1") ? name.substr(0, name.size() - 2) : name);
        };
        heading(510, "DRUMS",
                view.rolling ? upper(rmx::drumNames[static_cast<size_t>(view.pad)]) + "  " + beat(view.step)
                             : "");
        const Rect strip{504, 120, 560, 168};
        box(strip, kWell);
        for (int i = 0; i < 8; ++i) {
            const float x = strip.x + static_cast<float>(i) * 70;
            const bool lit = view.rolling && view.step == i;
            if (lit) {
                box({x, strip.y, 70, strip.h}, kLit);
                box({x + 19, strip.y + 152, 32, 5}, kLive, 2);
            } else if (i > 0 && !(view.rolling && view.step == i - 1)) {
                box({x - 1, strip.y + 26, 2, 116}, kLine, 1);
            }
            text(x + 35, strip.y + 84, beat(i), 21, kInk, true, Weight::Bold);
        }
    } else if (view.page == Page::Menu) {
        heading(14, "TEMPO");
        heading(510, "RELEASE STYLE");
        text(86, 66, std::to_string(view.bpm / 10) + "." + std::to_string(view.bpm % 10), 38, kInk, true,
             Weight::Bold);
        text(86, 100, "BPM", 13, kDim, true, Weight::Bold);
        text(504, 332, view.status, 14, kDim, false, Weight::Medium);
    }
    for (size_t i = 0; i < items.size(); ++i) {
        const Item& item = items[i];
        if (!onPage(item, view.page) || item.kind == Kind::Strip || item.kind == Kind::Lever)
            continue;
        if (item.kind == Kind::Slider)
            slider(item, view.values[i]);
        else
            key(item, view, i);
    }

    box({1190, 34, 82, 338}, kWell);
    for (int i = 0; i < 5; ++i)
        box({1221, 158 + static_cast<float>(i) * 38, 20, 3}, kLine, 1);
    text(1231, 354, "PULL", 13, kDim);
    const float handle = 34 + view.release * leverTravel;
    box({1190, handle, 82, 82}, kLit);
    constexpr std::array releaseNames{"SPIN", "ECHO", "BRAKE"};
    text(1231, handle + 30, releaseNames[static_cast<size_t>(view.releaseType)], 15, kInk);
    for (int i = 0; i < 3; ++i)
        box({1213, handle + 52 + static_cast<float>(i) * 8, 36, 3}, view.release > 0 ? kLive : kInk, 1);

    if (!view.error.empty() && view.page != Page::Library) {
        box({0, 6, 1072, 26}, kRed, 6);
        text(536, 19, view.error, 14, kBackground, true, Weight::Bold);
    }
    SDL_RenderPresent(renderer);

    // Nothing manages this window, so another one could end up above it.
    const double now = static_cast<double>(SDL_GetTicks()) / 1000;
    if (overlay && now >= nextRaise) {
        SDL_RaiseWindow(window);
        nextRaise = now + 1;
    }
}
} // namespace deck
