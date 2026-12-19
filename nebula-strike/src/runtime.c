#include "gba.h"

void* memcpy(void* dst, const void* src, u32 n)
{
    u8* d = (u8*)dst;
    const u8* s = (const u8*)src;
    for (u32 i = 0; i < n; i++)
        d[i] = s[i];
    return dst;
}

void* memset(void* dst, int value, u32 n)
{
    u8* d = (u8*)dst;
    for (u32 i = 0; i < n; i++)
        d[i] = (u8)value;
    return dst;
}

void* memmove(void* dst, const void* src, u32 n)
{
    u8* d = (u8*)dst;
    const u8* s = (const u8*)src;
    if (d < s) {
        for (u32 i = 0; i < n; i++)
            d[i] = s[i];
    } else {
        for (u32 i = n; i > 0; i--)
            d[i - 1] = s[i - 1];
    }
    return dst;
}

int memcmp(const void* a, const void* b, u32 n)
{
    const u8* x = (const u8*)a;
    const u8* y = (const u8*)b;
    for (u32 i = 0; i < n; i++) {
        if (x[i] != y[i])
            return x[i] - y[i];
    }
    return 0;
}
