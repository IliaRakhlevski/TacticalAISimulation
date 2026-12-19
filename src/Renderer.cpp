#include "Renderer.h"

#include <algorithm>
#include <string>
#include "Grid.h"

using namespace sim;

namespace
{
    const COLORREF kBackground = RGB(16, 18, 24);
    const COLORREF kWall       = RGB(40, 150, 70);
    const COLORREF kFrame      = RGB(200, 50, 50);
    const COLORREF kRed        = RGB(235, 70, 70);
    const COLORREF kBlue       = RGB(80, 140, 255);
    const COLORREF kPlan       = RGB(230, 200, 60);
    const COLORREF kText       = RGB(225, 228, 235);
    const COLORREF kTextDim    = RGB(140, 146, 160);
    const COLORREF kBarBack    = RGB(50, 54, 64);

    constexpr int kBlinkFrames = 6;   // the target changes colour every 6 steps

    int Scale(int value, UINT dpi) { return MulDiv(value, static_cast<int>(dpi), 96); }

    gdi::Font MakeFont(int pixelHeight, int weight)
    {
        return gdi::Font(::CreateFontW(-pixelHeight, 0, 0, 0, weight, FALSE, FALSE, FALSE,
                                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                       CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI"));
    }

    void FillBox(HDC dc, int l, int t, int r, int b, COLORREF color)
    {
        RECT rc{ l, t, r, b };
        auto brush = gdi::MakeBrush(color);
        ::FillRect(dc, &rc, brush.get());
    }
}

Renderer::Layout Renderer::ComputeLayout(const RECT& client, UINT dpi)
{
    int margin = Scale(12, dpi);
    int panel = Scale(320, dpi);
    int width = client.right - client.left;
    int height = client.bottom - client.top;
    int field = std::max(100, std::min(height - 2 * margin, width - panel - 3 * margin));

    Layout l;
    l.left = margin;
    l.top = std::max(margin, (height - field) / 2);
    l.cell = static_cast<float>(field) / kGridSize;
    l.panelLeft = margin * 2 + field;
    return l;
}

POINT Renderer::ToScreen(Vec2 p) const
{
    return { layout_.left + static_cast<LONG>(p.x * layout_.cell),
             layout_.top + static_cast<LONG>(p.y * layout_.cell) };
}

void Renderer::Paint(HDC windowDC, const RECT& client, UINT dpi, const World& world, bool showPlan)
{
    int width = std::max<LONG>(1, client.right - client.left);
    int height = std::max<LONG>(1, client.bottom - client.top);
    dpi_ = dpi;
    layout_ = ComputeLayout(client, dpi);

    HDC dc = buffer_.Prepare(windowDC, width, height);
    FillBox(dc, 0, 0, width, height, kBackground);
    DrawField(dc, world, showPlan);
    DrawPanel(dc, client, world, showPlan);
    ::BitBlt(windowDC, 0, 0, width, height, dc, 0, 0, SRCCOPY);
}

void Renderer::DrawField(HDC dc, const World& world, bool showPlan) const
{
    // walls
    for (int row = 0; row < kGridSize; ++row)
        for (int col = 0; col < kGridSize; ++col)
            if (!Grid::IsFree({ col, row }))
            {
                POINT a = ToScreen({ static_cast<float>(col), static_cast<float>(row) });
                POINT b = ToScreen({ static_cast<float>(col + 1), static_cast<float>(row + 1) });
                FillBox(dc, a.x, a.y, b.x, b.y, kWall);
            }

    // frame
    {
        auto pen = gdi::MakePen(Scale(2, dpi_), kFrame);
        gdi::Select sp(dc, pen.get());
        gdi::Select sb(dc, ::GetStockObject(HOLLOW_BRUSH));
        POINT a = ToScreen({ 0, 0 });
        POINT b = ToScreen({ static_cast<float>(kGridSize), static_cast<float>(kGridSize) });
        ::Rectangle(dc, a.x, a.y, b.x + 1, b.y + 1);
    }

    // crossings into the target region
    if (showPlan)
    {
        auto pen = gdi::MakePen(Scale(3, dpi_), kPlan);
        gdi::Select sp(dc, pen.get());
        for (const Crossing& c : world.crossings)
        {
            POINT a = ToScreen(CellCenter(c.inner));
            POINT b = ToScreen(CellCenter(c.outer));
            ::MoveToEx(dc, a.x, a.y, nullptr);
            ::LineTo(dc, b.x, b.y);
        }
    }

    // target: a blinking square
    {
        bool redPhase = (world.Frame() / kBlinkFrames) % 2 == 0;
        Vec2 c = CellCenter(world.target);
        float h = 0.16f;
        POINT a = ToScreen({ c.x - h, c.y - h });
        POINT b = ToScreen({ c.x + h, c.y + h });
        FillBox(dc, a.x, a.y, b.x, b.y, redPhase ? kRed : kBlue);
    }

    for (const Unit& u : world.red)
        DrawUnit(dc, u, showPlan);
    for (const Unit& u : world.blue)
        DrawUnit(dc, u, showPlan);
}

void Renderer::DrawUnit(HDC dc, const Unit& unit, bool showPlan) const
{
    COLORREF color = unit.GetTeam() == Team::Red ? kRed : kBlue;

    // bullet (it can still be flying after its owner died)
    const Bullet& b = unit.GetBullet();
    if (b.flying)
    {
        auto brush = gdi::MakeBrush(color);
        auto pen = gdi::MakePen(1, color);
        gdi::Select sb(dc, brush.get());
        gdi::Select sp(dc, pen.get());
        POINT p = ToScreen(b.pos);
        int r = std::max(2, Scale(3, dpi_));
        ::Ellipse(dc, p.x - r, p.y - r, p.x + r, p.y + r);
    }

    if (!unit.Alive())
        return;

    // planned path: the point the unit drives to now, then the rest of the route
    if (showPlan && unit.IsMoving())
    {
        auto pen = gdi::MakePen(1, color);
        gdi::Select sp(dc, pen.get());
        POINT p = ToScreen(unit.Position());
        ::MoveToEx(dc, p.x, p.y, nullptr);
        POINT d = ToScreen(unit.Destination());
        ::LineTo(dc, d.x, d.y);
        for (Cell c : unit.Waypoints())
        {
            POINT q = ToScreen(CellCenter(c));
            ::LineTo(dc, q.x, q.y);
        }
    }

    // body and barrel
    auto pen = gdi::MakePen(Scale(2, dpi_), color);
    gdi::Select sp(dc, pen.get());
    gdi::Select sb(dc, ::GetStockObject(HOLLOW_BRUSH));
    Vec2 pos = unit.Position();
    POINT a = ToScreen({ pos.x - kUnitRadius, pos.y - kUnitRadius });
    POINT c = ToScreen({ pos.x + kUnitRadius, pos.y + kUnitRadius });
    ::Ellipse(dc, a.x, a.y, c.x, c.y);

    Vec2 dir = Direction(unit.Heading());
    POINT from = ToScreen(pos + dir * kUnitRadius);
    POINT to = ToScreen(pos + dir * kBarrelLength);
    ::MoveToEx(dc, from.x, from.y, nullptr);
    ::LineTo(dc, to.x, to.y);
}

void Renderer::DrawPanel(HDC dc, const RECT& client, const World& world, bool showPlan) const
{
    auto title = MakeFont(Scale(24, dpi_), FW_BOLD);
    auto heading = MakeFont(Scale(17, dpi_), FW_SEMIBOLD);
    auto body = MakeFont(Scale(15, dpi_), FW_NORMAL);
    ::SetBkMode(dc, TRANSPARENT);

    int x = layout_.panelLeft;
    int right = client.right - Scale(12, dpi_);
    int y = layout_.top;

    auto text = [&](const std::wstring& s, HFONT font, COLORREF color, int gapAfter)
    {
        gdi::Select sf(dc, font);
        ::SetTextColor(dc, color);
        RECT rc{ x, y, right, y + Scale(400, dpi_) };
        int h = ::DrawTextW(dc, s.c_str(), -1, &rc, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX);
        y += h + Scale(gapAfter, dpi_);
    };

    auto bars = [&](const Squad& squad, COLORREF color)
    {
        int barW = std::min(right - x, Scale(240, dpi_));
        int barH = Scale(10, dpi_);
        for (const Unit& u : squad)
        {
            FillBox(dc, x, y, x + barW, y + barH, kBarBack);
            int filled = barW * u.Health() / kStartHealth;
            if (filled > 0)
                FillBox(dc, x, y, x + filled, y + barH, color);
            y += barH + Scale(6, dpi_);
        }
        y += Scale(10, dpi_);
    };

    text(L"Tactical AI Simulation", title.get(), kText, 6);
    text(L"Red defends the blinking target, blue tries to capture it. "
         L"Both teams find paths with A* and act on what they can see.", body.get(), kTextDim, 18);

    std::wstring status;
    COLORREF statusColor = kText;
    switch (world.GetPhase())
    {
    case Phase::WaitingForStart: status = L"Press Space to start"; break;
    case Phase::Running:         status = L"Battle in progress"; break;
    case Phase::BlueWon:         status = L"Blue captured the target"; statusColor = kBlue; break;
    case Phase::RedWon:          status = L"Red defended the target"; statusColor = kRed; break;
    }
    text(status, heading.get(), statusColor, 18);

    text(L"Red team", heading.get(), kRed, 6);
    bars(world.red, kRed);
    text(L"Blue team", heading.get(), kBlue, 6);
    bars(world.blue, kBlue);

    // Controls in two columns: key and action.
    const std::wstring plan = std::wstring(showPlan ? L"hide" : L"show") + L" plan (crossings, paths)";
    const std::pair<const wchar_t*, std::wstring> controls[] =
    { { L"Space", L"start" }, { L"R", L"new game" }, { L"P", plan }, { L"Esc", L"exit" } };
    gdi::Select sf(dc, body.get());
    ::SetTextColor(dc, kTextDim);
    int keyWidth = Scale(64, dpi_);
    int lineHeight = Scale(22, dpi_);
    for (const auto& [key, action] : controls)
    {
        RECT k{ x, y, x + keyWidth, y + lineHeight };
        ::DrawTextW(dc, key, -1, &k, DT_LEFT | DT_SINGLELINE | DT_NOPREFIX);
        RECT a{ x + keyWidth, y, right, y + lineHeight };
        ::DrawTextW(dc, action.c_str(), -1, &a, DT_LEFT | DT_SINGLELINE | DT_NOPREFIX);
        y += lineHeight;
    }
}
