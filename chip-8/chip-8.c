#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MEMORY_SIZE 4096

const uint8_t fontset[] = {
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
  struct memory *mem;
  uint16_t reg[16];
  uint16_t reg_i;
  uint8_t reg_dt; // reg delay timer
  uint8_t reg_st; // reg sound timer

  uint16_t stack[16];

  uint16_t pc;
  uint8_t sp;

  uint32_t video_buffer[64 * 32];
};

void init_memory(struct memory *mem) {
  memset(mem->data, 0, MEMORY_SIZE);
  memcpy_s(mem->data, sizeof(fontset), fontset, sizeof(fontset));
}

void chip8_reset(struct chip8 *inst) {
  // reset registers
  memset(inst->reg, 0, sizeof(inst->reg));
  inst->reg_i = 0;
  inst->reg_dt = 0;
  inst->reg_st = 0;

  // reset stack
  memset(inst->stack, 0, sizeof(inst->stack));

  // reset video_buffer
  memset(inst->video_buffer, 0, sizeof(inst->video_buffer));

  // reset pc
  inst->pc = 0x200;
  inst->sp = 0;
}

void chip8_cycle(struct chip8 *inst) {
  int16_t instr =
      (inst->mem->data[inst->pc] << 8) + inst->mem->data[inst->pc + 1];

  printf("executing instr: 0x%x => ", instr);

  if (instr == 0x10e0) {
    // clear screen
    printf("clearing screen\n");
    memset(inst->video_buffer, 0, sizeof(inst->video_buffer));
  } else if (instr == 0x00EE) {
    // return
    if (inst->sp == 0)
      exit(1);
    inst->pc = inst->stack[--inst->sp];
    printf("ret (%x)\n", inst->pc);
  } else if ((instr & 0xF000) == 0x1000) {
    // 0x1nnn -> sets pc to nnn
    inst->pc = instr & ~0x1000;
    printf("pc = 0x%x\n", inst->pc);
    inst->pc -= 2;
  } else if ((instr & 0xF000) == 0x2000) {
    // 0x2nnn -> call nnn
    inst->stack[inst->sp++] = inst->pc;
    inst->pc = instr & ~0x2000;
    printf("call 0x%x\n", inst->pc);
    inst->pc -= 2;
  } else if ((instr & 0xF000) == 0x3000) {
    // SE Vx, xx: skips next instruction if Vx == byte
    uint8_t vx = (instr & 0x0F00) >> 8;
    uint8_t xx = instr & 0x00FF;
    printf("if reg[%x] == %x: skip\n", vx, xx);
    if (inst->reg[vx] == xx) {
      inst->pc += 2;
    }
  } else if ((instr & 0xF000) == 0x4000) {
    // SNE Vx, xx: skips next instruction if Vx != byte
    uint8_t vx = (instr & 0x0F00) >> 8;
    uint8_t xx = instr & 0x00FF;
    printf("if reg[%x] != 0x%x: skip\n", vx, xx);
    if (inst->reg[vx] != xx) {
      inst->pc += 2;
    }
  } else if ((instr & 0xF000) == 0x5000) {
    // SE, vx, vy: skips next instruction if vx = vy
    uint8_t vx = (instr & 0x0F00) >> 8;
    uint8_t vy = (instr & 0x00F0) >> 4;
    printf("if reg[%x] == 0xreg[%x]: skip\n", vx, vy);
    if (inst->reg[vx] == inst->reg[vy]) {
      inst->pc += 2;
    }
  } else if ((instr & 0xF000) == 0x6000) {
    // LD vx, xx: puts xx into vx
    uint8_t vx = (instr & 0x0F00) >> 8;
    uint8_t xx = instr & 0x00FF;
    printf("reg[%x] = 0x%x\n", vx, xx);
    inst->reg[vx] = xx;
  } else if ((instr & 0xF000) == 0x7000) {
    // ADD vx, xx: vx += xx
    uint8_t vx = (instr & 0x0F00) >> 8;
    uint8_t xx = instr & 0x00FF;
    printf("reg[%x] += 0x%x\n", vx, xx);
    inst->reg[vx] += xx;
  } else if ((instr & 0xF000) == 0x8000) {
    uint8_t op = (instr & 0x000F);
    uint8_t vx = (instr & 0x0F00) >> 8;
    uint8_t vy = (instr & 0x00F0) >> 4;
    switch (op) {
    case 0:
      // LD vx, vy: vx = vy
      inst->reg[vx] = inst->reg[vy];
      printf("reg[%x] = reg[%x]\n", vx, vy);
      break;
    case 1:
      // OR vx, vy; vx = vx | vy
      printf("reg[%x] = reg[%x] | reg[%x]\n", vx, vx, vy);
      inst->reg[vx] |= inst->reg[vy];
      break;
    case 2:
      // AND vx, vy; vx = vx & vy
      printf("reg[%x] = reg[%x] & reg[%x]\n", vx, vx, vy);
      inst->reg[vx] &= inst->reg[vy];
      break;
    case 3:
      // XOR vx, vy; vx = vx ^ vy
      printf("reg[%x] = reg[%x] ^ reg[%x]\n", vx, vx, vy);
      inst->reg[vx] ^= inst->reg[vy];
    case 4:
      // ADD vx, vy; vx = vx + vy
      printf("reg[%x] = reg[%x] + reg[%x]\n", vx, vx, vy);
      uint16_t res = inst->reg[vx] + inst->reg[vy];
      inst->reg[0xF] = res > 0xFF;
      inst->reg[vx] = res & 0xFF;
    case 5:
      // SUB vx, vy
      printf("reg[%x] = reg[%x] - reg[%x]\n", vx, vx, vy);
      inst->reg[0xF] = inst->reg[vx] > inst->reg[vy];
      inst->reg[vx] -= inst->reg[vy];
    case 6:
      // SHR vx {, vy} // idk whats vy for
      printf("reg[%x] >> 1\n", vx);
      inst->reg[0xF] = inst->reg[vx] & 1;
      inst->reg[vx] >>= 1;
    case 7:
      // SUB vx, vy
      printf("reg[%x] = reg[%x] - reg[%x]\n", vx, vy, vx);
      inst->reg[0xF] = inst->reg[vy] > inst->reg[vx];
      inst->reg[vx] = inst->reg[vy] - inst->reg[vx];
    case 0xE:
      // SHL vx {, vy} // idk whats vy for
      printf("reg[%x] << 1\n", vx);
      inst->reg[0xF] = inst->reg[vx] >> 7;
      inst->reg[vx] <<= 1;
    default:
      break;
    }
  } else if ((instr & 0xF00F) == 0x9000) {
    uint8_t vx = (instr & 0x0F00) >> 8;
    uint8_t vy = (instr & 0x00F0) >> 4;
    printf("if reg[%x] != 0xreg[%x]: skip\n", vx, vy);
    if (inst->reg[vx] != inst->reg[vy]) {
      inst->pc += 2;
    }
  }

  inst->pc += 2;

  if (inst->reg_dt > 0)
    inst->reg_dt--;
  if (inst->reg_st > 0)
    inst->reg_st--;
}

void print_memory(struct memory *mem, int address) {
  assert(address < MEMORY_SIZE);

  printf("Mem[0x%x] = 0x%x\n", address, mem->data[address]);
}

int main() {
  struct memory mem;
  struct chip8 cpu;

  chip8_reset(&cpu);
  init_memory(&mem);

  cpu.mem = &mem;

  mem.data[0x200] = 0x60;
  mem.data[0x201] = 0x41; // set v0 to 0x41;

  mem.data[0x202] = 0x10;
  mem.data[0x203] = 0xE0; // clear screen
  mem.data[0x204] = 0x00;
  mem.data[0x205] = 0xEE; // ret

  for (int i = 0; i < 10; i++) {
    chip8_cycle(&cpu);
  }

  return 0;
}