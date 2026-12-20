#include "../headers/list.h"
#include "../headers/boundary_tags.h"
#include <string.h>
#include <stdio.h>

double data_sort_key(const data *item) {
    return item->weight * item->price - item->discount;
}

int data_parse(const char *line, data *out, allocator_context context) {
    const char *p = line;
    const char *id_start;
    size_t id_len;
    char *id_copy;
    allocator_block block;
    double weight;
    long price;
    double discount;
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    id_start = p;
    while (*p != '\0' && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r') {
        p++;
    }
    id_len = (size_t)(p - id_start);
    if (id_len == 0) {
        return 1;
    }
    if (allocator_malloc(context, id_len + 1, &block) != 0 || block == NULL) {
        return 1;
    }
    id_copy = (char *)block;
    memcpy(id_copy, id_start, id_len);
    id_copy[id_len] = '\0';
    if (sscanf(p, "%lf %ld %lf", &weight, &price, &discount) != 3) {
        allocator_free(context, &block);
        return 1;
    }
    out->id = id_copy;
    out->weight = weight;
    out->price = price;
    out->discount = discount;
    return 0;
}

void data_print(const data *item) {
    printf("%s %g %ld %g\n", item->id, item->weight, item->price, item->discount);
}

void data_free(data *item, allocator_context context) {
    if (item->id != NULL) {
        allocator_free(context, (allocator_block *)&item->id);
    }
}

int list_init(list *lst, allocator_context parent_context, size_t space_size, allocator_fit_mode mode) {
    lst->head = NULL;
    return allocator_init(parent_context, &lst->context,
        allocator_allocate, allocator_deallocate, space_size, mode);
}

void list_free(list *lst) {
    list_node *current = lst->head;
    list_node *next;
    while (current != NULL) {
        next = current->next;
        data_free(&current->value, lst->context);
        allocator_free(lst->context, (allocator_block *)&current);
        current = next;
    }
    allocator_deinit(&lst->context);
    lst->head = NULL;
}

int list_add(list *lst, const data *item) {
    list_node *node;
    list_node *current;
    list_node *prev = NULL;
    allocator_block block;
    allocator_block id_block;
    size_t id_len;
    double new_key;
    if (allocator_malloc(lst->context, sizeof(list_node), &block) != 0 || block == NULL) {
        return 1;
    }
    node = (list_node *)block;
    id_len = strlen(item->id) + 1;
    if (allocator_malloc(lst->context, id_len, &id_block) != 0 || id_block == NULL) {
        allocator_free(lst->context, &block);
        return 1;
    }
    memcpy(id_block, item->id, id_len);
    node->value.id = (char *)id_block;
    node->value.weight = item->weight;
    node->value.price = item->price;
    node->value.discount = item->discount;
    node->next = NULL;
    new_key = data_sort_key(item);
    current = lst->head;
    while (current != NULL && data_sort_key(&current->value) <= new_key) {
        prev = current;
        current = current->next;
    }
    if (prev == NULL) {
        node->next = lst->head;
        lst->head = node;
    } else {
        node->next = current;
        prev->next = node;
    }
    return 0;
}

void list_remove(list *lst, const char *id) {
    list_node *current = lst->head;
    list_node *prev = NULL;
    list_node *next;
    while (current != NULL) {
        next = current->next;
        if (strcmp(current->value.id, id) == 0) {
            data_free(&current->value, lst->context);
            allocator_free(lst->context, (allocator_block *)&current);
            if (prev == NULL) {
                lst->head = next;
            } else {
                prev->next = next;
            }
        } else {
            prev = current;
        }
        current = next;
    }
}

void list_print(const list *lst) {
    const list_node *current = lst->head;
    while (current != NULL) {
        data_print(&current->value);
        current = current->next;
    }
}