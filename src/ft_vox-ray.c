#include "ft_vox.h"

/* static API */

static float __ft_intbound(float, float);

/* public API */

extern struct ray_s ft_ray_create(vec3 origin, vec3 rotation, float distance) {
    /* create 'ray' */
    struct
    ray_s ray = { 0 };

    /* 'ray's inputs */
    ray.origin = origin;
    ray.rotation = rotation;
    ray.distance = distance;

    /* return 'ray' */
    return (ray);
}


extern struct ray_s ft_ray_block(struct ray_s ray, void *args, int (*func) (void *, vec3)) {
    /* null-check */
    if (!args) { return (ray); } /* 'args' must be a valid value */
    if (!func) { return (ray); } /* 'func' must be a valid value */

    vec3 target = ray.origin;
    vec3 normal = alg_vec3(0.0, 0.0, 0.0);
    vec3 dir = alg_vec3norm(ray.rotation);

    /* http://www.cse.yorku.ca/~amana/research/grid.pdf */
    vec3 step = alg_vec3(alg_sign(dir.x),
                         alg_sign(dir.y),
                         alg_sign(dir.z));
    vec3 tmax = alg_vec3(__ft_intbound(target.x, dir.x),
                         __ft_intbound(target.y, dir.y),
                         __ft_intbound(target.z, dir.z));
    vec3 tdelta = alg_vec3(dir.x != 0.0 ? 1.0 / alg_abs(dir.x) : ALG_INF,
                           dir.y != 0.0 ? 1.0 / alg_abs(dir.y) : ALG_INF,
                           dir.z != 0.0 ? 1.0 / alg_abs(dir.z) : ALG_INF);
    while (1) {
        /* break if 'func' is 'true' */
        if (func(args, target)) { break; }

        /* break on distance (NOTE: vibe-code) */
        if (alg_min(tmax.x, alg_min(tmax.y, tmax.z)) > ray.distance) { break; }

        /* proceed */
        if (tmax.x < tmax.y) {
            if (tmax.x < tmax.z) {
                target.x += step.x;
                tmax.x += tdelta.x;
                normal = alg_vec3(-step.x, 0.0, 0.0);
            }

            else {
                target.z += step.z;
                tmax.z += tdelta.z;
                normal = alg_vec3(0.0, 0.0, -step.z);
            }
        }

        else {
            if (tmax.y < tmax.z) {
                target.y += step.y;
                tmax.y += tdelta.y;
                normal = alg_vec3(0.0, -step.y, 0.0);
            }

            else {
                target.z += step.z;
                tmax.z += tdelta.z;
                normal = alg_vec3(0.0, 0.0, -step.z);
            }
        }
    }

    /* return mod. 'ray' */
    ray.target = target;
    ray.normal = normal;
    return (ray);
}

/* static API */

static float __ft_intbound(float s, float ds) {
    if (ds > 0.0) { return ((alg_floor(s) + 1.0 - s) /  ds); }
    if (ds < 0.0) { return ((s - alg_floor(s))       / -ds); }
    return (ALG_INF);
}
