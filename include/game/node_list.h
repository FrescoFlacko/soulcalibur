#ifndef NODE_LIST_H
#define NODE_LIST_H

/* Fixed pool of linked nodes; the nodes follow the header. */
typedef struct Node {
    struct Node *prev, *next;
} Node;

typedef struct NodeList {
    Node *free;
    Node *used;
    Node *tail;
} NodeList;

#endif
