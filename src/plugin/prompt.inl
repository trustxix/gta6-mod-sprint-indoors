// Sprint Indoors & Hotel Fast Travel: the fast travel prompt, the screen fade, the trip itself, and the floor menu.
// Part of SprintIndoorsHotelFastTravel.cpp: it #includes the .inl parts in order and builds them as one file, so a part can use
// anything from the parts before it.

// ---- Prompt and travel ----
// The offer on screen: which hotel, and whether it goes to the room (else the main entrance).
void spotLabel(int hotel, bool room, int index, char* out, size_t cap);  // Developer Mode, below

// ---- Fade for fast travel ----
// The game's screen fade (1.0.2.1). Read from the native handlers: INITIATE_SCREEN_FADE_OUT takes a requester id and
// seven settings (ints, the sixth a bool), REVOKE_SCREEN_FADE_OUT the same id and two (the first and last of those
// seven). What each setting does is a guess (the first looks like the time in ms), so they come from the ini.
constexpr uint64_t N_INITIATE_SCREEN_FADE_OUT = 0xF9D89F596FC8A650ull;
constexpr uint64_t N_REVOKE_SCREEN_FADE_OUT = 0x4CEEDCC24AA10604ull;
constexpr uint64_t N_IS_SCREEN_FADED_OUT = 0x20D007B80AB8D37Full;
constexpr uint64_t N_IS_SCREEN_FADING_OUT = 0x184772FFFD0C6410ull;
constexpr uint32_t kFadeRequester = joaatLiteral("SprintIndoorsHotelFastTravel");

void gameFadeOut() {
    const int* v = cfg.gameFadeOut;
    native(N_INITIATE_SCREEN_FADE_OUT, static_cast<int>(kFadeRequester), v[0], v[1], v[2], v[3], v[4], v[5], v[6]);
}

void gameFadeIn() { native(N_REVOKE_SCREEN_FADE_OUT, static_cast<int>(kFadeRequester), cfg.gameFadeIn[0], cfg.gameFadeIn[1]); }

bool screenFadedOut() { return native<bool>(N_IS_SCREEN_FADED_OUT); }

bool screenFadingOut() { return native<bool>(N_IS_SCREEN_FADING_OUT); }

// Checked against the handlers: the camera cut takes two floats (heading, pitch relative to the player), the freeze
// an entity and a bool.
constexpr uint64_t N_CUT_GAMEPLAY_CAM_TO_RELATIVE_HEADING_AND_PITCH = 0x19A22EB794602C16ull;
constexpr uint64_t N_FREEZE_ENTITY_POSITION = 0x294E68AB82610485ull;

// The camera straight behind the player, at once (no swing round after a move).
void cameraBehind() { native(N_CUT_GAMEPLAY_CAM_TO_RELATIVE_HEADING_AND_PITCH, 0.f, 0.f); }

void freezePlayer(const Ped& p, bool frozen) { native(N_FREEZE_ENTITY_POSITION, p, frozen); }

void drawBlack(float alpha) {
    if (!vh.drawRect) return;
    alpha = alpha < 0 ? 0 : alpha > 1 ? 1 : alpha;
    vh.drawRect(0.f, 0.f, 1.f, 1.f, static_cast<uint32_t>(alpha * 255.f + 0.5f));  // black, 0xRRGGBBAA
}

// A trip: fade out, move, wait for the floor to load, fade in.
struct Trip {
    int phase = 0;              // 0 none, 1 fading out, 2 moved (holding black), 3 fading in
    ULONGLONG at = 0;           // when this phase began
    bool game = false;          // the game's fade is doing it (else the overlay)
    bool gameSeen = false;      // the game reported the screen fading or faded
    ULONGLONG overlayFrom = 0;  // when the overlay fade out began
    bool revokedAgain = false;
    bool frozen = false;        // the player is held still (from the move to the fade in)
} g_trip;

constexpr ULONGLONG kOverlayFadeMs = 350, kHoldMs = 2600, kSettleMs = 1000;

// The prompt stays up while the player stands on its spot facing the saved way; stepping off (or turning away) fades
// it out over this long, and the key works until it has gone.
constexpr ULONGLONG kPromptHoldMs = 500;
constexpr float kFadeOutMs = 500.f;  // every prompt and the floor menu fade out over this long
constexpr float kPromptScale = 1.3f;  // the prompt and floor menu text size (1 = the first look)
constexpr ULONGLONG kElevatorQuietMs = 20000;  // after Y (the game's elevator) near a hotel's spot, no prompt for this long

struct Offer {
    int hotel = -1;
    bool toRoom = false;
    int spot = 0;  // the spot that put it up: an entrance if toRoom, else a room spot (Developer Mode shows it)
    ULONGLONG shownAt = 0, until = 0;  // on screen from shownAt to until (pushed on while on the spot)
    bool picking = false;  // the floor menu is up (a hotel with floors, after the fast travel key at an entrance)
    int floor = -1;        // the floor picked: travel goes to hotel.floor[floor]
    bool closing = false;  // fading out (Y pressed, menu cancelled): drawn, but takes no input
    bool floorMenuLobby = false;   // a floor-menu room spot (sky garage): the key opens the floor menu, with the lobby on Left
    bool toUp = false;     // the up key at a room spot of a hotel with an "up" choice: travel goes to hotel.up
    bool away = false;     // a room spot away from the room (awaySpots, a gym): up key = lobby, fast travel key = room
} g_offer;

// Room spot SPOT of H is away from the room (awaySpots).
bool awaySpot(const Hotel& h, int spot) { return spot >= 0 && spot < 32 && (h.awaySpots >> spot & 1u); }

// Fade the prompt (or floor menu) out from where it is, taking no more input.
void closeOffer(ULONGLONG now) {
    if (g_offer.hotel < 0 || g_offer.closing) return;
    g_offer.closing = true;
    ULONGLONG end = now + static_cast<ULONGLONG>(kFadeOutMs);
    if (g_offer.until > end || g_offer.until < now) g_offer.until = end;
}

constexpr ULONGLONG kFloorMenuMs = 8000;  // the floor menu's time left, topped up while the player stays by the door

uint32_t g_lastPad = 0;

void keyLabel(int vk, char* out, size_t cap) {
    if (vk >= 'A' && vk <= 'Z') std::snprintf(out, cap, "%c", vk);
    else if (vk >= '0' && vk <= '9') std::snprintf(out, cap, "%c", vk);
    else if (vk >= VK_F1 && vk <= VK_F24) std::snprintf(out, cap, "F%d", vk - VK_F1 + 1);
    else if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) std::snprintf(out, cap, "Num %d", vk - VK_NUMPAD0);
    else std::snprintf(out, cap, "your fast travel key");
}

// The pad buttons down now, from ViceHook's merged pads (XInput and larp's SDL 3 pads).
uint32_t padButtons() {
    VhPad pad = {};
    if (!vh.getPadState || !vh.getPadState(&pad)) return 0;
    uint32_t b = pad.buttons;
    if (pad.leftTrigger > 128) b |= Pad::LT;
    if (pad.rightTrigger > 128) b |= Pad::RT;
    // Any button, a trigger or a stick off centre counts as using the pad.
    auto off = [](SHORT v) { return v > 12000 || v < -12000; };
    if (b || pad.leftTrigger > 60 || pad.rightTrigger > 60 || off(pad.thumbLX) || off(pad.thumbLY) || off(pad.thumbRX) ||
        off(pad.thumbRY))
        g_input.lastPadAt = GetTickCount64();
    return b;
}

// The controls to show: the device used last; both until the player has used either.
void shownControls(bool& key, bool& pad) {
    key = cfg.fastTravelKey != 0;
    pad = cfg.padButton != 0;
    if (!key || !pad) return;
    if (g_input.lastPadAt > g_input.lastKeyboardAt) key = false;
    else if (g_input.lastKeyboardAt > g_input.lastPadAt) pad = false;
}

// The prompt's title: just the hotel's name. Entrance names (Parking 1 ...) are for Developer Mode's menu and panel.
const char* offerTitle(char* buf, size_t cap) {
    std::snprintf(buf, cap, "%s", g_hotels[g_offer.hotel].name);
    return buf;
}

void promptText(char* out, size_t cap) {
    bool showKey, showPad;
    shownControls(showKey, showPad);
    char key[32] = {};
    if (showKey) keyLabel(cfg.fastTravelKey, key, sizeof key);
    const PadName* pad = showPad ? padByBit(cfg.padButton) : nullptr;
    const char* where = g_offer.floorMenuLobby ? "Fast travel"
                        : g_offer.toRoom || g_offer.away ? "Fast travel to room"
                                                         : downAction(g_hotels[g_offer.hotel]);
    char nameBuf[80];
    const char* name = offerTitle(nameBuf, sizeof nameBuf);
    if (showKey && pad) std::snprintf(out, cap, "%s~n~[%s] / [%s] %s", name, key, pad->label, where);
    else if (showKey) std::snprintf(out, cap, "%s~n~[%s] %s", name, key, where);
    else if (pad) std::snprintf(out, cap, "%s~n~[%s] %s", name, pad->label, where);
    else std::snprintf(out, cap, "%s: set FastTravelKey or FastTravelButton", name);
}

// The prompt: a small card at the right edge, a little below the middle (clear of the minimap, the subtitles and the
// top-right HUD). Hotel name on top; key caps and what they do below. No timer bar: it stays while the player is on the spot.
// It slides in and fades in, and fades out over its last half second.
constexpr float kAspect = 16.f / 9.f;  // overlay x is a fraction of the width, sizes of the height

// Rough width of TEXT at text height SIZE, as a fraction of the window width.
float textWidth(const char* text, float size) { return static_cast<float>(std::strlen(text)) * size * 0.52f / kAspect; }

uint32_t withAlpha(uint32_t rgb, float alpha) {
    int a = static_cast<int>(alpha * 255.f + 0.5f);
    a = a < 0 ? 0 : a > 255 ? 255 : a;
    return (rgb << 8) | static_cast<uint32_t>(a);
}

// A key cap: a lighter box with the key's name in it. Returns its width.
float drawKeyCap(const char* label, float x, float y, float h, float fade) {
    const float size = h * 0.62f;
    float w = textWidth(label, size) + 0.010f;
    if (w < h / kAspect) w = h / kAspect;  // at least square
    vh.drawRect(x, y, w, h, withAlpha(0x2A3441u, 0.95f * fade));
    vh.drawRect(x, y + h - 0.0022f, w, 0.0022f, withAlpha(0x1B232Du, fade));  // a key's bottom edge
    vh.drawText(label, x + w / 2, y + (h - size) / 2 - 0.001f, size, withAlpha(0xE6EDF3u, fade), 1);
    return w;
}

// A D-pad drawn as a small cross, the pressed arm lit. Returns its width, or 0 when BIT isn't a D-pad direction.
float drawDpadIcon(uint32_t bit, float x, float y, float s, float fade) {
    int dir = bit == Pad::Up ? 0 : bit == Pad::Down ? 1 : bit == Pad::Left ? 2 : bit == Pad::Right ? 3 : -1;  // up down left right
    if (dir < 0) return 0.f;
    float w = s / kAspect, th = s * 0.36f, tw = th / kAspect;
    float cx = x + (w - tw) / 2, cy = y + (s - th) / 2;
    uint32_t dim = withAlpha(0xFFFFFFu, 0.30f * fade), lit = withAlpha(0xFFFFFFu, 0.95f * fade);
    vh.drawRect(cx, y, tw, s, dim);   // up-down bar
    vh.drawRect(x, cy, w, th, dim);   // left-right bar
    float arm = (s - th) / 2, armW = (w - tw) / 2;
    if (dir == 0) vh.drawRect(cx, y, tw, arm, lit);
    if (dir == 1) vh.drawRect(cx, y + s - arm, tw, arm, lit);
    if (dir == 2) vh.drawRect(x, cy, armW, th, lit);
    if (dir == 3) vh.drawRect(x + w - armW, cy, armW, th, lit);
    return w;
}

// Text with a soft shadow under it, readable over any background without a panel.
void shadowText(const char* text, float x, float y, float size, uint32_t rgb, float alpha) {
    vh.drawText(text, x + 0.0009f, y + 0.0016f, size, withAlpha(0x000000u, 0.55f * alpha), 0);
    vh.drawText(text, x, y, size, withAlpha(rgb, alpha), 0);
}

// The minimal prompt: no panel, just the hotel's name small and soft, and under it a small see-through key cap and
// what it does, low on the right. Fades in and out; nothing counts down.
void drawPromptMinimal(ULONGLONG now) {
    float shown = static_cast<float>(now - g_offer.shownAt), left = static_cast<float>(g_offer.until - now);
    float in = shown / 300.f, out = left / kFadeOutMs;
    in = in > 1.f ? 1.f : in;
    out = out > 1.f ? 1.f : out;
    float fade = in * out;
    float rise = (1.f - in) * (1.f - in) * 0.008f;  // drifts up a touch as it appears

    bool showKey, showPad;
    shownControls(showKey, showPad);
    // One line, or two at a two-way spot: [up] Fast travel to room over [down] Fast travel to lobby.
    struct Line {
        char key[32];
        const PadName* pad;
        const char* action;
    } lines[2] = {};
    int n = 0;
    auto addLine = [&](int vk, uint32_t button, const char* action) {
        Line& l = lines[n++];
        if (showKey && vk) keyLabel(vk, l.key, sizeof l.key);
        l.pad = showPad && button ? padByBit(button) : nullptr;
        l.action = !l.key[0] && !l.pad ? "Set a fast travel key in Settings" : action;
    };
    const Hotel& oh = g_hotels[g_offer.hotel];
    if (g_offer.floorMenuLobby) {
        addLine(cfg.fastTravelKey, cfg.padButton, "Fast travel");  // opens the floor menu, with the lobby on Left
    } else if (g_offer.away) {
        addLine(cfg.upKey, cfg.upButton, downAction(oh));                   // up: the lobby
        addLine(cfg.fastTravelKey, cfg.padButton, "Fast travel to room");   // down: the room
    } else if (!g_offer.toRoom && oh.hasUp) {
        addLine(cfg.upKey, cfg.upButton, oh.upLabel[0] ? oh.upLabel : "Fast travel up");
        addLine(cfg.fastTravelKey, cfg.padButton, downAction(oh));
    } else {
        addLine(cfg.fastTravelKey, cfg.padButton, g_offer.toRoom ? "Fast travel to room" : downAction(oh));
    }
    char nameBuf[80];
    const char* name = offerTitle(nameBuf, sizeof nameBuf);

    constexpr float S = kPromptScale;
    const float nameSize = 0.0135f * S, actionSize = 0.0160f * S, capH = 0.0215f * S, capText = capH * 0.62f, lineStep = 0.030f * S;
    auto capW = [&](const char* label) {
        float w = textWidth(label, capText) + 0.008f;
        return w < capH / kAspect ? capH / kAspect : w;
    };
    float w = textWidth(name, nameSize);
    for (int i = 0; i < n; ++i) {
        const Line& l = lines[i];
        bool padIcon = l.pad && (l.pad->bit & Pad::DPad);  // a D-pad direction: drawn as an icon, not a word
        float lineW = textWidth(l.action, actionSize);
        if (l.key[0]) lineW += capW(l.key) + 0.005f;
        if (l.pad) lineW += (padIcon ? capH / kAspect : capW(l.pad->label)) + 0.005f;
        if (lineW > w) w = lineW;
    }
    float x = 0.975f - w, y = 0.735f - (n - 1) * lineStep + rise;

    shadowText(name, x, y, nameSize, 0xB8C0C8u, 0.80f * fade);
    for (int i = 0; i < n; ++i) {
        const Line& l = lines[i];
        float cx = x, cy = y + 0.024f * S + i * lineStep;
        auto cap = [&](const char* label) {
            float cw = capW(label);
            vh.drawRect(cx, cy, cw, capH, withAlpha(0xFFFFFFu, 0.16f * fade));
            vh.drawRect(cx, cy + capH - 0.0015f, cw, 0.0015f, withAlpha(0xFFFFFFu, 0.30f * fade));
            vh.drawText(label, cx + cw / 2, cy + (capH - capText) / 2 - 0.001f, capText, withAlpha(0xFFFFFFu, 0.95f * fade), 1);
            cx += cw + 0.005f;
        };
        if (l.key[0]) cap(l.key);
        if (l.pad && (l.pad->bit & Pad::DPad)) cx += drawDpadIcon(l.pad->bit, cx, cy, capH, fade) + 0.005f;
        else if (l.pad) cap(l.pad->label);
        shadowText(l.action, cx, cy + (capH - actionSize) / 2 - 0.001f, actionSize, 0xF0F3F6u, 0.92f * fade);
    }
}

void drawPrompt(ULONGLONG now) {
    if (!vh.drawRect || !vh.drawText) return;
    bool twoLines = !g_offer.toRoom && (g_hotels[g_offer.hotel].hasUp || g_offer.away);
    if (!cfg.cardPrompt || twoLines) {  // the card has room for one line: two choices use the minimal look
        drawPromptMinimal(now);
        return;
    }
    float shown = static_cast<float>(now - g_offer.shownAt), left = static_cast<float>(g_offer.until - now);
    float total = static_cast<float>(g_offer.until - g_offer.shownAt);
    float in = shown / 220.f, out = left / kFadeOutMs;
    in = in > 1.f ? 1.f : in;
    out = out > 1.f ? 1.f : out;
    float fade = in * out;
    float ease = 1.f - (1.f - in) * (1.f - in);

    bool showKey, showPad;
    shownControls(showKey, showPad);
    char key[32] = {};
    if (showKey) keyLabel(cfg.fastTravelKey, key, sizeof key);
    const PadName* pad = showPad ? padByBit(cfg.padButton) : nullptr;
    // The hotel's name over "[J] Fast travel to room".
    const char* action = g_offer.toRoom ? "Fast travel to room" : downAction(g_hotels[g_offer.hotel]);
    char nameBuf[80];
    const char* name = offerTitle(nameBuf, sizeof nameBuf);

    constexpr float S = kPromptScale;
    const float nameSize = 0.0160f * S, actionSize = 0.0185f * S, capH = 0.026f * S, pad_ = 0.010f;
    float capsW = 0.f;
    if (showKey) capsW += textWidth(key, capH * 0.62f) + 0.010f + 0.004f;
    if (pad) capsW += textWidth(pad->label, capH * 0.62f) + 0.010f + 0.004f;
    float w = pad_ + capsW + 0.004f + textWidth(action, actionSize) + pad_;
    float nameW = pad_ + textWidth(name, nameSize) + pad_;
    if (w < nameW) w = nameW;
    float h = 0.074f * S;
    float x = 0.985f - w + (1.f - ease) * 0.025f, y = 0.66f;

    vh.drawRect(x, y, w, h, withAlpha(0x0D1117u, 0.78f * fade));
    vh.drawRect(x, y, 0.0018f, h, withAlpha(0x34E0A1u, fade));
    vh.drawText(name, x + pad_, y + 0.008f * S, nameSize, withAlpha(0xC9D1D9u, fade), 0);

    float cx = x + pad_, cy = y + 0.036f * S;  // a clear gap under the title
    if (showKey) cx += drawKeyCap(key, cx, cy, capH, fade) + 0.004f;
    if (pad && (pad->bit & Pad::DPad)) cx += drawDpadIcon(pad->bit, cx, cy, capH, fade) + 0.004f;
    else if (pad) cx += drawKeyCap(pad->label, cx, cy, capH, fade) + 0.004f;
    if (!showKey && !pad) action = "Set a fast travel key in Settings";
    vh.drawText(action, cx + 0.004f, cy + (capH - actionSize) / 2 - 0.001f, actionSize, withAlpha(0xE6EDF3u, fade), 0);

    (void)total;  // the prompt stays while the player is on the spot: no timer bar
    vh.drawRect(x + 0.0018f, y + h - 0.0022f, w - 0.0018f, 0.0022f, withAlpha(0x34E0A1u, 0.85f * fade));
}
// The floor menu, low on the right like the minimal prompt: the hotel's name and "Choose a floor", then one row per
// floor, top floor first, each with its D-pad direction (or its number key, when the keyboard was used last).
// Index 0 is D-pad Down / 1, 1 is Right / 2, 2 is Up / 3. From a floor-menu room spot (the sky garage elevators) a
// last row, D-pad Left / 4, goes to the lobby.
constexpr uint32_t kFloorPad[kMaxFloors] = {Pad::Down, Pad::Right, Pad::Up};  // lower, middle, upper floor
constexpr uint32_t kLobbyPad = Pad::Left;

void drawFloorMenu(ULONGLONG now) {
    if (!vh.drawRect || !vh.drawText) return;
    const Hotel& h = g_hotels[g_offer.hotel];
    float shown = static_cast<float>(now - g_offer.shownAt), left = static_cast<float>(g_offer.until - now);
    float in = shown / 200.f, out = left / kFadeOutMs;
    in = in > 1.f ? 1.f : in;
    out = out > 1.f ? 1.f : out;
    float fade = in * out;

    bool showKey, showPad;
    shownControls(showKey, showPad);
    if (!showKey && !showPad) showPad = true;  // the floor menu always works with the D-pad

    constexpr float S = kPromptScale;
    const float nameSize = 0.0135f * S, rowSize = 0.0160f * S, capH = 0.0215f * S, capText = capH * 0.62f, rowStep = 0.030f * S;
    const char* title = "Choose a floor";
    float w = textWidth(h.name, nameSize);
    if (textWidth(title, rowSize) > w) w = textWidth(title, rowSize);
    for (int i = 0; i < h.floors; ++i) {
        float rw = capH / kAspect + 0.006f + textWidth(h.floorName[i], rowSize);
        if (showKey && showPad) rw += capH / kAspect + 0.005f;
        if (rw > w) w = rw;
    }
    const char* lobbyRow = "Lobby";
    if (g_offer.floorMenuLobby) {
        float rw = capH / kAspect + 0.006f + textWidth(lobbyRow, rowSize);
        if (showKey && showPad) rw += capH / kAspect + 0.005f;
        if (rw > w) w = rw;
    }
    int rows = h.floors + (g_offer.floorMenuLobby ? 1 : 0);
    float x = 0.975f - w, y = 0.70f - (rows - 1) * rowStep;

    shadowText(h.name, x, y, nameSize, 0xB8C0C8u, 0.80f * fade);
    shadowText(title, x, y + 0.020f * S, rowSize, 0xF0F3F6u, 0.92f * fade);
    float ry = y + 0.050f * S;
    auto row = [&](int number, uint32_t padBit, const char* label) {
        float cx = x;
        if (showKey) {
            char num[4];
            std::snprintf(num, sizeof num, "%d", number);
            float cw = capH / kAspect;
            vh.drawRect(cx, ry, cw, capH, withAlpha(0xFFFFFFu, 0.16f * fade));
            vh.drawRect(cx, ry + capH - 0.0015f, cw, 0.0015f, withAlpha(0xFFFFFFu, 0.30f * fade));
            vh.drawText(num, cx + cw / 2, ry + (capH - capText) / 2 - 0.001f, capText, withAlpha(0xFFFFFFu, 0.95f * fade), 1);
            cx += cw + 0.005f;
        }
        if (showPad) cx += drawDpadIcon(padBit, cx, ry, capH, fade) + 0.006f;
        shadowText(label, cx, ry + (capH - rowSize) / 2 - 0.001f, rowSize, 0xF0F3F6u, 0.92f * fade);
        ry += rowStep;
    };
    for (int i = h.floors - 1; i >= 0; --i) row(i + 1, kFloorPad[i], h.floorName[i]);
    if (g_offer.floorMenuLobby) row(4, kLobbyPad, lobbyRow);
}

void openOffer(int hotel, bool toRoom, ULONGLONG now) {
    g_offer = Offer{};
    g_offer.hotel = hotel;
    g_offer.toRoom = toRoom;
    g_offer.shownAt = now;
    g_offer.until = now + kPromptHoldMs;  // kept up each frame while the player stands on the spot, facing it
    InterlockedExchange(&g_input.travelPressed, 0);  // only a press from now on counts
    if (!vh.drawRect || !vh.drawText) {
        // No overlay in this ViceHook: say it in a notification instead.
        char text[160];
        promptText(text, sizeof text);
        notify(text);
    }
}

void travel(const Ped& p) {
    if (g_offer.hotel < 0 || g_offer.hotel >= g_hotelCount) return;
    Hotel& h = g_hotels[g_offer.hotel];
    bool toFloor = g_offer.toRoom && g_offer.floor >= 0 && g_offer.floor < h.floors;
    bool toUp = !g_offer.toRoom && g_offer.toUp && h.hasUp;
    bool landing = toFloor || toUp || (g_offer.toRoom ? h.hasRoomLanding : h.hasLanding);
    const Spot& to = toFloor ? h.floor[g_offer.floor]
                     : toUp    ? h.up
                     : g_offer.toRoom ? (landing ? h.roomLanding : h.exits[0])
                                      : (landing ? h.landing : h.entrances[0]);
    Vec3 v;
    v.x = to.x;
    v.y = to.y;
    v.z = to.z;
    requestCollisionAt(v);
    setEntityCoords(p, v);
    // The room spot is saved outside the door with its back to it, an entrance facing in: turn around either way,
    // to face the room door, or out of the entrance. The game's headings are radians.
    constexpr float kPi = 3.14159265f;
    // A landing spot is saved facing the way to stand on arrival.
    setEntityHeading(p, landing ? to.heading : std::fmod(to.heading + kPi, 2.f * kPi));
    // The player now stands on the far spot: that must not put the prompt up again.
    h.atExit = g_offer.toRoom;
    h.atEntrance = !g_offer.toRoom;
    vlog("fast travel: %s -> %s", h.name, toFloor ? h.floorName[g_offer.floor] : toUp ? h.upLabel : g_offer.toRoom ? "room" : downAction(h));
    g_offer = Offer{};
}

void startTrip(ULONGLONG now) {
    g_trip = Trip{};
    g_trip.phase = 1;
    g_trip.at = now;
    g_trip.overlayFrom = now;
    g_trip.game = cfg.travelFade == 2;
    if (g_trip.game) gameFadeOut();
    if (cfg.devMode) vlog("trip: fade out (%s)", g_trip.game ? "game" : cfg.travelFade == 1 ? "overlay" : "none");
}

void tripTick(const Ped& p, ULONGLONG now) {
    ULONGLONG t = now - g_trip.at;
    if (g_trip.phase == 1) {
        bool out = false;
        if (g_trip.game) {
            bool fading = screenFadingOut(), faded = screenFadedOut();
            if ((fading || faded) && !g_trip.gameSeen) {
                g_trip.gameSeen = true;
                if (cfg.devMode) vlog("trip: game fade started after %llu ms", t);
            }
            if (!g_trip.gameSeen && t > 300) {
                // The game's fade didn't start: take it back and use the overlay for this trip.
                gameFadeIn();
                g_trip.game = false;
                g_trip.overlayFrom = now;
                vlog("trip: the game's screen fade didn't start (GameFadeOut settings?); overlay instead");
                if (cfg.devMode) notify("Dev: the game's fade didn't start, used the overlay");
            } else {
                out = faded || t > 2500;
                if (t > 2500 && cfg.devMode) vlog("trip: game fade still not faded out after 2.5 s; moving anyway");
            }
        }
        if (!g_trip.game) {
            if (cfg.travelFade == 0) out = true;
            else {
                float a = static_cast<float>(now - g_trip.overlayFrom) / kOverlayFadeMs;
                drawBlack(a);
                out = a >= 1.f;
            }
        }
        if (out) {
            travel(p);
            // Hold still on the spot while it's dark, with the camera behind.
            freezePlayer(p, true);
            g_trip.frozen = true;
            cameraBehind();
            g_trip.phase = 2;
            g_trip.at = now;
        }
        return;
    }
    if (g_trip.phase == 2) {
        if (!g_trip.game && cfg.travelFade) drawBlack(1.f);
        // Once the floor has loaded, let go so the player drops onto it while it's still dark.
        if (g_trip.frozen && t >= kSettleMs) {
            freezePlayer(p, false);
            g_trip.frozen = false;
            cameraBehind();
        }
        if (t >= (cfg.travelFade ? kHoldMs : 0)) {
            cameraBehind();
            if (g_trip.frozen) freezePlayer(p, false);
            g_trip.frozen = false;
            if (g_trip.game) gameFadeIn();
            if (cfg.devMode && g_trip.game) vlog("trip: fade in");
            g_trip.phase = 3;
            g_trip.at = now;
        }
        return;
    }
    // Fading in.
    if (!g_trip.game) {
        if (cfg.travelFade) drawBlack(1.f - static_cast<float>(t) / kOverlayFadeMs);
        if (t >= kOverlayFadeMs) g_trip = Trip{};
        return;
    }
    // Still black well after the fade in: ask again, once.
    if (t > 1500 && !g_trip.revokedAgain) {
        g_trip.revokedAgain = true;
        if (screenFadedOut()) {
            gameFadeIn();
            vlog("trip: screen still faded out 1.5 s after the fade in; asked again");
        }
    }
    if (t > 2000) g_trip = Trip{};
}

// The buttons ViceHook can keep from the game (kBlockPadNav). The game has its own uses for them (D-pad Down hides
// the HUD, D-pad Up is the phone), so while the prompt is up, and after a press until the button is let go, they're
// the mod's: otherwise the game would see the press when the prompt closes with the button still down.
constexpr uint32_t kPadNavBits = Pad::DPad | Pad::A | Pad::B;
uint32_t g_padHeldBlock = 0;  // buttons pressed for the mod: kept from the game until they're released

void keepPadFromGame(uint32_t pressedBits) {
    g_padHeldBlock |= pressedBits & kPadNavBits;
    if (vh.blockGameInput) vh.blockGameInput(kBlockPadNav);
}

// Each frame: keep a button pressed for the mod from the game until it's let go.
void padHoldTick(uint32_t pad) {
    if (!g_padHeldBlock) return;
    if (!(pad & g_padHeldBlock)) {
        g_padHeldBlock = 0;
        return;
    }
    if (vh.blockGameInput) vh.blockGameInput(kBlockPadNav);
}

// ---- Each frame ----
// The floor menu: while it's up the D-pad, A and B (and the menu's keys) don't reach the game, so the phone and the
// like stay put. D-pad Down / Right / Up (or 1 / 2 / 3, or the arrow keys) pick a floor; B or Backspace cancels.
void floorMenuTick(uint32_t padDown, int menuKey, bool canTravel, ULONGLONG now) {
    const Hotel& h = g_hotels[g_offer.hotel];
    if (!canTravel || now >= g_offer.until) {
        if (cfg.devMode) vlog("floor menu: closed without a choice");
        g_offer = Offer{};
        return;
    }
    keepPadFromGame(padDown);  // and a D-pad pick stays the mod's until it's let go
    if (vh.blockGameKey) {
        const int keys[] = {VK_DOWN, VK_RIGHT, VK_UP, VK_LEFT, '1', '2', '3', '4', VK_BACK};
        for (int k : keys) vh.blockGameKey(k);
        if (cfg.fastTravelKey) vh.blockGameKey(cfg.fastTravelKey);
    }
    // The press that opened the menu may still be arriving: take choices only after a moment.
    if (now - g_offer.shownAt >= 250) {
        int pick = -1;
        bool cancel = (padDown & Pad::B) != 0 || menuKey == VK_BACK;  // B
        for (int i = 0; i < h.floors; ++i)
            if (padDown & kFloorPad[i]) pick = i;
        if (menuKey == VK_DOWN || menuKey == '1') pick = 0;
        if (menuKey == VK_RIGHT || menuKey == '2') pick = 1;
        if (menuKey == VK_UP || menuKey == '3') pick = 2;
        if (pick >= h.floors) pick = -1;
        bool toLobby = g_offer.floorMenuLobby && ((padDown & kLobbyPad) != 0 || menuKey == VK_LEFT || menuKey == '4');
        if (toLobby) {  // a sky garage elevator: Left goes down to the lobby
            g_offer.toRoom = false;
            g_offer.floor = -1;
            g_offer.picking = false;
            startTrip(now);
            return;
        }
        if (cancel) {
            if (cfg.devMode) vlog("floor menu: cancelled");
            closeOffer(now);
            drawFloorMenu(now);
            return;
        }
        if (pick >= 0) {
            g_offer.toRoom = true;  // from a sky garage elevator too: a floor is "up"
            g_offer.floor = pick;
            g_offer.picking = false;
            startTrip(now);
            return;
        }
    }
    drawFloorMenu(now);
}


