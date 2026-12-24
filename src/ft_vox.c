#include "ft_vox.h"

struct player_s {
    struct
    entity_s *parent;

    struct
    camera_s camera;

    vec3 position;
    vec3 rotation;
    vec3 euler_angles;
};

extern struct entity_s *ft_player_create(struct ecs_s *);

extern int ft_player_delete(struct entity_s *);

extern int ft_player_update(struct entity_s *);

extern int ft_player_render(struct entity_s *);

/* static API */

static int __ft_player_move(struct player_s *, struct keyboard_s *, f32);

static int __ft_player_rotate(struct player_s *, struct mouse_s *, f32);

static int __ft_player_raycast(struct player_s *, struct mouse_s *);

static int __ft_player_ray_block(void *, vec3);

/* public API */

extern struct entity_s *ft_player_create(struct ecs_s *parent) {
    /* null-check */
    if (!parent) { return (0); }

    /* alloc. 'entity' */
    struct
    entity_s *entity = (struct entity_s *) calloc(1, sizeof(struct entity_s));
    if (!entity) { return (0); }

    /* alloc. 'player' */
    struct
    player_s *player = (struct player_s *) calloc(1, sizeof(struct player_s));
    if (!player) {
        free(entity);
        return (0);
    }

    /* create 'player' */
    *player = (struct player_s) {
        .parent = entity,
        .position = alg_vec3(0.0, 8.0, 20.0),
        .rotation = alg_vec3(0.0, 0.0, -1.0),
        .euler_angles = alg_vec3(0.0, 0.0, -90.0)
    };

    /* create 'camera' */
    struct
    camera_s camera = (struct camera_s) {
        .position = player->position,
        .rotation = player->rotation,
        .fieldOfView = 60.0,
        .nearPlane = 0.001,
        .farPlane = 65536.0,
    };

    /* configure 'entity' */
    player->camera = camera;
    entity->data = player;
    
    entity->parent = parent;
    
    entity->delete = ft_player_delete;
    entity->update = ft_player_update;
    entity->render = ft_player_render;

    /* return 'entity' */
    return (entity);
}


extern int ft_player_delete(struct entity_s *entity) {
    /* null-check */
    if (!entity) { return (0); }

    /* release 'player' */
    struct
    player_s *player = (struct player_s *) entity->data;
    if (player) {
        free(player);
    }

    /* release 'entity' */
    free(entity);

    /* success */
    return (1);
}


extern int ft_player_update(struct entity_s *entity) {
    /* null-check */
    if (!entity) { return (0); }

    /* get 'self' */
    struct
    player_s *player = (struct player_s *) entity->data;
    if (!player) { return (0); }

    /* get 'input's */
    struct
    keyboard_s *keyboard = STATE.input.keyboard;
    if (!keyboard) { return (0); }

    struct
    mouse_s *mouse = STATE.input.mouse;
    if (!mouse) { return (0); }

    struct
    time_s *time = STATE.time;
    if (!time) { return (0); }

    /* enable 'mouse' 'locked' */
    if (mouse->input.current[1]) { ft_mouse_set_locked(mouse, 1); }

    /* disable 'mouse' 'locked' */
    if (keyboard->current[SDL_SCANCODE_ESCAPE]) { ft_mouse_set_locked(mouse, 0); }

    /* update 'self' */
    if (mouse->locked) {
        /* update 'player' */
        __ft_player_rotate(player, mouse, 0.1);
        __ft_player_raycast(player, mouse);
        __ft_player_move(player, keyboard, 8.0 * time->delta);

        /* update 'camera' */
        struct
        camera_s *camera = &player->camera;
        camera->position = player->position;
        camera->rotation = player->rotation;

        /* update 'world' */
        struct
        world_s *world = entity->parent->parent;
        ft_world_chunk_center(world, player->position);
    }

    /* success */
    return (1);
}


extern int ft_player_render(struct entity_s *entity) {
    /* null-check */
    if (!entity) { return (0); }

    /* get 'player' */
    struct
    player_s *player = (struct player_s *) entity->data;
    if (!player) { return (0); }

    /* get 'window' */
    struct
    window_s *window = STATE.window;
    if (!window) { return (0); }

    /* get 'camera' */
    struct
    camera_s *camera = &player->camera;
    if (!camera) { return (0); }

    /* get 'camera's matrices */

    f64 fieldOfView = alg_rad(camera->fieldOfView);
    f64 aspectRatio = (f64) window->size.x /
                      (f64) window->size.y;
    STATE.gfx.matrix_p = alg_persp(fieldOfView,
                                   aspectRatio,
                                   camera->nearPlane,
                                   camera->farPlane);

    vec3 up = alg_vec3(0.0, 1.0, 0.0);
    vec3 position = camera->position,
         rotation = camera->rotation;
    STATE.gfx.matrix_v = alg_look(position, rotation, up);

    /* success */
    return (1);
}

/* static API */

static int __ft_player_move(struct player_s *player, struct keyboard_s *keyboard, f32 value) {
    /* null-check */
    if (!player)   { return (0); }
    if (!keyboard) { return (0); }

    /* 'keys' : array of keys (from 'keyboard') */
    u8 *keys = keyboard->current;

    /* 'player's properties */
    vec3 position = player->position;
    vec3 rotation = player->rotation;

    /* standard vector properties */
    vec3 up = alg_vec3(0.0, 1.0, 0.0);
    vec3 right = alg_vec3cross(rotation, up);
         right = alg_vec3norm(right);

    /* move : 'left-right' */
    vec3 lr = { 0 };
    if (keys[SDL_SCANCODE_D] ||
        keys[SDL_SCANCODE_A]
    ) {
        i8 input = keys[SDL_SCANCODE_D] -
                   keys[SDL_SCANCODE_A];
        lr = alg_vec3muls(right, input * value);
    }

    /* move : 'top-down' */
    vec3 td = { 0 };
    if (keys[SDL_SCANCODE_SPACE] ||
        keys[SDL_SCANCODE_LSHIFT]
    ) {
        i8 input = keys[SDL_SCANCODE_SPACE] -
                   keys[SDL_SCANCODE_LSHIFT];
        td = alg_vec3muls(up, input * value);
    }

    /* move : 'forward-backward' */
    vec3 fb = { 0 };
    if (keys[SDL_SCANCODE_W] ||
        keys[SDL_SCANCODE_S]
    ) {
        i8 input = keys[SDL_SCANCODE_W] -
                   keys[SDL_SCANCODE_S];
        fb = alg_vec3muls(rotation, input * value);
    }

    /* apply 'move' to 'position' */
    vec3 move = alg_vec3add(alg_vec3add(lr, td), fb);
    if (move.x != 0.0 ||
        move.y != 0.0 ||
        move.z != 0.0
    ) {
        move = alg_vec3norm(move);
        move = alg_vec3muls(move, value);

        position = alg_vec3add(position, move);
    }

    /* return 'position' */
    player->position = position;

    /* success */
    return (1);
}


static int __ft_player_rotate(struct player_s *player, struct mouse_s *mouse, f32 value) {
    /* null-check */
    if (!player) { return (0); }
    if (!mouse)  { return (0); }
    
    /* apply 'offset' to 'direction' */
    player->euler_angles.z += mouse->position.delta.x * value; /* yaw */
    player->euler_angles.y -= mouse->position.delta.y * value; /* pitch */
    
    /* clear 'mouse's 'delta' */
    mouse->position.delta = alg_vec2(0.0, 0.0);

    /* clamp 'pitch' in [-89.9, 89.9] */
    player->euler_angles.y = alg_clamp(player->euler_angles.y, -89.9, 89.9);

    /* apply 'euler_angles' to 'rotation' */
    double sp = sin(alg_rad(player->euler_angles.y)),
           cp = cos(alg_rad(player->euler_angles.y)),
           sy = sin(alg_rad(player->euler_angles.z)),
           cy = cos(alg_rad(player->euler_angles.z));
    player->rotation = alg_vec3(cy * cp, sp, sy * cp);
    player->rotation = alg_vec3norm(player->rotation);

    /* success */
    return (1);
}


static int __ft_player_raycast(struct player_s *player, struct mouse_s *mouse) {
    /* null-check */
    if (!player) { return (0); }
    if (!mouse)  { return (0); }

    /* 'world' reference */
    struct
    world_s *world = player->parent->parent->parent;
    if (!world) { return (0); }

    /* create 'ray' */
    struct
    ray_s ray = ft_ray_create(player->position,
                              player->rotation,
                              3.0);

    /* shoot ray */
    ray = ft_ray_block(ray, world, __ft_player_ray_block);

    /* case : erase block */
    if (mouse->input.current[1] && !mouse->input.previous[1]) {
        ft_world_block_erase(world, ray.target);
    }

    /* success */
    return (1);
}


static int __ft_player_ray_block(void *args, vec3 pos) {
    /* get 'world' */
    struct
    world_s *world = (struct world_s *) args;
    if (!world) { return (0); }

    /* get 'block' at 'pos' */
    enum
    block_e id = ft_world_get_block(world, pos);
    if (id <  FT_BLOCK_AIR)   { return (0); }
    if (id >= FT_BLOCK_COUNT) { return (0); }

    struct
    block_s block = BLOCKS[id];

    /* check 'block's 'id' */
    if (block.id == FT_BLOCK_AIR) { return (0); }

    /* check 'block's 'type' */
    if (block.type != FT_BLOCK_TYPE_SOLID &&
        block.type != FT_BLOCK_TYPE_TRANS
    ) {
        return (0);
    }

    /* success */
    return (1);
}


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
