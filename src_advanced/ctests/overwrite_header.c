#include <stdio.h>
#include <string.h>

#include "../mem_alloc.h"

int main(int argc, char *argv[])
{
    memory_init();
    char *buffer = memory_alloc(sizeof(char) * 2048);
    *(buffer - 8) = 'A';
    *(buffer - 7) = 'A';
    *(buffer - 6) = 'A';
    *(buffer - 5) = 'A';
    *(buffer - 4) = 'A';
    strcpy(buffer, "I'm a (almost) robust allocator !\0");
    printf("Buffer : %s\n", buffer);
    memory_free(buffer);

    printf("WARNING ! This example only works for a MEM_ALIGN <= 8");
    exit(0);
}
