// Sprint Indoors & Hotel Fast Travel: sprinting indoors and running in shops: setting the ped flags, and putting them back.
// Part of SprintIndoorsHotelFastTravel.cpp: it #includes the .inl parts in order and builds them as one file, so a part can use
// anything from the parts before it.

void resolveFlags() {
    uint32_t build = vh.getGameVersion ? vh.getGameVersion() : 0;
    if (build == kBuild1021) {
        g_flagCanSprint = kCanSprint1021;
        g_flagShopSpeed = kShopSpeed1021;
        vlog("game build 1.0.2.1: PCF_CanSprintInInterior=%d, PCF_EnableShopSpeedRestrictions=%d", g_flagCanSprint,
            g_flagShopSpeed);
        return;
    }
    // Another build: the ids may have moved. Find them by name hash in the game's own enum table.
    g_flagCanSprint = findFlagInGame(kHashCanSprint);
    g_flagShopSpeed = findFlagInGame(kHashShopSpeed);
    if (g_flagCanSprint >= kFlagCount * 2) g_flagCanSprint = -1;
    if (g_flagShopSpeed >= kFlagCount * 2) g_flagShopSpeed = -1;
    vlog("game build %u (not 1.0.2.1): looked up PCF_CanSprintInInterior=%d, PCF_EnableShopSpeedRestrictions=%d "
        "(-1 = not found, that part stays off)",
        build, g_flagCanSprint, g_flagShopSpeed);
}

// What the ped had before we changed it, so turning the mod off puts it back.
struct Saved {
    Ped ped;
    bool have = false;
    bool canSprint = false;
    bool shopSpeed = false;
} saved;

void remember(const Ped& p) {
    saved.ped = p;
    saved.have = true;
    saved.canSprint = g_flagCanSprint >= 0 ? getFlag(p, g_flagCanSprint) : false;
    saved.shopSpeed = g_flagShopSpeed >= 0 ? getFlag(p, g_flagShopSpeed) : true;
}

void restore() {
    if (!saved.have) return;
    if (entityExists(saved.ped)) {
        if (g_flagCanSprint >= 0 && cfg.sprintIndoors) setFlag(saved.ped, g_flagCanSprint, saved.canSprint);
        if (g_flagShopSpeed >= 0 && cfg.runInShops) setFlag(saved.ped, g_flagShopSpeed, saved.shopSpeed);
    }
    saved = Saved{};
}

void apply(const Ped& p) {
    if (cfg.sprintIndoors && g_flagCanSprint >= 0 && !getFlag(p, g_flagCanSprint)) setFlag(p, g_flagCanSprint, true);
    if (cfg.runInShops && g_flagShopSpeed >= 0 && getFlag(p, g_flagShopSpeed)) setFlag(p, g_flagShopSpeed, false);
}


