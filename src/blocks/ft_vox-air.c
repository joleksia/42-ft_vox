#include "ft_vox.h"

/* public API */

int ft_block_air(void) {
    /* create new 'block' */
    struct
    block_s air = BLOCK_DEFAULT;
    air.id = FT_BLOCK_AIR;

    /* return 'block' */
    BLOCKS[air.id] = air;

    /* success */
    return (1);
}
