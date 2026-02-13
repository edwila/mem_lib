#include "mem_lib.h"

static pthread_mutex_t mem_mutex = PTHREAD_MUTEX_INITIALIZER;
// Mutex to un/lock writing and reading to mem

static header * head = NULL; // Header -> Will grow from here

void * get_next_block(size_t SIZE) {
    void * block;
    int lock_result = pthread_mutex_lock( & mem_mutex);
    int unlock_result = 0;

    if (lock_result != 0) {
        // Errored while locking Mutex
        return NULL;
    }

    if (head == NULL) {
        block = mmap(NULL, (sizeof(header) + SIZE), PROT_READ | PROT_WRITE | PROT_EXEC, MAP_SHARED | MAP_ANON, -1, 0);

        if (block == (void * ) - 1) {
            // Failed :(
            unlock_result = pthread_mutex_unlock( & mem_mutex);
            return NULL;
        }

        // Cast from void* to header*
        head = (header * ) block;

        head -> _data.size = SIZE;
        head -> _data.is_free = false;

        unlock_result = pthread_mutex_unlock( & mem_mutex);
        return head;
    }

    header * head_cpy = head;

    while (head_cpy -> _data.next != NULL) { // If next exists and current block is not free
        if (head_cpy -> _data.is_free && (head_cpy -> _data.size >= SIZE)) {
            // Found a block big enough to store our allocated data + 
            break;
        }
        head_cpy = head_cpy -> _data.next;
    }

    if (!head_cpy -> _data.is_free) {
        // It's not free, meaning we've reached the last block. Allocate new space and return it
        block = mmap(NULL, (sizeof(header) + SIZE), PROT_READ | PROT_WRITE | PROT_EXEC, MAP_SHARED | MAP_ANONYMOUS, -1, 0);

        if (block == (void * ) - 1) {
            // Map failed, return NULL
            unlock_result = pthread_mutex_unlock( & mem_mutex);
            return NULL;
        }

        head_cpy -> _data.next = block;

        head_cpy = (header * ) block;

        head_cpy -> _data.is_free = false;
        head_cpy -> _data.size = SIZE;
    } else {
        // The current block we encountered (at head_cpy) is free and big enough, lets segment it if we need to
        if (head_cpy -> _data.size > SIZE) {
            // It has enough space to accommodate our allocation + a new header and some data, so segment it
            header * reinterpreted = (header * )(head_cpy + SIZE + sizeof(header));
            reinterpreted -> _data.size = (head_cpy -> _data.size - SIZE); // New size
            head_cpy -> _data.size -= reinterpreted -> _data.size; // Calculate our new size
            reinterpreted -> _data.is_free = true;

            reinterpreted -> _data.next = head_cpy -> _data.next;
            head_cpy -> _data.next = reinterpreted;

            head_cpy -> _data.is_free = false;
        }

    }

    unlock_result = pthread_mutex_unlock( & mem_mutex);
    return head_cpy;
}

header * merge_next(header * block) {
    header * next = block -> _data.next;
    if (next != NULL && next -> _data.is_free) {
        // Next block is free, merge and return the entire new block
        block -> _data.size += next -> _data.size;
        block -> _data.next = next -> _data.next;
        next -> _data.next = NULL;
    }
}

int mem_free(void * ptr) {
    // Free memory starting at ptr
    if (ptr == NULL) return 1; // Do nothing

    int lock_result = pthread_mutex_lock( & mem_mutex);
    int unlock_result = 0;

    // Since we store the size, when we unmap, we can just reference its size
    header * head_of_ptr = (header * )(ptr - sizeof(header));

    head_of_ptr -> _data.is_free = true;

    header * iterator = head;

    if (iterator != NULL) {

        if (head == head_of_ptr) {
            // We are trying to free the head, so just free it like normal
            merge_next(head_of_ptr);

            unlock_result = pthread_mutex_unlock( & mem_mutex);
            return 0;
        }

        // Find block right before the current block we're freeing
        while (iterator != NULL && iterator -> _data.next != head_of_ptr) {
            iterator = iterator -> _data.next;
        }

        // If we find it, check if it's free
        if (iterator != NULL && iterator -> _data.is_free) {
            // Prev mem block is free, merge it
            merge_next(iterator);
        }
    } else {
        return 1;
    }

    merge_next(head_of_ptr);

    unlock_result = pthread_mutex_unlock( & mem_mutex);
    return 0;
}

void * mem_alloc(size_t mem_size) {
    // Allocate memory
    void * new_block = get_next_block(mem_size);

    if (new_block == NULL) return NULL; // Failed

    return ((header * ) new_block + 1);
}

int get_free_mem() {
    int total = 0;
    header * iterator = head;

    while (iterator != NULL) {
        if (iterator -> _data.is_free)
            total += iterator -> _data.size;

        iterator = iterator -> _data.next;
    }

    return total;
}

size_t get_all_mem(int include_header_size) {
    int total = 0;
    header * iterator = head;

    while (iterator != NULL) {
        total += iterator -> _data.size;

        if (include_header_size == 0x1) {
            total += sizeof(header);
        }

        iterator = iterator -> _data.next;
    }

    return total;
}

void erase_all_mem() {
    // Frees all allocated memory
    if (head != NULL) {
        int lock_result = pthread_mutex_lock( & mem_mutex);
        int unlock_result = 0;
        
        munmap(head, get_all_mem(0x1));

        head = NULL;
        unlock_result = pthread_mutex_unlock( & mem_mutex);
    }
}

void print_formatted_mem() {
    header * iterator = head;
    int counter = 0;

    printf("----------------------------------------\n");

    printf("[Block Num] | Address | Free/Used | Size\n");

    printf("========================================\n");

    while (iterator != NULL) {
        printf("[Block %d] | %p | %s | %d\n", counter++, iterator, iterator -> _data.is_free ? "Free" : "Used", iterator -> _data.size);

        iterator = iterator -> _data.next;
    }

    printf("----------------------------------------\n");

}
