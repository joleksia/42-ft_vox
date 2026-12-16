#include "ft_vox.h"

/* static API */

/* 'overworld' API */

static int __ft_overworld_generate(struct chunk_s *, struct worldgen_s *);

static f32 *__ft_overworld_volume(struct chunk_s *, struct worldgen_s *);

static int __ft_overworld_gen_solid(struct chunk_s *, struct worldgen_s *, f32 *);

static int __ft_overworld_gen_fluid(struct chunk_s *, struct worldgen_s *, f32 *);

struct worldgen_s FT_PRESET_OVERWORLD = {
    .solid = {
        .infill = FT_BLOCK_STONE,
        .min_y = -128,
        .max_y =  128,
    },

    .fluid = {
        .infill = FT_BLOCK_WATER,
    },

    .generate = __ft_overworld_generate,
};


/* static API */

/* 'overworld' API */

static int __ft_overworld_generate(struct chunk_s *chunk, struct worldgen_s *preset) {
    /* null-check */
    if (!chunk)  { return (0); }
    if (!preset) { return (0); }

    /* generate 'volume' */
    f32 *volume = __ft_overworld_volume(chunk, preset);
    if (volume) {
        __ft_overworld_gen_solid(chunk, preset, volume);
        __ft_overworld_gen_fluid(chunk, preset, volume);
        free(volume);
    }


    /* success */
    return (1);
}


static f32 *__ft_overworld_volume(struct chunk_s *chunk, struct worldgen_s *preset) {
    /* null-check */
    if (!chunk)  { return (0); }
    if (!preset) { return (0); }
    
    /* 'offset' : 'chunk's origin in world-position */
    vec3 offset = alg_vec3(chunk->origin.x * FT_CHUNK_SIZE.x,
                           chunk->origin.y * FT_CHUNK_SIZE.y,
                           chunk->origin.z * FT_CHUNK_SIZE.z);

    /* generate 'noise' */
    f32 *noise = (f32 *) calloc(FT_UPSAMPLE_SIZE.x *
                                FT_UPSAMPLE_SIZE.y, sizeof(f32));
    for (int x = 0; x < FT_UPSAMPLE_SIZE.x; x++) {
    for (int y = 0; y < FT_UPSAMPLE_SIZE.y; y++) {
        /* get 'volume' */
        f32 volume = fbm2d((offset.x + x * FT_UPSAMPLE_STEP) * 0.005,
                           (offset.z + y * FT_UPSAMPLE_STEP) * 0.005,
                           2.0, 0.5, 8, chunk->seed);

        /* return 'volume' */
        noise[y * FT_UPSAMPLE_SIZE.x + x] = volume;
    }}
    
    /* generate interpolated 'volume' */
    f32 *volume = (f32 *) calloc(FT_CHUNK_SIZE.x *
                                 FT_CHUNK_SIZE.z, sizeof(f32));
    for (int x = 0; x < FT_CHUNK_SIZE.x; x++) {
    for (int z = 0; z < FT_CHUNK_SIZE.z; z++) {
        /* get 'noise's 'x' and 'z' */
        int nx = x / FT_UPSAMPLE_STEP,
            nz = z / FT_UPSAMPLE_STEP;

        /* get in-between 'x' and 'y' */
        f32 t1 = (x % FT_UPSAMPLE_STEP) / (f32) FT_UPSAMPLE_STEP,
            t2 = (z % FT_UPSAMPLE_STEP) / (f32) FT_UPSAMPLE_STEP;

        /* get values for lerp */
        f32 a = noise[(nz)     * FT_UPSAMPLE_SIZE.x + (nx)],
            b = noise[(nz)     * FT_UPSAMPLE_SIZE.x + (nx + 1)],
            c = noise[(nz + 1) * FT_UPSAMPLE_SIZE.x + (nx)],
            d = noise[(nz + 1) * FT_UPSAMPLE_SIZE.x + (nx + 1)];

        /* return 'volume' */
        volume[z * FT_CHUNK_SIZE.x + x] = alg_lerp(alg_lerp(a, b, t1),
                                                   alg_lerp(c, d, t1), t2);
    }}
    free(noise);

    /* return 'volume' */
    return (volume);
}


static int __ft_overworld_gen_solid(struct chunk_s *chunk, struct worldgen_s *preset, f32 *volume) {
    /* null-check */
    if (!chunk)  { return (0); }
    if (!preset) { return (0); }
    if (!volume) { return (0); }
    
    /* 'offset' : 'chunk's origin in world-position */
    vec3 offset = alg_vec3(chunk->origin.x * FT_CHUNK_SIZE.x,
                           chunk->origin.y * FT_CHUNK_SIZE.y,
                           chunk->origin.z * FT_CHUNK_SIZE.z);

    /* iterate on 'x/z' plane */
    for (int x = 0; x < FT_CHUNK_SIZE.x; x++) {
    for (int z = 0; z < FT_CHUNK_SIZE.z; z++) {
        /* world-space position */
        int xoff = x + offset.x; (void) xoff;
        int zoff = z + offset.z; (void) zoff;

        /* get 'v' */
        f32 v = volume[z * FT_CHUNK_SIZE.x + x];
            v = alg_map(v, -1.0, 1.0, preset->solid.min_y, preset->solid.max_y);

        /* iterate on 'y' axis */
        for (int y = 0; y < FT_CHUNK_SIZE.y; y++) {
            /* world-space position */
            int yoff = y + offset.y;

            /* get block's position */
            ivec3 b_pos = alg_ivec3(x, y, z);
            
            /* case : 'yoff' below 'volume' */
            if (yoff <= v) {
                ft_chunk_set_block(chunk, b_pos, preset->solid.infill);
            }
            
            /* case : 'yoff' above 'volume' */
            else {
                ft_chunk_set_block(chunk, b_pos, FT_BLOCK_AIR);
            }
        }
    }}

    /* success */
    return (1);
}


static int __ft_overworld_gen_fluid(struct chunk_s *chunk, struct worldgen_s *preset, f32 *volume) {
    /* null-check */
    if (!chunk)  { return (0); }
    if (!preset) { return (0); }
    if (!volume) { return (0); }
    
    /* 'offset' : 'chunk's origin in world-position */
    vec3 offset = alg_vec3(chunk->origin.x * FT_CHUNK_SIZE.x,
                           chunk->origin.y * FT_CHUNK_SIZE.y,
                           chunk->origin.z * FT_CHUNK_SIZE.z);

    /* iterate on 'x/z' plane */
    for (int x = 0; x < FT_CHUNK_SIZE.x; x++) {
    for (int z = 0; z < FT_CHUNK_SIZE.z; z++) {
        /* world-space position */
        int xoff = x + offset.x; (void) xoff;
        int zoff = z + offset.z; (void) zoff;

        /* get 'v' */
        f32 v = volume[z * FT_CHUNK_SIZE.x + x];
            v = alg_map(v, -1.0, 1.0, preset->solid.min_y, preset->solid.max_y);

        /* iterate on 'y' axis */
        for (int y = 0; y < FT_CHUNK_SIZE.y; y++) {
            /* world-space position */
            int yoff = y + offset.y;

            /* get block's position */
            ivec3 b_pos = alg_ivec3(x, y, z);
            
            /* case : 'yoff' above 'volume' */
            if (yoff > v) {
                /* case : 'yoff' below "sea level" */
                if (yoff < 0) {
                    ft_chunk_set_block(chunk, b_pos, preset->fluid.infill);
                }
            }
        }
    }}

    /* success */
    return (1);
}
