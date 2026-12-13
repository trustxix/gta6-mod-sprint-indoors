// Sprint Indoors & Hotel Fast Travel: the per-frame hotel logic (hotelTick): which prompt shows, and what each key does.
// Part of SprintIndoorsHotelFastTravel.cpp: it #includes the .inl parts in order and builds them as one file, so a part can use
// anything from the parts before it.

// What the player pressed since the last frame, from the keyboard handler and the pad.
struct TickInput {
    bool pressed = false;    // the fast travel key or button
    bool pressedUp = false;  // the "up" key or button
    bool note = false;       // Ctrl + fast travel key (Developer Mode)
    bool devToggle = false;  // the Developer Mode menu key
    bool usedGame = false;   // Y: the game's own "use" (call an elevator)
    uint32_t pad = 0;        // pad buttons held
    uint32_t padDown = 0;    // pad buttons that went down this frame (the floor menu's D-pad and B)
    int menuKey = 0;         // a floor menu key
};

// Takes every input, every frame, so nothing pressed earlier fires later.
TickInput readTickInput() {
    TickInput in;
    in.pressed = InterlockedExchange(&g_input.travelPressed, 0) != 0;
    in.pressedUp = InterlockedExchange(&g_input.travelUpPressed, 0) != 0;
    in.note = InterlockedExchange(&g_input.noteSpotPending, 0) != 0;
    in.devToggle = InterlockedExchange(&g_input.devMenuToggle, 0) != 0;
    in.menuKey = static_cast<int>(InterlockedExchange(&g_input.menuKey, 0));
    in.pad = padButtons();
    if (cfg.padButton && (in.pad & cfg.padButton) && !(g_lastPad & cfg.padButton)) in.pressed = true;
    if (cfg.upButton && (in.pad & cfg.upButton) && !(g_lastPad & cfg.upButton)) in.pressedUp = true;
    // Y is the game's "use" button (call an elevator): after it, the D-pad picks floors, so drop the prompt.
    in.usedGame = (in.pad & Pad::Y) && !(g_lastPad & Pad::Y) && cfg.padButton != Pad::Y;
    in.padDown = in.pad & ~g_lastPad;
    g_lastPad = in.pad;
    return in;
}

// Keys and buttons go to a menu, not to fast travel.
void dropTravelInput(TickInput& in) {
    in.pressed = in.pressedUp = false;
    in.padDown = 0;
    in.menuKey = 0;
}

// Developer Mode: noting a spot, opening and closing its menu, and the info panel.
void devModeTick(const Frame& f, const TickInput& in) {
    if (in.note) noteSpot(f.pos, f.heading);
    if (!cfg.devMode && g_input.devMenuOpen) closeDevMenu();
    if (in.devToggle && cfg.devMode) {
        if (g_input.devMenuOpen) closeDevMenu();
        else if (!g_trip.phase && g_hotelCount > 0 && !f.loading) openDevMenu(f.pos);
    }
    if (cfg.devMode && cfg.devInfoPanel && !f.loading && !g_input.devMenuOpen) drawDev(f.pos, f.heading);
}

// The first frame: set each hotel's zone state from where the player is, so loading in on a spot offers nothing.
void primeZones(const Frame& f) {
    for (int i = 0; i < g_hotelCount; ++i) {
        Hotel& h = g_hotels[i];
        h.atEntrance = facingSpot(f.pos, f.heading, h.entrances, h.entranceCount, h.radius) >= 0;
        h.atExit = facingSpot(f.pos, f.heading, h.exits, h.exitCount, h.radius) >= 0;
    }
    g_hotelsPrimed = true;
}

// Y is the game's elevator: drop the prompt, and keep quiet a while at the hotel the player is at.
void quietAfterGameElevator(const Frame& f) {
    for (int i = 0; i < g_hotelCount; ++i) {
        Hotel& h = g_hotels[i];
        float r = h.radius + 1.5f;
        if (i == g_offer.hotel || atAny(f.pos, h.entrances, h.entranceCount, r) || atAny(f.pos, h.exits, h.exitCount, r)) {
            h.quietUntil = f.now + kElevatorQuietMs;
            if (cfg.devMode) vlog("Y pressed (the game's elevator): no prompt at %s for 20 s", h.name);
        }
    }
    closeOffer(f.now);
}

// Stepping onto a spot, facing it, brings up its hotel's prompt.
void updateZones(const Frame& f, bool canTravel) {
    for (int i = 0; i < g_hotelCount; ++i) {
        Hotel& h = g_hotels[i];
        if (h.quietUntil && f.now >= h.quietUntil) {
            // Quiet over: still standing on a spot, facing it, asks again.
            h.quietUntil = 0;
            h.atEntrance = h.atExit = false;
        }
        int entranceSpot = facingSpot(f.pos, f.heading, h.entrances, h.entranceCount, h.radius);
        int exitSpot = facingSpot(f.pos, f.heading, h.exits, h.exitCount, h.radius);
        bool atEntrance = entranceSpot >= 0, atExit = exitSpot >= 0;
        bool fresh = (atEntrance && !h.atEntrance) || (atExit && !h.atExit);
        if (fresh && canTravel && hotelOn(h) && !h.quietUntil) {
            // At a stair door, once per 30 s, so walking down a stairwell past a door on each level asks once.
            ULONGLONG& last = atEntrance ? h.offeredUp : h.offeredDown;
            bool stair = !atEntrance && exitSpot < 32 && (h.stairs >> exitSpot & 1u);
            ULONGLONG wait = stair ? 30000 : 0;
            if (last == 0 || f.now - last >= wait) {
                last = f.now;
                openOffer(i, atEntrance, f.now);
                g_offer.spot = atEntrance ? entranceSpot : exitSpot;
                g_offer.floorMenuLobby = !atEntrance && exitSpot < 32 && (h.floorMenuLobby >> exitSpot & 1u);
                g_offer.away = !atEntrance && awaySpot(h, exitSpot);
            }
        }
        h.atEntrance = atEntrance;
        h.atExit = atExit;
    }
}

// The floor menu stays up while the player stands by the door it came from (no time limit); walking away fades it
// out, and so does Y (the game's elevator, above).
void floorMenuStep(const Frame& f, const TickInput& in, bool canTravel) {
    const Hotel& h = g_hotels[g_offer.hotel];
    float r = h.radius + 1.5f;
    bool byDoor = g_offer.toRoom ? atAny(f.pos, h.entrances, h.entranceCount, r) : atAny(f.pos, h.exits, h.exitCount, r);
    if (!byDoor) {
        if (cfg.devMode) vlog("floor menu: walked away");
        closeOffer(f.now);
        drawFloorMenu(f.now);
        return;
    }
    g_offer.until = f.now + kFloorMenuMs;
    floorMenuTick(in.padDown, in.menuKey, canTravel, f.now);
}

// Keep the prompt up while the player stands on its spot facing the saved way; otherwise it fades out. Any spot on
// the same side counts (two entrances side by side, say).
void holdPrompt(const Frame& f) {
    const Hotel& h = g_hotels[g_offer.hotel];
    int on = g_offer.toRoom ? facingSpot(f.pos, f.heading, h.entrances, h.entranceCount, h.radius)
                            : facingSpot(f.pos, f.heading, h.exits, h.exitCount, h.radius);
    bool sameKind = on >= 0 && (g_offer.toRoom || ((on < 32 && (h.floorMenuLobby >> on & 1u)) == g_offer.floorMenuLobby &&
                                                    awaySpot(h, on) == g_offer.away));
    if (sameKind) {
        g_offer.spot = on;
        g_offer.until = f.now + kPromptHoldMs;
    }
}

// A press during a story mission: say so instead of travelling.
bool refuseForMission(ULONGLONG now) {
    if (!missionBlocksTravel(now)) return false;
    notify("Fast travel is off during missions");
    closeOffer(now);
    return true;
}

// The prompt is up: the keys go to it, and a press travels (or opens the floor menu).
void promptStep(const Frame& f, const TickInput& in) {
    // While the prompt is up, the key is ours, not the game's.
    if (vh.blockGameKey && cfg.fastTravelKey) vh.blockGameKey(cfg.fastTravelKey);
    const Hotel& h = g_hotels[g_offer.hotel];
    bool upChoice = !g_offer.toRoom && (h.hasUp || g_offer.away);
    uint32_t ourButtons = cfg.padButton | (upChoice ? cfg.upButton : 0);
    if (ourButtons & kPadNavBits) keepPadFromGame(in.pad & ourButtons);
    if (upChoice) {
        if (vh.blockGameKey && cfg.upKey) vh.blockGameKey(cfg.upKey);
        if (in.pressedUp && !in.pressed) {
            if (refuseForMission(f.now)) return;
            g_offer.toUp = !g_offer.away;  // the hotel's own "up" spot; away from the room (a gym), the lobby
            startTrip(f.now);
            return;
        }
    }
    if (!in.pressed) {
        drawPrompt(f.now);
        return;
    }
    if (refuseForMission(f.now)) return;
    if ((g_offer.toRoom || g_offer.floorMenuLobby || g_offer.away) && h.floors > 0) {
        // A hotel with floors: ask which one first (from a sky garage elevator, with the lobby too).
        g_offer.picking = true;
        g_offer.shownAt = f.now;
        g_offer.until = f.now + kFloorMenuMs;
        if (cfg.devMode) vlog("floor menu: %s", h.name);
        if (!vh.drawRect || !vh.drawText) notify("Choose a floor: D-pad Down / 1 lower, Right / 2 middle, Up / 3 upper");
        return;
    }
    if (g_offer.away) g_offer.toRoom = true;  // away from the room (a gym): the fast travel key goes to the room
    startTrip(f.now);
}

void hotelTick(const Frame& f) {
    const Ped& p = f.ped;
    TickInput in = readTickInput();
    padHoldTick(in.pad);
    // While the settings menu is up the keys and the pad are its own: nothing for fast travel.
    if (g_input.settingsOpen) dropTravelInput(in);

    devModeTick(f, in);
    if (!cfg.fastTravel || g_hotelCount == 0) {
        g_offer = Offer{};
        return;
    }
    if (g_trip.phase) {
        tripTick(p, f.now);
        return;
    }

    bool canTravel = !inAnyVehicle(p) && !deadOrDying(p) && !f.loading;
    if (g_dev.frozenUntil && f.now >= g_dev.frozenUntil) {  // after a Developer Mode teleport, once the floor has loaded
        freezePlayer(p, false);
        g_dev.frozenUntil = 0;
    }
    if (g_input.devMenuOpen) {
        // The Developer Mode menu has the keys: prompts still come up (to check the spots), but take no input.
        devMenuTick(p, in.pad, in.padDown, f.now, canTravel);
        dropTravelInput(in);
        if (g_offer.picking) g_offer = Offer{};
    }
    if (!g_hotelsPrimed) {
        primeZones(f);
        return;
    }
    if (in.usedGame) quietAfterGameElevator(f);
    updateZones(f, canTravel);

    if (g_offer.hotel < 0) return;
    if (g_offer.closing) {
        // Fading out: draw what was up, take no input, then clear.
        if (f.now >= g_offer.until || !canTravel) g_offer = Offer{};
        else if (g_offer.picking) drawFloorMenu(f.now);
        else drawPrompt(f.now);
        return;
    }
    if (g_offer.picking) {
        floorMenuStep(f, in, canTravel);
        return;
    }
    holdPrompt(f);
    if (!canTravel || f.now >= g_offer.until) {
        g_offer = Offer{};
        return;
    }
    promptStep(f, in);
}
