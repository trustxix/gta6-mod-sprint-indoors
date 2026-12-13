// Sprint Indoors & Hotel Fast Travel: the sprint and shop ped flag ids, and finding them on other game builds.
// Part of SprintIndoorsHotelFastTravel.cpp: it #includes the .inl parts in order and builds them as one file, so a part can use
// anything from the parts before it.

// ---- Flag ids ----------------------------------------------------------------------------------
constexpr uint32_t kBuild1021 = 1794606036;  // PE timestamp of game_scarlett_master.exe 1.0.2.1
constexpr int kFlagCount = 1116;             // ePedScriptConfigFlags entries in 1.0.2.1

constexpr uint32_t joaatLiteral(const char* s) {
    uint32_t h = 0;
    for (; *s; ++s) {
        h += static_cast<uint8_t>(*s);
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    h += h << 15;
    return h;
}

constexpr uint32_t kHashCanSprint = joaatLiteral("PCF_CanSprintInInterior");
constexpr uint32_t kHashShopSpeed = joaatLiteral("PCF_EnableShopSpeedRestrictions");
constexpr uint32_t kHashInfiniteStamina = joaatLiteral("PCF_InfiniteStamina");  // 540: a known anchor
static_assert(kHashInfiniteStamina == 0xB8BC3E42u, "joaat literal check");
static_assert(kHashCanSprint == 0x3651C2F2u && kHashShopSpeed == 0x711A97FBu, "flag hashes");

constexpr int kCanSprint1021 = 535;
constexpr int kShopSpeed1021 = 507;

// A parEnumData value array is {u32 hash, i32 value, u32 pad} records. Looks for HASH in a readable
// section of the game image whose record, and the records around it, look like such an array.
bool plausibleRecord(const uint8_t* p) {
    int32_t value;
    uint32_t pad;
    std::memcpy(&value, p + 4, 4);
    std::memcpy(&pad, p + 8, 4);
    return value >= 0 && value < 4096 && pad == 0;
}

int scanForFlag(const uint8_t* lo, const uint8_t* hi, uint32_t hash) {
    for (const uint8_t* p = lo + 12; p + 24 <= hi; p += 4) {
        uint32_t h;
        std::memcpy(&h, p, 4);
        if (h != hash) continue;
        if (plausibleRecord(p) && plausibleRecord(p - 12) && plausibleRecord(p + 12)) {
            int32_t value;
            std::memcpy(&value, p + 4, 4);
            return value;
        }
    }
    return -1;
}

int findFlagInGame(uint32_t hash) {
    if (!vh.getGameBase) return -1;
    auto* base = static_cast<const uint8_t*>(vh.getGameBase());
    if (!base) return -1;
    int found = -1;
    __try {
        auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
        if (dos->e_magic != IMAGE_DOS_SIGNATURE) return -1;
        auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
        if (nt->Signature != IMAGE_NT_SIGNATURE) return -1;
        const IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
        for (WORD i = 0; i < nt->FileHeader.NumberOfSections && found < 0; ++i, ++sec) {
            DWORD c = sec->Characteristics;
            if (!(c & IMAGE_SCN_MEM_READ) || (c & IMAGE_SCN_MEM_EXECUTE)) continue;
            const uint8_t* lo = base + sec->VirtualAddress;
            found = scanForFlag(lo, lo + sec->Misc.VirtualSize, hash);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        found = -1;
    }
    return found;
}


