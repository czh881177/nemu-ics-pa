#include "cpu/exec/template-start.h"

#define instr movs

make_helper(concat(movs_, SUFFIX)) {
    // 从ESI指向的内存读取数据，写入EDI指向的内存
    MEM_W(cpu.edi, MEM_R(cpu.esi));
    
    // 根据方向标志DF调整ESI和EDI
    // 如果DF=1，地址减少DATA_BYTE；如果DF=0，地址增加DATA_BYTE
    cpu.esi += (cpu.eflags.DF ? -DATA_BYTE : DATA_BYTE);
    cpu.edi += (cpu.eflags.DF ? -DATA_BYTE : DATA_BYTE);

    print_asm("movs" str(SUFFIX) " %%ds:(%%esi),%%es:(%%edi)");
    return 1;
}

#include "cpu/exec/template-end.h"
