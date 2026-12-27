// imgui_touch.h — scrolling with a finger. Dear ImGui takes the first finger
// for a mouse, which presses buttons but does not move a page. A finger that
// goes up or down over something that scrolls moves it here, and what it was put
// down on is let go; the page runs on a little after a flick.
#pragma once
#include "imgui.h"
#include "imgui_internal.h"

struct ImGuiTouch {
    ImGuiID held = 0;       // the window under the finger
    bool    moving = false;
    float   speed = 0.0f;
};

// Once a frame, right after ImGui::NewFrame(). unit: a pixel of the design.
inline void imgui_touch_frame(ImGuiTouch &t, float unit) {
    ImGuiContext &g = *ImGui::GetCurrentContext();
    ImGuiIO &io = ImGui::GetIO();
    if (io.MouseClicked[0]) {
        ImGuiWindow *w = io.MouseSource == ImGuiMouseSource_TouchScreen ? g.HoveredWindow : nullptr;
        while (w && (w->ScrollMax.y <= 0.0f || (w->Flags & ImGuiWindowFlags_NoScrollWithMouse)))
            w = w->Flags & (ImGuiWindowFlags_Popup | ImGuiWindowFlags_Modal) ? nullptr : w->ParentWindow;
        if (w && w->ScrollbarY && io.MousePos.x >= w->InnerRect.Max.x) w = nullptr;   // its bar moves it by itself
        t.held = w ? w->ID : 0;
        t.moving = false;
        t.speed = 0.0f;
    }
    ImGuiWindow *w = t.held ? ImGui::FindWindowByID(t.held) : nullptr;
    if (!w) { t.held = 0; return; }
    if (io.MouseDown[0]) {
        if (!t.moving) {
            const float x = ImFabs(io.MousePos.x - io.MouseClickedPos[0].x), y = ImFabs(io.MousePos.y - io.MouseClickedPos[0].y);
            if (x > unit * 12.0f && x > y) { t.held = 0; return; }   // along a slider
            if (y > unit * 12.0f) { t.moving = true; ImGui::ClearActiveID(); }
        }
        if (t.moving) {
            ImGui::SetScrollY(w, w->Scroll.y - io.MouseDelta.y);
            t.speed = t.speed * 0.6f + (io.DeltaTime > 0.0f ? io.MouseDelta.y / io.DeltaTime : 0.0f) * 0.4f;
        }
    } else if (t.moving && ImFabs(t.speed) > unit * 20.0f) {
        ImGui::SetScrollY(w, w->Scroll.y - t.speed * io.DeltaTime);
        t.speed -= t.speed * ImMin(io.DeltaTime * 4.0f, 1.0f);
    } else {
        t.held = 0;
    }
}
