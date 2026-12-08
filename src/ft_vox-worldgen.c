#include "ft_vox.h"

/* static API */

static int __ft_worldgen_gen_volume(struct world_s *, struct chunk_s *, i32 **);

static int __ft_worldgen_gen_stone(struct world_s *, struct chunk_s *, i32 *);

static int __ft_worldgen_gen_ocean(struct world_s *, struct chunk_s *, i32 *);

static int __ft_worldgen_gen_grass(struct world_s *, struct chunk_s *, i32 *);

/* public API */

extern int ft_worldgen_generate(struct world_s *world, struct chunk_s *chunk) {
    /* null-check */
    if (!world) { return (0); }
    if (!chunk) { return (0); }

    /* step 0.: generate volumes */
    i32 *volume = 0;
    if (__ft_worldgen_gen_volume(world, chunk, &volume)) {

        /* step 1.: generate 'world's stone layer */
        __ft_worldgen_gen_stone(world, chunk, volume);

        /* step 2.: generate 'world's ocean layer */
        __ft_worldgen_gen_ocean(world, chunk, volume);

        /* step 3.: generate 'world's grass layer */
        __ft_worldgen_gen_grass(world, chunk, volume);

        /* release 'volume' */
        free(volume);

    }

    /* success */
    return (1);
}

/* static API */

static int __ft_worldgen_gen_volume(struct world_s *world, struct chunk_s *chunk, i32 **volume) {
    /* null-check */
    if (!world)  { return (0); }
    if (!chunk)  { return (0); }
    if (!volume) { return (0); }

    /* generate 'noise' */
    f32 *noise = (f32 *) calloc(FT_UPSAMPLE.x * FT_UPSAMPLE.y, sizeof(f32));
    for (int i = 0; i < FT_UPSAMPLE.x * FT_UPSAMPLE.y; i++) {
        /* get 'x' and 'z' indices */
        int nx = i % FT_UPSAMPLE.x,
            nz = i / FT_UPSAMPLE.x;
        
        /* get 'volume' */
        f32 volume = fbm2d((chunk->offset.x + nx * FT_UPSAMPLE_STEP) * 0.005,
                           (chunk->offset.z + nz * FT_UPSAMPLE_STEP) * 0.005,
                           2.0, 0.5, 8, world->seed);

        /* return 'volume' */
        noise[nz * FT_UPSAMPLE.x + nx] = volume;
    }
    
    /* generate interpolated 'result' volumes */
    i32 *result = (i32 *) calloc(FT_CHUNK_SIZE.x * FT_CHUNK_SIZE.z, sizeof(i32));
    for (int i = 0; i < FT_CHUNK_SIZE.x * FT_CHUNK_SIZE.z; i++) {
        /* get 'x' and 'z' indices */
        int x = i % FT_CHUNK_SIZE.x,
            z = i / FT_CHUNK_SIZE.x;

        /* get 'noise's 'x' and 'z' */
        int nx = x / FT_UPSAMPLE_STEP,
            nz = z / FT_UPSAMPLE_STEP;

        /* get in-between 'x' and 'y' */
        f32 t1 = (x % FT_UPSAMPLE_STEP) / (f32) FT_UPSAMPLE_STEP,
            t2 = (z % FT_UPSAMPLE_STEP) / (f32) FT_UPSAMPLE_STEP;

        /* get values for lerp */
        f32 a = noise[(nz)     * FT_UPSAMPLE.x + (nx)],
            b = noise[(nz)     * FT_UPSAMPLE.x + (nx + 1)],
            c = noise[(nz + 1) * FT_UPSAMPLE.x + (nx)],
            d = noise[(nz + 1) * FT_UPSAMPLE.x + (nx + 1)];

        (void) a; (void) b; (void) c; (void) d;
        (void) t1; (void) t2;
        /* return 'volume' */
        result[z * FT_CHUNK_SIZE.x + x] = alg_lerp(alg_lerp(a, b, t1),
                                                   alg_lerp(c, d, t1), t2) * 64;
    }
    free(noise);

    /* return 'result' */
    if (volume) { *volume = result; }

    /* success */
    return (1);
}


static int __ft_worldgen_gen_stone(struct world_s *world, struct chunk_s *chunk, i32 *volume) {
    /* null-check */
    if (!world)  { return (0); }
    if (!chunk)  { return (0); }
    if (!volume) { return (0); }
    
    /* iterate on X-axis and Z-axis of the 'chunk' */
    for (int i = 0; i < FT_CHUNK_SIZE.x * FT_CHUNK_SIZE.z; i++) {
        /* get 'x' and 'z' indices */
        int x = i % FT_CHUNK_SIZE.x,
            z = i / FT_CHUNK_SIZE.x;

        /* get 'v' volume */
        i32 v = volume[i];
        
        /* iterate on Y-axis of the 'chunk' */
        for (int y = 0; y < FT_CHUNK_SIZE.y; y++) {
            /* 'y' offset by 'cy' */
            int yoff = chunk->offset.y + y;

            /* case : 'yoff' is at 'volume' */
            if (yoff < v) { chunk->blocks[FT_CHUNK_3D_1D(x, y, z)] = FT_BLOCK_STONE; }

            /* case : 'yoff' is above 'volume' */
            else { break; }
        }
    }

    /* success */
    return (1);
}


static int __ft_worldgen_gen_ocean(struct world_s *world, struct chunk_s *chunk, i32 *volume) {
    /* null-check */
    if (!world)  { return (0); }
    if (!chunk)  { return (0); }
    if (!volume) { return (0); }

    /* check if 'chunk' is above ocean level */
    if (chunk->offset.y >= 0) { return (1); }
    
    /* iterate on X-axis and Z-axis of the 'chunk' */
    for (int i = 0; i < FT_CHUNK_SIZE.x * FT_CHUNK_SIZE.z; i++) {
        /* get 'x' and 'z' indices */
        int x = i % FT_CHUNK_SIZE.x,
            z = i / FT_CHUNK_SIZE.x;
    
        /* get 'v' volume */
        i32 v = volume[i];

        /* iterate on Y-axis of the 'chunk' */
        for (int y = FT_CHUNK_SIZE.y - 1; y >= 0; y--) {
            /* 'y' offset by 'cy' */
            int yoff = chunk->offset.y + y;

            /* case : 'yoff' is at-or-above 'volume' */
            if (yoff >= v) { chunk->blocks[FT_CHUNK_3D_1D(x, y, z)] = FT_BLOCK_WATER; }

            /* case : 'yoff' is below 'volume' */
            else { break; }
        }
    }

    /* success */
    return (1);
}


static int __ft_worldgen_gen_grass(struct world_s *world, struct chunk_s *chunk, i32 *volume) {
    /* null-check */
    if (!world)  { return (0); }
    if (!chunk)  { return (0); }
    if (!volume) { return (0); }
    
    /* iterate on X-axis and Z-axis of the 'chunk' */
    for (int i = 0; i < FT_CHUNK_SIZE.x * FT_CHUNK_SIZE.z; i++) {
        /* get 'x' and 'z' indices */
        int x = i % FT_CHUNK_SIZE.x,
            z = i / FT_CHUNK_SIZE.x;
    
        /* get 'v' volume */
        i32 v = volume[i];
        
        /* iterate on Y-axis of the 'chunk' */
        for (int y = FT_CHUNK_SIZE.y - 1; y >= 0; y--) {
            /* 'y' offset by 'cy' */
            int yoff = chunk->offset.y + y;
            
            /* case : 'yoff' is at 'volume' */
            if (yoff == v + 1) {
                chunk->blocks[FT_CHUNK_3D_1D(x, y, z)] = FT_BLOCK_GLASS;
            }

            /* case : 'yoff' is at 'volume' */
            else if (yoff == v) {
                chunk->blocks[FT_CHUNK_3D_1D(x, y, z)] = FT_BLOCK_GRASS;
            }

            /* case : 'yoff' is below 'volume' */
            else if (yoff < v) {
                /* case : 'yoff' is above 'volume - 3' */
                if (yoff >= 0 - 3) {
                    chunk->blocks[FT_CHUNK_3D_1D(x, y, z)] = FT_BLOCK_DIRT;
                }
            }
        }
    }

    /* success */
    return (1);
}
