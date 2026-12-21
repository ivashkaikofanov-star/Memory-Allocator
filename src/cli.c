#include "../headers/allocator.h"
#include "../headers/boundary_tags.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_BLOCKS 256

static void dump_callback(allocator_context const custom_manager,
    void const *block_local_address_shift, size_t block_size,
    allocator_block_state block_state) {
    (void)custom_manager;
    printf("[%zu|%zu] %s\n",
        (size_t)block_local_address_shift,
        block_size,
        block_state == ALLOCATOR_BLOCK_STATE_ANCILLARY ? "FREE" : "OCCUPIED");
}
static void print_help(void) {
    printf("Commands:\n");
    printf("  init <size> <first|best|worst>\n");
    printf("  malloc <size>\n");
    printf("  free <idx>\n");
    printf("  dump\n");
    printf("  fit <first|best|worst>\n");
    printf("  deinit\n");
    printf("  help\n");
    printf("  quit\n");
}
int main(void) {
    allocator_context ctx = NULL;
    allocator_block blocks[MAX_BLOCKS];
    int blocks_count = 0;
    char line[256];
    char cmd[32];
    char arg1[64];
    char arg2[64];
    int i;
    for (i = 0; i < MAX_BLOCKS; i++) {
        blocks[i] = NULL;
    }
    printf("Memory manager CLI. Type 'help' for commands.\n");
    while (1) {
        printf("> ");
        if (fgets(line, sizeof(line), stdin) == NULL) {
            break;
        }
        cmd[0] = '\0';
        arg1[0] = '\0';
        arg2[0] = '\0';
        sscanf(line, "%31s %63s %63s", cmd, arg1, arg2);
        if (strcmp(cmd, "quit") == 0 || strcmp(cmd, "exit") == 0) {
            break;
        } else if (strcmp(cmd, "help") == 0) {
            print_help();
        } else if (strcmp(cmd, "init") == 0) {
            size_t size;
            allocator_fit_mode mode;
            if (ctx != NULL) {
                printf("Manager already initialized. Run 'deinit' first.\n");
                continue;
            }
            if (arg1[0] == '\0' || arg2[0] == '\0') {
                printf("Usage: init <size> <first|best|worst>\n");
                continue;
            }
            size = (size_t)strtoull(arg1, NULL, 10); //Парсит аргумент <size> как десятичное число и приводит к size_t
            if (strcmp(arg2, "first") == 0) {
                mode = ALLOCATOR_FIT_MODE_FIRST;
            } else if (strcmp(arg2, "best") == 0) {
                mode = ALLOCATOR_FIT_MODE_BEST;
            } else if (strcmp(arg2, "worst") == 0) {
                mode = ALLOCATOR_FIT_MODE_WORST;
            } else {
                printf("Unknown fit mode: %s\n", arg2);
                continue;
            }
            if (allocator_init(NULL, &ctx, allocator_allocate, allocator_deallocate,
                size, mode) != 0) {
                printf("allocator_init failed\n");
                ctx = NULL;
            } else {
                blocks_count = 0;
                printf("Manager initialized: %zu bytes, mode %s\n", size, arg2);
            }
        } else if (strcmp(cmd, "malloc") == 0) {
            size_t size;
            allocator_block block;
            if (ctx == NULL) {
                printf("No manager. Run 'init' first.\n");
                continue;
            }
            if (arg1[0] == '\0') {
                printf("Usage: malloc <size>\n");
                continue;
            }
            if (blocks_count >= MAX_BLOCKS) {
                printf("Too many blocks.\n");
                continue;
            }
            size = (size_t)strtoull(arg1, NULL, 10);
            block = NULL;
            if (allocator_malloc(ctx, size, &block) != 0 || block == NULL) {
                printf("Allocation failed (no suitable block)\n");
            } else {
                blocks[blocks_count] = block;
                printf("Allocated block #%d: size %zu\n", blocks_count, size);
                blocks_count++;
            }
        } else if (strcmp(cmd, "free") == 0) {
            int idx;
            if (ctx == NULL) {
                printf("No manager. Run 'init' first.\n");
                continue;
            }
            if (arg1[0] == '\0') {
                printf("Usage: free <idx>\n");
                continue;
            }
            idx = atoi(arg1);
            if (idx < 0 || idx >= blocks_count || blocks[idx] == NULL) {
                printf("Invalid block index\n");
                continue;
            }
            allocator_free(ctx, &blocks[idx]);
            printf("Freed block #%d\n", idx);
        } else if (strcmp(cmd, "dump") == 0) {
            if (ctx == NULL) {
                printf("No manager. Run 'init' first.\n");
                continue;
            }
            allocator_dump(ctx, dump_callback);
        } else if (strcmp(cmd, "fit") == 0) {
            allocator_fit_mode mode;
            if (ctx == NULL) {
                printf("No manager. Run 'init' first.\n");
                continue;
            }
            if (arg1[0] == '\0') {
                printf("Usage: fit <first|best|worst>\n");
                continue;
            }
            if (strcmp(arg1, "first") == 0) {
                mode = ALLOCATOR_FIT_MODE_FIRST;
            } else if (strcmp(arg1, "best") == 0) {
                mode = ALLOCATOR_FIT_MODE_BEST;
            } else if (strcmp(arg1, "worst") == 0) {
                mode = ALLOCATOR_FIT_MODE_WORST;
            } else {
                printf("Unknown fit mode: %s\n", arg1);
                continue;
            }
            if (allocator_set_fit_mode(ctx, mode) != 0) {
                printf("set_fit_mode failed\n");
            } else {
                printf("Fit mode set to %s\n", arg1);
            }
        } else if (strcmp(cmd, "deinit") == 0) {
            if (ctx == NULL) {
                printf("No manager.\n");
                continue;
            }
            allocator_deinit(&ctx);
            ctx = NULL;
            blocks_count = 0;
            for (i = 0; i < MAX_BLOCKS; i++) {
                blocks[i] = NULL;
            }
            printf("Manager deinitialized\n");
        } else if (cmd[0] != '\0') {
            printf("Unknown command: %s\n", cmd);
        }
    }
    if (ctx != NULL) {
        allocator_deinit(&ctx);
    }
    return 0;
}