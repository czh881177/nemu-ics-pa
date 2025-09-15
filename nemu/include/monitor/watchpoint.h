#ifndef __WATCHPOINT_H__
#define __WATCHPOINT_H__

#include "common.h"

typedef struct watchpoint {
	int NO;
	struct watchpoint *next;

	/* TODO: Add more members if necessary */
	char expr[128];        
	uint32_t old_value; 

} WP;

WP* new_wp();
void free_wp(WP *wp);
WP* find_wp(int n);
void check_watchpoints();
void print_watchpoints();
void init_wp_pool();

#endif
