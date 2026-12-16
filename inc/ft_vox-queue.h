#if defined (__cplusplus)
# pragma once
#endif
#
#if !defined (_ft_vox_queue_h_)
# define _ft_vox_queue_h_ 1

struct queue_s {
    size_t size;
    struct
    node_s *head,
           *tail;
};


extern struct queue_s *ft_queue_create(void);

extern int ft_queue_delete(struct queue_s *);

extern int ft_queue_enqueue(struct queue_s *, struct node_s *);

extern struct node_s *ft_queue_dequeue(struct queue_s *);

#endif /* _ft_vox_queue_h_ */
