-- Isolate one command at a time. The supplied Z80 program, YM2151 and
-- OKI keep running in the source machine while the 68000 is parked.
local cpu=manager.machine.devices[":maincpu"]
local mem=cpu.spaces["program"]
local n,start,stop=0,180,0
local schedule=io.lines("commands.txt")
emu.register_frame_done(function()
    n=n+1
    if n<90 then return end
    cpu.state["PC"].value=0x7c0e
    cpu.state["SR"].value=0x2700
    if n==start then
        local line=schedule()
        if not line then return end
        local cmd,frames=line:match("(%d+) (%d+)")
        stop=n+tonumber(frames)
        mem:write_u16(0x800180,tonumber(cmd))
        print(string.format("CMD %s %.7f",cmd,manager.machine.time:as_double()))
    elseif n==stop then
        mem:write_u16(0x800180,0xf0)
        start=n+32
    elseif n==start+1 or n==stop+1 then
        mem:write_u16(0x800180,0xff)
    end
end)
