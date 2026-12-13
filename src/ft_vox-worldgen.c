#include "ft_vox.h"

/* static API */

/* 'overworld' API */

static int __ft_overworld_generate(struct world_s *, struct chunk_s *, struct worldgen_s *);

struct worldgen_s FT_PRESET_OVERWORLD = {
    .solid = {
        .infill = FT_BLOCK_STONE,
        .min_y = -16,
        .max_y =  16,
    },

    .liquid = {
        .infill = FT_BLOCK_WATER,
        .max_y = 0,
    },

    .generate = __ft_overworld_generate,
};


/* static API */

/* 'overworld' API */

static int __ft_overworld_generate(struct world_s *world, struct chunk_s *chunk, struct worldgen_s *preset) {
    /* null-check */
    if (!world) { return (0); }
    if (!chunk) { return (0); }

    /* check 'preset' */
    if (!preset) { preset = &FT_PRESET_OVERWORLD; }

    for (int x = 0; x < FT_CHUNK_SIZE.x; x++) {
    for (int z = 0; z < FT_CHUNK_SIZE.z; z++) {
        int xoff = x + chunk->offset.x; (void) xoff;
        int zoff = z + chunk->offset.z; (void) zoff;

        /* get 'volume' value */
        double volume = perlin2d(xoff * 0.03125,
                                 zoff * 0.03125,
                                 world->seed);
        volume = alg_map(volume, -1.0, 1.0, preset->solid.min_y, preset->solid.max_y);

        for (int y = 0; y < FT_CHUNK_SIZE.y; y++) {
            int yoff = y + chunk->offset.y;
            
            /* get 'block' */
            enum
            block_e block = FT_BLOCK_AIR;
            
            /* case : 'yoff' below 'volume' */
            if (yoff <= volume) {
                block = preset->solid.infill;
            }

            /* case : 'yoff' at 'volume' */
            else if (yoff == volume) { /* ... */ }

            /* case : 'yoff' above 'volume' */
            else {
                /* case : 'yoff' below "sea level" */
                if (yoff <= preset->liquid.max_y) {
                    block = preset->liquid.infill;
                }
            }

            /* set 'block' */
            ft_chunk_set(chunk, x, y, z, block);
        }
    }}

    /* success */
    return (1);
}
