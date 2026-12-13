// Sprint Indoors & Hotel Fast Travel: the hotels that ship with the mod. Add or change built-in hotels here.
// Part of SprintIndoorsHotelFastTravel.cpp: it #includes the .inl parts in order and builds them as one file, so a part can use
// anything from the parts before it.

// Hotels that ship with the mod (game build 1.0.2.1), saved in game the same way players save their own.
// Headings are the game's, in radians. A hotel the player saved at the same place replaces the built-in one;
// [Built-in hotels] NAME = off in SprintIndoorsHotelFastTravel-hotels.ini turns one off.
// The table below names every field it sets (C++20 designated initializers): they must come in this order, and
// anything left out keeps the default here. Names (entranceName, exitName, ...) are only for Developer Mode.
struct BuiltInHotel {
    const char* name = nullptr;
    int entranceCount = 0;
    Spot entrances[kMaxSpots] = {};              // entrances[0]: the main entrance
    const char* entranceName[kMaxSpots] = {};   // Developer Mode names for the entrances (nullptr: "E1", "E2" ...)
    int exitCount = 0;
    Spot exits[kMaxSpots] = {};               // exits[0]: outside the room's door
    const char* exitName[kMaxSpots] = {};    // Developer Mode names for the room spots (nullptr: "Room door", "Way out N")
    uint32_t stairs = 0;                     // bit N: room spot N is a stair door (a 30 s wait between prompts)
    uint32_t floorMenuLobby = 0;             // bit N: room spot N opens the floor menu, with the lobby on D-pad Left
    bool hasLanding = false;                 // going down lands on LANDING (facing as saved), not the main entrance
    Spot landing = {};
    const char* downName = nullptr;          // Developer Mode's name for LANDING
    const char* downLabel = nullptr;         // the room spots' "down" line; nullptr: "Fast travel to lobby"
    bool hasRoomLanding = false;             // going up lands on ROOMLANDING (facing as saved), not on Room
    Spot roomLanding = {};
    const char* roomLandingName = nullptr;   // Developer Mode's name for ROOMLANDING
    // Floors: going up from an entrance asks which one (D-pad Down / Right / Up = floor[0] / [1] / [2]), each
    // landing facing as saved. 0 floors: going up lands on Room (or ROOMLANDING) without asking.
    int floors = 0;
    Spot floor[kMaxFloors] = {};
    const char* floorName[kMaxFloors] = {};
    bool hasUp = false;                      // room spots also offer "up" (the up key / D-pad Up) to UP, facing as saved
    Spot up = {};
    const char* upLabel = nullptr;           // the "up" line on the prompt
    const char* upName = nullptr;            // Developer Mode's name for UP
    // bit N: room spot N is away from the room (The Y Hotel's gym): its up key goes to the lobby and its fast travel
    // key to the room, instead of the room door's choices.
    uint32_t awaySpots = 0;
};

// clang-format off
const BuiltInHotel kBuiltInHotels[] = {
    // H1 Bayside Apartments: from the room, up goes to the lobby and down to the parking lot.
    {
        .name = "Bayside Apartments",
        .entranceCount = 3,
        .entrances = {{-467.80f, 1232.26f, 3.85f, 1.5f}, {-481.69f, 1223.68f, 3.84f, 5.4f}, {-479.83f, 1234.00f, 3.84f, 3.9f}},
        .entranceName = {"Lobby (Front Door)", "Lobby (Back Door)", "Lobby (Side Door)"},
        .exitCount = 1,
        .exits = {{-476.02f, 1231.23f, 8.05f, 2.3f}},
        .exitName = {"Apartment (Door)"},
        .hasLanding = true,
        .landing = {-483.22f, 1222.09f, 3.83f, 2.191f},
        .downName = "Parking Lot (Landing)",
        .downLabel = "Teleport to Parking Lot",
        .hasUp = true,
        .up = {-465.72f, 1231.95f, 3.48f, 4.680f},
        .upLabel = "Teleport to Lobby",
        .upName = "Lobby (Landing)",
    },
    // H2 The Y Hotel: going down lands in the lobby by the main entrance, going up inside the room past its door.
    // The room door also offers the gym (up); the gym's two elevators offer the lobby (up) and the room (down).
    {
        .name = "The Y Hotel",
        .entranceCount = 3,
        .entrances = {{1960.37f, 1573.00f, 4.54f, 6.1f}, {1893.18f, 1600.34f, 5.48f, 4.5f}, {1995.89f, 1580.97f, 4.54f, 1.6f}},
        .entranceName = {"Lobby (Main Entrance)", "Lobby (Zenith)", "Lobby (Pool)"},
        .exitCount = 3,
        .exits = {{1999.44f, 1585.73f, 25.72f, 3.2f}, {1902.62f, 1593.14f, 10.71f, 5.635f}, {1903.51f, 1582.33f, 10.71f, 1.864f}},
        .exitName = {"Room (Door)", "Gym - North (Elevator)", "Gym - South (Elevator)"},
        .hasLanding = true,
        .landing = {1960.37f, 1568.60f, 4.54f, 3.329f},
        .downName = "Lobby (Landing)",
        .hasRoomLanding = true,
        .roomLanding = {2000.33f, 1587.72f, 25.72f, 5.853f},
        .roomLandingName = "Room (Landing)",
        .hasUp = true,
        .up = {1905.50f, 1582.65f, 10.71f, 4.521f},
        .upLabel = "Fast travel to gym",
        .upName = "Gym (Landing)",
        .awaySpots = 0x6,  // room spots 1-2, the gym elevators
    },
    // H3 Pegassi Residences (penthouse): entrances on the street levels, the parking elevator and level 6; room spots
    // are the penthouse elevator, the stair doors and the sky garage elevator. Going up always asks which floor; going
    // down lands just outside the main entrance. Levels as the lobby sign has them (B1, L1, P1-P4, L6, SG, PH).
    {
        .name = "Pegassi Residences",
        .entranceCount = 13,
        .entrances = {{-27.55f, -939.14f, 9.67f, 5.1f}, {-26.77f, -941.51f, 9.67f, 5.288f}, {-22.24f, -956.90f, 9.67f, 5.151f},
                  {-30.29f, -930.51f, 9.67f, 5.057f}, {-30.49f, -930.50f, 3.72f, 5.105f}, {-27.67f, -939.13f, 3.72f, 4.923f},
                  {-26.94f, -941.38f, 3.72f, 4.902f}, {-22.06f, -956.96f, 3.72f, 4.824f}, {-12.90f, -924.93f, 14.67f, 5.352f},
                  {-12.82f, -924.82f, 18.67f, 5.134f}, {-12.79f, -924.85f, 22.67f, 4.860f}, {-12.79f, -924.87f, 26.67f, 5.325f},
                  {-16.85f, -936.19f, 35.28f, 4.864f}},
        // Position: C/S = centre/side, L/R = left/right.
        .entranceName = {"L1 - Main Entrance/Lobby - CL (Door)", "L1 - Main Entrance/Lobby - CR (Door)",
                      "L1 - Main Entrance/Lobby - SR (Door)", "L1 - Main Entrance/Lobby - SL (Door)",
                      "B1 - Main Entrance/Lobby - SL (Door)", "B1 - Main Entrance/Lobby - CL (Door)",
                      "B1 - Main Entrance/Lobby - CR (Door)", "B1 - Main Entrance/Lobby - SR (Door)",
                      "P1 - Parking (Elevator)", "P2 - Parking (Elevator)", "P3 - Parking (Elevator)", "P4 - Parking (Elevator)",
                      "L6 - Amenities (Door)"},
        .exitCount = 10,
        .exits = {{-16.21f, -948.58f, 189.16f, 1.707f}, {-13.15f, -953.75f, 184.36f, 3.074f}, {-13.13f, -953.75f, 189.36f, 2.920f},
                 {-13.01f, -953.71f, 194.36f, 2.919f}, {-16.22f, -948.67f, 184.36f, 1.383f}, {-16.21f, -948.62f, 194.36f, 1.407f},
                 {-5.07f, -952.36f, 164.36f, 1.513f}, {-5.06f, -952.35f, 168.36f, 1.444f}, {-5.06f, -952.30f, 184.36f, 1.578f},
                 {-4.96f, -952.31f, 189.36f, 1.863f}},
        // Main is the penthouse elevator, Sky Garage the second one (garages and the penthouse).
        .exitName = {"PH2 - Main (Elevator)", "PH1 - Stairs (Door)", "PH2 - Stairs (Door)", "PH3 - Stairs (Door)",
                     "PH1 - Main (Elevator)", "PH3 - Main (Elevator)", "SG1 - Sky Garage (Elevator)",
                     "SG2 - Sky Garage (Elevator)", "PH1 - Sky Garage (Elevator)", "PH2 - Sky Garage (Elevator)"},
        .stairs = 0xE,           // room spots 1-3
        .floorMenuLobby = 0xC0,  // room spots 6-7, the sky garages
        .hasLanding = true,
        .landing = {-32.55f, -941.93f, 9.61f, 2.050f},
        .downName = "L1 - Outside Main Entrance (Landing)",
        // By the elevator on each level, facing out of it.
        .floors = 3,
        .floor = {{-14.25f, -948.64f, 184.36f, 5.998f}, {-14.56f, -948.86f, 189.16f, 5.981f}, {-14.44f, -949.01f, 194.36f, 0.027f}},
        .floorName = {"Penthouse (Lower)", "Penthouse (Middle)", "Penthouse (Upper)"},
    },
};
// clang-format on

