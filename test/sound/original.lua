-- Plays each sound of the original in a 128K Spectrum in MAME and writes what
-- goes to the AY: "sound N", then "FRAME REGISTER VALUE".
--   BATMAN_IMAGE   its memory      BATMAN_MUSIC   the block of RAM bank 1
--   BATMAN_LOG     the file to write
local out = assert(io.open(os.getenv("BATMAN_LOG"), "w"))
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local function all(n) local f = assert(io.open(os.getenv(n), "rb")); local d = f:read("a"); f:close(); return d end
local image, music = all("BATMAN_IMAGE"), all("BATMAN_MUSIC")
local w8 = function(a, v) mem:write_u8(a, v) end
-- level, then the routine: none, walk, switch, rise, fall, cursor, roof, land, jump, bag, crumble, bump, die, take, theme
local ROUTINES = { [0] = 0x8654, 0x863C, 0x8658, 0x8648, 0x8644, 0x8634, 0x8640, 0x864C, 0x8650, 0x8650, 0x865C, 0x8660, 0x8664, 0x8668, 0x866C }
local FRAMES = 420
local list = {}
for fast = 0, 1 do for level = 2, 1, -1 do for n = 0, 14 do if fast == 0 or n == 1 then list[#list + 1] = { n, level, fast } end end end end
local reg, frame, at, stage = 0, 0, 0, 0
local function code(a, bytes) for i, b in ipairs(bytes) do w8(a + i - 1, b) end end
local function go(a) cpu.state["SP"].value = 0xBFF0; cpu.state["PC"].value = a end
W = ports:install_write_tap(0xBFFD, 0xFFFD, "ay", function(a, v)
    if stage ~= 3 then return end
    if a == 0xFFFD then reg = v elseif a == 0xBFFD then out:write(frame, " ", reg, " ", v, "\n") end
end)
local count, wait = 0, 0
F = emu.add_machine_frame_notifier(function()
    count = count + 1
    if count == 100 then
        code(0x8000, { 0xF3, 0x01, 0xFD, 0x7F, 0x3E, 0x11, 0xED, 0x79, 0x18, 0xFE }); go(0x8000)
    elseif count == 102 then
        for i = 1, #music do w8(0xC000 + i - 1, music:byte(i)) end
        code(0x8000, { 0xF3, 0x01, 0xFD, 0x7F, 0x3E, 0x10, 0xED, 0x79, 0x18, 0xFE }); go(0x8000)
    elseif count == 104 then
        for i = 0x5B00, 0xFFFF do w8(i, image:byte(i + 1)) end
        for i = 0x66EE, 0x66F0 do w8(i, 0) end
        stage = 1
    elseif stage == 1 then
        at = at + 1
        if at > #list then out:close(); stage = 9; m:exit(); return end
        local s = list[at]
        out:write(string.format("sound %d level %d fast %d\n", s[1], s[2], s[3]))
        -- silence, wait some frames, then the sound
        code(0x5B00, { 0xF3, 0x31, 0xF0, 0xBF, 0xCD, 0xD7, 0x66, 0xCD, 0x70, 0x86, 0x18, 0xFE })
        go(0x5B00)
        stage = 2; wait = 40
    elseif stage == 2 then
        wait = wait - 1
        if wait == 0 then
            local s = list[at]
            w8(0x658D, s[2]); w8(0x8EFE, s[3] * 0x50)
            local r = ROUTINES[s[1]]
            code(0x5B00, { 0xF3, 0x31, 0xF0, 0xBF, 0xCD, r & 255, r >> 8, 0xFB, 0x18, 0xFE })
            go(0x5B00)
            frame = 0; stage = 3
        end
    elseif stage == 3 then
        frame = frame + 1
        if frame == FRAMES then stage = 1 end
    end
end)
