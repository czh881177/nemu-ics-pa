#include "trap.h"

int a, b, c;         // 寄存器变量测试
int array[10];       // 内存变量测试
char byte_var1, byte_var2;  // 字节操作测试
short word_var1, word_var2; // 字操作测试

int main() {
    // 测试基本的寄存器-寄存器交换
    a = 10;
    b = 20;
    asm volatile("xchg %0, %1" : "+r"(a), "+r"(b));
    nemu_assert(a == 20);
    nemu_assert(b == 10);
    
    // 测试寄存器-内存交换
    c = 30;
    array[0] = 40;
    asm volatile("xchg %0, %1" : "+r"(c), "+m"(array[0]));
    nemu_assert(c == 40);
    nemu_assert(array[0] == 30);
    
    // 测试字节级交换
    byte_var1 = 0x55;
    byte_var2 = 0xAA;
    asm volatile("xchgb %b0, %b1" : "+q"(byte_var1), "+q"(byte_var2));
    nemu_assert(byte_var1 == 0xAA);
    nemu_assert(byte_var2 == 0x55);
    
    // 测试字级交换
    word_var1 = 0x1234;
    word_var2 = 0x5678;
    asm volatile("xchgw %w0, %w1" : "+r"(word_var1), "+r"(word_var2));
    nemu_assert(word_var1 == 0x5678);
    nemu_assert(word_var2 == 0x1234);
    
    // 测试交换后原值不变
    array[1] = 50;
    array[2] = 60;
    int temp1 = array[1];
    int temp2 = array[2];
    asm volatile("xchg %0, %1" : "+m"(array[1]), "+m"(array[2]));
    nemu_assert(array[1] == temp2);
    nemu_assert(array[2] == temp1);
    
    return 0;
}