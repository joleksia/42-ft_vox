#include "ft_vox.h"

extern struct queue_s *ft_queue_create(void) {
    /* alloc. 'queue' */
    struct
    queue_s *queue = (struct queue_s *) calloc(1, sizeof(struct queue_s));
    if (!queue) { return (0); }

    /* return 'queue' */
    return (queue);
}


extern int ft_queue_delete(struct queue_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* dequeue every 'node' from 'self' */
    while (self->size) {
        struct
        node_s *node = ft_queue_dequeue(self);
        if (node) {
            /* release 'data' */
            void *data = node->data;
            if (data) {
                free(data);
            }

            /* release 'node' */
            free(node);
        }
    }

    /* release 'self' */
    free(self);

    /* success */
    return (0);
}


extern int ft_queue_enqueue(struct queue_s *self, struct node_s *node) {
    /* null-check */
    if (!self) { return (0); }
    if (!node) { return (0); }

    /* enqueue 'node' into 'self' */
    switch (self->size) {
        case (0): {
            self->size = 1;
            self->head = self->tail = node;
        } break;

        default: {
            self->size++;
            self->tail->next = node;
            self->tail = node;
        } break;
    }

    /* success */
    return (1);
}


extern struct node_s *ft_queue_dequeue(struct queue_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* dequeue 'head' of 'self' */
    struct
    node_s *node = self->head;
    switch (self->size) {
        case (0): break; 
        case (1): {
            self->head = self->tail = 0;
            self->size = 0;
        } break;

        default: {
            self->head = node->next;
            self->size--;

        } break;
    }

    /* return 'node' */
    return (node);
}
