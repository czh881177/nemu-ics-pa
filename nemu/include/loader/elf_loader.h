#ifndef __LOADER_ELF_LOADER_H__
#define __LOADER_ELF_LOADER_H__

#include <stdint.h>
#include <elf.h>
#include "memory/memory.h"

/* 全局变量声明 */
extern char *exec_file;

/* 函数声明 */
hwaddr_t load_elf(const char *filename);
hwaddr_t init_loader(int argc, char *argv[]);
void load_elf_tables(int argc, char *argv[]);

#endif /* __LOADER_ELF_LOADER_H__ */