#if defined (__cplusplus)
# pragma once
#endif
#
#if !defined (_ft_vox_h_)
# define _ft_vox_h_ 1
#
# define _GNU_SOURCE
# include <time.h>
# include <stdio.h>
# include <stddef.h>
# include <stdint.h>
# include <stdlib.h>
# include <stdarg.h>
# include <stdatomic.h>
#
# include "glld.h"
# include "perlin.h"
# include "thpool.h"
# include "algebra.h"
# include "stb_image.h"
#
# include <SDL2/SDL.h>
# include <SDL2/SDL_video.h>
# include <SDL2/SDL_mutex.h>
# include <SDL2/SDL_thread.h>
# include <SDL2/SDL_events.h>
#
# if !defined (countof)
#  define countof(arr) ((int) (sizeof((arr)) / sizeof(*(arr))))
# endif

/* typedefs */

typedef uint8_t u8;

typedef int8_t i8;

typedef int16_t i16;

typedef uint16_t u16;

typedef uint32_t u32;

typedef int32_t i32;

typedef uint64_t u64;

typedef int64_t i64;

typedef float f32;

typedef double f64;


/* ft_vox-utils.c */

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


/* ft_vox-queue.c */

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


/* ft_vox-state.c */

struct state_s {
    /* 'window' : current window reference */
    struct
    window_s *window;

    /* 'world' : current world reference */
    struct
    world_s *world;

    /* 'time' : time object */
    struct
    time_s *time;

    /* 'input' : input objects */
    struct {
        /* 'keyboard' : keyboard input object */
        struct
        keyboard_s *keyboard;
        
        /* 'mouse' : mouse input object */
        struct
        mouse_s *mouse;
    } input;

    /* 'gfx' : graphics objects */
    struct {
        /* shader objects */
        struct
        shader_s *shader1, /* 'shader1' : voxel shader  */
                 *shader2; /* 'shader2' : fluid shader */

        /* sampler atlases */
        struct
        sampler_s *atlas1, /* 'atlas1' : texture atlas of blocks */
                  *atlas2, /* 'atlas2' : texture atlas of items (TODO) */
                  *atlas3; /* 'atlas3' : texture atlas of text font (TODO) */

        /* projection matrices */
        mat4 matrix_p, /* 'matrix_p' : projection matrix */
             matrix_v, /* 'matrix_v' : view matrix       */
             matrix_m; /* 'matrix_m' : model matrix      */
    } gfx;
};


extern struct state_s STATE;


/* ft_vox-window.c */

struct window_s {
    void *window;
    void *context;
    
    ivec2 size;
    
    struct {
        u8 close : 1;
        u8 vsync : 1;
    } flags;
};


extern struct window_s *ft_window_create(const char *, const size_t, const size_t);

extern int ft_window_delete(struct window_s *);

extern int ft_window_poll_events(struct window_s *);

extern int ft_window_get_size(struct window_s *, int *, int *);


/* ft_vox-input.c */
    
struct keyboard_s {
    u8 current[SDL_NUM_SCANCODES];
    u8 previous[SDL_NUM_SCANCODES];
};


extern struct keyboard_s *ft_keyboard_create(void);

extern int ft_keyboard_delete(struct keyboard_s *);

extern int ft_keyboard_sync(struct keyboard_s *);


struct mouse_s {
    struct {
        vec2 current;
        vec2 previous;
        vec2 delta;
    } position;
    struct {
        u8 current[8];
        u8 previous[8];
    } input;
    int locked;
};


extern struct mouse_s *ft_mouse_create(void);

extern int ft_mouse_delete(struct mouse_s *);

extern int ft_mouse_sync(struct mouse_s *);

extern int ft_mouse_get_locked(struct mouse_s *);

extern int ft_mouse_set_locked(struct mouse_s *, int);


struct time_s {
    double current;
    double previous;
    double delta;
};


extern struct time_s *ft_time_create(void);

extern int ft_time_delete(struct time_s *);

extern int ft_time_sync(struct time_s *);


/* ft_vox-entity.c */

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


/* ft_vox-shader.c */

enum shader_type_e {

    FT_SHADER_VERTEX = 0,

    FT_SHADER_TESS_CTRL = 1,

    FT_SHADER_TESS_EVAL = 2,
    
    FT_SHADER_GEOMETRY = 3,
    
    FT_SHADER_FRAGMENT = 4,
    
    FT_SHADER_COMPUTE = 5,

    /* ... */

    FT_SHADER_TYPE_COUNT,

};


enum uniform_type_e {

    FT_UNIFORM_NONE = 0,

    FT_UNIFORM_INT1D,
    FT_UNIFORM_INT2D,
    FT_UNIFORM_INT3D,
    FT_UNIFORM_INT4D,

    FT_UNIFORM_UINT1D,
    FT_UNIFORM_UINT2D,
    FT_UNIFORM_UINT3D,
    FT_UNIFORM_UINT4D,

    FT_UNIFORM_FLOAT1D,
    FT_UNIFORM_FLOAT2D,
    FT_UNIFORM_FLOAT3D,
    FT_UNIFORM_FLOAT4D,
    
    FT_UNIFORM_MATRIX2,
    FT_UNIFORM_MATRIX3,
    FT_UNIFORM_MATRIX4,

    /* ... */

    FT_UNIFORM_TYPE_COUNT,

};


struct shader_s {
    /* 'id' : shader program's ID */
    GLuint id;

    /* 'pipeline' : shader's exec. pipeline */
    GLuint pipeline[FT_SHADER_TYPE_COUNT];

    /* 'uniforms' : shader's uniform location cache */
    struct {
        const char *name;
        GLint       location;
    } uniforms[64];
};


extern struct shader_s *ft_shader_create(void);

extern int ft_shader_delete(struct shader_s *);

extern int ft_shader_bind(struct shader_s *);

extern int ft_shader_load(struct shader_s *, FILE *, enum shader_type_e);

extern int ft_shader_uniform(struct shader_s *, const char *, enum uniform_type_e, const void *);

extern int ft_shader_uniform_get(struct shader_s *, const char *);


/* ft_vox-sampler.c */

struct sampler_s {
    /* 'id' : sampler's ID */
    GLuint id;

    GLsizei width,   /* 'width' : width of a sampler */
            height,  /* 'height' : height of a sampler */
            channel; /* 'channel' : count of channels of a sampler */
};


extern struct sampler_s *ft_sampler_create(const char *);

extern int ft_sampler_delete(struct sampler_s *);

extern int ft_sampler_bind(struct sampler_s *, const u32);


/* ft_vox-camera.c */

struct camera_s {
    /* 'position' : current camera position */
    vec3 position;

    /* 'rotation' : current camera rotation */
    vec3 rotation;

    /* 'fieldOfView' : current field of view (in radians) */
    f32 fieldOfView;

    /* 'nearPlane' : minimum visible space offset from "eyes" */
    f32 nearPlane;

    /* 'farPlane' : maximum visible space offset from "eyes" */
    f32 farPlane;
};


/* ft_vox-aabb.c */

struct aabb_s {
    /* 'min' : minimum point */
    vec3 min;

    /* 'max' : maximum point */
    vec3 max;
};


/* ft_vox-ray.c */

struct ray_s {
    /* 'r_pos1' : ray's start position */
    vec3 r_pos1;

    /* 'r_pos2' : ray's end position */
    vec3 r_pos2;
};


extern struct ray_s ft_ray_world(struct world_s *, vec3, vec3, float); 


/* ft_vox-block.c */

enum block_type_e {

    FT_BLOCK_TYPE_NULL = -1,
    
    FT_BLOCK_TYPE_TRANS = 0,
    FT_BLOCK_TYPE_SOLID = 1,
    FT_BLOCK_TYPE_FLUID = 2,

    /* ... */

    FT_BLOCK_TYPE_COUNT

};


enum block_e {
    
    FT_BLOCK_AIR = 0,

    FT_BLOCK_STONE,

    FT_BLOCK_DIRT,

    FT_BLOCK_GRASS,
    
    FT_BLOCK_SAND,
    
    FT_BLOCK_GRAVEL,

    FT_BLOCK_WATER,

    /* ... */

    FT_BLOCK_COUNT

};


struct block_s {
    /* 'id' : 16-bit numerical representation of a block */
    const enum
    block_e id : 16;

    /* 'type' : 8-bit block type ('solid', 'trans', 'sprite', etc.) */
    const enum
    block_type_e type : 8;
};

extern struct block_s BLOCKS[INT16_MAX];


extern ivec2 ft_block_texcoord(enum block_e, enum face_e);

/* ft_vox-chunk.c */

# define FT_CHUNK_SIZE ((ivec3) { .x = 16,\
                                  .y = 16,\
                                  .z = 16 } )

enum chunk_state_e {

    FT_CHUNK_CREATED = 0,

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

/* basic func. */

extern struct chunk_s *ft_chunk_create(struct world_s *, ivec3, int);

extern int ft_chunk_delete(struct chunk_s *);

extern int ft_chunk_update(struct chunk_s *);

extern int ft_chunk_render(struct chunk_s *, enum block_type_e);

/* getters/setters func. */

extern enum block_e ft_chunk_get_block(struct chunk_s *, ivec3);

extern int ft_chunk_set_block(struct chunk_s *, ivec3, enum block_e);

extern int ft_chunk_set_state(struct chunk_s *, enum chunk_state_e);

/* pipeline func. */

extern int ft_chunk_data_bake(struct chunk_s *);

extern int ft_chunk_mesh_bake(struct chunk_s *);

extern int ft_chunk_mesh_upload(struct chunk_s *);

/* utils. */

extern int ft_chunk_block_in_bounds(ivec3);


/* ft_vox-world.c */

# define FT_RENDER_DISTANCE ((ivec3) { .x = 8,\
                                       .y = 8,\
                                       .z = 8 } )
#
# define FT_RENDER_DIAMETER ((ivec3) { .x = FT_RENDER_DISTANCE.x * 2 + 1,\
                                       .y = FT_RENDER_DISTANCE.y * 2 + 1,\
                                       .z = FT_RENDER_DISTANCE.z * 2 + 1 } )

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

/* basic func. */

extern struct world_s *ft_world_create(const int);

extern int ft_world_delete(struct world_s *);

extern int ft_world_update(struct world_s *);

extern int ft_world_render(struct world_s *);

/* getter/setter func. */

extern enum block_e ft_world_get_block(struct world_s *, vec3);

extern struct chunk_s *ft_world_get_chunk(struct world_s *, vec3);

extern struct chunk_s *ft_world_get_chunk_by_origin(struct world_s *, ivec3);

/* chunk func. */

extern int ft_world_chunk_center(struct world_s *, vec3);

extern int ft_world_chunk_delete(struct world_s *);

extern int ft_world_chunk_load(struct world_s *);

/* block func. */

extern int ft_world_block_place(struct world_s *, vec3, enum block_e);

extern int ft_world_block_erase(struct world_s *, vec3);

/* utils. */

extern int ft_world_chunk_in_bounds(struct world_s *, struct chunk_s *);


/* ft_vox-worldgen.c */

# if !defined (FT_UPSAMPLE_STEP)
#  define FT_UPSAMPLE_STEP 4
# endif
#
# define FT_UPSAMPLE_SIZE ((ivec2) { FT_CHUNK_SIZE.x / FT_UPSAMPLE_STEP + 1,\
                                     FT_CHUNK_SIZE.y / FT_UPSAMPLE_STEP + 1 } )

struct worldgen_s {
    /* 'solid' : info. about solid block infill */
    struct {
        /* 'infill' : main block infill */
        const enum 
        block_e infill;

        /* 'min_y' : minimum Y-axis value (i.e. the deepest "ocean" point)
         * 'max_y' : maximum Y-axis value (i.e. the highest "mountain" peek)
         * */
        const int min_y,
                  max_y;
    } solid;

    /* 'fluid' : info. about fluid block infill */
    struct {
        /* 'infill' : main block infill */
        const enum 
        block_e infill;
    } fluid;

    /* 'generate' : algorithm used for chunk generation */
    int (*generate) (struct chunk_s *, struct worldgen_s *);
};

extern struct worldgen_s FT_PRESET_OVERWORLD;


extern int ft_worldgen_generate(struct chunk_s *, const struct worldgen_s *);

/* ... */

#endif /* _ft_vox_h_ */
