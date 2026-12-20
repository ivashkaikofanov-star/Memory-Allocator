#include "../headers/allocator.h"
#include "../headers/boundary_tags.h"
#include <stdlib.h>

int allocator_init(allocator_context init_context, allocator_context *to_init,
    allocate_implementation allocate, deallocate_implementation deallocate,
    size_t available_space_size, allocator_fit_mode initial_fit_mode) {
    allocator_context placement;
    block_header *first_block;
    block_footer *first_footer;
    size_t first_size;
    if (to_init == NULL) {
        return 1;
    }
    if (allocate == NULL) {
        return 2;
    }
    if (deallocate == NULL) {
        return 3;
    }
    if (available_space_size < get_block_header_size() + get_block_footer_size()) {
        return 4;
    }
    if (initial_fit_mode != ALLOCATOR_FIT_MODE_FIRST
        && initial_fit_mode != ALLOCATOR_FIT_MODE_BEST
        && initial_fit_mode != ALLOCATOR_FIT_MODE_WORST) {
        return 5;
    }
    if (init_context == NULL) {
        placement = (allocator_context)malloc(available_space_size + get_manager_meta_size());
    } else {
        placement = (allocator_context)(*get_allocate_impl_addr(init_context))(
            init_context, available_space_size + get_manager_meta_size());
    }
    if (placement == NULL) {
        return 6;
    }
    *get_parent_context_addr(placement) = init_context;
    *get_first_free_block_addr(placement) = (block_header *)((char *)placement + get_manager_meta_size());
    *get_allocate_impl_addr(placement) = allocate;
    *get_deallocate_impl_addr(placement) = deallocate;
    *get_fit_mode_addr(placement) = initial_fit_mode;
    *get_full_size_addr(placement) = available_space_size;
    first_block = *get_first_free_block_addr(placement);
    first_size = available_space_size - get_block_header_size() - get_block_footer_size();
    first_block->size = first_size;
    first_block->state = BLOCK_STATE_FREE;
    first_block->next = NULL;
    first_block->prev = NULL;
    first_footer = get_block_footer_from_header(first_block);
    first_footer->size = first_size;
    first_footer->state = BLOCK_STATE_FREE;
    *to_init = placement;
    return 0;
}

int allocator_deinit(allocator_context *to_deinit) {
    allocator_context parent;
    if (to_deinit == NULL) {
        return 1;
    }
    if (*to_deinit == NULL) {
        return 2;
    }
    parent = *get_parent_context_addr(*to_deinit);
    if (parent == NULL) {
        free(*to_deinit);
    } else {
        allocator_free(parent, to_deinit);
    }
    *to_deinit = NULL;
    return 0;
}

int allocator_malloc(allocator_context context, size_t block_size,
    allocator_block *result_target) {
    if (context == NULL) {
        return 1;
    }
    if (result_target == NULL) {
        return 2;
    }
    *result_target = (*get_allocate_impl_addr(context))(context, block_size);
    return 0;
}

int allocator_free(allocator_context context, allocator_block *to_deallocate) {
    if (context == NULL) {
        return 1;
    }
    if (to_deallocate == NULL) {
        return 2;
    }
    if (*to_deallocate == NULL) {
        return 3;
    }
    (*get_deallocate_impl_addr(context))(context, *to_deallocate);
    *to_deallocate = NULL;
    return 0;
}

int allocator_dump(allocator_context const custom_manager,
    void (*block_dump_callback)(allocator_context const custom_manager,
        void const *block_local_address_shift, size_t block_size,
        allocator_block_state block_state)) {
    char *start_addr;
    char *end_addr;
    block_header *current;
    size_t local_addr;
    allocator_block_state state;
    if (custom_manager == NULL) {
        return 1;
    }
    if (block_dump_callback == NULL) {
        return 2;
    }
    start_addr = (char *)custom_manager + get_manager_meta_size();
    end_addr = start_addr + *get_full_size_addr(custom_manager);
    current = (block_header *)start_addr;
    while ((char *)current < end_addr) {
        local_addr = (size_t)((char *)current - start_addr);
        if (current->state == BLOCK_STATE_FREE) {
            state = ALLOCATOR_BLOCK_STATE_ANCILLARY;
        } else {
            state = ALLOCATOR_BLOCK_STATE_OCCUPIED;
        }
        block_dump_callback(custom_manager, (void const *)local_addr, current->size, state);
        current = get_next_block(current);
    }
    return 0;
}

int allocator_set_fit_mode(allocator_context target, allocator_fit_mode to_set) {
    if (target == NULL) {
        return 1;
    }
    if (to_set != ALLOCATOR_FIT_MODE_FIRST
        && to_set != ALLOCATOR_FIT_MODE_BEST
        && to_set != ALLOCATOR_FIT_MODE_WORST) {
        return 2;
    }
    *get_fit_mode_addr(target) = to_set;
    return 0;
}
