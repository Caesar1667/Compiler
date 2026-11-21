#ifndef DESCRIPTOR_H
#define DESCRIPTOR_H

#include <stdint.h>

typedef enum 
{
    LAYER_MATMUL = 0,
    LAYER_CNN_RELU,
    LAYER_RMSNORM,
    LAYER_SSM_BLOCK,
    LAYER_ROPE_BLOCK,
    LAYER_SWIGLU_BLOCK
} LayerType;

typedef enum
{
    APPROX_EXACT = 0,
    APPROX_ETA_II = 1
} ApproxMode;

typedef enum
{
    WEIGHT_LAYOUT_NK = 0,
    WEIGHT_LAYOUT_KN = 1
} WeightLayout;

typedef struct 
{
    LayerType type;

    int K, M, N;
    WeightLayout weight_layout;
    ApproxMode approx_mode;

    int rescale_shift, quant_scale, quant_shift, quant_zero_point;

    int rope_position, reset_ssm_state;

    const int16_t *ssm_Abar;
    const int16_t *ssm_Bbar;
    const int16_t *ssm_C;
    const int16_t *ssm_D;

    const int16_t *norm_mean;
    const int16_t *norm_inv_std;
    const int16_t *norm_gamma;
    const int16_t *norm_beta;

    const int8_t *activations;
    const int8_t *weights;
} LayerDescriptor;

int validate_layer_descriptor(const LayerDescriptor *desc);

#endif