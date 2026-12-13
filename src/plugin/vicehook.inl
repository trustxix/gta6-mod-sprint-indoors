// Sprint Indoors & Hotel Fast Travel: ViceHook's exports (looked up at run time) and the game natives the mod calls.
// Part of SprintIndoorsHotelFastTravel.cpp: it #includes the .inl parts in order and builds them as one file, so a part can use
// anything from the parts before it.

// ---- ViceHook exports --------------------------------------------------------------------------
using ScriptRegisterFn = void (*)(HMODULE, void (*)());
using ScriptUnregisterFn = void (*)(HMODULE);
using ScriptWaitFn = void (*)(DWORD);
using NativeInitFn = void (*)(uint64_t);
using NativePush64Fn = void (*)(uint64_t);
using NativeCallFn = uint64_t* (*)();
using NativeExistsFn = BOOL (*)(uint64_t);
using KeyboardHandler = void (*)(DWORD, WORD, BYTE, BOOL, BOOL, BOOL, BOOL);
using KeyboardRegisterFn = void (*)(KeyboardHandler);
using GetGameVersionFn = uint32_t (*)();
using GetGameBaseFn = void* (*)();
using LogLineFn = void (*)(const char*);
using ShowNotificationFn = void (*)(const char*);
using BlockGameKeyFn = void (*)(int);
using BlockGameInputFn = void (*)(uint32_t);
constexpr uint32_t kBlockPadNav = 2;  // VH_BLOCK_PAD_NAV: the pad's d-pad, A and B, for this frame
using DrawRectFn = void (*)(float, float, float, float, uint32_t);
using DrawTextFn = void (*)(const char*, float, float, float, uint32_t, int);

// ViceHook's merged pad (XInput pads, and SDL 3 pads under larp): XINPUT_GAMEPAD's layout.
#pragma pack(push, 1)
struct VhPad {
    WORD buttons;
    BYTE leftTrigger, rightTrigger;
    SHORT thumbLX, thumbLY, thumbRX, thumbRY;
};
#pragma pack(pop)
using GetPadStateFn = BOOL (*)(VhPad*);
using FlowRunFn = int (*)(const char*, char*, int);

struct ViceHook {
    ScriptRegisterFn scriptRegister = nullptr;
    ScriptUnregisterFn scriptUnregister = nullptr;
    ScriptWaitFn scriptWait = nullptr;
    NativeInitFn nativeInit = nullptr;
    NativePush64Fn nativePush64 = nullptr;
    NativeCallFn nativeCall = nullptr;
    NativeExistsFn nativeExists = nullptr;
    KeyboardRegisterFn keyboardHandlerRegister = nullptr;
    KeyboardRegisterFn keyboardHandlerUnregister = nullptr;
    GetGameVersionFn getGameVersion = nullptr;
    GetGameBaseFn getGameBase = nullptr;
    LogLineFn logLine = nullptr;
    ShowNotificationFn showNotification = nullptr;
    BlockGameKeyFn blockGameKey = nullptr;   // ViceHook 0.7.0+
    BlockGameInputFn blockGameInput = nullptr;
    GetPadStateFn getPadState = nullptr;     // ViceHook 0.6.0+
    DrawRectFn drawRect = nullptr;
    DrawTextFn drawText = nullptr;
    FlowRunFn flowRun = nullptr;             // ViceHook 0.6.0+ (story flow), build 1.0.2.1
} vh;

template <typename T>
bool resolve(HMODULE m, const char* name, T& out) {
    out = reinterpret_cast<T>(GetProcAddress(m, name));
    return out != nullptr;
}

bool loadViceHook() {
    HMODULE m = GetModuleHandleW(L"ViceHook.dll");
    if (!m) return false;
    bool ok = resolve(m, "scriptRegister", vh.scriptRegister) && resolve(m, "scriptUnregister", vh.scriptUnregister) &&
              resolve(m, "scriptWait", vh.scriptWait) && resolve(m, "nativeInit", vh.nativeInit) &&
              resolve(m, "nativePush64", vh.nativePush64) && resolve(m, "nativeCall", vh.nativeCall);
    // Optional: older or newer builds may lack some of these.
    resolve(m, "nativeExists", vh.nativeExists);
    resolve(m, "keyboardHandlerRegister", vh.keyboardHandlerRegister);
    resolve(m, "keyboardHandlerUnregister", vh.keyboardHandlerUnregister);
    resolve(m, "getGameVersion", vh.getGameVersion);
    resolve(m, "getGameBase", vh.getGameBase);
    resolve(m, "logLine", vh.logLine);
    resolve(m, "showNotification", vh.showNotification);
    resolve(m, "blockGameKey", vh.blockGameKey);
    resolve(m, "blockGameInput", vh.blockGameInput);
    resolve(m, "getPadState", vh.getPadState);
    resolve(m, "drawRect", vh.drawRect);
    resolve(m, "drawText", vh.drawText);
    resolve(m, "flowRun", vh.flowRun);
    return ok;
}

void vlog(const char* fmt, ...) {
    if (!vh.logLine) return;
    char line[512];
    int n = std::snprintf(line, sizeof line, "[SprintIndoorsHotelFastTravel] ");
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(line + n, sizeof line - n, fmt, ap);
    va_end(ap);
    vh.logLine(line);
}

void notify(const char* text) {
    if (vh.showNotification) vh.showNotification(text);
}

// ---- Natives (ids from the 1.0.2.1 NativeDB; entities are 16-byte, two cells) ------------------
#pragma pack(push, 1)
struct Ped {
    uint64_t a = 0, b = 0;
    bool valid() const { return a != 0 || b != 0; }
    bool operator==(const Ped& o) const { return a == o.a && b == o.b; }
    bool operator!=(const Ped& o) const { return !(*this == o); }
};
// A Vector3 is two cells: x,y packed in the first, z in the second.
struct Vec3 {
    float x = 0, y = 0, z = 0, w = 0;
};
#pragma pack(pop)
static_assert(sizeof(Ped) == 16 && sizeof(Vec3) == 16, "two cells each");

// Arguments, one or two 64-bit cells each, as the game reads them.
void pushArg(const Ped& p) {
    vh.nativePush64(p.a);
    vh.nativePush64(p.b);
}
void pushArg(const Vec3& v) {
    uint64_t c[2];
    std::memcpy(c, &v, sizeof c);
    vh.nativePush64(c[0]);
    vh.nativePush64(c[1]);
}
void pushArg(float f) {
    uint64_t cell = 0;
    std::memcpy(&cell, &f, sizeof f);
    vh.nativePush64(cell);
}
void pushArg(bool b) { vh.nativePush64(b ? 1 : 0); }
void pushArg(int v) { vh.nativePush64(static_cast<uint64_t>(static_cast<int64_t>(v))); }  // sign-extended
void pushArg(uint32_t v) { vh.nativePush64(v); }                                          // zero-extended

// One native call: native<R>(id, args...) pushes the arguments in order and returns the result as R (void, bool,
// or a value copied from the result cells: int, float, Vec3, Ped). A failed call gives R's default.
template <typename R = void, typename... Args>
R native(uint64_t id, const Args&... args) {
    vh.nativeInit(id);
    (pushArg(args), ...);
    uint64_t* r = vh.nativeCall();
    if constexpr (std::is_void_v<R>) {
        return;
    } else if constexpr (std::is_same_v<R, bool>) {
        return r && (r[0] & 0xFF) != 0;
    } else {
        static_assert(std::is_trivially_copyable_v<R> && sizeof(R) <= 16, "a result of at most two cells");
        R out{};
        if (r) std::memcpy(&out, r, sizeof out);
        return out;
    }
}

constexpr uint64_t N_PLAYER_PED_ID = 0x6471F11FF69D8A77ull;
constexpr uint64_t N_DOES_ENTITY_EXIST = 0xD1F0E9882BD42914ull;
constexpr uint64_t N_GET_INTERIOR_FROM_ENTITY = 0xA89B909E4BE89767ull;
constexpr uint64_t N_GET_PED_CONFIG_FLAG = 0x376D4AEC811ACEE7ull;
constexpr uint64_t N_SET_PED_CONFIG_FLAG = 0x40BE3B9CE6EC01B3ull;
constexpr uint64_t N_SET_PED_MAX_MOVE_BLEND_RATIO = 0xBD882D146BFE0D2Dull;
// For hotel fast travel.
constexpr uint64_t N_GET_ENTITY_COORDS = 0x6C660BB25792A0F9ull;        // (entity, bool alive) -> vector3
constexpr uint64_t N_SET_ENTITY_COORDS = 0xF9F5FD94F97BC258ull;        // (entity, vector3, bool x4, float)
constexpr uint64_t N_GET_ENTITY_HEADING = 0x91D0AAF83DCF226Aull;
constexpr uint64_t N_SET_ENTITY_HEADING = 0xBA3B9AE430D463F9ull;
constexpr uint64_t N_IS_PED_IN_ANY_VEHICLE = 0xE2DA35F466854298ull;    // (entity, bool x3)
constexpr uint64_t N_IS_PED_DEAD_OR_DYING = 0x7736AFC7CCE82124ull;     // (entity, bool)
constexpr uint64_t N_REQUEST_COLLISION_AT_COORD = 0x9D5FCC36F5C8DF0Eull;
constexpr uint64_t N_GET_IS_LOADING_SCREEN_ACTIVE = 0x6F9A64F38E2B40A7ull;

Ped playerPed() { return native<Ped>(N_PLAYER_PED_ID); }
bool entityExists(const Ped& p) { return native<bool>(N_DOES_ENTITY_EXIST, p); }
int interiorOf(const Ped& p) { return native<int>(N_GET_INTERIOR_FROM_ENTITY, p); }
bool getFlag(const Ped& p, int flag) { return native<bool>(N_GET_PED_CONFIG_FLAG, p, static_cast<uint32_t>(flag)); }
void setFlag(const Ped& p, int flag, bool value) { native(N_SET_PED_CONFIG_FLAG, p, static_cast<uint32_t>(flag), value); }
void setMaxMoveBlendRatio(const Ped& p, float ratio) { native(N_SET_PED_MAX_MOVE_BLEND_RATIO, p, ratio); }
Vec3 entityCoords(const Ped& p) { return native<Vec3>(N_GET_ENTITY_COORDS, p, true); }
float entityHeading(const Ped& p) { return native<float>(N_GET_ENTITY_HEADING, p); }
// As ViceMenu teleports: no axis offsets, no area clear, -1 for the last value.
void setEntityCoords(const Ped& p, const Vec3& v) { native(N_SET_ENTITY_COORDS, p, v, false, false, false, false, -1.0f); }
void setEntityHeading(const Ped& p, float h) { native(N_SET_ENTITY_HEADING, p, h); }
void requestCollisionAt(const Vec3& v) { native(N_REQUEST_COLLISION_AT_COORD, v); }
bool inAnyVehicle(const Ped& p) { return native<bool>(N_IS_PED_IN_ANY_VEHICLE, p, false, false, false); }
bool deadOrDying(const Ped& p) { return native<bool>(N_IS_PED_DEAD_OR_DYING, p, true); }
bool loadingScreen() { return native<bool>(N_GET_IS_LOADING_SCREEN_ACTIVE); }

// ---- This frame --------------------------------------------------------------------------------
// The game state every part needs, read once at the top of each script frame (readFrame) and shared.
struct Frame {
    ULONGLONG now = 0;
    bool loading = false;  // a loading screen is up
    Ped ped;               // the player; not valid() until they're in the world
    Vec3 pos{};            // where the player stands, and the way they face (radians)
    float heading = 0.f;
};
Frame g_frame;

// ---- Timing (diagnostic) -----------------------------------------------------------------------
// How long each part of the script takes per frame. Every 10 s the averages, worst cases and call counts go to
// ViceHook.log ("perf: ...") in Developer Mode. "game frame" is the time spent in scriptWait, i.e. the rest of the game's frame.
enum PerfId { kPerfRead, kPerfSettings, kPerfSprint, kPerfHotel, kPerfMission, kPerfOverlay, kPerfWait, kPerfCount };
struct PerfSlot {
    const char* name;
    double total = 0, max = 0;
    int calls = 0;
};
PerfSlot g_perf[kPerfCount] = {{"read"}, {"settings"}, {"sprint"}, {"hotel"}, {"mission"}, {"overlay"}, {"game frame"}};
int g_perfFrames = 0;
ULONGLONG g_perfAt = 0;

double perfNow() {
    static double msPerTick = 0;
    if (msPerTick == 0) {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        msPerTick = 1000.0 / static_cast<double>(f.QuadPart);
    }
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return static_cast<double>(c.QuadPart) * msPerTick;
}

struct PerfScope {
    PerfId id;
    double start;
    explicit PerfScope(PerfId i) : id(i), start(perfNow()) {}
    ~PerfScope() {
        double d = perfNow() - start;
        PerfSlot& s = g_perf[id];
        s.total += d;
        s.calls++;
        if (d > s.max) s.max = d;
    }
    PerfScope(const PerfScope&) = delete;
    PerfScope& operator=(const PerfScope&) = delete;
};

void perfFrameEnd(ULONGLONG now, bool log) {
    ++g_perfFrames;
    if (g_perfAt == 0) g_perfAt = now + 10000;
    if (now < g_perfAt) return;
    char line[700];
    int n = std::snprintf(line, sizeof line, "perf: %d frames in 10 s (%.1f fps)", g_perfFrames, g_perfFrames / 10.0);
    for (auto& s : g_perf) {
        if (s.calls && n > 0 && n < static_cast<int>(sizeof line))
            n += std::snprintf(line + n, sizeof line - n, " | %s avg %.3f max %.2f ms x%d", s.name, s.total / s.calls,
                s.max, s.calls);
        s.total = s.max = 0;
        s.calls = 0;
    }
    if (log) vlog("%s", line);
    g_perfFrames = 0;
    g_perfAt = now + 10000;
}

void readFrame() {
    g_frame.now = GetTickCount64();
    g_frame.loading = loadingScreen();
    Ped p = playerPed();
    g_frame.ped = p.valid() && entityExists(p) ? p : Ped{};
    if (!g_frame.ped.valid()) return;
    g_frame.pos = entityCoords(p);
    g_frame.heading = entityHeading(p);
}


