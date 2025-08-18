#include <stdlib.h>
#include "listutil.h"

/*
 * Append a new node with the given data to the end of the list.
 *
 * @param list Pointer to the list.
 * @param data Pointer to the data to store in the new node.
 * @return 1 on success, 0 if memory allocation fails.
 */
int append_node(List* list, void* data)
{
    Node* new_node = malloc(sizeof(Node)); /* New node to insert */
    if (!new_node) return 0;

    new_node->data = data;
    new_node->next = NULL;

    if (list->head == NULL)
    {
        list->head = new_node;
    }
    else
    {
        list->tail->next = new_node;
    }
    list->tail = new_node;
    return 1;
}


/*
 * Apply a function to each node's data in the list.
 *
 * @param list Pointer to the list.
 * @param func Function to call for each node's data.
 */
void for_each_node(List* list, void (*func)(void* data))
{
    Node* ptr = list->head; /* Current node in the iteration */
    while (ptr)
    {
        func(ptr->data);
        ptr = ptr->next;
    }
}

/*
 * Free all nodes in the list from head to tail and reset head and tail pointers.
 * Note: Does not free the data stored in the nodes.
 *
 * @param list Pointer to the list to free.
 */
void free_nodes(List* list)
{
    Node* current = list->head; /* Current node in the iteration */
    while (current)
    {
        Node* next = current->next; /* Next node in the list */
        free(current);
        current = next;
    }
    list->head = NULL;
    list->tail = NULL;
}
