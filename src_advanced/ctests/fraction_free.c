#include <stdio.h>
#include <string.h>

#include "../mem_alloc.h"

int main(int argc, char *argv[]) {
    memory_init();
    char *buffer = memory_alloc(sizeof(char) * 2048);
    strcpy(buffer, "I'm a (almost) robust allocator !\0");
    printf("Buffer : %s\n",buffer);
    memory_free(buffer+5);
    exit(0);
}
