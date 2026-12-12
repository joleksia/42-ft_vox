#include "ft_vox.h"

/* public API */

extern struct keyboard_s *ft_keyboard_create(void) {
    /* alloc. 'keyboard' */
    struct keyboard_s *keyboard = (struct keyboard_s *) calloc(1, sizeof(struct keyboard_s));
    if (!keyboard) { return (0); }

    /* run 'sync' */
    ft_keyboard_sync(keyboard);

    /* return 'keyboard' */
    return (keyboard);
}


extern int ft_keyboard_delete(struct keyboard_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* release 'self' */
    free(self);

    /* success */
    return (1);
}


extern int ft_keyboard_sync(struct keyboard_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* copy 'current' inputs to 'previous' inputs */
    memcpy(self->previous,
           self->current,
           sizeof(self->current));

    /* success */
    return (1);
}


extern struct mouse_s *ft_mouse_create(void) {
    /* alloc. 'mouse' */
    struct mouse_s *mouse = (struct mouse_s *) calloc(1, sizeof(struct mouse_s));
    if (!mouse) { return (0); }

    /* run 'sync' */
    ft_mouse_sync(mouse);

    /* return 'mouse' */
    return (mouse);
}


extern int ft_mouse_delete(struct mouse_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* release 'self' */
    free(self);

    /* success */
    return (1);
}


extern int ft_mouse_sync(struct mouse_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* copy 'current' inputs to 'previous' inputs */
    memcpy(self->input.previous,
           self->input.current,
           sizeof(self->input.current));

    /* success */
    return (1);
}


extern int ft_mouse_get_locked(struct mouse_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* return 'locked' */
    return (self->locked);
}


extern int ft_mouse_set_locked(struct mouse_s *self, int value) {
    /* null-check */
    if (!self) { return (0); }

    /* set 'locked' */
    self->locked = value;
    SDL_SetRelativeMouseMode(value ? SDL_TRUE:
                                     SDL_FALSE);

    /* success */
    return (1);
}


extern struct time_s *ft_time_create(void) {
    /* alloc. 'time' */
    struct time_s *time = (struct time_s *) calloc(1, sizeof(struct time_s));
    if (!time) { return (0); }
    
    /* read 'time' */
    time->previous = SDL_GetPerformanceCounter();
    time->current = SDL_GetPerformanceCounter();
    time->delta = (time->current - time->previous) / (double) SDL_GetPerformanceFrequency();

    /* run 'sync' */
    ft_time_sync(time);

    /* return 'time' */
    return (time);
}


extern int ft_time_delete(struct time_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* release 'self' */
    free(self);

    /* success */
    return (1);
}


extern int ft_time_sync(struct time_s *self) {
    /* null-check */
    if (!self) { return (0); }

    self->previous = self->current;
    self->current = SDL_GetPerformanceCounter();
    self->delta = (self->current - self->previous) / (double) SDL_GetPerformanceFrequency();

    /* success */
    return (1);
}
