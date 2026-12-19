// Tactical AI Simulation: red defenders against blue attackers on a 2D map.
// Win32 + GDI. The simulation runs on a worker thread at a fixed step;
// the UI thread only handles input and draws a copy of the world.

#include <windows.h>
#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <optional>
#include <random>
#include <thread>
#include "Renderer.h"
#include "World.h"
#include "resource.h"

namespace
{
    constexpr UINT kFrameReady = WM_APP + 1;   // posted by the simulation thread after each step
    const wchar_t  kClassName[] = L"TacticalAISimulationWindow";

    std::uint32_t RandomSeed()
    {
        return std::random_device{}();
    }

    class App
    {
    public:
        App() : world_(RandomSeed()) {}

        void StartSimulation(HWND hwnd)
        {
            hwnd_ = hwnd;
            running_ = true;
            thread_ = std::thread(&App::SimulationLoop, this);
        }

        // Called from WM_DESTROY: the thread is stopped and joined before the
        // window and the world go away.
        void StopSimulation()
        {
            running_ = false;
            if (thread_.joinable())
                thread_.join();
        }

        void OnKey(WPARAM key, HWND hwnd)
        {
            switch (key)
            {
            case VK_SPACE:
            {
                std::lock_guard<std::mutex> lock(mutex_);
                world_.Start();
                break;
            }
            case 'R':
            {
                std::lock_guard<std::mutex> lock(mutex_);
                world_.Reset(RandomSeed());
                break;
            }
            case 'P':
                showPlan_ = !showPlan_;
                break;
            case VK_ESCAPE:
                ::DestroyWindow(hwnd);
                return;
            }
            ::InvalidateRect(hwnd, nullptr, FALSE);
        }

        void OnPaint(HWND hwnd)
        {
            // Copy the world under the lock and draw the copy without holding it,
            // so drawing never blocks the simulation.
            std::optional<sim::World> snapshot;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                snapshot.emplace(world_);
            }

            PAINTSTRUCT ps;
            HDC dc = ::BeginPaint(hwnd, &ps);
            RECT client;
            ::GetClientRect(hwnd, &client);
            renderer_.Paint(dc, client, ::GetDpiForWindow(hwnd), *snapshot, showPlan_);
            ::EndPaint(hwnd, &ps);
        }

    private:
        void SimulationLoop()
        {
            using clock = std::chrono::steady_clock;
            const auto step = std::chrono::milliseconds(sim::kFrameMs);
            auto next = clock::now();
            while (running_)
            {
                {
                    std::lock_guard<std::mutex> lock(mutex_);
                    world_.Step();
                }
                ::PostMessageW(hwnd_, kFrameReady, 0, 0);
                next += step;
                std::this_thread::sleep_until(next);
            }
        }

        sim::World        world_;
        std::mutex        mutex_;    // guards world_
        std::thread       thread_;
        std::atomic<bool> running_{ false };
        HWND              hwnd_ = nullptr;
        Renderer          renderer_; // UI thread only
        bool              showPlan_ = false;
    };

    LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
    {
        auto* app = reinterpret_cast<App*>(::GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        switch (msg)
        {
        case WM_NCCREATE:
        {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            ::SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
            break;
        }
        case WM_CREATE:
            app->StartSimulation(hwnd);
            return 0;
        case kFrameReady:
            ::InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_PAINT:
            app->OnPaint(hwnd);
            return 0;
        case WM_ERASEBKGND:
            return 1;   // the whole client area is painted from the back buffer
        case WM_KEYDOWN:
            app->OnKey(wParam, hwnd);
            return 0;
        case WM_DPICHANGED:
        {
            auto* r = reinterpret_cast<RECT*>(lParam);
            ::SetWindowPos(hwnd, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top,
                           SWP_NOZORDER | SWP_NOACTIVATE);
            return 0;
        }
        case WM_DESTROY:
            if (app)
                app->StopSimulation();
            ::PostQuitMessage(0);
            return 0;
        }
        return ::DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand)
{
    ::SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    WNDCLASSEXW wc{ sizeof(wc) };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.hCursor = ::LoadCursorW(nullptr, IDC_ARROW);
    // Large icon for Alt+Tab and the taskbar, small one for the title bar, each at its own size.
    wc.hIcon = static_cast<HICON>(::LoadImageW(instance, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON,
        ::GetSystemMetrics(SM_CXICON), ::GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR));
    wc.hIconSm = static_cast<HICON>(::LoadImageW(instance, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON,
        ::GetSystemMetrics(SM_CXSMICON), ::GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR));
    wc.lpszClassName = kClassName;
    if (!::RegisterClassExW(&wc))
        return 1;

    auto app = std::make_unique<App>();

    // Window size: about 80% of the screen height, wide enough for the side panel.
    UINT dpi = ::GetDpiForSystem();
    int height = ::GetSystemMetrics(SM_CYSCREEN) * 4 / 5;
    int width = height + MulDiv(360, static_cast<int>(dpi), 96);
    HWND hwnd = ::CreateWindowExW(0, kClassName, L"Tactical AI Simulation", WS_OVERLAPPEDWINDOW,
                                  CW_USEDEFAULT, CW_USEDEFAULT, width, height,
                                  nullptr, nullptr, instance, app.get());
    if (!hwnd)
        return 1;

    ::ShowWindow(hwnd, showCommand);
    ::UpdateWindow(hwnd);

    MSG msg;
    while (::GetMessageW(&msg, nullptr, 0, 0) > 0)
    {
        ::TranslateMessage(&msg);
        ::DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}
