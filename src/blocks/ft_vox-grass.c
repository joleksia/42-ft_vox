#include "ft_vox.h"

/* static API */

static int __ft_grass_texcoord(struct block_s *, ivec2 *, enum face_e);

/* public API */

int ft_block_grass(void) {
    /* create new 'block' */
    struct
    block_s grass = BLOCK_DEFAULT;
    grass.id = FT_BLOCK_GRASS;
    grass.type = FT_BLOCK_TYPE_SOLID;
    grass.texcoord = __ft_grass_texcoord;

    /* return 'block' */
    BLOCKS[grass.id] = grass;

    /* success */
    return (1);
}

/* static API */

static int __ft_grass_texcoord(struct block_s *self, ivec2 *uv, enum face_e face) {
    /* null-check */
    if (!self) { return (0); }

    /* return 'uv' */
    if (uv) {
        switch (face) {
            case (FT_FACE_DOWN): { *uv = alg_ivec2(1.0, 0.0); } break;
            case (FT_FACE_TOP):  { *uv = alg_ivec2(3.0, 0.0); } break;
            default:             { *uv = alg_ivec2(2.0, 0.0); } break;
        }
    }

    /* success */
    return (1);
}
