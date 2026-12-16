#if defined (__cplusplus)
# pragma once
#endif
#
#if !defined (_ft_vox_state_h_)
# define _ft_vox_state_h_ 1

struct state_s {
    /* 'window' : current window reference */
    struct
    window_s *window;

    /* 'world' : current world reference */
    struct
    world_s *world;

    /* 'time' : time object */
    struct
    time_s *time;

    /* 'input' : input objects */
    struct {
        /* 'keyboard' : keyboard input object */
        struct
        keyboard_s *keyboard;
        
        /* 'mouse' : mouse input object */
        struct
        mouse_s *mouse;
    } input;

    /* 'gfx' : graphics objects */
    struct {
        /* shader objects */
        struct
        shader_s *shader1, /* 'shader1' : voxel shader  */
                 *shader2; /* 'shader2' : fluid shader */

        /* sampler atlases */
        struct
        sampler_s *atlas1, /* 'atlas1' : texture atlas of blocks */
                  *atlas2, /* 'atlas2' : texture atlas of items (TODO) */
                  *atlas3; /* 'atlas3' : texture atlas of text font (TODO) */

        /* projection matrices */
        mat4 matrix_p, /* 'matrix_p' : projection matrix */
             matrix_v, /* 'matrix_v' : view matrix       */
             matrix_m; /* 'matrix_m' : model matrix      */
    } gfx;
};


extern struct state_s STATE;

#endif /* _ft_vox_state_h_ */
