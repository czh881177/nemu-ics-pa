#include "cpu/exec/template-start.h"

#define instr movsx

#if DATA_BYTE == 2 || DATA_BYTE == 4
make_helper(concat(movzb_, SUFFIX)) {
    int len = decode_rm2r_b(eip + 1);
    uint32_t src_val = (uint32_t)(uint8_t)OP_R(op_src);
    OP_W(op_dest, src_val);

    print_asm("movzb%s %s,%%%s", str(SUFFIX), op_src->str, REG_NAME(op_dest->reg));
    return len + 1;
}

make_helper(concat(movsb_, SUFFIX)) {
    int len = decode_rm2r_b(eip + 1);
    // 符号扩展：读取8位源操作数，作为有符号数扩展到目标宽度
    uint32_t src_val = (uint32_t)(int8_t)OP_R(op_src);
    OP_W(op_dest, src_val);

    print_asm("movsb%s %s,%%%s", str(SUFFIX), op_src->str, REG_NAME(op_dest->reg));
    return len + 1;
}
#endif

#if DATA_BYTE == 4
make_helper(concat(movzw_, SUFFIX)) {
    int len = decode_rm2r_w(eip + 1);
    // 零扩展：读取16位源操作数，写入到32位目标寄存器（保持零扩展）
    uint32_t src_val = (uint32_t)(uint16_t)OP_R(op_src);
    OP_W(op_dest, src_val);

    print_asm("movzw%s %s,%%%s", str(SUFFIX), op_src->str, REG_NAME(op_dest->reg));
    return len + 1;
}

make_helper(concat(movsw_, SUFFIX)) {
    int len = decode_rm2r_w(eip + 1);
    // 符号扩展：读取16位源操作数，作为有符号数扩展到32位
    uint32_t src_val = (uint32_t)(int16_t)OP_R(op_src);
    OP_W(op_dest, src_val);

    print_asm("movsw%s %s,%%%s", str(SUFFIX), op_src->str, REG_NAME(op_dest->reg));
    return len + 1;
}
#endif

#include "cpu/exec/template-end.h"
