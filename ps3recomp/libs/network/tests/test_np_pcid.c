/*
 * np_pcid.c: its rules, and how many numbers this PC has. The numbers themselves are not shown.
 *   in ps3recomp:  clang-cl /nologo /O2 /std:c17 /D_CRT_SECURE_NO_WARNINGS /Fe:test_np_pcid.exe libs/network/tests/test_np_pcid.c
 */
#include "../np_pcid.c"
#include <stdio.h>
static int s_bad;
static void check(int ok, const char* what) { if (!ok) { s_bad++; printf("WRONG: %s\n", what); } }
int main(void)
{
    uint8_t v[16], a[4][16], b[4][16];
    check(number("03000200-0400-0500-0006-000700080009", v) && common(v), "a board without a number");
    static const uint8_t raw[16] = { 0,2,0,3, 0,4, 0,5, 0,6, 0,7,0,8,0,9 }; check(common(raw), "the same as SMBIOS has it");
    check(number("12345678-1234-5678-90AB-CDDEEFAABBCC", v) && common(v), "the other one");
    static const uint8_t raw2[16] = { 0x78,0x56,0x34,0x12, 0x34,0x12, 0x78,0x56, 0x90,0xAB, 0xCD,0xDE,0xEF,0xAA,0xBB,0xCC }; check(common(raw2), "the same as SMBIOS has it, 2");
    check(number("11111111-2222-3333-4444-555555555555", v) && common(v) && number("03020100-0504-0706-0809-0a0b0c0d0e0f", v) && common(v) && number("4c4c4544-0020-2010-8020-a0c04f202020", v) && common(v), "more of them");
    check(number("ffffffffffffffffffffffffffffffff", v) && common(v), "FF"); check(number("00000000-0000-0000-0000-000000000000", v) && common(v), "0");
    check(number("4c4c4544-0042-3510-8054-b7c04f4d3132", v) && !common(v), "a good one"); check(!number("uninitialized", v) && !number("", v) && !number("4c4c4544", v) && !number("4c4c4544-0042-3510-8054-b7c04f4d31321", v), "no number");
    const int n = np_pcid(a), m = np_pcid(b); check(n == m && !memcmp(a, b, (size_t)n * 16), "twice the same"); for (int i = 1; i < n; i++) check(memcmp(a[0], a[i], 16) != 0, "all different");
    printf("%d numbers, %d wrong\n", n, s_bad); return s_bad != 0;
}
