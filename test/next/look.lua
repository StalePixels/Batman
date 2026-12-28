-- A probe of pinesy-harness: presses keys and writes the state of the game.
--   BATMAN_MAP   the link map     BATMAN_KEYS  "TIME:KEY[:FRAMES] ..."
--   BATMAN_LOG   the file to write     BATMAN_POKES "TIME:NAME+OFFSET=VALUE ..." in
--                hexadecimal but for TIME, or nothing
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
local fields = {}
for tag, port in pairs(m.ioport.ports) do
    for name, f in pairs(port.fields) do fields[name] = fields[name] or f end
end
if os.getenv("BATMAN_FIELDS") then for n in pairs(fields) do out:write("field ", n, "\n") end end
local keys, held = {}, {}
for t, k, n in (os.getenv("BATMAN_KEYS") or ""):gmatch("([%d.]+):([^:%s]+):?(%d*)") do
    keys[#keys + 1] = { tonumber(t), k, tonumber(n) or 5 }
end
local function field(k)
    k = k:gsub("_", " ")
    for name, f in pairs(fields) do
        if name == k or name:match("^" .. k .. "%s") then return f end
    end
end
local pokes = {}
for t, n, o, v in (os.getenv("BATMAN_POKES") or ""):gmatch("([%d.]+):([%w_]+)%+(%x+)=(%x+)") do
    pokes[#pokes + 1] = { tonumber(t), assert(at[n], n) + tonumber(o, 16), tonumber(v, 16) }
end
local last = 0
F = emu.add_machine_frame_notifier(function()
    local t = m.time:as_double()
    for _, p in ipairs(pokes) do
        if t >= p[1] and not p.done then p.done = true; mem:write_u8(p[2], p[3]) end
    end
    for i, k in ipairs(keys) do
        if t >= k[1] and not k.done then
            k.done = true
            local f = field(k[2])
            if f then f:set_value(1); held[#held + 1] = { f, k[3] } else out:write("no key ", k[2], "\n") end
        end
    end
    for i = #held, 1, -1 do
        held[i][2] = held[i][2] - 1
        if held[i][2] < 0 then held[i][1]:clear_value(); table.remove(held, i) end
    end
    if t - last >= 0.5 then
        last = t
        local h = at.things
        out:write(string.format("%.1f pc %04x sp %04x mmu %02x%02x room %04x frames %d hero %02x %02x %02x pic %02x parts %02x saves %d dying %d counts %02x %02x %02x %02x taken %02x lost %02x\n", t, cpu.state["PC"].value,
            cpu.state["SP"].value, 0, 0, mem:read_u16(at.room), mem:read_u8(at.frames), mem:read_u8(h + 5), mem:read_u8(h + 6), mem:read_u8(h + 7), mem:read_u8(h + 8),
            mem:read_u8(at.parts), mem:read_u8(at.saves), mem:read_u8(at.dying), mem:read_u8(at.counts), mem:read_u8(at.counts + 1), mem:read_u8(at.counts + 2),
            mem:read_u8(at.counts + 3), mem:read_u8(at.items_taken), mem:read_u8(at.lives_lost)))
        out:flush()
    end
end)
