#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "descriptor.h"
#include "tiling.h"

static int verify_plan_against_reference(const LayerDescriptor *desc, const TilePlan *plan)
{
    int32_t *ref = (int32_t *)calloc((size_t)(desc->M * desc->N), sizeof(int32_t));
    int32_t *out = (int32_t *)calloc((size_t)(desc->M * desc->N), sizeof(int32_t));
    if(!ref || !out)
    {
        free(ref);
        free(out);
        return 0;
    }

    for(int m = 0; m < desc->M; m++)
    {
        for(int n = 0; n < desc->N; n++)
        {
            int32_t sum = 0;
            for(int k = 0; k < desc->K; k++)
            {
                int8_t act = desc->activations[m * desc->K + k];
                int8_t weight = (desc->weight_layout == WEIGHT_LAYOUT_NK) ? desc->weights[n * desc->K + k] : desc->weights[k * desc->N + n];
                sum += (int32_t)act * (int32_t)weight;
            }
            ref[m * desc->N + n] = sum;
        }
    }

    int8_t hw_weights[ROWS * COLS] = {0};
    int32_t hw_acc[COLS] = {0};

    for(size_t i = 0; i < plan->total_tiles; i++)
    {
        const Tile *t = &plan->tiles[i];
        if(t->reload_weights)
        {
            memcpy(hw_weights, t->weights, sizeof(hw_weights));
        }
        if(t->is_first_k)
        {
            memset(hw_acc, 0, sizeof(hw_acc));
        }

        for(int c = 0; c < COLS; c++)
        {
            for(int r = 0; r < ROWS; r++)
            {
                hw_acc[c] += (int32_t)t->activations[r] * (int32_t)hw_weights[r * COLS + c];
            }
        }
        
        if(t->is_last_k)
        {
            for(int c = 0; c < t->valid_n; c++)
            {
                out[t->m_idx * desc->N + (t->n_offset + c)] = hw_acc[c];
            }
        }
    }

    int pass = 1;
    for(int m = 0; m < desc->M; m++)
    {
        for(int n = 0; n < desc->N; n++)
        {
            int index = m * desc->N + n;
            if(ref[index] != out[index])
            {
                fprintf(stderr, "MISMATCH at (m = %d, n = %d): expected %d, got %d\n", m, n, ref[index], out[index]);
                pass = 0;
            }
        }
    }

    free(ref);
    free(out);
    return pass;
}

int main(void)
{
    printf("=== Tiling Engine Test (Hardware %dx%d) ===\n\n", ROWS, COLS);

    /* Test 1: Multi-tile uneven PyTorch [N, K] matmul (K > ROWS, N > COLS) */
    {
        int M = 2, K = ROWS + 3, N = COLS + 2;
        int8_t *acts = (int8_t *)malloc((size_t)(M * K));
        int8_t *weights = (int8_t *)malloc((size_t)(N * K));

        for(int i = 0; i < M * K; i++) acts[i] = (int8_t)((i % 7) - 3);
        for(int i = 0; i < N * K; i++) weights[i] = (int8_t)((i % 5) - 2);

        LayerDescriptor desc = {
            .type = LAYER_MATMUL,
            .M = M, .K = K, .N = N,
            .weight_layout = WEIGHT_LAYOUT_NK,
            .approx_mode = APPROX_EXACT,
            .rescale_shift = 0,
            .activations = acts,
            .weights = weights
        };

        TilePlan *plan = tiling_plan_create(&desc);
        if(!plan)
        {
            fprintf(stderr, "Test 1 FAILED: plan creation returned NULL.\n");
            free(acts);
            free(weights);
            return 1;
        }
        tiling_plan_print(plan);

        if(!verify_plan_against_reference(&desc, plan))
        {
            fprintf(stderr, "Test 1 FAILED: tiled output did not match reference.\n");
            tiling_plan_destroy(plan);
            free(acts);
            free(weights);
            return 1;
        }
        printf("-> Test 1 PASS (Multi-tile PyTorch [N, K] matmul exact match)\n\n");

        tiling_plan_destroy(plan);
        free(acts);
        free(weights);
    }

    /* Test 2: Single K-tile weight reuse across M > 1 */
    {
        int M = 3, K = ROWS, N = COLS + 1;
        int8_t *acts = (int8_t *)malloc((size_t)(M * K));
        int8_t *weights = (int8_t *)malloc((size_t)(N * K));

        for(int i = 0; i < M * K; i++) acts[i] = (int8_t)((i % 9) - 4);
        for(int i = 0; i < N * K; i++) weights[i] = (int8_t)((i % 3) - 1);

        LayerDescriptor desc = {
            .type = LAYER_CNN_RELU,
            .M = M, .K = K, .N = N,
            .weight_layout = WEIGHT_LAYOUT_NK,
            .approx_mode = APPROX_EXACT,
            .rescale_shift = 0,
            .activations = acts,
            .weights = weights
        };

        TilePlan *plan = tiling_plan_create(&desc);
        if(!plan)
        {
            fprintf(stderr, "Test 2 FAILED: plan creation returned NULL.\n");
            free(acts);
            free(weights);
            return 1;
        }
        tiling_plan_print(plan);

        int reloads = 0;
        for(size_t i = 0; i < plan->total_tiles; i++)
        {
            reloads += plan->tiles[i].reload_weights;
        }

        if(reloads != plan->num_n_tiles || !verify_plan_against_reference(&desc, plan))
        {
            fprintf(stderr, "Test 2 FAILED (reloads=%d, expected=%d).\n", reloads, plan->num_n_tiles);
            tiling_plan_destroy(plan);
            free(acts);
            free(weights);
            return 1;
        }
        printf("-> Test 2 PASS (Weight reuse verified: %d loads for %zu tiles)\n\n",
               reloads, plan->total_tiles);

        tiling_plan_destroy(plan);
        free(acts);
        free(weights);
    }

    /* Test 3: Safety check — LAYER_RMSNORM with N > COLS must be rejected */
    {
        int8_t dummy[64] = {0};
        LayerDescriptor desc = {
            .type = LAYER_RMSNORM,
            .M = 1, .K = ROWS, .N = COLS + 1,
            .weight_layout = WEIGHT_LAYOUT_NK,
            .approx_mode = APPROX_EXACT,
            .rescale_shift = 0,
            .activations = dummy,
            .weights = dummy
        };

        printf("Test 3 (expecting error message below):\n");
        TilePlan *plan = tiling_plan_create(&desc);
        if(plan != NULL)
        {
            fprintf(stderr, "Test 3 FAILED: expected NULL for RMSNORM with N > COLS.\n");
            tiling_plan_destroy(plan);
            return 1;
        }
        printf("-> Test 3 PASS (Safely rejected RMSNORM with N > COLS)\n\n");
    }

    printf("ALL TILING TESTS PASSED.\n");
    return 0;
}