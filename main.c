#include <stdint.h>
#include <string.h>
#include <stdio.h>

typedef struct {
    uint16_t pc;
    uint8_t acc : 4;
    uint8_t carry : 1;
    uint8_t reg[16];
    uint16_t stack[3];
    uint8_t sp;
} Intel4004;

void reset(Intel4004 *cpu){
    cpu->pc = 0x00;
    cpu->acc = 0x00;
    cpu->carry = 0x00;

    memset(cpu->reg, 0, sizeof(cpu->reg));
    memset(cpu->stack, 0, sizeof(cpu->stack));
    cpu->sp = 0;
}

uint8_t fetch(Intel4004 *cpu, const uint8_t *rom){
    uint8_t opcode = rom[cpu->pc];
    cpu->pc =(cpu->pc + 1) & 0xFFF;
    return opcode;
}

void execute(Intel4004 *cpu, uint8_t opcode, const uint8_t *rom){
    if((opcode & 0xF0) == 0xD0){
        cpu->acc = opcode & 0x0F;
        return;
    }

    if((opcode & 0xF0) == 0x40){
        uint8_t hi = opcode & 0x0F;
        uint8_t lo = fetch(cpu, rom);
        uint16_t addr = (hi << 8) | lo;
        cpu->pc = addr;
        return;
    }

    switch(opcode){
        case 0xF2:
            uint8_t r = cpu->acc + 1;
            cpu->acc = r & 0xF;
            cpu->carry = r > 0xF;
            break;
        case 0xF1:
            cpu->carry = 0;
            break;
        default:
            break;
    }
}

void step(Intel4004 *cpu, const uint8_t *rom){
    uint8_t opcode = fetch(cpu, rom);
    execute(cpu, opcode, rom);
}

int main(){
    uint8_t rom[] = {
        0x40, 0x04,
        0xD1,
        0xD2,
        0xD7,
        0x00
    };

    Intel4004 cpu;
    reset(&cpu);

    for(size_t i = 0; i < (sizeof(rom) / sizeof(rom[0])); i++){
        step(&cpu, rom);
        printf("ACC: %X | CARRY: %X | PC: %03X\n", cpu.acc, cpu.carry, cpu.pc);
    }

    return 0;
}