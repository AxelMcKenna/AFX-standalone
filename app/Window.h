#pragma once
#include "Control.h"
#include <SDL3/SDL.h>
#include <ft2build.h>
#include <map>
#include <string>
#include <tuple>
#include FT_FREETYPE_H

namespace deck {
// Everything the panel shows. The window redraws only when this changes.
struct View {
    Page page{};
    int scene{}, pad{}, step{}, bank{}, releaseType{}, bpm{};
    bool sceneOn{}, rolling{}, bassKilled{}, clipping{}, attention{};
    float release{}, power{};
    std::array<float, items.size()> values{};
    std::array<bool, items.size()> pressed{};
    std::string error, status;
    bool operator==(const View&) const = default;
};
View look(const Control& control, const rmx::Engine& engine);

struct Colour {
    Uint8 r, g, b;
};

class Window {
  public:
    ~Window();
    // Windowed has a title bar and can be moved; otherwise it sits over Mixxx.
    bool open(bool windowed);
    // Waits up to `milliseconds` for input. Returns false when asked to close.
    bool handleInput(Control& control, int milliseconds, double (*clock)());
    void draw(const View& view);
    // The screen lost part of the picture, so draw it again.
    bool exposed() const {
        return damaged;
    }

  private:
    enum class Weight { Medium, SemiBold, Bold };
    struct Label {
        SDL_Texture* texture;
        float w, h;
    };
    void place(Page page);
    void box(Rect r, Colour c, float radius = 6);
    void text(float x, float y, std::string_view s, int size, Colour c, bool centred = true,
              Weight weight = Weight::SemiBold);
    void key(const Item& item, const View& view, size_t index);
    void slider(const Item& item, float value);
    const Label& label(std::string_view s, int size, Weight weight);

    SDL_Window* window{};
    SDL_Renderer* renderer{};
    SDL_Texture* corner{};
    FT_Library freetype{};
    std::array<FT_Face, 3> faces{};
    std::map<std::tuple<std::string, int, Weight>, Label> labels;
    Page placed{Page::Every};
    bool overlay{}, touchSeen{}, damaged{true};
    double nextRaise{};
};
} // namespace deck
