#include "monitor/monitor.h"
#include "monitor/expr.h"
#include "monitor/watchpoint.h"
#include "nemu.h"

#include <stdlib.h>
#include <readline/readline.h>
#include <readline/history.h>

void cpu_exec(uint32_t);

/* We use the `readline' library to provide more flexibility to read from stdin. */
char* rl_gets() {
	static char *line_read = NULL;

	if (line_read) {
		free(line_read);
		line_read = NULL;
	}

	line_read = readline("(nemu) ");

	if (line_read && *line_read) {
		add_history(line_read);
	}

	return line_read;
}

static int cmd_c(char *args) {
	cpu_exec(-1);
	return 0;
}

static int cmd_q(char *args) {
	return -1;
}

static int cmd_help(char *args);

static int cmd_si(char *args);

static int cmd_info(char *args);

static int cmd_x(char *args);

static int cmd_p(char *args);

static int cmd_w(char *args);

static int cmd_d(char *args);

// 添加setmem命令的声明
static int cmd_setmem(char *args);

static struct {
	char *name; 
	char *description; 
	int (*handler) (char *); 
} cmd_table [] = {
	{ "help", "Display informations about all supported commands", cmd_help },
	{ "c", "Continue the execution of the program", cmd_c },
	{ "q", "Exit NEMU", cmd_q },
	{ "si", "Execute N instructions one by one and then halt.", cmd_si },
	{ "info", "Display the register status or watchpoints", cmd_info },
	{ "x", "Find the value of the expression ExpR and use the result as the starting memory address to output n consecutive four bytes in hexadecimal format", cmd_x },
	{ "p", "Evaluate the expression and print the result", cmd_p },
	{ "watch", "Set a watchpoint", cmd_w },
	{ "w", "Alias for watch - Set a watchpoint", cmd_w },
	{ "delwp", "Delete a watchpoint", cmd_d },
	{ "d", "Alias for delwp - Delete a watchpoint", cmd_d },
	{ "setmem", "Set the memory value at a specific address", cmd_setmem },
};

#define NR_CMD (sizeof(cmd_table) / sizeof(cmd_table[0]))
static int cmd_p(char *args) 
{ bool success;
	int i;
 i=expr(args,&success);
printf("%d\n",i);
return 0;
}

static int cmd_help(char *args) {
	/* extract the first argument */
	char *arg = strtok(NULL, " ");
	int i;

	if(arg == NULL) {
		/* no argument given */
		for(i = 0; i < NR_CMD; i ++) {
			printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
		}
	}
	else {
		for(i = 0; i < NR_CMD; i ++) {
			if(strcmp(arg, cmd_table[i].name) == 0) {
				printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
				return 0;
			}
		}
		printf("Unknown command '%s'\n", arg);
	}
	return 0;
}

static int cmd_si(char *args){
	uint64_t N=0;
	if(args == NULL){
		N=1;
	}
	else{
		int flag=sscanf(args, "%lu", &N);
		if(flag <= 0 || N <= 0){
			printf("Error: Invalid argument for si command. Usage: si [N]\n");
			return 0;
		}
	}
	cpu_exec(N);
	return 0;
}

static int cmd_info(char *args){
	if(args == NULL) {
		printf("Usage: info r - show register status\n");
		printf("       info w - show watchpoints\n");
		return 0;
	}
	
	if(args[0] == 'r'){
		int i;
		for(i = R_EAX; i < R_EDI; i++){
			printf("$%s\tox%08x\t%u\n", regsl[i], reg_l(i), reg_l(i));
		}
		printf("$eip\tex%08x\t%u\n", cpu.eip, cpu.eip);
	}
	else if(strcmp(args, "w") == 0) {
		print_watchpoints();
	}
	else {
		printf("Unknown info command: %s\n", args);
		printf("Usage: info r - show register status\n");
		printf("       info w - show watchpoints\n");
	}
	return 0;
}

static int cmd_x(char *args){
	char *narg=strtok(args," ");
	if(narg==NULL){
		printf("Input error");
		return 0;
	}
	char* expr=narg+strlen(narg)+1;
	int n=0;
	swaddr_t init_address=0;
	sscanf(narg,"%d",&n);
	sscanf(expr,"%x",&init_address);
	int i;
	for(i = 0;i <n; i ++){
		if(i%4==0)
			printf("0x%08x: 0x%08x ",init_address,swaddr_read(init_address,4));
		else if((i+1)%4==0){printf("0x%08x\n",swaddr_read(init_address,4));}
		else {
			printf("0x%08x ",swaddr_read(init_address,4));}
			init_address += 4;
	}

	printf("\n");
	return 0;
}

static int cmd_w(char *args) {
	if(args == NULL) {
		printf("Usage: watch EXPR\n");
		printf("Example: watch *0x100000\n");
		printf("         watch a + b\n");
		return 0;
	}
	WP *wp = new_wp();
	strcpy(wp->expr, args);
	bool success;
	wp->old_value = expr(args, &success);
	if(!success) {
		printf("Invalid expression for watchpoint: %s\n", args);
		free_wp(wp);
	} else {
		printf("Set watchpoint %d: %s (value = %u)\n", wp->NO, wp->expr, wp->old_value);
		printf("Use 'info w' to list all watchpoints\n");
		printf("Use 'delwp %d' to delete this watchpoint\n", wp->NO);
	}
	return 0;
}

static int cmd_d(char *args) {
	if(args == NULL) {
		printf("Usage: delwp N\n");
		printf("Example: delwp 0\n");
		printf("Use 'info w' to see the list of watchpoints\n");
		return 0;
	}
	int n;
	if(sscanf(args, "%d", &n) != 1) {
		printf("Usage: delwp N\n");
		return 0;
	}
	WP *wp = find_wp(n);
	if(wp) {
		printf("Deleting watchpoint %d: %s\n", n, wp->expr);
		free_wp(wp);
		printf("Deleted watchpoint %d\n", n);
	} else {
		printf("No watchpoint %d\n", n);
		printf("Use 'info w' to see the list of watchpoints\n");
	}
	return 0;
}

// 添加setmem命令的实现
// 在命令表cmd_table中添加setmem命令条目
#define NR_CMD 12
static struct command cmd_table[NR_CMD] = {
  { "help", "Display informations about all supported commands", cmd_help },
  { "c", "Continue the execution of the program", cmd_c },
  { "q", "Exit NEMU", cmd_q },
  { "si", "Execute N instructions one by one and then halt.", cmd_si },
  { "info", "Display the register status or watchpoints", cmd_info },
  { "x", "Find the value of the expression ExpR and use the result as the starting memory address to output n consecutive four bytes in hexadecimal format", cmd_x },
  { "p", "Evaluate the expression and print the result", cmd_p },
  { "watch", "Set a watchpoint", cmd_w },
  { "w", "Alias for watch - Set a watchpoint", cmd_w },
  { "delwp", "Delete a watchpoint", cmd_d },
  { "d", "Alias for delwp - Delete a watchpoint", cmd_d },
  { "setmem", "Set the memory value at a specific address", cmd_setmem },
};

#define NR_CMD (sizeof(cmd_table) / sizeof(cmd_table[0]))
static int cmd_p(char *args) 
{ bool success;
	int i;
 i=expr(args,&success);
printf("%d\n",i);
return 0;
}

static int cmd_help(char *args) {
	/* extract the first argument */
	char *arg = strtok(NULL, " ");
	int i;

	if(arg == NULL) {
		/* no argument given */
		for(i = 0; i < NR_CMD; i ++) {
			printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
		}
	}
	else {
		for(i = 0; i < NR_CMD; i ++) {
			if(strcmp(arg, cmd_table[i].name) == 0) {
				printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
				return 0;
			}
		}
		printf("Unknown command '%s'\n", arg);
	}
	return 0;
}

static int cmd_si(char *args){
	uint64_t N=0;
	if(args == NULL){
		N=1;
	}
	else{
		int flag=sscanf(args, "%lu", &N);
		if(flag <= 0 || N <= 0){
			printf("Error: Invalid argument for si command. Usage: si [N]\n");
			return 0;
		}
	}
	cpu_exec(N);
	return 0;
}

static int cmd_info(char *args){
	if(args == NULL) {
		printf("Usage: info r - show register status\n");
		printf("       info w - show watchpoints\n");
		return 0;
	}
	
	if(args[0] == 'r'){
		int i;
		for(i = R_EAX; i < R_EDI; i++){
			printf("$%s\tox%08x\t%u\n", regsl[i], reg_l(i), reg_l(i));
		}
		printf("$eip\tex%08x\t%u\n", cpu.eip, cpu.eip);
	}
	else if(strcmp(args, "w") == 0) {
		print_watchpoints();
	}
	else {
		printf("Unknown info command: %s\n", args);
		printf("Usage: info r - show register status\n");
		printf("       info w - show watchpoints\n");
	}
	return 0;
}

static int cmd_x(char *args){
	char *narg=strtok(args," ");
	if(narg==NULL){
		printf("Input error");
		return 0;
	}
	char* expr=narg+strlen(narg)+1;
	int n=0;
	swaddr_t init_address=0;
	sscanf(narg,"%d",&n);
	sscanf(expr,"%x",&init_address);
	int i;
	for(i = 0;i <n; i ++){
		if(i%4==0)
			printf("0x%08x: 0x%08x ",init_address,swaddr_read(init_address,4));
		else if((i+1)%4==0){printf("0x%08x\n",swaddr_read(init_address,4));}
		else {
			printf("0x%08x ",swaddr_read(init_address,4));}
			init_address += 4;
	}

	printf("\n");
	return 0;
}

static int cmd_w(char *args) {
	if(args == NULL) {
		printf("Usage: watch EXPR\n");
		printf("Example: watch *0x100000\n");
		printf("         watch a + b\n");
		return 0;
	}
	WP *wp = new_wp();
	strcpy(wp->expr, args);
	bool success;
	wp->old_value = expr(args, &success);
	if(!success) {
		printf("Invalid expression for watchpoint: %s\n", args);
		free_wp(wp);
	} else {
		printf("Set watchpoint %d: %s (value = %u)\n", wp->NO, wp->expr, wp->old_value);
		printf("Use 'info w' to list all watchpoints\n");
		printf("Use 'delwp %d' to delete this watchpoint\n", wp->NO);
	}
	return 0;
}

static int cmd_d(char *args) {
	if(args == NULL) {
		printf("Usage: delwp N\n");
		printf("Example: delwp 0\n");
		printf("Use 'info w' to see the list of watchpoints\n");
		return 0;
	}
	int n;
	if(sscanf(args, "%d", &n) != 1) {
		printf("Usage: delwp N\n");
		return 0;
	}
	WP *wp = find_wp(n);
	if(wp) {
		printf("Deleting watchpoint %d: %s\n", n, wp->expr);
		free_wp(wp);
		printf("Deleted watchpoint %d\n", n);
	} else {
		printf("No watchpoint %d\n", n);
		printf("Use 'info w' to see the list of watchpoints\n");
	}
	return 0;
}

// 实现cmd_setmem函数
static int cmd_setmem(char *args) {
  if (args == NULL) {
    printf("用法: setmem ADDR VALUE [SIZE]\n");
    printf("ADDR: 要修改的内存地址\n");
    printf("VALUE: 要写入的值\n");
    printf("SIZE: 内存访问的大小(1/2/4，默认4)\n");
    return 0;
  }

  char *addr_str = strtok(NULL, " ");
  char *val_str = strtok(NULL, " ");
  char *size_str = strtok(NULL, " ");

  if (addr_str == NULL || val_str == NULL) {
    printf("用法: setmem ADDR VALUE [SIZE]\n");
    return 0;
  }

  uint32_t addr = expr(addr_str);
  uint32_t val = expr(val_str);
  uint8_t size = (size_str == NULL) ? 4 : atoi(size_str);

  if (size != 1 && size != 2 && size != 4) {
    printf("错误: 大小必须是1、2或4\n");
    return 0;
  }

  if (addr >= PMEM_BASE + CONFIG_MSIZE) {
    printf("错误: 地址超出内存范围\n");
    return 0;
  }

  // 显示修改前的值
  printf("地址 0x%x 修改前的值: 0x%x\n", addr, swaddr_read(addr, size, 0));
  
  // 修改内存值
  swaddr_write(addr, val, size, 0);
  
  // 显示修改后的值
  printf("地址 0x%x 修改后的值: 0x%x\n", addr, swaddr_read(addr, size, 0));
  
  return 0;
}

void ui_mainloop() {
	while(1) {
		char *str = rl_gets();
		char *str_end = str + strlen(str);

		/* extract the first token as the command */
		char *cmd = strtok(str, " ");
		if(cmd == NULL) { continue; }

		/* treat the remaining string as the arguments,
		 * which may need further parsing
		 */
		char *args = cmd + strlen(cmd) + 1;
		if(args >= str_end) {
			args = NULL;
		}

#ifdef HAS_DEVICE
		extern void sdl_clear_event_queue(void);
		sdl_clear_event_queue();
#endif

		int i;
		for(i = 0; i < NR_CMD; i ++) {
			if(strcmp(cmd, cmd_table[i].name) == 0) {
				if(cmd_table[i].handler(args) < 0) { return; }
				break;
			}
		}

		if(i == NR_CMD) { printf("Unknown command '%s'\n", cmd); }
	}
}
