-- Replay the same inputs relative to the first frame of stage 1 on both boards.
local mem=manager.machine.devices[":maincpu"].spaces["program"]
local cps=manager.machine.system.name=="ffight"
local base=cps and 0xff0000 or 0x100000
local function word(i) return mem:read_u16(base+i) end
local keys={}
for _,port in pairs(manager.machine.ioport.ports) do
    for _,field in pairs(port.fields) do keys[field.name]=field end
end
local function press(name,on) keys[name]:set_value(on and 1 or 0) end
local fighter=tonumber(os.getenv("CHOICE"))
local n,j=0,0
local f=io.open((cps and "cps" or "neo")..fighter..".csv","w")
emu.register_frame_done(function()
    n=n+1
    if cps then
        press("Coin 1",n%120<6 and n<420)
        press("1 Player Start",n==601)
    else
        press("Coin 1",n>=50 and n<55)
        press("1 Player Start",n>=140 and n<145)
    end
    local active=word(0x8000)==6 and word(0x80be)==0
    if active then j=j+1 end
    local attack=j==380 or j==397 or j==418 or j==435 or j==525 or j==650 or (j>680 and j%30<3)
    if not active then attack=cps and (n>360 and n<550 and n%30<6 or n==750) or not cps and n==400 end
    press(cps and "P1 Button 1" or "P1 A",attack)
    press(cps and "P1 Button 2" or "P1 B",j==510 or j==650)
    local select=n-(cps and 685 or 255)
    press("P1 Right",j>=290 and j<=350 or j>680 or j==0 and
        (fighter>=1 and select==0 or fighter==2 and select==38))
    if active and j<=1050 then
        if j==300 then assert(mem:read_u8(base+0x857c)==fighter) end
        f:write(string.format("%d,%d,%d,%d,%d,%d,%d,%d,%d\n",j,word(0x856a),word(0x856e),word(0x8572),word(0x8576),word(0x8580),word(0x858a),word(0x858e),word(0x8412)))
        if j%30==0 then f:flush() end
        if j==1050 then f:close() end
    end
end)
