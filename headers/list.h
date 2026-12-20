#ifndef LIST_H
#define LIST_H

#include "allocator.h"

typedef struct data {
    char *id;
    double weight;
    long price;
    double discount;
} data;

typedef struct list_node {
    data value;
    struct list_node *next;
} list_node;

typedef struct list {
    list_node *head;
    allocator_context context;
} list;

double data_sort_key(const data *item);
int data_parse(const char *line, data *out, allocator_context context);
void data_print(const data *item);
void data_free(data *item, allocator_context context);
int list_init(list *lst, allocator_context parent_context, size_t space_size, allocator_fit_mode mode);
void list_free(list *lst);
int list_add(list *lst, const data *item);
void list_remove(list *lst, const char *id);
void list_print(const list *lst);

#endif