#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MEMORY_SIZE 4096

const unsigned int FONTSET_SIZE = 80;

const uint8_t fontset[FONTSET_SIZE] =
{
	0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
	0x20, 0x60, 0x20, 0x20, 0x70, // 1
	0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
	0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
	0x90, 0x90, 0xF0, 0x10, 0x10, // 4
	0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
	0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
	0xF0, 0x10, 0x20, 0x40, 0x40, // 7
	0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
	0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
	0xF0, 0x90, 0xF0, 0x90, 0x90, // A
	0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
	0xF0, 0x80, 0x80, 0x80, 0xF0, // C
	0xE0, 0x90, 0x90, 0x90, 0xE0, // D
	0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
	0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};

struct memory {
    uint8_t data[MEMORY_SIZE];
};

struct chip8 {
    uint16_t reg[16];
    uint16_t reg_i;
    uint8_t reg_dt; // reg delay timer
    uint8_t reg_st; // reg sound timer

    uint16_t stack[16];

    uint16_t pc;
    uint8_t sp;

    uint32_t video_buffer[64 * 32];
};

void init_memory(struct memory* mem) {
    memset(mem->data, 0, MEMORY_SIZE);
    memcpy_s(mem->data, FONTSET_SIZE, fontset, FONTSET_SIZE);
}

void reset_chip8(struct chip8* inst) {
    // reset registers
    for (int i = 0; i < 16; i++) inst->reg[i] = 0x00;
    inst->reg_i = 0; inst->reg_dt = 0; inst->reg_st = 0;

    // reset stack
    for (int i = 0; i < 16; i++) inst->stack[i] = 0x00;

    // reset video_buffer
    for (int i = 0; i < 64*32; i++) inst->video_buffer[i] = 0x00;

    // reset pc
    inst->pc = 0x200;
    inst->sp = 0;
}

void print_memory(struct memory* mem, int address) {
    assert(address < MEMORY_SIZE);

    printf("Mem[0x%x] = 0x%x\n", address, mem->data[address]);
}

int main() {
    struct memory mem;
    struct chip8 cpu;
    
    reset_chip8(&cpu);
    init_memory(&mem);

    

    return 0;
}