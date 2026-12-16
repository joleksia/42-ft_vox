#include "ft_vox.h"

/* public API */

extern struct ray_s ft_ray_world(struct world_s *world, vec3 position, vec3 rotation, float distance) {
    /* create 'ray' */
    struct
    ray_s ray = {
        .r_pos1 = position,
        .r_pos2 = position,
    };

    /* 'b_prev' : previously hit block */
    enum
    block_e b_prev = 0;

    /* 'd' : step iterator */
    float d = 0.0;
    while (d <= distance) {
        /* get current 'pos' */
        ray.r_pos2 = alg_vec3add(position, alg_vec3muls(rotation, d));

        /* get 'block' at 'bpos' */
        enum
        block_e block = ft_world_get_block(world, ray.r_pos2);

        /* break if 'block' isn't air... */
        if (block != FT_BLOCK_AIR) {
            /* ...and 'block' isn't 'b_prev' */
            if (block != b_prev) {
                break;
            }
        }

        /* proceed */
        d += 0.01;
        b_prev = block;
    }

    /* return 'ray' */
    return (ray);
}
