#include <stdio.h>
#include <stdlib.h>

#include "mem_alloc.h"
#include "mem_alloc_standard_pool.h"
#include "mem_alloc_types.h"
#include "my_mmap.h"

/////////////////////////////////////////////////////////////////////////////

#ifdef STDPOOL_POLICY
/* Get the value provided by the Makefile */
std_pool_placement_policy_t std_pool_policy = STDPOOL_POLICY;
#else
std_pool_placement_policy_t std_pool_policy = DEFAULT_STDPOOL_POLICY;
#endif

/////////////////////////////////////////////////////////////////////////////

size_t get_full_block_size(mem_std_block_header_footer_t *block_header)
{
    size_t header_footer_size = (MEM_ALIGN > sizeof(mem_std_block_header_footer_t) ? MEM_ALIGN : sizeof(mem_std_block_header_footer_t));
    return get_block_size(block_header) + 2 * header_footer_size;
}

intptr_t *relative_to_pool_start(mem_pool_t *pool, void *ptr)
{
    return (intptr_t *)((char *)ptr - (char *)pool->start_addr);
}

mem_std_block_header_footer_t *get_footer(mem_std_free_block_t *block)
{
    size_t header_footer_size = (MEM_ALIGN > sizeof(mem_std_block_header_footer_t) ? MEM_ALIGN : sizeof(mem_std_block_header_footer_t));
    char *block_end_addr = (char *)block + get_block_size(&block->header);
    return (mem_std_block_header_footer_t *)((char *)block_end_addr + header_footer_size);
}

mem_std_free_block_t *find_first_free_block(mem_pool_t *pool)
{
    mem_std_free_block_t *cur = pool->start_addr;
    while (cur < (mem_std_free_block_t *)pool->end_addr && !is_block_free(&cur->header))
    {
        cur = (mem_std_free_block_t *)((char *)cur + get_full_block_size(&cur->header));
    }
    if (cur >= (mem_std_free_block_t *)pool->end_addr)
    {
        return NULL;
    }
    return cur;
}

mem_std_free_block_t *find_valid_block(mem_pool_t *pool, size_t size)
{
    mem_std_free_block_t *cur = (mem_std_free_block_t *)pool->first_free;
    size_t cur_block_size = 0;
    switch (std_pool_policy)
    {
    case FIRST_FIT:
        while (cur != NULL && (cur_block_size = get_block_size(&cur->header)) < size)
        {
            cur = cur->next;
        }
        verify_block_validity(pool, cur);
        break;
    case BEST_FIT:
        mem_std_free_block_t *best_block = NULL;
        size_t best_size = -1;
        while (cur != NULL)
        {
            cur_block_size = get_block_size(&cur->header);
            if (cur_block_size == size)
            {
                best_block = cur;
                best_size = cur_block_size;
                break; // The perfect block is cur
            }
            else if (cur_block_size > size &&
                     (cur_block_size < best_size || best_size == -1))
            {
                best_block = cur;
                best_size = cur_block_size;
            }
            cur = cur->next;
            verify_block_validity(pool, cur);
        }
        cur = best_block;
        break;
    case NEXT_FIT:
        cur = pool->last_addr;
        while (cur != NULL && (cur_block_size = get_block_size(&cur->header)) < size)
        {
            cur = cur->next;
            verify_block_validity(pool, cur);
        }
        if (cur == NULL)
        {
            cur = pool->first_free;
            while (cur != NULL && cur != pool->last_addr && (cur_block_size = get_block_size(&cur->header)) < size)
            {
                cur = cur->next;
                verify_block_validity(pool, cur);
            }
            if (cur == NULL || cur == pool->last_addr)
            {
                return NULL;
            }
        }
    }
    return cur;
}

void init_standard_pool(mem_pool_t *p, size_t size, size_t min_request_size,
                        size_t max_request_size)
{
    char *start_adr = (char *)my_mmap(size);
    // Header
    size_t header_footer_size = (MEM_ALIGN > sizeof(mem_std_block_header_footer_t) ? MEM_ALIGN : sizeof(mem_std_block_header_footer_t));

    mem_std_free_block_t *block = (mem_std_free_block_t *)start_adr;
    set_block_free(&block->header);
    set_block_size(&block->header, size - 2 * header_footer_size);

    block->prev = NULL;
    block->next = NULL;

    p->start_addr = start_adr;
    p->end_addr = start_adr + size;
    p->first_free = block;
    // Footer
    mem_std_block_header_footer_t *footer = get_footer(block);
    set_block_free(footer);
    set_block_size(footer, size - 2 * header_footer_size);
}

void *mem_alloc_standard_pool(mem_pool_t *pool, size_t size)
{
    size_t header_footer_size = (MEM_ALIGN > sizeof(mem_std_block_header_footer_t) ? MEM_ALIGN : sizeof(mem_std_block_header_footer_t));
    size_t align = MEM_ALIGN - (size % MEM_ALIGN);
    size += align == MEM_ALIGN ? 0 : align;
    mem_std_free_block_t *cur = find_valid_block(pool, size);
    if (cur == NULL)
    {
        printf("ALLOC error : can't allocate %ld bytes\n", size);
        exit(0);
    }
    verify_block_validity(pool, cur);
    verify_block_validity(pool, cur->prev);
    verify_block_validity(pool, cur->next);
    size_t cur_block_size = get_full_block_size(&cur->header);
    // Splitting cur and settings the vlues of the splitted block
    size_t splitted_size = cur_block_size - size - 2 * header_footer_size;
    mem_std_free_block_t *prev = cur->prev;
    mem_std_free_block_t *next = cur->next;
    if (splitted_size <= 2 * 8 + 2 * header_footer_size)
    {
        // Under this size, we cannot alig a footer, a header, and the prev/next
        size += splitted_size;
        splitted_size = -1;
    }

    // Headers
    set_block_used(&cur->header);
    set_block_size(&cur->header, size);

    // Footers
    mem_std_block_header_footer_t *footer_cur = get_footer(cur);
    set_block_used(footer_cur);
    set_block_size(footer_cur, size);
    if (splitted_size != -1)
    {
        mem_std_free_block_t *splitted_block = (mem_std_free_block_t *)((char *)cur + size + 2 * header_footer_size);
        set_block_free(&splitted_block->header);
        set_block_size(&splitted_block->header, splitted_size - 2 * header_footer_size);
        mem_std_block_header_footer_t *footer_splitted = get_footer(splitted_block);
        set_block_free(footer_splitted);
        set_block_size(footer_splitted, get_block_size(&splitted_block->header));
        // Update the prev and the next
        splitted_block->prev = cur->prev;
        splitted_block->next = cur->next;
        if (prev != NULL)
        {
            prev->next = splitted_block;
        }
        else
        {
            // If the current block wasn't having a predecessor,
            // then it was the head of the free list
            pool->first_free = splitted_block;
        }
        if (next != NULL)
        {
            next->prev = splitted_block;
        }
        pool->last_addr = splitted_block;
    }
    else
    {
        if (prev != NULL)
        {
            prev->next = next;
        }
        else
        {
            // If the current block wasn't having a predecessor, then it was the head
            // of the free list
            pool->first_free = next;
        }
        if (next != NULL)
        {
            next->prev = prev;
            pool->last_addr = next;
        }
        // else : last_addr = first_free, handled by the find_valid_block function
    }
    return ((char *)cur) + header_footer_size; // Skip the header
}

// Jump block by block to find the previous free block
char *find_previous_free_block_footer(mem_pool_t *pool, mem_std_free_block_t *block)
{
    size_t header_footer_size = (MEM_ALIGN > sizeof(mem_std_block_header_footer_t) ? MEM_ALIGN : sizeof(mem_std_block_header_footer_t));
    char *prev_footer_addr = (char *)block - header_footer_size;
    while (prev_footer_addr >= (char *)pool->start_addr && !is_block_free((mem_std_block_header_footer_t *)prev_footer_addr))
    {
        prev_footer_addr = prev_footer_addr - get_full_block_size((mem_std_block_header_footer_t *)prev_footer_addr);
    }
    return prev_footer_addr;
}

void merge_block(mem_std_free_block_t *block, mem_std_free_block_t *next_block)
{
    size_t header_footer_size = (MEM_ALIGN > sizeof(mem_std_block_header_footer_t) ? MEM_ALIGN : sizeof(mem_std_block_header_footer_t));
    set_block_size(&block->header, get_block_size(&block->header) + get_block_size(&next_block->header) + 2 * header_footer_size);
    set_block_size(get_footer(block), get_block_size(&block->header));
}

int is_legal_free(mem_pool_t *pool, mem_std_free_block_t *free_block)
{
    // Verify data about the header
    if ((char *)free_block < (char *)pool->start_addr || (char *)free_block >= (char *)pool->end_addr || is_block_free(&free_block->header))
    {
        return 0;
    }

    // verify data about the footer
    mem_std_block_header_footer_t *free_block_footer = get_footer(free_block);
    if ((char *)free_block_footer < (char *)pool->start_addr || (char *)free_block_footer >= (char *)pool->end_addr || is_block_free(free_block_footer))
    {
        return 0;
    }

    // Verify that both are equivalent
    if (get_block_size(&free_block->header) != get_block_size(free_block_footer))
    {
        return 0;
    }
    return 1;
}

void verify_block_validity(mem_pool_t *pool, mem_std_free_block_t *block)
{
    // Verify the size of the header
    if (block == NULL)
    {
        return; // NULL is a valid block
    }
    if ((char *)block < (char *)pool->start_addr || (char *)block >= (char *)pool->end_addr)
    {
        printf("WARNING, trying to work with a corrupted block outside of the heap %p\n", block);
        exit(0);
    }
    if (get_block_size(&block->header) < 16 || (char *)block + get_block_size(&block->header) >= (char *)pool->end_addr)
    {
        printf("WARNING, corrupted block size for the block %p\n", block);
        exit(0);
    }
    mem_std_block_header_footer_t *block_footer = get_footer(block);
    if (get_block_size(&block->header) != get_block_size(block_footer) || is_block_free(&block->header) != is_block_free(block_footer))
    {
        printf("WARNING, corrupted block %p, values of the header and the footer differs\n",  block);
        exit(0);
    }
    if (is_block_free(&block->header))
    {
        if (block->prev != NULL && (char *)block->prev < (char *)pool->start_addr)
        {
            printf("WARNING, corrupted block %p, prev has been overwritten\n", block);
            exit(0);
        }
        if (block->next != NULL && (char *)block->next >= (char *)pool->end_addr)
        {
            printf("WARNING, corrupted block %p, next has been overwritten\n", block);
            exit(0);
        }
    }
}

void mem_free_standard_pool(mem_pool_t *pool, void *addr)
{
    size_t header_footer_size = (MEM_ALIGN > sizeof(mem_std_block_header_footer_t) ? MEM_ALIGN : sizeof(mem_std_block_header_footer_t));
    mem_std_free_block_t *prev_block = NULL, *next_block = NULL;
    char *ptr = addr;
    mem_std_free_block_t *free_block = (mem_std_free_block_t *)(ptr - header_footer_size);
    verify_block_validity(pool, free_block);
    if (!is_legal_free(pool, free_block))
    {
        printf("WARNING, forbidden free at %p\n", addr);
        return;
    }
    // Update header and footer
    mem_std_block_header_footer_t *free_block_footer = get_footer(free_block);
    set_block_free(&free_block->header);
    set_block_free(free_block_footer);
    free_block->next = NULL;
    free_block->prev = NULL;
    // Find the prev block footer
    char *prev_footer_addr = find_previous_free_block_footer(pool, free_block);
    // Update the prev block if it exist
    if (prev_footer_addr < (char *)pool->start_addr)
    {
        // No free prev, start of the list, and the next is the first free
        next_block = pool->first_free;
        pool->first_free = free_block;
        free_block->prev = NULL;
    }
    else
    {
        // Get the prev block from his footer
        prev_block = (mem_std_free_block_t *)(prev_footer_addr - get_full_block_size((mem_std_block_header_footer_t *)prev_footer_addr) + header_footer_size);
        // The next of the free block is the next of the prev block
        next_block = prev_block->next;
        verify_block_validity(pool, prev_block);
        verify_block_validity(pool, next_block);
        if (prev_footer_addr + header_footer_size == (char *)free_block)
        {
            // Merge the block, they are contiguous
            merge_block(prev_block, free_block);
            free_block = prev_block;
        }
        else
        {
            // Update the free list
            prev_block->next = free_block;
            free_block->prev = prev_block;
        }
    }

    // We have already deduce the next block from the previous
    if (next_block != NULL)
    {
        if ((char *)next_block - header_footer_size == (char *)free_block_footer)
        {

            // Merge the block, they are contiguous
            if (next_block == pool->last_addr)
            {
                pool->last_addr = free_block;
            }
            free_block->next = next_block->next;
            if (free_block->next != NULL)
            {
                free_block->next->prev = free_block;
            }
            merge_block(free_block, next_block);
        }
        else
        {
            next_block->prev = free_block;
            free_block->next = next_block;
        }
    }
}

size_t mem_get_allocated_block_size_standard_pool(mem_pool_t *pool, void *addr)
{
    size_t header_footer_size = (MEM_ALIGN > sizeof(mem_std_block_header_footer_t) ? MEM_ALIGN : sizeof(mem_std_block_header_footer_t));
    mem_std_block_header_footer_t *header = (mem_std_block_header_footer_t *)((char *)addr - header_footer_size);
    return get_block_size(header);
}
