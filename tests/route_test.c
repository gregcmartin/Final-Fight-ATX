#include "route.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    const unsigned counts[] = {3, 4, 3, 2, 1, 3};
    for (unsigned camera = 0; camera <= SIXTH_END; ++camera) {
        SixthScene s = sixth_scene(camera);
        assert(sixth_camera(s.level, s.sublevel, s.distance, s.travel) == (int)camera);
    }
    int x = 0;
    for (int i = 0; i < 6; ++i) {
        for (unsigned j = 0; j < counts[i]; ++j) {
            assert(sixth_camera(i, j, 0, 65535) == x);
            int start = x;
            for (unsigned distance = 1; distance <= 65535; distance++) {
                int next = sixth_camera(i, j, distance, 65535);
                assert(next >= x && next <= x + 1);
                x = next;
            }
            assert(sixth_camera(i, j, 500, 400) == x);
            assert(sixth_camera(i, j, 0, 0) == (start + x) / 2);
        }
        assert(sixth_camera(i, counts[i], 0, 0) == -1);
    }
    assert(x == SIXTH_END);
    assert(sixth_camera(6, 0, 0, 0) == 7 * 768 - 320);
    assert(sixth_camera(7, 0, 0, 0) == 12 * 768 - 320);
    assert(sixth_camera(7, 1, 0, 0) == -1);
    assert(sixth_camera(8, 0, 0, 0) == -1);
    puts("16 ordered sublevels, two fixed bonus views, invalid scene rejection passed");
}
