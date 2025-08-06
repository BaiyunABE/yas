/* 
 * Intentional no-op cleanup:
 * - OS reclaims heap/file handles on exit.
 * - Mid-process allocations (ins, code) are freed to avoid leaks.
 */

#include "util.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "label.h"
#include "caller.h"

typedef struct {
	unsigned char opcode;
  unsigned char regs;
  unsigned long long valC;
} ins_t;

static int debug = 0;
static int exception_occur = 0;
static int nline = 1;
static int nbyte = 0;
static FILE* in;
static FILE* out;

// halt
// nop
// rrmovq
// irmovq V,rB
// rmmovq rA,D(rB)
// mrmovq D(rB),rA
// cmovXX(le, l, e, ne, ge, g)
// OPq(addq, subq, andq, xorq)
// jXX(le, l, e, ne, ge, g)
// call
// ret
// pushq
// popq

unsigned char get_opcode(char* op)
{
	if (strcmp(op, "halt") == 0)
		return 0x00;
	if (strcmp(op, "nop") == 0)
		return 0x10;
	if (strcmp(op, "rrmovq") == 0)
		return 0x20;
	if (strcmp(op, "cmovle") == 0)
		return 0x21;
	if (strcmp(op, "cmovl") == 0)
		return 0x22;
	if (strcmp(op, "cmove") == 0)
		return 0x23;
	if (strcmp(op, "cmovne") == 0)
		return 0x24;
	if (strcmp(op, "cmovge") == 0)
		return 0x25;
	if (strcmp(op, "cmovg") == 0)
		return 0x26;
	if (strcmp(op, "irmovq") == 0)
		return 0x30;
	if (strcmp(op, "rmmovq") == 0)
		return 0x40;
	if (strcmp(op, "mrmovq") == 0)
		return 0x50;
	if (strcmp(op, "addq") == 0)
		return 0x60;
	if (strcmp(op, "subq") == 0)
		return 0x61;
	if (strcmp(op, "andq") == 0)
		return 0x62;
	if (strcmp(op, "xorq") == 0)
		return 0x63;
	if (strcmp(op, "jmp") == 0)
		return 0x70;
	if (strcmp(op, "jle") == 0)
		return 0x71;
	if (strcmp(op, "jl") == 0)
		return 0x72;
	if (strcmp(op, "je") == 0)
		return 0x73;
	if (strcmp(op, "jne") == 0)
		return 0x74;
	if (strcmp(op, "jge") == 0)
		return 0x75;
	if (strcmp(op, "jg") == 0)
		return 0x76;
	if (strcmp(op, "call") == 0)
		return 0x80;
	if (strcmp(op, "ret") == 0)
		return 0x90;
	if (strcmp(op, "pushq") == 0)
		return 0xa0;
	if (strcmp(op, "popq") == 0)
		return 0xb0;
	
	printf("line %d: syntax error: operator `%s` is not defined.\n", nline, op);
	exception_occur = 1;
  return 0xff;
}

int need_rA(unsigned char opcode) {
	unsigned char icode = (opcode >> 4);
	return icode == 0x2 || icode == 0x4 || icode == 0x5 || icode == 0x6 || icode == 0xa || icode == 0xb;
}

int need_rB(unsigned char opcode) {
	unsigned char icode = (opcode >> 4);
	return icode == 0x2 || icode == 0x3 || icode == 0x4 || icode == 0x5 || icode == 0x6;
}

unsigned char get_regs(char* rA, char* rB)
{
	char* regs[15] = {
		"%rax", "%rcx", "%rdx", "%rbx",
		"%rsp", "%rbp", "%rsi", "%rdi",
		"%r8" , "%r9" , "%r10", "%r11",
		"%r12", "%r13", "%r14"
	};
	
	unsigned char i = 0, j = 0;
	
	if (rA == NULL)
		i = 0xf;
	else {
		while (i < 0xf) {
			if (strcmp(rA, regs[i]) == 0)
				break;
			i++;
		}
		
		if (i == 0xf) {
			printf("line %d: syntax error: register `%s` is not defined.\n", nline, rA);
			exception_occur = 1;
		}
	}
	
	if (rB == NULL)
		j = 0xf;
	else {
		while (j < 0xf) {
			if (strcmp(rB, regs[j]) == 0)
				break;
			j++;
		}
		
		if (j == 0xf) {
			printf("line %d: syntax error: register `%s` is not defined.\n", nline, rB);
			exception_occur = 1;
		}
	}
	
	return (i << 4) | j;
}

int need_valC(unsigned char opcode) {
	unsigned char icode = (opcode >> 4);
	return icode == 0x3 || icode == 0x4 || icode == 0x5 || icode == 0x7 || icode == 0x8;
}

unsigned long long get_valC(int offset, char* valC) {
	if (valC[0] == '$')
		return Strtoull(valC + 3, 16);
	else if (isdigit(valC[0]) || valC[0] == '-') {
		unsigned long long rv = Atoll(valC);
		if (rv == 0 && strlen(valC) != 1) {
			printf("line %d: label error: label `%s` should not begin with a digit\n", nline, valC);
			exception_occur = 1;
		}
		return rv;
	}
	else {
    add_caller(nbyte + offset, valC);
    return 0ull;
  }
}

ins_t* process_line(char* line)
{	
	ins_t* ins = Malloc(sizeof(ins_t));
	
	char op[7];
	
	char* token = strtok(line, " %,\n()");
	
	if (token[strlen(token) - 1] == ':') {
		token[strlen(token) - 1] = '\0';
		int rv = insert_label(token, nbyte);
    if (rv == -1) {
      printf("line %d: label error: label `%s` has been defined.\n", nline, token);
      exception_occur = 1;
    }
		if (debug == 1) {
			printf("label `%s` is in byte 0x%016x\n", token, nbyte);
    }
		return NULL;
	}
	
	strcpy(op, token);
	ins->opcode = get_opcode(op);
	
	if (debug == 1) {
		printf("op: %s\n", op);
	}
	
	if (ins->opcode == 0x30) { // irmovq
		char valC[20];
		char rB[5];
		
		token = strtok(NULL, " ,\n");
		strcpy(valC, token);
		ins->valC = get_valC(2, valC);
		
		token = strtok(NULL, " ,\n");
		strcpy(rB, token);
		ins->regs = get_regs(NULL, rB);
		
		if (debug == 1) {
			printf("rB: %s\n", rB);
			printf("valC: %s\n", valC);
		}
		
		return ins;
	}
	
	if (ins->opcode == 0x40) { // rmmovq rA,D(rB)
		char rA[5];
		char rB[5];
		char valC[20];
		
		token = strtok(NULL, " ,\n");
		strcpy(rA, token);
		
		token = strtok(NULL, " ,\n()");
		
		if (token[0] != '%') {
			strcpy(valC, token);
			ins->valC = get_valC(2, valC);
			token = strtok(NULL, " ,\n()");
		}
		else {
			ins->valC = 0x0ull;
		}
		
		strcpy(rB, token);
		ins->regs = get_regs(rA, rB);
		
		if (debug == 1) {
			printf("rA: %s\n", rA);
			printf("rB: %s\n", rB);
			printf("valC: %s\n", valC);
		}
		
		return ins;
	}
	
	
	if (ins->opcode == 0x50) { // mrmovq D(rB),rA
		char rA[5];
		char rB[5];
		char valC[20];
				
		token = strtok(NULL, " ,\n()");
		
		if (token[0] != '%') {
			strcpy(valC, token);
			ins->valC = get_valC(2, valC);
			token = strtok(NULL, " ,\n()");
		}
		else {
			ins->valC = 0x0ull;
		}
		
		strcpy(rB, token);
		
		token = strtok(NULL, " ,\n");
		strcpy(rA, token);
		ins->regs = get_regs(rA, rB);
		
		if (debug == 1) {
			printf("rA: %s\n", rA);
			printf("rB: %s\n", rB);
			printf("valC: %s\n", valC);
		}
		
		return ins;
	}
	
	int need_rA_tmp = need_rA(ins->opcode);
	int need_rB_tmp = need_rB(ins->opcode);
	
	if (need_rA_tmp || need_rB_tmp) {
		char rA[5];
		char rB[5];
		
		if (need_rA_tmp) {
			token = strtok(NULL, " ,\n");
			strcpy(rA, token);
			
			if (debug == 1) {
				printf("rA: %s\n", rA);
			}
		}
		
		if (need_rB_tmp) {
			token = strtok(NULL, " ,\n");
			strcpy(rB, token);
			
			if (debug == 1) {
				printf("rB: %s\n", rB);
			}
		}
		
		ins->regs = get_regs(need_rA_tmp ? rA : NULL, need_rB_tmp ? rB : NULL);
	}
	
	if (need_valC(ins->opcode)) {
		char valC[20];
		token = strtok(NULL, " ,\n");
		strcpy(valC, token);
		ins->valC = get_valC(1, valC);
		
		if (debug == 1) {
			printf("valC: %s\n", valC);
		}
	}
	
	return ins;
}

int get_code(ins_t* ins, unsigned char** code)
{
	int len = 1;
	*code = Malloc(10 * sizeof(unsigned char));
	
	(*code)[0] = ins->opcode;
	
	unsigned char* p = *code + 1;
	
	if (need_rA(ins->opcode) || need_rB(ins->opcode)) {
		*p = ins->regs;
		p++;
		len++;
	  if (need_valC(ins->opcode)) {
	  	*((unsigned long long*)p) = ins->valC;
	  	len += 8;
	  }
	}
  else if (need_valC(ins->opcode)) {
		*((unsigned long long*)p) = ins->valC;
		len += 8;
	}
	
	return len;
}

void print_code(unsigned char* code, int len)
{
	if (debug == 1) {
		printf("0x%016x: ", nbyte);
	  for (int i = 0; i < len; i++) {
		  printf("%02x ", code[i]);
	  }
    printf("\n");
  }
}

void visit(caller_t* caller) {
  fseek(out, caller->addr, SEEK_SET);
  unsigned long long addr = get_addr(caller->label);
  if (addr == (unsigned long long)(-1)) {
	  printf("line %d: label error: label `%s` is not defined.\n", nline, caller->label);
	  exception_occur = 1;
  }
  fwrite(&addr, sizeof(addr), 1, out);
  if (debug == 1)
      printf("relocation offset 0x%llx to 0x%llx by %s.\n", caller->addr, addr, caller->label);
}

int main(int argc, char* argv[])
{
	if (argc < 2) {
		printf("yas is a Y86 assembler.\n");
    printf("yas assembles the input Y86 program into a file that can be executed on the Y86 processor.\n");
    printf("input: filename.ys, Y86 assemble file.\n");
    printf("output: filename.yo, Y86 executive file.\n");
		printf("usage: ./yas [-d] [-t] filename.ys\n");
		Exit();
	}
	
	char* fn = strdup(argv[argc - 1]);
  int fnl = strlen(fn);
	
	if (strcmp(fn, "--version") == 0) {
		printf("yas 0.0.2\n");
		Exit();
	}
	
	if (strcmp(fn + fnl - 3, ".ys") != 0) {
		printf("input file must be end with `.ys`.\n");
		Exit();
	}
	
  int timer = 0;

	for (int i = 1; i < argc - 1; i++) {
		char* arg = argv[i];
		if (strcmp(arg, "-d") == 0 || strcmp(arg, "--debug") == 0) {
			debug = 1;
		}
    else if (strcmp(arg, "-t") == 0 || strcmp(arg, "--time") == 0) {
      timer = 1;
    }
	}

  clock_t start = clock();
	
	in = fopen(fn, "r");
	
	if (in == NULL) {
		printf("file `%s` is not exist.\n", argv[argc - 1]);
		Exit();
	}

  fn[fnl - 1] = 'o';
  out = fopen(fn, "wb");
	
	char line[100];
  
  create_labels();

	for (;;) {
		char* rp = fgets(line, sizeof(line), in);
		
		if (rp == NULL)
			break;

    if (line[0] == '\n') {
      nline++;
      continue;
    }
		
		ins_t* ins = process_line(line);

    if (ins == NULL) {
      nline++;
      continue;
    }
		
		unsigned char* code;
		int len = get_code(ins, &code);
		
		print_code(code, len);
    fwrite(code, sizeof(unsigned char), len, out);
		
		nbyte += len;
		nline++;
		
		Free(ins);
		Free(code);
	}

  fclose(in);

  if (exception_occur == 1) {
    fclose(out);
    remove(fn);
    Abort("Exception occured in stage 1.\n");
  }
	
  if (timer == 1) {
    fclose(out);
    printf("stage 1 runtime: %ld\n", clock() - start);
    start = clock();
    out = fopen(fn, "wb");
  }

  for_each_caller(visit);
  
  if (exception_occur == 1) {
    fclose(out);
    remove(fn);
    Abort("Exception occured in stage 2.\n");
  }

  if (timer == 1) {
    fclose(out);
    printf("stage 2 runtime: %ld\n", clock() - start);
  }
	
  return 0;
}

