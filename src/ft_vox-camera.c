#include "ft_vox.h"

extern vec3 ft_camera_move(struct camera_s *self, struct keyboard_s *keyboard, f32 value) {
    /* get 'input' inputs */
    u8 *key= keyboard->current;

    /* move : 'left-right' */
    vec3 lr = { 0 };
    if (key[SDL_SCANCODE_D] ||
        key[SDL_SCANCODE_A]
    ) {
        i8 input = key[SDL_SCANCODE_D] -
                   key[SDL_SCANCODE_A];

        lr = alg_vec3cross(self->rotation, self->up);
        lr = alg_vec3norm(lr);
        lr = alg_vec3muls(lr, input * value);
    }
    
    /* move : 'top-down' */
    vec3 td = { 0 };
    if (key[SDL_SCANCODE_SPACE] ||
        key[SDL_SCANCODE_LSHIFT]
    ) {
        i8 input = key[SDL_SCANCODE_SPACE] -
                   key[SDL_SCANCODE_LSHIFT];

        td = self->up;
        td = alg_vec3muls(td, input * value);
    }
   
    /* move : 'forward-backward' */
    vec3 fb = { 0 };
    if (key[SDL_SCANCODE_W] ||
        key[SDL_SCANCODE_S]
    ) {
        i8 input = key[SDL_SCANCODE_W] -
                   key[SDL_SCANCODE_S];

        fb = self->rotation;
        fb = alg_vec3muls(fb, input * value);
    }

    /* success */
    vec3 move = alg_vec3add(alg_vec3add(lr, td), fb);
    vec3 norm = alg_vec3norm(move);
         norm = alg_vec3muls(norm, value);
    return (alg_vec3add(self->position, norm));
}


extern vec3 ft_camera_rotate(struct camera_s *self, struct mouse_s *mouse, f32 value) {
    /* apply 'offset' to 'direction' */
    self->direction.z += mouse->position.delta.x * value; /* yaw */
    self->direction.y -= mouse->position.delta.y * value; /* pitch */
    
    /* clear 'mouse's 'delta' */
    mouse->position.delta = alg_vec2(0.0, 0.0);

    /* clamp 'pitch' in [-89.9, 89.9] */
    self->direction.y = alg_clamp(self->direction.y, -89.9, 89.9);

    /* apply 'direction' to 'rotation' */
    double sp = sin(alg_deg2rad(self->direction.y)),
           cp = cos(alg_deg2rad(self->direction.y)),
           sy = sin(alg_deg2rad(self->direction.z)),
           cy = cos(alg_deg2rad(self->direction.z));
    vec3 rotation = alg_vec3(cy * cp, sp, sy * cp);

    /* success */
    return (alg_vec3norm(rotation));
}


extern int ft_camera_set_position(struct camera_s *self, const vec3 value) {
    /* null-check */
    if (!self) { return (0); }

    /* set 'position' */
    self->position = value;

    /* success */
    return (1);
}


extern int ft_camera_set_rotation(struct camera_s *self, const vec3 value) {
    /* null-check */
    if (!self) { return (0); }

    /* set 'rotation' */
    self->rotation = value;

    /* success */
    return (1);
}


extern int ft_camera_set_aspect(struct camera_s *self, const f32 width, const f32 height) {
    /* null-check */
    if (!self) { return (0); }

    /* set 'aspectRatio' */
    self->aspectRatio = width / height;

    /* success */
    return (1);
}


extern int ft_camera_set_field_of_view(struct camera_s *self, const f32 value) {
    /* null-check */
    if (!self) { return (0); }

    /* set 'fieldOfView' */
    self->fieldOfView = value;

    /* success */
    return (1);
}


extern int ft_camera_set_near_far_plane(struct camera_s *self, const f32 near, const f32 far) {
    /* null-check */
    if (!self) { return (0); }

    /* set 'near' and 'far' planes */
    self->nearPlane = near;
    self->farPlane  = far;

    /* success */
    return (1);
}
