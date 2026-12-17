// Loaded through a Go build overlay. Only controller input drives the cart.
package neogeo

import (
	"bytes"
	"encoding/binary"
	"fmt"
	"os"
	"path/filepath"
	"strconv"
	"strings"
	"testing"

	"github.com/gregcmartin/goneogeo/internal/romset"
)

func TestSixthStreet(t *testing.T) {
	dir := os.Getenv("SIXTH_DIR")
	symbols, err := os.ReadFile(filepath.Join(dir, "build/symbols.txt"))
	if err != nil {
		t.Fatal(err)
	}
	offsets := map[string]int{}
	for _, line := range strings.Split(string(symbols), "\n") {
		f := strings.Fields(line)
		if len(f) == 3 && strings.HasPrefix(f[2], "tour_") {
			n, err := strconv.ParseUint(f[0], 16, 32)
			if err != nil {
				t.Fatal(err)
			}
			offsets[f[2]] = int(n) - 0x100000
		}
	}
	cart, err := romset.Open(*cartFlag)
	if err != nil {
		t.Fatal(err)
	}
	region := os.Getenv("SIXTH_REGION")
	if region == "" {
		region = "euro"
	}
	bios, err := romset.LoadBIOS(*cartFlag, *biosFlag, region, nil)
	if err != nil {
		t.Fatal(err)
	}
	sys, err := Build(cart, bios, Config{Region: region})
	if err != nil {
		t.Fatal(err)
	}
	read := func(name string) int {
		addr, ok := offsets["tour_"+name]
		if !ok {
			t.Fatal("missing symbol", name)
		}
		return int(binary.BigEndian.Uint16(sys.RAM[addr:]))
	}
	frame := 0
	audio := make([]int16, 4096)
	var compare func(x, tick, animation int)
	step := func(keys byte) {
		// The game publishes a new camera in VBlank. The next field displays it.
		x, tick, anim := read("x"), read("tick")-1, int(sys.Video.autoAnimCounter&3)
		sys.P1 = ^keys
		sys.RunFrame()
		for sys.YM.ReadSamples(audio) > 0 {
		}
		frame++
		if compare != nil {
			compare(x, tick, anim)
		}
	}
	shot := func(name string) { writePNG(t, sys, filepath.Join(*shotDir, name+".png")) }
	for frame < 1200 && read("ready") != 0x6a54 {
		step(0)
	}
	t.Logf("bios=%s boot=%d PC=%06x x=%d tick=%d", bios.Tag, frame, sys.CPU.PC, read("x"), read("tick"))
	if read("ready") != 0x6a54 {
		shot("boot")
		t.Fatal("no cartridge entry")
	}
	for n := 0; n < 10; n++ {
		step(0)
	}
	if os.Getenv("SIXTH_EXPECTED") != "" {
		digest := fmt.Sprintf("%08x", binary.BigEndian.Uint32(sys.RAM[offsets["tour_digest"]:]))
		t.Logf("AE flags=%x cases=%d digest=%s", read("ae"), read("cases"), digest)
		if read("ae") != 0xff || read("cases") != 378 || digest != os.Getenv("SIXTH_EXPECTED") {
			t.Fatalf("AE scene hooks disagree with the source tables, expected digest %s", os.Getenv("SIXTH_EXPECTED"))
		}
		for id, name := range []string{"guy", "cody", "haggar"} {
			raw, err := os.ReadFile(filepath.Join(os.Getenv("AE_DIR"), "palettes/pal_"+name+"_sprite.bin"))
			if err != nil || len(raw) != 7*32 {
				t.Fatalf("%s palette file: %v", name, err)
			}
			for variant := 0; variant < 7; variant++ {
				base := uint32((160 + 7*id + variant) * 16)
				if sys.Video.PaletteRead(base) != 0 {
					t.Fatal("transparent pen")
				}
				for pen := 0; pen < 15; pen++ {
					c := binary.BigEndian.Uint16(raw[32*variant+2*pen:])
					var want uint16
					for shift := 0; shift <= 8; shift += 4 {
						component := ((c >> shift) & 15) * 31
						expanded := (component + 7) / 15
						want |= (expanded>>1)<<shift | (expanded&1)<<(12+shift/4)
					}
					if sys.Video.PaletteRead(base+1+uint32(pen)) != want {
						t.Fatalf("%s palette %d pen %d", name, variant, pen)
					}
				}
			}
		}
		t.Log("all 21 sprite palettes match the Neo Geo video RAM")
		if read("checks") != 31 {
			t.Fatalf("68000 AE camera checks: %05b", read("checks"))
		}
	}
	shot("lamar")
	if read("x") != 0 || read("tick") < 8 {
		t.Fatal("viewer stalled")
	}
	// Capture the complete trip, optional raw video from the native framebuffer.
	var raw *os.File
	if path := os.Getenv("SIXTH_VIDEO"); path != "" {
		raw, err = os.Create(path)
		if err != nil {
			t.Fatal(err)
		}
		defer raw.Close()
	}
	const end = 16*768 - 320
	stages := []int{0, 1, 2, 0x100, 0x101, 0x102, 0x103, 0x200, 0x201, 0x202, 0x300, 0x301, 0x400, 0x500, 0x501, 0x502}
	checkScene := func(x int) {
		if read("stage") != stages[x/768] {
			t.Fatalf("wrong scene at %d: %04x", x, read("stage"))
		}
	}
	visited := 0
	last := 0
	idle := 0
	compare = referenceScreen(t, sys, dir)
	writeFrame := func() {
		if raw != nil {
			if _, err = raw.Write(sys.Frame()); err != nil {
				t.Fatal(err)
			}
		}
	}
	writeFrame()
	for read("x") < end && frame < 6000 {
		step(InRight | InB)
		x := read("x")
		checkScene(x)
		if x-last != 4 {
			if x != last {
				t.Fatalf("camera jumped %d to %d", last, x)
			}
			idle++
		}
		writeFrame()
		if x/768 == visited && x%768 >= 8 {
			shot(fmt.Sprintf("%02d-sign", visited))
			visited++
		}
		if x%768 == 232 || x%768 == 444 || x%768 == 600 {
			shot(fmt.Sprintf("%02d-%03d", x/768, x%768))
		}
		last = x
	}
	for n := 0; n < 5; n++ {
		step(InRight)
		writeFrame()
	}
	shot("i35")
	if read("x") != end || visited != 16 || idle != 0 {
		t.Fatalf("end=%d blocks=%d", read("x"), visited)
	}
	east := bytes.Clone(sys.Frame())
	for n := 0; n < 38; n++ {
		step(0)
	}
	if bytes.Equal(east, sys.Frame()) { // animation may have wrapped
		for n := 0; n < 10; n++ {
			step(0)
		}
		if bytes.Equal(east, sys.Frame()) {
			t.Fatal("missing hardware animation")
		}
	}
	for want := end - 4; want >= 0; want -= 4 {
		step(InLeft | InB)
		if read("x") != want {
			t.Fatalf("reverse camera at %d, expected %d", read("x"), want)
		}
		checkScene(want)
	}
	step(0)
	step(InLeft | InB)
	if read("x") != 0 {
		t.Fatal("west stop")
	}
	step(InRight)
	step(0)
	step(InLeft)
	if read("x") != 0 {
		t.Fatal("single pixel reverse")
	}
	sys.P2 = ^byte(InLeft | InA)
	step(InRight | InB)
	input2 := func() int { return int(binary.BigEndian.Uint16(sys.RAM[offsets["tour_input"]+2:])) }
	if read("input")&255 != 0x21 || input2()&255 != 0x12 {
		t.Fatal("P1/P2 inputs")
	}
	sys.P2 = 255
	step(0)
	if read("input") != 0x2100 || input2() != 0x1200 {
		t.Fatal("P1/P2 previous inputs")
	}
	step(InD)
	step(0)
	if read("x") != 0 {
		t.Fatal("home")
	}
	step(InC)
	step(0)
	if read("x") != 768 {
		t.Fatal("next block")
	}
	for i, key := range []byte{InUp, InDown} {
		step(key)
		step(key)
		if read("x") != []int{5056, 8896}[i] || read("stage") != (6+i)<<8 {
			t.Fatalf("bonus view %d at %d stage %04x", i, read("x"), read("stage"))
		}
		shot(fmt.Sprintf("bonus-%d", i+1))
		step(key)
		step(0)
		step(0)
		if read("x") != 768 {
			t.Fatal("bonus return")
		}
		checkScene(768)
	}
	step(InA)
	step(0)
	step(InA)
	if read("x") != 770 {
		t.Fatal("autopan")
	}
	// Park at Lamar for a complete signal cycle, including every countdown digit.
	step(InD)
	for n := 0; n < 1024; n++ {
		step(0)
	}
	// Sweep every possible sub-tile alignment, including both screen edges.
	step(InA)
	for x := 1; x <= end; x++ {
		if read("x") != x {
			t.Fatalf("autopan at %d expected %d", read("x"), x)
		}
		checkScene(x)
		step(0)
	}
	if read("x") != end {
		t.Fatal("autopan east stop")
	}
	t.Logf("verified all %d distinct camera positions", end+1)
	t.Logf("blocks=%d end=%d idle=%d frames=%d", visited, end, idle, frame)
}

// Reconstruct a flat map from the two graphics chips. This deliberately
// bypasses the 68000 strip cache, sprite positioning and emulator tile decoder.
func referenceScreen(t *testing.T, sys *System, dir string) func(int, int, int) {
	file := func(name string) []byte {
		buf, err := os.ReadFile(filepath.Join(dir, "build", name+".bin"))
		if err != nil {
			t.Fatal(err)
		}
		return buf
	}
	c1, c2, tilemap := file("c1"), file("c2"), file("map")
	pen := func(tile, x, y int) int {
		i := tile*64 + 2*y + 32*(1-x/8)
		bit := x % 8
		return int(c1[i]>>bit&1 | (c1[i+1]>>bit&1)<<1 | (c2[i]>>bit&1)<<2 | (c2[i+1]>>bit&1)<<3)
	}
	const width = 16 * 768
	var street [4][]byte
	for frame := range street {
		pixels := make([]byte, 4*width*224)
		for pos := 0; pos < len(tilemap); pos += 4 {
			tile := int(binary.BigEndian.Uint16(tilemap[pos:]))
			if tilemap[pos+3]&4 != 0 {
				tile += frame
			}
			base := int(tilemap[pos+2]) * 16
			left, top := pos/4/14*16, pos/4%14*16
			for y := 0; y < 16; y++ {
				for x := 0; x < 16; x++ {
					idx := 4 * ((top+y)*width + left + x)
					binary.BigEndian.PutUint32(pixels[idx:], sys.Video.pens[0][base+pen(tile, x, y)])
				}
			}
		}
		street[frame] = pixels
	}
	want := make([]byte, 320*224*4)
	draw := func(tile, left, top int) {
		for y := 0; y < 16; y++ {
			for x := 0; x < 16; x++ {
				c := pen(tile, x, y)
				if c == 0 || left+x < 0 || left+x >= 320 {
					continue
				}
				idx := 4 * ((top+y)*320 + left + x)
				binary.BigEndian.PutUint32(want[idx:], sys.Video.pens[0][181*16+c])
			}
		}
	}
	return func(camera, tick, animation int) {
		for y := 0; y < 224; y++ {
			src := 4 * (width*y + camera)
			copy(want[y*1280:], street[animation][src:src+1280])
		}
		// Place lights by world position, independent of hardware clipping.
		for block := 0; block < 16; block++ {
			x := 768*block - camera
			if x > 320 || x < -96 {
				continue
			}
			pole, light := 9, 76
			if block%2 == 1 {
				pole, light = 86, 19
			}
			phase := (tick + 640 + 331*block) % 1024
			color, walk := 0, 0x3ff4
			if phase < 480 {
				color = 2
				if phase < 120 {
					walk = 0x3ff3
				} else {
					walk = 0x3ff5 + 6 - (phase-120)/60
				}
			} else if phase < 600 {
				color = 1
			}
			draw(0x3ff0+color, x+light-7, 62+8*color)
			draw(walk, x+pole-7, 101)
		}
		if !bytes.Equal(sys.Frame(), want) {
			writePNG(t, sys, filepath.Join(*shotDir, "unexpected.png"))
			for i, v := range want {
				if v != sys.Frame()[i] {
					t.Fatalf("camera=%d tick=%d animation=%d pixel=(%d,%d) expected %x got %x", camera, tick, animation, i/4%320, i/1280, want[i&^3:i&^3+4], sys.Frame()[i&^3:i&^3+4])
				}
			}
		}
	}
}
