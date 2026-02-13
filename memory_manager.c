#include <stdio.h>

#include "mem_lib.h"

int main() {

    int * ptr = mem_alloc(sizeof(int[16]));

    char * ptr2 = mem_alloc(sizeof(char));

    print_formatted_mem(); // Print a prettified snapshot of the memory

    * ptr2 = 'R';

    for (int i = 0; i < 3; i++) {
        ptr[i] = i * i;
    }

    for (int i = 0; i < 3; i++) {
        printf("%d\n", ptr[i]);
    }

    printf("char: %c\n", * ptr2);

    int z = mem_free(ptr);

    print_formatted_mem();

    char * k = mem_alloc(sizeof(char));

    * k = 'K';

    print_formatted_mem();

    erase_all_mem();

    print_formatted_mem();

    // printf("ptr after free: %d\n",*ptr); -> WILL SEGFAULT. This memory no longer belongs to us, it's been freed

    return 0;
}