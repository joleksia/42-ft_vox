#if defined (__cplusplus)
# pragma once
#endif
#
#if !defined (_ft_vox_shader_h_)
# define _ft_vox_shader_h_ 1

enum shader_type_e {

    FT_SHADER_VERTEX = 0,

    FT_SHADER_TESS_CTRL = 1,

    FT_SHADER_TESS_EVAL = 2,
    
    FT_SHADER_GEOMETRY = 3,
    
    FT_SHADER_FRAGMENT = 4,
    
    FT_SHADER_COMPUTE = 5,

    /* ... */

    FT_SHADER_TYPE_COUNT,

};


enum uniform_type_e {

    FT_UNIFORM_NONE = 0,

    FT_UNIFORM_INT1D,
    FT_UNIFORM_INT2D,
    FT_UNIFORM_INT3D,
    FT_UNIFORM_INT4D,

    FT_UNIFORM_UINT1D,
    FT_UNIFORM_UINT2D,
    FT_UNIFORM_UINT3D,
    FT_UNIFORM_UINT4D,

    FT_UNIFORM_FLOAT1D,
    FT_UNIFORM_FLOAT2D,
    FT_UNIFORM_FLOAT3D,
    FT_UNIFORM_FLOAT4D,
    
    FT_UNIFORM_MATRIX2,
    FT_UNIFORM_MATRIX3,
    FT_UNIFORM_MATRIX4,

    /* ... */

    FT_UNIFORM_TYPE_COUNT,

};


struct shader_s {
    /* 'id' : shader program's ID */
    GLuint id;

    /* 'pipeline' : shader's exec. pipeline */
    GLuint pipeline[FT_SHADER_TYPE_COUNT];

    /* 'uniforms' : shader's uniform location cache */
    struct {
        const char *name;
        GLint       location;
    } uniforms[64];
};


extern struct shader_s *ft_shader_create(void);

extern int ft_shader_delete(struct shader_s *);

extern int ft_shader_bind(struct shader_s *);

extern int ft_shader_load(struct shader_s *, FILE *, enum shader_type_e);

extern int ft_shader_uniform(struct shader_s *, const char *, enum uniform_type_e, const void *);

extern int ft_shader_uniform_get(struct shader_s *, const char *);

#endif /* _ft_vox_shader_h_ */
