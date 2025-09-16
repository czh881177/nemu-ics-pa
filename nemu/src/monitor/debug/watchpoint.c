#include "monitor/monitor.h"
#include "monitor/watchpoint.h"
#include "monitor/expr.h"
#include "cpu/reg.h"

#define NR_WP 32

static WP wp_pool[NR_WP];
static WP *head, *free_;

void init_wp_pool() {
	int i;
	for(i = 0; i < NR_WP; i ++) {
		wp_pool[i].NO = i;
		wp_pool[i].next = &wp_pool[i + 1];
		wp_pool[i].expr[0] = '\0';
		wp_pool[i].old_value = 0;
	}
	wp_pool[NR_WP - 1].next = NULL;

	head = NULL;
	free_ = wp_pool;
}

/* TODO: Implement the functionality of watchpoint */

WP* new_wp() {   
  if (free_ == NULL) {
    assert(0); 
  }
  WP *wp = free_;
  free_ = free_->next;

  wp->expr[0] = '\0';
  wp->old_value = 0;

  wp->next = head;
  head = wp;
  return wp;
}

void free_wp(WP *wp) {
	if (head == wp) {
		head = wp->next;
	} else {
		WP *p = head;
		while (p && p->next != wp) {
			p = p->next;
		}
		if (p) p->next = wp->next;
	}
	wp->expr[0] = '\0';
	wp->old_value = 0;

	wp->next = free_;
	free_ = wp;
}

WP* find_wp(int n) {
	WP *p = head;
	while (p && p->NO != n) {
		p = p->next;
	}
	return p;
}

bool check_watchpoints() {
	WP *wp = head;
	while (wp) {
		bool success = true;
		uint32_t val = expr(wp->expr, &success);
		if (!success) {
			printf("check_watchpoints: failed to evaluate expr '%s' for wp %d\n", wp->expr, wp->NO);
			wp = wp->next;
			continue;
		}

		if (val != wp->old_value) {
			printf("Hint watchpoint %d at address 0x%08x\n", wp->NO, cpu.eip);
			printf("old value = %u\nnew value = %u\n", wp->old_value, val);

			wp->old_value = val;
			return true;
		}
		wp = wp->next;
	}
	return false;
}

void print_watchpoints() {
	WP *p = head;
	if (!p) {
		printf("No watchpoints set.\n");
		return;
	}
	while (p) {
		printf("Watchpoint %d: %s = %u\n", p->NO, p->expr, p->old_value);
		p = p->next;
	}
}

