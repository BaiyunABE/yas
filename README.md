## Y86 Assembler

### Translate
Translate `rrmovq %rax,%rbx` to `20 03`

### Steps
- Consider `rrmovq`, `cmovXX` and `OPq`, they have same simple format
- Consider `halt`, `nop` and `ret`, their machine code are just one byte
- Consider `pushq` and `popq`, they have a register `0xf`
- Consider `jXX` and `call`,  start to use `valC`
- Consider `irmovq`, `rrmovq` and `mrmovq`, they have all `opcode`, `regs` and `valC`, and their format is a bit special
- Label
- Exception

### Label

#### Label Table
- Below is the format
```text
+----+-----+
|name|value|
+----+-----+
|main|0x200|
+----+-----+
```

#### Caller Table
- Below is the format
```text
+----+----+
|addr|name|
+----+----+
|0x81|main|
|0x8b|main|
+----+----+
```

#### Example
```text
0x080: 80 00 02 00 00 00 00 00 00    call main
0x089: 90                            ret
0x08a: 70 00 02 00 00 00 00 00 00    jmp main

                                   main:
0x200: 63 00                         xorq %rax,%rax
```

### Stages

#### Stage 1
- Process each line and get machine code.
- Memory all label in a hash table.
- Memory all label calling in a linked list.
- When encounter label calling, staff with `0`.

#### Stage 2
- For each calling of label, find the address of label and complete the calling instruction.

### Analysis

#### Assuming
- Input file has *k* lines, *m* labels and *n* callings
- *k >> n > m*

#### Stage 1
- *k* line processing, *m* label inserting and *n* label caller inserting
- *t = O(k + m + n)*
- *I/O count = O(k)*

#### Stage 2
- *n* label finding
- *t = O(m + n)*
- *I/O count = O(n)*

### Next Step
- Use `fork()` and `exec()` to separate each stages.
- Try pipeline.
