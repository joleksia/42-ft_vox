#if defined (__cplusplus)
# pragma once
#endif
#
#if !defined (_ft_vox_world_h_)
# define _ft_vox_world_h_ 1

struct world_s {
    /* 'ecs' : 'ecs_s' object */
    struct
    ecs_s *ecs;

    /* 'pool' : 'thpool_s' object */
    struct
    thpool_s pool;

    /* 'chunks' : array of chunk pointers */
    struct
    chunk_s **chunks;

    /* 'delete' : queue of chunks to be deleted */
    struct
    queue_s *delete;

    /* 'order' : array of 'chunks' indices */
    int *order;

    /* 'center' : current world's center position (in chunks) */
    ivec3 center;

    /* 'seed' : 32-bit seed of the world */
    u32 seed;
};


extern struct world_s *ft_world_create(const int);

extern int ft_world_delete(struct world_s *);

extern int ft_world_update(struct world_s *);

extern int ft_world_render(struct world_s *);


extern int ft_world_chunk_center(struct world_s *, vec3);

extern int ft_world_chunk_delete(struct world_s *);

extern int ft_world_chunk_load(struct world_s *);


extern int ft_world_block_place(struct world_s *, vec3, enum block_e);

extern int ft_world_block_erase(struct world_s *, vec3);


extern enum block_e ft_world_get_block(struct world_s *, vec3);

extern struct chunk_s *ft_world_get_chunk(struct world_s *, vec3);

extern struct chunk_s *ft_world_get_chunk_by_origin(struct world_s *, ivec3);


extern int ft_world_chunk_in_bounds(struct world_s *, struct chunk_s *);

#endif /* _ft_vox_world_h_ */
