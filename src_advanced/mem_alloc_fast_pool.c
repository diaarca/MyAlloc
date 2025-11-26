#include <assert.h>
#include <stdio.h>

#include "mem_alloc_fast_pool.h"
#include "my_mmap.h"
#include "mem_alloc.h"

void init_fast_pool(mem_pool_t *p, size_t size, size_t min_request_size,
                    size_t max_request_size)
{
    char *start_addr, *end_addr;
    mem_fast_free_block_t *cur, *succ;
    // initialize the virrtual memory block that we will use
    start_addr = (char *)my_mmap(size);

    end_addr = start_addr + size;

    p->start_addr = start_addr;
    p->end_addr = end_addr;
    p->first_free = start_addr;

    cur = (mem_fast_free_block_t *)start_addr;

    // loop while we have enough space for allocating a max_request_size block
    // where we assume that size is a multiple of max_request_size
    while ((char *)cur < end_addr)
    {
        succ = (mem_fast_free_block_t *)((char *)cur + max_request_size);
        if ((char *)succ >= end_addr)
        {
            cur->next = NULL;
        }
        else
        {
            cur->next = succ;
        }
        cur = succ;
    }
}

void *mem_alloc_fast_pool(mem_pool_t *pool, size_t size)
{
    mem_fast_free_block_t *ptr = (mem_fast_free_block_t *)pool->first_free;
    // checking about the space status in our pool
    if (ptr == NULL)
    {
        printf("ALLOC error : can't allocate %ld bytes\n", size);
        exit(0);
    }
    pool->first_free = (void *)(ptr->next);
    return ptr;
}

void mem_free_fast_pool(mem_pool_t *pool, void *b)
{
    // insert the freed block at the head of the free list
    mem_fast_free_block_t *free_block = (mem_fast_free_block_t *)b;
    free_block->next = pool->first_free;
    pool->first_free = free_block;
}

size_t mem_get_allocated_block_size_fast_pool(mem_pool_t *pool, void *addr)
{
    size_t res;
    res = pool->max_req_size;
    return res;
}
