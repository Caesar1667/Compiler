#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "descriptor.h"
#include "emit.h"
#include "opcodes.h"


int main(void)
{
    printf("==========================================\n");
    printf("   Testing Layer Descriptor & Emitter     \n");
    printf("==========================================\n\n");

    int8_t dummy_weights[4 * 4] = 
    {
        1, 0, 0, 0,
        0, 2, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1
    };

    int8_t dummy_acts[4] = {10, 20, 30, 40};

    LayerDescriptor desc = 
    {
        .type               = LAYER_CNN_RELU,
        .M                  = 1,
        .K                  = 4,
        .N                  = 4,
        .approx_mode        = APPROX_EXACT,
        .rescale_shift      = 0,
        .quant_scale        = 256,
        .quant_shift        = 8,
        .quant_zero_point   = 0,
        .weights            = dummy_weights,
        .activations        = dummy_acts
    };

    printf("[1] Validating Layer Descriptor...\n");
    if(!validate_layer_descriptor(&desc))
    {
        fprintf(stderr, "FAILED: Descriptor validation failed!\n");
        return 1;
    }

    printf("    -> PASS: Descriptor is valid.\n\n");
    printf("[2] Emitting Instructions to Stream Buffer...\n");
    InstructionStream *stream = emit_stream_create(64);
    if(!stream)
    {
        fprintf(stderr, "FAILED: Memory allocation for InstructionStream failed!\n");
        return 1;
    }

    emit_set_mode(stream, desc.approx_mode);
    emit_set_rescale(stream, desc.rescale_shift);

    for(int i = 0; i < (desc.K * desc.N); i++)
    {
        emit_load_weight_burst(stream, i, desc.weights[i]);
    }

    emit_flush_weights(stream);

    for(int r = 0; r < desc.K; r++)
    {
        emit_load_act(stream, r, desc.activations[r]);
    }

    emit_run(stream, 1);

    emit_load_instr(stream, 0, PIPE_COMPUTE, 6, 7, 0, UNIT_RELU);
    emit_load_instr(stream, 1, PIPE_HALT, 0, 0, 0, 0);
    emit_run_program(stream, 2);

    emit_read_results(stream);

    printf("    -> PASS: Emitted %zu words (%zu bytes).\n\n", stream->count, stream-> count * 4);

    printf("[3] Disassembling Emitted Words:\n");
    for(size_t i = 0; i < stream->count; i++)
    {
        uint32_t w = stream->words[i];
        uint8_t op = (w >> 28) & 0xF;
        printf("    [%02zu] 0x%08X  (Opcode 0x%X)\n", i, w, op);
    }
    printf("\n");

    const char *out_bin = "layer_test.bin";
    printf("[4] Serializing to '%s'...\n", out_bin);
    if(!emit_write_binary(stream, out_bin))
    {
        fprintf(stderr, "FAILED: Could not write binary file!\n");
        emit_stream_destroy(stream);
        return 1;
    }
    printf("    -> PASS: File successfully written.\n\n");

    emit_stream_destroy(stream);
    printf("==========================================\n");
    printf("   ALL TESTS PASSED SUCCESSFULLY!         \n");
    printf("==========================================\n");
    return 0;
}