#ifndef __TRAP_H__
#define __TRAP_H__

#define concat_temp(x, y) x ## y
#define concat(x, y) concat_temp(x, y)

#ifndef __ASSEMBLER__

// 使用int $0x80系统调用通知NEMU终止并报错
#define HIT_BAD_TRAP \
	do { \
		/* 通过int $0x80系统调用，传入错误码1表示断言失败 */ \
		asm volatile("mov $1, %%eax; int $0x80" ::: "memory"); \
	} while(0)

// 使用int $0x80系统调用通知NEMU程序正常结束
#define HIT_GOOD_TRAP \
	do { \
		/* 通过int $0x80系统调用，传入退出码0表示正常结束 */ \
		asm volatile("mov $0, %%eax; int $0x80" ::: "memory"); \
	} while(0)

// 断言宏，条件不满足时触发BAD_TRAP
#define nemu_assert(cond) \
	do { \
		if (!(cond)) { \
			HIT_BAD_TRAP; \
		} \
	} while(0)

#else

// 汇编语言中的断言实现
#define nemu_assert(reg, val) \
	cmp $val, %reg; \
	je concat(label,__LINE__); \
	mov $1, %eax; \
	int $0x80; \
	concat(label,__LINE__):

// 汇编语言中的HIT_GOOD_TRAP宏
#define HIT_GOOD_TRAP \
	mov $0, %eax; \
	int $0x80

#endif

#endif