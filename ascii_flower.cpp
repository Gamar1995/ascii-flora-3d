//ASCII Flora

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#endif

static constexpr float PI = 3.14159265358979323846f;

struct Vec3 {
    float x, y, z;
};

struct Color {
    uint8_t r, g, b;
};

static inline float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static inline float lerpf(float a, float b, float t) {
    return a + (b - a) * t;
}

static inline float smoothstep(float e0, float e1, float x) {
    if (e1 <= e0) return x >= e1 ? 1.0f : 0.0f;
    float t = clampf((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static inline Color lerpColor(Color a, Color b, float t) {
    t = clampf(t, 0.0f, 1.0f);
    return {
        static_cast<uint8_t>(a.r + (b.r - a.r) * t),
        static_cast<uint8_t>(a.g + (b.g - a.g) * t),
        static_cast<uint8_t>(a.b + (b.b - a.b) * t)
    };
}

static inline uint32_t toBGRA(Color c) {
    return (0xFFu << 24) | (static_cast<uint32_t>(c.r) << 16) |
           (static_cast<uint32_t>(c.g) << 8) | static_cast<uint32_t>(c.b);
}

static inline uint32_t blendPixel(uint32_t dst, Color src, float alpha) {
    uint8_t dr = (dst >> 16) & 0xFF;
    uint8_t dg = (dst >> 8) & 0xFF;
    uint8_t db = dst & 0xFF;
    uint8_t r = static_cast<uint8_t>(dr + (src.r - dr) * alpha);
    uint8_t g = static_cast<uint8_t>(dg + (src.g - dg) * alpha);
    uint8_t b = static_cast<uint8_t>(db + (src.b - db) * alpha);
    return (0xFFu << 24) | (static_cast<uint32_t>(r) << 16) |
           (static_cast<uint32_t>(g) << 8) | static_cast<uint32_t>(b);
}


// 12 Flores + Paletas, Detalhes e Estados de Transicao


enum FlowerType {
    FLOWER_LILY = 0,
    FLOWER_ROSE = 1,
    FLOWER_LOTUS = 2,
    FLOWER_SUNFLOWER = 3,
    FLOWER_TULIP = 4,
    FLOWER_ORCHID = 5,
    FLOWER_SAKURA = 6,
    FLOWER_DAISY = 7,
    FLOWER_DAHLIA = 8,
    FLOWER_IMPATIENS = 9,
    FLOWER_LAVENDER = 10,
    FLOWER_HIBISCUS = 11,
    FLOWER_VISIBLE_COUNT = 12,
    FLOWER_SECRET_TUNG = 12
};

enum PaletteType {
    PAL_EMBER = 0,
    PAL_SAKURA = 1,
    PAL_CYAN = 2,
    PAL_GOLD = 3,
    PAL_COUNT = 4
};

enum DetailLevel {
    DET_LOW = 0,
    DET_MED = 1,
    DET_HIGH = 2,
    DET_ULTRA = 3,
    DET_COUNT = 4
};

enum TransitionState {
    TRANS_NONE = 0,
    TRANS_CLOSING = 1,
    TRANS_SWIRLING = 2
};

static const char* FLOWER_NAMES[FLOWER_VISIBLE_COUNT] = {
    "1 Lirio", "2 Rosa", "3 Lotus", "4 Girassol", "5 Tulipa", "6 Orquidea",
    "7 Sakura", "8 Margarida", "9 Dalia", "0 Maria-SV", "- Lavanda", "= Hibisco"
};

static const char* PALETTE_NAMES[PAL_COUNT] = {
    "Brasa", "Sakura", "Ciano", "Dourado"
};

static const char* DETAIL_NAMES[DET_COUNT] = {
    "Baixo", "Medio", "Alto", "Ultra"
};

static Color samplePaletteRaw(int palette, float t) {
    t = clampf(t, 0.0f, 1.0f);
    static const Color stops[PAL_COUNT][4] = {
        { {92, 8, 10}, {225, 30, 12}, {255, 118, 18}, {255, 244, 120} },
        { {92, 14, 52}, {220, 48, 126}, {255, 145, 196}, {255, 240, 248} },
        { {10, 32, 98}, {18, 120, 232}, {55, 218, 248}, {224, 252, 255} },
        { {112, 46, 6}, {225, 134, 14}, {255, 206, 38}, {255, 252, 200} }
    };
    int p = palette % PAL_COUNT;
    float scaled = t * 3.0f;
    int idx = static_cast<int>(scaled);
    if (idx >= 3) return stops[p][3];
    return lerpColor(stops[p][idx], stops[p][idx + 1], scaled - idx);
}

static Color sampleFoliage(float t) {
    t = clampf(t, 0.0f, 1.0f);
    static const Color stops[4] = {
        {14, 48, 22}, {28, 108, 44}, {64, 168, 68}, {142, 218, 104}
    };
    float scaled = t * 3.0f;
    int idx = static_cast<int>(scaled);
    if (idx >= 3) return stops[3];
    return lerpColor(stops[idx], stops[idx + 1], scaled - idx);
}

static Color sampleWood(float t) {
    t = clampf(t, 0.0f, 1.0f);
    static const Color stops[4] = {
        {74, 44, 24}, {142, 88, 48}, {198, 138, 84}, {240, 198, 144}
    };
    float scaled = t * 3.0f;
    int idx = static_cast<int>(scaled);
    if (idx >= 3) return stops[3];
    return lerpColor(stops[idx], stops[idx + 1], scaled - idx);
}

// Fonte Bitmap 5x7 Embutida (ASCII 32..126) + Icone de Flor 13x13

static const uint8_t FONT5X7[95][5] = {
    {0x00,0x00,0x00,0x00,0x00},{0x00,0x00,0x5F,0x00,0x00},{0x00,0x07,0x00,0x07,0x00},
    {0x14,0x7F,0x14,0x7F,0x14},{0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,0x08,0x64,0x62},
    {0x36,0x49,0x55,0x22,0x50},{0x00,0x05,0x03,0x00,0x00},{0x00,0x1C,0x22,0x41,0x00},
    {0x00,0x41,0x22,0x1C,0x00},{0x14,0x08,0x3E,0x08,0x14},{0x08,0x08,0x3E,0x08,0x08},
    {0x00,0x50,0x30,0x00,0x00},{0x08,0x08,0x08,0x08,0x08},{0x00,0x60,0x60,0x00,0x00},
    {0x20,0x10,0x08,0x04,0x02},{0x3E,0x51,0x49,0x45,0x3E},{0x00,0x42,0x7F,0x40,0x00},
    {0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},{0x18,0x14,0x12,0x7F,0x10},
    {0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1E},{0x00,0x36,0x36,0x00,0x00},
    {0x00,0x56,0x36,0x00,0x00},{0x08,0x14,0x22,0x41,0x00},{0x14,0x14,0x14,0x14,0x14},
    {0x00,0x41,0x22,0x14,0x08},{0x02,0x01,0x51,0x09,0x06},{0x32,0x49,0x79,0x41,0x3E},
    {0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},
    {0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},{0x7F,0x09,0x09,0x09,0x01},
    {0x3E,0x41,0x49,0x49,0x7A},{0x7F,0x08,0x08,0x08,0x7F},{0x00,0x41,0x7F,0x41,0x00},
    {0x20,0x40,0x41,0x3F,0x01},{0x7F,0x08,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},
    {0x7F,0x02,0x0C,0x02,0x7F},{0x7F,0x04,0x08,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x09,0x09,0x09,0x06},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,0x09,0x19,0x29,0x46},
    {0x46,0x49,0x49,0x49,0x31},{0x01,0x01,0x7F,0x01,0x01},{0x3F,0x40,0x40,0x40,0x3F},
    {0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,0x08,0x14,0x63},
    {0x07,0x08,0x70,0x08,0x07},{0x61,0x51,0x49,0x45,0x43},{0x00,0x7F,0x41,0x41,0x00},
    {0x02,0x04,0x08,0x10,0x20},{0x00,0x41,0x41,0x7F,0x00},{0x04,0x02,0x01,0x02,0x04},
    {0x40,0x40,0x40,0x40,0x40},{0x00,0x01,0x02,0x04,0x00},{0x20,0x54,0x54,0x54,0x78},
    {0x7F,0x48,0x44,0x44,0x38},{0x38,0x44,0x44,0x44,0x20},{0x38,0x44,0x44,0x48,0x7F},
    {0x38,0x54,0x54,0x54,0x18},{0x08,0x7E,0x09,0x01,0x02},{0x0C,0x52,0x52,0x52,0x3E},
    {0x7F,0x08,0x04,0x04,0x78},{0x00,0x44,0x7D,0x40,0x00},{0x20,0x40,0x44,0x3D,0x00},
    {0x7F,0x10,0x28,0x44,0x00},{0x00,0x41,0x7F,0x40,0x00},{0x7C,0x04,0x18,0x04,0x78},
    {0x7C,0x08,0x04,0x04,0x78},{0x38,0x44,0x44,0x44,0x38},{0x7C,0x14,0x14,0x14,0x08},
    {0x08,0x14,0x14,0x18,0x7C},{0x7C,0x08,0x04,0x04,0x08},{0x48,0x54,0x54,0x54,0x20},
    {0x04,0x3F,0x44,0x40,0x20},{0x3C,0x40,0x40,0x20,0x7C},{0x1C,0x20,0x40,0x20,0x1C},
    {0x3C,0x40,0x30,0x40,0x3C},{0x44,0x28,0x10,0x28,0x44},{0x0C,0x50,0x50,0x50,0x3C},
    {0x44,0x64,0x54,0x4C,0x44},{0x00,0x08,0x36,0x41,0x00},{0x00,0x00,0x7F,0x00,0x00},
    {0x00,0x41,0x36,0x08,0x00},{0x08,0x04,0x08,0x10,0x08}
};

// Flor lateral
static const char* SECRET_FLOWER_ICON[13] = {
    "....#####....",
    "...#######...",
    "..###...###..",
    ".##.......##.",
    "###..###..###",
    "###.#####.###",
    "..#.#####.#..",
    ".##..###..##.",
    ".###.....###.",
    "..####.####..",
    "...##...##...",
    "......#......",
    ".....###....."
};

// Estruturas da UI

struct RectI {
    int x, y, w, h;
    bool contains(int px, int py) const {
        return px >= x && px < x + w && py >= y && py < y + h;
    }
};

enum ButtonId {
    BTN_NONE = -1,
    BTN_FLOWER_0 = 0,
    BTN_FLOWER_11 = 11,
    BTN_PLAY = 30,
    BTN_REPLAY = 31,
    BTN_AUTOROT = 32,
    BTN_PALETTE = 33,
    BTN_DETAIL = 34,
    BTN_STEM = 35,
    BTN_HIDE = 36,
    BTN_SECRET = 99
};

struct UIButton {
    int id;
    RectI rect;
    std::string label;
    bool active;
};

struct Cell {
    char ch;
    float z;
    Color col;
};

struct Particle {
    float x, y, z;
    float vx, vy, vz;
    float life, maxLife;
    float orbitAng, orbitRad, orbitY;
    char ch;
};

// Motor Principal + Transicoes Fluidas + Interface Minimalista

class AsciiFloraApp {
public:
    int width = 1040;
    int height = 820;
    int cellW = 6;
    int cellH = 9;
    int cols = 0;
    int rows = 0;
    int gridOffsetX = 0;
    int gridOffsetY = 0;

    HDC memDC = nullptr;
    HBITMAP dibBmp = nullptr;
    HBITMAP oldBmp = nullptr;
    uint32_t* pixels = nullptr;

    std::vector<Cell> grid;
    std::vector<Particle> particles;
    uint32_t rng = 0x51A7F00Du;

    FlowerType flower = FLOWER_LILY;
    FlowerType targetFlower = FLOWER_LILY;
    TransitionState transState = TRANS_NONE;
    float swirlTimer = 0.0f;
    float swirlMix = 0.0f;

    PaletteType prevPalette = PAL_EMBER;
    PaletteType palette = PAL_EMBER;
    float paletteBlend = 1.0f;

    DetailLevel detail = DET_HIGH;
    DetailLevel pendingDetail = DET_HIGH;

    bool showStem = true;
    float stemVis = 1.0f;

    float bloom = 0.0f;
    float bloomSpeed = 0.25f;
    bool playing = true;
    bool autoRotate = true;
    bool showUI = true;

    float yaw = 0.38f;
    float pitch = 0.36f;
    float targetPitch = 0.36f;
    float velYaw = 0.0f;
    float velPitch = 0.0f;
    float zoom = 0.94f;
    float targetZoom = 0.94f;
    float timeSec = 0.0f;

    bool draggingOrbit = false;
    bool draggingSlider = false;
    int lastMouseX = 0;
    int lastMouseY = 0;
    int hoverMouseX = -1;
    int hoverMouseY = -1;

    RectI hudPanel = {0, 0, 0, 0};
    RectI sliderTrack = {0, 0, 0, 0};
    RectI secretBtnRect = {0, 0, 0, 0};
    std::vector<UIButton> buttons;

    float randf() {
        rng ^= rng << 13;
        rng ^= rng >> 17;
        rng ^= rng << 5;
        return (rng & 0xFFFFFFu) / 16777216.0f;
    }

    Color sampleBlendedPalette(float t) const {
        if (paletteBlend >= 0.999f) return samplePaletteRaw(palette, t);
        Color c0 = samplePaletteRaw(prevPalette, t);
        Color c1 = samplePaletteRaw(palette, t);
        return lerpColor(c0, c1, smoothstep(0.0f, 1.0f, paletteBlend));
    }

    float detailScale() const {
        static const float s[DET_COUNT] = { 0.80f, 1.05f, 1.35f, 1.70f };
        return s[detail];
    }

    void updateGridDimensions() {
        static const int cw[DET_COUNT] = { 9, 7, 6, 5 };
        static const int ch[DET_COUNT] = { 13, 10, 9, 8 };
        cellW = cw[detail];
        cellH = ch[detail];
        cols = std::max(1, width / cellW);
        rows = std::max(1, height / cellH);
        gridOffsetX = (width - cols * cellW) / 2;
        gridOffsetY = (height - rows * cellH) / 2;
        grid.resize(cols * rows);
    }

    void initParticles() {
        particles.clear();
        const char* pchars = "*+.'^10:~";
        int n = static_cast<int>(std::strlen(pchars));
        for (int i = 0; i < 84; ++i) {
            Particle p;
            respawnParticle(p, true);
            p.orbitAng = (i * 2.39996323f);
            p.orbitRad = 0.14f + (i % 14) * 0.085f;
            p.orbitY = ((i % 13) - 6) * 0.11f;
            p.ch = pchars[i % n];
            particles.push_back(p);
        }
    }

    void respawnParticle(Particle& p, bool randomLife) {
        float ang = randf() * 2.0f * PI;
        float rad = 0.15f + randf() * 1.55f;
        p.x = std::cos(ang) * rad;
        p.z = std::sin(ang) * rad;
        p.y = -0.25f + randf() * 0.9f;
        p.vx = (randf() - 0.5f) * 0.14f;
        p.vy = 0.28f + randf() * 0.42f;
        p.vz = (randf() - 0.5f) * 0.14f;
        p.maxLife = 2.0f + randf() * 2.4f;
        p.life = randomLife ? (randf() * p.maxLife) : 0.0f;
    }

    float idealPitchFor(FlowerType f) const {
        if (f == FLOWER_SECRET_TUNG) return 0.08f;
        if (f == FLOWER_ORCHID) return 0.16f;
        if (f == FLOWER_LAVENDER) return 0.22f;
        if (f == FLOWER_TULIP) return showStem ? 0.22f : 0.36f;
        if (f == FLOWER_SUNFLOWER || f == FLOWER_DAISY) return showStem ? 0.46f : 0.78f;
        if (f == FLOWER_LOTUS || f == FLOWER_SAKURA || f == FLOWER_IMPATIENS) return 0.44f;
        if (f == FLOWER_DAHLIA || f == FLOWER_HIBISCUS) return 0.40f;
        return showStem ? 0.36f : 0.56f;
    }

    void resetView() {
        targetPitch = idealPitchFor(targetFlower);
        targetZoom = (targetFlower == FLOWER_SECRET_TUNG) ? 0.96f : (showStem ? 0.94f : 1.04f);
        velYaw = 0.0f;
        velPitch = 0.0f;
    }

    void selectFlower(FlowerType f) {
        targetFlower = f;
        targetPitch = idealPitchFor(f);
        targetZoom = (f == FLOWER_SECRET_TUNG) ? 0.96f : (showStem ? 0.94f : 1.04f);

        if (f == flower && transState == TRANS_NONE) {
            playing = true;
            return;
        }
        if (bloom <= 0.03f) {
            transState = TRANS_SWIRLING;
            swirlTimer = 0.0f;
            playing = true;
        } else {
            transState = TRANS_CLOSING;
            playing = true;
        }
    }

    void destroyBuffer() {
        if (memDC) {
            if (oldBmp) SelectObject(memDC, oldBmp);
            if (dibBmp) DeleteObject(dibBmp);
            DeleteDC(memDC);
        }
        memDC = nullptr;
        dibBmp = nullptr;
        oldBmp = nullptr;
        pixels = nullptr;
    }

    void resize(HWND hwnd, int w, int h) {
        if (w <= 0 || h <= 0) return;
        width = w;
        height = h;
        updateGridDimensions();

        destroyBuffer();
        HDC screenDC = GetDC(hwnd);
        memDC = CreateCompatibleDC(screenDC);

        BITMAPINFO bmi;
        std::memset(&bmi, 0, sizeof(bmi));
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = w;
        bmi.bmiHeader.biHeight = -h;
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;

        void* bits = nullptr;
        dibBmp = CreateDIBSection(screenDC, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
        oldBmp = static_cast<HBITMAP>(SelectObject(memDC, dibBmp));
        pixels = static_cast<uint32_t*>(bits);
        ReleaseDC(hwnd, screenDC);

        layoutUI();
    }

    void layoutUI() {
        buttons.clear();
        // Botao lateral canto inferior esquerdo
        secretBtnRect = { 14, height - 40, 26, 26 };

        int panelW = std::min(width - 104, 840);
        int panelH = 116;
        int panelX = (width - panelW) / 2;
        int panelY = height - panelH - 14;
        hudPanel = { panelX, panelY, panelW, panelH };

        int pad = 10;
        int gap = 6;
        int btnH = 24;

        int btnW = (panelW - pad * 2 - gap * 5) / 6;
        int row1Y = panelY + 8;
        int row2Y = panelY + 38;
        for (int i = 0; i < 6; ++i) {
            UIButton b1;
            b1.id = BTN_FLOWER_0 + i;
            b1.rect = { panelX + pad + i * (btnW + gap), row1Y, btnW, btnH };
            b1.label = FLOWER_NAMES[i];
            b1.active = (targetFlower == static_cast<FlowerType>(i));
            buttons.push_back(b1);

            UIButton b2;
            b2.id = BTN_FLOWER_0 + 6 + i;
            b2.rect = { panelX + pad + i * (btnW + gap), row2Y, btnW, btnH };
            b2.label = FLOWER_NAMES[6 + i];
            b2.active = (targetFlower == static_cast<FlowerType>(6 + i));
            buttons.push_back(b2);
        }

        int row3Y = panelY + 74;
        int ctrlH = 28;
        int cx = panelX + pad;

        auto addCtrl = [&](int id, int w, const std::string& lbl, bool act) {
            UIButton b;
            b.id = id;
            b.rect = { cx, row3Y, w, ctrlH };
            b.label = lbl;
            b.active = act;
            buttons.push_back(b);
            cx += w + gap;
        };

        addCtrl(BTN_PLAY, 62, playing ? "Pausar" : "Play", playing);
        addCtrl(BTN_REPLAY, 72, "Reiniciar", false);
        addCtrl(BTN_AUTOROT, 72, autoRotate ? "Girar:ON" : "Girar:OFF", autoRotate);
        addCtrl(BTN_PALETTE, 82, std::string("Cor:") + PALETTE_NAMES[palette], false);
        addCtrl(BTN_DETAIL, 78, std::string("Det:") + DETAIL_NAMES[pendingDetail], pendingDetail >= DET_HIGH);
        addCtrl(BTN_STEM, 74, showStem ? "Caule:ON" : "Caule:OFF", showStem);

        int hideW = 60;
        int hideX = panelX + panelW - pad - hideW;
        UIButton bHide;
        bHide.id = BTN_HIDE;
        bHide.rect = { hideX, row3Y, hideW, ctrlH };
        bHide.label = "Ocultar";
        bHide.active = false;
        buttons.push_back(bHide);

        int sliderX = cx + 6;
        int sliderW = std::max(56, hideX - sliderX - 10);
        sliderTrack = { sliderX, row3Y + 12, sliderW, 8 };
    }

    void update(float dt) {
        dt = clampf(dt, 0.001f, 0.05f);
        timeSec += dt;

        if (paletteBlend < 1.0f) {
            paletteBlend = std::min(1.0f, paletteBlend + dt * 2.4f);
        }

        float stemTarget = showStem ? 1.0f : 0.0f;
        stemVis = lerpf(stemVis, stemTarget, 1.0f - std::exp(-6.5f * dt));

        float desiredSwirl = 0.0f;
        if (transState == TRANS_CLOSING) {
            float closeRate = 0.55f + 0.95f * smoothstep(0.0f, 1.0f, bloom);
            bloom = std::max(0.0f, bloom - closeRate * dt);
            desiredSwirl = 1.0f - smoothstep(0.0f, 0.45f, bloom);
            if (autoRotate) yaw += 0.55f * dt;
            if (bloom <= 0.002f) {
                bloom = 0.0f;
                flower = targetFlower;
                transState = TRANS_SWIRLING;
                swirlTimer = 0.0f;
            }
        } else if (transState == TRANS_SWIRLING) {
            desiredSwirl = 1.0f;
            swirlTimer += dt;
            yaw += 0.90f * dt;
            if (swirlTimer >= 0.32f) {
                flower = targetFlower;
                transState = TRANS_NONE;
                playing = true;
            }
        } else {
            if (playing && bloom < 1.0f) {
                float easeRate = bloomSpeed * (0.65f + 0.65f * std::sin(clampf(bloom, 0.02f, 0.98f) * PI));
                bloom = std::min(1.0f, bloom + easeRate * dt);
            }
            desiredSwirl = 1.0f - smoothstep(0.0f, 0.24f, bloom);
        }

        swirlMix = lerpf(swirlMix, desiredSwirl, 1.0f - std::exp(-7.5f * dt));

        float camEase = 1.0f - std::exp(-5.5f * dt);
        zoom = lerpf(zoom, targetZoom, camEase);

        if (!draggingOrbit) {
            yaw += velYaw * dt;
            if (std::abs(velPitch) > 0.005f) {
                pitch = clampf(pitch + velPitch * dt, -1.25f, 1.45f);
                targetPitch = pitch;
            } else {
                pitch = lerpf(pitch, targetPitch, camEase);
            }
            float damp = std::exp(-5.5f * dt);
            velYaw *= damp;
            velPitch *= damp;
            if (autoRotate && transState == TRANS_NONE) {
                yaw += 0.28f * dt;
            }
        }

        for (auto& pt : particles) {
            pt.life += dt;
            if (pt.life >= pt.maxLife) {
                respawnParticle(pt, false);
            } else {
                pt.x += pt.vx * dt;
                pt.y += pt.vy * dt;
                pt.z += pt.vz * dt;
            }
        }
    }

    void plotColorPoint(Vec3 p, float shade, Color col, char forcedChar = 0) {
        if (flower != FLOWER_SECRET_TUNG) {
            float sway = std::sin(timeSec * 1.4f) * 0.030f * clampf((p.y + 1.5f) * 0.4f, 0.0f, 1.2f);
            p.x += sway;
        }

        float cy = std::cos(yaw), sy = std::sin(yaw);
        float x1 = p.x * cy + p.z * sy;
        float z1 = -p.x * sy + p.z * cy;
        float y1 = p.y;

        float cp = std::cos(pitch), sp = std::sin(pitch);
        float y2 = y1 * cp + z1 * sp;
        float z2 = -y1 * sp + z1 * cp;
        float x2 = x1;

        float camDist = ((flower == FLOWER_SECRET_TUNG) ? 5.10f : lerpf(4.55f, 5.25f, stemVis)) / zoom;
        float zCam = z2 + camDist;
        if (zCam < 0.4f) return;

        float fov = static_cast<float>(std::min(width, height)) * 1.00f;
        float centerY = showUI ? (height * 0.43f) : (height * 0.50f);
        float sx = width * 0.5f + (x2 * fov) / zCam;
        float sy_px = centerY - (y2 * fov) / zCam;

        int gx = static_cast<int>(sx - gridOffsetX) / cellW;
        int gy = static_cast<int>(sy_px - gridOffsetY) / cellH;
        if (gx < 0 || gx >= cols || gy < 0 || gy >= rows) return;

        float invZ = 1.0f / zCam;
        Cell& c = grid[gy * cols + gx];
        if (invZ > c.z) {
            c.z = invZ;
            static const char* ramp = ".,:;~=+*x#%&@";
            if (forcedChar) {
                c.ch = forcedChar;
            } else {
                float depthCue = clampf((invZ - 0.15f) * 2.2f, -0.14f, 0.20f);
                int idx = static_cast<int>(clampf(shade + depthCue, 0.0f, 0.999f) * 13.0f);
                c.ch = ramp[idx];
            }
            c.col = col;
        }
    }

    void plotPoint(Vec3 p, float shade, float colorT, char forcedChar = 0) {
        plotColorPoint(p, shade, sampleBlendedPalette(colorT), forcedChar);
    }

    void drawCoreSeed(float yCenter, float intensity) {
        if (intensity <= 0.01f) return;
        float rad = 0.06f + 0.12f * intensity;
        for (int i = 0; i < 28; ++i) {
            float frac = i / 28.0f;
            float a = i * 2.39996323f + timeSec * 2.8f;
            float r = std::sqrt(frac) * rad;
            float yy = yCenter + (frac - 0.5f) * rad * 1.6f;
            Vec3 pt = { r * std::cos(a), yy, r * std::sin(a) };
            plotPoint(pt, 0.55f + 0.45f * intensity, 0.62f + 0.38f * (1.0f - frac), (i % 3 == 0) ? '*' : '+');
        }
    }

    // Geometria Botanica & Primitivas 3D

    void drawReceptacle(float yTop, float heightCup, float topRad, float botRad, float grow) {
        float g = grow * stemVis;
        if (g <= 0.01f) return;
        float ds = detailScale();
        int uSteps = std::max(4, static_cast<int>(10 * ds));
        int aSteps = static_cast<int>(16 * ds);
        float s = smoothstep(0.0f, 0.35f, g);
        for (int iu = 0; iu <= uSteps; ++iu) {
            float u = static_cast<float>(iu) / uSteps;
            float y = yTop - u * heightCup * s;
            float r = lerpf(topRad, botRad, std::pow(u, 0.75f)) * s;
            for (int ia = 0; ia < aSteps; ++ia) {
                float a = (ia * 2.0f * PI) / aSteps;
                float lx = std::cos(a);
                Vec3 pt = { r * lx, y, r * std::sin(a) };
                plotColorPoint(pt, 0.28f + 0.44f * (0.5f + 0.5f * lx), sampleFoliage(0.20f + 0.46f * (0.5f + 0.5f * lx)));
            }
        }
    }

    static Vec3 evalStemAxis(float yTop, float yBot, float bendX, float u) {
        float y = lerpf(yTop, yBot, u);
        float cx = bendX * std::sin(u * PI * 0.85f) * u;
        float cz = 0.06f * std::sin(u * PI);
        return { cx, y, cz };
    }

    static Vec3 evalBranch(Vec3 p0, Vec3 pCtrl, Vec3 p1, float u) {
        float im = 1.0f - u;
        return {
            im * im * p0.x + 2.0f * im * u * pCtrl.x + u * u * p1.x,
            im * im * p0.y + 2.0f * im * u * pCtrl.y + u * u * p1.y,
            im * im * p0.z + 2.0f * im * u * pCtrl.z + u * u * p1.z
        };
    }

    void drawBranchTube(Vec3 p0, Vec3 pCtrl, Vec3 p1, float r0, float r1, float grow) {
        float g = grow * stemVis;
        if (g <= 0.008f) return;
        float ds = detailScale();
        int uSteps = std::max(5, static_cast<int>(38 * ds * g));
        int aSteps = static_cast<int>(10 * ds);
        float radScale = smoothstep(0.0f, 0.22f, g);
        for (int iu = 0; iu <= uSteps; ++iu) {
            float u = (static_cast<float>(iu) / uSteps) * g;
            Vec3 ax = evalBranch(p0, pCtrl, p1, u);
            float rad = lerpf(r0, r1, u) * radScale;
            for (int ia = 0; ia < aSteps; ++ia) {
                float a = (ia * 2.0f * PI) / aSteps;
                float lx = std::cos(a);
                plotColorPoint({ax.x + rad * lx, ax.y, ax.z + rad * std::sin(a)},
                    0.30f + 0.45f * (0.5f + 0.5f * lx),
                    sampleFoliage(0.18f + 0.46f * (0.5f + 0.5f * lx)));
            }
        }
    }

    void drawCapsuleSegment(Vec3 a, Vec3 b, float rA, float rB, Color (*colFn)(float), float grow) {
        if (grow <= 0.01f) return;
        float ds = detailScale();
        int uSteps = std::max(6, static_cast<int>(24 * ds));
        int aSteps = static_cast<int>(12 * ds);
        Vec3 d = { b.x - a.x, b.y - a.y, b.z - a.z };
        float len = std::sqrt(d.x*d.x + d.y*d.y + d.z*d.z);
        if (len < 1e-4f) return;
        Vec3 dir = { d.x/len, d.y/len, d.z/len };
        Vec3 up = (std::abs(dir.y) < 0.9f) ? Vec3{0,1,0} : Vec3{1,0,0};
        Vec3 side1 = { dir.y*up.z - dir.z*up.y, dir.z*up.x - dir.x*up.z, dir.x*up.y - dir.y*up.x };
        float s1l = std::sqrt(side1.x*side1.x + side1.y*side1.y + side1.z*side1.z);
        side1 = { side1.x/s1l, side1.y/s1l, side1.z/s1l };
        Vec3 side2 = { dir.y*side1.z - dir.z*side1.y, dir.z*side1.x - dir.x*side1.z, dir.x*side1.y - dir.y*side1.x };

        for (int iu = 0; iu <= uSteps; ++iu) {
            float u = (static_cast<float>(iu) / uSteps) * grow;
            Vec3 c = { a.x + d.x*u, a.y + d.y*u, a.z + d.z*u };
            float r = lerpf(rA, rB, u);
            for (int ia = 0; ia < aSteps; ++ia) {
                float ang = (ia * 2.0f * PI) / aSteps;
                float ca = std::cos(ang), sa = std::sin(ang);
                Vec3 n = { side1.x*ca + side2.x*sa, side1.y*ca + side2.y*sa, side1.z*ca + side2.z*sa };
                Vec3 pt = { c.x + n.x*r, c.y + n.y*r, c.z + n.z*r };
                float lit = clampf(0.32f + 0.58f * (0.5f + 0.5f * (n.x*0.45f + n.y*0.35f - n.z*0.80f)), 0.0f, 1.0f);
                plotColorPoint(pt, lit, colFn(lit));
            }
        }
    }

    void drawLeafAt(Vec3 base, float angle, float length, float maxWidth,
                    float liftAngle, float droop, float localGrow, bool serrated = false) {
        if (localGrow <= 0.008f) return;
        float ds = detailScale();
        int uSteps = std::max(5, static_cast<int>(26 * ds * (0.35f + 0.65f * localGrow)));
        int vSteps = static_cast<int>(13 * ds);
        float ca = std::cos(angle), sa = std::sin(angle);
        float curLift = lerpf(liftAngle - 0.32f, liftAngle, localGrow);
        for (int iu = 0; iu <= uSteps; ++iu) {
            float u = static_cast<float>(iu) / uSteps;
            float r = u * length * localGrow * std::cos(curLift - droop * u);
            float y = base.y + u * length * localGrow * std::sin(curLift - droop * u);
            float wEnv = std::sin(std::pow(u, 0.72f) * PI) * maxWidth * localGrow;
            if (serrated) wEnv *= (1.0f + 0.08f * std::sin(u * 24.0f));
            for (int iv = -vSteps / 2; iv <= vSteps / 2; ++iv) {
                float v = static_cast<float>(iv) / (vSteps * 0.5f);
                float fold = std::abs(v) * 0.07f * std::sin(u * PI) * localGrow;
                float lw = v * wEnv;
                float vein = std::exp(-std::abs(v) * 6.0f);
                plotColorPoint({base.x + r * ca - lw * sa, y + fold, base.z + r * sa + lw * ca},
                    clampf(0.28f + 0.42f * u + 0.24f * vein, 0.1f, 0.95f),
                    sampleFoliage(clampf(0.20f + 0.50f * u + 0.22f * vein, 0.0f, 1.0f)));
            }
        }
    }

    void drawStem(float yTop, float yBot, float radius, float bendX, float grow, bool withThorns = false) {
        float g = grow * stemVis;
        if (g <= 0.005f) return;
        float ds = detailScale();
        int uSteps = std::max(4, static_cast<int>(52 * ds * g));
        int aSteps = static_cast<int>(12 * ds);
        float radScale = smoothstep(0.0f, 0.22f, g);

        for (int iu = 0; iu <= uSteps; ++iu) {
            float u = (static_cast<float>(iu) / uSteps) * g;
            Vec3 axis = evalStemAxis(yTop, yBot, bendX, u);
            float rad = radius * (0.85f + 0.35f * u) * radScale;

            for (int ia = 0; ia < aSteps; ++ia) {
                float a = (ia * 2.0f * PI) / aSteps;
                float lx = std::cos(a);
                Vec3 pt = { axis.x + rad * lx, axis.y, axis.z + rad * std::sin(a) };
                float shade = clampf(0.32f + 0.45f * (0.5f + 0.5f * lx) - 0.15f * u, 0.1f, 0.95f);
                float colT = clampf(0.18f + 0.48f * (0.5f + 0.5f * lx) - 0.14f * u, 0.0f, 1.0f);
                plotColorPoint(pt, shade, sampleFoliage(colT));
            }
            if (withThorns) {
                const float thornUs[2] = { 0.34f, 0.66f };
                const float thornAs[2] = { 0.45f, 3.55f };
                for (int ti = 0; ti < 2; ++ti) {
                    if (std::abs(u - thornUs[ti]) < (g / uSteps) * 0.6f && g > thornUs[ti] + 0.04f) {
                        float ts = smoothstep(thornUs[ti] + 0.04f, thornUs[ti] + 0.24f, g);
                        for (int k = 1; k <= 6; ++k) {
                            float f = (k / 6.0f) * ts;
                            Vec3 tp = {
                                axis.x + (rad + 0.12f * f) * std::cos(thornAs[ti]),
                                axis.y + 0.04f * f,
                                axis.z + (rad + 0.12f * f) * std::sin(thornAs[ti])
                            };
                            plotColorPoint(tp, 0.55f, sampleFoliage(0.32f), '^');
                        }
                    }
                }
            }
        }
    }

    void drawLeafOnStem(float yTop, float yBot, float bendX, float attachU,
                        float angle, float length, float maxWidth,
                        float liftAngle, float droop, float stemGrow, bool serrated = false) {
        float effectiveStem = stemGrow * stemVis;
        if (effectiveStem <= attachU + 0.01f) return;
        float localGrow = smoothstep(attachU, std::min(1.0f, attachU + 0.34f), effectiveStem);
        Vec3 base = evalStemAxis(yTop, yBot, bendX, attachU);
        drawLeafAt(base, angle, length, maxWidth, liftAngle, droop, localGrow, serrated);
    }

    void drawCalyxUnder(float yBase, int count, float len, float spread, float grow) {
        float g = smoothstep(0.08f, 0.72f, grow) * stemVis;
        if (g <= 0.005f) return;
        float ds = detailScale();
        int uSteps = std::max(4, static_cast<int>(18 * ds));
        for (int s = 0; s < count; ++s) {
            float a = (s * 2.0f * PI) / count + 0.25f;
            float ca = std::cos(a), sa = std::sin(a);
            for (int iu = 0; iu <= uSteps; ++iu) {
                float u = static_cast<float>(iu) / uSteps;
                float r = (0.04f + u * len * spread) * g;
                float y = yBase - (0.05f * u + 0.24f * u * u) * len * g;
                float wEnv = (1.0f - u * 0.85f) * 0.14f * g;
                for (int iv = -3; iv <= 3; ++iv) {
                    float v = iv / 3.0f;
                    float lw = v * wEnv;
                    Vec3 pt = { r * ca - lw * sa, y, r * sa + lw * ca };
                    plotColorPoint(pt, 0.34f + 0.36f * u, sampleFoliage(0.22f + 0.44f * u));
                }
            }
        }
    }

    // 12 Flores 3D + Modelo extra

    // 1. Lirio
    void renderLily() {
        float ds = detailScale();
        float stemGrow = smoothstep(0.02f, 0.58f, bloom);
        float b = smoothstep(0.16f, 1.0f, bloom);
        float grow = smoothstep(0.0f, 0.44f, bloom);
        float yOff = 0.52f * stemVis;
        float yBase = yOff - 0.42f;

        float sTop = yBase, sBot = yOff - 2.35f, sBend = 0.16f;
        drawCoreSeed(yBase, (1.0f - smoothstep(0.05f, 0.35f, bloom)));
        drawReceptacle(yBase, 0.14f, 0.11f, 0.065f, stemGrow);
        drawStem(sTop - 0.10f, sBot, 0.065f, sBend, stemGrow);
        drawLeafOnStem(sTop - 0.10f, sBot, sBend, 0.36f, 0.45f, 1.12f, 0.22f, 0.46f, 0.85f, stemGrow);
        drawLeafOnStem(sTop - 0.10f, sBot, sBend, 0.56f, 3.40f, 1.20f, 0.24f, 0.40f, 0.80f, stemGrow);
        drawLeafOnStem(sTop - 0.10f, sBot, sBend, 0.72f, 1.95f, 1.02f, 0.20f, 0.34f, 0.74f, stemGrow);

        if (grow <= 0.005f) return;
        int uSteps = static_cast<int>(54 * ds);
        int vSteps = static_cast<int>(24 * ds);

        for (int p = 0; p < 6; ++p) {
            float layer = (p % 2 == 0) ? 0.0f : 1.0f;
            float baseAngle = (p * 2.0f * PI) / 6.0f + 0.15f;
            float maxOpen = (layer < 0.5f) ? 1.10f : 0.78f;
            float petalLen = (layer < 0.5f) ? 1.65f : 1.52f;
            float petalWidth = (layer < 0.5f) ? 0.54f : 0.46f;
            float ca = std::cos(baseAngle), sa = std::sin(baseAngle);

            for (int iu = 0; iu <= uSteps; ++iu) {
                float u = static_cast<float>(iu) / uSteps;
                float theta = lerpf(0.06f, maxOpen, b) * std::pow(u, 0.70f);
                float recurve = b * 0.24f * u * u * u;
                float ang = theta + recurve;

                float r = u * petalLen * std::sin(ang) * grow;
                float y = yBase + u * petalLen * std::cos(ang) * grow;
                float wEnv = std::sin(std::pow(u, 0.76f) * PI) * petalWidth * (0.28f + 0.72f * b) * grow;

                for (int iv = -vSteps / 2; iv <= vSteps / 2; ++iv) {
                    float v = static_cast<float>(iv) / (vSteps * 0.5f);
                    float ruffle = 0.035f * std::sin(u * 14.0f) * v * v * b;
                    float cup = (1.0f - v * v) * 0.15f * std::sin(u * PI) * grow + ruffle;
                    float localW = v * wEnv;
                    float rr = r - cup * std::cos(ang);
                    float yy = y + cup * std::sin(ang);

                    Vec3 pt = { rr * ca - localW * sa, yy, rr * sa + localW * ca };
                    float tipGlow = std::pow(u, 1.45f);
                    float vein = std::exp(-std::abs(v) * 4.5f);
                    float colorT = clampf(0.10f + 0.42f * u + 0.46f * tipGlow * tipGlow + 0.14f * vein - 0.08f * layer, 0.0f, 1.0f);
                    float shade = clampf(0.28f + 0.46f * u + 0.26f * vein, 0.0f, 1.0f);
                    plotPoint(pt, shade, colorT);
                }
            }
        }
        float sb = smoothstep(0.24f, 1.0f, bloom);
        if (sb > 0.01f) {
            for (int iu = 0; iu <= 20; ++iu) {
                float u = iu / 20.0f;
                plotColorPoint({0.0f, yBase + u * 0.96f * sb, 0.0f}, 0.9f, sampleFoliage(0.65f + 0.35f * u), (iu >= 19) ? 'O' : '|');
            }
            for (int s = 0; s < 6; ++s) {
                float a = (s * 2.0f * PI) / 6.0f + 0.48f;
                for (int iu = 0; iu <= 20; ++iu) {
                    float u = iu / 20.0f;
                    float rr = std::sin(u * PI * 0.65f) * 0.36f * sb;
                    float yy = yBase + u * 0.90f * sb;
                    Vec3 pt = { rr * std::cos(a), yy, rr * std::sin(a) };
                    plotPoint(pt, 0.92f, 0.82f + 0.18f * u, (iu >= 18) ? '@' : '+');
                }
            }
        }
    }

    // 2. Rosa
    void renderRose() {
        float ds = detailScale();
        float stemGrow = smoothstep(0.02f, 0.58f, bloom);
        float b = smoothstep(0.14f, 1.0f, bloom);
        float grow = smoothstep(0.0f, 0.42f, bloom);
        float yOff = 0.55f * stemVis;
        float yBase = yOff - 0.42f;

        float sTop = yBase - 0.16f, sBot = yOff - 2.38f, sBend = -0.14f;
        drawCoreSeed(yBase, (1.0f - smoothstep(0.05f, 0.35f, bloom)));
        drawReceptacle(yBase, 0.18f, 0.15f, 0.068f, stemGrow);
        drawStem(sTop, sBot, 0.068f, sBend, stemGrow, true);
        drawCalyxUnder(yBase - 0.14f, 5, 0.52f, 0.92f, stemGrow);
        drawLeafOnStem(sTop, sBot, sBend, 0.38f, 0.30f, 0.92f, 0.32f, 0.30f, 0.55f, stemGrow, true);
        drawLeafOnStem(sTop, sBot, sBend, 0.64f, 3.55f, 0.96f, 0.34f, 0.26f, 0.52f, stemGrow, true);

        if (grow <= 0.005f) return;
        const int numPetals = 30;
        int uSteps = static_cast<int>(24 * ds);
        int vSteps = static_cast<int>(16 * ds);
        float goldenAngle = 2.39996323f;

        for (int p = 0; p < numPetals; ++p) {
            float frac = static_cast<float>(p) / (numPetals - 1);
            float baseAngle = p * goldenAngle;
            float openFactor = b * (0.18f + 0.88f * std::pow(frac, 0.85f));
            float baseR = (0.04f + frac * 0.16f * (0.3f + 0.7f * b)) * grow;
            float pLen = (0.64f + frac * 0.76f) * grow;
            float pWid = (0.30f + frac * 0.42f) * grow;

            for (int iu = 0; iu <= uSteps; ++iu) {
                float u = static_cast<float>(iu) / uSteps;
                float tilt = 0.14f + openFactor * 1.06f * std::pow(u, 0.82f);
                float curl = openFactor * 0.34f * u * u * u;
                float r = baseR + u * pLen * std::sin(tilt + curl);
                float y = yBase + u * pLen * std::cos(tilt) - 0.10f * frac * b * grow * u;
                float wEnv = std::sin(std::pow(u, 0.60f) * PI) * pWid;

                for (int iv = -vSteps / 2; iv <= vSteps / 2; ++iv) {
                    float v = static_cast<float>(iv) / (vSteps * 0.5f);
                    float cup = (1.0f - v * v) * 0.12f * (1.0f - 0.38f * frac) * grow;
                    float lip = std::pow(u, 3.0f) * (1.0f - v * v) * 0.08f * b * grow;
                    float ang = baseAngle + v * (wEnv / std::max(0.24f, r + 0.30f));
                    float rr = r + cup + lip;
                    Vec3 pt = { rr * std::cos(ang), y, rr * std::sin(ang) };
                    float colorT = clampf(0.08f + 0.36f * u + 0.38f * (1.0f - frac) * u + 0.24f * std::pow(u, 2.4f), 0.0f, 1.0f);
                    float shade = clampf(0.25f + 0.52f * u + 0.23f * (1.0f - std::abs(v)), 0.0f, 1.0f);
                    plotPoint(pt, shade, colorT);
                }
            }
        }
    }

    // 3. Lotus
    void renderLotus() {
        float ds = detailScale();
        float stemGrow = smoothstep(0.02f, 0.54f, bloom);
        float b = smoothstep(0.14f, 1.0f, bloom);
        float grow = smoothstep(0.0f, 0.42f, bloom);
        float yOff = 0.36f * stemVis;
        float yBase = yOff - 0.38f;

        drawCoreSeed(yBase, (1.0f - smoothstep(0.05f, 0.35f, bloom)));
        drawReceptacle(yBase, 0.12f, 0.16f, 0.075f, stemGrow);

        float sTop = yBase - 0.08f, sBot = yOff - 1.65f;
        drawStem(sTop, sBot, 0.075f, 0.06f, stemGrow);

        float padGrow = smoothstep(0.18f, 0.85f, stemGrow) * stemVis;
        if (padGrow > 0.005f) {
            Vec3 padCenter = evalStemAxis(sTop, sBot, 0.06f, 0.18f);
            int rSteps = std::max(4, static_cast<int>(34 * ds * (0.3f + 0.7f * padGrow)));
            int aSteps = static_cast<int>(96 * ds);
            float padR = 1.65f * padGrow;
            for (int ir = 1; ir <= rSteps; ++ir) {
                float fr = static_cast<float>(ir) / rSteps;
                float r = fr * padR;
                for (int ia = 0; ia < aSteps; ++ia) {
                    float a = (ia * 2.0f * PI) / aSteps;
                    if (a > 0.22f && a < 0.62f) continue;
                    float wave = 0.05f * std::sin(a * 8.0f) * fr * fr;
                    Vec3 pt = { padCenter.x + r * std::cos(a), padCenter.y + wave, padCenter.z + r * std::sin(a) };
                    float vein = 0.5f + 0.5f * std::cos(a * 12.0f);
                    float colT = clampf(0.15f + 0.45f * fr + 0.16f * vein * (1.0f - fr), 0.0f, 1.0f);
                    plotColorPoint(pt, 0.30f + 0.38f * fr + 0.12f * vein, sampleFoliage(colT));
                }
            }
        }

        if (grow <= 0.005f) return;
        const int counts[3] = { 6, 8, 10 };
        const float lens[3] = { 1.05f, 1.35f, 1.56f };
        const float opens[3] = { 0.48f, 0.85f, 1.18f };
        const float wids[3] = { 0.36f, 0.44f, 0.48f };
        int uSteps = static_cast<int>(36 * ds);
        int vSteps = static_cast<int>(18 * ds);

        for (int ring = 0; ring < 3; ++ring) {
            for (int p = 0; p < counts[ring]; ++p) {
                float baseAngle = (p * 2.0f * PI) / counts[ring] + ring * 0.38f;
                float ca = std::cos(baseAngle), sa = std::sin(baseAngle);
                for (int iu = 0; iu <= uSteps; ++iu) {
                    float u = static_cast<float>(iu) / uSteps;
                    float ang = lerpf(0.08f, opens[ring], b) * std::pow(u, 0.78f);
                    float r = (0.06f * ring + u * lens[ring] * std::sin(ang)) * grow;
                    float y = yBase + u * lens[ring] * std::cos(ang) * grow - ring * 0.04f * b * grow * u;
                    float wEnv = std::sin(u * PI) * (1.0f - 0.25f * u) * wids[ring] * (0.4f + 0.6f * b) * grow;
                    for (int iv = -vSteps / 2; iv <= vSteps / 2; ++iv) {
                        float v = static_cast<float>(iv) / (vSteps * 0.5f);
                        float cup = (1.0f - v * v) * 0.14f * std::sin(u * PI) * grow;
                        float localW = v * wEnv;
                        float rr = r - cup * std::cos(ang);
                        float yy = y + cup * std::sin(ang);
                        Vec3 pt = { rr * ca - localW * sa, yy, rr * sa + localW * ca };
                        float vein = std::exp(-std::abs(v) * 5.0f);
                        float colorT = clampf(0.14f + 0.62f * u + (2 - ring) * 0.12f + 0.10f * vein, 0.0f, 1.0f);
                        float shade = clampf(0.30f + 0.50f * u + 0.20f * vein, 0.0f, 1.0f);
                        plotPoint(pt, shade, colorT);
                    }
                }
            }
        }
        int seedN = static_cast<int>(90 * ds);
        for (int i = 0; i < seedN; ++i) {
            float rad = std::sqrt(static_cast<float>(i) / seedN) * 0.34f * (0.4f + 0.6f * b) * grow;
            float ang = i * 2.39996323f;
            Vec3 pt = { rad * std::cos(ang), yBase + 0.22f * grow + 0.14f * (1.0f - rad) * grow, rad * std::sin(ang) };
            plotPoint(pt, 0.95f, 0.95f, (i % 3 == 0) ? '@' : '*');
        }
    }

    // 4. Girassol
    void renderSunflower() {
        float ds = detailScale();
        float stemGrow = smoothstep(0.02f, 0.58f, bloom);
        float b = smoothstep(0.14f, 1.0f, bloom);
        float grow = smoothstep(0.0f, 0.40f, bloom);
        float yOff = 0.55f * stemVis;
        float yBase = yOff - 0.06f;

        float sTop = yBase - 0.14f, sBot = yOff - 2.40f, sBend = 0.12f;
        drawCoreSeed(yBase, (1.0f - smoothstep(0.05f, 0.35f, bloom)));
        drawReceptacle(yBase, 0.18f, 0.58f * (0.35f + 0.65f * b), 0.095f, stemGrow);
        drawStem(sTop, sBot, 0.095f, sBend, stemGrow);
        drawCalyxUnder(yBase - 0.12f, 10, 0.66f, 1.02f, stemGrow);
        drawLeafOnStem(sTop, sBot, sBend, 0.42f, 0.25f, 1.12f, 0.54f, 0.24f, 0.58f, stemGrow, true);
        drawLeafOnStem(sTop, sBot, sBend, 0.68f, 3.45f, 1.15f, 0.56f, 0.20f, 0.54f, stemGrow, true);

        if (grow <= 0.005f) return;
        float diskR = 0.64f * (0.35f + 0.65f * b) * grow;
        int seedN = static_cast<int>(300 * ds);
        for (int i = 0; i < seedN; ++i) {
            float frac = static_cast<float>(i) / seedN;
            float r = std::sqrt(frac) * diskR;
            float ang = i * 2.39996323f;
            float dome = std::cos(frac * PI * 0.5f) * 0.20f * grow;
            Vec3 pt = { r * std::cos(ang), yBase + dome, r * std::sin(ang) };
            plotPoint(pt, 0.24f + 0.36f * (1.0f - frac), 0.05f + 0.22f * frac, (i % 4 == 0) ? 'o' : ':');
        }
        int uSteps = static_cast<int>(28 * ds);
        int vSteps = static_cast<int>(12 * ds);
        for (int layer = 0; layer < 2; ++layer) {
            int count = 20;
            for (int p = 0; p < count; ++p) {
                float baseAngle = (p * 2.0f * PI) / count + layer * (PI / count);
                float ca = std::cos(baseAngle), sa = std::sin(baseAngle);
                for (int iu = 0; iu <= uSteps; ++iu) {
                    float u = static_cast<float>(iu) / uSteps;
                    float tilt = lerpf(0.18f, 1.44f + layer * 0.10f, b);
                    float r = diskR * 0.82f + u * 1.12f * std::sin(tilt) * grow;
                    float y = yBase + u * 1.12f * std::cos(tilt) * grow - 0.10f * u * u * b * grow - layer * 0.04f * grow;
                    float wEnv = std::sin(u * PI) * 0.17f * (0.4f + 0.6f * b) * grow;
                    for (int iv = -vSteps / 2; iv <= vSteps / 2; ++iv) {
                        float v = static_cast<float>(iv) / (vSteps * 0.5f);
                        float localW = v * wEnv;
                        Vec3 pt = { r * ca - localW * sa, y, r * sa + localW * ca };
                        float colorT = clampf(0.45f + 0.55f * u - layer * 0.12f, 0.0f, 1.0f);
                        float shade = clampf(0.46f + 0.42f * u + 0.12f * (1.0f - std::abs(v)), 0.0f, 1.0f);
                        plotPoint(pt, shade, colorT);
                    }
                }
            }
        }
    }

    // 5. Tulipa
    void renderTulip() {
        float ds = detailScale();
        float stemGrow = smoothstep(0.02f, 0.58f, bloom);
        float b = smoothstep(0.14f, 1.0f, bloom);
        float grow = smoothstep(0.0f, 0.42f, bloom);
        float yOff = 0.52f * stemVis;
        float yBase = yOff - 0.62f;

        float sTop = yBase, sBot = yOff - 2.35f, sBend = 0.06f;
        drawCoreSeed(yBase + 0.15f, (1.0f - smoothstep(0.05f, 0.35f, bloom)));
        drawReceptacle(yBase, 0.12f, 0.11f, 0.072f, stemGrow);
        drawStem(sTop - 0.08f, sBot, 0.072f, sBend, stemGrow);
        drawLeafOnStem(sTop - 0.08f, sBot, sBend, 0.72f, 0.20f, 1.72f, 0.32f, 1.12f, 0.52f, stemGrow);
        drawLeafOnStem(sTop - 0.08f, sBot, sBend, 0.78f, 3.35f, 1.62f, 0.30f, 1.08f, 0.48f, stemGrow);

        if (grow <= 0.005f) return;
        int uSteps = static_cast<int>(44 * ds);
        int vSteps = static_cast<int>(22 * ds);
        for (int p = 0; p < 6; ++p) {
            float layer = (p % 2 == 0) ? 0.0f : 1.0f;
            float baseAngle = (p * 2.0f * PI) / 6.0f;
            for (int iu = 0; iu <= uSteps; ++iu) {
                float u = static_cast<float>(iu) / uSteps;
                float belly = (std::sin(u * PI * 0.85f) * (0.54f + 0.36f * b) + layer * 0.06f) * grow;
                float flare = b * 0.22f * u * u * grow;
                float r = 0.05f * grow + belly + flare;
                float y = yBase + u * 1.55f * grow;
                float wEnv = std::sin(std::pow(u, 0.72f) * PI) * 0.62f * grow;
                for (int iv = -vSteps / 2; iv <= vSteps / 2; ++iv) {
                    float v = static_cast<float>(iv) / (vSteps * 0.5f);
                    float ang = baseAngle + v * (wEnv / std::max(0.35f, r + 0.2f));
                    Vec3 pt = { r * std::cos(ang), y, r * std::sin(ang) };
                    float vein = std::exp(-std::abs(v) * 4.0f);
                    float colorT = clampf(0.10f + 0.78f * std::pow(u, 1.15f) + 0.08f * (1.0f - layer) + 0.06f * vein, 0.0f, 1.0f);
                    float shade = clampf(0.28f + 0.50f * u + 0.22f * vein, 0.0f, 1.0f);
                    plotPoint(pt, shade, colorT);
                }
            }
        }
        float sb = smoothstep(0.35f, 1.0f, bloom);
        if (sb > 0.01f) {
            for (int s = 0; s < 6; ++s) {
                float a = (s * 2.0f * PI) / 6.0f;
                for (int iu = 0; iu <= 12; ++iu) {
                    float u = iu / 12.0f;
                    float rr = u * 0.14f * sb;
                    Vec3 pt = { rr * std::cos(a), yBase + 0.12f * sb + u * 0.72f * sb, rr * std::sin(a) };
                    plotPoint(pt, 0.90f, 0.90f, (iu >= 11) ? '@' : '|');
                }
            }
        }
    }

    // 6. Orquidea
    void renderOrchid() {
        float ds = detailScale();
        float stemGrow = smoothstep(0.02f, 0.58f, bloom);
        float b = smoothstep(0.14f, 1.0f, bloom);
        float grow = smoothstep(0.0f, 0.42f, bloom);
        float yOff = 0.50f * stemVis;
        float yBase = yOff;

        float sTop = yBase, sBot = yOff - 2.35f, sBend = 0.22f;
        drawCoreSeed(yBase, (1.0f - smoothstep(0.05f, 0.35f, bloom)));
        drawReceptacle(yBase, 0.14f, 0.10f, 0.055f, stemGrow);
        drawStem(sTop - 0.08f, sBot, 0.055f, sBend, stemGrow);
        drawLeafOnStem(sTop - 0.08f, sBot, sBend, 0.72f, 0.25f, 1.25f, 0.44f, 0.35f, 0.78f, stemGrow);
        drawLeafOnStem(sTop - 0.08f, sBot, sBend, 0.78f, 3.35f, 1.20f, 0.42f, 0.32f, 0.75f, stemGrow);

        if (grow <= 0.005f) return;
        int uSteps = static_cast<int>(40 * ds);
        int vSteps = static_cast<int>(22 * ds);
        auto drawOrchidPetal = [&](float angXY, float len, float wid, float zSweep, float zCurl, float colBias) {
            float ca = std::cos(angXY), sa = std::sin(angXY);
            for (int iu = 0; iu <= uSteps; ++iu) {
                float u = static_cast<float>(iu) / uSteps;
                float r = u * len * (0.28f + 0.72f * b) * grow;
                float wEnv = std::sin(std::pow(u, 0.65f) * PI) * wid * (0.30f + 0.70f * b) * grow;
                for (int iv = -vSteps / 2; iv <= vSteps / 2; ++iv) {
                    float v = static_cast<float>(iv) / (vSteps * 0.5f);
                    float lw = v * wEnv;
                    float px = r * ca - lw * sa;
                    float py = yBase + r * sa + lw * ca;
                    float pz = (zSweep * u + (1.0f - b) * 0.52f * u + zCurl * u * u * b
                               - 0.08f * (1.0f - v * v) * std::sin(u * PI)) * grow;
                    float vein = std::exp(-std::abs(v) * 4.5f);
                    float colorT = clampf(colBias + 0.52f * u + 0.16f * vein, 0.0f, 1.0f);
                    float shade = clampf(0.32f + 0.48f * u + 0.20f * vein, 0.0f, 1.0f);
                    plotPoint({px, py, pz}, shade, colorT);
                }
            }
        };
        drawOrchidPetal(PI * 0.5f, 1.38f, 0.44f, -0.14f, -0.22f, 0.24f);
        drawOrchidPetal(-PI * 0.26f, 1.28f, 0.38f, -0.16f, -0.20f, 0.20f);
        drawOrchidPetal(-PI * 0.74f, 1.28f, 0.38f, -0.16f, -0.20f, 0.20f);
        drawOrchidPetal(0.14f, 1.52f, 0.74f, 0.04f, -0.14f, 0.34f);
        drawOrchidPetal(PI - 0.14f, 1.52f, 0.74f, 0.04f, -0.14f, 0.34f);
        drawOrchidPetal(-PI * 0.5f, 0.78f, 0.42f, 0.22f, 0.28f, 0.06f);
        for (int iz = 0; iz <= 8; ++iz) {
            float fz = iz / 8.0f;
            float rad = (1.0f - 0.4f * fz) * 0.12f * grow;
            for (int ia = 0; ia < 10; ++ia) {
                float a = (ia * 2.0f * PI) / 10.0f;
                plotPoint({rad * std::cos(a), yBase + rad * std::sin(a), fz * 0.22f * grow},
                          0.92f, 0.88f + 0.12f * fz, (iz >= 7) ? '@' : '#');
            }
        }
    }

    // 7. Sakura
    void renderSakura() {
        float ds = detailScale();
        float stemGrow = smoothstep(0.02f, 0.58f, bloom);
        float b = smoothstep(0.14f, 1.0f, bloom);
        float grow = smoothstep(0.0f, 0.42f, bloom);
        float yOff = 0.52f * stemVis;
        float yBase = yOff - 0.26f;

        float sTop = yBase - 0.10f, sBot = yOff - 2.30f, sBend = -0.18f;
        drawCoreSeed(yBase, (1.0f - smoothstep(0.05f, 0.35f, bloom)));
        drawReceptacle(yBase, 0.12f, 0.13f, 0.058f, stemGrow);
        drawStem(sTop, sBot, 0.058f, sBend, stemGrow);
        drawCalyxUnder(yBase - 0.08f, 5, 0.44f, 0.88f, stemGrow);
        drawLeafOnStem(sTop, sBot, sBend, 0.42f, 0.38f, 1.05f, 0.34f, 0.34f, 0.58f, stemGrow, true);
        drawLeafOnStem(sTop, sBot, sBend, 0.68f, 3.50f, 0.98f, 0.32f, 0.28f, 0.54f, stemGrow, true);

        if (grow <= 0.005f) return;
        int uSteps = static_cast<int>(44 * ds);
        int vSteps = static_cast<int>(24 * ds);
        for (int p = 0; p < 5; ++p) {
            float baseAngle = (p * 2.0f * PI) / 5.0f + 0.18f;
            float ca = std::cos(baseAngle), sa = std::sin(baseAngle);
            for (int iu = 0; iu <= uSteps; ++iu) {
                float u = static_cast<float>(iu) / uSteps;
                float ang = lerpf(0.10f, 1.24f, b) * std::pow(u, 0.72f);
                float wEnv = std::sin(std::pow(u, 0.62f) * PI) * 0.68f * (0.30f + 0.70f * b) * grow;
                for (int iv = -vSteps / 2; iv <= vSteps / 2; ++iv) {
                    float v = static_cast<float>(iv) / (vSteps * 0.5f);
                    float notch = 0.20f * std::exp(-std::abs(v) * 6.5f) * smoothstep(0.65f, 1.0f, u);
                    float uEff = std::max(0.0f, u - notch);
                    float r = uEff * 1.56f * std::sin(ang) * grow;
                    float y = yBase + uEff * 1.56f * std::cos(ang) * grow;
                    float cup = (1.0f - v * v) * 0.12f * std::sin(u * PI) * grow;
                    float lw = v * wEnv;
                    Vec3 pt = { (r - cup * std::cos(ang)) * ca - lw * sa, y + cup * std::sin(ang), (r - cup * std::cos(ang)) * sa + lw * ca };
                    float colorT = clampf(0.18f + 0.72f * u + 0.10f * (1.0f - std::abs(v)), 0.0f, 1.0f);
                    float shade = clampf(0.32f + 0.52f * u + 0.16f * (1.0f - std::abs(v)), 0.0f, 1.0f);
                    plotPoint(pt, shade, colorT);
                }
            }
        }
        float sb = smoothstep(0.24f, 1.0f, bloom);
        if (sb > 0.01f) {
            for (int s = 0; s < 14; ++s) {
                float a = (s * 2.0f * PI) / 14.0f;
                for (int iu = 0; iu <= 14; ++iu) {
                    float u = iu / 14.0f;
                    float rr = u * 0.42f * sb;
                    float yy = yBase + std::sin(u * PI * 0.65f) * 0.46f * sb;
                    plotPoint({rr * std::cos(a), yy, rr * std::sin(a)}, 0.88f, 0.85f + 0.15f * u, (iu >= 13) ? '@' : '|');
                }
            }
        }
    }

    // 8. Margarida
    void renderDaisy() {
        float ds = detailScale();
        float stemGrow = smoothstep(0.02f, 0.58f, bloom);
        float b = smoothstep(0.14f, 1.0f, bloom);
        float grow = smoothstep(0.0f, 0.40f, bloom);
        float yOff = 0.54f * stemVis;
        float yBase = yOff - 0.06f;

        float sTop = yBase - 0.14f, sBot = yOff - 2.38f, sBend = 0.10f;
        drawCoreSeed(yBase, (1.0f - smoothstep(0.05f, 0.35f, bloom)));
        drawReceptacle(yBase, 0.16f, 0.42f * (0.35f + 0.65f * b), 0.062f, stemGrow);
        drawStem(sTop, sBot, 0.062f, sBend, stemGrow);
        drawCalyxUnder(yBase - 0.10f, 8, 0.48f, 0.95f, stemGrow);
        drawLeafOnStem(sTop, sBot, sBend, 0.44f, 0.40f, 1.02f, 0.24f, 0.36f, 0.72f, stemGrow, true);
        drawLeafOnStem(sTop, sBot, sBend, 0.70f, 3.55f, 1.06f, 0.26f, 0.30f, 0.68f, stemGrow, true);

        if (grow <= 0.005f) return;
        float diskR = 0.46f * (0.35f + 0.65f * b) * grow;
        int seedN = static_cast<int>(180 * ds);
        for (int i = 0; i < seedN; ++i) {
            float frac = static_cast<float>(i) / seedN;
            float r = std::sqrt(frac) * diskR;
            float a = i * 2.39996323f;
            float dome = std::cos(frac * PI * 0.5f) * 0.24f * grow;
            plotPoint({r * std::cos(a), yBase + dome, r * std::sin(a)}, 0.45f + 0.45f * (1.0f - frac), 0.12f + 0.28f * (1.0f - frac), (i % 3 == 0) ? '@' : 'o');
        }
        int uSteps = static_cast<int>(30 * ds);
        int vSteps = static_cast<int>(10 * ds);
        for (int layer = 0; layer < 2; ++layer) {
            int count = 14;
            for (int p = 0; p < count; ++p) {
                float baseAngle = (p * 2.0f * PI) / count + layer * (PI / count);
                float ca = std::cos(baseAngle), sa = std::sin(baseAngle);
                for (int iu = 0; iu <= uSteps; ++iu) {
                    float u = static_cast<float>(iu) / uSteps;
                    float tilt = lerpf(0.16f, 1.48f + layer * 0.08f, b);
                    float r = diskR * 0.80f + u * 1.26f * std::sin(tilt) * grow;
                    float y = yBase + u * 1.26f * std::cos(tilt) * grow - 0.12f * u * u * b * grow - layer * 0.04f * grow;
                    float wEnv = std::sin(std::pow(u, 0.68f) * PI) * 0.16f * (0.4f + 0.6f * b) * grow;
                    for (int iv = -vSteps / 2; iv <= vSteps / 2; ++iv) {
                        float v = static_cast<float>(iv) / (vSteps * 0.5f);
                        float lw = v * wEnv;
                        plotPoint({r * ca - lw * sa, y, r * sa + lw * ca},
                            clampf(0.42f + 0.46f * u + 0.12f * (1.0f - std::abs(v)), 0.0f, 1.0f),
                            clampf(0.58f + 0.42f * u - layer * 0.08f, 0.0f, 1.0f));
                    }
                }
            }
        }
    }

    // 9. Dalia
    void renderDahlia() {
        float ds = detailScale();
        float stemGrow = smoothstep(0.02f, 0.58f, bloom);
        float b = smoothstep(0.12f, 1.0f, bloom);
        float grow = smoothstep(0.0f, 0.42f, bloom);
        float yOff = 0.56f * stemVis;
        float yBase = yOff - 0.34f;

        float sTop = yBase - 0.18f, sBot = yOff - 2.38f, sBend = -0.10f;
        drawCoreSeed(yBase + 0.10f, (1.0f - smoothstep(0.05f, 0.35f, bloom)));
        drawReceptacle(yBase, 0.22f, 0.30f * (0.35f + 0.65f * b), 0.078f, stemGrow);
        drawStem(sTop, sBot, 0.078f, sBend, stemGrow);
        drawCalyxUnder(yBase - 0.16f, 7, 0.54f, 0.94f, stemGrow);
        drawLeafOnStem(sTop, sBot, sBend, 0.42f, 0.35f, 1.08f, 0.38f, 0.28f, 0.56f, stemGrow, true);
        drawLeafOnStem(sTop, sBot, sBend, 0.68f, 3.50f, 1.05f, 0.36f, 0.24f, 0.52f, stemGrow, true);

        if (grow <= 0.005f) return;
        const int numPetals = 54;
        int uSteps = static_cast<int>(18 * ds);
        int vSteps = static_cast<int>(10 * ds);
        float goldenAngle = 2.39996323f;

        for (int p = 0; p < numPetals; ++p) {
            float frac = static_cast<float>(p) / (numPetals - 1);
            float baseAngle = p * goldenAngle;
            float ca = std::cos(baseAngle), sa = std::sin(baseAngle);
            float openTilt = lerpf(0.14f, 0.24f + 1.32f * std::pow(frac, 0.80f), b);
            float pLen = (0.44f + 0.82f * frac) * grow;
            float pWid = (0.14f + 0.16f * frac) * grow;
            float baseR = (0.02f + 0.26f * frac) * (0.35f + 0.65f * b) * grow;
            float baseY = yBase + (0.24f * (1.0f - frac)) * grow;

            for (int iu = 0; iu <= uSteps; ++iu) {
                float u = static_cast<float>(iu) / uSteps;
                float r = baseR + u * pLen * std::sin(openTilt);
                float y = baseY + u * pLen * std::cos(openTilt) - 0.10f * u * u * frac * b * grow;
                float wEnv = std::sin(std::pow(u, 0.72f) * PI) * pWid;
                for (int iv = -vSteps / 2; iv <= vSteps / 2; ++iv) {
                    float v = static_cast<float>(iv) / (vSteps * 0.5f);
                    float cup = (1.0f - v * v) * 0.09f * std::sin(u * PI) * grow;
                    float lw = v * wEnv;
                    Vec3 pt = { (r + cup) * ca - lw * sa, y, (r + cup) * sa + lw * ca };
                    float colorT = clampf(0.08f + 0.58f * u + 0.34f * (1.0f - frac), 0.0f, 1.0f);
                    float shade = clampf(0.26f + 0.54f * u + 0.20f * (1.0f - std::abs(v)), 0.0f, 1.0f);
                    plotPoint(pt, shade, colorT);
                }
            }
        }
    }

    // 10. Pequeno Arranjo de Maria-sem-vergonha
    void renderImpatiens() {
        float ds = detailScale();
        float branchGrow = smoothstep(0.02f, 0.55f, bloom);
        float yBaseRoot = -1.35f * stemVis - 0.20f;
        Vec3 root = { 0.0f, yBaseRoot, 0.0f };

        drawCoreSeed(lerpf(0.0f, yBaseRoot + 0.60f, stemVis), (1.0f - smoothstep(0.05f, 0.35f, bloom)));

        struct SubFlower {
            Vec3 ctrl, tip;
            float tiltX, tiltZ, scale, delay, leafAng;
        };
        const SubFlower subs[5] = {
            { { 0.02f, yBaseRoot + 0.85f,  0.02f}, { 0.00f,  0.72f,  0.00f},  0.05f,  0.00f, 1.00f, 0.00f, 0.40f },
            { {-0.55f, yBaseRoot + 0.70f,  0.30f}, {-0.92f,  0.22f,  0.48f},  0.32f,  0.42f, 0.88f, 0.06f, 2.35f },
            { { 0.58f, yBaseRoot + 0.68f,  0.28f}, { 0.95f,  0.26f,  0.42f},  0.30f, -0.44f, 0.90f, 0.10f, 0.75f },
            { {-0.48f, yBaseRoot + 0.72f, -0.45f}, {-0.76f,  0.34f, -0.78f}, -0.34f,  0.36f, 0.84f, 0.14f, 3.85f },
            { { 0.46f, yBaseRoot + 0.74f, -0.42f}, { 0.74f,  0.30f, -0.74f}, -0.32f, -0.36f, 0.86f, 0.18f, 5.40f }
        };

        if (stemVis > 0.01f) {
            drawBranchTube({0.0f, yBaseRoot - 0.45f, 0.0f}, {0.0f, yBaseRoot - 0.22f, 0.0f}, root, 0.085f, 0.072f, branchGrow);
        }

        int uSteps = static_cast<int>(24 * ds);
        int vSteps = static_cast<int>(14 * ds);

        for (int s = 0; s < 5; ++s) {
            const auto& sf = subs[s];
            Vec3 tipPos = { sf.tip.x, lerpf(sf.tip.y - 0.35f, sf.tip.y, stemVis), sf.tip.z };
            Vec3 ctrlPos = { sf.ctrl.x, lerpf(tipPos.y - 0.28f, sf.ctrl.y, stemVis), sf.ctrl.z };

            if (stemVis > 0.01f) {
                drawBranchTube(root, ctrlPos, tipPos, 0.052f, 0.036f, branchGrow);
                const float lUs[2] = { 0.44f, 0.70f };
                for (int li = 0; li < 2; ++li) {
                    if (branchGrow > lUs[li] + 0.02f) {
                        float lg = smoothstep(lUs[li], std::min(1.0f, lUs[li] + 0.30f), branchGrow) * stemVis;
                        Vec3 lBase = evalBranch(root, ctrlPos, tipPos, lUs[li]);
                        drawLeafAt(lBase, sf.leafAng + li * 2.4f, 0.62f, 0.24f, 0.32f, 0.55f, lg, true);
                    }
                }
            }

            float fb = smoothstep(0.22f + sf.delay, 1.0f, bloom);
            float fg = smoothstep(0.14f + sf.delay * 0.7f, 0.55f + sf.delay * 0.6f, bloom);
            if (fg <= 0.01f) continue;

            Vec3 fCenter = (stemVis > 0.05f) ? evalBranch(root, ctrlPos, tipPos, clampf(branchGrow, 0.0f, 1.0f)) : tipPos;

            if (stemVis > 0.01f) {
                for (int ia = 0; ia < 10; ++ia) {
                    float a = (ia * 2.0f * PI) / 10.0f;
                    plotColorPoint({fCenter.x + 0.06f * fg * std::cos(a), fCenter.y - 0.04f * fg, fCenter.z + 0.06f * fg * std::sin(a)},
                                   0.45f, sampleFoliage(0.35f));
                }
            }

            float cxT = std::cos(sf.tiltX), sxT = std::sin(sf.tiltX);
            float czT = std::cos(sf.tiltZ), szT = std::sin(sf.tiltZ);

            for (int p = 0; p < 5; ++p) {
                float baseAng = (p * 2.0f * PI) / 5.0f + s * 0.45f;
                float ca = std::cos(baseAng), sa = std::sin(baseAng);
                for (int iu = 0; iu <= uSteps; ++iu) {
                    float u = static_cast<float>(iu) / uSteps;
                    float ang = lerpf(0.18f, 1.46f, fb) * std::pow(u, 0.65f);
                    float wEnv = std::sin(std::pow(u, 0.58f) * PI) * 0.36f * sf.scale * (0.35f + 0.65f * fb) * fg;
                    for (int iv = -vSteps / 2; iv <= vSteps / 2; ++iv) {
                        float v = static_cast<float>(iv) / (vSteps * 0.5f);
                        float notch = 0.14f * std::exp(-std::abs(v) * 6.0f) * smoothstep(0.68f, 1.0f, u);
                        float uEff = std::max(0.0f, u - notch);
                        float r = uEff * 0.68f * sf.scale * std::sin(ang) * fg;
                        float ly = uEff * 0.68f * sf.scale * std::cos(ang) * fg;
                        float lw = v * wEnv;
                        float lx = r * ca - lw * sa;
                        float lz = r * sa + lw * ca;
                        float rx = lx * czT - ly * szT;
                        float ry1 = lx * szT + ly * czT;
                        float ry = ry1 * cxT - lz * sxT;
                        float rz = ry1 * sxT + lz * cxT;

                        Vec3 pt = { fCenter.x + rx, fCenter.y + ry, fCenter.z + rz };
                        float eye = 1.0f - smoothstep(0.0f, 0.25f, u);
                        float colorT = clampf(0.16f + 0.62f * u + 0.22f * eye, 0.0f, 1.0f);
                        float shade = clampf(0.34f + 0.48f * u + 0.18f * (1.0f - std::abs(v)), 0.0f, 1.0f);
                        plotPoint(pt, shade, colorT);
                    }
                }
            }
            plotPoint({fCenter.x, fCenter.y + 0.05f * fg, fCenter.z}, 0.98f, 0.98f, '@');
        }
    }

    // 11. Lavanda
    void renderLavender() {
        float ds = detailScale();
        float branchGrow = smoothstep(0.02f, 0.55f, bloom);
        float yShift = lerpf(-0.55f, 0.0f, stemVis);
        float yRoot = -1.65f + yShift;
        Vec3 root = { 0.0f, yRoot, 0.0f };

        drawCoreSeed(lerpf(0.0f, yRoot + 0.70f, stemVis), (1.0f - smoothstep(0.05f, 0.35f, bloom)));

        struct Stalk { Vec3 ctrl, tip; float delay; };
        const Stalk stalks[3] = {
            { { 0.02f, yRoot + 1.10f,  0.00f}, { 0.00f,  1.15f + yShift,  0.00f}, 0.00f },
            { {-0.38f, yRoot + 1.00f,  0.22f}, {-0.62f,  0.86f + yShift,  0.34f}, 0.08f },
            { { 0.40f, yRoot + 0.98f, -0.20f}, { 0.64f,  0.90f + yShift, -0.30f}, 0.14f }
        };

        for (int s = 0; s < 3; ++s) {
            const auto& st = stalks[s];
            if (stemVis > 0.01f) {
                drawBranchTube(root, st.ctrl, st.tip, 0.044f, 0.026f, branchGrow);
                if (branchGrow > 0.28f) {
                    float lg = smoothstep(0.28f, 0.62f, branchGrow) * stemVis;
                    drawLeafAt(evalBranch(root, st.ctrl, st.tip, 0.25f), s * 2.1f + 0.3f, 0.88f, 0.11f, 0.95f, 0.45f, lg, false);
                    drawLeafAt(evalBranch(root, st.ctrl, st.tip, 0.38f), s * 2.1f + 3.4f, 0.78f, 0.10f, 0.88f, 0.42f, lg, false);
                }
            }

            float fb = smoothstep(0.20f + st.delay, 1.0f, bloom);
            if (fb <= 0.01f) continue;

            int coreSteps = static_cast<int>(26 * ds);
            float uMax = (stemVis > 0.05f) ? std::min(0.99f, branchGrow) : lerpf(0.50f, 0.99f, fb);
            if (uMax > 0.50f) {
                for (int ic = 0; ic <= coreSteps; ++ic) {
                    float uAx = lerpf(0.50f, uMax, static_cast<float>(ic) / coreSteps);
                    Vec3 ax = evalBranch(root, st.ctrl, st.tip, uAx);
                    Color coreCol = lerpColor(sampleBlendedPalette(0.22f), sampleFoliage(0.32f), stemVis);
                    for (int ia = 0; ia < 6; ++ia) {
                        float a = (ia * 2.0f * PI) / 6.0f;
                        plotColorPoint({ax.x + 0.045f * std::cos(a), ax.y, ax.z + 0.045f * std::sin(a)}, 0.45f, coreCol);
                    }
                }
            }

            const int whorls = 13;
            for (int w = 0; w < whorls; ++w) {
                float wf = static_cast<float>(w) / (whorls - 1);
                float uAxis = lerpf(0.50f, 0.99f, wf);
                if (stemVis > 0.05f && branchGrow < uAxis) continue;
                float wg = smoothstep(wf * 0.50f, std::min(1.0f, wf * 0.50f + 0.35f), fb);
                if (wg <= 0.01f) continue;
                Vec3 center = evalBranch(root, st.ctrl, st.tip, uAxis);
                const int buds = 7;
                float ringRad = lerpf(0.24f, 0.10f, wf) * wg;
                for (int k = 0; k < buds; ++k) {
                    float a = (k * 2.0f * PI) / buds + w * 0.55f;
                    float ca = std::cos(a), sa = std::sin(a);
                    for (int ir = 0; ir <= 7; ++ir) {
                        float fr = ir / 7.0f;
                        float r = fr * ringRad;
                        float yB = center.y + fr * 0.14f * wg;
                        plotPoint({center.x + r * ca, yB, center.z + r * sa},
                                  0.34f + 0.56f * fr,
                                  clampf(0.18f + 0.48f * wf + 0.32f * fr, 0.0f, 1.0f));
                    }
                }
            }
        }
    }

    // 12. Hibisco Tropical
    void renderHibiscus() {
        float ds = detailScale();
        float stemGrow = smoothstep(0.02f, 0.58f, bloom);
        float b = smoothstep(0.14f, 1.0f, bloom);
        float grow = smoothstep(0.0f, 0.42f, bloom);
        float yOff = 0.52f * stemVis;
        float yBase = yOff - 0.34f;

        Vec3 top = { 0.0f, yBase - 0.10f, 0.0f };
        Vec3 ctrl = { -0.06f, yOff - 1.35f, 0.05f };
        Vec3 root = { 0.08f, yOff - 2.35f, 0.04f };

        drawCoreSeed(yBase, (1.0f - smoothstep(0.05f, 0.35f, bloom)));
        drawReceptacle(yBase, 0.14f, 0.14f, 0.072f, stemGrow);
        drawCalyxUnder(yBase - 0.10f, 5, 0.48f, 0.90f, stemGrow);

        if (stemVis > 0.01f) {
            drawBranchTube(top, ctrl, root, 0.072f, 0.082f, stemGrow);
            if (stemGrow > 0.42f) {
                float lg = smoothstep(0.42f, 0.76f, stemGrow) * stemVis;
                drawLeafAt(evalBranch(top, ctrl, root, 0.42f), 0.35f, 1.15f, 0.48f, 0.28f, 0.55f, lg, true);
            }
            if (stemGrow > 0.66f) {
                float lg = smoothstep(0.66f, 0.96f, stemGrow) * stemVis;
                drawLeafAt(evalBranch(top, ctrl, root, 0.66f), 3.45f, 1.12f, 0.46f, 0.24f, 0.52f, lg, true);
            }
        }

        if (grow <= 0.005f) return;
        int uSteps = static_cast<int>(48 * ds);
        int vSteps = static_cast<int>(26 * ds);
        for (int p = 0; p < 5; ++p) {
            float baseAngle = (p * 2.0f * PI) / 5.0f + 0.15f;
            float ca = std::cos(baseAngle), sa = std::sin(baseAngle);
            for (int iu = 0; iu <= uSteps; ++iu) {
                float u = static_cast<float>(iu) / uSteps;
                float ang = lerpf(0.12f, 1.32f, b) * std::pow(u, 0.62f);
                float r = u * 1.72f * std::sin(ang) * grow;
                float y = yBase + u * 1.72f * std::cos(ang) * grow;
                float wEnv = std::sin(std::pow(u, 0.56f) * PI) * 0.82f * (0.30f + 0.70f * b) * grow;
                for (int iv = -vSteps / 2; iv <= vSteps / 2; ++iv) {
                    float v = static_cast<float>(iv) / (vSteps * 0.5f);
                    float wave = 0.06f * std::sin(v * 9.0f) * u * u * b * grow;
                    float cup = (1.0f - v * v) * 0.14f * std::sin(u * PI) * grow + wave;
                    float lw = v * wEnv;
                    Vec3 pt = { (r - cup * std::cos(ang)) * ca - lw * sa, y + cup * std::sin(ang), (r - cup * std::cos(ang)) * sa + lw * ca };
                    float vein = std::exp(-std::abs(v) * 4.2f);
                    float colorT = clampf(0.04f + 0.78f * std::pow(u, 0.85f) + 0.14f * vein, 0.0f, 1.0f);
                    float shade = clampf(0.26f + 0.52f * u + 0.22f * vein, 0.0f, 1.0f);
                    plotPoint(pt, shade, colorT);
                }
            }
        }
        float sb = smoothstep(0.20f, 1.0f, bloom);
        if (sb > 0.01f) {
            int colSteps = static_cast<int>(28 * ds);
            for (int iu = 0; iu <= colSteps; ++iu) {
                float u = static_cast<float>(iu) / colSteps;
                float yy = yBase + u * 1.38f * sb;
                float xx = 0.10f * u * u * sb;
                float rad = lerpf(0.07f, 0.035f, u) * sb;
                for (int ia = 0; ia < 8; ++ia) {
                    float a = (ia * 2.0f * PI) / 8.0f;
                    plotPoint({xx + rad * std::cos(a), yy, rad * std::sin(a)}, 0.85f, 0.65f + 0.35f * u, (iu >= colSteps - 2) ? '@' : '#');
                }
                if (u > 0.62f && iu % 4 == 0) {
                    for (int k = 0; k < 5; ++k) {
                        float a = (k * 2.0f * PI) / 5.0f + u * 4.0f;
                        for (int ir = 1; ir <= 3; ++ir) {
                            float pr = (0.04f + 0.035f * ir) * sb;
                            plotPoint({xx + pr * std::cos(a), yy, pr * std::sin(a)}, 0.94f, 0.96f, (ir == 3) ? '@' : '-');
                        }
                    }
                }
            }
        }
    }

    // TTS
    void renderSecretTungTung() {
        float ds = detailScale();
        float g = smoothstep(0.02f, 0.52f, bloom);
        float limbG = smoothstep(0.28f, 0.84f, bloom);
        float batG = smoothstep(0.50f, 1.0f, bloom);

        drawCoreSeed(0.05f, (1.0f - smoothstep(0.05f, 0.32f, bloom)));
        if (g <= 0.01f) return;

        float batSwing = std::sin(timeSec * 3.2f) * 0.12f * batG;

        float bodyH = 1.95f * g;
        float bodyR = 0.44f * g;
        float yBot = -0.68f * g;
        float yTop = yBot + bodyH;
        int ySteps = static_cast<int>(58 * ds);
        int aSteps = static_cast<int>(54 * ds);

        for (int iy = 0; iy <= ySteps; ++iy) {
            float u = static_cast<float>(iy) / ySteps;
            float y = lerpf(yBot, yTop, u);
            float endRound = 1.0f;
            if (u < 0.06f) endRound = 0.86f + 0.14f * (u / 0.06f);
            else if (u > 0.94f) endRound = 0.86f + 0.14f * ((1.0f - u) / 0.06f);
            float r = bodyR * endRound * (1.0f + 0.03f * std::sin(u * PI));

            for (int ia = 0; ia < aSteps; ++ia) {
                float a = (ia * 2.0f * PI) / aSteps;
                float sx = std::sin(a);
                float sz = std::cos(a);
                Vec3 pt = { r * sx, y, r * sz };

                float grain = 0.07f * std::sin(a * 14.0f + u * 6.0f);
                float lit = clampf(0.26f + 0.58f * (0.5f + 0.5f * (sx * 0.45f - sz * 0.85f)) + grain, 0.0f, 1.0f);
                Color col = sampleWood(lit);
                char forced = 0;

                if (sz < -0.55f && bloom > 0.25f) {
                    float fx = sx;
                    float eLx = fx + 0.24f, eRx = fx - 0.24f;
                    float eY = (u - 0.66f) * 3.8f;
                    float dL = std::sqrt(eLx*eLx*1.5f + eY*eY);
                    float dR = std::sqrt(eRx*eRx*1.5f + eY*eY);
                    if (dL < 0.21f || dR < 0.21f) {
                        if (dL < 0.095f || dR < 0.095f) {
                            col = {22, 18, 18};
                            forced = '@';
                            lit = 0.95f;
                        } else {
                            col = {245, 244, 240};
                            forced = '#';
                            lit = 0.92f;
                        }
                    }
                    float browY = (u - 0.745f) * 4.5f;
                    if (std::abs(browY - 0.06f * std::abs(fx)) < 0.065f && std::abs(fx) > 0.08f && std::abs(fx) < 0.42f) {
                        col = {42, 24, 14};
                        forced = '=';
                    }
                    if (std::abs(fx) < 0.06f && u > 0.53f && u < 0.60f) {
                        col = sampleWood(lit * 0.72f);
                        forced = 'v';
                    }
                    float mouthCurve = 0.45f + 0.035f * (fx * fx * 4.0f);
                    if (std::abs(fx) < 0.30f && std::abs(u - mouthCurve) < 0.024f) {
                        col = {55, 22, 18};
                        forced = '=';
                    }
                }
                plotColorPoint(pt, lit, col, forced);
            }
        }
        int capR = static_cast<int>(12 * ds);
        for (int cap = 0; cap < 2; ++cap) {
            float cy = (cap == 0) ? yTop : yBot;
            for (int ir = 0; ir <= capR; ++ir) {
                float fr = static_cast<float>(ir) / capR;
                float r = fr * bodyR * 0.86f;
                int cnt = std::max(8, static_cast<int>(36 * fr * ds));
                for (int ia = 0; ia < cnt; ++ia) {
                    float a = (ia * 2.0f * PI) / cnt;
                    float ring = 0.5f + 0.5f * std::sin(fr * 22.0f);
                    float lit = (cap == 0 ? 0.62f : 0.28f) + 0.14f * ring;
                    plotColorPoint({r * std::cos(a), cy, r * std::sin(a)}, lit, sampleWood(lit));
                }
            }
        }

        if (limbG > 0.01f) {
         
            Vec3 shL = { -bodyR * 0.92f, yBot + bodyH * 0.48f, -0.02f };
            Vec3 elL = { -bodyR - 0.30f, yBot + bodyH * 0.32f, -0.14f };
            Vec3 haL = { -bodyR - 0.26f, yBot + bodyH * 0.14f, -0.24f };
            drawCapsuleSegment(shL, elL, 0.085f*g, 0.075f*g, sampleWood, limbG);
            drawCapsuleSegment(elL, haL, 0.075f*g, 0.085f*g, sampleWood, limbG);

         
            Vec3 shR = { bodyR * 0.92f, yBot + bodyH * 0.48f, -0.02f };
            Vec3 elR = { bodyR + 0.32f, yBot + bodyH * 0.36f, -0.18f };
            Vec3 haR = { bodyR + 0.46f, yBot + bodyH * 0.46f + batSwing * 0.3f, -0.36f };
            drawCapsuleSegment(shR, elR, 0.085f*g, 0.075f*g, sampleWood, limbG);
            drawCapsuleSegment(elR, haR, 0.075f*g, 0.090f*g, sampleWood, limbG);

        
            if (batG > 0.01f) {
                Vec3 batBot = { haR.x - 0.04f, haR.y - 0.22f, haR.z + 0.04f };
                Vec3 batTop = { haR.x + 0.38f + batSwing, haR.y + 1.08f, haR.z - 0.22f };
                drawCapsuleSegment(batBot, batTop, 0.055f*g, 0.135f*g, sampleWood, batG);
            }

       
            Vec3 hipL = { -0.18f * g, yBot + 0.04f, 0.0f };
            Vec3 ftL  = { -0.22f * g, yBot - 0.72f * g, -0.04f };
            Vec3 toeL = { -0.22f * g, yBot - 0.74f * g, -0.28f * g };
            drawCapsuleSegment(hipL, ftL, 0.095f*g, 0.080f*g, sampleWood, limbG);
            drawCapsuleSegment(ftL, toeL, 0.085f*g, 0.075f*g, sampleWood, limbG);

            Vec3 hipR = { 0.18f * g, yBot + 0.04f, 0.0f };
            Vec3 ftR  = { 0.22f * g, yBot - 0.72f * g, -0.04f };
            Vec3 toeR = { 0.22f * g, yBot - 0.74f * g, -0.28f * g };
            drawCapsuleSegment(hipR, ftR, 0.095f*g, 0.080f*g, sampleWood, limbG);
            drawCapsuleSegment(ftR, toeR, 0.085f*g, 0.075f*g, sampleWood, limbG);
        }
    }

    void renderParticles() {
        float yShift = (flower == FLOWER_SECRET_TUNG) ? 0.15f : (0.42f * stemVis);
        float freeSwirl = timeSec * 0.35f;
        float fc = std::cos(freeSwirl), fs = std::sin(freeSwirl);

        for (size_t i = 0; i < particles.size(); ++i) {
            const auto& pt = particles[i];
            float t = pt.life / pt.maxLife;
            float freeFade = std::sin(t * PI);

            Vec3 freePos = {
                pt.x * fc - pt.z * fs,
                pt.y + yShift,
                pt.x * fs + pt.z * fc
            };

            float vAng = pt.orbitAng + timeSec * 2.8f;
            float pulse = 0.55f + 0.45f * std::sin(timeSec * 4.5f + static_cast<float>(i) * 0.4f);
            float vRad = pt.orbitRad * (0.28f + 0.72f * pulse);
            Vec3 vortexPos = {
                vRad * std::cos(vAng),
                yShift - 0.25f + pt.orbitY * pulse,
                vRad * std::sin(vAng)
            };

            Vec3 pos = {
                lerpf(freePos.x, vortexPos.x, swirlMix),
                lerpf(freePos.y, vortexPos.y, swirlMix),
                lerpf(freePos.z, vortexPos.z, swirlMix)
            };

            float alpha = lerpf(freeFade, 0.95f, swirlMix);
            if (alpha < 0.06f) continue;

            float colT = lerpf(0.78f + 0.22f * freeFade, 0.55f + 0.45f * pulse, swirlMix);
            plotPoint(pos, alpha, colT, pt.ch);
        }
    }

    // Primitivas 2D de Desenho & Botao lateral

    void drawChar(int px, int py, char ch, Color col) {
        if (ch < 32 || ch > 126) return;
        const uint8_t* glyph = FONT5X7[ch - 32];
        uint32_t c32 = toBGRA(col);
        for (int colIdx = 0; colIdx < 5; ++colIdx) {
            int x = px + colIdx;
            if (x < 0 || x >= width) continue;
            uint8_t bits = glyph[colIdx];
            for (int rowIdx = 0; rowIdx < 7; ++rowIdx) {
                if (bits & (1 << rowIdx)) {
                    int y = py + rowIdx;
                    if (y >= 0 && y < height) {
                        pixels[y * width + x] = c32;
                    }
                }
            }
        }
    }

    void drawText(int x, int y, const std::string& text, Color col) {
        int cx = x;
        for (char ch : text) {
            drawChar(cx, y, ch, col);
            cx += 6;
        }
    }

    void fillRectAlpha(RectI r, Color col, float alpha) {
        int x0 = std::max(0, r.x);
        int y0 = std::max(0, r.y);
        int x1 = std::min(width, r.x + r.w);
        int y1 = std::min(height, r.y + r.h);
        for (int y = y0; y < y1; ++y) {
            uint32_t* row = pixels + y * width;
            for (int x = x0; x < x1; ++x) {
                row[x] = blendPixel(row[x], col, alpha);
            }
        }
    }

    void drawRectBorder(RectI r, Color col) {
        uint32_t c32 = toBGRA(col);
        int x0 = std::max(0, r.x), x1 = std::min(width - 1, r.x + r.w - 1);
        int y0 = std::max(0, r.y), y1 = std::min(height - 1, r.y + r.h - 1);
        for (int x = x0; x <= x1; ++x) {
            if (r.y >= 0 && r.y < height) pixels[r.y * width + x] = c32;
            if (r.y + r.h - 1 >= 0 && r.y + r.h - 1 < height) pixels[(r.y + r.h - 1) * width + x] = c32;
        }
        for (int y = y0; y <= y1; ++y) {
            if (r.x >= 0 && r.x < width) pixels[y * width + r.x] = c32;
            if (r.x + r.w - 1 >= 0 && r.x + r.w - 1 < width) pixels[y * width + (r.x + r.w - 1)] = c32;
        }
    }

    void drawSecretFlowerButton() {
        bool hovered = secretBtnRect.contains(hoverMouseX, hoverMouseY);
        bool active = (targetFlower == FLOWER_SECRET_TUNG);
        float iconAlpha = active ? 0.72f : (hovered ? 0.56f : 0.24f);
        Color mono = { 175, 178, 185 };

        int ox = secretBtnRect.x + (secretBtnRect.w - 13) / 2;
        int oy = secretBtnRect.y + (secretBtnRect.h - 13) / 2;
        for (int r = 0; r < 13; ++r) {
            int y = oy + r;
            if (y < 0 || y >= height) continue;
            for (int c = 0; c < 13; ++c) {
                if (SECRET_FLOWER_ICON[r][c] == '#') {
                    int x = ox + c;
                    if (x >= 0 && x < width) {
                        pixels[y * width + x] = blendPixel(pixels[y * width + x], mono, iconAlpha);
                    }
                }
            }
        }
    }

    void renderUI() {
        if (!showUI) return;
        layoutUI();

        Color accent = sampleBlendedPalette(0.72f);

        drawText(14, 12, "1-0/-/=: flores | Arraste: girar 3D | Scroll: zoom | D: detalhe | F: caule | C: cor | H: ocultar", {115, 118, 130});

        fillRectAlpha(hudPanel, {16, 17, 22}, 0.88f);
        drawRectBorder(hudPanel, {46, 48, 60});

        for (const auto& b : buttons) {
            bool hovered = b.rect.contains(hoverMouseX, hoverMouseY);
            Color bg = b.active ? Color{38, 34, 42} : (hovered ? Color{34, 36, 46} : Color{24, 25, 32});
            Color border = b.active ? accent : (hovered ? Color{95, 98, 115} : Color{50, 52, 64});
            Color txt = b.active ? accent : Color{215, 218, 228};

            fillRectAlpha(b.rect, bg, 0.95f);
            drawRectBorder(b.rect, border);

            int textW = static_cast<int>(b.label.size()) * 6 - 1;
            int tx = b.rect.x + (b.rect.w - textW) / 2;
            int ty = b.rect.y + (b.rect.h - 7) / 2;
            drawText(tx, ty, b.label, txt);
        }

        drawText(sliderTrack.x, sliderTrack.y - 10, "Abertura", {145, 148, 162});
        char pct[16];
        std::snprintf(pct, sizeof(pct), "%d%%", static_cast<int>(bloom * 100.0f + 0.5f));
        int pctW = static_cast<int>(std::strlen(pct)) * 6;
        drawText(sliderTrack.x + sliderTrack.w - pctW, sliderTrack.y - 10, pct, {180, 184, 198});

        fillRectAlpha(sliderTrack, {42, 44, 56}, 1.0f);
        int fillW = static_cast<int>(sliderTrack.w * clampf(bloom, 0.0f, 1.0f));
        if (fillW > 0) {
            fillRectAlpha({sliderTrack.x, sliderTrack.y, fillW, sliderTrack.h}, accent, 1.0f);
        }
        int knobX = sliderTrack.x + fillW - 3;
        fillRectAlpha({knobX, sliderTrack.y - 2, 6, sliderTrack.h + 4}, {245, 246, 250}, 1.0f);

        drawSecretFlowerButton();
    }

    void renderFrame() {
        if (!pixels) return;

        if (pendingDetail != detail) {
            detail = pendingDetail;
            updateGridDimensions();
        }

        for (auto& c : grid) {
            c.ch = ' ';
            c.z = -1e9f;
            c.col = {0, 0, 0};
        }
        std::fill(pixels, pixels + width * height, 0xFF08080Au);

        switch (flower) {
            case FLOWER_LILY: renderLily(); break;
            case FLOWER_ROSE: renderRose(); break;
            case FLOWER_LOTUS: renderLotus(); break;
            case FLOWER_SUNFLOWER: renderSunflower(); break;
            case FLOWER_TULIP: renderTulip(); break;
            case FLOWER_ORCHID: renderOrchid(); break;
            case FLOWER_SAKURA: renderSakura(); break;
            case FLOWER_DAISY: renderDaisy(); break;
            case FLOWER_DAHLIA: renderDahlia(); break;
            case FLOWER_IMPATIENS: renderImpatiens(); break;
            case FLOWER_LAVENDER: renderLavender(); break;
            case FLOWER_HIBISCUS: renderHibiscus(); break;
            case FLOWER_SECRET_TUNG: renderSecretTungTung(); break;
            default: break;
        }
        renderParticles();

        for (int gy = 0; gy < rows; ++gy) {
            int py = gridOffsetY + gy * cellH + 1;
            for (int gx = 0; gx < cols; ++gx) {
                const Cell& c = grid[gy * cols + gx];
                if (c.ch != ' ') {
                    drawChar(gridOffsetX + gx * cellW + 1, py, c.ch, c.col);
                }
            }
        }

        renderUI();
    }


    // Mouse e Teclado


    void updateSliderFromX(int mx) {
        float t = static_cast<float>(mx - sliderTrack.x) / std::max(1, sliderTrack.w);
        bloom = clampf(t, 0.0f, 1.0f);
        transState = TRANS_NONE;
        playing = false;
    }

    void onMouseDown(HWND hwnd, int mx, int my) {
        SetCapture(hwnd);
        if (showUI) {
            if (secretBtnRect.contains(mx, my)) {
                handleButton(BTN_SECRET);
                ReleaseCapture();
                return;
            }
            RectI hitSlider = { sliderTrack.x - 6, sliderTrack.y - 8, sliderTrack.w + 12, sliderTrack.h + 16 };
            if (hitSlider.contains(mx, my)) {
                draggingSlider = true;
                updateSliderFromX(mx);
                return;
            }
            for (const auto& b : buttons) {
                if (b.rect.contains(mx, my)) {
                    handleButton(b.id);
                    ReleaseCapture();
                    return;
                }
            }
            if (hudPanel.contains(mx, my)) {
                ReleaseCapture();
                return;
            }
        }
        draggingOrbit = true;
        lastMouseX = mx;
        lastMouseY = my;
        velYaw = 0.0f;
        velPitch = 0.0f;
    }

    void onMouseMove(int mx, int my) {
        hoverMouseX = mx;
        hoverMouseY = my;
        if (draggingSlider) {
            updateSliderFromX(mx);
            return;
        }
        if (draggingOrbit) {
            int dx = mx - lastMouseX;
            int dy = my - lastMouseY;
            lastMouseX = mx;
            lastMouseY = my;
            float dyaw = dx * 0.0085f;
            float dpitch = dy * 0.0085f;
            yaw += dyaw;
            pitch = clampf(pitch + dpitch, -1.25f, 1.45f);
            targetPitch = pitch;
            velYaw = dyaw * 35.0f;
            velPitch = dpitch * 35.0f;
        }
    }

    void onMouseUp() {
        draggingOrbit = false;
        draggingSlider = false;
        ReleaseCapture();
    }

    void onWheel(int delta) {
        float factor = (delta > 0) ? 1.09f : 0.917f;
        targetZoom = clampf(targetZoom * factor, 0.50f, 2.40f);
    }

    void handleButton(int id) {
        if (id >= BTN_FLOWER_0 && id <= BTN_FLOWER_11) {
            selectFlower(static_cast<FlowerType>(id - BTN_FLOWER_0));
        } else if (id == BTN_SECRET) {
            selectFlower(FLOWER_SECRET_TUNG);
        } else if (id == BTN_PLAY) {
            if (transState != TRANS_NONE) return;
            if (!playing && bloom >= 0.99f) {
                transState = TRANS_CLOSING;
                targetFlower = flower;
            }
            playing = !playing;
        } else if (id == BTN_REPLAY) {
            targetFlower = flower;
            transState = TRANS_CLOSING;
            playing = true;
        } else if (id == BTN_AUTOROT) {
            autoRotate = !autoRotate;
        } else if (id == BTN_PALETTE) {
            prevPalette = palette;
            palette = static_cast<PaletteType>((palette + 1) % PAL_COUNT);
            paletteBlend = 0.0f;
        } else if (id == BTN_DETAIL) {
            pendingDetail = static_cast<DetailLevel>((pendingDetail + 1) % DET_COUNT);
        } else if (id == BTN_STEM) {
            showStem = !showStem;
            resetView();
        } else if (id == BTN_HIDE) {
            showUI = !showUI;
        }
    }

    void onKeyDown(WPARAM vk) {
        if (vk >= '1' && vk <= '9') {
            selectFlower(static_cast<FlowerType>(vk - '1'));
        } else if (vk == '0') {
            selectFlower(FLOWER_IMPATIENS);
        } else if (vk == VK_OEM_MINUS) {
            selectFlower(FLOWER_LAVENDER);
        } else if (vk == VK_OEM_PLUS) {
            selectFlower(FLOWER_HIBISCUS);
        } else if (vk == VK_SPACE) {
            handleButton(BTN_PLAY);
        } else if (vk == 'R') {
            handleButton(BTN_REPLAY);
        } else if (vk == 'A') {
            handleButton(BTN_AUTOROT);
        } else if (vk == 'C') {
            handleButton(BTN_PALETTE);
        } else if (vk == 'D') {
            handleButton(BTN_DETAIL);
        } else if (vk == 'F') {
            handleButton(BTN_STEM);
        } else if (vk == 'H') {
            showUI = !showUI;
        } else if (vk == VK_ESCAPE) {
            PostQuitMessage(0);
        }
    }
};

static AsciiFloraApp gApp;

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_SIZE:
            gApp.resize(hwnd, LOWORD(lParam), HIWORD(lParam));
            return 0;
        case WM_ERASEBKGND:
            return 1;
        case WM_LBUTTONDOWN:
            gApp.onMouseDown(hwnd, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;
        case WM_LBUTTONDBLCLK:
            gApp.resetView();
            return 0;
        case WM_MOUSEMOVE:
            gApp.onMouseMove(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;
        case WM_LBUTTONUP:
            gApp.onMouseUp();
            return 0;
        case WM_MOUSEWHEEL:
            gApp.onWheel(GET_WHEEL_DELTA_WPARAM(wParam));
            return 0;
        case WM_KEYDOWN:
            gApp.onKeyDown(wParam);
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            if (gApp.memDC) {
                BitBlt(hdc, 0, 0, gApp.width, gApp.height, gApp.memDC, 0, 0, SRCCOPY);
            }
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DESTROY:
            gApp.destroyBuffer();
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSEXA wc;
    std::memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(WNDCLASSEXA);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = "AsciiFlora3DWndClass";
    RegisterClassExA(&wc);

    RECT wr = { 0, 0, gApp.width, gApp.height };
    AdjustWindowRect(&wr, WS_OVERLAPPEDWINDOW, FALSE);

    HWND hwnd = CreateWindowExA(
        0,
        wc.lpszClassName,
        "ASCII Flora 3D",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        wr.right - wr.left, wr.bottom - wr.top,
        nullptr, nullptr, hInstance, nullptr
    );
    if (!hwnd) return 1;

    gApp.initParticles();
    gApp.resize(hwnd, gApp.width, gApp.height);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    LARGE_INTEGER freq, prev, now;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&prev);

    MSG msg;
    bool running = true;
    while (running) {
        while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                running = false;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        if (!running) break;

        QueryPerformanceCounter(&now);
        float dt = static_cast<float>(now.QuadPart - prev.QuadPart) / static_cast<float>(freq.QuadPart);
        prev = now;

        gApp.update(dt);
        gApp.renderFrame();

        HDC hdc = GetDC(hwnd);
        if (gApp.memDC) {
            BitBlt(hdc, 0, 0, gApp.width, gApp.height, gApp.memDC, 0, 0, SRCCOPY);
        }
        ReleaseDC(hwnd, hdc);

        LARGE_INTEGER after;
        QueryPerformanceCounter(&after);
        double elapsedMs = (static_cast<double>(after.QuadPart - now.QuadPart) * 1000.0) / static_cast<double>(freq.QuadPart);
        if (elapsedMs < 15.5) {
            Sleep(static_cast<DWORD>(15.5 - elapsedMs));
        }
    }
    return 0;
}