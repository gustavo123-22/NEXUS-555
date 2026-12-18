#pragma once
// Aviso de manutenção do cache, desenhado por cima da Home quando o armazenamento descartável passa de 90 %.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace notices {
using std::string;

inline float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
inline float easeOut(float k) { k = clamp01(k); return 1 - (1 - k) * (1 - k) * (1 - k); }

// Botão grande com o glifo do controle (o focado leva o gradiente vermelho do app).
inline float bigButton(gfx::Gfx& g, float x, float y, const char* glyph, Color gc, const char* label, bool focus, float a) {
    const float h = 52, w = gfx::textWidth(g, ui::F_SMALL, label) + 92;
    if (focus) {
        if (!ui::reduced()) gfx::rect(g, x - 6, y - 6, w + 12, h + 12, ui::alpha(ui::A1, 0.22f * a), h / 2 + 6, 14);
        gfx::hgrad(g, x, y, w, h, ui::alpha(ui::A1, a), ui::alpha(ui::A2, a), h / 2);
    } else gfx::rect(g, x, y, w, h, ui::alpha(ui::SURFACE2, a), h / 2);
    float gw = buttonGlyph(g, x + 22, y + 13, glyph, ui::alpha(gc, a));
    gfx::text(g, ui::F_SMALL, label, x + 22 + gw + 12, y + 14, ui::alpha(focus ? ui::TEXT : ui::MUTED, a));
    return w;
}

struct CacheNotice {
    static constexpr float THRESHOLD = 0.9f;
    bool open = false, done = false, clearRequested = false;
    long long used = 0, capacity = 1;
    int focus = 0;
    uint64_t openAt = 0, checkAt = 0;
    uisound::Player* sound = nullptr;
    void play(uisound::Kind k) { if (sound) sound->play(k); }
    // Confere o uso de tempos em tempos; abre uma vez por sessão ao passar do limite. XT_CACHE_FULL=1 força no PC.
    bool due(uint64_t now) { if (done || open || now < checkAt) return false; checkAt = now + 30000; return true; }
    void check(long long u, long long cap) {
        used = u; capacity = cap > 0 ? cap : 1;
        if (std::getenv("XT_CACHE_FULL")) used = capacity * 93 / 100;
        if (float(used) >= THRESHOLD * float(capacity)) {
            open = true; done = true; focus = 0; openAt = SDL_GetTicks(); play(uisound::UPD_FOUND);
            LOG("cache: %lld de %lld MB, aviso para esvaziar", used >> 20, capacity >> 20);
        }
    }
    bool input(Input& in) {
        if (!open) return false;
        if (in.hit(Input::LEFT) && focus > 0) { --focus; play(uisound::MOVE); }
        else if (in.hit(Input::RIGHT) && focus < 1) { ++focus; play(uisound::MOVE); }
        else if (in.hit(Input::A)) { open = false; if (focus == 0) clearRequested = true; play(uisound::SELECT); }
        else if (in.hit(Input::B)) { open = false; play(uisound::BACK); }
        in.clear();
        return true;
    }
    void draw(gfx::Gfx& g, i18n::Lang lang) {
        if (!open) return;
        auto tr = [&](K k) { return i18n::get(lang, k); };
        const uint64_t now = SDL_GetTicks();
        const bool still = ui::fxOff();
        const float st = still ? 10.f : float(now - openAt) / 1000.f, k = easeOut(st / 0.4f);
        const Color amber = rgb(0xffb020);
        gfx::rect(g, -400, -400, ui::W + 800, ui::H + 800, {0, 0, 0, 0.74f * k}, 0);
        const float P = std::min(780.f, ui::W - 80), L = (ui::W - P) / 2, tx = L + 150, tw = L + P - 40 - tx;
        auto body = gfx::wrap(g, ui::F_SMALL, tr(K::CacheFullBody), tw, 4);
        const float bodyH = float(body.size()) * (g.fonts[ui::F_SMALL].lineH + 3);
        const float textH = g.fonts[ui::F_H2].lineH + 10 + bodyH, headH = std::max(92.f, textH);
        const float PH = 40 + headH + 26 + 44 + 22 + 52 + 30;
        const float T = std::max(16.f, (720 - PH) / 2) + (1 - k) * 40;
        gfx::shadow(g, L, T + 12, P, PH, 28, 40, 0.7f * k);
        gfx::rect(g, L, T, P, PH, ui::alpha(ui::SURFACE, k), 24);
        gfx::hgrad(g, L + 32, T, P - 64, 4, ui::alpha(amber, k), ui::alpha(ui::A2, k), 2);
        // Ícone: cilindro de disco que enche até o uso atual.
        {
            const float ix = L + 40, iy = T + 40, iw = 80, ih = 92, fill = clamp01(float(used) / float(capacity)) * easeOut((st - 0.2f) / 0.8f);
            gfx::rect(g, ix, iy, iw, ih, ui::alpha(ui::SURFACE2, k), 18);
            gfx::vgrad(g, ix, iy + ih * (1 - fill), iw, ih * fill, ui::alpha(amber, k), ui::alpha(rgb(0xd97706), k), 18);
            for (int i = 1; i < 3; ++i) gfx::rect(g, ix + 10, iy + ih * float(i) / 3, iw - 20, 2, ui::alpha(ui::SURFACE, 0.6f * k), 1);
        }
        float y = T + 40;
        gfx::text(g, ui::F_H2, tr(K::CacheFullTitle), tx, y, ui::alpha(ui::TEXT, k));
        y += g.fonts[ui::F_H2].lineH + 10;
        for (const auto& l : body) { gfx::text(g, ui::F_SMALL, l, tx, y, ui::alpha(ui::MUTED, k)); y += g.fonts[ui::F_SMALL].lineH + 3; }
        y = T + 40 + headH + 26;
        // Barra de uso com "632 / 680 MB" (o tamanho real dos dois anéis).
        {
            const float bx = L + 40, bw = P - 80, f = clamp01(float(used) / float(capacity)) * easeOut((st - 0.2f) / 0.8f);
            gfx::rect(g, bx, y, bw, 12, ui::alpha(ui::SURFACE2, k), 6);
            gfx::hgrad(g, bx, y, bw * f, 12, ui::alpha(rgb(0x22c55e), k), ui::alpha(amber, k), 6);
            char mb[48]; std::snprintf(mb, sizeof mb, "%lld / %lld MB", used >> 20, capacity >> 20);
            gfx::text(g, ui::F_TINY, mb, bx + bw, y + 20, ui::alpha(ui::MUTED, k), 2);
            y += 50;
        }
        float bx = L + 32, by = T + PH - 52 - 28;
        bx += bigButton(g, bx, by, "A", XA, tr(K::CacheClearNow), focus == 0, k) + 14;
        bigButton(g, bx, by, "B", XB, tr(K::UpdateLater), focus == 1, k);
    }
};
}  // namespace notices
