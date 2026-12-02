#include "ft_vox.h"

/* static API */

static int __ft_block_aabb(struct block_s *, struct aabb_s *, vec3);

static int __ft_block_texcoord(struct block_s *, ivec2 *, enum face_e);


struct block_s BLOCKS[INT16_MAX] = { 0 };

struct block_s BLOCK_DEFAULT = {
    
    /* members */

    .id = FT_BLOCK_NULL,
    .type = FT_BLOCK_TYPE_NULL,

    /* methods */

    .aabb = __ft_block_aabb,
    .texcoord = __ft_block_texcoord,

};

/* public API */

#define FT_BLOCK_DEFINE(name) do { extern int ft_block_##name();\
                                              ft_block_##name(); } while (0)

extern int ft_blocks_create(void) {
   
    FT_BLOCK_DEFINE(air);
    FT_BLOCK_DEFINE(dirt);
    FT_BLOCK_DEFINE(stone);
    FT_BLOCK_DEFINE(grass);
    FT_BLOCK_DEFINE(dirt);
    FT_BLOCK_DEFINE(sand);
    FT_BLOCK_DEFINE(gravel);
    FT_BLOCK_DEFINE(glass);
    FT_BLOCK_DEFINE(water);

    /* success */
    return (1);
}

/* static API */

static int __ft_block_aabb(struct block_s *self, struct aabb_s *aabb, vec3 position) {
    /* null-check */
    if (!self) { return (0); }

    /* return 'aabb' */
    if (aabb) {
        *aabb = (struct aabb_s) {
            .min = position,
            .max = {
                .x = position.x + 1,
                .y = position.y + 1,
                .z = position.z + 1,
            }
        };
    }

    /* success */
    return (1);
}


static int __ft_block_texcoord(struct block_s *self, ivec2 *texcoord, enum face_e face) {
    /* null-check */
    if (!self) { return (0); }
    (void) face;
    
    /* return 'texcoord' */
    if (texcoord) {
        *texcoord = alg_ivec2(0.0, 0.0);
    }

    /* success */
    return (1);
}
