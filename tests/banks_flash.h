/* a NOR flash for tests/banks_test.c: writes only clear bits; after `cut` more operations the power is gone */
static uint8_t nor[0x100000];
static uint8_t flash_ok = 1;
static uint32_t cut = ~0u;
#define BANKS_CUT(n) (cut = (n))
#define BANKS_FLASH() memset(nor, 0xFF, sizeof nor)
static int st_read(uint32_t off, void *dst, uint32_t n) { memcpy(dst, nor + off, n); return 0; }
static int st_erase(uint32_t off)
{
    if (off < 0xA0000u || off >= 0xDC000u) { puts("ERASE OUTSIDE THE BANKS"); exit(1); }
    if (!cut) return -1;
    if (cut != ~0u) cut--;
    memset(nor + off, 0xFF, cut ? 4096 : 1000);        /* (the last one: torn) */
    return cut ? 0 : -1;
}
static int st_prog(uint32_t off, const void *src, uint32_t n)
{
    uint32_t i;
    if (!cut) return -1;
    if (cut != ~0u) cut--;
    for (i = 0; i < (cut ? n : n / 2u); i++) nor[off + i] &= ((const uint8_t *)src)[i];
    return cut ? 0 : -1;
}
static uint32_t irq_save(void) { return 0; }
static void irq_restore(uint32_t f) { (void)f; }
static uint32_t fl_jedec_ram(void) { return 0x856014u; }
static void fl_plain_window_init(void) {}
#define FL_FAR(fn) (fn)
#include "../firmware/src/storage.c"
