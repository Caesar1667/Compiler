#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tiling.h"

static void populate_tile(Tile *tile, const LayerDescriptor *desc, int m_idx, int k_tile_idx, int n_tile_idx, int num_k_tiles, int prev_k_tile, int prev_n_tile)
{
    int k_offset = k_tile_idx * ROWS;
    int n_offset = n_tile_idx * COLS;
    int rem_k = desc->K - k_offset;
    int rem_n = desc->N - n_offset;
    int valid_k = ROWS;
    if(rem_k < ROWS)
    {
        valid_k = rem_k;
    }
    int valid_n = COLS;
    if(rem_n < COLS)
    {
        valid_n = rem_n;
    }

    memset(tile, 0, sizeof(Tile));

    tile->m_idx = m_idx;
    tile->k_tile_idx = k_tile_idx;
    tile->n_tile_idx = n_tile_idx;
    tile->k_offset = k_offset;
    tile->n_offset = n_offset;
    tile->valid_k = valid_k;
    tile->valid_n = valid_n;
    
    if(k_tile_idx == 0)
    {
        tile->is_first_k = 1;
    }else
    {
        tile->is_first_k = 0;
    }

    if(k_tile_idx == num_k_tiles - 1)
    {
        tile->is_last_k = 1;
    }else
    {
        tile->is_last_k = 0;
    }

    if(k_tile_idx != prev_k_tile || n_tile_idx != prev_n_tile)
    {
        tile->reload_weights = 1;
    }else
    {
        tile->reload_weights = 0;
    }

    for(int r = 0; r < valid_k; r++)
    {
        tile->activations[r] = desc->activations[m_idx * desc->K + (k_offset + r)];
    }

    for(int r = 0; r < valid_k; r++)
    {
        int k = k_offset + r;
        for(int c = 0; c < valid_n; c++)
        {
            int n = n_offset + c;
            if(desc->weight_layout == WEIGHT_LAYOUT_NK)
            {
                tile->weights[r * COLS + c] = desc->weights[n * desc->K + k];
            }else
            {
                tile->weights[r * COLS + c] = desc->weights[k * desc->N + n];
            }
        }
    }
}

TilePlan *tiling_plan_create(const LayerDescriptor *desc)
{
    if(!validate_layer_descriptor(desc))
    {
        return NULL;
    }

    if(desc->type == LAYER_RMSNORM && desc->N > COLS)
    {
        fprintf(stderr, "Error: LAYER_RMSNORM requires N (%d) <= COLS (%d).\n", desc->N, COLS);
        return NULL;
    }

    int num_k_tiles = (desc->K + ROWS - 1) / ROWS;
    int num_n_tiles = (desc->N + COLS - 1) / COLS;
    size_t total_tiles = (size_t)desc->M * (size_t)num_k_tiles * (size_t)num_n_tiles;

    TilePlan *plan = (TilePlan *)malloc(sizeof(TilePlan));
    if(!plan)
    {
        fprintf(stderr, "Error: Failed to allocate TilePlan.\n");
        return NULL;
    }

    plan->tiles = (Tile *)malloc(total_tiles * sizeof(Tile));
    if(!plan->tiles)
    {
        fprintf(stderr, "Error: Failed to allocate %zu tiles.\n", total_tiles);
        free(plan);
        return NULL;
    }

    plan->M = desc->M;
    plan->K = desc->K;
    plan->N = desc->N;
    plan->num_k_tiles = num_k_tiles;
    plan->num_n_tiles = num_n_tiles;
    plan->total_tiles = total_tiles;

    size_t index = 0;
    int prev_k_tile = -1;
    int prev_n_tile = -1;

    if(num_k_tiles == 1)
    {
        for(int nt = 0; nt < num_n_tiles; nt++)
        {
            for(int m = 0; m < desc->M; m++)
            {
                populate_tile(&plan->tiles[index], desc, m, 0, nt, num_k_tiles, prev_k_tile, prev_n_tile);
                prev_k_tile = 0;
                prev_n_tile = nt;
                index++;
            }
        }
    }else
    {
        for(int m = 0; m < desc->M; m++)
        {
            for(int nt = 0; nt < num_n_tiles; nt++)
            {
                for(int kt = 0; kt < num_k_tiles; kt++)
                {
                    populate_tile(&plan->tiles[index], desc, m, kt, nt, num_k_tiles, prev_k_tile, prev_n_tile);
                    prev_k_tile = kt;
                    prev_n_tile = nt;
                    index++;
                }
            }
        }
    }
    return plan;
}

void tiling_plan_destroy(TilePlan *plan)
{
    if(plan)
    {
        free(plan->tiles);
        free(plan);
    }
}

void tiling_plan_print(const TilePlan *plan)
{
    if(!plan)
    {
        return;
    }

    printf("TilePlan: M = %d, K = %d, N = %d | Hardware = %d x %d  Grid = (k = %d, n = %d) | Total = %zu\n", plan->M, plan->K, plan->N, ROWS, COLS, plan->num_k_tiles, plan->num_n_tiles, plan->total_tiles);

    for(size_t i = 0; i < plan->total_tiles; i++)
    {
        const Tile *t = &plan->tiles[i];
        printf("Tile[%02zu]: m = %d, kt = %d (k = %d..%d), nt = %d (n = %d..%d) | first_k = %d, last_k = %d, reload_w = %d\n", i, t->m_idx, t->k_tile_idx, t->k_offset, t->k_offset + t->valid_k - 1, t->n_tile_idx, t->n_offset, t->n_offset + t->valid_n - 1, t->is_first_k, t->is_last_k, t->reload_weights);
    }
}