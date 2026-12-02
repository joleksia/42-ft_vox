#include "ft_vox.h"

/* static API */

static int __ft_vertex(u8, u8, u8, u8, u8, u8, u8, u64 *);

static int __ft_vertex_ao(u8, u8, u8, u8 *); 

static int __ft_cube_face(u8, u8, u8, u8, u8, u8, u8, u64 *, u16 *, u32);

static int __ft_pushv(u64 **, u32 *, u32 *, u64 *, u32);

static int __ft_pushi(u16 **, u32 *, u32 *, u16 *, u32);

/* memory func. */

static int __ft_chunk_blocks_alloc(u32 **);

static int __ft_chunk_blocks_free(u32 *);

static int __ft_chunk_volume_alloc(f32 **);

static int __ft_chunk_volume_free(f32 *);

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
    SDL_AtomicSet(&chunk->atoms.delete, 0);
    SDL_AtomicSet(&chunk->atoms.refer,  0);
    SDL_AtomicSet(&chunk->atoms.state,  FT_CHUNK_CREATE);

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

    /* release 'volume' */
    __ft_chunk_volume_free(self->volume);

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
    struct thpool_s *pool = self->parent->pool;
    if (!pool) { return (0); }

    /* 'delete' check */
    if (SDL_AtomicGet(&self->atoms.delete)) { return (1); }

    /* 'state' check */
    switch (SDL_AtomicGet(&self->atoms.state)) {

        case (FT_CHUNK_CREATE):
        case (FT_CHUNK_DATA_BAKE_SCHEDULE): {
            /* schedule 'data_bake' */
            if (SDL_AtomicCAS(&self->atoms.state,
                              FT_CHUNK_CREATE,
                              FT_CHUNK_DATA_BAKE_SCHEDULE)
            ) {
                SDL_AtomicIncRef(&self->atoms.refer);
                if (!ft_thpool_queue(pool, self, (thread_pool_func_t) ft_chunk_data_bake)) {
                    SDL_AtomicDecRef(&self->atoms.refer);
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
            for (enum face_e f = 0; f < FT_FACE_COUNT; f++) {
                /* check if 'near' is 'null' */
                if (!near[f]) { ready = 0; break; }

                /* check if 'near' hadn't bake 'data' */
                if (SDL_AtomicGet(&near[f]->atoms.state) < FT_CHUNK_DATA_BAKE_FINISHED) {
                    ready = 0; break;
                }
            }

            /* if 'ready'... */
            if (ready) {
                /* schedule 'mesh_bake' */
                if (SDL_AtomicCAS(&self->atoms.state,
                                  FT_CHUNK_DATA_BAKE_FINISHED,
                                  FT_CHUNK_MESH_BAKE_SCHEDULE)
                ) {
                    SDL_AtomicIncRef(&self->atoms.refer);
                    if (!ft_thpool_queue(pool, self, (thread_pool_func_t) ft_chunk_mesh_bake)) {
                        SDL_AtomicDecRef(&self->atoms.refer);
                    }
                }
            }
        } break;

        case (FT_CHUNK_MESH_BAKE_FINISHED):
        case (FT_CHUNK_MESH_UPLOAD_SCHEDULE): {
            /* schedule 'mesh_upload' */
            if (SDL_AtomicCAS(&self->atoms.state,
                              FT_CHUNK_MESH_BAKE_FINISHED,
                              FT_CHUNK_MESH_UPLOAD_SCHEDULE)
            ) {
                SDL_AtomicIncRef(&self->atoms.refer);
                if (!ft_chunk_mesh_upload(self)) {
                    SDL_AtomicDecRef(&self->atoms.refer);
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
    if (SDL_AtomicGet(&self->atoms.delete)) { return (1); }

    /* 'state' check */
    switch (SDL_AtomicGet(&self->atoms.state)) {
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

    /* create 'volume' */
    if (!__ft_chunk_volume_alloc(&self->volume)) {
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
    ft_chunk_get(self, x,     y,     z - 1, &blocks[FT_FACE_NORTH]);
    ft_chunk_get(self, x,     y,     z + 1, &blocks[FT_FACE_SOUTH]);
    ft_chunk_get(self, x - 1, y,     z,     &blocks[FT_FACE_WEST]);
    ft_chunk_get(self, x + 1, y,     z,     &blocks[FT_FACE_EAST]);
    ft_chunk_get(self, x,     y - 1, z,     &blocks[FT_FACE_DOWN]);
    ft_chunk_get(self, x,     y + 1, z,     &blocks[FT_FACE_TOP]);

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
    SDL_AtomicDecRef(&self->atoms.refer);
    SDL_AtomicSet(&self->atoms.state, status ? FT_CHUNK_DATA_BAKE_FINISHED :
                                               FT_CHUNK_DATA_BAKE_SCHEDULE);

    /* return 'status' */
    return (status);
}


extern int ft_chunk_mesh_bake(struct chunk_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* call func. */
    int status = __ft_chunk_mesh_bake(&self->data, self);
    SDL_AtomicDecRef(&self->atoms.refer);
    SDL_AtomicSet(&self->atoms.state, status ? FT_CHUNK_MESH_BAKE_FINISHED :
                                               FT_CHUNK_MESH_BAKE_SCHEDULE);

    /* return 'status' */
    return (status);
}


extern int ft_chunk_mesh_upload(struct chunk_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* call func. */
    int status = __ft_chunk_mesh_upload(&self->mesh, &self->data, self);
    SDL_AtomicDecRef(&self->atoms.refer);
    SDL_AtomicSet(&self->atoms.state, status ? FT_CHUNK_MESH_UPLOAD_FINISHED :
                                               FT_CHUNK_MESH_UPLOAD_SCHEDULE);

    /* return 'status' */
    return (status);
}

/* static API */

/* TODO:
 * pack ambient occulusion
 * */
static int __ft_vertex(u8 x, u8 y, u8 z, u8 f, u8 u, u8 v, u8 ao, u64 *vertex) {
    /* null-check */
    if (!vertex) { return (0); }

    /* return 64-bit vertex layout */
    u32 lo = (x & 0xffu) <<  0|
             (y & 0xffu) <<  8|
             (z & 0xffu) << 16|
             (f & 0xffu) << 24;
    u32 hi = (u  & 0xffu) <<  0|
             (v  & 0xffu) <<  8|
             (ao & 0xffu) << 16;
    if (vertex) { *vertex = ((u64) lo) | ((u64) hi << 32); }

    /* success */
    return (1);
}


static int __ft_vertex_ao(u8 side1, u8 side2, u8 corner, u8 *ao) {
    /* null-check */
    if (!ao) { return (0); }

    *ao = 0;
    if (side1 && side2) { return (1); }

    *ao = 3 - (side1 + side2 + corner);

    /* success */
    return (1);
}


static int __ft_cube_face(u8 x, u8 y, u8 z, u8 u, u8 v, u8 f, u8 ao, u64 *vrt, u16 *ind, u32 off) {
    /* vertices... */
    if (!vrt) { return (0); }
    switch (f) {
        case (FT_FACE_NORTH): {
            __ft_vertex(x + 1, y + 0, z + 0, f, u + 0, v + 1, ao, &vrt[0]);
            __ft_vertex(x + 0, y + 0, z + 0, f, u + 1, v + 1, ao, &vrt[1]);
            __ft_vertex(x + 1, y + 1, z + 0, f, u + 0, v + 0, ao, &vrt[2]);
            __ft_vertex(x + 0, y + 1, z + 0, f, u + 1, v + 0, ao, &vrt[3]);
        } break;
        case (FT_FACE_SOUTH): {
            __ft_vertex(x + 0, y + 0, z + 1, f, u + 0, v + 1, ao, &vrt[0]);
            __ft_vertex(x + 1, y + 0, z + 1, f, u + 1, v + 1, ao, &vrt[1]);
            __ft_vertex(x + 0, y + 1, z + 1, f, u + 0, v + 0, ao, &vrt[2]);
            __ft_vertex(x + 1, y + 1, z + 1, f, u + 1, v + 0, ao, &vrt[3]);
        } break;
        case (FT_FACE_WEST): {
            __ft_vertex(x + 0, y + 0, z + 0, f, u + 0, v + 1, ao, &vrt[0]);
            __ft_vertex(x + 0, y + 0, z + 1, f, u + 1, v + 1, ao, &vrt[1]);
            __ft_vertex(x + 0, y + 1, z + 0, f, u + 0, v + 0, ao, &vrt[2]);
            __ft_vertex(x + 0, y + 1, z + 1, f, u + 1, v + 0, ao, &vrt[3]);
        } break;                                            
        case (FT_FACE_EAST): {                              
            __ft_vertex(x + 1, y + 0, z + 1, f, u + 0, v + 1, ao, &vrt[0]);
            __ft_vertex(x + 1, y + 0, z + 0, f, u + 1, v + 1, ao, &vrt[1]);
            __ft_vertex(x + 1, y + 1, z + 1, f, u + 0, v + 0, ao, &vrt[2]);
            __ft_vertex(x + 1, y + 1, z + 0, f, u + 1, v + 0, ao, &vrt[3]);
        } break;
        case (FT_FACE_DOWN): {
            __ft_vertex(x + 0, y + 0, z + 0, f, u + 0, v + 1, ao, &vrt[0]);
            __ft_vertex(x + 1, y + 0, z + 0, f, u + 1, v + 1, ao, &vrt[1]);
            __ft_vertex(x + 0, y + 0, z + 1, f, u + 0, v + 0, ao, &vrt[2]);
            __ft_vertex(x + 1, y + 0, z + 1, f, u + 1, v + 0, ao, &vrt[3]);
        } break;                                            
        case (FT_FACE_TOP): {                               
            __ft_vertex(x + 0, y + 1, z + 1, f, u + 0, v + 1, ao, &vrt[0]);
            __ft_vertex(x + 1, y + 1, z + 1, f, u + 1, v + 1, ao, &vrt[1]);
            __ft_vertex(x + 0, y + 1, z + 0, f, u + 0, v + 0, ao, &vrt[2]);
            __ft_vertex(x + 1, y + 1, z + 0, f, u + 1, v + 0, ao, &vrt[3]);
        } break;
    }

    /* indices... */
    if (!ind) { return (0); }
    ind[0] = off + 0;
    ind[1] = off + 1;
    ind[2] = off + 2;
    ind[3] = off + 3;
    ind[4] = off + 2;
    ind[5] = off + 1;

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


static int __ft_chunk_volume_alloc(f32 **self) {
    if (!self) { return (0); }

    /* alloc. 'volume' */
    f32 *volume = (f32 *) calloc(FT_CHUNK_SIZE.x * FT_CHUNK_SIZE.z, sizeof(f32));
    if (!volume) { return (0); }

    /* return 'self' */
    *self = volume;

    /* success */
    return (1);
}


static int __ft_chunk_volume_free(f32 *self) {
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
    ft_shader_bind(STATE.gfx.trans);
    ft_shader_uniform(STATE.gfx.trans, "u_proj", FT_UNIFORM_MATRIX4, &STATE.gfx.proj);
    ft_shader_uniform(STATE.gfx.trans, "u_view", FT_UNIFORM_MATRIX4, &STATE.gfx.view);
    ft_shader_uniform(STATE.gfx.trans, "u_model", FT_UNIFORM_MATRIX4, &u_model);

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
    ft_shader_bind(STATE.gfx.solid);
    ft_shader_uniform(STATE.gfx.solid, "u_proj", FT_UNIFORM_MATRIX4, &STATE.gfx.proj);
    ft_shader_uniform(STATE.gfx.solid, "u_view", FT_UNIFORM_MATRIX4, &STATE.gfx.view);
    ft_shader_uniform(STATE.gfx.solid, "u_model", FT_UNIFORM_MATRIX4, &u_model);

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

        /* blocks... */
        u32 id = 0;
        u32 nids[6] = { 0 };
        ft_chunk_get(chunk, x, y, z, &id);
        ft_chunk_get_near(chunk, x, y, z, nids);
        if (!id) { continue; }

        /* current 'block' */
        struct block_s block = BLOCKS[id];

        /* current 'block's 'type' */
        enum block_type_e type = block.type;
        for (enum face_e f = 0; f < FT_FACE_COUNT; f++) {
            /* current 'block's 'near' block */
            struct block_s near = BLOCKS[nids[f]];

            switch (type) {
                case (FT_BLOCK_TYPE_TRANS):
                case (FT_BLOCK_TYPE_LIQUID): {
                    /* skip case */
                    if (near.id   == block.id) { continue; }
                    if (near.type == FT_BLOCK_TYPE_SOLID) {
                        continue;
                    }
                } break;
                
                case (FT_BLOCK_TYPE_SOLID): {
                    /* skip case */
                    if (near.type == FT_BLOCK_TYPE_SOLID) { continue; }
                } break;

                default: { continue; }
            }

            /* get 'uv' from 'id' */
            ivec2 texcoord = { 0 };
            u8 u = 0,
               v = 0;
            block.texcoord(&block, &texcoord, f);
            u = texcoord.x;
            v = texcoord.y;

            /* get 'ao' */
            u8 ao = 0;
            __ft_vertex_ao(0, 0, 0, &ao);
            
            /* get 'vertices' and 'indices' */
            u64 vertices[4] = { 0 };
            u16  indices[6] = { 0 };
            __ft_cube_face(x, y, z, u, v, f, ao, vertices, indices, self->v[type].cnt);
            
            /* push 'vertices' */
            __ft_pushv(&self->v[type].arr,
                       &self->v[type].cnt,
                       &self->v[type].cap,
                       vertices, countof(vertices));

            /* push 'indices' */
            __ft_pushi(&self->i[type].arr,
                       &self->i[type].cnt,
                       &self->i[type].cap,
                       indices, countof(indices));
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
