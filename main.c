#include <stdint.h>
#include <string.h>
#include <stdio.h>

typedef struct {
    uint16_t pc;
    uint8_t acc;
    uint8_t carry;
    uint8_t reg[16];
    uint16_t stack[3];
    uint8_t sp;
} Intel4004;

void reset(Intel4004 *cpu){
    memset(cpu, 0, sizeof(*cpu));
}

uint8_t fetch(Intel4004 *cpu, const uint8_t *rom){
    uint8_t byte = rom[cpu->pc];
    cpu->pc =(cpu->pc + 1) & 0xFFF;
    return byte;
}

void step(Intel4004 *cpu, const uint8_t *rom){
    uint8_t op = fetch(cpu, rom);
    uint8_t n = op & 0xF;
    uint8_t sum;

    switch(op >> 4){
        case 0x0: break;
        case 0x4:
            cpu->pc = (n << 8) | fetch(cpu, rom);
            break;
        case 0x5: {
            uint16_t dest = (n << 8) | fetch(cpu, rom);
            cpu->stack[cpu->sp] = cpu->pc;
            cpu->sp = (cpu->sp + 1) % 3;
            cpu->pc = dest;
            break;
        }
        case 0x6:
            cpu->reg[n] = (cpu->reg[n] + 1) & 0xF;
            break;
        case 0x7: {
            uint8_t addr = fetch(cpu, rom);
            cpu->reg[n] = (cpu->reg[n] + 1) & 0xF;
            if(cpu->reg[n] != 0){
                cpu->pc = (cpu->pc & 0xF00) | addr;
            }
            break;
        }
        case 0x8:
            sum = cpu->acc + cpu->reg[n] + cpu->carry;
            cpu->acc = sum & 0xF;
            cpu->carry = sum > 0xF;
            break;
        case 0x9:
            sum = cpu->acc + ((~cpu->reg[n]) & 0xF) + (cpu->carry ? 0 : 1);
            cpu->acc = sum & 0xF;
            cpu->carry = sum > 0xF;
            break;
        case 0xA:
            cpu->acc = cpu->reg[n];
            break;
        case 0xB: {
            uint8_t tmp = cpu->acc;
            cpu->acc = cpu->reg[n];
            cpu->reg[n] = tmp;
            break;
        }
        case 0xC:
            cpu->sp = (cpu->sp + 2) % 3;
            cpu->pc = cpu->stack[cpu->sp];
            cpu->acc = n;
            break;
        case 0xD:
            cpu->acc = n;
            break;
        case 0xF:
            switch(op){
                case 0xF0:
                    cpu->acc = 0;
                    cpu->carry = 0;
                    break;
                case 0xF1:
                    cpu->carry = 0;
                    break;
                case 0xF2:
                    sum = cpu->acc + 1;
                    cpu->acc = sum & 0xF;
                    cpu->carry = sum > 0xF;
                    break;
                case 0xF3:
                    cpu->carry = !cpu->carry;
                    break;
                case 0xF4:
                    cpu->acc = (~cpu->acc) & 0xF;
                    break;
                case 0xFA:
                    cpu->carry = 1;
                    break;
            }
            break;
    }
}

static uint8_t get_pair(Intel4004 *cpu, uint8_t p){
    return (cpu->reg[2*p] << 4 | cpu->reg[2*p + 1]);
}

static void set_pair(Intel4004 *cpu, uint8_t p, uint8_t v){
    cpu->reg[2*p] = (v >> 4) & 0xF;
    cpu->reg[2*p + 1] = v & 0x0F;
}

int main(){
    uint8_t rom[4096] = {
        0xD5,
        0xB0,
        0xD3,
        0x80,
        0x50, 0x0A,
        0xF2,
        0x40, 0x0C,
        0x00,
        0xF4,
        0xC2,
        0x00
    };

    Intel4004 cpu;
    reset(&cpu);

    for(size_t i = 0; i < 10; i++){
        step(&cpu, rom);
        printf("ACC: %X | CARRY: %X | PC: %03X | R0: %X\n", cpu.acc, cpu.carry, cpu.pc, cpu.reg[0]);
    }

    return 0;
}