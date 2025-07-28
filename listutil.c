#include <stdlib.h>
#include "listutil.h"

int insert_node(List *list, void *data)
{
    Node *new_node = malloc(sizeof(Node));
    if (!new_node) return 0;

    new_node->data = data;
    new_node->next = NULL;

    if (list->head == NULL) {
        list->head = new_node;
        list->tail = new_node;
    } else {
        list->tail->next = new_node;
        list->tail = new_node;
    }
    return 1;
}

void do_on_each_data(List *list, void (*func)(void *data)) {
    Node* ptr = list->head;
    while (ptr != NULL)
    {
        func(ptr->data);
        ptr = ptr->next;
    }
}

void free_list(List *list)
{
    Node *current = list->head;
    while (current != NULL) {
        Node *next = current->next;
        free(current);
        current = next;
    }
    list->head = NULL;
    list->tail = NULL;
}