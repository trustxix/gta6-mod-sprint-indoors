// Sprint Indoors & Hotel Fast Travel: SprintIndoorsHotelFastTravel.ini settings, and the script's keyboard input.
// Part of SprintIndoorsHotelFastTravel.cpp: it #includes the .inl parts in order and builds them as one file, so a part can use
// anything from the parts before it.

// Pad buttons: XINPUT_GAMEPAD_* bits, and two more for the triggers (analog in the pad state).
namespace Pad {
constexpr uint32_t Up = 0x0001, Down = 0x0002, Left = 0x0004, Right = 0x0008;
constexpr uint32_t DPad = Up | Down | Left | Right;
constexpr uint32_t Menu = 0x0010, View = 0x0020, L3 = 0x0040, R3 = 0x0080;
constexpr uint32_t LB = 0x0100, RB = 0x0200;
constexpr uint32_t A = 0x1000, B = 0x2000, X = 0x4000, Y = 0x8000;
constexpr uint32_t LT = 0x10000, RT = 0x20000;
}  // namespace Pad

// ---- Settings ----------------------------------------------------------------------------------
struct Settings {
    bool enabled = true;
    bool sprintIndoors = true;   // PCF_CanSprintInInterior on
    bool runInShops = true;      // PCF_EnableShopSpeedRestrictions off
    int toggleKey = 0;           // virtual-key code; 0 = no hotkey
    bool notifications = true;
    bool loadHint = true;        // LoadHint: after loading in, a notification on how to open the settings
    bool fastTravel = true;      // hotel lobby <-> room fast travel
    bool offInMissions = true;   // OffDuringMissions: no fast travel prompts while a story mission is running
    int fastTravelKey = 'J';     // virtual-key code; 0 = none (in Developer Mode Ctrl+key notes the spot)
    uint32_t padButton = 0;      // a kPad* bit below; 0 = none
    int upKey = 'K';             // FastTravelUpKey: at a two-way spot, goes to the room (the fast travel key: lobby)
    uint32_t upButton = Pad::Up;  // FastTravelUpButton: the same on the pad (D-pad Up)
    int menuKey = 'F';           // SettingsKey: Ctrl + this opens the settings menu
    uint32_t menuChord = Pad::RB | Pad::R3;  // SettingsButtons: two pad buttons held together do the same; 0 = none
    int devMenuKey = VK_F1;      // DevMenuKey: Developer Mode's hotel spot menu (list and teleport)
    bool devInfoPanel = true;    // DevInfoPanel: Developer Mode's panel on the left (where you stand, the nearest spot)
    bool devMode = false;        // DeveloperMode: spot labels on screen, Ctrl + fast travel key notes the spot
    bool overlayOnTop = true;    // OverlayOnTop: keep ViceHook's overlay above the game in borderless fullscreen
    bool cardPrompt = false;     // PromptStyle: minimal (default: text with a light shadow) or card (a panel)
    int travelFade = 2;          // TravelFade: 0 off, 1 the mod's own (overlay), 2 the game's screen fade
    int gameFadeOut[7] = {500, 0, 0, 0, 0, 0, 0};  // GameFadeOut: INITIATE_SCREEN_FADE_OUT's settings after the id
    int gameFadeIn[2] = {500, 0};                  // GameFadeIn: REVOKE_SCREEN_FADE_OUT's settings after the id
} cfg;

#define kModName "Sprint Indoors & Hotel Fast Travel"  // shown in game (a macro: it's glued to other literals)
const wchar_t kSection[] = L"SprintIndoorsHotelFastTravel";  // the settings' [section] in the ini
wchar_t g_iniPath[MAX_PATH] = {};
wchar_t g_hotelsPath[MAX_PATH] = {};
wchar_t g_notesPath[MAX_PATH] = {};  // SprintIndoorsHotelFastTravel-notes.txt: spots noted in Developer Mode

struct PadName { const wchar_t* name; uint32_t bit; int vk; const char* label; };
// vk: the VK_GAMEPAD_* code ViceHook passes to keyboard handlers for the button.
const PadName kPadNames[] = {
    {L"A", Pad::A, 0xC3, "A"},          {L"B", Pad::B, 0xC4, "B"},         {L"X", Pad::X, 0xC5, "X"},
    {L"Y", Pad::Y, 0xC6, "Y"},          {L"RB", Pad::RB, 0xC7, "RB"},       {L"LB", Pad::LB, 0xC8, "LB"},
    {L"LT", Pad::LT, 0xC9, "LT"},        {L"RT", Pad::RT, 0xCA, "RT"},       {L"DPAD_UP", Pad::Up, 0xCB, "D-pad Up"},
    {L"DPAD_DOWN", Pad::Down, 0xCC, "D-pad Down"}, {L"DPAD_LEFT", Pad::Left, 0xCD, "D-pad Left"},
    {L"DPAD_RIGHT", Pad::Right, 0xCE, "D-pad Right"}, {L"START", Pad::Menu, 0xCF, "Menu"}, {L"MENU", Pad::Menu, 0xCF, "Menu"},
    {L"BACK", Pad::View, 0xD0, "View"},    {L"VIEW", Pad::View, 0xD0, "View"},   {L"LS", Pad::L3, 0xD1, "L3"},
    {L"RS", Pad::R3, 0xD2, "R3"},
};

const PadName* padByBit(uint32_t bit) {
    for (const PadName& p : kPadNames)
        if (p.bit == bit) return &p;
    return nullptr;
}

uint32_t parsePad(const wchar_t* s) {
    for (const PadName& p : kPadNames)
        if (_wcsicmp(s, p.name) == 0) return p.bit;
    return 0;
}

// "RB+RS": two pad buttons held together, or none (0). False when S is neither.
bool parseChord(const wchar_t* s, uint32_t* out) {
    if (_wcsicmp(s, L"none") == 0 || _wcsicmp(s, L"off") == 0) {
        *out = 0;
        return true;
    }
    wchar_t buf[48];
    wcsncpy_s(buf, s, _TRUNCATE);
    uint32_t bits = 0;
    int n = 0;
    wchar_t* next = nullptr;
    for (wchar_t* t = wcstok_s(buf, L"+ \t", &next); t; t = wcstok_s(nullptr, L"+ \t", &next), ++n) {
        uint32_t b = parsePad(t);
        if (!b || (bits & b)) return false;
        bits |= b;
    }
    if (n != 2) return false;
    *out = bits;
    return true;
}

int parseKey(const wchar_t* s) {
    if (!s || !*s) return 0;
    if (_wcsicmp(s, L"none") == 0 || _wcsicmp(s, L"off") == 0) return 0;
    if ((s[0] == L'F' || s[0] == L'f') && s[1] >= L'1' && s[1] <= L'9') {
        int n = _wtoi(s + 1);
        if (n >= 1 && n <= 24) return VK_F1 + n - 1;
    }
    if (_wcsnicmp(s, L"NUMPAD", 6) == 0 && s[6] >= L'0' && s[6] <= L'9' && !s[7]) return VK_NUMPAD0 + (s[6] - L'0');
    struct Named { const wchar_t* name; int vk; };
    static const Named names[] = {
        {L"INSERT", VK_INSERT}, {L"DELETE", VK_DELETE}, {L"HOME", VK_HOME},         {L"END", VK_END},
        {L"PAGEUP", VK_PRIOR},  {L"PAGEDOWN", VK_NEXT}, {L"PAUSE", VK_PAUSE},       {L"SCROLLLOCK", VK_SCROLL},
        {L"MULTIPLY", VK_MULTIPLY}, {L"ADD", VK_ADD},   {L"SUBTRACT", VK_SUBTRACT}, {L"DIVIDE", VK_DIVIDE},
        {L"DECIMAL", VK_DECIMAL},
    };
    for (const Named& n : names)
        if (_wcsicmp(s, n.name) == 0) return n.vk;
    if (!s[1] && ((s[0] >= L'A' && s[0] <= L'Z') || (s[0] >= L'0' && s[0] <= L'9'))) return s[0];
    if (!s[1] && s[0] >= L'a' && s[0] <= L'z') return s[0] - L'a' + L'A';
    if (s[0] == L'0' && (s[1] == L'x' || s[1] == L'X')) return static_cast<int>(wcstol(s + 2, nullptr, 16)) & 0xFF;
    return 0;
}

bool readBool(const wchar_t* key, bool def) {
    wchar_t buf[16];
    GetPrivateProfileStringW(kSection, key, def ? L"true" : L"false", buf, 16, g_iniPath);
    return _wcsicmp(buf, L"true") == 0 || _wcsicmp(buf, L"1") == 0 || _wcsicmp(buf, L"yes") == 0 ||
           _wcsicmp(buf, L"on") == 0;
}

void loadSettings() {
    cfg.enabled = readBool(L"Enabled", true);
    cfg.sprintIndoors = readBool(L"SprintIndoors", true);
    cfg.runInShops = readBool(L"RunInShops", true);
    cfg.notifications = readBool(L"Notifications", true);
    cfg.loadHint = readBool(L"LoadHint", true);
    wchar_t key[32];
    GetPrivateProfileStringW(kSection, L"ToggleKey", L"none", key, 32, g_iniPath);
    cfg.toggleKey = parseKey(key);
    cfg.fastTravel = readBool(L"FastTravel", true);
    cfg.offInMissions = readBool(L"OffDuringMissions", true);
    GetPrivateProfileStringW(kSection, L"FastTravelKey", L"J", key, 32, g_iniPath);
    cfg.fastTravelKey = parseKey(key);
    GetPrivateProfileStringW(kSection, L"FastTravelButton", L"DPAD_DOWN", key, 32, g_iniPath);
    cfg.padButton = parsePad(key);
    GetPrivateProfileStringW(kSection, L"FastTravelUpKey", L"K", key, 32, g_iniPath);
    cfg.upKey = parseKey(key);
    GetPrivateProfileStringW(kSection, L"FastTravelUpButton", L"DPAD_UP", key, 32, g_iniPath);
    cfg.upButton = parsePad(key);
    GetPrivateProfileStringW(kSection, L"SettingsKey", L"F", key, 32, g_iniPath);
    cfg.menuKey = parseKey(key);
    if (!cfg.menuKey) cfg.menuKey = 'F';  // never none: the menu must stay reachable
    GetPrivateProfileStringW(kSection, L"SettingsButtons", L"RB+RS", key, 32, g_iniPath);
    if (!parseChord(key, &cfg.menuChord)) cfg.menuChord = Pad::RB | Pad::R3;
    cfg.devMode = readBool(L"DeveloperMode", false);
    GetPrivateProfileStringW(kSection, L"DevMenuKey", L"F1", key, 32, g_iniPath);
    cfg.devMenuKey = parseKey(key);
    cfg.devInfoPanel = readBool(L"DevInfoPanel", true);
    cfg.overlayOnTop = readBool(L"OverlayOnTop", true);
    GetPrivateProfileStringW(kSection, L"PromptStyle", L"minimal", key, 32, g_iniPath);
    cfg.cardPrompt = _wcsicmp(key, L"card") == 0;
    GetPrivateProfileStringW(kSection, L"TravelFade", L"game", key, 32, g_iniPath);
    cfg.travelFade = _wcsicmp(key, L"off") == 0 || _wcsicmp(key, L"none") == 0 ? 0 : _wcsicmp(key, L"overlay") == 0 ? 1 : 2;
    wchar_t list[128];
    GetPrivateProfileStringW(kSection, L"GameFadeOut", L"", list, 128, g_iniPath);
    int* o = cfg.gameFadeOut;
    if (list[0]) swscanf_s(list, L" %i , %i , %i , %i , %i , %i , %i", &o[0], &o[1], &o[2], &o[3], &o[4], &o[5], &o[6]);
    GetPrivateProfileStringW(kSection, L"GameFadeIn", L"", list, 128, g_iniPath);
    if (list[0]) swscanf_s(list, L" %i , %i", &cfg.gameFadeIn[0], &cfg.gameFadeIn[1]);
}

// ---- Script ------------------------------------------------------------------------------------
HMODULE g_module = nullptr;
HANDLE g_instance = nullptr;  // held while this copy is the one that runs
int g_flagCanSprint = -1;
int g_flagShopSpeed = -1;

// Shared with the keyboard handler (ViceHook's input thread): it sets these, the script takes them with
// InterlockedExchange, so each press is handled once.
struct Input {
    volatile LONG togglePending = 0;    // the on/off hotkey went down
    volatile LONG travelPressed = 0;    // the fast travel key or button went down
    volatile LONG travelUpPressed = 0;  // the "up" key or button went down (a two-way spot: to the room)
    volatile LONG noteSpotPending = 0;  // Ctrl + fast travel key (Developer Mode)
    volatile LONG menuKey = 0;          // a floor menu key went down (arrows, 1-4, Backspace); read only while it's up
    volatile LONG devMenuToggle = 0;    // the Developer Mode menu key went down
    volatile LONG devNavKey = 0;        // a key for the Developer Mode menu (arrows repeat while held)
    volatile LONG devMenuOpen = 0;      // the Developer Mode menu is up
    volatile LONG settingsToggle = 0;   // Ctrl + the settings key (F) went down: open or close the settings menu
    volatile LONG settingsOpen = 0;     // the settings menu is up
    volatile LONG setNavKey = 0;        // a key for the settings menu (Up / Down repeat while held)
    volatile LONG setCapturing = 0;     // the settings menu waits for a key to bind
    volatile LONG setCaptured = 0;      // the key pressed while capturing
    // Which the player used last, keyboard or pad: the prompt shows only that one's control (both until either is used).
    ULONGLONG lastKeyboardAt = 0, lastPadAt = 0;
};
Input g_input;

void onKey(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL wasDownBefore, BOOL isUpNow) {
    int k = static_cast<int>(key);
    bool padKey = k >= 0xC3 && k <= 0xDA;  // VK_GAMEPAD_A ... : ViceHook passes pad buttons here too
    (padKey ? g_input.lastPadAt : g_input.lastKeyboardAt) = GetTickCount64();
    // The settings menu (Ctrl + F): while it waits for a key to bind, the next key is that, and nothing else.
    if (!padKey && g_input.settingsOpen && g_input.setCapturing && !wasDownBefore && !isUpNow) {
        if (k != VK_CONTROL && k != VK_LCONTROL && k != VK_RCONTROL && k != VK_SHIFT && k != VK_LSHIFT &&
            k != VK_RSHIFT && k != VK_MENU && k != VK_LMENU && k != VK_RMENU) {
            InterlockedExchange(&g_input.setCaptured, k);
            InterlockedExchange(&g_input.setCapturing, 0);
        }
        return;
    }
    if (!padKey && !isUpNow && !wasDownBefore && k == cfg.menuKey && (GetAsyncKeyState(VK_CONTROL) & 0x8000))
        InterlockedExchange(&g_input.settingsToggle, 1);
    if (!padKey && !isUpNow && g_input.settingsOpen) {
        bool repeatable = k == VK_UP || k == VK_DOWN;
        bool once = k == VK_LEFT || k == VK_RIGHT || k == VK_RETURN || k == VK_ESCAPE || k == VK_BACK || k == VK_DELETE;
        if (repeatable || (once && !wasDownBefore)) InterlockedExchange(&g_input.setNavKey, k);
    }
    // The Developer Mode menu: Up / Down / Page Up / Page Down repeat while held.
    if (!isUpNow && g_input.devMenuOpen && (k == VK_UP || k == VK_DOWN || k == VK_PRIOR || k == VK_NEXT))
        InterlockedExchange(&g_input.devNavKey, k);
    if (wasDownBefore || isUpNow) return;
    if (g_input.devMenuOpen && (k == VK_RETURN || k == VK_HOME || k == VK_END))
        InterlockedExchange(&g_input.devNavKey, k);
    if (cfg.devMode && cfg.devMenuKey && k == cfg.devMenuKey) InterlockedExchange(&g_input.devMenuToggle, 1);
    if (cfg.toggleKey && k == cfg.toggleKey) InterlockedExchange(&g_input.togglePending, 1);
    if (k == VK_DOWN || k == VK_RIGHT || k == VK_UP || k == VK_LEFT || k == '1' || k == '2' || k == '3' || k == '4' || k == VK_BACK)
        InterlockedExchange(&g_input.menuKey, k);
    if (cfg.fastTravelKey && k == cfg.fastTravelKey) {
        bool ctrl = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
        if (ctrl) InterlockedExchange(&g_input.noteSpotPending, 1);
        else InterlockedExchange(&g_input.travelPressed, 1);
    }
    if (cfg.padButton) {
        const PadName* pad = padByBit(cfg.padButton);
        if (pad && k == pad->vk) InterlockedExchange(&g_input.travelPressed, 1);
    }
    if (cfg.upKey && k == cfg.upKey) InterlockedExchange(&g_input.travelUpPressed, 1);
    if (cfg.upButton) {
        const PadName* pad = padByBit(cfg.upButton);
        if (pad && k == pad->vk) InterlockedExchange(&g_input.travelUpPressed, 1);
    }
}


