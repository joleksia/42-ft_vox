#include "ft_vox.h"

/* static API */

static int __ft_world_load_chunks(struct world_s *);

static int __ft_world_cmp_btf(const void *, const void *, void *);

static int __ft_world_cmp_ftb(const void *, const void *, void *);

static int __ft_world_order(struct world_s *, int (*)(const void *, const void *, void *));

/* public API */

/* basic func. */

extern int ft_world_create(struct world_s **self, const int seed) {
    /* null-check */
    if (!self) { return (0); }

    /* alloc. 'world' */
    struct world_s *world = (struct world_s *) calloc(1, sizeof(struct world_s));

    /* alloc. 'ecs' */
    if (!ft_ecs_create(&world->ecs, world)) { ft_world_delete(world); return (0); }

    /* alloc 'pool' */
    if (!thp_create(&world->pool, SDL_GetCPUCount() - 1)) { ft_world_delete(world); return (0); }

    /* alloc. 'chunks' */
    int size = FT_RENDER_DIAMETER.x *
               FT_RENDER_DIAMETER.y *
               FT_RENDER_DIAMETER.z;
    world->chunks = (struct chunk_s **) calloc(size, sizeof(struct chunk_s *)); 
    world->delete = (struct chunk_s **) calloc(size, sizeof(struct chunk_s *));
    world->order  = (int *) calloc(size, sizeof(int));

    /* store 'seed' */
    world->seed = seed;

    /* return 'self' */
    *self = world;

    /* re-center the world at [0, 0, 0] */
    return (ft_world_center(*self, alg_ivec3(0.0, 0.0, 0.0)));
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
            /* get 'x', 'y' and 'z' */
            int x = 0,
                y = 0,
                z = 0;
            FT_WORLD_1D_3D(i, x, y, z);
            
            /* release 'chunk' */
            struct chunk_s *chunk = chunks[FT_WORLD_3D_1D(x, y, z)];
            if (chunk) {
                ft_chunk_delete(chunk);
            }
        }

        free(chunks);
    }

    /* release 'delete' */
    struct
    chunk_s **delete = self->delete;
    if (delete) {
        /* iterate on every 'delete' */
        for (int i = 0; i < size; i++) {
            /* release 'chunk' */
            struct chunk_s *chunk = delete[i];
            if (chunk) {
                ft_chunk_delete(chunk);
            }
        }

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
    
    /* iterate on every 'chunk' */
    int size = FT_RENDER_DIAMETER.x *
               FT_RENDER_DIAMETER.y *
               FT_RENDER_DIAMETER.z;
    __ft_world_order(self, __ft_world_cmp_ftb);
    for (int i = 0; i < size; i++) {
        struct
        chunk_s *chunk = self->chunks[self->order[i]];
        if (!chunk) { continue; }

        ft_chunk_update(chunk);
    }

    /* flush 'delete' array */
    return (ft_world_flush_delete(self));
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

    /* render : 'solid' */
    int size = FT_RENDER_DIAMETER.x *
               FT_RENDER_DIAMETER.y *
               FT_RENDER_DIAMETER.z;
    __ft_world_order(self, __ft_world_cmp_ftb);
    for (int i = 0; i < size; i++) {
        struct
        chunk_s *chunk = self->chunks[self->order[i]];
        if (!chunk) { continue; }

        ft_chunk_render(chunk, FT_BLOCK_TYPE_SOLID);
    }
    
    /* render : 'trans' */
    for (int i = 0; i < size; i++) {
        struct
        chunk_s *chunk = self->chunks[self->order[i]];
        if (!chunk) { continue; }

        ft_chunk_render(chunk, FT_BLOCK_TYPE_TRANS);
    }
    
    /* render : 'water' */
    __ft_world_order(self, __ft_world_cmp_btf);
    for (int i = 0; i < size; i++) {
        struct
        chunk_s *chunk = self->chunks[self->order[i]];
        if (!chunk) { continue; }

        ft_chunk_render(chunk, FT_BLOCK_TYPE_LIQUID);
    }

    /* success */
    return (1);
}

/* getter/setter func. */

extern int ft_world_get(struct world_s *self, int cx, int cy, int cz, struct chunk_s **result) {
    /* null-check */
    if (!self)  { return (0); }
    
    /* read 'origin' */
    ivec3 origin = self->origin;
    cx -= origin.x;
    cy -= origin.y;
    cz -= origin.z;
    
    /* check if 'chunk' is out-of-bounds */
    if ((u32) cx >= (u32) FT_RENDER_DIAMETER.x ||
        (u32) cy >= (u32) FT_RENDER_DIAMETER.y ||
        (u32) cz >= (u32) FT_RENDER_DIAMETER.z
    ) {
        *result = 0; return (0);
    }

    /* return 'result' */
    if (result) { *result = self->chunks[FT_WORLD_3D_1D(cx, cy, cz)]; }

    /* success */
    return (1);
}


extern int ft_world_get_near(struct world_s *self, int x, int y, int z, struct chunk_s **result) {
    /* null-check */
    if (!self) { return (0); }

    /* get the list of 'chunks' */
    struct
    chunk_s *chunks[6] = { 0 };
    ft_world_get(self, x,     y,     z - 1, &chunks[FT_FACE_NORTH]);
    ft_world_get(self, x,     y,     z + 1, &chunks[FT_FACE_SOUTH]);
    ft_world_get(self, x - 1, y,     z,     &chunks[FT_FACE_WEST]);
    ft_world_get(self, x + 1, y,     z,     &chunks[FT_FACE_EAST]);
    ft_world_get(self, x,     y - 1, z,     &chunks[FT_FACE_DOWN]);
    ft_world_get(self, x,     y + 1, z,     &chunks[FT_FACE_TOP]);

    /* copy 'chunks' to 'result' */
    if (result) { memcpy(result, chunks, sizeof(chunks)); }

    /* success */
    return (1);
}

/* other func. */

extern int ft_world_center(struct world_s *self, const ivec3 block) {
    /* null-check */
    if (!self) { return (0); }

    /* new 'center' chunk? */
    ivec3 center = alg_ivec3(block.x / FT_CHUNK_SIZE.x,
                             block.y / FT_CHUNK_SIZE.y,
                             block.z / FT_CHUNK_SIZE.z);

    /* left-down 'origin' of 'center' */
    ivec3 origin = alg_ivec3(center.x - FT_RENDER_DISTANCE.x,
                             center.y - FT_RENDER_DISTANCE.y,
                             center.z - FT_RENDER_DISTANCE.z);

    /* check if 'origin' changed */
    if (alg_ivec3eq(origin, self->origin)) {
        /* success (early) */
        return (1);
    }

    /* re-center 'self' */
    self->center = center;
    self->origin = origin;

    /* 'tmp' chunks, 'self->chunks' back-up */
    int size = FT_RENDER_DIAMETER.x *
               FT_RENDER_DIAMETER.y *
               FT_RENDER_DIAMETER.z;
    struct
    chunk_s **tmp = (struct chunk_s **) calloc(size, sizeof(struct chunk_s *));
    memcpy(tmp, self->chunks, size * sizeof(struct chunk_s *));
    memset(self->chunks, 0, size * sizeof(struct chunk_s *));

    /* pass 1.: check out-of-bounds */
    for (int i = 0; i < size; i++) {
        /* get 'chunk' from 'tmp' */
        struct
        chunk_s *chunk = tmp[i];
        if (!chunk) { continue; }

        /* get 'chunk's current position as integers */ 
        int cx = chunk->origin.x,
            cy = chunk->origin.y,
            cz = chunk->origin.z;

        /* case : 'chunk' out-of-bounds */
        if (ft_world_out_of_bounds(self, cx, cy, cz)) {
            /* add 'chunk' to 'delete' array */
            for (int j = 0; j < size; j++) {
                if (!self->delete[j]) {
                    atomic_store(&chunk->atoms.delete, 1);
                    self->delete[j] = chunk;
                    break;
                }
            }
        }
        /* case : 'chunk' in-bound */
        else {
            self->chunks[FT_WORLD_3D_1D(cx - origin.x,
                                        cy - origin.y,
                                        cz - origin.z)] = chunk;
        }
    }

    /* release 'tmp' */
    free(tmp);

    /* load 'null' chunks */
    return (__ft_world_load_chunks(self));
}


extern int ft_world_flush_delete(struct world_s *self) {
    /* null-check */
    if (!self) { return (0); }
    
    /* 'pool' reference  */    
    struct
    thpool_s *pool = &self->pool;

    /* iterate on 'delete' array */
    struct
    chunk_s **delete = self->delete;
    if (!delete) { return (0); }

    int size = FT_RENDER_DIAMETER.x *
               FT_RENDER_DIAMETER.y *
               FT_RENDER_DIAMETER.z;
    for (int i = 0; i < size; i++) {
        /* get 'chunk' */
        struct
        chunk_s *chunk = delete[i];
        if (!chunk) { continue; }
        
        /* drop all the 'chunk' jobs */
        int dropped = thp_dequeue(pool, chunk);
        atomic_fetch_sub(&chunk->atoms.refer, dropped);

        /* wait for all 'chunk's jobs to finish */
        if (atomic_load(&chunk->atoms.refer) == 0) {
            /* release 'delete[i]' */
            ft_chunk_delete(delete[i]); delete[i] = 0;
        }
    }

    /* success */
    return (1);
}


extern int ft_world_out_of_bounds(struct world_s *self, int cx, int cy, int cz) {
    /* null-check */
    if (!self) { return (0); }

    /* in-bounds 'status' */
    cx -= self->origin.x;
    cy -= self->origin.y;
    cz -= self->origin.z;
    int status = (u32) cx >= (u32) FT_RENDER_DIAMETER.x ||
                 (u32) cy >= (u32) FT_RENDER_DIAMETER.y ||
                 (u32) cz >= (u32) FT_RENDER_DIAMETER.z;

    /* return 'status' */
    return (status);
}

/* static API */

static int __ft_world_load_chunks(struct world_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* iterate on 'chunk' front-to-back */
    int size = FT_RENDER_DIAMETER.x *
               FT_RENDER_DIAMETER.y *
               FT_RENDER_DIAMETER.z;
    for (int i = 0; i < size; i++) {
        /* get 'chunk' from 'chunks' */
        struct
        chunk_s *chunk = self->chunks[i];
        if (chunk) { continue; }
        
        /* get 'x', 'y' and 'z' */
        int x = 0,
            y = 0,
            z = 0;
        FT_WORLD_1D_3D(i, x, y, z);
        ft_chunk_create(&chunk, self, x + self->origin.x,
                                      y + self->origin.y,
                                      z + self->origin.z);
        ft_chunk_alloc(chunk);

        /* store 'chunk' in 'self->loaded' */
        self->chunks[FT_WORLD_3D_1D(x, y, z)] = chunk;
    }

    /* sort 'order' back-to-front */
    __ft_world_order(self, __ft_world_cmp_ftb);

    /* success */
    return (1);
}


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

    float da = alg_ivec3distsq(world->center, ca->origin);
    float db = alg_ivec3distsq(world->center, cb->origin);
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

    float da = alg_ivec3distsq(world->center, ca->origin);
    float db = alg_ivec3distsq(world->center, cb->origin);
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
