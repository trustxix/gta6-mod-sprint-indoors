// Sprint Indoors & Hotel Fast Travel: keeping ViceHook's overlay above the game in borderless fullscreen.
// Part of SprintIndoorsHotelFastTravel.cpp: it #includes the .inl parts in order and builds them as one file, so a part can use
// anything from the parts before it.

// ---- Overlay in borderless fullscreen ----
// ViceHook draws its overlay in a layered window of its own laid over the game's. In borderless fullscreen VODKA
// (and larp) put the game window topmost, which hides that window behind it. While the game has the focus, keep
// ViceHook's overlay window(s) topmost too; give it back (not topmost) when the player alt-tabs away.
struct OverlayFind {
    DWORD pid;
    HMODULE viceHook;
    HWND found[4];
    int count;
};

BOOL CALLBACK findOverlayWindow(HWND w, LPARAM lp) {
    auto* f = reinterpret_cast<OverlayFind*>(lp);
    DWORD pid = 0;
    GetWindowThreadProcessId(w, &pid);
    if (pid != f->pid || f->count >= 4) return TRUE;
    // Only ViceHook's overlay window (its class is "ViceHookOverlay").
    wchar_t cls[64] = {};
    GetClassNameW(w, cls, 64);
    if (wcscmp(cls, L"ViceHookOverlay") != 0) return TRUE;
    f->found[f->count++] = w;
    return TRUE;
}

// Developer Mode, when no overlay window is found: what windows this process has, to see what to look for.
BOOL CALLBACK logProcessWindow(HWND w, LPARAM lp) {
    DWORD pid = 0;
    GetWindowThreadProcessId(w, &pid);
    if (pid != static_cast<DWORD>(lp)) return TRUE;
    wchar_t cls[64] = {};
    GetClassNameW(w, cls, 64);
    char c[64];
    WideCharToMultiByte(CP_UTF8, 0, cls, -1, c, sizeof c, nullptr, nullptr);
    vlog("  window %p class '%s' exstyle 0x%llX visible %d", static_cast<void*>(w), c,
        static_cast<unsigned long long>(GetWindowLongPtrW(w, GWL_EXSTYLE)), IsWindowVisible(w) ? 1 : 0);
    return TRUE;
}

struct OverlayState {
    bool topmost = false;
    ULONGLONG checkAt = 0;
    ULONGLONG findAt = 0;  // when to look for the overlay window(s) again
    bool logged = false;
    HWND found[4] = {};
    int count = 0;
};
OverlayState g_overlay;

// Whether window `w` is below `other` in the z-order (walks up from w).
bool isBelow(HWND w, HWND other) {
    for (HWND above = GetWindow(w, GW_HWNDPREV); above; above = GetWindow(above, GW_HWNDPREV))
        if (above == other) return true;
    return false;
}

// Twice a second while the game has the focus. The overlay windows are looked up once and remembered (again every
// 5 s only while none is found, or when one closes), and the z-order is only touched when an overlay window has
// ended up under the game's: re-asserting it every time makes the desktop compositor redo its work.
void keepOverlayOnTop(ULONGLONG now) {
    if (!vh.drawText || now < g_overlay.checkAt) return;
    if (!cfg.overlayOnTop && !g_overlay.topmost) return;  // off (once given back)
    g_overlay.checkAt = now + 500;
    for (int i = 0; i < g_overlay.count; ++i)
        if (!IsWindow(g_overlay.found[i])) g_overlay.count = 0;  // one closed: look them up again
    if (g_overlay.count == 0) {
        if (now < g_overlay.findAt) return;
        g_overlay.findAt = now + 5000;
        OverlayFind f{GetCurrentProcessId(), nullptr, {}, 0};
        EnumWindows(findOverlayWindow, reinterpret_cast<LPARAM>(&f));
        if (f.count == 0) {
            // The overlay window comes up only once something is drawn: look again later, and say so once.
            static ULONGLONG since = 0;
            if (!since) since = now;
            if (!g_overlay.logged && cfg.devMode && now - since > 60000) {
                g_overlay.logged = true;
                vlog("overlay on top: no ViceHookOverlay window yet; this process's windows:");
                EnumWindows(logProcessWindow, static_cast<LPARAM>(f.pid));
            }
            return;
        }
        for (int i = 0; i < f.count; ++i) g_overlay.found[i] = f.found[i];
        g_overlay.count = f.count;
        g_overlay.topmost = false;  // new windows: check them
        if (!g_overlay.logged) {
            g_overlay.logged = true;
            vlog("overlay on top: %d ViceHook overlay window(s) found", f.count);
        }
    }
    HWND fg = GetForegroundWindow();
    DWORD fgPid = 0;
    if (fg) GetWindowThreadProcessId(fg, &fgPid);
    bool gameFocused = fgPid == GetCurrentProcessId() && cfg.overlayOnTop;
    if (!gameFocused && !g_overlay.topmost) return;
    // Async, so the call never waits on the overlay's own thread.
    const UINT flags = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_ASYNCWINDOWPOS;
    for (int i = 0; i < g_overlay.count; ++i) {
        HWND w = g_overlay.found[i];
        if (gameFocused) {
            bool onTop = (GetWindowLongPtrW(w, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0 && !(fg != w && isBelow(w, fg));
            if (!onTop) SetWindowPos(w, HWND_TOPMOST, 0, 0, 0, 0, flags);
        } else {
            SetWindowPos(w, HWND_NOTOPMOST, 0, 0, 0, 0, flags);
        }
    }
    g_overlay.topmost = gameFocused;
}
