#include "ft_vox.h"

/* public API */

/* convert 3D in-chunk position 'b_idx' to 1D array index */
extern int ft_block_index(ivec3 b_idx) {
    return (b_idx.x +
            b_idx.y * FT_CHUNK_SIZE.x +
            b_idx.z * FT_CHUNK_SIZE.x * FT_CHUNK_SIZE.y);
}


/* convert 3D in-world position 'c_idx' to 1D array index */
extern int ft_chunk_index(ivec3 c_idx) {
    return (c_idx.x +
            c_idx.y * FT_RENDER_DIAMETER.x +
            c_idx.z * FT_RENDER_DIAMETER.x * FT_RENDER_DIAMETER.y);
}


extern ivec3 ft_chunk_origin(struct chunk_s *chunk) {
    /* null-check */
    if (!chunk) { return (alg_ivec3(0, 0, 0)); }

    /* ensure 'origin' is an int-vector */
    return (alg_ivec3(chunk->origin.x,
                      chunk->origin.y,
                      chunk->origin.z));
}


extern ivec3 ft_chunk_offset(struct chunk_s *chunk) {
    /* null-check */
    if (!chunk) { return (alg_ivec3(0, 0, 0)); }

    /* ensure 'offset' is an int-vector */
    return (alg_ivec3(chunk->origin.x * FT_CHUNK_SIZE.x,
                      chunk->origin.y * FT_CHUNK_SIZE.y,
                      chunk->origin.z * FT_CHUNK_SIZE.z));
}


extern ivec3 ft_chunk_global_to_origin(vec3 pos) {
    int x  = alg_floor(pos.x);
    if (x < 0.0) { x -= FT_CHUNK_SIZE.x - 1; }
        x /= FT_CHUNK_SIZE.x;

    int y  = alg_floor(pos.y);
    if (y < 0.0) { y -= FT_CHUNK_SIZE.y - 1; }
        y /= FT_CHUNK_SIZE.y;

    int z  = alg_floor(pos.z);
    if (z < 0.0) { z -= FT_CHUNK_SIZE.z - 1; }
        z /= FT_CHUNK_SIZE.z;

    return (alg_ivec3(x, y, z));
}


extern ivec3 ft_chunk_global_to_block(vec3 pos) {
    int x  = alg_floor(pos.x);
        x %= FT_CHUNK_SIZE.x;
    if (x < 0) { x += FT_CHUNK_SIZE.x; }

    int y  = alg_floor(pos.y);
        y %= FT_CHUNK_SIZE.y;
    if (y < 0) { y += FT_CHUNK_SIZE.y; }

    int z  = alg_floor(pos.z);
        z %= FT_CHUNK_SIZE.z;
    if (z < 0) { z += FT_CHUNK_SIZE.z; }

    return (alg_ivec3(x, y, z));
}


extern ivec3 ft_world_center(struct world_s *world) {
    /* null-check */
    if (!world) { return (alg_ivec3(0, 0, 0)); }

    /* ensure 'center' is an int-vector */
    return (alg_ivec3(world->center.x,
                      world->center.y,
                      world->center.z));
}


extern ivec3 ft_world_origin(struct world_s *world) {
    /* null-check */
    if (!world) { return (alg_ivec3(0, 0, 0)); }

    /* get 'w_center' */
    ivec3 w_center = ft_world_center(world);

    /* ensure 'origin' is an int-vector */
    return (alg_ivec3(w_center.x - FT_RENDER_DISTANCE.x,
                      w_center.y - FT_RENDER_DISTANCE.y,
                      w_center.z - FT_RENDER_DISTANCE.z));
}


extern ivec3 ft_world_offset(struct world_s *world) {
    /* null-check */
    if (!world) { return (alg_ivec3(0, 0, 0)); }

    /* get 'w_origin' */
    ivec3 w_origin = ft_world_origin(world);

    /* return 'offset'  */
    return (alg_ivec3mul(w_origin, FT_CHUNK_SIZE));
}


extern void *ft_memdup(void *ptr, size_t siz) {
    /* null-check */
    if (!ptr) { return (0); }

    /* alloc. 'newptr' */
    void *newptr = malloc(siz);
    if (!newptr) { return (0); }

    /* return 'ptr' copied to 'newptr' */
    return (memcpy(newptr, ptr, siz));
}
