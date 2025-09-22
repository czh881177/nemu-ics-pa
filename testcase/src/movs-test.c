#include "trap.h"

// 源数据和目标数据缓冲区
char src_bytes[10];
char dest_bytes[10];
short src_words[5];
short dest_words[5];
int src_dwords[3];
int dest_dwords[3];

int main() {
    // 初始化源数据
    for (int i = 0; i < 10; i++) {
        src_bytes[i] = i + 65;  // 'A'到'J'
        dest_bytes[i] = 0;
    }
    
    for (int i = 0; i < 5; i++) {
        src_words[i] = i + 1000;
        dest_words[i] = 0;
    }
    
    for (int i = 0; i < 3; i++) {
        src_dwords[i] = i + 10000;
        dest_dwords[i] = 0;
    }
    
    // 测试字节级移动（movsb）
    asm volatile(
        "cld;"                  // 清除方向标志，地址递增
        "movl $10, %%ecx;"      // 设置计数器为10
        "leal src_bytes, %%esi;" // 源地址
        "leal dest_bytes, %%edi;" // 目标地址
        "rep movsb;"             // 重复执行movsb
        : : : "ecx", "esi", "edi", "memory"
    );
    
    // 验证字节移动结果
    for (int i = 0; i < 10; i++) {
        nemu_assert(dest_bytes[i] == src_bytes[i]);
    }
    
    // 测试字级移动（movsw）
    asm volatile(
        "cld;"                  // 清除方向标志
        "movl $5, %%ecx;"       // 设置计数器为5
        "leal src_words, %%esi;" // 源地址
        "leal dest_words, %%edi;" // 目标地址
        "rep movsw;"             // 重复执行movsw
        : : : "ecx", "esi", "edi", "memory"
    );
    
    // 验证字移动结果
    for (int i = 0; i < 5; i++) {
        nemu_assert(dest_words[i] == src_words[i]);
    }
    
    // 测试双字级移动（movsd）
    asm volatile(
        "cld;"                  // 清除方向标志
        "movl $3, %%ecx;"       // 设置计数器为3
        "leal src_dwords, %%esi;" // 源地址
        "leal dest_dwords, %%edi;" // 目标地址
        "rep movsl;"             // 重复执行movsl（32位）
        : : : "ecx", "esi", "edi", "memory"
    );
    
    // 验证双字移动结果
    for (int i = 0; i < 3; i++) {
        nemu_assert(dest_dwords[i] == src_dwords[i]);
    }
    
    // 测试DF方向标志为1的情况
    // 重置目标缓冲区
    for (int i = 0; i < 5; i++) {
        dest_words[i] = 0;
    }
    
    asm volatile(
        "std;"                  // 设置方向标志，地址递减
        "movl $5, %%ecx;"       // 设置计数器为5
        "leal src_words+8, %%esi;" // 源地址指向最后一个元素
        "leal dest_words+8, %%edi;" // 目标地址指向最后一个元素
        "rep movsw;"             // 重复执行movsw
        "cld;"                  // 恢复方向标志为默认值
        : : : "ecx", "esi", "edi", "memory"
    );
    
    // 验证反向移动结果
    for (int i = 0; i < 5; i++) {
        nemu_assert(dest_words[i] == src_words[i]);
    }
    
    return 0;
}