#include <stdio.h>
#include <stdlib.h>
#include "emit.h"
#include "encoder.h"
#include "opcodes.h"

InstructionStream *emit_stream_create(size_t initial_capacity)
{
    if(initial_capacity == 0)
    {
        initial_capacity = 256;
    }

    InstructionStream *stream = (InstructionStream *)malloc(sizeof(InstructionStream));
    if(!stream)
    {
        return NULL;
    }

    stream->words = (uint32_t *)malloc(initial_capacity * sizeof(uint32_t));
    if(!stream->words)
    {
        free(stream);
        return NULL;
    }

    stream->count = 0;
    stream->capacity = initial_capacity;
    return stream;
}

void emit_stream_destroy(InstructionStream *stream)
{
    if(stream)
    {
        if(stream->words)
        {
            free(stream->words);
        }
        free(stream);
    }
}

void emit_stream_reset(InstructionStream *stream)
{
    if(stream)
    {
        stream->count = 0;
    }
}

int emit_word(InstructionStream *stream, uint32_t word)
{
    if(!stream)
    {
        return 0;
    }

    if(stream->count >= stream->capacity)
    {
        size_t new_cap = stream->capacity * 2;
        uint32_t *reallocated = (uint32_t *)realloc(stream->words, new_cap * sizeof(uint32_t));
        if(!reallocated)
        {
            return 0;
        }

        stream->words = reallocated;
        stream->capacity = new_cap;
    }

    stream->words[stream->count++] = word;
    return 1;
}

int emit_load_weight(InstructionStream *stream, int row, int col, int8_t weight)
{
    return emit_word(stream, encode_load_weight(row, col, (int)weight));
}

int emit_load_act(InstructionStream *stream, int row, int8_t value)
{
    return emit_word(stream, encode_load_act(row, (int)value));
}

int emit_run(InstructionStream *stream, int clear_acc)
{
    return emit_word(stream, encode_run(clear_acc));
}

int emit_read_results(InstructionStream *stream)
{
    return emit_word(stream, encode_read_results());
}

int emit_set_mode(InstructionStream *stream, int approx_mode)
{
    return emit_word(stream, encode_set_mode(approx_mode));
}

int emit_load_instr(InstructionStream *stream, int address, int opcode, int dst_reg, int src_reg, int src2_reg, int unit_id)
{
    return emit_word(stream, encode_load_instr(address, opcode, dst_reg, src_reg, src2_reg, unit_id));
}

int emit_run_program(InstructionStream *stream, int prog_len)
{
    return emit_word(stream, encode_run_program(prog_len));
}

int emit_set_rescale(InstructionStream *stream, int shift)
{
    return emit_word(stream, encode_set_rescale(shift));
}

int emit_load_ssm_coef(InstructionStream *stream, int coef_selector, int channel, int16_t coefficient)
{
    return emit_word(stream, encode_load_ssm_coef(coef_selector, channel, (int)coefficient));
}

int emit_clear_ssm_state(InstructionStream *stream)
{
    return emit_word(stream, encode_clear_ssm_state());
}

int emit_set_rope_pos(InstructionStream *stream, int position)
{
    return emit_word(stream, encode_set_rope_pos(position));
}

int emit_load_bn_param(InstructionStream *stream, int param_selector, int channel, int16_t param)
{
    return emit_word(stream, encode_load_bn_param(param_selector, channel, (int)param));
}

int emit_set_quant_params(InstructionStream *stream, int scale, int shift, int zero_point)
{
    return emit_word(stream, encode_set_quant_params(scale, shift, zero_point));
}

int emit_load_weight_burst(InstructionStream *stream, int address, int8_t weight)
{
    return emit_word(stream, encode_load_weight_burst(address, (int)weight));
}

int emit_flush_weights(InstructionStream *stream)
{
    return emit_word(stream, encode_flush_weights());
}

int emit_write_binary(const InstructionStream *stream, const char *filepath)
{
    if(!stream || !filepath)
    {
        return 0;
    }

    FILE *fp = fopen(filepath, "wb");
    if(!fp)
    {
        return 0;
    }

    for(size_t i = 0; i < stream->count; i++)
    {
        uint32_t value = stream->words[i];
        uint8_t bytes[4];
        bytes[0] = (uint8_t)((value >> 24) & 0xFF);
        bytes[1] = (uint8_t)((value >> 16) & 0xFF);
        bytes[2] = (uint8_t)((value >> 8) & 0xFF);
        bytes[3] = (uint8_t)(value & 0xFF);
        if(fwrite(bytes, 1, 4, fp) != 4)
        {
            fclose(fp);
            return 0;
        }
    }
    fclose(fp);
    return 1;
}