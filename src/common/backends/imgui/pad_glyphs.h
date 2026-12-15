// pad_glyphs.h — PlayStation face-button shapes inside ImGui text.
//
// Labels carry bytes 0x01..0x04 for cross, circle, square and triangle (the
// UI fonts have no such glyphs); these helpers measure and draw such text,
// one glyph cell (the font size) per byte. Text without them is unchanged.
#ifndef RECOMP_UI_PAD_GLYPHS_H
#define RECOMP_UI_PAD_GLYPHS_H

#include "imgui.h"

enum { PAD_GLYPH_CROSS = 1, PAD_GLYPH_CIRCLE, PAD_GLYPH_SQUARE, PAD_GLYPH_TRIANGLE };

static inline bool pad_glyph_is(char c) { return c >= PAD_GLYPH_CROSS && c <= PAD_GLYPH_TRIANGLE; }

static inline bool pad_glyph_in(const char* text) {
    for (; text && *text; ++text)
        if (pad_glyph_is(*text)) return true;
    return false;
}

static inline void pad_glyph_draw(ImDrawList* dl, int glyph, ImVec2 c, float size) {
    const float r = size * 0.40f;
    const float t = size * 0.12f > 1.5f ? size * 0.12f : 1.5f;
    switch (glyph) {
    case PAD_GLYPH_CROSS: {
        const ImU32 k = IM_COL32(124, 178, 232, 255);
        const float d = r * 0.78f;
        dl->AddLine(ImVec2(c.x - d, c.y - d), ImVec2(c.x + d, c.y + d), k, t);
        dl->AddLine(ImVec2(c.x - d, c.y + d), ImVec2(c.x + d, c.y - d), k, t);
        break;
    }
    case PAD_GLYPH_CIRCLE:
        dl->AddCircle(c, r * 0.88f, IM_COL32(255, 102, 102, 255), 0, t);
        break;
    case PAD_GLYPH_SQUARE: {
        const float d = r * 0.74f;
        dl->AddRect(ImVec2(c.x - d, c.y - d), ImVec2(c.x + d, c.y + d),
                    IM_COL32(231, 155, 199, 255), 0.0f, 0, t);
        break;
    }
    case PAD_GLYPH_TRIANGLE:
        dl->AddTriangle(ImVec2(c.x, c.y - r * 0.9f), ImVec2(c.x + r * 0.98f, c.y + r * 0.66f),
                        ImVec2(c.x - r * 0.98f, c.y + r * 0.66f), IM_COL32(64, 217, 160, 255), t);
        break;
    default: break;
    }
}

// Width of `text` in the current font, a glyph byte counting one cell.
static inline float pad_glyph_text_width(const char* text) {
    const float fs = ImGui::GetFontSize();
    float w = 0.0f;
    for (const char *seg = text, *c = text;; ++c) {
        if (*c && !pad_glyph_is(*c)) continue;
        if (c > seg) w += ImGui::CalcTextSize(seg, c).x;
        if (!*c) break;
        w += fs;
        seg = c + 1;
    }
    return w;
}

// AddText that draws glyph bytes as shapes; returns the width drawn.
static inline float pad_glyph_add_text(ImDrawList* dl, ImVec2 pos, ImU32 color, const char* text) {
    const float fs = ImGui::GetFontSize();
    const float x0 = pos.x;
    for (const char *seg = text, *c = text;; ++c) {
        if (*c && !pad_glyph_is(*c)) continue;
        if (c > seg) {
            dl->AddText(pos, color, seg, c);
            pos.x += ImGui::CalcTextSize(seg, c).x;
        }
        if (!*c) break;
        pad_glyph_draw(dl, *c, ImVec2(pos.x + fs * 0.5f, pos.y + fs * 0.5f), fs);
        pos.x += fs;
        seg = c + 1;
    }
    return pos.x - x0;
}

// ImGui::Button whose label may carry glyph bytes (drawn as shapes).
static inline bool pad_glyph_button(const char* label, const ImVec2& size) {
    if (!pad_glyph_in(label)) return ImGui::Button(label, size);
    const bool pressed = ImGui::Button("##padglyph", size);
    const ImVec2 mn = ImGui::GetItemRectMin(), mx = ImGui::GetItemRectMax();
    const ImGuiStyle& st = ImGui::GetStyle();
    const float w = pad_glyph_text_width(label);
    const float inner = (mx.x - mn.x) - 2.0f * st.FramePadding.x;
    const float x = mn.x + st.FramePadding.x + (inner > w ? (inner - w) * st.ButtonTextAlign.x : 0.0f);
    const float y = mn.y + ((mx.y - mn.y) - ImGui::GetFontSize()) * 0.5f;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->PushClipRect(mn, mx, true);
    pad_glyph_add_text(dl, ImVec2(x, y), ImGui::GetColorU32(ImGuiCol_Text), label);
    dl->PopClipRect();
    return pressed;
}

#endif
