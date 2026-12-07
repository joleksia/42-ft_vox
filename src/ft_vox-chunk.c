#include "ft_vox.h"

/* static API */

static const vec3 FT_VOXEL_POSITIONS[8] = { [0] = { .x = 0.0, .y = 0.0, .z = 0.0 },
                                            [1] = { .x = 1.0, .y = 0.0, .z = 0.0 },
                                            [2] = { .x = 1.0, .y = 1.0, .z = 0.0 },
                                            [3] = { .x = 0.0, .y = 1.0, .z = 0.0 },
                                            [4] = { .x = 0.0, .y = 0.0, .z = 1.0 },
                                            [5] = { .x = 1.0, .y = 0.0, .z = 1.0 },
                                            [6] = { .x = 1.0, .y = 1.0, .z = 1.0 },
                                            [7] = { .x = 0.0, .y = 1.0, .z = 1.0 }, };


static const vec2 FT_VOXEL_TEXCOORDS[4] = { [0] = { .x = 1.0, .y = 1.0 },
                                            [1] = { .x = 0.0, .y = 1.0 },
                                            [2] = { .x = 0.0, .y = 0.0 },
                                            [3] = { .x = 1.0, .y = 0.0 }, };


static const vec3 FT_VOXEL_NORMALS[6] = { [0] = {  0.0,  0.0, -1.0 },
                                          [1] = {  0.0,  0.0,  1.0 },
                                          [2] = { -1.0,  0.0,  0.0 },
                                          [3] = {  1.0,  0.0,  0.0 },
                                          [4] = {  0.0, -1.0,  0.0 },
                                          [5] = {  0.0,  1.0,  0.0 }, };


static const u8 FT_VOXEL_ORDERS[6][4] = { [0] = { 1, 0, 3, 2 },
                                          [1] = { 4, 5, 6, 7 },
                                          [2] = { 0, 4, 7, 3 },
                                          [3] = { 5, 1, 2, 6 },
                                          [4] = { 1, 0, 3, 2 },
                                          [5] = { 2, 3, 7, 6 }, };


static int __ft_cube_face(struct block_s *, struct chunk_s *, vec3, struct block_face_s *, enum side_e, u32);

static int __ft_vertex(vec3, vec2, vec3, u8, u64 *);

static int __ft_vertex_ambient(u8, u8, u8, u8 *); 

static int __ft_pushv(u64 **, u32 *, u32 *, u64 *, u32);

static int __ft_pushi(u16 **, u32 *, u32 *, u16 *, u32);

/* memory func. */

static int __ft_chunk_blocks_alloc(u32 **);

static int __ft_chunk_blocks_free(u32 *);

/* 'data' func. */

static int __ft_chunk_data_alloc(struct chunk_data_s *);

static int __ft_chunk_data_free(struct chunk_data_s *);

/* 'mesh' func. */

static int __ft_chunk_mesh_alloc(struct chunk_mesh_s *);

static int __ft_chunk_mesh_free(struct chunk_mesh_s *);

static int __ft_chunk_mesh_render_t(struct chunk_mesh_s *, struct chunk_s *);

static int __ft_chunk_mesh_render_s(struct chunk_mesh_s *, struct chunk_s *);

static int __ft_chunk_mesh_render_l(struct chunk_mesh_s *, struct chunk_s *);

/* pipeline func. */

static int __ft_chunk_data_bake(struct chunk_s *);

static int __ft_chunk_mesh_bake(struct chunk_data_s *, struct chunk_s *);

static int __ft_chunk_mesh_upload(struct chunk_mesh_s *, struct chunk_data_s *, struct chunk_s *);

/* public API */

/* basic func. */

extern int ft_chunk_create(struct chunk_s **self, struct world_s *parent, int x, int y, int z) {
    /* null-check */
    if (!self) { return (0); }

    /* alloc. 'chunk' */
    struct chunk_s *chunk = (struct chunk_s *) calloc(1, sizeof(struct chunk_s));
    if (!chunk) { return (0); }

    /* set 'chunk's 'parent' */
    chunk->parent = parent;

    /* set 'origin' */
    chunk->origin = alg_ivec3(x, y, z);

    /* set 'offset' */
    chunk->offset = alg_ivec3(x * FT_CHUNK_SIZE.x,
                              y * FT_CHUNK_SIZE.y,
                              z * FT_CHUNK_SIZE.z);

    /* set 'atoms' */
    atomic_store(&chunk->atoms.delete, 0);
    atomic_store(&chunk->atoms.refer,  0);
    atomic_store(&chunk->atoms.state,  FT_CHUNK_CREATE);

    /* return 'self' */
    *self = chunk;

    /* success */
    return (1);
}


extern int ft_chunk_delete(struct chunk_s *self) {
    /* null-check */
    if (!self) { return (0); } 

    /* release 'mesh' */
    __ft_chunk_mesh_free(&self->mesh);

    /* release 'data' */
    __ft_chunk_data_free(&self->data);

    /* release 'blocks' */
    __ft_chunk_blocks_free(self->blocks);
    
    /* release 'self' */
    free(self);

    /* success */
    return (1);
}


extern int ft_chunk_update(struct chunk_s *self) {
    /* null-check */
    if (!self) { return (0); }
    
    /* 'pool' reference  */    
    struct
    thpool_s *pool = &self->parent->pool;

    /* 'delete' check */
    if (atomic_load(&self->atoms.delete)) { return (1); }

    /* 'state' check */
    switch (atomic_load(&self->atoms.state)) {

        case (FT_CHUNK_CREATE):
        case (FT_CHUNK_DATA_BAKE_SCHEDULE): {
            /* schedule 'data_bake' */
            if (atomic_load(&self->atoms.state) == FT_CHUNK_CREATE) {
                atomic_store(&self->atoms.state, FT_CHUNK_DATA_BAKE_SCHEDULE);
                atomic_fetch_add(&self->atoms.refer, 1);
                if (!thp_queue(pool, self, (thfunc_t) ft_chunk_data_bake)) {
                    atomic_fetch_sub(&self->atoms.refer, 1);
                }
            }
        } break;

        case (FT_CHUNK_DATA_BAKE_FINISHED):
        case (FT_CHUNK_MESH_BAKE_SCHEDULE): {
            /* get 'near' chunks */
            struct
            chunk_s *near[6] = { 0 };
            ft_world_get_near(self->parent, self->origin.x,
                                            self->origin.y,
                                            self->origin.z, near);

            /* check if 'near' chunks are 'ready' */
            u8 ready = 1;
            for (enum side_e side = 0; side < 6; side++) {
                /* check if 'near' is 'null' */
                if (!near[side]) { ready = 0; break; }

                /* check if 'near' hadn't bake 'data' */
                if (atomic_load(&near[side]->atoms.state) < FT_CHUNK_DATA_BAKE_FINISHED) {
                    ready = 0; break;
                }
            }

            /* if 'ready'... */
            if (ready) {
                /* schedule 'mesh_bake' */
                if (atomic_load(&self->atoms.state) == FT_CHUNK_DATA_BAKE_FINISHED) {
                    atomic_store(&self->atoms.state, FT_CHUNK_MESH_BAKE_SCHEDULE);
                    atomic_fetch_add(&self->atoms.refer, 1);
                    if (!thp_queue(pool, self, (thfunc_t) ft_chunk_mesh_bake)) {
                        atomic_fetch_sub(&self->atoms.refer, 1);
                    }
                }
            }
        } break;

        case (FT_CHUNK_MESH_BAKE_FINISHED):
        case (FT_CHUNK_MESH_UPLOAD_SCHEDULE): {
            /* schedule 'mesh_upload' */
            if (atomic_load(&self->atoms.state) == FT_CHUNK_MESH_BAKE_FINISHED) {
                atomic_store(&self->atoms.state, FT_CHUNK_MESH_UPLOAD_SCHEDULE);
                atomic_fetch_add(&self->atoms.refer, 1);
                if (!ft_chunk_mesh_upload(self)) {
                    atomic_fetch_sub(&self->atoms.refer, 1);
                }
            }
        } break;
    }

    /* success */
    return (1);
}


extern int ft_chunk_render(struct chunk_s *self, enum block_type_e type) {
    /* null-check */
    if (!self) { return (0); }

    /* 'delete' check */
    if (atomic_load(&self->atoms.delete)) { return (1); }

    /* 'state' check */
    switch (atomic_load(&self->atoms.state)) {
        case (FT_CHUNK_MESH_UPLOAD_FINISHED): {
            /* get 'mesh' */
            struct
            chunk_mesh_s *mesh = &self->mesh;

            /* 'type' check */
            switch (type) {
                case (FT_BLOCK_TYPE_TRANS) : {
                    if (mesh->count[type] > 0) {
                        __ft_chunk_mesh_render_t(mesh, self);
                    }
                } break;

                case (FT_BLOCK_TYPE_SOLID) : {
                    if (mesh->count[type] > 0) {
                        __ft_chunk_mesh_render_s(mesh, self);
                    }
                } break;

                case (FT_BLOCK_TYPE_LIQUID) : {
                    if (mesh->count[type] > 0) {
                        __ft_chunk_mesh_render_l(mesh, self);
                    }
                } break;

                default: { return (0); }
            }
        } break;

        default: { } break;
    }

        

    /* success */
    return (1);
}

/* memory func. */

extern int ft_chunk_alloc(struct chunk_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* create 'blocks' */
    if (!__ft_chunk_blocks_alloc(&self->blocks)) {
        ft_chunk_delete(self);
        return (0);
    }

    /* create 'data' */
    if (!__ft_chunk_data_alloc(&self->data)) {
        ft_chunk_delete(self);
        return (0);
    }
    
    /* create 'mesh' */
    if (!__ft_chunk_mesh_alloc(&self->mesh)) {
        ft_chunk_delete(self);
        return (0);
    }

    /* success */
    return (1);
}

/* getters/setters func. */

extern int ft_chunk_get(struct chunk_s *self, int bx, int by, int bz, u32 *result) {
    /* null-check */
    if (!self) { return (0); }

    int cx = self->origin.x;
    if (bx < 0) {
        cx--; bx += FT_CHUNK_SIZE.x;
    } else if (bx >= FT_CHUNK_SIZE.x) {
        cx++; bx -= FT_CHUNK_SIZE.x;
    }

    int cy = self->origin.y;
    if (by < 0) {
        cy--; by += FT_CHUNK_SIZE.y;
    } else if (by >= FT_CHUNK_SIZE.y) {
        cy++; by -= FT_CHUNK_SIZE.y;
    }

    int cz = self->origin.z;
    if (bz < 0) {
        cz--; bz += FT_CHUNK_SIZE.z;
    } else if (bz >= FT_CHUNK_SIZE.z) {
        cz++; bz -= FT_CHUNK_SIZE.z;
    }

    /* get actual 'self' (bound-check) */
    if (cx != self->origin.x ||
        cy != self->origin.y ||
        cz != self->origin.z
    ) {
        ft_world_get(self->parent, cx, cy, cz, &self);
        if (!self) {
            if (result) {
                *result = 0;
            }

            /* failure */
            return (0);
        }
    }
   
    /* get 'block' */
    u32 block = 0;
    if (self->blocks) { block = self->blocks[FT_CHUNK_3D_1D(bx, by, bz)]; }

    /* return 'result' */
    if (result) { *result = block; }

    /* success */
    return (1);
}


extern int ft_chunk_get_near(struct chunk_s *self, int x, int y, int z, u32 *result) {
    /* null-check */
    if (!self) { return (0); }

    /* get the list of 'blocks' */
    u32 blocks[6] = { 0 };
    ft_chunk_get(self, x,     y,     z - 1, &blocks[0]);
    ft_chunk_get(self, x,     y,     z + 1, &blocks[1]);
    ft_chunk_get(self, x - 1, y,     z,     &blocks[2]);
    ft_chunk_get(self, x + 1, y,     z,     &blocks[3]);
    ft_chunk_get(self, x,     y - 1, z,     &blocks[4]);
    ft_chunk_get(self, x,     y + 1, z,     &blocks[5]);

    /* copy 'blocks' to 'result' */
    if (result) { memcpy(result, blocks, sizeof(blocks)); }

    /* success */
    return (1);
}


extern int ft_chunk_set(struct chunk_s *self, int bx, int by, int bz, int id) {
    /* null-check */
    if (!self) { return (0); }

    bx = alg_clamp(bx, 0, FT_CHUNK_SIZE.x - 1),
    by = alg_clamp(by, 0, FT_CHUNK_SIZE.y - 1),
    bz = alg_clamp(bz, 0, FT_CHUNK_SIZE.z - 1);

    /* set 'id' */
    if (self->blocks) { self->blocks[FT_CHUNK_3D_1D(bx, by, bz)] = id; }

    /* success */
    return (1);
}

/* pipeline func. */

extern int ft_chunk_data_bake(struct chunk_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* call func. */
    int status = __ft_chunk_data_bake(self);
    atomic_fetch_sub(&self->atoms.refer, 1);
    atomic_store(&self->atoms.state, status ? FT_CHUNK_DATA_BAKE_FINISHED :
                                              FT_CHUNK_DATA_BAKE_SCHEDULE);

    /* return 'status' */
    return (status);
}


extern int ft_chunk_mesh_bake(struct chunk_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* call func. */
    int status = __ft_chunk_mesh_bake(&self->data, self);
    atomic_fetch_sub(&self->atoms.refer, 1);
    atomic_store(&self->atoms.state, status ? FT_CHUNK_MESH_BAKE_FINISHED :
                                              FT_CHUNK_MESH_BAKE_SCHEDULE);

    /* return 'status' */
    return (status);
}


extern int ft_chunk_mesh_upload(struct chunk_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* call func. */
    int status = __ft_chunk_mesh_upload(&self->mesh, &self->data, self);
    atomic_fetch_sub(&self->atoms.refer, 1);
    atomic_store(&self->atoms.state, status ? FT_CHUNK_MESH_UPLOAD_FINISHED :
                                              FT_CHUNK_MESH_UPLOAD_SCHEDULE);

    /* return 'status' */
    return (status);
}

/* static API */

static int __ft_vertex(vec3 position, vec2 texcoord, vec3 normals, u8 ambient, u64 *vertex) {
    /* null-check */
    if (!vertex) { return (0); }

    /* 'vertex's lower 32-bits */
    u8 x = position.x,
       y = position.y,
       z = position.z;
    u8 f = ((normals.x != 0.0)) << 0 | ((normals.x < 0.0) << 1)|
           ((normals.y != 0.0)) << 2 | ((normals.y < 0.0) << 3)|
           ((normals.z != 0.0)) << 4 | ((normals.z < 0.0) << 5);
    u32 lo = (x <<  0)|
             (y <<  8)|
             (z << 16)|
             (f << 24);


    /* 'vertex's higher 32-bits */
    u8 u = texcoord.x,
       v = texcoord.y;
    u8 ao = ambient;
    u32 hi = (u  <<  0)|
             (v  <<  8)|
             (ao << 16);
    if (vertex) { *vertex = ((u64) lo) | ((u64) hi << 32); }

    /* success */
    return (1);
}


static int __ft_vertex_ambient(u8 side1, u8 side2, u8 corner, u8 *ao) {
    /* null-check */
    if (!ao) { return (0); }

    *ao = 0;
    if (side1 && side2) { return (1); }

    *ao = 3 - (side1 + side2 + corner);

    /* success */
    return (1);
}


/* Face vertices:
 *
 * [3]----[2]
 *  |      |
 *  |      |
 *  |      |
 * [0]----[1]
 *
 * > [0] : { .x = 0.0, .y = 0.0, .z = 0.0 }
 * > [1] : { .x = 1.0, .y = 0.0, .z = 0.0 }
 * > [2] : { .x = 1.0, .y = 1.0, .z = 0.0 }
 * > [3] : { .x = 0.0, .y = 1.0, .z = 0.0 }
 *
 *
 * Face incides:
 * > [0] : { 0, 1, 2 }
 * > [1] : { 2, 3, 0 }
 * > { 0, 1, 2, 3 }
 *
 *
 * Cube vertices:
 *
 *    [7]-----[6]
 *    /|      /|
 *   / |     / |
 * [3]-+---[2] |
 *  | [4]---+-[5]
 *  | /     | /
 *  |/      |/
 * [0]-----[1]
 *
 * > [0] : { .x = 0.0, .y = 0.0, .z = 0.0 }
 * > [1] : { .x = 1.0, .y = 0.0, .z = 0.0 }
 * > [2] : { .x = 1.0, .y = 1.0, .z = 0.0 }
 * > [3] : { .x = 0.0, .y = 1.0, .z = 0.0 }
 * > [4] : { .x = 0.0, .y = 0.0, .z = 1.0 }
 * > [5] : { .x = 1.0, .y = 0.0, .z = 1.0 }
 * > [6] : { .x = 1.0, .y = 1.0, .z = 1.0 }
 * > [7] : { .x = 0.0, .y = 1.0, .z = 1.0 }
 *
 *
 * Cube indices:
 *
 * 1. NORTH:
 * > [0] : { 1, 0, 3 }
 * > [1] : { 1, 3, 2 }
 * > { 1, 0, 3, 2 }
 *
 * 2. SOUTH:
 * > [0] : { 4, 5, 6 }
 * > [1] : { 4, 6, 7 }
 * > { 4, 5, 6, 7 }
 *
 * 3. WEST:
 * > [0] : { 0, 4, 7 }
 * > [1] : { 0, 7, 3 }
 * > { 0, 4, 7, 3 }
 *
 * 4. EAST:
 * > [0] : { 5, 1, 2 }
 * > [1] : { 5, 2, 6 }
 * > { 5, 1, 2, 6 }
 *
 * 5. DOWN:
 * > [0] : { 4, 5, 1 }
 * > [1] : { 4, 1, 0 }
 * > { 4, 5, 1, 0 }
 *
 * 6. TOP:
 * > [0] : { 2, 3, 7 }
 * > [1] : { 2, 7, 6 }
 * > { 2, 3, 7, 6 }
 *
 * */
static int __ft_cube_face(struct block_s *block, struct chunk_s *chunk, vec3 position, struct block_face_s *face, enum side_e side, u32 offset) {
    /* null-check */
    if (!chunk) { return (0); }
    if (!block) { return (0); }
    if (!face)  { return (0); }
    
    /* get 'face'-based 'texcoord' */
    vec2 texcoord = { 0 };
    block->texcoord(block, &texcoord, side);

    /* pre-define 'order' 2D-array of integers */
    const u8 tangent[6][2] = {
        [FT_NORTH] = { 0, 1 },
        [FT_SOUTH] = { 0, 1 },
        [FT_WEST]  = { 1, 2 },
        [FT_EAST]  = { 1, 2 },
        [FT_DOWN]  = { 0, 2 },
        [FT_TOP]   = { 0, 2 }, };

    /* prepare 'ambients' array of integers */
    u8 ambients[4] = { 0 };

    /* set 'vertices' */
    for (size_t i = 0; i < 4; i++) {
        vec3 p = FT_VOXEL_POSITIONS[FT_VOXEL_ORDERS[side][i]];
        vec2 t = FT_VOXEL_TEXCOORDS[i];
        vec3 n = FT_VOXEL_NORMALS[side];

        int p2[3] = { p.x > 0.5,
                      p.y > 0.5,
                      p.z > 0.5 };

        int a1 = tangent[side][0],
            a2 = tangent[side][1];
        int d1 = p2[a1] ? 1 : -1,
            d2 = p2[a2] ? 1 : -1;

        int s1o[3] = { n.x, n.y, n.z };
        int s2o[3] = { n.x, n.y, n.z };
        int c1o[3] = { n.x, n.y, n.z };
        s1o[a1] += d1; s2o[a2] += d2;
        c1o[a1] += d1; c1o[a2] += d2;

        /* get blocks around */
        u32 s1 = 0;
        ft_chunk_get(chunk, position.x + s1o[0],
                            position.y + s1o[1],
                            position.z + s1o[2], &s1);

        u32 s2 = 0;
        ft_chunk_get(chunk, position.x + s2o[0],
                            position.y + s2o[1],
                            position.z + s2o[2], &s2);

        u32 c1 = 0;
        ft_chunk_get(chunk, position.x + c1o[0],
                            position.y + c1o[1],
                            position.z + c1o[2], &c1);

        /* get 'ambient'... */
        u8 ambient = 0;
        __ft_vertex_ambient(BLOCKS[s1].type == FT_BLOCK_TYPE_SOLID,
                            BLOCKS[s2].type == FT_BLOCK_TYPE_SOLID,
                            BLOCKS[c1].type == FT_BLOCK_TYPE_SOLID, &ambient);
        
        /* set 'ambients' */
        ambients[i] = ambient;


        /* get 'vertex'... */
        p = alg_vec3add(p, position);
        t = alg_vec2add(t, texcoord);
        u64 vertex = 0;
        __ft_vertex(p, t, n, ambient, &vertex);

        /* set 'v's */
        face->v[i] = vertex;
    }
    
    /* set 'i's */
    if (ambients[0] + ambients[2] >= ambients[1] + ambients[3]) {
        face->i[0] = offset + 0; face->i[1] = offset + 1; face->i[2] = offset + 2;
        face->i[3] = offset + 0; face->i[4] = offset + 2; face->i[5] = offset + 3;
    } else {
        face->i[0] = offset + 0; face->i[1] = offset + 1; face->i[2] = offset + 3;
        face->i[3] = offset + 1; face->i[4] = offset + 2; face->i[5] = offset + 3;
    }

    /* success */
    return (1);
}


static int __ft_pushv(u64 **arr, u32 *cnt, u32 *cap, u64 *dat, u32 siz) {
    /* 'cap' check */
    if (*cnt + siz > *cap) {
        /* create 'newcap' capacity */
        u32 newcap = *cap * 2;
        if (!newcap) { newcap = 1; }

        /* resize 'newcap' until it's greater than 'cnt' + 'siz' */
        while (newcap < *cnt + siz) {
            newcap *= 2;
        }

        /* alloc. 'tmp' */
        u64 *tmp = (u64 *) realloc(*arr, newcap * sizeof(u64));
        if (!tmp) {
            return (0);
        }

        /* return 'tmp' and 'newcap' */
        *arr = tmp;
        *cap = newcap;
    }

    /* concat. 'dat' to 'arr' */
    memcpy(*arr + *cnt, dat, siz * sizeof(u64));
    *cnt += siz;

    /* success */
    return (1);
}


static int __ft_pushi(u16 **arr, u32 *cnt, u32 *cap, u16 *dat, u32 siz) {
    /* 'cap' check */
    if (*cnt + siz > *cap) {
        /* create 'newcap' capacity */
        u32 newcap = *cap * 2;
        if (!newcap) { newcap = 1; }

        /* resize 'newcap' until it's greater than 'cnt' + 'siz' */
        while (newcap < *cnt + siz) {
            newcap *= 2;
        }

        /* alloc. 'tmp' */
        u16 *tmp = (u16 *) realloc(*arr, newcap * sizeof(u16));
        if (!tmp) {
            return (0);
        }

        /* return 'tmp' and 'newcap' */
        *arr = tmp;
        *cap = newcap;
    }

    /* concat. 'dat' to 'arr' */
    memcpy(*arr + *cnt, dat, siz * sizeof(u16));
    *cnt += siz;

    /* success */
    return (1);
}


static int __ft_chunk_blocks_alloc(u32 **self) {
    if (!self) { return (0); }

    /* alloc. 'blocks' */
    u32 *blocks = (u32 *) calloc(FT_CHUNK_SIZE.x *
                                 FT_CHUNK_SIZE.y *
                                 FT_CHUNK_SIZE.z, sizeof(u32));
    if (!blocks) { return (0); }

    /* return 'self' */
    *self = blocks;

    /* success */
    return (1);
}


static int __ft_chunk_blocks_free(u32 *self) {
    if (!self) { return (0); }

    /* release 'self' */
    free(self);

    /* success */
    return (1);
}


static int __ft_chunk_data_alloc(struct chunk_data_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* clear 'self' */
    memset(self, 0, sizeof(struct chunk_data_s));

    /* alloc. 'self' */
    for (int i = 0; i < FT_BLOCK_TYPE_COUNT; i++) {
        self->v[i].cnt = self->i[i].cnt = 0;
        self->v[i].cap = self->i[i].cap = 1;
        self->v[i].arr = (u64 *) calloc(self->v[i].cap, sizeof(u64));
        self->i[i].arr = (u16 *) calloc(self->i[i].cap, sizeof(u16));
    }

    /* success */
    return (1);
}


static int __ft_chunk_data_free(struct chunk_data_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* release 'self' */
    for (int i = 0; i < FT_BLOCK_TYPE_COUNT; i++) {
        self->v[i].cnt = self->i[i].cnt = 0;
        self->v[i].cap = self->i[i].cap = 0;
    
        free(self->v[i].arr);
        self->v[i].arr = 0;
    
        free(self->i[i].arr);
        self->i[i].arr = 0; 
    }

    /* success */
    return (1);
}


static int __ft_chunk_mesh_alloc(struct chunk_mesh_s *self) {
    /* null-check */
    if (!self) { return (0); }
    
    /* clear 'self' */
    memset(self, 0, sizeof(struct chunk_mesh_s));

    /* create 'vbo's */
    glCreateBuffers(3, self->vbo);
    
    /* create 'ibo's */
    glCreateBuffers(3, self->ibo);

    /* create 'vao's */
    glCreateVertexArrays(3, self->vao);
    
    /* config. 'vao's */
    for (size_t i = 0; i < FT_BLOCK_TYPE_COUNT; i++) {
        /* 'vao' layout */
        glEnableVertexArrayAttrib(self->vao[i], 0);
        glVertexArrayAttribBinding(self->vao[i], 0, 0);
        glVertexArrayAttribIFormat(self->vao[i], 0, 2, GL_UNSIGNED_INT, 0);

        /* bind 'vbo' and 'ibo' */
        glVertexArrayVertexBuffer(self->vao[i], 0,
                                  self->vbo[i], 0,
                                  sizeof(u64));

        glVertexArrayElementBuffer(self->vao[i],
                                   self->ibo[i]);
    }

    /* success */
    return (1);
}


static int __ft_chunk_mesh_free(struct chunk_mesh_s *self) {
    /* null-check */
    if (!self) { return (0); }
    
    /* release 'self' */
    glDeleteVertexArrays(3, self->vao);
    glDeleteBuffers(3, self->vbo);
    glDeleteBuffers(3, self->ibo);
    
    /* clear 'self' */
    memset(self, 0, sizeof(struct chunk_mesh_s));

    /* success */
    return (1);
}


static int __ft_chunk_mesh_render_t(struct chunk_mesh_s *self, struct chunk_s *chunk) {
    /* null-check */
    if (!self)  { return (0); }
    if (!chunk) { return (0); }

    /* configure OpenGL */
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    /* 'u_model' matrix */
    vec3 trans = alg_vec3(chunk->offset.x,
                          chunk->offset.y,
                          chunk->offset.z);
    mat4 u_model = alg_mat4trans(trans);

    /* configure shader */
    ft_shader_bind(STATE.gfx.block);
    ft_shader_uniform(STATE.gfx.block, "u_proj", FT_UNIFORM_MATRIX4, &STATE.gfx.proj);
    ft_shader_uniform(STATE.gfx.block, "u_view", FT_UNIFORM_MATRIX4, &STATE.gfx.view);
    ft_shader_uniform(STATE.gfx.block, "u_model", FT_UNIFORM_MATRIX4, &u_model);

    /* draw-call */
    glBindVertexArray(self->vao[FT_BLOCK_TYPE_TRANS]);
    glDrawElements(GL_TRIANGLES, self->count[FT_BLOCK_TYPE_TRANS], GL_UNSIGNED_SHORT, (GLvoid *) (0));

    /* success */
    return (1);
}


static int __ft_chunk_mesh_render_s(struct chunk_mesh_s *self, struct chunk_s *chunk) {
    /* null-check */
    if (!self)  { return (0); }
    if (!chunk) { return (0); }

    /* configure OpenGL */
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    
    glDisable(GL_BLEND);
    
    /* 'u_model' matrix */
    vec3 trans = alg_vec3(chunk->offset.x,
                          chunk->offset.y,
                          chunk->offset.z);
    mat4 u_model = alg_mat4trans(trans);

    /* configure shader */
    ft_shader_bind(STATE.gfx.block);
    ft_shader_uniform(STATE.gfx.block, "u_proj", FT_UNIFORM_MATRIX4, &STATE.gfx.proj);
    ft_shader_uniform(STATE.gfx.block, "u_view", FT_UNIFORM_MATRIX4, &STATE.gfx.view);
    ft_shader_uniform(STATE.gfx.block, "u_model", FT_UNIFORM_MATRIX4, &u_model);

    /* draw-call */
    glBindVertexArray(self->vao[FT_BLOCK_TYPE_SOLID]);
    glDrawElements(GL_TRIANGLES, self->count[FT_BLOCK_TYPE_SOLID], GL_UNSIGNED_SHORT, (GLvoid *) (0));

    /* success */
    return (1);
}


static int __ft_chunk_mesh_render_l(struct chunk_mesh_s *self, struct chunk_s *chunk) {
    /* null-check */
    if (!self)  { return (0); }
    if (!chunk) { return (0); }

    /* configure OpenGL */
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    /* 'u_model' matrix */
    vec3 trans = alg_vec3(chunk->offset.x,
                          chunk->offset.y,
                          chunk->offset.z);
    mat4 u_model = alg_mat4trans(trans);

    /* 'u_tint' color */
    vec4 u_tint = alg_vec4(0.247,
                           0.463,
                           0.894,
                           1.000);

    /* configure shader */
    ft_shader_bind(STATE.gfx.water);
    ft_shader_uniform(STATE.gfx.water, "u_proj", FT_UNIFORM_MATRIX4, &STATE.gfx.proj);
    ft_shader_uniform(STATE.gfx.water, "u_view", FT_UNIFORM_MATRIX4, &STATE.gfx.view);
    ft_shader_uniform(STATE.gfx.water, "u_model", FT_UNIFORM_MATRIX4, &u_model);
    ft_shader_uniform(STATE.gfx.water, "u_tint", FT_UNIFORM_FLOAT4D, &u_tint);

    /* draw-call */
    glBindVertexArray(self->vao[FT_BLOCK_TYPE_LIQUID]);
    glDrawElements(GL_TRIANGLES, self->count[FT_BLOCK_TYPE_LIQUID], GL_UNSIGNED_SHORT, (GLvoid *) (0));

    /* success */
    return (1);
}


static int __ft_chunk_data_bake(struct chunk_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* run 'generate' algorithm */
    return (ft_worldgen_generate(self->parent, self));
}


static int __ft_chunk_mesh_bake(struct chunk_data_s *self, struct chunk_s *chunk) {
    /* null-check */
    if (!self)  { return (0); }
    if (!chunk) { return (0); }

    /* prepare 'self' vectors */
    self->v[0].cnt = self->i[0].cnt = 0;
    self->v[1].cnt = self->i[1].cnt = 0;
    self->v[2].cnt = self->i[2].cnt = 0;
    
    /* iterate on every 'block' */
    int size = FT_CHUNK_SIZE.x *
               FT_CHUNK_SIZE.y *
               FT_CHUNK_SIZE.z;
    for (int i = 0; i < size; i++) {
        /* get 'x', 'y', and 'z' */
        int x = 0, y = 0, z = 0;
        FT_CHUNK_1D_3D(i, x, y, z);

        /* get 'position' */
        vec3 position = alg_vec3(x, y, z);

        /* blocks... */
        u32 id = 0;
        ft_chunk_get(chunk, x, y, z, &id);
        if (id == FT_BLOCK_AIR) { continue; }

        u32 nids[6] = { 0 };
        ft_chunk_get_near(chunk, x, y, z, nids);

        /* current 'block' */
        struct block_s block = BLOCKS[id];

        /* near 'blocks' */
        struct block_s blocks[6] = { BLOCKS[nids[0]],
                                     BLOCKS[nids[1]],
                                     BLOCKS[nids[2]],
                                     BLOCKS[nids[3]],
                                     BLOCKS[nids[4]],
                                     BLOCKS[nids[5]], };
            

        /* 'type' check */
        enum block_type_e type = block.type;
        switch (type) {

            case (FT_BLOCK_TYPE_TRANS): {

                for (enum side_e side = 0; side < 6; side++) {
                    /* skip cases */
                    if (blocks[side].id == block.id) { continue; }
                    if (blocks[side].type == FT_BLOCK_TYPE_SOLID) {
                        continue;
                    }
                    
                    /* get 'face' */
                    struct block_face_s face = { 0 };
                    __ft_cube_face(&block, chunk, position, &face, side, self->v[type].cnt);
                    
                    /* push 'face' */
                    __ft_pushv(&self->v[type].arr,
                               &self->v[type].cnt,
                               &self->v[type].cap,
                               face.v, countof(face.v));

                    __ft_pushi(&self->i[type].arr,
                               &self->i[type].cnt,
                               &self->i[type].cap,
                               face.i, countof(face.i));
                }

            } break;

            case (FT_BLOCK_TYPE_SOLID): {

                for (enum side_e side = 0; side < 6; side++) {
                    /* skip cases */
                    if (blocks[side].type == type) { continue; }
                    
                    /* get 'face' */
                    struct block_face_s face = { 0 };
                    __ft_cube_face(&block, chunk, position, &face, side, self->v[type].cnt);
                    
                    /* push 'face' */
                    __ft_pushv(&self->v[type].arr,
                               &self->v[type].cnt,
                               &self->v[type].cap,
                               face.v, countof(face.v));

                    __ft_pushi(&self->i[type].arr,
                               &self->i[type].cnt,
                               &self->i[type].cap,
                               face.i, countof(face.i));
                }

            } break;

            default: { } break;
        }
        
    }

    /* success */
    return (1);
}


static int __ft_chunk_mesh_upload(struct chunk_mesh_s *self, struct chunk_data_s *data, struct chunk_s *chunk) {
    /* null-check */
    if (!self)  { return (0); }
    if (!data)  { return (0); }
    if (!chunk) { return (0); }

    /* CPU-to-GPU */
    for (int i = 0; i < countof(data->v); i++) {
        if (data->v[i].cnt) {
            glNamedBufferData(self->vbo[i], data->v[i].cnt * sizeof(u64), data->v[i].arr, GL_DYNAMIC_DRAW);
            glNamedBufferData(self->ibo[i], data->i[i].cnt * sizeof(u16), data->i[i].arr, GL_DYNAMIC_DRAW);
        }

        /* unconditional 'count's */
        self->count[i] = data->i[i].cnt;
    }

    /* release 'data' */
    __ft_chunk_data_free(data);

    /* success */
    return (1);
}
