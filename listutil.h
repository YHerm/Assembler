#ifndef LISTUTIL_H
#define LISTUTIL_H

/* Represents the classic Node data structure */
typedef struct Node
{
    void* data; /* Pointer to the node's data */
    struct Node* next; /* Pointer to the next node */
} Node;

/* Represents list of nodes */
typedef struct List
{
    Node* head; /* Pointer to the first node in the list */
    Node* tail; /* Pointer to the last node in the list */
} List;

/*
 * Append a new node with the given data to the end of the list.
 *
 * @param list Pointer to the list.
 * @param data Pointer to the data to store.
 * @return 1 on success, 0 if memory allocation fails.
 */
int append_node(List* list, void* data);

/*
 * Apply a function to each node's data in the list.
 *
 * @param list Pointer to the list.
 * @param func Function to call for each node's data.
 */
void for_each_node(List* list, void (*func)(void* data));

/*
 * Free all nodes in the list and reset head and tail to NULL.
 * Note: Does not free the data stored in nodes.
 *
 * @param list Pointer to the list.
 */
void free_nodes(List* list);

#endif
