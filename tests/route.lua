-- MAME snapshot on exit should show the last scene at I-35.
local addr = {}
for line in io.lines("symbols.txt") do
    local address, name = line:match("^(%x+) %a tour_(%w+)")
    if address then addr[name] = tonumber(address, 16) end
end
local cpu = manager.machine.devices[":maincpu"].spaces["program"]
local function read(name) return cpu:read_u16(addr[name]) end
assert(read("ready") == 0x6a54 and read("x") == 0, "Lamar boot")
if addr.checks then
    assert(read("checks") == 31 and read("ae") == 255 and read("cases") == 378, "AE checks")
end
local joy = manager.machine.ioport.ports[":edge:joy:JOY1"].fields
joy["P1 Right"]:set_value(1)
joy["P1 B"]:set_value(1)
local previous, steps, held = 0, 0, 0
emu.register_frame_done(function()
    local x = read("x")
    if x ~= previous then
        assert(x-previous == 4, "camera step at " .. x)
        previous, steps = x, steps+1
    end
    if x == 11968 then
        assert(read("stage") == 0x502 and steps == 2992, "east stop")
        held = held + 1
        if held == 60 then
            print("MAME route passed, 2992 forward steps and stable I-35 stop")
        end
    end
end)
