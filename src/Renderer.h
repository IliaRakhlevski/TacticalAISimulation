#pragma once

#include <windows.h>
#include "GdiObjects.h"
#include "World.h"

// Draws a copy of the world with GDI. Runs on the UI thread only.
class Renderer
{
public:
    void Paint(HDC windowDC, const RECT& client, UINT dpi, const sim::World& world, bool showPlan);

private:
    struct Layout
    {
        int   left = 0, top = 0;   // top-left corner of the field in pixels
        float cell = 1.0f;         // cell size in pixels
        int   panelLeft = 0;       // x where the side panel starts
    };

    static Layout ComputeLayout(const RECT& client, UINT dpi);
    POINT ToScreen(sim::Vec2 p) const;

    void DrawField(HDC dc, const sim::World& world, bool showPlan) const;
    void DrawUnit(HDC dc, const sim::Unit& unit, bool showPlan) const;
    void DrawPanel(HDC dc, const RECT& client, const sim::World& world, bool showPlan) const;

    gdi::BackBuffer buffer_;
    Layout layout_;
    UINT dpi_ = 96;
};
