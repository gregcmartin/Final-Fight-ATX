local cpu=manager.machine.devices[":maincpu"]
local mem=cpu.spaces["program"]
local fields={}
for _,port in pairs(manager.machine.ioport.ports) do
    for _,field in pairs(port.fields) do
        fields[field.name]=field
        if field.name:find("Start") or field.name:find("Coin") then print("INPUT",field.name) end
    end
end
local n=0
local function hold(key,on) fields[key]:set_value(on and 1 or 0) end
local function word(a) return mem:read_u16(0x100000+a) end
emu.register_frame_done(function()
    n=n+1
    hold("Coin 1",n>=50 and n<55)
    hold("1 Player Start",n>=140 and n<145)
    hold("P1 A",n>400 and n%24<4)
    hold("P1 Right",n>820)
    if n%120==0 then
        print(string.format('GAME %d pc %x credit %d active %x state %x pos %d scroll %d',n,cpu.state['PC'].value,word(0x804c),word(0x807e),word(0x8000),word(0x856e),word(0x8412)))
    end
    if n==30 or n==300 or n==700 or n==1380 then
        manager.machine.screens[":screen"]:snapshot("world"..n..".png")
    end
    if n==1380 and word(0x8000)==6 and word(0x856e)>330 and word(0x8412)>128 then print("MAME combat passed") end
end)
