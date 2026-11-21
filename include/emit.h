#ifndef EMIT_H
#define EMIT_H

#include <stdint.h>
#include <stddef.h>

typedef struct 
{
    uint32_t *words;
    size_t count, capacity;
} InstructionStream;

InstructionStream *emit_stream_create(size_t initial_capacity);
void emit_stream_destroy(InstructionStream *stream);
void emit_stream_reset(InstructionStream *stream);

int emit_word(InstructionStream *stream, uint32_t word);
int emit_load_weight(InstructionStream *stream, int row, int col, int8_t weight);
int emit_load_act(InstructionStream *stream, int row, int8_t value);
int emit_run(InstructionStream *stream, int clear_acc);
int emit_read_results(InstructionStream *stream);
int emit_set_mode(InstructionStream *stream, int approx_mode);
int emit_load_instr(InstructionStream *stream, int address, int opcode, int dst_reg, int src_reg, int src2_reg, int unit_id);
int emit_run_program(InstructionStream *stream, int prog_len);
int emit_set_rescale(InstructionStream *stream, int shift);
int emit_load_ssm_rescale(InstructionStream *stream, int coef_selector, int channel, int16_t coefficient);
int emit_clear_ssm_state(InstructionStream *stream);
int emit_set_rope_pos(InstructionStream *stream, int position);
int emit_load_bn_params(InstructionStream *stream, int param_selector, int channel, int16_t param);
int emit_set_quant_params(InstructionStream *stream, int scale, int shift, int zero_point);
int emit_load_weight_burst(InstructionStream *stream, int address, int8_t weight);
int emit_flush_weights(InstructionStream *stream);
int emit_write_binary(const InstructionStream *stream, const char *filepath);

#endif