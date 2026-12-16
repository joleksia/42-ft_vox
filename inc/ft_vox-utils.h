#if defined (__cplusplus)
# pragma once
#endif
#
#if !defined (_ft_vox_utils_h_)
# define _ft_vox_utils_h_ 1

/* 'struct node_s' : generic node data type */
struct node_s {
    /* 'data' : data held by the 'node' */
    void *data;

    /* 'next' : reference to the next 'node' */
    struct
    node_s *next;

    /* 'prev' : reference to the previous 'node' */
    struct
    node_s *prev;
};


/* 'enum face_e' : generic directions enumerator */
enum face_e {
    
    FT_NORTH = 0,
    FT_SOUTH = 1,
    FT_WEST = 2,
    FT_EAST = 3,
    FT_DOWN = 4,
    FT_TOP = 5,

    /* ... */

    FT_FACE_COUNT

};

struct chunk_s;

struct world_s;

extern int ft_block_index(ivec3);

extern int ft_chunk_index(ivec3);

extern ivec3 ft_chunk_origin(struct chunk_s *);

extern ivec3 ft_chunk_offset(struct chunk_s *);

extern ivec3 ft_chunk_global_to_origin(vec3);

extern ivec3 ft_chunk_global_to_block(vec3);

extern ivec3 ft_world_center(struct world_s *);

extern ivec3 ft_world_origin(struct world_s *);

extern ivec3 ft_world_offset(struct world_s *);

extern void *ft_memdup(void *, size_t);

#endif /* _ft_vox_utils_h_ */
