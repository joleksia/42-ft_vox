#include "ft_vox.h"

/* public API */

extern struct window_s *ft_window_create(const char *title, const size_t width, const size_t height) {
    /* alloc. 'window' */
    struct
    window_s *window = (struct window_s *) calloc(1, sizeof(struct window_s));
    if (!window) {
        return (0);
    }
    
    /* initialize 'SDL2' */
    if (SDL_Init(SDL_INIT_VIDEO)) { return (0); }
    
    /* configure OpenGL 'context' */
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

    /* create OpenGL 'window' */
    window->window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED,
                                           SDL_WINDOWPOS_CENTERED,
                                           width, height,
                                           SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    window->context = SDL_GL_CreateContext(window->window);

    SDL_GL_MakeCurrent(window->window,
                       window->context);

    /* initialize 'glld.h' */
    glld_loader(0, (glld_loader_t) SDL_GL_GetProcAddress);

    /* configure OpenGL */
    SDL_GL_SetSwapInterval(1);
    
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    /* configure 'window's attributes */
    window->size.x = width;
    window->size.y = height;

    /* return 'window' */
    return (window);
}


extern int ft_window_delete(struct window_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* release 'context' */
    void *context = self->context;
    if (context) { SDL_GL_DeleteContext(context); }

    /* release 'window' */
    void *window = self->window;
    if (window) { SDL_DestroyWindow(window); }
    
    /* unload 'glld.h' */
    glld_unload(0);
    
    /* unload 'SDL2' */
    SDL_Quit();

    /* release 'self' */
    free(self);

    /* success */
    return (1);
}


extern int ft_window_poll_events(struct window_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* swap window buffers */
    SDL_GL_SwapWindow(self->window);

    /* update 'window_s's configuration */
    SDL_GL_SetSwapInterval(self->flags.vsync);

    /* sync input objects */
  
    struct
    time_s *time = STATE.time;
    if (time) {
        ft_time_sync(STATE.time);
    }
   
    struct
    keyboard_s *keyboard = STATE.input.keyboard;
    if (keyboard) {
        ft_keyboard_sync(STATE.input.keyboard);
    }
    
    struct
    mouse_s *mouse = STATE.input.mouse;
    if (mouse) {
        ft_mouse_sync(STATE.input.mouse);
    }

    /* poll events */
    SDL_Event event = { 0 };
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case (SDL_QUIT): { self->flags.close = 1; } break;

            case (SDL_MOUSEMOTION): {
                if (!mouse) { break; }
                mouse->position.previous = mouse->position.current;
                mouse->position.current = alg_vec2(event.motion.x,
                                                   event.motion.y);

                if (mouse->locked) {
                    vec2 relative = alg_vec2(event.motion.xrel,
                                             event.motion.yrel);
                    mouse->position.delta = alg_vec2add(mouse->position.delta, relative);
                }
            } break;

            case (SDL_MOUSEBUTTONUP):
            case (SDL_MOUSEBUTTONDOWN): {
                if (!mouse) { break; }
                u8 button = event.button.button;
                mouse->input.current[button] = event.button.state;
            } break;

            case (SDL_KEYUP):
            case (SDL_KEYDOWN): {
                if (!keyboard) { break; }
                SDL_Scancode code = event.key.keysym.scancode;
                keyboard->current[code] = event.key.state;
            } break;

            case (SDL_WINDOWEVENT): {
                switch (event.window.event) {
                    case (SDL_WINDOWEVENT_RESIZED):
                    case (SDL_WINDOWEVENT_SIZE_CHANGED): {
                        self->size.x = event.window.data1;
                        self->size.y = event.window.data2;
                        glViewport(0, 0, event.window.data1,
                                         event.window.data2);
                    } break;
                }
            } break;
        }
    }

    /* success */
    return (1);
}


extern int ft_window_get_size(struct window_s *self, int *pX, int *pY) {
    /* null-check */
    if (!self) { return (0); }

    /* get 'window_s's size */
    i32 x = 0,
        y = 0;
    SDL_GL_GetDrawableSize(self->window, &x, &y);

    /* return results */
    if (pX) { *pX = x; }
    if (pY) { *pY = y; }

    /* success */
    return (1);
}
