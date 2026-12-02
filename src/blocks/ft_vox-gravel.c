#include "ft_vox.h"

/* static API */

static int __ft_gravel_texcoord(struct block_s *, ivec2 *, enum face_e);

/* public API */

int ft_block_gravel(void) {
    /* create new 'block' */
    struct
    block_s gravel = BLOCK_DEFAULT;
    gravel.id = FT_BLOCK_GRAVEL;
    gravel.type = FT_BLOCK_TYPE_SOLID;
    gravel.texcoord = __ft_gravel_texcoord;

    /* return 'block' */
    BLOCKS[gravel.id] = gravel;

    /* success */
    return (1);
}

/* static API */

static int __ft_gravel_texcoord(struct block_s *self, ivec2 *uv, enum face_e face) {
    /* null-check */
    if (!self) { return (0); }
    (void) face;

    /* return 'uv' */
    if (uv) {
        *uv = alg_ivec2(5.0, 0.0);
    }

    /* success */
    return (1);
}
