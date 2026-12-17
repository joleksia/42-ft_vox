#if defined (__cplusplus)
# pragma once
#endif
#
#if !defined (_ft_vox_chunk_h_)
# define _ft_vox_chunk_h_ 1

enum chunk_state_e {

    FT_CHUNK_CREATED = 0, /* read-only */
    FT_CHUNK_DELETED,     /* read-only */

    FT_CHUNK_DATA_BAKE_SCHEDULE,
    FT_CHUNK_DATA_BAKE_FINISHED,

    FT_CHUNK_MESH_BAKE_SCHEDULE,
    FT_CHUNK_MESH_BAKE_FINISHED,

    FT_CHUNK_MESH_UPLOAD_SCHEDULE,
    FT_CHUNK_MESH_UPLOAD_FINISHED,

};


struct chunk_data_s {
    /* NOTE: must match 'enum block_type_e' */
    struct {
        u64 *arr;
        u32  cnt,
             cap;
    } v[3];
    struct {
        u16 *arr;
        u32  cnt,
             cap;
    } i[3];
};


struct chunk_mesh_s {
    /* NOTE: must match 'enum block_type_e' */
    GLuint vao[3],
           vbo[3],
           ibo[3],
           count[3];
};


struct chunk_s {
    /* 'parent' : world reference */
    struct
    world_s *parent;

    /* 'blocks' : array of blocks */
    enum
    block_e *blocks;

    /* 'atoms' : chunk atoms */
    struct {
        atomic_int delete;
        atomic_int state;
        atomic_int refer;
    } atoms;

    /* 'data' : CPU chunk data */
    struct
    chunk_data_s data;

    /* 'mesh' : GPU chunk data */
    struct
    chunk_mesh_s mesh;

    /* 'origin' : 'parent' position (in chunks) */
    ivec3 origin;

    /* 'seed' : inherit seed value from 'parent' */
    int seed;
};


extern struct chunk_s *ft_chunk_create(struct world_s *, ivec3, int);

extern int ft_chunk_delete(struct chunk_s *);

extern int ft_chunk_update(struct chunk_s *);

extern int ft_chunk_render(struct chunk_s *, enum block_type_e);


extern int ft_chunk_data_bake(struct chunk_s *);

extern int ft_chunk_mesh_bake(struct chunk_s *);

extern int ft_chunk_mesh_upload(struct chunk_s *);


extern enum block_e ft_chunk_get_block(struct chunk_s *, ivec3);

extern enum chunk_state_e ft_chunk_get_state(struct chunk_s *);

extern int ft_chunk_set_block(struct chunk_s *, ivec3, enum block_e);

extern int ft_chunk_set_state(struct chunk_s *, enum chunk_state_e);

#endif /* _ft_vox_chunk_h_ */
