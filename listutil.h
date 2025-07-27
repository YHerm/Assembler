#ifndef LISTUTIL_H
#define LISTUTIL_H

typedef struct Node {
    void *data;
    struct Node *next;
} Node;

typedef struct List {
    Node *head;
    Node *tail;
} List;

int insert_node(List *list, void *data);
void do_on_each_data(List *list, void (*func)(void *data));
void free_list(List *list);

#endif
