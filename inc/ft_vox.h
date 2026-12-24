#if defined (__cplusplus)
# pragma once
#endif
#
#if !defined (_ft_vox_h_)
# define _ft_vox_h_ 1
#
# define _GNU_SOURCE
# include <time.h>
# include <math.h>
# include <stdio.h>
# include <stddef.h>
# include <stdint.h>
# include <stdlib.h>
# include <stdarg.h>
# include <stdatomic.h>
#
# include <SDL2/SDL.h>
# include <SDL2/SDL_video.h>
# include <SDL2/SDL_mutex.h>
# include <SDL2/SDL_thread.h>
# include <SDL2/SDL_events.h>
#
# include "stb/stb_image.h"
#
# include "glld/glld.h"
# include "noise/perlin.h"
# include "thpool/thpool.h"
# include "algebra/algebra.h"
#
# include "ft_vox-fwd.h"
#
# include "ft_vox-state.h"
# include "ft_vox-utils.h"
#
# include "ft_vox-queue.h"
#
# include "ft_vox-input.h"
# include "ft_vox-window.h"
# include "ft_vox-shader.h"
# include "ft_vox-sampler.h"
#
# include "ft_vox-camera.h"
# include "ft_vox-entity.h"
# include "ft_vox-player.h"
#
# include "ft_vox-ray.h"
# include "ft_vox-block.h"
# include "ft_vox-chunk.h"
# include "ft_vox-world.h"
# include "ft_vox-worldgen.h"
#
# if !defined (countof)
#  define countof(arr) ((int) (sizeof((arr)) / sizeof(*(arr))))
# endif
#
# define FT_CHUNK_SIZE ((ivec3) { .x = 16,\
                                  .y = 16,\
                                  .z = 16 } )
#
# define FT_RENDER_DISTANCE ((ivec3) { .x = 8,\
                                       .y = 8,\
                                       .z = 8 } )
#
# define FT_RENDER_DIAMETER ((ivec3) { .x = FT_RENDER_DISTANCE.x * 2 + 1,\
                                       .y = FT_RENDER_DISTANCE.y * 2 + 1,\
                                       .z = FT_RENDER_DISTANCE.z * 2 + 1 } )
#
# define FT_UPSAMPLE_STEP 4
# define FT_UPSAMPLE_SIZE ((ivec2) { FT_CHUNK_SIZE.x / FT_UPSAMPLE_STEP + 1,\
                                     FT_CHUNK_SIZE.y / FT_UPSAMPLE_STEP + 1 } )

#endif /* _ft_vox_h_ */
