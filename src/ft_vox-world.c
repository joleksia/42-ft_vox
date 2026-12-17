#include "ft_vox.h"

/* static API */

static int __ft_world_cmp_btf(const void *, const void *, void *);

static int __ft_world_cmp_ftb(const void *, const void *, void *);

static int __ft_world_order(struct world_s *, int (*)(const void *, const void *, void *));

/* public API */

extern struct world_s *ft_world_create(const int seed) {
    /* alloc. 'world' */
    struct world_s *world = (struct world_s *) calloc(1, sizeof(struct world_s));
    if (!world) { return (0); }

    /* alloc. 'ecs' */
    struct ecs_s *ecs = ft_ecs_create(world);
    if (!ecs) {
        ft_world_delete(world); return (0);
    }
    world->ecs = ecs;

    /* alloc. 'pool' */
    if (!thp_create(&world->pool, SDL_GetCPUCount() - 1)) {
        ft_world_delete(world); return (0);
    }

    /* alloc. 'chunks' */
    int size = FT_RENDER_DIAMETER.x *
               FT_RENDER_DIAMETER.y *
               FT_RENDER_DIAMETER.z;
    world->chunks = (struct chunk_s **) calloc(size, sizeof(struct chunk_s *));

    /* alloc. 'delete' */
    struct
    queue_s *delete = ft_queue_create();
    if (!delete) {
        ft_world_delete(world); return (0);
    }
    world->delete = delete;

    /* alloc. 'order' buffer */
    world->order  = (int *) calloc(size, sizeof(int));

    /* store 'seed' */
    world->seed = seed;

    /* load 'chunks' */
    ft_world_chunk_load(world);

    /* return 'world' */
    return (world);
}


extern int ft_world_delete(struct world_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* release 'pool' */
    thp_delete(&self->pool);

    /* release 'ecs' */
    struct
    ecs_s *ecs = self->ecs;
    if (ecs) { ft_ecs_delete(ecs); }
        
    int size = FT_RENDER_DIAMETER.x *
               FT_RENDER_DIAMETER.y *
               FT_RENDER_DIAMETER.z;
   
    /* release 'chunks' */
    struct
    chunk_s **chunks = self->chunks;
    if (chunks) {
        /* iterate on every 'chunk' */
        for (int i = 0; i < size; i++) {
            /* release 'chunk' */
            struct chunk_s *chunk = chunks[i];
            if (chunk) {
                ft_chunk_delete(chunk);
            }
        }

        free(chunks);
    }

    /* dequeue 'delete' */
    struct
    queue_s *delete = self->delete;
    if (delete) {
        while (delete->size) {
            /* release 'node' */
            struct
            node_s *node = ft_queue_dequeue(delete);
            if (node) {
                /* release 'data' */
                ft_chunk_delete(node->data);

                /* release 'node' */
                free(node);
            }
        }
        /* release 'delete' */
        free(delete);
    }

    /* release 'order' */
    int *order = self->order;
    if (order) {
        free(order);
    }

    /* release 'self' */
    free(self);

    /* success */
    return (1);
}


extern int ft_world_update(struct world_s *self) {
    /* null-check */
    if (!self) { return (0); }
    
    /* update 'ecs' */
    struct
    ecs_s *ecs = self->ecs;
    if (ecs) {
        ft_ecs_update(ecs);
    }

    /* flush 'delete' array */
    ft_world_chunk_delete(self);
    
    /* iterate on every 'chunk' */
    __ft_world_order(self, __ft_world_cmp_ftb);
    int size = FT_RENDER_DIAMETER.x *
               FT_RENDER_DIAMETER.y *
               FT_RENDER_DIAMETER.z;
    for (int i = 0; i < size; i++) {
        struct
        chunk_s *chunk = self->chunks[self->order[i]];
        if (!chunk) { continue; }

        ft_chunk_update(chunk);
    }

    /* success */
    return (1);
}

extern int ft_world_render(struct world_s *self) {
    /* null-check */
    if (!self) { return (0); }
    
    /* render 'ecs' */
    struct
    ecs_s *ecs = self->ecs;
    if (ecs) {
        ft_ecs_render(ecs);
    }
    
    int size = FT_RENDER_DIAMETER.x *
               FT_RENDER_DIAMETER.y *
               FT_RENDER_DIAMETER.z;

    /* render : 'solid' */
    __ft_world_order(self, __ft_world_cmp_ftb);
    for (int i = 0; i < size; i++) {
        struct
        chunk_s *chunk = self->chunks[self->order[i]];
        if (chunk) {
            ft_chunk_render(chunk, FT_BLOCK_TYPE_SOLID);
        }
    }
    
    /* render : 'trans' */
    __ft_world_order(self, __ft_world_cmp_btf);
    for (int i = 0; i < size; i++) {
        struct
        chunk_s *chunk = self->chunks[self->order[i]];
        if (chunk) {
            ft_chunk_render(chunk, FT_BLOCK_TYPE_TRANS);
        }
    }
    
    /* render : 'water' */
    __ft_world_order(self, __ft_world_cmp_btf);
    for (int i = 0; i < size; i++) {
        struct
        chunk_s *chunk = self->chunks[self->order[i]];
        if (chunk) {
            ft_chunk_render(chunk, FT_BLOCK_TYPE_FLUID);
    
        }
    }

    /* success */
    return (1);
}


extern enum block_e ft_world_get_block(struct world_s *self, vec3 position) {
    /* null-check */
    if (!self) { return (0); }

    /* get 'chunk' */
    struct
    chunk_s *chunk = ft_world_get_chunk(self, position);
    if (!chunk) { return (0); }

    /* get 'block's position */
    ivec3 b_pos = ft_chunk_global_to_block(position);
          b_pos = alg_ivec3sub(b_pos, chunk->origin);

    /* get 'block' */
    return (ft_chunk_get_block(chunk, b_pos));
}


extern struct chunk_s *ft_world_get_chunk(struct world_s *self, vec3 position) {
    /* null-check */
    if (!self)  { return (0); }

    /* success */
    return (ft_world_get_chunk_by_origin(self, ft_chunk_global_to_origin(position)));
}


extern struct chunk_s *ft_world_get_chunk_by_origin(struct world_s *self, ivec3 c_origin) {
    /* null-check */
    if (!self) { return (0); }
    
    /* bound-check */
    c_origin = alg_ivec3sub(c_origin, ft_world_origin(self));
    if ((u32) c_origin.x >= (u32) FT_RENDER_DIAMETER.x ||
        (u32) c_origin.y >= (u32) FT_RENDER_DIAMETER.y ||
        (u32) c_origin.z >= (u32) FT_RENDER_DIAMETER.z
    ) {
        return (0);
    }

    /* get 'chunk' */
    struct
    chunk_s *chunk = self->chunks[ft_chunk_index(c_origin)];
    if (!chunk) { return (0); }

    /* state-check */
    if (ft_chunk_get_state(chunk) < FT_CHUNK_DATA_BAKE_FINISHED) {
        return (0);
    }

    /* success */
    return (chunk);
}


extern int ft_world_chunk_center(struct world_s *self, vec3 position) {
    /* null-check */
    if (!self) { return (0); }

    /* new 'center' chunk */
    ivec3 center = alg_ivec3div(alg_ivec3(position.x,
                                          position.y,
                                          position.z), FT_CHUNK_SIZE);

    /* check if 'center' changed */
    if (alg_ivec3eq(center, self->center)) { return (1); }

    /* 'tmp' chunks array */
    int size = FT_RENDER_DIAMETER.x *
               FT_RENDER_DIAMETER.y *
               FT_RENDER_DIAMETER.z;
    struct
    chunk_s **tmp = (struct chunk_s **) ft_memdup(self->chunks, size * sizeof(struct chunk_s *));
    if (!tmp) { return (0); }

    /* clear 'chunks' */
    for (int i = 0; i < size; i++) {
        self->chunks[i] = 0;
    }

    /* re-center 'self' */
    self->center = center;
    for (int i = 0; i < size; i++) {
        /* get 'chunk' from 'tmp' */
        struct
        chunk_s *chunk = tmp[i];
        if (!chunk) { continue; }
        
        /* get 'c_origin' */
        ivec3 c_origin = alg_ivec3sub(chunk->origin, ft_world_origin(self));

        /* case : 'chunk' in-bound */
        if (ft_world_chunk_in_bounds(self, chunk)) {
            /* insert 'chunk' in 'chunks' */
            self->chunks[ft_chunk_index(c_origin)] = chunk;
        }
        /* case : 'chunk' out-of-bounds */
        else {
            /* enqueue 'chunk' into 'delete' */
            struct
            node_s *node = (struct node_s *) calloc(1, sizeof(struct node_s));
            if (node) {
                node->data = chunk;
                if (!ft_queue_enqueue(self->delete, node)) {
                    free(node);
                }
            }
        }
    }

    /* release 'tmp' */
    free(tmp);

    /* load 'null' chunks */
    return (ft_world_chunk_load(self));
}


extern int ft_world_chunk_delete(struct world_s *self) {
    /* null-check */
    if (!self) { return (0); }
    
    /* 'pool' reference  */    
    struct
    thpool_s *pool = &self->pool;

    /* 'delete' reference */
    struct
    queue_s *delete = self->delete;

    /* dequeue 'head' of the 'delete' */
    size_t size = delete->size;
    while (size--) {
        struct
        node_s *node = ft_queue_dequeue(delete);
        if (!node) { break; }

        /* get 'chunk' */
        struct
        chunk_s *chunk = (struct chunk_s *) node->data;
        
        /* drop remaining jobs from 'node' */
        chunk->atoms.refer -= thp_dequeue(pool, chunk);

        /* case : no jobs left */
        if (chunk->atoms.refer == 0) {
            /* release 'chunk' */
            ft_chunk_delete(chunk);

            /* release 'node' */
            free(node);
        }

        /* case : some jobs left */
        else {
            /* enqueue 'node' back into 'delete' */
            ft_queue_enqueue(delete, node);
        }
    }
    
    /* success */
    return (1);
}


extern int ft_world_chunk_load(struct world_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* get 'w_origin' */
    ivec3 w_origin = ft_world_origin(self);

    /* iterate on every 'chunk' */
    for (int x = 0; x < FT_RENDER_DIAMETER.x; x++) {
    for (int y = 0; y < FT_RENDER_DIAMETER.y; y++) {
    for (int z = 0; z < FT_RENDER_DIAMETER.z; z++) {
        /* get 'index' */
        int index = ft_chunk_index(alg_ivec3(x, y, z)); 

        /* get 'chunk' from 'chunks' */
        struct
        chunk_s *chunk = self->chunks[index];
        if (chunk) { continue; }

        /* create and alloc. 'chunk' */
        ivec3 c_origin = alg_ivec3(x + w_origin.x,
                                   y + w_origin.y,
                                   z + w_origin.z);
        chunk = ft_chunk_create(self, c_origin, self->seed);

        /* store 'chunk' in 'self->loaded' */
        self->chunks[index] = chunk;
    }}}

    /* success */
    return (1);
}


extern int ft_world_block_place(struct world_s *self, vec3 position, enum block_e block) {
    /* null-check */
    if (!self) { return (0); }

    /* get 'chunk' */
    struct
    chunk_s *chunk = ft_world_get_chunk(self, position);
    if (!chunk) { return (0); }

    /* set 'block' */
    ivec3 b_pos = ft_chunk_global_to_block(position);
    if (ft_chunk_set_block(chunk, b_pos, block)) {
        /* set 'chunk's 'state' to 'mesh bake' */
        chunk->atoms.state = FT_CHUNK_DATA_BAKE_FINISHED;
    }
    
    /* success */
    return (1);
}


extern int ft_world_block_erase(struct world_s *self, vec3 position) {
    /* null-check */
    if (!self) { return (0); }

    /* get 'chunk' */
    struct
    chunk_s *chunk = ft_world_get_chunk(self, position);
    if (!chunk) { return (0); }

    /* set 'block' */
    ivec3 b_pos = ft_chunk_global_to_block(position);
    if (ft_chunk_set_block(chunk, b_pos, FT_BLOCK_AIR)) {
        /* set 'chunk's 'state' to 'mesh bake' */
        chunk->atoms.state = FT_CHUNK_DATA_BAKE_FINISHED;
    }
    
    /* success */
    return (1);
}


extern int ft_world_chunk_in_bounds(struct world_s *world, struct chunk_s *chunk) {
    /* null-check */
    if (!world) { return (0); }
    if (!chunk) { return (0); }

    /* bounds-check */
    ivec3 c_origin = alg_ivec3sub(ft_chunk_origin(chunk),
                                  ft_world_origin(world));
    return ((u32) c_origin.x < (u32) FT_RENDER_DIAMETER.x &&
            (u32) c_origin.y < (u32) FT_RENDER_DIAMETER.y &&
            (u32) c_origin.z < (u32) FT_RENDER_DIAMETER.z);
}

/* static API */

static int __ft_world_cmp_btf(const void *a, const void *b, void *c) {
    /* get 'world' */
    struct
    world_s *world = (struct world_s *) c;
    if (!world) { return (0); }

    /* get 'chunk's */
    struct
    chunk_s *ca = world->chunks[*(int *) a],
            *cb = world->chunks[*(int *) b];
    if (!ca) { return (0); }
    if (!cb) { return (0); }

    float da = alg_ivec3dstsq(world->center, ca->origin);
    float db = alg_ivec3dstsq(world->center, cb->origin);
    if (da > db) { return (-1); }
    if (da < db) { return (1); }
    return (0);
}


static int __ft_world_cmp_ftb(const void *a, const void *b, void *c) {
    /* get 'world' */
    struct
    world_s *world = (struct world_s *) c;
    if (!world) { return (0); }

    /* get 'chunk's */
    struct
    chunk_s *ca = world->chunks[*(int *) a],
            *cb = world->chunks[*(int *) b];
    if (!ca) { return (0); }
    if (!cb) { return (0); }

    float da = alg_ivec3dstsq(world->center, ca->origin);
    float db = alg_ivec3dstsq(world->center, cb->origin);
    if (da < db) { return (-1); }
    if (da > db) { return (1); }
    return (0);
}


static int __ft_world_order(struct world_s *self, int (*sort)(const void *, const void *, void *)) {
    /* null-check */
    if (!self) { return (0); }
    if (!sort) { return (0); }

    /* iterate on every 'chunks' */
    int size = FT_RENDER_DIAMETER.x *
               FT_RENDER_DIAMETER.y *
               FT_RENDER_DIAMETER.z;
    for (int i = 0; i < size; i++) {
        /* insert 'i' */ 
        self->order[i] = i;
    }

    /* use 'qsort' to sort 'order' */
    qsort_r(self->order, size, sizeof(int), sort, self);

    /* success */
    return (1);
}
