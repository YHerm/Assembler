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
int free_list(List *list);

#endif
