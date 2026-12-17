-- Extract the static logo and portrait art from the supplied World cartridge.
-- Only the original controls are used. No emulator state is injected.
local cpu=manager.machine.devices[":maincpu"].spaces["program"]
local keys={}
for _,port in pairs(manager.machine.ioport.ports) do
    for _,field in pairs(port.fields) do keys[field.name]=field end
end
local n=0
local screen=manager.machine.screens[":screen"]
local two=os.getenv("TWO")=="1"
local function pulse(name,on) keys[name]:set_value(on and 1 or 0) end
local function save(name) screen:snapshot(name..".png") print("Captured "..name) end
emu.register_frame_done(function()
    n=n+1
    pulse("Coin 1",n%120<6 and n<(two and 550 or 420))
    pulse(two and "2 Players Start" or "1 Player Start",n==601)
    pulse("P1 Button 1",n>360 and n<550 and n%30<6)
    local j=n-740
    if not two then
        pulse("P1 Right",j==0 or j==80)
    else
        pulse("P2 Right",j==0 or j==120 or j==240)
        pulse("P1 Right",j==60 or j==180)
    end
    if n==550 and not two then save("title") end
    if n==700 or (two and j>=0 and j<300 and j%60==40)
       or (not two and (j==40 or j==120)) then
        assert(cpu:read_u16(0xff8000)==2)
        local a=cpu:read_u8(0xff1525)//2
        local b=two and cpu:read_u8(0xff152d)//2 or 3
        save("select"..a..b)
    end
end)
