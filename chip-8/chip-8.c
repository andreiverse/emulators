#include <assert.h>
#include <corecrt_search.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "chip-8-platform.h"

#define TARGET_FPS 60
#define FRAME_TIME_NS (1000000000ULL / TARGET_FPS)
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

uint8_t randomByte() { return (uint8_t)(rand() & 0xFF); }

struct memory {
  uint8_t data[MEMORY_SIZE];
};

struct chip8 {
  struct memory *mem;
  uint8_t reg[16];
  uint16_t reg_i;
  uint8_t reg_dt; // reg delay timer
  uint8_t reg_st; // reg sound timer

  uint16_t stack[16];

  uint16_t pc;
  uint8_t sp;

  uint32_t video_buffer[64][32];
  uint8_t keyboard[16];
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
  uint16_t instr =
      (inst->mem->data[inst->pc] << 8) | inst->mem->data[inst->pc + 1];

  printf("[pc = %x] executing instr: 0x%x => ", inst->pc, instr);

  uint8_t vx = (instr & 0x0F00) >> 8;
  uint8_t vy = (instr & 0x00F0) >> 4;
  uint8_t xx = instr & 0x00FF;

  if (instr == 0x00E0) {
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
    printf("if reg[%x] == %x: skip\n", vx, xx);
    if (inst->reg[vx] == xx) {
      inst->pc += 2;
    }
  } else if ((instr & 0xF000) == 0x4000) {
    // SNE Vx, xx: skips next instruction if Vx != byte
    printf("if reg[%x] != 0x%x: skip\n", vx, xx);
    if (inst->reg[vx] != xx) {
      inst->pc += 2;
    }
  } else if ((instr & 0xF00F) == 0x5000) {
    // SE, vx, vy: skips next instruction if vx = vy
    printf("if reg[%x] == 0xreg[%x]: skip\n", vx, vy);
    if (inst->reg[vx] == inst->reg[vy]) {
      inst->pc += 2;
    }
  } else if ((instr & 0xF000) == 0x6000) {
    // LD vx, xx: puts xx into vx
    printf("reg[%x] = 0x%x\n", vx, xx);
    inst->reg[vx] = xx;
  } else if ((instr & 0xF000) == 0x7000) {
    // ADD vx, xx: vx += xx
    printf("reg[%x] += 0x%x\n", vx, xx);
    inst->reg[vx] += xx;
  } else if ((instr & 0xF000) == 0x8000) {
    uint8_t op = (instr & 0x000F);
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
      break;
    case 4:
      // ADD vx, vy; vx = vx + vy
      printf("reg[%x] = reg[%x] + reg[%x]\n", vx, vx, vy);
      uint16_t res = inst->reg[vx] + inst->reg[vy];
      inst->reg[0xF] = res > 0xFF;
      inst->reg[vx] = res & 0xFF;
      break;
    case 5:
      // SUB vx, vy
      printf("reg[%x] = reg[%x] - reg[%x]\n", vx, vx, vy);
      inst->reg[0xF] = inst->reg[vx] >= inst->reg[vy];
      inst->reg[vx] -= inst->reg[vy];
      break;
    case 6:
      // SHR vx {, vy} // idk whats vy for
      printf("reg[%x] >> 1\n", vx);
      inst->reg[0xF] = inst->reg[vx] & 1;
      inst->reg[vx] >>= 1;
      break;
    case 7:
      // SUBN vx, vy
      printf("reg[%x] = reg[%x] - reg[%x]\n", vx, vy, vx);
      inst->reg[0xF] = inst->reg[vy] >= inst->reg[vx];
      inst->reg[vx] = inst->reg[vy] - inst->reg[vx];
      break;
    case 0xE:
      // SHL vx {, vy} // idk whats vy for
      printf("reg[%x] << 1\n", vx);
      inst->reg[0xF] = inst->reg[vx] >> 7;
      inst->reg[vx] <<= 1;
      break;
    default:
      break;
    }
  } else if ((instr & 0xF00F) == 0x9000) {
    // SNE vx, vy
    printf("if reg[%x] != 0xreg[%x]: skip\n", vx, vy);
    if (inst->reg[vx] != inst->reg[vy]) {
      inst->pc += 2;
    }
  } else if ((instr & 0xF000) == 0xA000) {
    // LD I, addr = I = addr
    uint16_t addr = instr & 0x0FFF;
    printf("VI = %x\n", addr);
    inst->reg_i = addr;
  } else if ((instr & 0xF000) == 0xB000) {
    // JP V0, addr
    uint16_t addr = instr & 0x0FFF;
    printf("pc = %x + reg[0]\n", addr);
    inst->pc = addr + inst->reg[0];
    inst->pc -= 2;
  } else if ((instr & 0xF000) == 0xC000) {
    // RND Vx, byte
    printf("reg[%x] = randomByte() & 0x%x\n", vx, xx);
    inst->reg[vx] = randomByte() & xx;
  } else if ((instr & 0xF000) == 0xD000) {
    // DRW Vx, Vy, nibble
    int x = inst->reg[vx];
    int y = inst->reg[vy];
    int n = instr & 0x000F;

    printf("drawing @ %x, %x (n=%x)\n", x, y, n);

    inst->reg[0xF] = 0;

    for (int row = 0; row < n; row++) {
      uint8_t sprite_row = inst->mem->data[inst->reg_i + row];
      for (int col = 0; col < 8; col++) {
        int old_pixel = inst->video_buffer[(x + col) % 64][(y + row) % 32];
        int new_pixel = old_pixel;
        if (sprite_row & (0x80 >> col))
          new_pixel ^= 1;

        inst->video_buffer[(x + col) % 64][(y + row) % 32] = new_pixel;

        if (old_pixel == 1 && new_pixel == 0)
          inst->reg[0xF] = 1;
      }
    }
  } else if ((instr & 0xF0FF) == 0xE09E) {
    // SKP Vx, skip if key at vx pressed
    uint8_t x = inst->reg[vx];
    printf("if %x pressed: skip\n", x);
    if (inst->keyboard[x])
      inst->pc += 2;
  } else if ((instr & 0xF0FF) == 0xE0A1) {
    // SKNP Vx, skip if key at vx is not pressed
    uint8_t x = inst->reg[vx];
    printf("if %x not pressed: skip\n", x);
    if (!inst->keyboard[x])
      inst->pc += 2;
  } else if ((instr & 0xF0FF) == 0xF007) {
    // LD Vx, DT
    printf("reg[%x] == dt\n", vx);
    inst->reg[vx] = inst->reg_dt;
  } else if ((instr & 0xF0FF) == 0xF00A) {
    // LD Vx, K: waiting for key press
    printf("reg[%x] = waiting for key\n", vx);
    int key_pressed = -1;
    for (int k = 0; k < 16; k++)
      if (inst->keyboard[k])
        key_pressed = k;
    if (key_pressed != -1)
      inst->reg[vx] = key_pressed;
    else
      inst->pc -= 2;
  } else if ((instr & 0xF0FF) == 0xF015) {
    // LD DT, Vx
    printf("dt = reg[%x]\n", vx);
    inst->reg_dt = inst->reg[vx];
  } else if ((instr & 0xF0FF) == 0xF018) {
    // LD DS, Vx
    printf("st = reg[%x]\n", vx);
    inst->reg_st = inst->reg[vx];
  } else if ((instr & 0xF0FF) == 0xF01E) {
    // ADD I, Vx
    printf("I += reg[%x]\n", vx);
    inst->reg_i += inst->reg[vx];
  } else if ((instr & 0xF0FF) == 0xF029) {
    // LD F, Vx: Set I = location of sprite for digit Vx.
    printf("I = reg[%x] * 5\n", vx);
    inst->reg_i = inst->reg[vx] * 5;
  } else if ((instr & 0xF0FF) == 0xF033) {
    // LD B, Vx
    printf("LD B, Vx(%x)\n", vx);
    inst->mem->data[inst->reg_i] = inst->reg[vx] / 100;
    inst->mem->data[inst->reg_i + 1] = (inst->reg[vx] / 10) % 10;
    inst->mem->data[inst->reg_i + 2] = inst->reg[vx] % 10;
  } else if ((instr & 0xF0FF) == 0xF055) {
    // LD [I], Vx
    printf("mem[I] = reg[0] -> reg[%x]\n", vx);
    for (int i = 0; i <= vx; i++) {
      inst->mem->data[inst->reg_i + i] = inst->reg[i];
    }
  } else if ((instr & 0xF0FF) == 0xF065) {
    // LD Vx, [I]
    printf("reg[0] -> reg[%x] = mem[I]\n", vx);
    for (int i = 0; i <= vx; i++) {
      inst->reg[i] = inst->mem->data[inst->reg_i + i];
    }
  } else {
    printf("error: unknown instruction\n");
    // exit(1);
  }

  inst->pc += 2;
}

void print_memory(struct memory *mem, int address) {
  assert(address < MEMORY_SIZE);

  printf("Mem[0x%x] = 0x%x\n", address, mem->data[address]);
}

int main() {
  srand((unsigned)time(NULL));
  struct memory mem;
  struct chip8 cpu;

  chip8_reset(&cpu);
  init_memory(&mem);

  cpu.mem = &mem;

  FILE *fptr;

  if (fopen_s(&fptr, "flightrunner.ch8", "rb") != 0) {
    printf("Failed to open ROM\n");
    return 1;
  }

  size_t rom_size =
      fread(&cpu.mem->data[0x200], 1, sizeof(cpu.mem->data) - 0x200, fptr);

  fclose(fptr);

  printf("Loaded %zu bytes\n", rom_size);

  init_platform();

  for (;;) {
    if (poll_platform(cpu.keyboard, cpu.video_buffer, FRAME_TIME_NS)) {
      break;
    }
    
    // CPU runs faster than the 60Hz timer. 
    // Usually around 10-15 instructions per frame (600-900Hz).
    for (int i = 0; i < 10; i++) {
        chip8_cycle(&cpu);
    }
    
    // Timers decrement at 60Hz
    if (cpu.reg_dt > 0)
      cpu.reg_dt--;
    if (cpu.reg_st > 0)
      cpu.reg_st--;
  }

  quit_platform();

  return 0;
}