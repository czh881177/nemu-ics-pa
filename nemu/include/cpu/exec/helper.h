#ifndef __EXEC_HELPER_H__
#define __EXEC_HELPER_H__

#include "cpu/helper.h"
#include "cpu/decode/decode.h"

// 添加内存读写和寄存器访问接口

// 内存读操作 - 支持字节、字、双字读取
extern uint32_t swaddr_read(swaddr_t, size_t);

typedef union {
  uint32_t _32;
  uint16_t _16;
  uint8_t  _8;
} MemValue;

// 按不同宽度读取内存
static inline uint32_t MEM_R(swaddr_t addr, size_t width) {
  MemValue val;
  switch(width) {
    case 1: val._8 = swaddr_read(addr, 1); break;
    case 2: val._16 = swaddr_read(addr, 2); break;
    case 4: val._32 = swaddr_read(addr, 4); break;
    default: assert(0);
  }
  return val._32;
}

// 按不同宽度写入内存
extern void swaddr_write(swaddr_t, size_t, uint32_t);

static inline void MEM_W(swaddr_t addr, size_t width, uint32_t data) {
  swaddr_write(addr, width, data);
}

// 寄存器读操作 - 支持字节、字、双字读取
static inline uint32_t REG_R(uint32_t reg, size_t width) {
  switch(width) {
    case 1: return reg_b(reg);
    case 2: return reg_w(reg);
    case 4: return reg_l(reg);
    default: assert(0);
  }
}

// 寄存器写操作 - 支持字节、字、双字写入
static inline void REG_W(uint32_t reg, size_t width, uint32_t data) {
  switch(width) {
    case 1: reg_b(reg) = data & 0xff;
            break;
    case 2: reg_w(reg) = data & 0xffff;
            break;
    case 4: reg_l(reg) = data;
            break;
    default: assert(0);
  }
}

// 操作数读写接口
static inline uint32_t OP_R(Operand *op) {
  switch(op->type) {
    case OP_TYPE_REG: return REG_R(op->reg, op->size);
    case OP_TYPE_MEM: return MEM_R(op->addr, op->size);
    case OP_TYPE_IMM: return op->val;
    default: assert(0);
  }
}

static inline void OP_W(Operand *op, uint32_t data) {
  switch(op->type) {
    case OP_TYPE_REG: REG_W(op->reg, op->size, data); break;
    case OP_TYPE_MEM: MEM_W(op->addr, op->size, data); break;
    case OP_TYPE_IMM: /* 立即数不可写 */ assert(0);
    default: assert(0);
  }
}

// 符号扩展辅助函数
static inline uint32_t sign_extend(uint32_t value, size_t width) {
  int shift = 32 - width * 8;
  return ((int32_t)(value << shift)) >> shift;
}

#define make_helper_v(name) \
	make_helper(concat(name, _v)) { \
		return (ops_decoded.is_operand_size_16 ? concat(name, _w) : concat(name, _l)) (eip); \
	}

#define do_execute concat4(do_, instr, _, SUFFIX)

#define make_instr_helper(type) \
	make_helper(concat5(instr, _, type, _, SUFFIX)) { \
		return idex(eip, concat4(decode_, type, _, SUFFIX), do_execute); \
	}

extern char assembly[];
#ifdef DEBUG
#define print_asm(...) Assert(snprintf(assembly, 80, __VA_ARGS__) < 80, "buffer overflow!")
#else
#define print_asm(...)
#endif

#define print_asm_template1() \
	print_asm(str(instr) str(SUFFIX) " %s", op_src->str)

#define print_asm_template2() \
	print_asm(str(instr) str(SUFFIX) " %s,%s", op_src->str, op_dest->str)

#define print_asm_template3() \
	print_asm(str(instr) str(SUFFIX) " %s,%s,%s", op_src->str, op_src2->str, op_dest->str)

#endif
