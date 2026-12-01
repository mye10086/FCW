#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#include "crc8.h"

static void test_standard_vector(void)
{
    const uint8_t data[] = {
        '1', '2', '3', '4', '5', '6', '7', '8', '9'
    };

    /* The standard CRC-8/SMBUS check value is 0xF4. */
    assert(crc8_calculate(data, sizeof(data)) == 0xF4u);
}

static void test_radar_example(void)
{
    const uint8_t data[] = {
        0xAAu, 0x01u, 0x00u, 0x00u,
        0x75u, 0x30u, 0x27u, 0x10u
    };

    /* The first eight radar-frame bytes must produce 0x98. */
    assert(crc8_calculate(data, sizeof(data)) == 0x98u);
}

static void test_modified_byte_changes_crc(void)
{
    uint8_t data[] = {
        0xAAu, 0x01u, 0x00u, 0x00u,
        0x75u, 0x30u, 0x27u, 0x10u
    };

    /* Change one distance byte without updating the stored CRC. */
    data[4] = 0x74u;

    assert(crc8_calculate(data, sizeof(data)) != 0x98u);
}

static void test_empty_input(void)
{
    /* Empty input retains the initial CRC value. */
    assert(crc8_calculate(NULL, 0u) == 0x00u);
}

int main(void)
{
    test_standard_vector();
    test_radar_example();
    test_modified_byte_changes_crc();
    test_empty_input();

    return 0;
}