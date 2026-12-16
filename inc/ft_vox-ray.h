#if defined (__cplusplus)
# pragma once
#endif
#
#if !defined (_ft_vox_ray_h_)
# define _ft_vox_ray_h_ 1

struct ray_s {
    /* 'r_pos1' : ray's start position */
    vec3 r_pos1;

    /* 'r_pos2' : ray's end position */
    vec3 r_pos2;

    /* 'hit' : block's hit boolean */
    int r_hit;
};


extern struct ray_s ft_ray_world(struct world_s *, vec3, vec3, float); 

#endif /* _ft_vox_ray_h_ */
