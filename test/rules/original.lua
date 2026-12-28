-- Runs the original's rules in a 128K Spectrum in MAME, one case after the
-- other, and writes the state at the start of each pass as host.c does.
--   BATMAN_IMAGE  64K of its memory, from tools/map/orig.py
--   BATMAN_CASES  the cases     BATMAN_LOG  the file to write
--   BATMAN_SCREENS  a file for the picture of each room, 6144 bytes, without the panel
local out = assert(io.open(os.getenv("BATMAN_LOG"), "w"))
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local f = assert(io.open(os.getenv("BATMAN_IMAGE"), "rb"))
local image = f:read("a"); f:close()
local cases = {}
for l in io.lines(os.getenv("BATMAN_CASES")) do
    local r, u, v, z, p, s, n = l:match("(%x+) (%x+) (%x+) (%x+) (%x+) (%d+) (%d+)")
    cases[#cases + 1] = { tonumber(r, 16), tonumber(u, 16), tonumber(v, 16), tonumber(z, 16), tonumber(p, 16), tonumber(s), tonumber(n) }
end
local shots = os.getenv("BATMAN_SCREENS") and assert(io.open(os.getenv("BATMAN_SCREENS"), "wb"))
local number, pass, seed, quiet, stage = 0, 0, 0, 0, 0
local r8 = function(a) return mem:read_u8(a) end
local w8 = function(a, v) mem:write_u8(a, v) end
local r16 = function(a) return mem:read_u16(a) end
local function id(a)
    if a == 0x8F18 then return 0 elseif a == 0x8F2A then return 1 end
    return (a - 0xA240) // 18 + 2
end
local function dump()
    local t = { string.format("%d %04x %02x%02x%02x%02x %02x%02x%02x%02x %d", pass, r16(0x658B), r8(0x8EFD), r8(0x78C0),
        r8(0x9B05), r8(0x9B06), r8(0x8EFE), r8(0x8F01), r8(0x8EFF), r8(0x8F00), r8(0x8F12)) }
    for l = 0, 4 do
        t[#t + 1] = "/"
        local a, n = r16(0x986D + 2 * l), 0
        while a ~= 0 and n < 80 do
            local o = a - 2
            local h = {}
            for _, i in ipairs({ 4, 5, 6, 7, 8, 9, 10, 11, 12, 15, 16, 17 }) do
                if i > 10 and r8(o + 9) & 2 ~= 0 then break end     -- not used in an upper half
                h[#h + 1] = string.format("%02x", r8(o + i))
            end
            t[#t + 1] = id(o) .. ":" .. table.concat(h)
            a = r16(a); n = n + 1
        end
    end
    out:write(table.concat(t, " "), "\n")
end
local function go(pc) cpu.state["SP"].value = 0xFFF0; cpu.state["PC"].value = pc end
local function setup()
    number = number + 1
    if number > #cases then out:close(); m:exit(); return end
    out:write("case ", number - 1, "\n")
    for i = 0x5B00, 0xFFFF do w8(i, image:byte(i + 1)) end
    for i, b in ipairs({ 0xC9 }) do w8(0x8670, b) end          -- no sound
    w8(0x8638, 0xAF); w8(0x8639, 0xC9)
    w8(0x8691, 0xC9)
    for i = 0x66EE, 0x66F0 do w8(i, 0) end
    for i = 0x65BE, 0x65C0 do w8(i, 0) end                     -- no keys
    for i, a in ipairs({ 0x703E, 0x7E51, 0x65CC }) do w8(a, 0xC9) end   -- no waits
    -- call 6E1A: set up; call 6E20: a new game; then wait
    for i, b in ipairs({ 0xF3, 0x31, 0xF0, 0xFF, 0xCD, 0x1A, 0x6E, 0xCD, 0x20, 0x6E, 0x32, 0x00, 0x40, 0x18, 0xFE }) do w8(0x57E0 + i, b) end
    stage = 1
    go(0x57E1)
end
local function begin()
    local c = cases[number]
    if shots then
        for a = 0x4000, 0x57FF do w8(a, 0) end
        w8(0x6E69, 0xC9)
    end
    stage = 2; pass = 0; seed = c[6]; quiet = 0
    w8(0x658B, c[1] & 255); w8(0x658C, c[1] >> 8)
    w8(0x7BF9, c[2]); w8(0x7BFA, c[3]); w8(0x7BFB, c[4])
    w8(0x8EFD, c[5]); w8(0x8F01, 0x99); w8(0x9B05, 5)
    cpu.state["SP"].value = 0xFFF4
    cpu.state["PC"].value = 0x65B3
end
local times
T = mem:install_write_tap(0x658E, 0x658E, "pass", function(_, v)
    local pc = cpu.state["PC"].value
    if stage ~= 2 or pc < 0x8000 then return end
    if shots and pass == 0 then shots:write(mem:read_range(0x4000, 0x57FF, 8)) end
    dump(); quiet = 0
    if times then times:write(string.format('%d %04x %d %.6f\n', number, r16(0x658B), pass, m.time:as_double())) end
    pass = pass + 1
    if pass > cases[number][7] then stage = 3; return end
    if pass % 8 == 1 then seed = (seed * 1103515245 + 12345) & 0xFFFFFFFF end
    local k = seed >> 16
    w8(0x658F, 0xE0 | (k & 0x1F))
    w8(0x6591, (k >> 8 & 7) == 0 and 0xFF or 0)
    w8(0x6592, 0)
end)
-- BATMAN_TIMES: a file for the time of each pass, without its wait
times = os.getenv("BATMAN_TIMES") and assert(io.open(os.getenv("BATMAN_TIMES"), "w"))
local frames = 0
F = emu.add_machine_frame_notifier(function()
    frames = frames + 1
    if frames == 100 then
        for i, b in ipairs({ 0xF3, 0x01, 0xFD, 0x7F, 0x3E, 0x10, 0xED, 0x79, 0x18, 0xFE }) do w8(0x8000 + i, b) end
        go(0x8001)
    elseif frames == 102 then setup()
    elseif frames > 102 then
        local pc = cpu.state["PC"].value
        if stage == 1 and pc >= 0x57EE and pc <= 0x57F0 then begin()
        elseif stage == 3 then setup()
        elseif stage == 2 then quiet = quiet + 1; if quiet > 500 then out:write("quiet at pc ", string.format("%04x", pc), "\n"); setup() end
        end
    end
end)
