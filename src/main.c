#include "../headers/allocator.h"
#include "../headers/boundary_tags.h"
#include "../headers/list.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void dump_callback(allocator_context const custom_manager,
    void const *block_local_address_shift, size_t block_size,
    allocator_block_state block_state) {
    (void)custom_manager;
    printf("[%zu|%zu] %s\n",
        (size_t)block_local_address_shift,
        block_size,
        block_state == ALLOCATOR_BLOCK_STATE_ANCILLARY ? "FREE" : "OCCUPIED");
}

static int is_prime(int n) {
    int i;
    if (n < 2) {
        return 0;
    }
    for (i = 2; i * i <= n; i++) {
        if (n % i == 0) {
            return 0;
        }
    }
    return 1;
}

int main(int argc, char **argv) {
    allocator_context main_ctx;
    allocator_block str_block = NULL;
    allocator_block arr_block = NULL;
    char *str;
    int *arr;
    int count;
    int n;
    list lst;
    FILE *file;
    char line[512];
    char *p;
    data item;
    if (argc < 4) {
        printf("Usage: %s <space_size> <fit_mode> <file_path>\n", argv[0]);
        return 1;
    }
    size_t space_size = (size_t)strtoull(argv[1], NULL, 10);
    allocator_fit_mode mode;
    if (strcmp(argv[2], "first") == 0) {
        mode = ALLOCATOR_FIT_MODE_FIRST;
    } else if (strcmp(argv[2], "best") == 0) {
        mode = ALLOCATOR_FIT_MODE_BEST;
    } else if (strcmp(argv[2], "worst") == 0) {
        mode = ALLOCATOR_FIT_MODE_WORST;
    } else {
        printf("Unknown fit mode: %s\n", argv[2]);
        return 1;
    }
    if (allocator_init(NULL, &main_ctx, allocator_allocate, allocator_deallocate,
        space_size, mode) != 0) {
        printf("allocator_init failed\n");
        return 1;
    }
    if (allocator_malloc(main_ctx, strlen("It works!") + 1, &str_block) != 0 || str_block == NULL) {
        printf("malloc for string failed\n");
        allocator_deinit(&main_ctx);
        return 1;
    }
    str = (char *)str_block;
    strcpy(str, "It works!");
    if (allocator_malloc(main_ctx, 25 * sizeof(int), &arr_block) != 0 || arr_block == NULL) {
        printf("malloc for array failed\n");
        allocator_free(main_ctx, &str_block);
        allocator_deinit(&main_ctx);
        return 1;
    }
    arr = (int *)arr_block;
    count = 0;
    n = 2;
    while (count < 25) {
        if (is_prime(n)) {
            arr[count++] = n;
        }
        n++;
    }
    if (list_init(&lst, main_ctx, space_size / 2, mode) != 0) {
        printf("list_init failed\n");
        allocator_free(main_ctx, &arr_block);
        allocator_free(main_ctx, &str_block);
        allocator_deinit(&main_ctx);
        return 1;
    }
    file = fopen(argv[3], "r");
    if (file == NULL) {
        printf("Cannot open file: %s\n", argv[3]);
        list_free(&lst);
        allocator_free(main_ctx, &arr_block);
        allocator_free(main_ctx, &str_block);
        allocator_deinit(&main_ctx);
        return 1;
    }
    while (fgets(line, sizeof(line), file) != NULL) {
        p = line;
        while (*p == ' ' || *p == '\t') {
            p++;
        }
        if (strncmp(p, "add ", 4) == 0) {
            if (data_parse(p + 4, &item, lst.context) == 0) {
                list_add(&lst, &item);
                data_free(&item, lst.context);
            }
        } else if (strncmp(p, "remove ", 7) == 0) {
            char id_buf[64];
            if (sscanf(p + 7, "%63s", id_buf) == 1) {
                list_remove(&lst, id_buf);
            }
        }
    }
    fclose(file);
    printf("List:\n");
    list_print(&lst);
    printf("Dump (main manager):\n");
    allocator_dump(main_ctx, dump_callback);
    printf("Dump (list manager):\n");
    allocator_dump(lst.context, dump_callback);
    list_free(&lst);
    allocator_free(main_ctx, &arr_block);
    allocator_free(main_ctx, &str_block);
    allocator_deinit(&main_ctx);
    return 0;
}