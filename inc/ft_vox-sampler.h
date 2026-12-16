#if defined (__cplusplus)
# pragma once
#endif
#
#if !defined (_ft_vox_sampler_h_)
# define _ft_vox_sampler_h_ 1

struct sampler_s {
    /* 'id' : sampler's ID */
    GLuint id;

    GLsizei width,   /* 'width' : width of a sampler */
            height,  /* 'height' : height of a sampler */
            channel; /* 'channel' : count of channels of a sampler */
};


extern struct sampler_s *ft_sampler_create(const char *);

extern int ft_sampler_delete(struct sampler_s *);

extern int ft_sampler_bind(struct sampler_s *, const u32);

#endif /* _ft_vox_sampler_h_ */
