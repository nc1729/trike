# trike CPU opcodes

## Overview
9-trit CPU with 18-trit address bus.

## Registers

- 26 general purpose 9-trit registers AL, BL, CL, ..., KL, LL, ML, MH, LH, KH, ..., CH, BH, AH

- Low and high registers can be combined into 18-trit registers (r18 below) used in
certain operations
A, B, C, ..., K, L, M - 13 18-trit registers

- Special internal registers: PC, SP, FLAGS, INTERRUPT - these are set and accessed using special operations.

## Register codes

- Registers are encoded with 3-trit register codes in opcodes:

| Reg name | Code (septavingt) | Code (ternary) |
| -------- | ----------------- | -------------- |
|    MH    |         M         |      ---       |
|    LH    |         L         |      --0       |
|    KH    |         K         |      --+       |
|    JH    |         J         |      -0-       |
|    IH    |         I         |      -00       |
|    HH    |         H         |      -0+       |
|    GH    |         G         |      -+-       |
|    FH    |         F         |      -+0       |
|    EH    |         E         |      -++       |
|    DH    |         D         |      0--       |
|    CH    |         C         |      0-0       |
|    BH    |         B         |      0-+       |
|    AH    |         A         |      00-       |
|    Z     |         0         |      000       |
|    AL    |         a         |      00+       |
|    BL    |         b         |      0+-       |
|    CL    |         c         |      0+0       |
|    DL    |         d         |      0++       |
|    EL    |         e         |      +--       |
|    FL    |         f         |      +-0       |
|    GL    |         g         |      +-+       |
|    HL    |         h         |      +0-       |
|    IL    |         i         |      +00       |
|    JL    |         j         |      +0+       |
|    KL    |         k         |      ++-       |
|    LL    |         l         |      ++0       |
|    ML    |         m         |      +++       |


- In instructions that require 18-trit registers, use 3-trit codes as above, but negative codes will swap the order of the two trytes in the register. For example, the code 'a' corresponds to the long register A, with AL the low part of the register and AH the high part of the register. The code 'A' on the other hand gives AH as the low part of the register and AL as the high part of the register. This behaviour is not set in stone - it might be replaced with another addressing mode (indirect addressing, or offseting?)

- The code '0' is special - this usually means the register argument is replaced by an immediate 9-trit or 18-trit value. There is a hidden register Z that is used internally by trike's CPU that is accessible by this register code, but is not guaranteed to hold its value.

- Attempting to use code '0' in place of an 18-trit register is not defined. This should be avoided.

## Condition codes

- Control flow instructions (JMP, JPH, POP, RFI) take a condition code as an argument. The instruction will only be executed if the given condition is true.

- Condition codes are 3 trits long, and the understood condition codes are given by the following table:

| Condition                      | Code (septavingt) | Code (ternary) |
| ------------------------------ | ----------------- | -------------- |
|    CNN - CARRY not negative    |         M         |      ---       |
|    CNZ - CARRY not zero        |         L         |      --0       |
|    CNP - CARRY not positive    |         K         |      --+       |
|    NONE                        |         J         |      -0-       |
|    NONE                        |         I         |      -00       |
|    NONE                        |         H         |      -0+       |
|    CN - CARRY negative         |         G         |      -+-       |
|    CZ - CARRY zero             |         F         |      -+0       |
|    CP - CARRY positive         |         E         |      -++       |
|    NN - SIGN not negative      |         D         |      0--       |
|    NZ - SIGN not zero          |         C         |      0-0       |
|    NP - SIGN not positive      |         B         |      0-+       |
|    NONE                        |         A         |      00-       |
|    NONE                        |         0         |      000       |
|    NONE                        |         a         |      00+       |
|    N - SIGN negative           |         b         |      0+-       |
|    Z - SIGN zero               |         c         |      0+0       |
|    P - SIGN positive           |         d         |      0++       |
|    KNN - STACK not negative    |         e         |      +--       |
|    KNZ - STACK not zero        |         f         |      +-0       |
|    KNP - STACK not positive    |         g         |      +-+       |
|    NONE                        |         h         |      +0-       |
|    NONE                        |         i         |      +00       |
|    NONE                        |         j         |      +0+       |
|    KN - STACK negative         |         k         |      ++-       |
|    KZ - STACK zero             |         l         |      ++0       |
|    KP - STACK positive         |         m         |      +++       |

- A condition code of "NONE" indicates there is no condition, and the instruction will always execute.

# Instructions

- In the following list of instructions, opcodes can have X or Y characters in them - for these, a register code should be submitted. For example, ADD r9, r9 is aXY - so for ADD AL, CH, the opcode is aaC.

## M - one 18-trit argument instructions

### SHR r18
- Opcode: MLX
- Length: 1 tryte
- Description: Trits in given 18-trit register are shifted once to the right. Effectively provides integer division by 3. High trits are zeroed.
- Flags: No effect.

### POP r18
- Opcode: MKX
- Length: 1 tryte
- Description: Pop 18-trit value off the stack and write it to given 18-trit register. Stack pointer is decremented by 2.
- Flags: If low tryte of stack pointer underflows, STACK flag is set to -1.

### PEEK r18
- Opcode: MJX
- Length: 1 tryte
- Description: Write 18-trit value from the top of the stack and write it to given 18-trit register. Will not set the STACK flag, but if stack is empty, will read from whatever trytes are below the start of the stack.
- Flags: No effect.

### SSTK r18/i18
- Opcode: MIX (MI0 for immediate 2nd argument)
- Length: 1 tryte (3 trytes for immediate 2nd argument)
- Description: Set stack pointer to new value. Clears STACK flag.
- Flags: Clears STACK flag.

### NOT r18
- Opcode: MCX
- Length: 1 tryte
- Description: Perform tritwise NOT operation on given 18-trit register. + goes to -, - goes to +, and 0 is unaffected.
- Flags: No effect.

### PREV r18
- Opcode: MBX
- Length: 1 tryte
- Description: Decrement given 18-trit register by 2. Handy for arrays of pointers or 18-trit values.
- Flags: Sets SIGN flag to sign of result.

### DEC r18
- Opcode: MAX
- Length: 1 tryte
- Description: Decrement given 18-trit register by 1.
- Flags: Sets SIGN flag to sign of result.

### ZERO r18
- Opcode: M0X
- Length: 1 tryte
- Description: Set 18-trit register to zero.
- Flags: No effect.

### INC r18
- Opcode: MaX
- Length: 1 tryte
- Description: Increment given 18-trit register by 1.
- Flags: Sets SIGN flag to sign of result.

### NEXT r18
- Opcode: MbX
- Length: 1 tryte
- Description: Increment given 18-trit register by 2. Handy for arrays of pointers or 18-trit values.
- Flags: Sets SIGN flag to sign of result.

### CPZ r18
- Opcode: McX
- Length: 1 tryte
- Description: Compare value of 18-trit register with zero.
- Flags: Sets SIGN flag to sign of given 18-trit register.

### GSTK r18
- Opcode: MiX
- Length: 1 tryte
- Description: Write the value of the stack pointer to given 18-trit register.
- Flags: No effect.

### GPC r18 
- Opcode: MjX
- Length: 1 tryte
- Description: Get the current value of the program counter (at this instruction) and write it to given 18-trit register.
- Flags: No effect.

### PUSH r18/i18
- Opcode: MkX (Mk0 for immediate 2nd argument)
- Length: 1 tryte (3 trytes for immediate 2nd argument)
- Description: Push given 18-trit value onto the stack. Stack pointer is incremented by 2.
- Flags: If low tryte of stack pointer overflows, STACK flag is set to 1.

### SHL r18
- Opcode: MlX
- Length: 1 tryte
- Description: Trits in given 18-trit register are shifted once to the left. If value does not overflow, has the effect of multiplying value in register by 3. Low trits are zeroed.
- Flags: No effect.

## L - set long
### SET r18, r18/i18
- Opcode: LXY (LX0 for immediate 2nd argument)
- Length: 1 tryte (3 trytes for immediate 2nd argument)
- Description: Set value of 1st register argument to value of 2nd argument.
- Flags: No effect.

## K - ternary add
### TADD r9, r9/i9
- Opcode: KXY (KX0 for immediate 2nd argument)
- Length: 1 tryte (2 trytes for immediate 2nd argument)
- Description: Perform tritwise addition on trits of given arguments. Result is written to 1st register argument.
- Flags: No effect.

## J - jump and push
### JPH.COND r18/i18
- Opcode: JXY - X is condition code COND, Y is 2nd register argument (0 for immediate argument)
- Length: 1 tryte (3 trytes for immediate argument)
- Description: If COND is true, push 18-trit memory address to stack which is a pointer to the next instruction after this one (PC+1 if 2nd argument is register, PC+3 if 2nd argument is immediate). PC is then set to value of 2nd argument, and control flow jumps to that address.
- Flags: STACK flag is set to +1 if low tryte of stack pointer overflows.

## I - ternary NOR
### NOR r9, r9/i9
- Opcode: IXY (IX0 for immediate 2nd argument)
- Length: 1 tryte (2 trytes for immediate 2nd argument)
- Description: Perform tritwise NOR on trits of given arguments. Result is written to 1st register argument. For a pair of trits t1, t2, NOR(t1, t2) = NOT(MAX(t1, t2)).
- Flags: No effect.

## H - ternary NAND
### NAND r9, r9/i9
- Opcode: HXY (HX0 for immediate 2nd argument)
- Length: 1 tryte (2 trytes for immediate 2nd argument)
- Description: Perform tritwise NAND on trits of given arguments. Result is written to 1st register argument. For a pair of trits t1, t2, NAND(t1, t2) = NOT(MIN(t1, t2)).
- Flags: No effect.

## G - tritwise operation (immediate third argument - fixed operation)
### TOP r9, r9/i9, i9
- Opcode: GXY (GX0 for immediate 2nd argument)
- Length: 2 trytes (3 trytes for immediate 2nd argument)
- Description: Perform arbitrary tritwise binary operation on trits of 1st and 2nd given arguments. Result is written to 1st register argument. 19,683 operations are possible; these operations are encoded using the third argument, according to the following truth table:

| 1st trit | 2nd trit | result |
| ---------- | ----------- | ------ |
| -          | -           | trit 0 (low trit) |
| -          | 0           | trit 1 |
| -          | +           | trit 2 |
| 0          | -           | trit 3 |
| 0          | 0           | trit 4 |
| 0          | +           | trit 5 |
| +          | -           | trit 6 |
| +          | 0           | trit 7 |
| +          | +           | trit 8 (high trit) |

So, for example, the operation tryte $hAM (+0- 00- ---) encodes a tritwise AND operation.

- Flags: No effect.

## F - unused

## E - save long
### SAVE r18, r18/i18
- Opcode: EXY (EX0 for immediate 2nd argument)
- Length: 1 tryte (3 trytes for immediate 2nd argument)
- Description: Write the 18-trit value in given 1st register argument to the address given by 2nd argument.
- Flags: No effect.


## D - save short
## SAVE r9, r18/i18
- Opcode: DXY (DX0 for immediate 2nd argument)
- Length: 1 tryte (3 trytes for immediate 2nd argument)
- Description: Write the 9-trit value in given 1st register argument to the address given by 2nd argument.
- Flags: No effect.

## C - compare long
## CMP r18, r18/i18
- Opcode: CXY (CX0 for immediate 2nd argument)
- Length: 1 tryte (3 trytes for immediate 2nd argument)
- Description: Compare 1st register argument to 2nd argument. If 1st argument is less than 2nd argument, SIGN flag is set to -1. If 1st argument is greater than 2nd argument, SIGN flag is set to 1. Otherwise, SIGN flag is set to 0.
- Flags: Set SIGN flag to sign of 2nd argument minus 1st argument.

## B - subtract with carry
### SUBC r9, r9/i9
- Opcode: BXY (BX0 for immediate 2nd argument)
- Length: 1 tryte (2 trytes for immediate 2nd argument)
- Description: Subtract 2nd argument from 1st argument, adding the contents of the CARRY flag to the result. The result is written to the 1st register argument.
- Flags: SIGN flag is set to sign of result, and CARRY flag is set if result overflows or underflows.

## A - sub
### SUB r9, r9/i9
- Opcode: AXY (AX0 for immediate 2nd argument)
- Length: 1 tryte (2 trytes for immediate 2nd argument)
- Description: Subtract 2nd argument from 1st argument. The result is written to the 1st register argument.
- Flags: SIGN flag is set to sign of result, and CARRY flag is set if result overflows or underflows.

## 0 - miscellaneous
### PJP.COND
- Opcode: 0JX (X is the condition code COND)
- Length: 1 tryte
- Description: If COND is true, pop 2 trytes off the stack and write this to the program counter. Otherwise, do nothing and proceed to next instruction.
- Flags: If low tryte of stack pointer underflows, STACK flag is set to -1.

### RFI.COND
- Opcode: 0IX (X is the condition code COND)
- Length: 1 tryte
- Description: If COND is true, pop the program counter (2 trytes) off the stack, write it to the program counter, then pop the flags register (1 tryte) off the stack and write it to the flags register. Allows a return from a subroutine.
- Flags: If low tryte of stack pointer underflows, STACK flag is set to -1.

### PRI i3
- Opcode: 0FX
- Length: 1 tryte
- Description: Set the thread priority level. This is used when determining if an interrupt should succeed or not. 1st argument should be a 3-trit integer (between -13 and 13). 13 (+++) is the highest priority and can never be interrupted, except by a reset.
- Flags: Sets PRIORITY flags.

### PPF
- Opcode: 00F
- Length: 1 tryte
- Description: Pop flag register (1 tryte) off the stack, and write it to the flags register.
- Flags: If low tryte of stack pointer underflows, STACK flag is set to -1.

### SLEEP
- Opcode: 00D
- Length: 1 tryte
- Description: Put the CPU into a sleep state. CPU will do nothing until an interrupt of higher priority occurs.
- Flags: No effect.

### HALT
- Opcode: 000
- Length: 1 tryte
- Description: Stop the CPU entirely. CPU will only restart when reset.
- Flags: No effect.

### NOP
- Opcode: 00a
- Length: 1 tryte
- Description: Do nothing except advance to next instruction.
- Flags: No effect.

### DEBUG
- Opcode: 00d
- Length: 1 tryte
- Description: Put the CPU into a debug state. It can be stepped by the external debugger (which can restore the CPU to a normal state).
- Flags: No effect.

### PHF
- Opcode: 00f
- Length: 1 tryte
- Description: Push the contents of the flags register onto the stack.
- Flags: If low tryte of stack pointer overflows, STACK flag is set to 1.

### SKN
- Opcode: 0fD
- Length: 1 tryte
- Description: Set STACK flag to -1.
- Flags: As in description.

### SKZ
- Opcode: 0fC
- Length: 1 tryte
- Description: Set STACK flag to 0.
- Flags: As in description.

### SKP
- Opcode: 0fB
- Length: 1 tryte
- Description: Set STACK flag to 1.
- Flags: As in description.

### SSN
- Opcode: 0fA
- Length: 1 tryte
- Description: Set SIGN flag to -1.
- Flags: As in description.

### SSZ
- Opcode: 0f0
- Length: 1 tryte
- Description: Set SIGN flag to 0.
- Flags: As in description.

### SSP
- Opcode: 0fa
- Length: 1 tryte
- Description: Set SIGN flag to 1.
- Flags: As in description.

### SCN
- Opcode: 0fb
- Length: 1 tryte
- Description: Set CARRY flag to -1.
- Flags: As in description.

### SCZ
- Opcode: 0fc
- Length: 1 tryte
- Description: Set CARRY flag to 0.
- Flags: As in description.

### SCP
- Opcode: 0fd
- Length: 1 tryte
- Description: Set CARRY flag to 1.
- Flags: As in description.

### BRK r9/i9
- Opcode: 0iX (0i0 for immediate argument)
- Length: 1 tryte (2 trytes for immediate argument)
- Description: Perform a software interrupt. The top 3 trits of the argument denote the priority level of the interrupt (-13 is lowest, 13 is highest) and the bottom 6 trits are the offset into the interrupt jump table. The interrupt jump table should have been populated with handler pointers before using this instruction. If priority of the argument is higher than CPU's current priority (found in top 3 trits of flags register) program counter and flags will be pushed to the stack (in that order) and control flow will jump to the given interrupt handler. CPU priority will change to the new priority level denoted by the top 3 trits of the argument.
- Flags: If interrupt is successful, PC and flags will be pushed to stack. If low tryte of stack pointer overflows, STACK flag is set to 1.

### TJMP r18/i18/\*, r18/i18/\*, r18/i18/\*
- Opcode: 0jX
- Length: 1-7 trytes, depending on inputs.
- Description: Ternary jump instruction. Takes three arguments corresponding to the jump destinations when the SIGN flag is negative, zero or positive respectively. The three arguments can be either 18-trit registers (in which case the opcode is followed by a tryte containing the register codes), 18-trit immediate values, or a \* char, indicating no jump is to be performed in that case and control flow should pass to the instruction immediately after this one. 
The three trits in the opcode X denote the different types of the three arguments. The high trit is the negative branch, mid trit is the zero branch and the low trit is the positive branch.
If a trit is negative, argument is 18-trit immediate. If zero, no jump in that case. If positive, argument is 18-trit register.
As an example, TJMP $00d00f, C, * has the opcode 0jX where X = -+0 = F. The register argument is then encoded in another tryte - 0c0 (the low 3 trits and the high 3 trits are not used in this case). Finally, the immediate argument is encoded (in little endian order) - 00f00d. The full ternary is then 0jF 0C0 00f 00d - 4 trytes long.
Similarly TJMP G, $00mADH, K becomes 0jg (g = +-+) g0k ADH 00m.
- Flags: No effect.

## a - add
### ADD r9, r9/i9
- Opcode: aXY (aX0 for immediate 2nd argument)
- Length: 1 tryte (2 trytes for immediate 2nd argument)
- Description: Add 2nd argument to 1st argument. The result is written to the 1st register argument.
- Flags: SIGN flag is set to sign of result, and CARRY flag is set if result overflows or underflows.

## b - add with carry
### ADDC r9, r9/i9
- Opcode: bXY (bX0 for immediate 2nd argument)
- Length: 1 tryte (2 trytes for immediate 2nd argument)
- Description: Add 2nd argument to 1st argument, adding the contents of the CARRY flag to the result. The result is written to the 1st register argument.
- Flags: SIGN flag is set to sign of result, and CARRY flag is set if result overflows or underflows.

## c - compare short
## CMP r9, r9/i9
- Opcode: cXY (cX0 for immediate 2nd argument)
- Length: 1 tryte (2 trytes for immediate 2nd argument)
- Description: Compare 1st register argument to 2nd argument. If 1st argument is less than 2nd argument, SIGN flag is set to -1. If 1st argument is greater than 2nd argument, SIGN flag is set to 1. Otherwise, SIGN flag is set to 0.
- Flags: Set SIGN flag to sign of 2nd argument minus 1st argument.



## d - load short
## LOAD r9, r18/i18
- Opcode: dXY (dX0 for immediate 2nd argument)
- Length: 1 tryte (3 trytes for immediate 2nd argument)
- Description: Load the 9-trit value at the address given by 2nd argument into the given 1st register argument.
- Flags: No effect.

## e - load long
### LOAD r18, r18/i18
- Opcode: eXY (eX0 for immediate 2nd argument)
- Length: 1 tryte (3 trytes for immediate 2nd argument)
- Description: Load the 18-trit value at the address given by 2nd argument into the given 1st register argument.
- Flags: No effect.

## f - unused

## g - tritwise operation (immediate third argument - fixed operand)
### TOP r9, i9, r9/i9
- Opcode: gXY (gX0 for immediate 3rd argument)
- Length: 2 trytes (3 trytes for immediate 3rd argument)
- Description: Perform arbitrary tritwise binary operation on trits of 1st and 2nd given arguments. Result is written to 1st register argument. 19,683 operations are possible; these operations are encoded using the third argument, according to the following truth table:

| 1st trit | 2nd trit | result |
| ---------- | ----------- | ------ |
| -          | -           | trit 0 (low trit) |
| -          | 0           | trit 1 |
| -          | +           | trit 2 |
| 0          | -           | trit 3 |
| 0          | 0           | trit 4 |
| 0          | +           | trit 5 |
| +          | -           | trit 6 |
| +          | 0           | trit 7 |
| +          | +           | trit 8 (high trit) |

So, for example, the operation tryte $hAM (+0- 00- ---) encodes a tritwise AND operation.

- Flags: No effect.

## h - ternary AND
### AND r9, r9/i9
- Opcode: hXY (hX0 for immediate 2nd argument)
- Length: 1 tryte (2 trytes for immediate 2nd argument)
- Description: Perform tritwise AND on trits of given arguments. Result is written to 1st register argument. For a pair of trits t1, t2, AND(t1, t2) = MIN(t1, t2).
- Flags: No effect.

## i - ternary OR
### OR r9, r9/i9
- Opcode: iXY (iX0 for immediate 2nd argument)
- Length: 1 tryte (2 trytes for immediate 2nd argument)
- Description: Perform tritwise OR on trits of given arguments. Result is written to 1st register argument. For a pair of trits t1, t2, OR(t1, t2) = MAX(t1, t2).
- Flags: No effect.

## j - jump
### JMP.COND r18/i18
- Opcode: jXY - X is condition code COND, Y is 2nd register argument (0 for immediate argument)
- Length: 1 tryte (3 trytes for immediate argument)
- Description: If COND is true, jump to address given by 2nd argument. Otherwise, continue to next instruction (at PC+1 if 2nd argument is a register, PC+3 if 2nd argument is an immediate).
- Flags: No effect.

## k - tritwise multiplication
### TMUL r9, r9/i9
- Opcode: kXY (kX0 for immediate 2nd argument)
- Length: 1 tryte (2 trytes for immediate 2nd argument)
- Description: Perform tritwise multiplication on trits of given arguments. Result is written to 1st register argument.
- Flags: No effect.

## l - set short
### SET r9, r9/i9
- Opcode: lXY (lX0 for immediate 2nd argument)
- Length: 1 tryte (2 trytes for immediate 2nd argument)
- Description: Set value of 1st register argument to value of 2nd argument.
- Flags: No effect.

## m - one 9-trit argument instructions

### SHR r9
- Opcode: mLX
- Length: 1 tryte
- Description: Trits in given 9-trit register are shifted once to the right. Effectively provides integer division by 3. High trits are zeroed.
- Flags: No effect.

### POP r9
- Opcode: mKX
- Length: 1 tryte
- Description: Pop 9-trit value off the stack and write it to given 9-trit register. Stack pointer is decremented by 1.
- Flags: If low tryte of stack pointer underflows, STACK flag is set to -1.

### PEEK r9
- Opcode: mJX
- Length: 1 tryte
- Description: Write 9-trit value from the top of the stack and write it to given 9-trit register. Will not set the STACK flag, but if stack is empty, will read from whatever trytes are below the start of the stack.
- Flags: No effect.

### SFL r9/i9
- Opcode: mFX (mF0 for immediate 2nd argument)
- Length: 1 tryte (2 trytes for immediate 2nd argument)
- Description: Set the FLAGS register to the value of the 2nd argument.
- Flags: As in description.

### NOT r9
- Opcode: mCX
- Length: 1 tryte
- Description: Perform tritwise NOT operation on given 9-trit register. + goes to -, - goes to +, and 0 is unaffected.
- Flags: No effect.

### PREV r9
- Opcode: mBX
- Length: 1 tryte
- Description: Decrement given 9-trit register by 2.
- Flags: Sets SIGN flag to sign of result.

### DEC r9
- Opcode: mAX
- Length: 1 tryte
- Description: Decrement given 18-trit register by 1.
- Flags: Sets SIGN flag to sign of result.

### ZERO r9
- Opcode: m0X
- Length: 1 tryte
- Description: Set 9-trit register to zero.
- Flags: No effect.

### INC r9
- Opcode: maX
- Length: 1 tryte
- Description: Increment given 9-trit register by 1.
- Flags: Sets SIGN flag to sign of result.

### NEXT r9
- Opcode: mbX
- Length: 1 tryte
- Description: Increment given 9-trit register by 2.
- Flags: Sets SIGN flag to sign of result.

### CPZ r9
- Opcode: mcX
- Length: 1 tryte
- Description: Compare value of 9-trit register with zero.
- Flags: Sets SIGN flag to sign of given 9-trit register.

### GFL r9
- Opcode: mfX
- Length: 1 tryte
- Description: Write the value of the FLAGS register to given 9-trit register.
- Flags: No effect.

### PUSH r9/i9
- Opcode: mkX (mk0 for immediate 2nd argument)
- Length: 1 tryte (2 trytes for immediate 2nd argument)
- Description: Push given 9-trit value onto the stack. Stack pointer is incremented by 1.
- Flags: If low tryte of stack pointer overflows, STACK flag is set to 1.

### SHL r9
- Opcode: mlX
- Length: 1 tryte
- Description: Trits in given 9-trit register are shifted once to the left. If value does not overflow, has the effect of multiplying value in register by 3. Low trits are zeroed.
- Flags: No effect.
