#include <assert.h>
#include <stdio.h>
#include "line_follower.h"

static uint8_t mirror(uint8_t mask)
{
    uint8_t result = 0;
    for (int i = 0; i < 8; ++i) result = (result << 1) | ((mask >> i) & 1);
    return result;
}

static Drive repeat(RunControl *control, bool on, uint8_t raw, unsigned ms)
{
    Drive drive = {0};
    for (unsigned i = 0; i < ms; i += CONTROL_MS) {
        drive = control_step(control, on, raw);
    }
    return drive;
}

static void test_start_stop(void)
{
    RunControl control = {0};
    assert(repeat(&control, true, 0x18, 1500).left == 0);
    repeat(&control, false, 0x18, 100);
    assert(repeat(&control, true, 0xFF, 1000).right == 0);
    assert(repeat(&control, true, 0x18, 1500).right == 0);
    repeat(&control, false, 0x18, 100);
    repeat(&control, true, 0x18, 5);
    repeat(&control, false, 0x18, 5);
    assert(repeat(&control, true, 0x18, 995).left == 0);
    assert(repeat(&control, true, 0x18, 5).left > 0);
    assert(repeat(&control, false, 0x18, 5).right == 0);
    assert(repeat(&control, true, 0x18, 1500).right == 0);
    repeat(&control, false, 0xE7, 100);
    assert(repeat(&control, true, 0xE7, 1000).right > 0);
    assert(repeat(&control, true, 0xFF, 250).right == 0);
    assert(repeat(&control, true, 0xE7, 1200).right == 0);
}

int main(void)
{
    test_start_stop();
    Follower a = {0}, b, c;
    assert(!follower_start(&a, 0));
    assert(!follower_start(&a, 255));
    assert(!follower_start(&a, 0x14));
    assert(!follower_start(&a, 0x80));
    assert(follower_start(&a, 0x18));
    Drive drive = follower_step(&a, 0x18);
    assert(drive.left == drive.right && drive.left > 0);
    drive = follower_step(&a, 0x03);
    assert(drive.left < drive.right);
    for (int i = 0; i < 10; ++i) drive = follower_step(&a, 0);
    assert(drive.left == 0 && drive.right > 0);
    drive = follower_step(&a, 0x18);
    assert(drive.left == drive.right && a.running);
    for (int i = 0; i < 100; ++i) drive = follower_step(&a, 0xFF);
    assert(!a.running && drive.left == 0 && drive.right == 0);
    assert(follower_start(&a, 0xE7));
    drive = follower_step(&a, 0x7F);
    assert(drive.left > drive.right);
    for (int i = 0; i < 50; ++i) drive = follower_step(&a, 0xFF);
    assert(!a.running && drive.left == 0 && drive.right == 0);
    drive = follower_step(&a, 0xE7);
    assert(!a.running && drive.left == 0 && drive.right == 0);

    for (int i = 0; i < 256; ++i) {
        assert(line_centered(i) == line_centered(mirror(i)));
        assert(line_centered(i) == line_centered(i ^ 255));
        for (int j = 0; j < 256; ++j) {
            assert(follower_start(&a, 0x18));
            assert(follower_start(&b, 0xE7));
            assert(follower_start(&c, 0x18));
            follower_step(&a, i);
            follower_step(&b, i ^ 255);
            follower_step(&c, mirror(i));
            Drive x = follower_step(&a, j);
            Drive y = follower_step(&b, j ^ 255);
            Drive z = follower_step(&c, mirror(j));
            assert(x.left <= MAX_DUTY && x.right <= MAX_DUTY);
            assert(x.left == y.left && x.right == y.right);
            assert(x.left == z.right && x.right == z.left);
        }
    }
    puts("Line follower tests passed");
}
