-- A probe of pinesy-harness: runs the cases of test/rules/ on the Next, with
-- the keys of host.c, and writes the state before each pass as host.c does.
--   BATMAN_MAP, BATMAN_CASES, BATMAN_LOG    as in test/rules/
--   BATMAN_SHOTS   1: a picture after the last pass of each case, in the
--                  snapshot folder, in the order of the cases
local pinesy = ...
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local out = assert(io.open(os.getenv("BATMAN_LOG"), "w"))
local at = {}
for l in io.lines(os.getenv("BATMAN_MAP")) do
    local n, a = l:match("^_(%w[%w_]*)%s+= %$(%x+)")
    if n then at[n] = tonumber(a, 16) & 0xFFFF end
end
local r8, r16 = function(a) return mem:read_u8(a) end, function(a) return mem:read_u16(a) end
local function w8(a, v) mem:write_u8(a, v) end
local cases = {}
for l in io.lines(os.getenv("BATMAN_CASES")) do
    local r, u, v, z, p, s, n = l:match("(%x+) (%x+) (%x+) (%x+) (%x+) (%d+) (%d+)")
    cases[#cases + 1] = { tonumber(r, 16), tonumber(u, 16), tonumber(v, 16), tonumber(z, 16), tonumber(p, 16), tonumber(s), tonumber(n) }
end
for l in io.lines(os.getenv("BATMAN_MAP")) do
    local a = l:match("^__BSS_END_tail%s+= %$(%x+)")
    if a then at.stack_end = tonumber(a, 16) end        -- the stack must not come down to here
end
local shots = os.getenv("BATMAN_SHOTS") == "1"
local SIZE = 19
local number, pass, seed, shot, last, times = 0, 0, 0, 0, 0, {}
local T0 = at.things
local function dump()
    local c = at.counts
    local t = { string.format("%d %04x %02x%02x%02x%02x %02x%02x%02x%02x %d", pass, r16(at.room), r8(at.powers), r8(at.parts),
        r8(at.leaving), r8(at.dying), r8(c), r8(c + 1), r8(c + 2), r8(c + 3), r8(at.hero_list)) }
    for l = 0, 4 do
        t[#t + 1] = "/"
        local a, n = r16(at.first + 2 * l), 0
        while a ~= 0 and n < 80 do
            local h = {}
            for _, i in ipairs({ 4, 5, 6, 7, 8, 9, 10, 11, 12, 15, 16, 17 }) do
                if i > 10 and r8(a + 9) & 2 ~= 0 then break end
                h[#h + 1] = string.format("%02x", r8(a + i))
            end
            t[#t + 1] = (a - T0) // SIZE .. ":" .. table.concat(h)
            a = r16(a); n = n + 1
        end
    end
    out:write(table.concat(t, " "), "\n"); out:flush()
end
-- Is the bank with the rules at 0xC000? Other banks have code there too.
local looking = false              -- its own reads come to the taps too
function rate() end
local function rules_at(a, page)
    page = page or 32
    if looking then return false end
    looking = true
    local same = true
    local n = a - 0xC000
    local there = pinesy.ram_read(0x40000 + (page + (n >> 13)) * 0x2000 + (n & 0x1FFF), 8)
    for i = 0, 7 do if r8(a + i) ~= there:byte(i + 1) then same = false end end
    looking = false
    return same
end
local function next_case()
    rate()
    number = number + 1
    if number > #cases then
        local a = at.stack_end
        while r8(a) == 0xA5 do a = a + 1 end
        out:write("stack ", a - at.stack_end, "\n")
        out:write("short ", r8(at.slots_short), "\n")
        for n, c in pairs(times) do out:write("frames ", n, " ", c, "\n") end
        out:close(); m:exit(); return
    end
    local c = cases[number]
    out:write("case ", number - 1, "\n"); out:flush()
    pass = -1; seed = c[6]
    w8(at.dying, 1)             -- the pass ends with a new room
    fresh = c
end
S = mem:install_read_tap(at.room_start, at.room_start, "room", function()
    if not fresh or cpu.state["PC"].value ~= at.room_start or not rules_at(at.room_start) then return end
    local c = fresh
    fresh = nil
    w8(at.room, c[1] & 255); w8(at.room + 1, c[1] >> 8)
    w8(at.start_u, c[2]); w8(at.start_v, c[3]); w8(at.start_z, c[4])
    w8(at.powers, c[5]); w8(at.counts + 1, 0x99); w8(at.leaving, 5)
end)
shows = 0
local waits = false
R = mem:install_read_tap(at.pass_run, at.pass_run, "pass", function()
    if cpu.state["PC"].value ~= at.pass_run or number > #cases or not rules_at(at.pass_run) then return end
    if number == 0 then
        for i, b in ipairs({ 0xAF, 0x6F, 0x67, 0xC9 }) do w8(at.tune_busy + i - 1, b) end      -- never, as in host.c
        for a = at.stack_end, cpu.state["SP"].value - 40 do w8(a, 0xA5) end
        next_case()
        return
    end
    if waits then waits = false; next_case(); return end
    pass = pass + 1
    dump()
    local f = r8(at.frames)
    if pass > 1 then
        local n = (f - last) & 255
        times[n] = (times[n] or 0) + 1
        -- a pass with a new room or a page is not play
        if r16(at.room) == room_before and r8(at.leaving) & 0x7F == 0 and not (dying_before and r8(at.dying) == 0) then total = (total or 0) + n; played = (played or 0) + shows - shows_before end
    end
    last = f
    room_before = r16(at.room); dying_before = r8(at.dying) > 0; shows_before = shows
    if pass == cases[number][7] then
        if not shots then next_case(); return end
        shot = r8(at.queued) + 1    -- the last picture of the pass can still wait
        waits = true
    end
    if (pass + 1) % 8 == 1 then seed = (seed * 1103515245 + 12345) & 0xFFFFFFFF end
    local k = seed >> 16
    w8(at.key_dirs, 0xE0 | (k & 0x1F))
    w8(at.key_carry, (k >> 8 & 7) == 0 and 0xFF or 0)
end)
-- How many frames show a new picture, for each case.
V = mem:install_read_tap(at.show_next, at.show_next, "show", function()
    if cpu.state["PC"].value == at.show_next and r8(at.queued) > 0 then shows = shows + 1 end
end)
function rate()
    local c = cases[number]
    if c and number > 0 then out:write(string.format("rate %04x %d %d %d\n", c[1], played or 0, total or 0, (r8(at.slots_short) - (short or 0)) & 255)) end
    shows = 0; played = 0; total = 0; short = r8(at.slots_short)
end
-- What a pass ends with is on the screen in the frame after it.
F = emu.add_machine_frame_notifier(function()
    if shot > 0 then
        shot = shot - 1
        if shot == 0 then m.video:snapshot() end
    end
end)
-- ENTER in the menus
local t0 = 0
G = emu.add_machine_frame_notifier(function()
    if number > 0 or m.time:as_double() < 14 then return end
    w8(at.chance_calls, 0); w8(at.chance_calls + 1, 0)
    if m.time:as_double() > 30 then
        out:write(string.format("not started: pc %04x frames %d room %04x\n", cpu.state["PC"].value, r8(at.frames), r16(at.room)))
        out:close(); m:exit()
    end
    t0 = t0 + 1
    local f = m.ioport.ports
    for _, p in pairs(f) do
        local k = p.fields["ENTER"]
        if k then if t0 % 40 < 6 then k:set_value(1) else k:clear_value() end end
    end
end)
