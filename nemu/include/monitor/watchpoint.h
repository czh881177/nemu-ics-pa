#ifndef __WATCHPOINT_H__
#define __WATCHPOINT_H__

#include "common.h"

// 观察点结构体定义
typedef struct watchpoint {
    int NO;                 // 观察点编号
    struct watchpoint *next; // 指向下一个观察点的指针（链表结构）
    char expr[128];         // 存储观察点的表达式字符串
    uint32_t old_value;     // 存储表达式的旧值，用于比较是否变化
    uint32_t new_value;     // 存储表达式的新值，方便调试时查看
    char desc[128];         // 可选的观察点描述信息
} WP;

// 观察点管理函数声明
void init_wp_pool();       // 初始化观察点池
WP* new_wp();              // 创建新的观察点
void free_wp(WP *wp);      // 释放观察点
WP* find_wp(int n);        // 根据编号查找观察点
bool check_watchpoints();  // 检查所有观察点是否触发
void print_watchpoints();  // 打印所有观察点

#endif
