#ifndef BOUNDARY_TAGS_H
#define BOUNDARY_TAGS_H

#include "allocator.h"

typedef enum block_state{
    BLOCK_STATE_FREE,
    BLOCK_STATE_OCCUPIED
} block_state;

typedef struct block_header{
    size_t size;
    block_state state;
    struct block_header *next;
    struct block_header *prev;
    allocator_context owning_allocator;
} block_header;

typedef struct block_footer{
    size_t size;
    block_state state;
} block_footer;

size_t get_manager_meta_size(void);
size_t get_block_header_size(void);
size_t get_block_footer_size(void);

allocator_context *get_parent_context_addr(allocator_context target_manager);
block_header **get_first_free_block_addr(allocator_context target_manager);
allocate_implementation *get_allocate_impl_addr(allocator_context target_manager);
deallocate_implementation *get_deallocate_impl_addr(allocator_context target_manager);
allocator_fit_mode *get_fit_mode_addr(allocator_context target_manager);
size_t *get_full_size_addr(allocator_context target_manager);

block_header *get_block_header_from_payload(void *payload);
void *get_block_payload_from_header(block_header *header);
block_footer *get_block_footer_from_header(block_header *header);
block_header *get_next_block(block_header *header);
block_header *get_prev_block(block_header *header);

void *allocator_allocate(
    void *buffer,
    size_t block_size
);
void allocator_deallocate(
    void *buffer,
    void *to_deallocate
);
#endif

