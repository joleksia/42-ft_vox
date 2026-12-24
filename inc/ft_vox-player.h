#if defined (__cplusplus)
# pragma once
#endif
#
#if !defined (_ft_vox_player_h_)
# define _ft_vox_player_h_ 1
#
# include "ft_vox.h"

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

#endif /* _ft_vox_player_h_ */
