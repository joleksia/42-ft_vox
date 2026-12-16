#if defined (__cplusplus)
# pragma once
#endif
#
#if !defined (_ft_vox_camera_h_)
# define _ft_vox_camera_h_ 1

struct camera_s {
    /* 'position' : current camera position */
    vec3 position;

    /* 'rotation' : current camera rotation */
    vec3 rotation;

    /* 'fieldOfView' : current field of view (in radians) */
    f32 fieldOfView;

    /* 'nearPlane' : minimum visible space offset from "eyes" */
    f32 nearPlane;

    /* 'farPlane' : maximum visible space offset from "eyes" */
    f32 farPlane;
};

#endif /* _ft_vox_camera_h_ */
