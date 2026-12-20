#include "../headers/boundary_tags.h"

size_t get_manager_meta_size(void) {
    return sizeof(allocator_context) + sizeof(block_header *) + sizeof(allocate_implementation)
    + sizeof(deallocate_implementation) + sizeof(allocator_fit_mode) + sizeof(size_t);
}
size_t get_block_header_size(void) {
    return sizeof(block_header);
}
size_t get_block_footer_size(void) {
    return sizeof(block_footer);
}
allocator_context *get_parent_context_addr(allocator_context target_manager){
    return (allocator_context *)target_manager;
}
block_header **get_first_free_block_addr(allocator_context target_manager){
    return (block_header **)((char *)target_manager + sizeof(allocator_context));
}
allocate_implementation *get_allocate_impl_addr(allocator_context target_manager){
    return (allocate_implementation *)((char *)target_manager + sizeof(allocator_context) + sizeof(block_header *));
}
deallocate_implementation *get_deallocate_impl_addr(allocator_context target_manager){
    return (deallocate_implementation *)((char *)target_manager
        + sizeof(allocator_context)
        + sizeof(block_header *)
        + sizeof(allocate_implementation)
    );
}
allocator_fit_mode *get_fit_mode_addr(allocator_context target_manager) {
    return (allocator_fit_mode *)((char *)target_manager
        + sizeof(allocator_context)
        + sizeof(block_header *)
        + sizeof(allocate_implementation)
        + sizeof(deallocate_implementation)
    );
}
size_t *get_full_size_addr(allocator_context target_manager) {
    return (size_t *)((char *)target_manager
        + sizeof(allocator_context)
        + sizeof(block_header *)
        + sizeof(allocate_implementation)
        + sizeof(deallocate_implementation)
        + sizeof(allocator_fit_mode)
    );
}
block_header *get_block_header_from_payload(void *payload) {
    return (block_header *)((char *)payload - get_block_header_size());
}
void *get_block_payload_from_header(block_header *header) {
    return (void *)((char *)header + get_block_header_size());
}
block_footer *get_block_footer_from_header(block_header *header) {
    return (block_footer *)((char *)header
        + get_block_header_size()
        + header->size);
}
block_header *get_next_block(block_header *header) {
    return (block_header *)((char *)header
        + get_block_header_size()
        + header->size
        + get_block_footer_size());
}
block_header *get_prev_block(block_header *header) {
    block_footer *prev_footer = (block_footer *)((char *)header
        - get_block_footer_size());
    return (block_header *)((char *)header
        - get_block_footer_size()
        - prev_footer->size
        - get_block_header_size());
}

void *allocator_allocate(void *buffer, size_t block_size) {
    allocator_context cntxt = (allocator_context)buffer;
    block_header *current = *get_first_free_block_addr(cntxt);
    block_header *previous = NULL;
    block_header *selected = NULL;
    block_header *selected_prev = NULL;
    allocator_fit_mode mode = *get_fit_mode_addr(cntxt);
    while (current != NULL) {
        if (current->size >= block_size) {
            if (mode == ALLOCATOR_FIT_MODE_FIRST) {
                selected = current;
                selected_prev = previous;
                break;
            } else if (mode == ALLOCATOR_FIT_MODE_BEST) {
                if (selected == NULL || current->size < selected->size) {
                    selected = current;
                    selected_prev = previous;
                }
            } else if (mode == ALLOCATOR_FIT_MODE_WORST) {
                if (selected == NULL || current->size > selected->size) {
                    selected = current;
                    selected_prev = previous;
                }
            }
        }
        previous = current;
        current = current->next;
    }
    if (selected == NULL) {
        return NULL;
    }
    size_t min_remainder = get_block_header_size() + get_block_footer_size();
    int split = (selected->size >= block_size + min_remainder);
    if (split) {
        block_header *rest = (block_header *)((char *)selected
            + get_block_header_size()
            + block_size
            + get_block_footer_size()
        );
        rest->size = selected->size - block_size - min_remainder;
        rest->state = BLOCK_STATE_FREE;
        rest->next = selected->next;
        rest->prev = selected->prev;
        if (rest->next != NULL) {
            rest->next->prev = rest;
        }
        if (rest->prev != NULL) {
            rest->prev->next = rest;
        } else {
            *get_first_free_block_addr(cntxt) = rest;
        }
        block_footer *rest_footer = get_block_footer_from_header(rest);
        rest_footer->size = rest->size;
        rest_footer->state = BLOCK_STATE_FREE;
    } else {
        if (selected_prev != NULL) {
            selected_prev->next = selected->next;
        } else {
            *get_first_free_block_addr(cntxt) = selected->next;
        }
        if (selected->next != NULL) {
            selected->next->prev = selected_prev;
        }
    }
    selected->state = BLOCK_STATE_OCCUPIED;
    selected->owning_allocator = cntxt;
    selected->size = split ? block_size : selected->size;
    block_footer *selected_footer = get_block_footer_from_header(selected);
    selected_footer->size = selected->size;
    selected_footer->state = BLOCK_STATE_OCCUPIED;
    return get_block_payload_from_header(selected);
}

void allocator_deallocate(void *buffer, void *to_deallocate) {
    allocator_context cntxt = (allocator_context)buffer;
    block_header *header;
    block_header *current;
    block_header *left = NULL;
    block_header *right = NULL;
    block_header *prev;
    block_header *next;
    block_footer *current_footer;
    char *start_addr;
    char *end_addr;
    if (buffer == NULL || to_deallocate == NULL) {
        return;
    }
    header = get_block_header_from_payload(to_deallocate);
    if (header->owning_allocator != cntxt) {
        return;
    }
    if (header->state == BLOCK_STATE_FREE) {
        return;
    }
    start_addr = (char *)cntxt + get_manager_meta_size();
    end_addr = start_addr + *get_full_size_addr(cntxt);
    header->state = BLOCK_STATE_FREE;
    block_footer *footer = get_block_footer_from_header(header);
    current = header;
    footer->state = BLOCK_STATE_FREE;
    if ((char *)header > start_addr) {
        prev = get_prev_block(header);
        if (prev->state == BLOCK_STATE_FREE) {
            left = prev;
        }
    }
    if (left != NULL) {
        left->size = left->size + get_block_header_size() + current->size + get_block_footer_size();
        current = left;
        current_footer = get_block_footer_from_header(current);
        current_footer->size = current->size;
        current_footer->state = BLOCK_STATE_FREE;
    }
    next = get_next_block(current);
    if ((char *)next < end_addr && next->state == BLOCK_STATE_FREE) {
        right = next;
    }
    if (right != NULL) {
        if (right->prev != NULL) {
            right->prev->next = right->next;
        } else {
            *get_first_free_block_addr(cntxt) = right->next;
        }
        if (right->next != NULL) {
            right->next->prev = right->prev;
        }
        current->size = current->size + get_block_header_size() + right->size + get_block_footer_size();
        current_footer = get_block_footer_from_header(current);
        current_footer->size = current->size;
        current_footer->state = BLOCK_STATE_FREE;
    }
    prev = NULL;
    next = *get_first_free_block_addr(cntxt);
    while (next != NULL && (char *)next < (char *)current) {
        prev = next;
        next = next->next;
    }
    current->prev = prev;
    current->next = next;
    if (prev != NULL) {
        prev->next = current;
    } else {
        *get_first_free_block_addr(cntxt) = current;
    }
    if (next != NULL) {
        next->prev = current;
    }
}