#include "ft_vox.h"

struct block_s BLOCKS[INT16_MAX] = {

    [FT_BLOCK_AIR] = { .id = FT_BLOCK_AIR,
                       .type = FT_BLOCK_TYPE_TRANS },

    [FT_BLOCK_STONE] = { .id = FT_BLOCK_STONE,
                         .type = FT_BLOCK_TYPE_SOLID },

    [FT_BLOCK_DIRT] = { .id = FT_BLOCK_DIRT,
                        .type = FT_BLOCK_TYPE_SOLID },

    [FT_BLOCK_GRASS] = { .id = FT_BLOCK_GRASS,
                         .type = FT_BLOCK_TYPE_SOLID },

    [FT_BLOCK_SAND] = { .id = FT_BLOCK_SAND,
                        .type = FT_BLOCK_TYPE_SOLID },

    [FT_BLOCK_GRAVEL] = { .id = FT_BLOCK_GRAVEL,
                          .type = FT_BLOCK_TYPE_SOLID },

    [FT_BLOCK_WATER] = { .id = FT_BLOCK_WATER,
                         .type = FT_BLOCK_TYPE_LIQUID },

    /* ... */

    [FT_BLOCK_COUNT] = { .id = FT_BLOCK_COUNT,
                         .type = FT_BLOCK_TYPE_TRANS } };

/* piblic API */

extern ivec2 ft_block_texcoord(enum block_e self, enum face_e face) {
    switch (self) {
        case (FT_BLOCK_STONE) : { return (alg_ivec2(0, 1)); } break;

        case (FT_BLOCK_DIRT) : { return (alg_ivec2(1, 0)); } break;

        case (FT_BLOCK_GRASS) : {
            switch (face) {
                case (FT_TOP)  : { return (alg_ivec2(3, 0)); } break;
                case (FT_DOWN) : { return (alg_ivec2(2, 0)); } break;
                default : {
                    return (alg_ivec2(1, 0));
                } break;
            }
        } break;

        case (FT_BLOCK_SAND) : { return (alg_ivec2(4, 0)); } break;

        case (FT_BLOCK_GRAVEL) : { return (alg_ivec2(5, 0)); } break;

        case (FT_BLOCK_WATER) : { return (alg_ivec2(0, 15)); } break;

        default : { return (alg_ivec2(0, 0)); } break;
    }
}
