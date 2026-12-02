#include "ft_vox.h"

/* static API */

static int __ft_glass_texcoord(struct block_s *, ivec2 *, enum face_e);

/* public API */

int ft_block_glass(void) {
    /* create new 'block' */
    struct
    block_s glass = BLOCK_DEFAULT;
    glass.id = FT_BLOCK_GLASS;
    glass.type = FT_BLOCK_TYPE_TRANS;
    glass.texcoord = __ft_glass_texcoord;

    /* return 'block' */
    BLOCKS[glass.id] = glass;

    /* success */
    return (1);
}

/* static API */

static int __ft_glass_texcoord(struct block_s *self, ivec2 *uv, enum face_e face) {
    /* null-check */
    if (!self) { return (0); }
    (void) face;

    /* return 'uv' */
    if (uv) {
        *uv = alg_ivec2(6.0, 0.0);
    }

    /* success */
    return (1);
}
