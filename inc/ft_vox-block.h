#if defined (__cplusplus)
# pragma once
#endif
#
#if !defined (_ft_vox_block_h_)
# define _ft_vox_block_h_ 1

enum block_type_e {

    FT_BLOCK_TYPE_NULL = -1,
    
    FT_BLOCK_TYPE_TRANS = 0,
    FT_BLOCK_TYPE_SOLID = 1,
    FT_BLOCK_TYPE_FLUID = 2,

    /* ... */

    FT_BLOCK_TYPE_COUNT

};


enum block_e {
    
    FT_BLOCK_AIR = 0,

    FT_BLOCK_STONE,

    FT_BLOCK_DIRT,

    FT_BLOCK_GRASS,
    
    FT_BLOCK_SAND,
    
    FT_BLOCK_GRAVEL,

    FT_BLOCK_WATER,

    /* ... */

    FT_BLOCK_COUNT

};


struct block_s {
    /* 'id' : 16-bit numerical representation of a block */
    const enum
    block_e id : 16;

    /* 'type' : 8-bit block type ('solid', 'trans', 'sprite', etc.) */
    const enum
    block_type_e type : 8;
};

extern struct block_s BLOCKS[INT16_MAX];


extern ivec2 ft_block_texcoord(enum block_e, enum face_e);

#endif /* _ft_vox_block_h_ */
