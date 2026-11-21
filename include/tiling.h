#ifndef TILING_H
#define TILING_H

#include <stdint.h>
#include <stddef.h>
#include "opcodes.h"
#include "descriptor.h"

typedef struct tiling
{
    int m_idx;
    int k_tile_idx;
    int n_tile_idx;

    int k_offset;
    int n_offset;
    int valid_k;
    int valid_n;

    int is_first_k;
    int is_last_k;
    int reload_weights;

    int8_t weights[ROWS * COLS];
    int8_t activations[ROWS];
} Tile;

typedef struct
{
    int M;
    int K;
    int N;
    int num_k_tiles;
    int num_n_tiles;
    size_t total_tiles;
    Tile *tiles;
} TilePlan;

TilePlan *tiling_plan_create(const LayerDescriptor *desc);
void tiling_plan_destroy(TilePlan *plan);
void tiling_plan_print(const TilePlan *plan);

#endif
