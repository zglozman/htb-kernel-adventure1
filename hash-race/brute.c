#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
uint32_t hash(char* buf)
{
    uint32_t r = 0;
    for (int i = 0; i < strlen(buf); i++)
    {
        uint32_t tmp = (r + buf[i]) * 0x401;
        r = tmp ^ (tmp >> 6) ^ buf[i];
    }
    return r;
}
int main()
{
    char buf[5] = { 0 };
    for (uint64_t i = 0; i <= 0xffffffff; i++)
    {
        *(uint32_t*)buf = i & 0xffffffff;
        uint32_t ch = hash(buf);
        if (ch == 0x03319f75 /*|| ch == 0x2ab76467 */)
            printf("Valid hash: %x => %x\n", (uint32_t)(i & 0xffffffff), ch);
    }
    return 0;
}
