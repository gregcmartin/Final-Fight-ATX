package neogeo

import (
	"encoding/binary"
	"fmt"
	"github.com/gregcmartin/goneogeo/internal/m68k"
	"github.com/gregcmartin/goneogeo/internal/romset"
	"os"
	"path/filepath"
	"strconv"
	"testing"
)

func TestWorld(t *testing.T) {
	cart, e := romset.Open(*cartFlag)
	if e != nil {
		t.Fatal(e)
	}
	region := os.Getenv("SIXTH_REGION")
	if region == "" {
		region = "euro"
	}
	bios, e := romset.LoadBIOS(*cartFlag, *biosFlag, region, nil)
	if e != nil {
		t.Fatal(e)
	}
	s, e := Build(cart, bios, Config{Region: region})
	if e != nil {
		t.Fatal(e)
	}
	w := func(a int) uint16 { return binary.BigEndian.Uint16(s.RAM[a:]) }
	audio := make([]int16, 4096)
	var n int
	var video, pcm *os.File
	if os.Getenv("VIDEO") != "" {
		video, e = os.Create(filepath.Join(*shotDir, "video.rgba"))
		if e != nil {
			t.Fatal(e)
		}
		defer video.Close()
		pcm, e = os.Create(filepath.Join(*shotDir, "sound.s16"))
		if e != nil {
			t.Fatal(e)
		}
		defer pcm.Close()
	}
	peak := 0
	stage := os.Getenv("SCENE")
	var injected bool
	// SCENE is an explicit test-only entry point. The ordinary fighter and video
	// runs send controller input exclusively and never alter game memory.
	var selected uint16
	if stage != "" {
		v, err := strconv.ParseUint(stage, 16, 16)
		if err != nil {
			t.Fatal(err)
		}
		selected = uint16(v)
	}
	{
		var hist [32]uint32
		h := 0
		s.CPU.OnStep = func(c *m68k.CPU) {
			if stage != "" && !injected && c.PC == 0x4d36 {
				binary.BigEndian.PutUint16(s.RAM[0x80be:], selected)
				if selected >= 0x600 {
					s.RAM[0x8122] = 1
				}
				injected = true
			}
			if (c.PC >= 0xc00408 && c.PC <= 0xc00426 || c.PC == 0x7c0e || c.PC == 0xc00402) && n > 300 {
				t.Fatalf("exception %x n%d hist %x %x A%x D%x", c.PC, n, hist[h:], hist[:h], c.A, c.D)
			}
			hist[h] = c.PC
			h = (h + 1) & 31
		}
	}
	variant := os.Getenv("FIGHTER")

	wantID := map[string]byte{"": 0, "cody": 1, "haggar": 2, "team": 1}[variant]
	players := byte(1)
	if variant == "team" {
		players = 3
	}
	var lastX, maxX uint16
	var states [256]bool
	var hits, walk, air, sound, loaded bool
	limit := 2200
	if video != nil {
		limit = 2930
	}
	if os.Getenv("LONG") != "" {
		limit = 13500
	}
	transitions := os.Getenv("TRANSITIONS") != ""

	// In this separate stress test, advance each normal room by raising the
	// World exit flag. Let its own intermissions and both bonus games run.
	route := []uint16{0, 1, 2, 0x100, 0x101, 0x102, 0x103, 0x600, 0x200, 0x201, 0x202, 0x300, 0x301, 0x700, 0x400, 0x500, 0x501, 0x502}
	step := 0
	camera := 0
	endSeen := false
	if transitions {
		limit = 33000
		a, err := strconv.ParseUint(os.Getenv("STREET_X"), 16, 32)
		if err != nil {
			t.Fatal(err)
		}
		camera = int(a & 65535)
		variant = "route"
	}
	var oldScene, oldState uint16
	age := 0
	dead := 0
	var continueScene uint16
	resume := os.Getenv("RESUME") != ""
	for n = 0; n < limit; n++ {
		s.P1 = 255
		s.Status = 255
		s.StartSel = 255
		if n >= 360 && n < 365 {
			s.Status = 254
		}
		if n >= 460 && n < 463 {
			s.StartSel = 254
			if variant == "team" {
				s.StartSel = 251
			}
		}
		if variant == "team" && n >= 408 && n < 412 {
			s.Status = 254
		}
		if (variant == "cody" || variant == "haggar" || variant == "team") && n >= 595 && n < 599 {
			s.P1 &^= InRight
		}
		if variant == "haggar" && n >= 670 && n < 674 {
			s.P1 &^= InRight
		}
		if n > 760 && n%24 < 4 {
			s.P1 &^= InA
		}
		if n > 1150 {
			s.P1 &^= InRight
		}
		if variant == "team" {
			s.P2 = 255
			if n > 760 && n%46 < 4 {
				s.P2 &^= InA
			}
			if n > 1150 {
				s.P2 &^= InRight
			}
		}
		if n >= 1300 && n < 1303 {
			s.P1 &^= InB
		}
		if n > 1500 && dead == 0 && s.RAM[0xd3a8] != 0 {
			dead = n
			continueScene = w(0x80be)
			t.Logf("last life %d", n)
		}
		if dead != 0 {
			if n-dead < 420 && (n-dead)%60 == 0 {
				t.Logf("continue +%d phase %x/%x count %d scene %x cred %d actor %x", n-dead, w(0x1578), w(0x157a), w(0x1590), w(0x80be), w(0x804c), w(0x8568))
				writePNG(t, s, filepath.Join(*shotDir, fmt.Sprintf("%scontinue%d.png", variant, n-dead)))
			}
			if resume && n-dead == 300 && (s.RAM[0x8568] == 0 || w(0x80be) != continueScene) {
				t.Fatal("failed to continue")
			}
			if resume && n-dead >= 70 && n-dead < 76 {
				s.Status = 254
			}
			if resume && n-dead >= 116 && n-dead < 121 {
				s.StartSel = 254
			}
		}
		if transitions {
			scene, state := w(0x80be), w(0x8000)
			if oldScene != scene || oldState != state {
				t.Logf("STEP %d scene %x state %d exit %d x %d pc%x", n, scene, state, s.RAM[0x8129], w(0x8412), s.CPU.PC)
				if scene != oldScene {
					age = 0
				}
				if state == 6 && n > 400 && scene < 0x600 || state == 14 {
					if step >= len(route) || route[step] != scene {
						t.Fatalf("unexpected transition at %d to %x", step, scene)
					}
					step++
				}
				oldScene = scene
				oldState = state
			}
			if n > 400 && state == 6 && scene < 0x600 {
				age++
				// Exercise the endpoint on the actual cartridge display.
				if scene == 0x502 && age >= 670 && age < 695 {
					binary.BigEndian.PutUint16(s.RAM[0x8412:], 0x3240)
					if !endSeen && age >= 682 && w(camera) == 11968 {
						endSeen = true
						writePNG(t, s, filepath.Join(*shotDir, "route-end.png"))
					}
				}
				if age > 700 {
					s.RAM[0x8129] = 0x80
				}
			}
			if scene == 0x503 {
				if !endSeen || step != len(route) {
					t.Fatalf("only %d scenes, I-35 %v", step, endSeen)
				}
				t.Logf("passed accelerated transitions for %d scenes and I-35 camera", step)
				return
			}
		}
		s.RunFrame()
		if n == 395 && w(0x804c) == 0 {
			t.Fatal("credit missing")
		}
		if n == 705 && (w(0x8000) != 2 || s.RAM[0x807f] != players) {
			t.Fatalf("select state %x players %d", w(0x8000), s.RAM[0x807f])
		}
		if n == 1000 {
			state := uint16(6)
			if selected >= 0x600 {
				state = 14
			}
			loaded = w(0x8000) == state && w(0x80be) == selected && s.RAM[0x857c] == wantID && (stage == "" || injected)
			if !loaded || players == 3 && s.RAM[0x863c] != 2 {
				t.Fatalf("scene %x state %x fighter %d partner %d", w(0x80be), w(0x8000), s.RAM[0x857c], s.RAM[0x863c])
			}
			lastX = w(0x856e)
		}
		if n > 1150 && n < 2200 {
			if w(0x856e) > maxX {
				maxX = w(0x856e)
			}
			if w(0x856a)>>8 == 2 {
				states[s.RAM[0x856b]] = true
				hits = hits || states[0x14]
				walk = walk || states[0x0a]
				air = air || w(0x8572) > w(0x8576)+8
			}
		}
		if n%1000 == 0 && n > 0 {
			t.Logf("frame %d scene %x state %x P1 %d x %d P2 x %d scroll %d", n, w(0x80be), w(0x8000), s.RAM[0x857c], w(0x856e), w(0x862e), w(0x8412))
		}
		if video != nil && n >= 290 {
			if _, e := video.Write(s.Frame()); e != nil {
				t.Fatal(e)
			}
		}
		for got := s.YM.ReadSamples(audio); got > 0; got = s.YM.ReadSamples(audio) {
			if pcm != nil && n >= 290 {
				if e := binary.Write(pcm, binary.LittleEndian, audio[:got]); e != nil {
					t.Fatal(e)
				}
			}
			for _, v := range audio[:got] {
				if int(v) > peak {
					peak = int(v)
				}
			}
		}
		if n%120 == 0 {
			if n >= 1320 && peak > 256 {
				sound = true
			}
			peak = 0
		}
		if n == 300 || n == 390 || n == 550 || n == 705 || n == 1000 || n == 1320 || n >= 900 && n <= 2850 && n%150 == 0 || n%1000 == 0 && n >= 3000 {
			writePNG(t, s, filepath.Join(*shotDir, fmt.Sprintf("%sng%d.png", variant+stage, n)))
		}
	}
	if transitions {
		t.Fatal("route incomplete")
	}
	if resume && dead == 0 {
		t.Fatal("continue screen was never exercised")
	}
	if !loaded || !sound {
		t.Fatalf("loaded %t combat sound %t", loaded, sound)
	}
	if stage == "" && (!hits || !walk || maxX <= lastX) {
		t.Fatalf("attack %t walk %t range %d..%d", hits, walk, lastX, maxX)
	}
	if stage == "600" && s.RAM[0x1300] == 0 {
		t.Fatal("car damage missing")
	}
	t.Logf("passed %s %s stage %04x team %d x=%d..%d airborne=%t sound=%t Hz=%d", region, variant, selected, players, lastX, maxX, air, sound, s.YM.SampleRate())
}
