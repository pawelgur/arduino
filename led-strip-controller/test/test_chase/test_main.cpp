#include <Chase.h>
#include <unity.h>

namespace {

constexpr size_t pixelCount = 60;
chase::Pixel pixels[pixelCount];

void assertFrame(size_t firstLit, size_t pastLastLit) {
    for (size_t i = 0; i < pixelCount; ++i) {
        const bool lit = i >= firstLit && i < pastLastLit;
        TEST_ASSERT_EQUAL_UINT8(lit ? 96 : 0, pixels[i].red);
        TEST_ASSERT_EQUAL_UINT8(lit ? 26 : 0, pixels[i].green);
        TEST_ASSERT_EQUAL_UINT8(0, pixels[i].blue);
    }
}

// The line stays put at 24 ms and advances one pixel at 25 ms.
void testMovesOnStepBoundary() {
    chase::render(24, pixels, pixelCount);
    assertFrame(0, 18);

    chase::render(25, pixels, pixelCount);
    assertFrame(1, 19);
}

// The line shrinks as it exits the strip, then restarts at full length.
void testClipsAtEndThenRestarts() {
    chase::render(1075, pixels, pixelCount);
    assertFrame(43, 60);

    chase::render(1499, pixels, pixelCount);
    assertFrame(59, 60);

    chase::render(1500, pixels, pixelCount);
    assertFrame(0, 18);
}

// A zero-pixel frame can be rendered with a null buffer.
void testAcceptsEmptyBuffer() {
    chase::render(25, nullptr, 0);
}

}

void setUp() {}
void tearDown() {}

int main() {
    UNITY_BEGIN();
    RUN_TEST(testMovesOnStepBoundary);
    RUN_TEST(testClipsAtEndThenRestarts);
    RUN_TEST(testAcceptsEmptyBuffer);
    return UNITY_END();
}
