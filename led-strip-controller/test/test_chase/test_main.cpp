#include <Chase.h>
#include <unity.h>

namespace {

void assertFrame(const chase::Pixel (&pixels)[3], size_t litIndex) {
    for (size_t i = 0; i < 3; ++i) {
        TEST_ASSERT_EQUAL_UINT8(0, pixels[i].red);
        TEST_ASSERT_EQUAL_UINT8(i == litIndex ? 32 : 0, pixels[i].green);
        TEST_ASSERT_EQUAL_UINT8(0, pixels[i].blue);
    }
}

void testMovesOnStepBoundary() {
    chase::Pixel pixels[3] = {{255, 255, 255}, {255, 255, 255}, {255, 255, 255}};

    chase::render(249, pixels, 3);
    assertFrame(pixels, 0);

    chase::render(250, pixels, 3);
    assertFrame(pixels, 1);
}

void testWrapsToFirstPixel() {
    chase::Pixel pixels[3] = {};

    chase::render(749, pixels, 3);
    assertFrame(pixels, 2);

    chase::render(750, pixels, 3);
    assertFrame(pixels, 0);
}

void testAcceptsEmptyBuffer() {
    chase::render(250, nullptr, 0);
}

}

void setUp() {}
void tearDown() {}

int main() {
    UNITY_BEGIN();
    RUN_TEST(testMovesOnStepBoundary);
    RUN_TEST(testWrapsToFirstPixel);
    RUN_TEST(testAcceptsEmptyBuffer);
    return UNITY_END();
}
