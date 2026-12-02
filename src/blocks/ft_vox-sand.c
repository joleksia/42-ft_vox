#include "ft_vox.h"

/* static API */

static int __ft_sand_texcoord(struct block_s *, ivec2 *, enum face_e);

/* public API */

int ft_block_sand(void) {
    /* create new 'block' */
    struct
    block_s sand = BLOCK_DEFAULT;
    sand.id = FT_BLOCK_SAND;
    sand.type = FT_BLOCK_TYPE_SOLID;
    sand.texcoord = __ft_sand_texcoord;

    /* return 'block' */
    BLOCKS[sand.id] = sand;

    /* success */
    return (1);
}

/* static API */

static int __ft_sand_texcoord(struct block_s *self, ivec2 *uv, enum face_e face) {
    /* null-check */
    if (!self) { return (0); }
    (void) face;

    /* return 'uv' */
    if (uv) {
        *uv = alg_ivec2(4.0, 0.0);
    }

    /* success */
    return (1);
}
