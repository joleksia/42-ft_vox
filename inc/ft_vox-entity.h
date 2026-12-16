#if defined (__cplusplus)
# pragma once
#endif
#
#if !defined (_ft_vox_entity_h_)
# define _ft_vox_entity_h_ 1

struct entity_s {
    /* 'parent' : parent reference */
    struct
    ecs_s *parent;
    
    /* 'delete' : function called on entity's deletion */
    int (*delete) (struct entity_s *);

    /* 'update' : function called on entity's update (main thread) */
    int (*update) (struct entity_s *);

    /* 'render' : function called on entity's render */
    int (*render) (struct entity_s *);

    /* 'data' : internal entity's data */
    void *data;
};


struct ecs_s {
    /* 'parent' : parent reference */
    struct
    world_s *parent;

    /* 'entities' : vector of entities */
    struct {
        struct
        entity_s **data;
        size_t count;
        size_t capacity;
    } entities;
};


extern struct ecs_s *ft_ecs_create(struct world_s *);

extern int ft_ecs_delete(struct ecs_s *);

extern int ft_ecs_update(struct ecs_s *);

extern int ft_ecs_render(struct ecs_s *);

extern int ft_ecs_insert(struct ecs_s *, struct entity_s *);

#endif /* _ft_vox_entity_h_ */
