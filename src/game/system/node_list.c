/* @unit 8c0b6860-8c0b6900 @fill NOP:00 -round=zero -speed */
#include "game/node_list.h"

/* Chain `count` nodes of `size` bytes, stored right after the list, into the free part. */
void node_list_init(NodeList *list, int count, int size)
{
    Node *node = (Node *)(list + 1);
    Node *prev;
    int i;

    list->free = node;
    list->used = 0;
    prev = 0;
    for (i = 1; i < count; i++) {
        node->prev = prev;
        node->next = (Node *)((int)node + size);
        prev = node;
        node = node->next;
    }
    list->tail = node;
    node->prev = prev;
    node->next = 0;
}

/* Move the first free node to the end of the used part. */
void node_list_take(NodeList *list, Node **out)
{
    Node *node = list->free;
    Node *other;

    if (list->used != node) {
        other = node->next;
        list->free = other;
        other->prev = 0;
        other = list->tail;
        node->prev = other;
        node->next = 0;
        if (!list->used)
            list->used = node;
        list->tail = node;
        other->next = node;
        *out = node;
    } else
        *out = 0;
}

/* Give a used node back and step the caller's cursor to the one after it. */
void node_list_release(NodeList *list, Node **cursor)
{
    Node *node = *cursor;
    Node *prev = node->prev;
    Node *next = node->next;

    if (prev) {
        if (node == list->used)
            list->used = next;
        prev->next = next;
        if (!next)
            list->tail = prev;
        else
            next->prev = prev;
        prev = list->free;
        list->free = node;
        node->next = prev;
        node->prev = 0;
        prev->prev = node;
    } else
        list->used = next;
    *cursor = next;
}
