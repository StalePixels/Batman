-- With pass.lua: the time of each part of a pass, in frames. Needs the same
-- variables, and BATMAN_COSTS, the file to write.
local pinesy = ...
assert(loadfile(os.getenv("BATMAN_PASS")))(pinesy)
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local at = {}
for l in io.lines(os.getenv("BATMAN_MAP")) do
    local n, a = l:match("^_(%w[%w_]*)%s+= %$(%x+)")
    if n then at[n] = tonumber(a, 16) & 0xFFFF end
end
local PARTS = { { "pass_run", 32 }, { "hero_run", 32 }, { "pass_show", 34 }, { "movers_frame", 34 }, { "frame_wait", 0 }, { "show_next", 0 }, { "keys_read", 0 }, { "room_paint", 34 } }
local sum, count, most, now, since = {}, {}, {}, nil, 0
TAPS = {}
local busy = false
for _, p in ipairs(PARTS) do
    local a, bank = at[p[1]], p[2]
    TAPS[#TAPS + 1] = mem:install_read_tap(a, a, p[1], function()
        if busy or cpu.state["PC"].value ~= a then return end
        if bank > 0 then
            busy = true
            local n, same = a - 0xC000, true
            local there = pinesy.ram_read(0x40000 + (bank + (n >> 13)) * 0x2000 + (n & 0x1FFF), 6)
            for i = 0, 5 do if mem:read_u8(a + i) ~= there:byte(i + 1) then same = false end end
            busy = false
            if not same then return end
        end
        local t = m.time:as_double() * 50
        if now then
            local d = t - since
            sum[now] = (sum[now] or 0) + d; count[now] = (count[now] or 0) + 1
            most[now] = math.max(most[now] or 0, d)
        end
        now, since = p[1], t
    end)
end
STOP = emu.add_machine_stop_notifier(function()
    local out = io.open(os.getenv("BATMAN_COSTS"), "w")
    for _, p in ipairs(PARTS) do
        if count[p[1]] then out:write(string.format("%-14s %6d times, mean %.3f, most %.3f frames\n", p[1], count[p[1]], sum[p[1]] / count[p[1]], most[p[1]])) end
    end
    out:close()
end)
