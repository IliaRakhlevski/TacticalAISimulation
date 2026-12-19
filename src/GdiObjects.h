#pragma once

#include <windows.h>
#include <memory>
#include <type_traits>

// RAII wrappers for GDI objects: every pen, brush, font and bitmap is released
// exactly once, and every SelectObject is undone when the scope ends.

namespace gdi
{
    struct ObjectDeleter
    {
        void operator()(HGDIOBJ h) const { if (h) ::DeleteObject(h); }
    };

    template <typename Handle>
    using Unique = std::unique_ptr<std::remove_pointer_t<Handle>, ObjectDeleter>;

    using Pen    = Unique<HPEN>;
    using Brush  = Unique<HBRUSH>;
    using Font   = Unique<HFONT>;
    using Bitmap = Unique<HBITMAP>;

    inline Pen   MakePen(int width, COLORREF color) { return Pen(::CreatePen(PS_SOLID, width, color)); }
    inline Brush MakeBrush(COLORREF color)          { return Brush(::CreateSolidBrush(color)); }

    // Selects an object into a DC and restores the previous one on scope exit.
    class Select
    {
    public:
        Select(HDC dc, HGDIOBJ obj) : dc_(dc), old_(::SelectObject(dc, obj)) {}
        ~Select() { ::SelectObject(dc_, old_); }
        Select(const Select&) = delete;
        Select& operator=(const Select&) = delete;

    private:
        HDC dc_;
        HGDIOBJ old_;
    };

    // Off-screen bitmap the frame is drawn into before it is copied to the window
    // in one BitBlt, so the picture does not flicker.
    class BackBuffer
    {
    public:
        BackBuffer() = default;
        ~BackBuffer() { Release(); }
        BackBuffer(const BackBuffer&) = delete;
        BackBuffer& operator=(const BackBuffer&) = delete;

        // Returns a memory DC of at least the given size.
        HDC Prepare(HDC windowDC, int width, int height)
        {
            if (!dc_ || width != width_ || height != height_)
            {
                Release();
                dc_ = ::CreateCompatibleDC(windowDC);
                bitmap_.reset(::CreateCompatibleBitmap(windowDC, width, height));
                oldBitmap_ = ::SelectObject(dc_, bitmap_.get());
                width_ = width;
                height_ = height;
            }
            return dc_;
        }

    private:
        void Release()
        {
            if (dc_)
            {
                ::SelectObject(dc_, oldBitmap_);
                ::DeleteDC(dc_);
                dc_ = nullptr;
            }
            bitmap_.reset();
        }

        HDC     dc_ = nullptr;
        Bitmap  bitmap_;
        HGDIOBJ oldBitmap_ = nullptr;
        int     width_ = 0;
        int     height_ = 0;
    };
}
