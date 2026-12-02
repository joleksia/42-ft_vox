#include "ft_vox.h"

/* static API */

static int __ft_stone_texcoord(struct block_s *, ivec2 *, enum face_e);

/* public API */

int ft_block_stone(void) {
    /* create new 'block' */
    struct
    block_s stone = BLOCK_DEFAULT;
    stone.id = FT_BLOCK_STONE;
    stone.type = FT_BLOCK_TYPE_SOLID;
    stone.texcoord = __ft_stone_texcoord;

    /* return 'block' */
    BLOCKS[stone.id] = stone;

    /* success */
    return (1);
}

/* static API */

static int __ft_stone_texcoord(struct block_s *self, ivec2 *uv, enum face_e face) {
    /* null-check */
    if (!self) { return (0); }
    (void) face;

    /* return 'uv' */
    if (uv) {
        *uv = alg_ivec2(0.0, 0.0);
    }

    /* success */
    return (1);
}
