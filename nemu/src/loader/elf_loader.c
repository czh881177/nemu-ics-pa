#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <elf.h>
#include "memory/memory.h"
#include "common.h"
#include "loader/elf_loader.h"

char *exec_file = NULL;

/* 加载ELF程序到内存并返回入口地址 */
hwaddr_t load_elf(const char *filename) {
    FILE *fp = fopen(filename, "rb");
    Assert(fp, "Can not open '%s'", filename);

    /* 读取ELF头部 */
    Elf32_Ehdr elf_header;
    int ret = fread(&elf_header, sizeof(Elf32_Ehdr), 1, fp);
    assert(ret == 1);

    /* 检查ELF文件的有效性 */
    char magic[] = {ELFMAG0, ELFMAG1, ELFMAG2, ELFMAG3};
    assert(memcmp(elf_header.e_ident, magic, 4) == 0);
    assert(elf_header.e_ident[EI_CLASS] == ELFCLASS32);
    assert(elf_header.e_ident[EI_DATA] == ELFDATA2LSB);
    assert(elf_header.e_type == ET_EXEC || elf_header.e_type == ET_DYN);
    assert(elf_header.e_machine == EM_386);

    printf("Loading ELF file: %s\n", filename);
    printf("Entry point: 0x%08x\n", elf_header.e_entry);
    printf("Number of program headers: %d\n", elf_header.e_phnum);

    /* 读取程序头表 */
    Elf32_Phdr *ph_table = malloc(sizeof(Elf32_Phdr) * elf_header.e_phnum);
    fseek(fp, elf_header.e_phoff, SEEK_SET);
    ret = fread(ph_table, sizeof(Elf32_Phdr), elf_header.e_phnum, fp);
    assert(ret == elf_header.e_phnum);

    /* 遍历程序头表，加载各个段 */
    for (int i = 0; i < elf_header.e_phnum; i++) {
        Elf32_Phdr *ph = &ph_table[i];
        
        /* 只处理LOAD类型的段 */
        if (ph->p_type == PT_LOAD) {
            printf("Loading segment %d: addr=0x%08x, filesz=0x%x, memsz=0x%x\n", 
                   i, ph->p_paddr, ph->p_filesz, ph->p_memsz);
            
            /* 分配内存并初始化为0 */
            memset(hwa_to_va(ph->p_paddr), 0, ph->p_memsz);
            
            /* 从文件读取段内容到内存 */
            fseek(fp, ph->p_offset, SEEK_SET);
            ret = fread(hwa_to_va(ph->p_paddr), ph->p_filesz, 1, fp);
            assert(ret == 1);
        }
    }

    free(ph_table);
    fclose(fp);

    /* 返回程序入口点地址 */
    return elf_header.e_entry;
}

/* 初始化ELF加载器并加载指定的程序 */
hwaddr_t init_loader(int argc, char *argv[]) {
    Assert(argc >= 2, "Usage: nemu [program]");
    exec_file = argv[1];
    
    /* 加载ELF程序并返回入口地址 */
    hwaddr_t entry = load_elf(exec_file);
    
    return entry;
}

/* 加载ELF文件的符号表和字符串表（扩展原有功能） */
void load_elf_tables(int argc, char *argv[]) {
    static char *strtab = NULL;
    static Elf32_Sym *symtab = NULL;
    static int __attribute__((unused)) nr_symtab_entry;
    
    Assert(argc >= 2, "run NEMU with format 'nemu [program]'");
    exec_file = argv[1];

    FILE *fp = fopen(exec_file, "rb");
    Assert(fp, "Can not open '%s'", exec_file);

    uint8_t buf[sizeof(Elf32_Ehdr)];
    int ret = fread(buf, sizeof(Elf32_Ehdr), 1, fp);
    assert(ret == 1);

    /* 检查ELF头部 */
    Elf32_Ehdr *elf = (void *)buf;
    char magic[] = {ELFMAG0, ELFMAG1, ELFMAG2, ELFMAG3};
    assert(memcmp(elf->e_ident, magic, 4) == 0);
    assert(elf->e_ident[EI_CLASS] == ELFCLASS32);
    assert(elf->e_ident[EI_DATA] == ELFDATA2LSB);
    assert(elf->e_ident[EI_VERSION] == EV_CURRENT);
    assert(elf->e_ident[EI_OSABI] == ELFOSABI_SYSV || elf->e_ident[EI_OSABI] == ELFOSABI_LINUX);
    assert(elf->e_ident[EI_ABIVERSION] == 0);
    assert(elf->e_type == ET_EXEC);
    assert(elf->e_machine == EM_386);
    assert(elf->e_version == EV_CURRENT);

    /* 加载段表 */
    uint32_t sh_size = elf->e_shentsize * elf->e_shnum;
    Elf32_Shdr *sh = malloc(sh_size);
    fseek(fp, elf->e_shoff, SEEK_SET);
    ret = fread(sh, sh_size, 1, fp);
    assert(ret == 1);

    /* 加载段表字符串表 */
    char *shstrtab = malloc(sh[elf->e_shstrndx].sh_size);
    fseek(fp, sh[elf->e_shstrndx].sh_offset, SEEK_SET);
    ret = fread(shstrtab, sh[elf->e_shstrndx].sh_size, 1, fp);
    assert(ret == 1);

    /* 加载符号表和字符串表 */
    for(int i = 0; i < elf->e_shnum; i ++) {
        if(sh[i].sh_type == SHT_SYMTAB && strcmp(shstrtab + sh[i].sh_name, ".symtab") == 0) {
            symtab = malloc(sh[i].sh_size);
            fseek(fp, sh[i].sh_offset, SEEK_SET);
            ret = fread(symtab, sh[i].sh_size, 1, fp);
            assert(ret == 1);
            nr_symtab_entry = sh[i].sh_size / sizeof(symtab[0]);
        }
        else if(sh[i].sh_type == SHT_STRTAB && strcmp(shstrtab + sh[i].sh_name, ".strtab") == 0) {
            strtab = malloc(sh[i].sh_size);
            fseek(fp, sh[i].sh_offset, SEEK_SET);
            ret = fread(strtab, sh[i].sh_size, 1, fp);
            assert(ret == 1);
        }
    }

    free(sh);
    free(shstrtab);
    assert(strtab != NULL && symtab != NULL);
    fclose(fp);
}