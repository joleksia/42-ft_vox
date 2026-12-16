#if defined (__cplusplus)
# pragma once
#endif
#
#if !defined (_ft_vox_window_h_)
# define _ft_vox_window_h_ 1

struct window_s {
    void *window;
    void *context;
    
    ivec2 size;
    
    struct {
        u8 close : 1;
        u8 vsync : 1;
    } flags;
};


extern struct window_s *ft_window_create(const char *, const size_t, const size_t);

extern int ft_window_delete(struct window_s *);

extern int ft_window_poll_events(struct window_s *);

extern int ft_window_get_size(struct window_s *, int *, int *);

#endif /* _ft_vox_window_h_ */
