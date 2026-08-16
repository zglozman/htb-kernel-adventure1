#include <stdio.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
char buffer[64];
ulong hash(char *input)
{
    uint uVar1;
    size_t sVar2;
    uint local_14;
    size_t local_10;
    local_10 = 0;
    local_14 = 0;
    inputLen = strlen(input);
    while (local_10 != inputLen) {
        uVar1 = (local_14 + (int)param_1[local_10]) * 0x401;
        local_14 = uVar1 ^ uVar1 >> 6 ^ (int)param_1[local_10];
        local_10 = local_10 + 1;
    }
    return (ulong)local_14;
}
int main(void){
    read(0, buffer, 4);
//    char buffer[] = {  /* UID Prefix */ '1', 'O', '}', '.', '_', '\xa4', '\xe7', ';', '(', '\xe9', '\xaa', '\x9c', '\xf7', '\x8a', '&' };
//    printf("%x", hash(buffer));
    if (hash(buffer) == 0x03319f75)
        puts("Flag");
    else{ 
        puts("Not flag");
    }
    return 0;
}
