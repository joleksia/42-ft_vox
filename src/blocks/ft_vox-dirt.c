#include "ft_vox.h"

/* static API */

static int __ft_dirt_texcoord(struct block_s *, ivec2 *, enum side_e);

/* public API */

int ft_block_dirt(void) {
    /* create new 'block' */
    struct
    block_s dirt = BLOCK_DEFAULT;
    dirt.id = FT_BLOCK_DIRT;
    dirt.type = FT_BLOCK_TYPE_SOLID;
    dirt.texcoord = __ft_dirt_texcoord;

    /* return 'block' */
    BLOCKS[dirt.id] = dirt;

    /* success */
    return (1);
}

/* static API */

static int __ft_dirt_texcoord(struct block_s *self, ivec2 *uv, enum side_e side) {
    /* null-check */
    if (!self) { return (0); }
    (void) side;

    /* return 'uv' */
    if (uv) {
        *uv = alg_ivec2(1.0, 0.0);
    }

    /* success */
    return (1);
}
