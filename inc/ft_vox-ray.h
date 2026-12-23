#if defined (__cplusplus)
# pragma once
#endif
#
#if !defined (_ft_vox_ray_h_)
# define _ft_vox_ray_h_ 1
#
# include "ft_vox.h"

struct ray_s {
    /* inputs... */
    vec3 origin;
    vec3 rotation;
    float distance;
    
    /* output... */
    vec3 target;
    vec3 normal;
};


extern struct ray_s ft_ray_create(vec3, vec3, float);

extern struct ray_s ft_ray_block(struct ray_s, void *, int (*) (void *, vec3)); 

#endif /* _ft_vox_ray_h_ */
