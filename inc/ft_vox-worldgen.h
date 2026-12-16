#if defined (__cplusplus)
# pragma once
#endif
#
#if !defined (_ft_vox_worldgen_h_)
# define _ft_vox_worldgen_h_ 1

struct worldgen_s {
    /* 'solid' : info. about solid block infill */
    struct {
        /* 'infill' : main block infill */
        const enum 
        block_e infill;

        /* 'min_y' : minimum Y-axis value (i.e. the deepest "ocean" point)
         * 'max_y' : maximum Y-axis value (i.e. the highest "mountain" peek)
         * */
        const int min_y,
                  max_y;
    } solid;

    /* 'fluid' : info. about fluid block infill */
    struct {
        /* 'infill' : main block infill */
        const enum 
        block_e infill;
    } fluid;

    /* 'generate' : algorithm used for chunk generation */
    int (*generate) (struct chunk_s *, struct worldgen_s *);
};

extern struct worldgen_s FT_PRESET_OVERWORLD;


extern int ft_worldgen_generate(struct chunk_s *, const struct worldgen_s *);

#endif /* _ft_vox_worldgen_h_ */
