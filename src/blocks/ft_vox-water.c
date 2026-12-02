#include "ft_vox.h"

/* static API */

static int __ft_water_texcoord(struct block_s *, ivec2 *, enum face_e);

/* public API */

int ft_block_water(void) {
    /* create new 'block' */
    struct
    block_s water = BLOCK_DEFAULT;
    water.id = FT_BLOCK_WATER;
    water.type = FT_BLOCK_TYPE_LIQUID;
    water.texcoord = __ft_water_texcoord;

    /* return 'block' */
    BLOCKS[water.id] = water;

    /* success */
    return (1);
}

/* static API */

static int __ft_water_texcoord(struct block_s *self, ivec2 *uv, enum face_e face) {
    /* null-check */
    if (!self) { return (0); }
    (void) face;

    /* return 'uv' */
    if (uv) {
        *uv = alg_ivec2(0.0, 15.0);
    }

    /* success */
    return (1);
}
