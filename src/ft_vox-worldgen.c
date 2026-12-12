#include "ft_vox.h"

/* static API */

const struct worldgen_s FT_PRESET_OVERWORLD = {
    .solid = {
        .block = &BLOCKS[FT_BLOCK_STONE],
        .min_y = -1024,
        .max_y =  1024,
    },

    .liquid = {
        .block = &BLOCKS[FT_BLOCK_WATER],
        .max_y = 0,
    },
};

/* public API */

extern int ft_worldgen_generate(struct world_s *world, struct chunk_s *chunk, const struct worldgen_s *preset) {
    /* null-check */
    if (!world) { return (0); }
    if (!chunk) { return (0); }

    /* check 'preset' */
    if (!preset) { preset = &FT_PRESET_OVERWORLD; }

    enum block_e block = FT_BLOCK_STONE;
    for (int x = 0; x < FT_CHUNK_SIZE.x; x++) {
        int xoff = x + chunk->offset.x;

    for (int z = 0; z < FT_CHUNK_SIZE.z; z++) {
        int zoff = z + chunk->offset.z;

        for (int y = 0; y < FT_CHUNK_SIZE.y; y++) {
            int yoff = y + chunk->offset.y;
            
            if (xoff % 4 == 0 &&
                yoff % 4 == 0 &&
                zoff % 4 == 0
            ) {
                chunk->blocks[FT_CHUNK_3D_1D(x, y, z)] = block;
            }
        }
    }}

    /* success */
    return (1);
}
