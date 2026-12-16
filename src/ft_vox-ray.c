#include "ft_vox.h"

/* public API */

extern struct ray_s ft_ray_world(struct world_s *world, vec3 position, vec3 rotation, float distance) {
    /* create 'ray' */
    struct
    ray_s ray = {
        .r_pos1 = position,
        .r_pos2 = position,
        .r_hit  = 0,
    };

    /* 'direction' vector */
    vec3 direction = alg_vec3norm(rotation);

    /* until 'distance' reached */
    float step = 0.01;
    for (int i = 0; i * step <= distance; i++) {
        /* get current 'pos' */
        vec3 p = alg_vec3add(position, alg_vec3muls(direction, i * step));

        /* get 'b_curr' hit block */
        enum
        block_e b_curr = ft_world_get_block(world, ray.r_pos2);
        if (b_curr != FT_BLOCK_AIR) {
            ray.r_pos2 = p;
            ray.r_hit  = 1;
            break;
        }

        ray.r_pos2 = p;
    }

    /* return 'ray' */
    return (ray);
}
