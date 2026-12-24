#include "ft_vox.h"

int main(int ac, char **av) {

    /* create 'window' */
    
    struct
    window_s *window = ft_window_create("42warsaw - ft_vox", 800, 600);
    if (window) { STATE.window = window; }
    
    /* create 'time' */

    struct
    time_s *time = ft_time_create();
    if (time) { STATE.time = time; }
   
    /* create 'input' objects */
   
    struct
    keyboard_s *keyboard = ft_keyboard_create();
    if (keyboard) { STATE.input.keyboard = keyboard; }
    
    struct
    mouse_s *mouse = ft_mouse_create();
    if (mouse) { STATE.input.mouse = mouse; }

    /* create 'shader's */

    struct
    shader_s *shader1 = ft_shader_create();
    if (shader1) {
        FILE *fp_vertex_glsl   = fopen("src/glsl/vblock.glsl", "rb"),
             *fp_fragment_glsl = fopen("src/glsl/fblock.glsl", "rb");

        ft_shader_load(shader1, fp_vertex_glsl, FT_SHADER_VERTEX);
        ft_shader_load(shader1, fp_fragment_glsl, FT_SHADER_FRAGMENT);

        fclose(fp_vertex_glsl);
        fclose(fp_fragment_glsl);

        /* set 'STATE's shader */
        STATE.gfx.shader1 = shader1;
    }

    struct
    shader_s *shader2 = ft_shader_create();
    if (shader2) {
        FILE *fp_vertex_glsl   = fopen("src/glsl/vwater.glsl", "rb"),
             *fp_fragment_glsl = fopen("src/glsl/fwater.glsl", "rb");

        ft_shader_load(shader2, fp_vertex_glsl, FT_SHADER_VERTEX);
        ft_shader_load(shader2, fp_fragment_glsl, FT_SHADER_FRAGMENT);

        fclose(fp_vertex_glsl);
        fclose(fp_fragment_glsl);

        /* set 'STATE's shader */
        STATE.gfx.shader2 = shader2;
    }

    /* load 'atlas1.png' sampler */
   
    struct
    sampler_s *atlas1 = ft_sampler_create("res/atlas/atlas1.png");
    if (atlas1) {
        ft_sampler_bind(atlas1, 0);

        /* set 'STATE's atlas */
        STATE.gfx.atlas1 = atlas1;
    }

    /* create 'world' */

    struct
    world_s *world = ft_world_create(ac > 1 ? atoi(av[1]) : rand());
    if (!world) {
        return (1);
    }

    /* create 'player' entity */

    ft_ecs_insert(world->ecs, ft_player_create(world->ecs));

    /* update-render loop */

    do {
        
        /* update */

        ft_world_update(world);

        /* render */

        /* clear */
        glClearColor(99.0 / 255.0, 149.0 / 255.0, 238.0 / 255.0, 1.0);
        glClear(GL_COLOR_BUFFER_BIT |
                GL_DEPTH_BUFFER_BIT);

        ft_world_render(world);

        /* events */
        
        ft_window_poll_events(window);

    } while (!window->flags.close);

    /* unload 'world' */
   
    ft_world_delete(world);

    /* unload OpenGL */

    ft_sampler_delete(atlas1);
    ft_shader_delete(shader1);
    ft_shader_delete(shader2);

    /* unload input objects */
    ft_mouse_delete(mouse);
    ft_keyboard_delete(keyboard);
    ft_time_delete(time);

    /* quit */

    ft_window_delete(window);

    return (0);
}
