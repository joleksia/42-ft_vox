#include "ft_vox.h"

/* static API */

static const ivec3 FT_VOXEL_POSITIONS[8] = { [0] = { .x = 0, .y = 0, .z = 0 },
                                             [1] = { .x = 1, .y = 0, .z = 0 },
                                             [2] = { .x = 1, .y = 1, .z = 0 },
                                             [3] = { .x = 0, .y = 1, .z = 0 },
                                             [4] = { .x = 0, .y = 0, .z = 1 },
                                             [5] = { .x = 1, .y = 0, .z = 1 },
                                             [6] = { .x = 1, .y = 1, .z = 1 },
                                             [7] = { .x = 0, .y = 1, .z = 1 }, };


static const ivec2 FT_VOXEL_TEXCOORDS[4] = { [0] = { .x = 1, .y = 1 },
                                             [1] = { .x = 0, .y = 1 },
                                             [2] = { .x = 0, .y = 0 },
                                             [3] = { .x = 1, .y = 0 }, };


static const ivec3 FT_VOXEL_NORMALS[6] = { [0] = {  0,  0, -1 },
                                           [1] = {  0,  0,  1 },
                                           [2] = { -1,  0,  0 },
                                           [3] = {  1,  0,  0 },
                                           [4] = {  0, -1,  0 },
                                           [5] = {  0,  1,  0 }, };


static const u8 FT_VOXEL_ORDERS[6][4] = { [0] = { 1, 0, 3, 2 },
                                          [1] = { 4, 5, 6, 7 },
                                          [2] = { 0, 4, 7, 3 },
                                          [3] = { 5, 1, 2, 6 },
                                          [4] = { 0, 1, 5, 4 },
                                          [5] = { 2, 3, 7, 6 }, };


static int __ft_cube_face(enum block_e, struct chunk_s *, enum face_e, ivec3, u64 *, u16 *, u32);

static int __ft_vertex(ivec3, ivec2, ivec3, u8, u64 *);

static int __ft_vertex_ambient(u8, u8, u8, u8 *); 

static int __ft_pushv(u64 **, u32 *, u32 *, u64 *, u32);

static int __ft_pushi(u16 **, u32 *, u32 *, u16 *, u32);

/* 'blocks' func. */

static int __ft_chunk_blocks_alloc(enum block_e **);

static int __ft_chunk_blocks_free(enum block_e  *);

/* 'data' func. */

static int __ft_chunk_data_alloc(struct chunk_data_s *);

static int __ft_chunk_data_free(struct chunk_data_s *);

/* 'mesh' func. */

static int __ft_chunk_mesh_alloc(struct chunk_mesh_s *);

static int __ft_chunk_mesh_free(struct chunk_mesh_s *);

static int __ft_chunk_mesh_render_t(struct chunk_mesh_s *, struct chunk_s *);

static int __ft_chunk_mesh_render_s(struct chunk_mesh_s *, struct chunk_s *);

static int __ft_chunk_mesh_render_f(struct chunk_mesh_s *, struct chunk_s *);

/* pipeline func. */

static int __ft_chunk_data_bake(struct chunk_s *);

static int __ft_chunk_mesh_bake(struct chunk_data_s *, struct chunk_s *);

static int __ft_chunk_mesh_upload(struct chunk_mesh_s *, struct chunk_data_s *, struct chunk_s *);

/* public API */


extern struct chunk_s *ft_chunk_create(struct world_s *parent, ivec3 origin, int seed) {
    /* alloc. 'chunk' */
    struct chunk_s *chunk = (struct chunk_s *) calloc(1, sizeof(struct chunk_s));
    if (!chunk) { return (0); }

    /* set 'chunk's 'parent' */
    chunk->parent = parent;

    /* set 'origin' */
    chunk->origin = origin;

    /* set 'seed' */
    chunk->seed = seed;

    /* set 'atoms' */
    chunk->atoms.delete = 0;
    chunk->atoms.refer = 0;
    chunk->atoms.state = FT_CHUNK_CREATED;

    /* alloc. 'blocks', 'data', 'mesh' */
    if (!__ft_chunk_blocks_alloc(&chunk->blocks) ||
        !__ft_chunk_data_alloc(&chunk->data) ||
        !__ft_chunk_mesh_alloc(&chunk->mesh)
    ) {
        ft_chunk_delete(chunk);
        return (0);
    }

    /* success */
    return (chunk);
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
    if (self->atoms.delete) {
        self->atoms.state = FT_CHUNK_DELETED;
        return (1);
    }

    /* 'state' check */
    switch (self->atoms.state) {

        /* STEP: no.1.: "Data baking"
         *
         * This steps generate the array of 'blocks' on the RAM.
         *
         * This array is an actual representation of the chunk used
         * to interact with the player, i.e. collision checks, placing,
         * breaking, etc.
         *
         * Event is invoked by:
         * - 'FT_CHUNK_CREATED'.
         * */
        case (FT_CHUNK_CREATED):
        case (FT_CHUNK_DATA_BAKE_SCHEDULE): {
            
            /* schedule 'data_bake' */
            if (self->atoms.state != FT_CHUNK_DATA_BAKE_SCHEDULE) {
                self->atoms.state = FT_CHUNK_DATA_BAKE_SCHEDULE;
                
                self->atoms.refer++;
                if (!thp_queue(pool, self, (thfunc_t) ft_chunk_data_bake)) {
                    self->atoms.refer--;
                }
            }

        } break;

        /* STEP: no.2.: "Mesh baking"
         *
         * This steps generates two vectors:
         * - vector of 'vertices',
         * - vector of 'indices'.
         *
         * Those vectors are then sent to the GPU to render an actual mesh.
         * Which means, 'vertices' and 'indices' baked by this step
         * represent 'blocks' desired shape.
         *
         * Event is invoked by:
         * - 'FT_CHUNK_DATA_BAKE_FINISHED',
         * - 'FT_CHUNK_MESH_BAKE_SCHEDULE'.
         * */
        case (FT_CHUNK_DATA_BAKE_FINISHED):
        case (FT_CHUNK_MESH_BAKE_SCHEDULE): {
        
            /* schedule 'mesh_bake' */
            if (self->atoms.state != FT_CHUNK_MESH_BAKE_SCHEDULE) {
                self->atoms.state = FT_CHUNK_MESH_BAKE_SCHEDULE;
                
                self->atoms.refer++;
                if (!thp_queue(pool, self, (thfunc_t) ft_chunk_mesh_bake)) {
                    self->atoms.refer--;
                }
            }

        } break;

        /* STEP: no.3.: "Mesh upload"
         *
         * Main-thread CPU-to-GPU upload of the 'mesh'.
         * 'mesh' is sent to vRAM and then displayed on the screen.
         *
         * Event is invoked by:
         * - 'FT_CHUNK_MESH_BAKE_FINISHED'.
         * */
        case (FT_CHUNK_MESH_BAKE_FINISHED):
        case (FT_CHUNK_MESH_UPLOAD_SCHEDULE): {
            
            /* schedule 'mesh_upload' */
            if (self->atoms.state != FT_CHUNK_MESH_UPLOAD_SCHEDULE) {
                self->atoms.state = FT_CHUNK_MESH_UPLOAD_SCHEDULE;

                self->atoms.refer++;
                if (!ft_chunk_mesh_upload(self)) {
                    self->atoms.refer--;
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
    if (self->atoms.delete) { return (1); }

    /* 'state' check */
    if (self->atoms.state != FT_CHUNK_MESH_UPLOAD_FINISHED) { return (1); }
    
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

        case (FT_BLOCK_TYPE_FLUID) : {
            if (mesh->count[type] > 0) {
                __ft_chunk_mesh_render_f(mesh, self);
            }
        } break;

        default: { return (0); }
    }

    /* success */
    return (1);
}


extern int ft_chunk_data_bake(struct chunk_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* call func. */
    int status = __ft_chunk_data_bake(self);
    self->atoms.state = status ? FT_CHUNK_DATA_BAKE_FINISHED:
                                 FT_CHUNK_DATA_BAKE_SCHEDULE;
    self->atoms.refer--;

    /* return 'status' */
    return (status);
}


extern int ft_chunk_mesh_bake(struct chunk_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* call func. */
    int status = __ft_chunk_mesh_bake(&self->data, self);
    self->atoms.state = status ? FT_CHUNK_MESH_BAKE_FINISHED:
                                 FT_CHUNK_MESH_BAKE_SCHEDULE;
    self->atoms.refer--;

    /* return 'status' */
    return (status);
}


extern int ft_chunk_mesh_upload(struct chunk_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* call func. */
    int status = __ft_chunk_mesh_upload(&self->mesh, &self->data, self);
    self->atoms.state = status ? FT_CHUNK_MESH_UPLOAD_FINISHED:
                                 FT_CHUNK_MESH_UPLOAD_SCHEDULE;
    self->atoms.refer--;

    /* return 'status' */
    return (status);
}


extern enum block_e ft_chunk_get_block(struct chunk_s *self, ivec3 b_pos) {
    /* null-check */
    if (!self) { return (FT_BLOCK_AIR); }

    /* get 'world' */
    struct
    world_s *world = self->parent;
    if (!world) { return (0); }

    /* get 'c_origin' */
    ivec3 c_origin = ft_chunk_origin(self);

    /* lower bound-check ('b_pos' to chunk's range, decrement 'c_origin') */
    if (b_pos.x < 0) { b_pos.x += FT_CHUNK_SIZE.x; c_origin.x--; }
    if (b_pos.y < 0) { b_pos.y += FT_CHUNK_SIZE.y; c_origin.y--; }
    if (b_pos.z < 0) { b_pos.z += FT_CHUNK_SIZE.z; c_origin.z--; }

    /* upper bound-check ('b_pos' to chunk's range, increment 'c_origin') */
    if (b_pos.x >= FT_CHUNK_SIZE.x) { b_pos.x -= FT_CHUNK_SIZE.x; c_origin.x++; }
    if (b_pos.y >= FT_CHUNK_SIZE.y) { b_pos.y -= FT_CHUNK_SIZE.y; c_origin.y++; }
    if (b_pos.z >= FT_CHUNK_SIZE.z) { b_pos.z -= FT_CHUNK_SIZE.z; c_origin.z++; }

    /* bound-check */
    if (alg_ivec3ne(c_origin, ft_chunk_origin(self))) {
        /* get new chunk */
        self = ft_world_get_chunk_by_origin(world, c_origin);
        if (!self) {
            return (FT_BLOCK_AIR);
        }
    }

    /* get 'block' */
    enum
    block_e block = self->blocks[ft_block_index(b_pos)];
    if (block <  FT_BLOCK_AIR ||
        block >= FT_BLOCK_COUNT
    ) {
        return (FT_BLOCK_AIR);
    }

    /* return block */
    return (block);
}


extern enum chunk_state_e ft_chunk_get_state(struct chunk_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* return 'state' */
    return (self->atoms.state);
}


extern int ft_chunk_set_block(struct chunk_s *self, ivec3 b_pos, enum block_e block) {
    /* null-check */
    if (!self) { return (0); }

    /* bound-check */
    if ((u32) b_pos.x >= (u32) FT_CHUNK_SIZE.x ||
        (u32) b_pos.y >= (u32) FT_CHUNK_SIZE.y ||
        (u32) b_pos.z >= (u32) FT_CHUNK_SIZE.z
    ) {
        return (0);
    }

    /* 'block' check */
    if (block <  FT_BLOCK_AIR ||
        block >= FT_BLOCK_COUNT
    ) {
        return (0);
    }

    /* set 'block' */ 
    self->blocks[ft_block_index(b_pos)] = block;

    /* success */
    return (1);
}


extern int ft_chunk_set_state(struct chunk_s *self, enum chunk_state_e state) {
    /* null-check */
    if (!self) { return (0); }

    /* state-check */
    switch (state) {
        /* read-write 'state's */
        case (FT_CHUNK_DATA_BAKE_SCHEDULE):
        case (FT_CHUNK_DATA_BAKE_FINISHED):
        case (FT_CHUNK_MESH_BAKE_SCHEDULE):
        case (FT_CHUNK_MESH_BAKE_FINISHED):
        case (FT_CHUNK_MESH_UPLOAD_SCHEDULE):
        case (FT_CHUNK_MESH_UPLOAD_FINISHED): {
            /* wait for 'self' to release */
            while (self->atoms.refer > 0);

            /* set 'state' */
            self->atoms.state = state;
        } break;

        /* read-only and/or invalid */
        default: { return (0); } break;
    }

    /* success */
    return (1);
}

/* static API */

static int __ft_vertex(ivec3 position, ivec2 texcoord, ivec3 normals, u8 ambient, u64 *vertex) {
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
static int __ft_cube_face(enum block_e block, struct chunk_s *chunk, enum face_e face, ivec3 position, u64 *vertices, u16 *indices, u32 offset) {
    /* null-check */
    if (!chunk) { return (0); }
    if (!vertices) { return (0); }
    if (!indices)  { return (0); }

    /* get 'face'-based 'texcoord' */
    ivec2 texcoord = ft_block_texcoord(block, face);

    /* pre-define 'tangent' 2D-array of integers */
    const u8 tangent[6][2] = {
        [FT_NORTH] = { 0, 1 },
        [FT_SOUTH] = { 0, 1 },
        [FT_WEST]  = { 1, 2 },
        [FT_EAST]  = { 1, 2 },
        [FT_DOWN]  = { 0, 2 },
        [FT_TOP]   = { 0, 2 }, };

    /* set 'vertices' */
    u8 ambients[4] = { 0 };
    for (size_t i = 0; i < 4; i++) {
        ivec3 p = FT_VOXEL_POSITIONS[FT_VOXEL_ORDERS[face][i]];
        ivec2 t = FT_VOXEL_TEXCOORDS[i];
        ivec3 n = FT_VOXEL_NORMALS[face];

        int p2[3] = { p.x > 0.5,
                      p.y > 0.5,
                      p.z > 0.5 };

        int a1 = tangent[face][0],
            a2 = tangent[face][1];
        int d1 = p2[a1] ? 1 : -1,
            d2 = p2[a2] ? 1 : -1;

        int s1o[3] = { n.x, n.y, n.z };
        int s2o[3] = { n.x, n.y, n.z };
        int c1o[3] = { n.x, n.y, n.z };
        s1o[a1] += d1; s2o[a2] += d2;
        c1o[a1] += d1; c1o[a2] += d2;

        /* get blocks around */
        enum
        block_e s1i = ft_chunk_get_block(chunk, alg_ivec3(position.x + s1o[0], position.y + s1o[1], position.z + s1o[2])),
                s2i = ft_chunk_get_block(chunk, alg_ivec3(position.x + s2o[0], position.y + s2o[1], position.z + s2o[2])),
                c1i = ft_chunk_get_block(chunk, alg_ivec3(position.x + c1o[0], position.y + c1o[1], position.z + c1o[2]));

        struct
        block_s s1 = BLOCKS[s1i],
                s2 = BLOCKS[s2i],
                c1 = BLOCKS[c1i];

        /* get 'ambient'... */
        u8 a = 0;
        __ft_vertex_ambient(s1.type == FT_BLOCK_TYPE_SOLID,
                            s2.type == FT_BLOCK_TYPE_SOLID,
                            c1.type == FT_BLOCK_TYPE_SOLID, &a);
        
        /* get 'vertex'... */
        p = alg_ivec3add(p, position);
        t = alg_ivec2add(t, texcoord);
        u64 v= 0; __ft_vertex(p, t, n, a, &v);

        ambients[i] = a;
        vertices[i] = v;
    }
    
    /* set 'indices' */
    if (ambients[0] + ambients[2] >= ambients[1] + ambients[3]) {
        indices[0] = offset + 0; indices[1] = offset + 1; indices[2] = offset + 2;
        indices[3] = offset + 0; indices[4] = offset + 2; indices[5] = offset + 3;
    } else {
        indices[0] = offset + 0; indices[1] = offset + 1; indices[2] = offset + 3;
        indices[3] = offset + 1; indices[4] = offset + 2; indices[5] = offset + 3;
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


static int __ft_chunk_blocks_alloc(enum block_e **self) {
    if (!self) { return (0); }

    /* alloc. 'blocks' */
    enum
    block_e *blocks = (enum block_e *) calloc(FT_CHUNK_SIZE.x *
                                              FT_CHUNK_SIZE.y *
                                              FT_CHUNK_SIZE.z, sizeof(enum block_e));
    if (!blocks) { return (0); }

    /* return 'self' */
    *self = blocks;

    /* success */
    return (1);
}


static int __ft_chunk_blocks_free(enum block_e *self) {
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
    
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    /* 'offset' : 'chunk's origin in world-position */
    vec3 offset = alg_vec3(chunk->origin.x * FT_CHUNK_SIZE.x,
                           chunk->origin.y * FT_CHUNK_SIZE.y,
                           chunk->origin.z * FT_CHUNK_SIZE.z);

    /* get 'matrix' */
    mat4 matrix = alg_mat4trans(offset);

    /* set 'matrix' */
    STATE.gfx.matrix_m = matrix;

    /* configure shader */
    ft_shader_bind(STATE.gfx.shader1);
    ft_shader_uniform(STATE.gfx.shader1, "u_matrix_p", FT_UNIFORM_MATRIX4, &STATE.gfx.matrix_p);
    ft_shader_uniform(STATE.gfx.shader1, "u_matrix_v", FT_UNIFORM_MATRIX4, &STATE.gfx.matrix_v);
    ft_shader_uniform(STATE.gfx.shader1, "u_matrix_m", FT_UNIFORM_MATRIX4, &STATE.gfx.matrix_m);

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
    
    /* 'offset' : 'chunk's origin in world-position */
    vec3 offset = alg_vec3(chunk->origin.x * FT_CHUNK_SIZE.x,
                           chunk->origin.y * FT_CHUNK_SIZE.y,
                           chunk->origin.z * FT_CHUNK_SIZE.z);

    /* get 'matrix' */
    mat4 matrix = alg_mat4trans(offset);

    /* set 'matrix' */
    STATE.gfx.matrix_m = matrix;

    /* configure shader */
    ft_shader_bind(STATE.gfx.shader1);
    ft_shader_uniform(STATE.gfx.shader1, "u_matrix_p", FT_UNIFORM_MATRIX4, &STATE.gfx.matrix_p);
    ft_shader_uniform(STATE.gfx.shader1, "u_matrix_v", FT_UNIFORM_MATRIX4, &STATE.gfx.matrix_v);
    ft_shader_uniform(STATE.gfx.shader1, "u_matrix_m", FT_UNIFORM_MATRIX4, &STATE.gfx.matrix_m);

    /* draw-call */
    glBindVertexArray(self->vao[FT_BLOCK_TYPE_SOLID]);
    glDrawElements(GL_TRIANGLES, self->count[FT_BLOCK_TYPE_SOLID], GL_UNSIGNED_SHORT, (GLvoid *) (0));

    /* success */
    return (1);
}


static int __ft_chunk_mesh_render_f(struct chunk_mesh_s *self, struct chunk_s *chunk) {
    /* null-check */
    if (!self)  { return (0); }
    if (!chunk) { return (0); }

    /* configure OpenGL */
    glEnable(GL_DEPTH_TEST);
    
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    /* 'offset' : 'chunk's origin in world-position */
    vec3 offset = alg_vec3(chunk->origin.x * FT_CHUNK_SIZE.x,
                           chunk->origin.y * FT_CHUNK_SIZE.y,
                           chunk->origin.z * FT_CHUNK_SIZE.z);

    /* get 'matrix' */
    mat4 matrix = alg_mat4trans(offset);

    /* set 'matrix' */
    STATE.gfx.matrix_m = matrix;

    /* 'u_tint' color */
    vec4 u_tint = alg_vec4(0.247,
                           0.463,
                           0.894,
                           1.000);

    /* configure shader */
    ft_shader_bind(STATE.gfx.shader2);
    ft_shader_uniform(STATE.gfx.shader2, "u_matrix_p", FT_UNIFORM_MATRIX4, &STATE.gfx.matrix_p);
    ft_shader_uniform(STATE.gfx.shader2, "u_matrix_v", FT_UNIFORM_MATRIX4, &STATE.gfx.matrix_v);
    ft_shader_uniform(STATE.gfx.shader2, "u_matrix_m", FT_UNIFORM_MATRIX4, &STATE.gfx.matrix_m);
    ft_shader_uniform(STATE.gfx.shader2, "u_tint", FT_UNIFORM_FLOAT4D, &u_tint);

    /* draw-call */
    glBindVertexArray(self->vao[FT_BLOCK_TYPE_FLUID]);
    glDrawElements(GL_TRIANGLES, self->count[FT_BLOCK_TYPE_FLUID], GL_UNSIGNED_SHORT, (GLvoid *) (0));

    /* success */
    return (1);
}


static int __ft_chunk_data_bake(struct chunk_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* run 'worldgen.' algorithm */
    int status = FT_PRESET_OVERWORLD.generate(self, &FT_PRESET_OVERWORLD);

    /* return 'status' */
    return (status);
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
    u32 off[FT_BLOCK_TYPE_COUNT] = { 0 };
    for (int x = 0; x < FT_CHUNK_SIZE.x; x++) {
    for (int y = 0; y < FT_CHUNK_SIZE.y; y++) {
    for (int z = 0; z < FT_CHUNK_SIZE.z; z++) {
        /* get 'position' */
        ivec3 position = alg_ivec3(x, y, z);

        /* current block 'id' */
        enum
        block_e id = ft_chunk_get_block(chunk, position);
        if (!id) { continue; }

        /* current 'block' */
        struct
        block_s block = BLOCKS[id];

        /* near 'blocks' */
        for (enum face_e face = 0; face < 6; face++) {
            /* get 'normals' */
            ivec3 normals = FT_VOXEL_NORMALS[face];

            /* block 'nid' */
            enum
            block_e nid = ft_chunk_get_block(chunk, alg_ivec3add(position, normals));
            
            /* 'near' blocks */
            struct
            block_s near = BLOCKS[nid];

            /* 'type' check */
            enum
            block_type_e type = block.type;
            switch (type) {

                case (FT_BLOCK_TYPE_TRANS): {
                    
                    /* skip cases */
                    if (nid == id) { break; }
                    if (near.type == FT_BLOCK_TYPE_SOLID) {
                        break;
                    }
                    
                    /* get 'face' */
                    u64 vertices[4]; u16 indices[6];
                    if (__ft_cube_face(id, chunk, face, position, vertices, indices, off[type])) {
                        /* push 'face' */
                        __ft_pushv(&self->v[type].arr,
                                   &self->v[type].cnt,
                                   &self->v[type].cap,
                                   vertices, countof(vertices));

                        __ft_pushi(&self->i[type].arr,
                                   &self->i[type].cnt,
                                   &self->i[type].cap,
                                   indices, countof(indices));

                        /* move 'off' */
                        off[type] += 4;
                    }

                } break;

                case (FT_BLOCK_TYPE_SOLID): {

                    /* skip cases */
                    if (near.type == block.type) { break; }
                    
                    /* get 'face' */
                    u64 vertices[4]; u16 indices[6];
                    if (__ft_cube_face(id, chunk, face, position, vertices, indices, off[type])) {
                        /* push 'face' */
                        __ft_pushv(&self->v[type].arr,
                                   &self->v[type].cnt,
                                   &self->v[type].cap,
                                   vertices, countof(vertices));

                        __ft_pushi(&self->i[type].arr,
                                   &self->i[type].cnt,
                                   &self->i[type].cap,
                                   indices, countof(indices));

                        /* move 'off' */
                        off[type] += 4;
                    }

                } break;
                
                case (FT_BLOCK_TYPE_FLUID): {

                    /* skip cases */
                    if (nid == id) { break; }
                    if (near.type == FT_BLOCK_TYPE_SOLID) {
                        break;
                    }
                    
                    /* get 'face' */
                    u64 vertices[4]; u16 indices[6];
                    if (__ft_cube_face(id, chunk, face, position, vertices, indices, off[type])) {
                        /* push 'face' */
                        __ft_pushv(&self->v[type].arr,
                                   &self->v[type].cnt,
                                   &self->v[type].cap,
                                   vertices, countof(vertices));

                        __ft_pushi(&self->i[type].arr,
                                   &self->i[type].cnt,
                                   &self->i[type].cap,
                                   indices, countof(indices));

                        /* move 'off' */
                        off[type] += 4;
                    }

                } break;

                default: { } break;
            }
        }
    }}}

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
