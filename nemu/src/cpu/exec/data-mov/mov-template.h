#define instr mov

// 确保正确包含必要的头文件
#include "cpu/exec/template-start.h"

// 通用的MOV指令执行逻辑
static void do_execute() {
    // 使用OPERAND_W宏根据操作数类型和宽度正确写入数据
    OPERAND_W(op_dest, op_src->val);
    // 打印汇编指令
    print_asm_template2();
}

// 生成不同操作数组合的helper函数
make_instr_helper(i2r)   // 立即数到寄存器
make_instr_helper(i2rm)  // 立即数到寄存器/内存
make_instr_helper(r2rm)  // 寄存器到寄存器/内存
make_instr_helper(rm2r)  // 寄存器/内存到寄存器

// 特殊情况：累加器到内存偏移
make_helper(concat(mov_a2moffs_, SUFFIX)) {
    swaddr_t addr = instr_fetch(eip + 1, 4);
    // 使用MEM_W根据当前DATA_BYTE宽度写入数据
    MEM_W(addr, REG(R_EAX));

    print_asm("mov" str(SUFFIX) " %%%s,0x%x", REG_NAME(R_EAX), addr);
    return 5;
}

// 特殊情况：内存偏移到累加器
make_helper(concat(mov_moffs2a_, SUFFIX)) {
    swaddr_t addr = instr_fetch(eip + 1, 4);
    // 使用MEM_R根据当前DATA_BYTE宽度读取数据
    REG(R_EAX) = MEM_R(addr);

    print_asm("mov" str(SUFFIX) " 0x%x,%%%s", addr, REG_NAME(R_EAX));
    return 5;
}

#include "cpu/exec/template-end.h"
