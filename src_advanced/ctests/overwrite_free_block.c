#include <stdio.h>
#include <string.h>

#include "../mem_alloc.h"

int main(int argc, char *argv[])
{
    memory_init();
    char *buffer = memory_alloc(sizeof(char) * 2048);
    memory_free(buffer);
    strcpy(buffer, "I'm a (almost) robust allocator !\0");
    buffer = memory_alloc(sizeof(char) * 2048);
    memory_free(buffer);
    exit(0);
}
