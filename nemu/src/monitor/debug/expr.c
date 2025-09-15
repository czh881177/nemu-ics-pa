#include "nemu.h"

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <sys/types.h>
#include <regex.h>
#include <stdlib.h>

enum {
	NOTYPE = 256, EQ = 257, NUM = 258, NEQ, OR, AND, NOT, REG, Pointer ,FU//(FU->负号)


	/* TODO: Add more token types */

};

static struct rule {
	char *regex;
	int token_type;
} rules[] = {

	/* TODO: Add more rules.
	 * Pay attention to the precedence level of different rules.
	 */

	{" +",	NOTYPE},				// spaces
	{"\\+", '+'},					// plus
	{"==", EQ},						// equal
	{"\\-",'-'},					// minus
	{"\\*",'*'},					// multiply
	{"\\/",'/'},					// divide
	{"\\(",'('},					// (
	{"\\)",')'},					// )
	{"0[xX][0-9a-fA-F]+",NUM},		// hex 
	{"[0-9]+", NUM},				// number
	{"!=", NEQ },					// not equal
	{"\\|\\|", OR},					// or
	{"\\&\\&", AND},				// and
	{"\\!", NOT},					// not
	{"\\$[a-zA-Z]+", REG},			// register 
};

#define NR_REGEX (sizeof(rules) / sizeof(rules[0]) )

static regex_t re[NR_REGEX];

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
	int i;
	char error_msg[128];
	int ret;

	for(i = 0; i < NR_REGEX; i ++) {
		ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
		if(ret != 0) {
			regerror(ret, &re[i], error_msg, 128);
			Assert(ret == 0, "regex compilation failed: %s\n%s", error_msg, rules[i].regex);
		}
	}
}

typedef struct token {
	int type;
	char str[32];
} Token;

Token tokens[32];
int nr_token;

static bool make_token(char *e) {
	int position = 0;
	int i;
	regmatch_t pmatch;
	
	nr_token = 0;

	while(e[position] != '\0') {
		/* Try all rules one by one. */
		for(i = 0; i < NR_REGEX; i ++) {
			if(regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
				char *substr_start = e + position;
				int substr_len = pmatch.rm_eo;

				Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s", i, rules[i].regex, position, substr_len, substr_len, substr_start);
				position += substr_len;
					if(rules[i].token_type == NOTYPE) {	break;}

				/* TODO: Now a new token is recognized with rules[i]. Add codes
				 * to record the token in the array `tokens'. For certain types
				 * of tokens, some extra actions should be performed.
				 */

				switch(rules[i].token_type) {
					case NUM:
						tokens[nr_token].type = NUM;
						strncpy(tokens[nr_token].str, substr_start, substr_len);
						tokens[nr_token].str[substr_len] = '\0'; 
						nr_token++;
						break;
					case '+':
						tokens[nr_token].type = '+';
						nr_token++;
						break;
					case '-':
						tokens[nr_token].type = '-';
						nr_token++;
						break;
					case '*':
						tokens[nr_token].type = '*';
						nr_token++;
						break;
					case '/':
						tokens[nr_token].type = '/';
						nr_token++;
						break;
					case '(':
						tokens[nr_token].type = '(';
						nr_token++;
						break;
					case ')':
						tokens[nr_token].type = ')';
						nr_token++;
						break;
					case OR:
						tokens[nr_token].type = OR;
						nr_token++;
						break;
					case AND:
						tokens[nr_token].type = AND;
						nr_token++;
						break;
					case NOT:
						tokens[nr_token].type = NOT;
						nr_token++;
						break;
					case REG:
						tokens[nr_token].type = REG;
						strncpy(tokens[nr_token].str, substr_start+1, substr_len-1);
						tokens[nr_token].str[substr_len-1] = '\0'; 
						nr_token++;
						break;
					case EQ:
						tokens[nr_token].type = EQ;
						nr_token++;
						break;
					case NEQ:
						tokens[nr_token].type = NEQ;
						nr_token++;
						break;
					default: panic("please implement me");
				}

				break;
			}
		}

		if(i == NR_REGEX) {
			printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
			return false;
		}
	}

	return true; 
}

bool check_parenthness(uint32_t lp,uint32_t rp){
	int st=0;
	if(tokens[lp].type == '(' && tokens[rp].type == ')'){
		uint32_t i=1;
		for(;lp+i<rp;i++){
			if(tokens[lp+i].type=='(')st++;
			if(tokens[lp+i].type==')')st--;
			if(st<0)return false;
		}
		if(st==0)return true;
	}
	return false;
}
#define is_op(c) (c=='+'||c=='-'||c=='*'||c=='/'||c==NOT||c==AND||c==OR||c==EQ||c==NEQ||c==Pointer||c==FU)
int find_op(uint32_t p,uint32_t q){	//优先级  
	int op=-1;
	int min_pri=666;
	int parenth_depth=0;
	int i;
	for(i=p;i<=q;i++){
		if(tokens[i].type=='(')parenth_depth++;
		else if(tokens[i].type==')')parenth_depth--;
		else if(parenth_depth==0){
			if(is_op(tokens[i].type)){
				int pri=0;
				switch(tokens[i].type){
					case '+':pri=4;break;
					case '-':pri=4;break;
					case '*':pri=5;break;
					case '/':pri=5;break;
					case NOT:pri=6;break;
					case EQ :pri=3;break;
					case NEQ:pri=3;break;
					case AND:pri=2;break;
					case OR :pri=1;break;
					case Pointer:pri=6;break;
					case FU:pri=6;break;
				}
				if(pri<=min_pri){
					min_pri=pri;
					op=i;
				} 
			}
		}
	}
	return op;
}
uint32_t eval(uint32_t p,uint32_t q){	//递归运算
	if(p > q) {
		printf("错误位置是%u和%u\n",p,q);
		assert(0);
	}
	else if (p == q) {
		if(tokens[p].type == NUM){
			uint32_t num = (uint32_t)strtoul(tokens[p].str,NULL,0);
			return num;
		}
		else if(tokens[p].type == REG){
			if(strcmp(tokens[p].str,"eax") == 0)return cpu.eax;
			else if(strcmp(tokens[p].str,"ecx") == 0)return cpu.ecx;
			else if(strcmp(tokens[p].str,"edx") == 0)return cpu.edx;
			else if(strcmp(tokens[p].str,"ebx") == 0)return cpu.ebx;
			else if(strcmp(tokens[p].str,"esi") == 0)return cpu.esi;
			else if(strcmp(tokens[p].str,"edi") == 0)return cpu.edi;
			else if(strcmp(tokens[p].str,"esp") == 0)return cpu.esp;
			else if(strcmp(tokens[p].str,"ebp") == 0)return cpu.ebp;
			else if(strcmp(tokens[p].str,"eip") == 0)return cpu.eip;
		}
		else {
			assert(0);
		}
	}
	else if (check_parenthness(p,q)==true){
		return eval(p+1,q-1);
	}
	else {
		int op=find_op(p,q);
		assert(op!=-1);
		if(tokens[op].type == NOT){
			uint32_t val = eval(op+1,q);
			return !val;	//!只影响右边表达式
		}
		if(tokens[op].type == Pointer){
			uint32_t val = eval(op+1,q);
			return swaddr_read(val,4);	 
		}
		if(tokens[op].type == FU){
			uint32_t val = eval(op+1,q);
			return -val;	 
		}
		uint32_t val1=eval(p,op-1);
		uint32_t val2=eval(op+1,q);
		switch(tokens[op].type){
			case '+': return val1 + val2;
			case '-': return val1 - val2;
			case '*': return val1 * val2;
			case '/': 
				assert(val2 != 0);
				return val1 / val2;
			case AND: return val1 && val2;
			case OR:  return val1 || val2;
			case EQ:  return val1==val2;
			case NEQ: return val1!=val2;
			default:assert(0);
		}
	}
	assert(0);
}

uint32_t expr(char *e, bool *success) {
	if(!make_token(e)) {
		*success = false;
		return 0;
	}

	/* TODO: Insert codes to evaluate the expression. */
		*success = true;
	int i;
	for( i = 0; i < nr_token; i++){
		if(tokens[i].type == '*'&&i == 0)tokens[i].type=Pointer;
		else if(tokens[i].type == '*'&&tokens[i-1].type != NUM&&tokens[i-1].type != ')')tokens[i].type=Pointer;
	}
	for( i = 0; i < nr_token; i++){
		if(tokens[i].type == '-'&&i == 0)tokens[i].type=FU;
		else if(tokens[i].type == '-'&&tokens[i-1].type != NUM&&tokens[i-1].type != ')')tokens[i].type=FU;
	}
	return eval(0, nr_token-1);
	panic("please implement me");
	return 0;
}

