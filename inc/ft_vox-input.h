#if defined (__cplusplus)
# pragma once
#endif
#
#if !defined (_ft_vox_input_h_)
# define _ft_vox_input_h_ 1

struct keyboard_s {
    u8 current[SDL_NUM_SCANCODES];
    u8 previous[SDL_NUM_SCANCODES];
};


extern struct keyboard_s *ft_keyboard_create(void);

extern int ft_keyboard_delete(struct keyboard_s *);

extern int ft_keyboard_sync(struct keyboard_s *);


struct mouse_s {
    struct {
        vec2 current;
        vec2 previous;
        vec2 delta;
    } position;
    struct {
        u8 current[8];
        u8 previous[8];
    } input;
    int locked;
};


extern struct mouse_s *ft_mouse_create(void);

extern int ft_mouse_delete(struct mouse_s *);

extern int ft_mouse_sync(struct mouse_s *);

extern int ft_mouse_get_locked(struct mouse_s *);

extern int ft_mouse_set_locked(struct mouse_s *, int);


struct time_s {
    double current;
    double previous;
    double delta;
};


extern struct time_s *ft_time_create(void);

extern int ft_time_delete(struct time_s *);

extern int ft_time_sync(struct time_s *);

#endif /* _ft_vox_input_h_ */
