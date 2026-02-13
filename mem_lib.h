#ifndef MEM_LIB_H
#define MEM_LIB_H

#include <stdio.h>

#include <pthread.h>

#include <stdbool.h>

#include <sys/mman.h>

typedef char alignment[16];

union mem_header {
    // Header for allocated memory; contains metadata on the allocated memory
    struct {
        size_t size;
        bool is_free;
        union mem_header * next; // LinkedList impl
    }
    _data;
    alignment FORCE; // Force an alignment by 16 bytes during optimization
};

typedef union mem_header header;

void * get_next_block(size_t SIZE);

header * merge_next(header * block);

int mem_free(void * ptr);

void * mem_alloc(size_t mem_size);

int get_free_mem();

void print_formatted_mem();

size_t get_all_mem(int include_header_size);

void erase_all_mem();

#endif