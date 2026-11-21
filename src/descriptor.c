#include <stdio.h>
#include "descriptor.h"
#include "opcodes.h"

int validate_layer_descriptor(const LayerDescriptor *desc)
{
    if(desc == NULL)
    {
        fprintf(stderr, "Error: Descriptor pointer is NULL.\n");
        return 0;
    }

    if(desc->K <= 0 || desc->M <= 0 || desc->N <= 0)
    {
        fprintf(stderr, "Error: Invalid layer dimensions (K = %d, M = %d, N = %d). Must be > 0.\n", desc->K, desc->M, desc->N);
        return 0;
    }

    if(desc->weight_layout != WEIGHT_LAYOUT_NK && desc->weight_layout != WEIGHT_LAYOUT_KN)
    {
        fprintf(stderr, "Error: Invalid weight layout (%d).\n", (int)desc->weight_layout);
        return 0;
    }

    if(desc->rescale_shift < 0 || desc->rescale_shift > 31)
    {
        fprintf(stderr, "Error: Rescale shift (%d) out of range [0, 31].\n", desc->rescale_shift);
        return 0;
    }

    if(desc->weights == NULL)
    {
        fprintf(stderr, "Error: Weight buffer pointer is NULL.\n");
        return 0;
    }

    if(desc->activations == NULL)
    {
        fprintf(stderr, "Error: Activations buffer pointer is NULL.\n");
        return 0;
    }

    if(desc->type == LAYER_SSM_BLOCK)
    {
        if(!desc->ssm_Abar || !desc->ssm_Bbar || !desc->ssm_C || !desc->ssm_D)
        {
            fprintf(stderr, "Error: SSM layer requires all 4 coefficient buffers (Abar, Bbar, C, D).\n");
            return 0;
        }
    }

    if(desc->type == LAYER_ROPE_BLOCK)
    {
        if(desc->rope_position < 0 || desc->rope_position >= N_POS)
        {
            fprintf(stderr, "Error: RoPE position (%d) out of bounds [0, 31].\n", desc->rope_position);
            return 0;
        }
    }

    return 1;
}
