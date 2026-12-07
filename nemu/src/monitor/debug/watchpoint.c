#include "monitor/watchpoint.h"
#include "monitor/expr.h"
#include "cpu/reg.h"
#include "monitor/monitor.h"

#define NR_WP 32  // 最多支持32个观察点

static WP wp_pool[NR_WP];  // 观察点池
static WP *head, *free_;   // 已使用观察点链表头和空闲观察点链表头

// 初始化观察点池
void init_wp_pool() {
    int i;
    for(i = 0; i < NR_WP; i ++) {
        wp_pool[i].NO = i;
        wp_pool[i].next = &wp_pool[i + 1];
        wp_pool[i].expr[0] = '\0';
        wp_pool[i].old_value = 0;
        wp_pool[i].new_value = 0;
        wp_pool[i].desc[0] = '\0';
    }
    wp_pool[NR_WP - 1].next = NULL;

    head = NULL;    // 初始时没有已使用的观察点
    free_ = wp_pool; // 所有观察点都在空闲链表中
}

// 创建新的观察点
WP* new_wp() {
    if (free_ == NULL) {
        printf("Error: No more watchpoints available!\n");
        assert(0);
    }
    
    // 从空闲链表中取出一个观察点
    WP *wp = free_;
    free_ = free_->next;

    // 初始化观察点的成员
    wp->expr[0] = '\0';
    wp->old_value = 0;
    wp->new_value = 0;
    wp->desc[0] = '\0';

    // 将新观察点添加到已使用链表的头部
    wp->next = head;
    head = wp;
    return wp;
}

// 释放观察点
void free_wp(WP *wp) {
    if (wp == NULL) return;
    
    // 从已使用链表中删除观察点
    if (head == wp) {
        head = wp->next;
    } else {
        WP *p = head;
        while (p && p->next != wp) {
            p = p->next;
        }
        if (p) p->next = wp->next;
    }
    
    // 重置观察点的成员
    wp->expr[0] = '\0';
    wp->old_value = 0;
    wp->new_value = 0;
    wp->desc[0] = '\0';

    // 将观察点放回空闲链表
    wp->next = free_;
    free_ = wp;
}

// 根据编号查找观察点
WP* find_wp(int n) {
    WP *p = head;
    while (p && p->NO != n) {
        p = p->next;
    }
    return p; // 如果没找到，返回NULL
}

// 检查所有观察点是否触发
bool check_watchpoints() {
    WP *wp = head;
    bool triggered = false;
    
    while (wp) {
        bool success = true;
        uint32_t val = expr(wp->expr, &success);
        
        if (!success) {
            printf("Error: Failed to evaluate expression '%s' for watchpoint %d\n", wp->expr, wp->NO);
            wp = wp->next;
            continue;
        }

        if (val != wp->old_value) {
            // 观察点的值发生了变化，触发观察点
            printf("\n[Watchpoint %d] Triggered at EIP = 0x%08x\n", wp->NO, cpu.eip);
            if (wp->desc[0] != '\0') {
                printf("Description: %s\n", wp->desc);
            }
            printf("Expression: %s\n", wp->expr);
            printf("Old value: 0x%08x (%u)\n", wp->old_value, wp->old_value);
            printf("New value: 0x%08x (%u)\n", val, val);
            
            // 更新观察点的值
            wp->new_value = val;
            wp->old_value = val;
            
            triggered = true;
            // 将调试器状态设置为停止
            nemu_state = STOP;
        }
        wp = wp->next;
    }
    return triggered;
}

// 打印所有观察点
void print_watchpoints() {
    WP *p = head;
    if (!p) {
        printf("No watchpoints set.\n");
        return;
    }
    
    printf("\nList of watchpoints:\n");
    printf("Num  Expression            Value\n");
    printf("---- -------------------- ----------\n");
    
    while (p) {
        bool success = true;
        uint32_t val = expr(p->expr, &success);
        if (success) {
            printf("%4d %-20s 0x%08x\n", p->NO, p->expr, val);
            if (p->desc[0] != '\0') {
                printf("     Description: %s\n", p->desc);
            }
        } else {
            printf("%4d %-20s [Error]\n", p->NO, p->expr);
        }
        p = p->next;
    }
    printf("\n");
}

