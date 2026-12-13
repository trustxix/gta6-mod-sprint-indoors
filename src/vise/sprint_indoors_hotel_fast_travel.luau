--!strict
-- Sprint Indoors & Hotel Fast Travel (VISE Luau edition, sprint indoors only): lets the player sprint and run inside interiors,
-- safe houses and shops in GTA VI 1.0.2.1.
--
-- Drop this file into the `scripts` folder beside vise-luau.asi (VODKA's Mods page lists it
-- under VISE scripts). It reloads live when you save it.
--
-- GTA VI stops the player sprinting indoors unless the ped script config flag
-- PCF_CanSprintInInterior (535) is set, and slows the player in shops while
-- PCF_EnableShopSpeedRestrictions (507) is set. This keeps the first on and the second off.
-- Ids are for game build 1.0.2.1 (checked against the game's own ePedScriptConfigFlags table).

local SETTINGS = {
    sprint_indoors = true, -- PCF_CanSprintInInterior on
    run_in_shops = true, -- PCF_EnableShopSpeedRestrictions off
    lift_indoor_speed_cap = true, -- SET_PED_MAX_MOVE_BLEND_RATIO(3.0) each tick while indoors
    toggle_key = nil :: string?, -- e.g. "NUMPAD9"; nil = no hotkey (VODKA uses F5-F10)
}

local FLAG_CAN_SPRINT_IN_INTERIOR = 535
local FLAG_ENABLE_SHOP_SPEED_RESTRICTIONS = 507

-- Sanity check that these are the names the ids stand for (literal joaat, as the game stores them).
assert(vise.joaat_lit("PCF_CanSprintInInterior") == 0x3651C2F2, "joaat_lit mismatch")

local native = vise.native
local enabled = vise.storage.get("enabled") ~= false

local function call(name: string, sig: string, ...: any): (boolean, ...any)
    return pcall(native.call, name, sig, ...)
end

local function getFlag(ped: string, flag: number): boolean?
    local ok, value = call("PED::GET_PED_CONFIG_FLAG", "h,i32->b", ped, flag)
    if ok then
        return value
    end
    return nil
end

local function setFlag(ped: string, flag: number, value: boolean)
    call("PED::SET_PED_CONFIG_FLAG", "h,i32,b->", ped, flag, value)
end

-- What the current player ped had before we touched it, to put back when toggled off.
local savedPed: string? = nil
local savedSprint: boolean? = nil
local savedShop: boolean? = nil

local function restore()
    if savedPed then
        local ok, exists = call("ENTITY::DOES_ENTITY_EXIST", "h->b", savedPed)
        if ok and exists then
            if SETTINGS.sprint_indoors and savedSprint ~= nil then
                setFlag(savedPed, FLAG_CAN_SPRINT_IN_INTERIOR, savedSprint)
            end
            if SETTINGS.run_in_shops and savedShop ~= nil then
                setFlag(savedPed, FLAG_ENABLE_SHOP_SPEED_RESTRICTIONS, savedShop)
            end
        end
    end
    savedPed, savedSprint, savedShop = nil, nil, nil
end

vise.on_unload(function(reason)
    -- Natives work for "reload" and "removed", not "shutdown".
    if reason ~= "shutdown" then
        restore()
    end
end)

local sinceCheck = 1.0

vise.on_tick(function(dt: number)
    if not native.available() then
        return
    end

    if SETTINGS.toggle_key and vise.input.just_pressed(SETTINGS.toggle_key) then
        enabled = not enabled
        vise.storage.set("enabled", enabled)
        if not enabled then
            restore()
        end
        sinceCheck = 1.0
        vise.log("sprint_indoors_hotel_fast_travel: " .. (enabled and "on" or "off"))
    end
    if not enabled then
        return
    end

    local ok, ped = call("PLAYER::PLAYER_PED_ID", "->h")
    if not ok or not native.handle_valid(ped) then
        return
    end
    local okExists, exists = call("ENTITY::DOES_ENTITY_EXIST", "h->b", ped)
    if not okExists or not exists then
        return
    end

    if ped ~= savedPed then
        -- New player ped (character switch, respawn, load): remember its own values first.
        savedPed = ped
        savedSprint = getFlag(ped, FLAG_CAN_SPRINT_IN_INTERIOR)
        savedShop = getFlag(ped, FLAG_ENABLE_SHOP_SPEED_RESTRICTIONS)
        sinceCheck = 1.0
    end

    -- Scripts can clear the flags (entering a safe house, missions): check a few times a second.
    sinceCheck += dt
    if sinceCheck >= 0.25 then
        sinceCheck = 0
        if SETTINGS.sprint_indoors and getFlag(ped, FLAG_CAN_SPRINT_IN_INTERIOR) == false then
            setFlag(ped, FLAG_CAN_SPRINT_IN_INTERIOR, true)
        end
        if SETTINGS.run_in_shops and getFlag(ped, FLAG_ENABLE_SHOP_SPEED_RESTRICTIONS) == true then
            setFlag(ped, FLAG_ENABLE_SHOP_SPEED_RESTRICTIONS, false)
        end
    end

    if SETTINGS.lift_indoor_speed_cap then
        local okInt, interior = call("INTERIOR::GET_INTERIOR_FROM_ENTITY", "h->i32", ped)
        if okInt and interior ~= 0 then
            call("PED::SET_PED_MAX_MOVE_BLEND_RATIO", "h,f32->", ped, 3.0)
        end
    end
end)

vise.log("sprint_indoors_hotel_fast_travel: loaded (" .. (enabled and "on" or "off") .. ")")
