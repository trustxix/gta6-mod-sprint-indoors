// Sprint Indoors & Hotel Fast Travel: hotel data, loading SprintIndoorsHotelFastTravel-hotels.ini, spot checks, and the mission check.
// Part of SprintIndoorsHotelFastTravel.cpp: it #includes the .inl parts in order and builds them as one file, so a part can use
// anything from the parts before it.

// ---- Hotel fast travel -------------------------------------------------------------------------
// A "hotel" is any home with a way in at street level and a room somewhere above: a hotel, an apartment, a
// penthouse. Per hotel, SprintIndoorsHotelFastTravel-hotels.ini (or kBuiltInHotels) has
//   entrances (Lobby, Lobby2 ...): just inside each way in from the street, facing in;
//   room spots (Room, Room2 ...): Room just outside the room's door with its back to it, then any other way out
//   of the home (an elevator on another level, a stair door).
// Standing on an entrance, facing in, puts up a prompt that goes to Room (or the floor menu); on a room spot, one
// that goes to the main entrance (Lobby). It stays while the player does.
struct Spot {
    float x = 0, y = 0, z = 0, heading = 0;
};

constexpr int kMaxSpots = 32;  // per side: Lobby ... Lobby32, Room ... Room32 (32: the stairs and floorMenuLobby bit masks)
constexpr int kMaxFloors = 3;  // the floor menu's choices: D-pad Down, Right, Up

struct Hotel {
    char name[48] = {};
    Spot entrances[kMaxSpots];  // entrances[0]: the main entrance, where leaving the room brings you
    int entranceCount = 0;
    Spot exits[kMaxSpots];   // exits[0]: outside the room's door, where going up brings you
    int exitCount = 0;
    float radius = 2.0f;
    bool atEntrance = false, atExit = false;   // where the player was last check
    bool away = false;                      // turned off in SprintIndoorsHotelFastTravel-hotels.ini: no prompts
    int number = 0;                         // 1, 2 ... in kBuiltInHotels order (also its replacement); 0 = player's own
    Spot landing;                           // where going down lands, facing as saved, if not the main entrance
    bool hasLanding = false;
    Spot roomLanding;                       // where going up lands, facing as saved, if not Room
    bool hasRoomLanding = false;
    uint32_t stairs = 0;                    // bit N: room spot N is a stair door
    uint32_t floorMenuLobby = 0;            // bit N: room spot N opens the floor menu, plus the lobby (sky garage)
    uint32_t awaySpots = 0;                 // bit N: room spot N is away from the room (a gym): up = lobby, down = room
    char entranceName[kMaxSpots][40] = {};     // an entrance's own name, shown after the hotel's (e.g. "Parking 1")
    char exitName[kMaxSpots][40] = {};      // a room spot's Developer Mode label (e.g. "PH1 - Stairs (Door)")
    char downLabel[40] = {};                // the room spots' "down" line, if not "Fast travel to lobby"
    bool hasUp = false;                     // room spots also offer "up" (the up key) to UP, labelled UPLABEL
    Spot up;
    char upLabel[40] = {};
    char downName[40] = {}, upName[40] = {};  // what Developer Mode's menu calls the two exits (else a plain name)
    char roomLandingName[40] = {};          // what Developer Mode's menu calls ROOMLANDING (else "Landing going up")
    int floors = 0;                         // >0: going up asks which floor (see BuiltInHotel)
    Spot floor[kMaxFloors];
    char floorName[kMaxFloors][40] = {};
    ULONGLONG offeredUp = 0, offeredDown = 0;  // when each prompt last showed (once per 30 s, e.g. down the stairs)
    ULONGLONG quietUntil = 0;               // no prompt until then (Y pressed for the game's elevator)
};


#include "hotel_table.inl"

const wchar_t kBuiltInSection[] = L"Built-in hotels";

constexpr int kMaxHotels = 64;
Hotel g_hotels[kMaxHotels];
int g_hotelCount = 0;
bool g_hotelsPrimed = false;  // zone states set from where the player is, so loading in on a spot offers nothing

float flatDistance(const Spot& a, const Spot& b) {
    float dx = a.x - b.x, dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

bool atSpot(const Vec3& p, const Spot& s, float radius) {
    float dx = p.x - s.x, dy = p.y - s.y, dz = p.z - s.z;
    return dx * dx + dy * dy <= radius * radius && dz > -2.5f && dz < 2.5f;
}

bool atAny(const Vec3& p, const Spot* spots, int n, float radius) {
    for (int i = 0; i < n; ++i)
        if (atSpot(p, spots[i], radius)) return true;
    return false;
}

// Facing roughly the way the spot was saved (headings are radians): walking in through an entrance, out of the
// room, or up to an elevator, not past or away from it.
constexpr float kFacingTolerance = 1.22f;  // about 70 degrees either way
bool facing(float heading, const Spot& s) {
    constexpr float kTwoPi = 6.28318531f;
    float d = std::fmod(std::fabs(heading - s.heading), kTwoPi);
    if (d > kTwoPi / 2) d = kTwoPi - d;
    return d <= kFacingTolerance;
}

// The spot the player stands on facing the right way, or -1.
int facingSpot(const Vec3& p, float heading, const Spot* spots, int n, float radius) {
    for (int i = 0; i < n; ++i)
        if (atSpot(p, spots[i], radius) && facing(heading, spots[i])) return i;
    return -1;
}

bool parseSpot(const wchar_t* s, Spot& out) {
    Spot v;
    if (swscanf_s(s, L" %f , %f , %f , %f", &v.x, &v.y, &v.z, &v.heading) < 3) return false;
    out = v;
    return true;
}

// KEY, KEY2 ... KEY8 into OUT; returns how many parsed.
int readSpots(const wchar_t* section, const wchar_t* key, Spot* out) {
    int n = 0;
    for (int i = 1; i <= kMaxSpots; ++i) {
        wchar_t k[16], v[128];
        if (i == 1) wcscpy_s(k, key);
        else std::swprintf(k, 16, L"%s%d", key, i);
        GetPrivateProfileStringW(section, k, L"", v, 128, g_hotelsPath);
        if (parseSpot(v, out[n])) n++;
    }
    return n;
}

void copyChoices(Hotel& h, const BuiltInHotel& b) {
    if (b.downLabel) std::snprintf(h.downLabel, sizeof h.downLabel, "%s", b.downLabel);
    h.hasUp = b.hasUp;
    h.up = b.up;
    if (b.upLabel) std::snprintf(h.upLabel, sizeof h.upLabel, "%s", b.upLabel);
    if (b.downName) std::snprintf(h.downName, sizeof h.downName, "%s", b.downName);
    if (b.upName) std::snprintf(h.upName, sizeof h.upName, "%s", b.upName);
    if (b.roomLandingName) std::snprintf(h.roomLandingName, sizeof h.roomLandingName, "%s", b.roomLandingName);
}

// What a room spot's "down" line says.
const char* downAction(const Hotel& h) { return h.downLabel[0] ? h.downLabel : "Fast travel to lobby"; }

void copyFloors(Hotel& h, const BuiltInHotel& b) {
    h.floors = b.floors < 0 ? 0 : b.floors > kMaxFloors ? kMaxFloors : b.floors;
    for (int i = 0; i < h.floors; ++i) {
        h.floor[i] = b.floor[i];
        std::snprintf(h.floorName[i], sizeof h.floorName[i], "%s", b.floorName[i] ? b.floorName[i] : "Floor");
    }
}

// The player's hotel H stands where built-in B is (same room spot, or same main entrance).
bool samePlace(const Hotel& h, const BuiltInHotel& b) {
    if (flatDistance(h.exits[0], b.exits[0]) < 10.f && std::fabs(h.exits[0].z - b.exits[0].z) < 4.f) return true;
    for (int e = 0; e < b.entranceCount; ++e)
        if (flatDistance(h.entrances[0], b.entrances[e]) < 10.f && std::fabs(h.entrances[0].z - b.entrances[e].z) < 4.f) return true;
    return false;
}

bool builtInOff(const char* name) {
    wchar_t key[64], v[16];
    MultiByteToWideChar(CP_UTF8, 0, name, -1, key, 64);
    GetPrivateProfileStringW(kBuiltInSection, key, L"on", v, 16, g_hotelsPath);
    return _wcsicmp(v, L"off") == 0 || _wcsicmp(v, L"false") == 0 || _wcsicmp(v, L"0") == 0;
}

void loadHotels() {
    g_hotelCount = 0;
    g_hotelsPrimed = false;
    static wchar_t names[16384];
    DWORD n = GetPrivateProfileSectionNamesW(names, 16384, g_hotelsPath);
    for (const wchar_t* s = names; n && *s && g_hotelCount < kMaxHotels; s += wcslen(s) + 1) {
        if (_wcsicmp(s, kBuiltInSection) == 0) continue;
        Hotel h;
        h.entranceCount = readSpots(s, L"Lobby", h.entrances);
        h.exitCount = readSpots(s, L"Room", h.exits);
        if (h.entranceCount == 0) continue;
        if (h.exitCount == 0) continue;  // needs a way in and a way out
        wchar_t name[64], v[32];
        GetPrivateProfileStringW(s, L"Name", s, name, 64, g_hotelsPath);
        WideCharToMultiByte(CP_UTF8, 0, name, -1, h.name, sizeof h.name, nullptr, nullptr);
        GetPrivateProfileStringW(s, L"Radius", L"2", v, 32, g_hotelsPath);
        float r = static_cast<float>(_wtof(v));
        h.radius = r < 0.5f ? 0.5f : r > 10.f ? 10.f : r;
        GetPrivateProfileStringW(s, L"LiveHere", L"true", v, 32, g_hotelsPath);
        h.away = _wcsicmp(v, L"false") == 0 || _wcsicmp(v, L"off") == 0 || _wcsicmp(v, L"0") == 0;
        g_hotels[g_hotelCount++] = h;
    }
    int own = g_hotelCount, builtIn = 0;
    int number = 0;
    for (const BuiltInHotel& b : kBuiltInHotels) {
        ++number;
        if (g_hotelCount >= kMaxHotels) continue;
        Hotel h;
        h.away = builtInOff(b.name);  // [Built-in hotels] NAME = off
        h.number = number;
        std::snprintf(h.name, sizeof h.name, "%s", b.name);
        h.exitCount = b.exitCount;
        h.entranceCount = b.entranceCount;
        for (int i = 0; i < b.exitCount; ++i) h.exits[i] = b.exits[i];
        for (int i = 0; i < b.entranceCount; ++i) h.entrances[i] = b.entrances[i];
        h.hasLanding = b.hasLanding;
        h.landing = b.landing;
        h.hasRoomLanding = b.hasRoomLanding;
        h.roomLanding = b.roomLanding;
        h.stairs = b.stairs;
        copyFloors(h, b);
        h.floorMenuLobby = b.floorMenuLobby;
        h.awaySpots = b.awaySpots;
        for (int e = 0; e < kMaxSpots; ++e)
            if (b.entranceName[e]) std::snprintf(h.entranceName[e], sizeof h.entranceName[e], "%s", b.entranceName[e]);
        for (int e = 0; e < kMaxSpots; ++e)
            if (b.exitName[e]) std::snprintf(h.exitName[e], sizeof h.exitName[e], "%s", b.exitName[e]);
        copyChoices(h, b);
        bool replaced = false;
        for (int i = 0; i < own; ++i)
            if (samePlace(g_hotels[i], b)) {
                replaced = true;
                g_hotels[i].number = number;
                if (b.hasLanding && !g_hotels[i].hasLanding) {
                    g_hotels[i].hasLanding = true;
                    g_hotels[i].landing = b.landing;
                }
                if (!g_hotels[i].stairs) g_hotels[i].stairs = b.stairs;
                if (!g_hotels[i].floors) copyFloors(g_hotels[i], b);
                if (!g_hotels[i].floorMenuLobby) g_hotels[i].floorMenuLobby = b.floorMenuLobby;
                if (!g_hotels[i].awaySpots) g_hotels[i].awaySpots = b.awaySpots;
                if (!g_hotels[i].hasUp && !g_hotels[i].downLabel[0]) copyChoices(g_hotels[i], b);
                if (b.hasRoomLanding && !g_hotels[i].hasRoomLanding) {
                    g_hotels[i].hasRoomLanding = true;
                    g_hotels[i].roomLanding = b.roomLanding;
                }
            }
        if (replaced) continue;
        g_hotels[g_hotelCount++] = h;
        builtIn++;
    }
    vlog("%d hotel(s) of your own in SprintIndoorsHotelFastTravel-hotels.ini, %d built in", own, builtIn);
}

// A hotel offers fast travel unless SprintIndoorsHotelFastTravel-hotels.ini turns it off ([Built-in hotels] NAME = off, or LiveHere =
// false in the player's own hotel). The game doesn't say where the player lives, so every hotel works by default.
bool hotelOn(const Hotel& h) { return !h.away; }

// ---- Story missions ----
// No native says "on a mission", so this reads ViceHook's flow controller (flowRun "ctl") every 2 s and takes its
// "busy" field as the sign. That is a first guess: Developer Mode logs the controller line and the active node count
// whenever they change, so a mission can show what really moves.
// The flow call is slow: about a quarter of a second, during which the game stops. So it is never polled: it runs
// only when the player presses to fast travel (the screen fades right after), and the answer is kept for 10 s.
struct Mission {
    bool active = false;
    ULONGLONG readAt = 0;  // 0: read it now
};
Mission g_mission;


void readMission(ULONGLONG now);

// Off during story missions (a jump mid-mission can break it): asked when the player presses to travel.
bool missionBlocksTravel(ULONGLONG now) {
    if (!cfg.offInMissions) return false;
    if (g_mission.readAt == 0 || now - g_mission.readAt > 10000) readMission(now);
    return g_mission.active;
}

void readMission(ULONGLONG now) {
    PerfScope perf(kPerfMission);
    g_mission.readAt = now;
    if (!vh.flowRun) return;
    static char out[4096];
    out[0] = 0;
    vh.flowRun("ctl", out, sizeof out);
    const char* c = std::strstr(out, "controller");
    const char* b = c ? std::strstr(c, "busy ") : nullptr;
    g_mission.active = b && std::atoi(b + 5) != 0;
    if (!cfg.devMode) return;
    static char last[512];
    char cur[512] = {};
    const char* a = std::strstr(out, "active nodes ");
    std::snprintf(cur, sizeof cur, "active nodes %d, %.400s", a ? std::atoi(a + 13) : -1, b ? b : out);
    if (char* nl = std::strpbrk(cur, "\r\n")) *nl = 0;
    if (std::strcmp(cur, last) != 0) {
        vlog("mission check: %s -> %s", cur, g_mission.active ? "on a mission" : "free roam");
        std::snprintf(last, sizeof last, "%s", cur);
    }
}


