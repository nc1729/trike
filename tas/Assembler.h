#pragma once

#include <map>
#include <string>

#include "lib/nlohmann/json.hpp"
#include "tas/TASObjectFile.h"
#include "tas/Node.h"

namespace tas
{

class Assembler
{
public:
    Assembler(FileNode* tree) : m_file_tree{tree} {};
    TASObjectFile assemble();
private:
    FileNode* m_file_tree;
    // data structure to store assembled file data
    TASObjectFile m_assembled_file;

    // relative offset to start of this file
    // used for jump destinations - update with instructions/strings' length
    int64_t m_offset = 0;

    /*
    helper functions for subnodes on tree
    */
    // ConstNodes should have one child - their value (or label)
    // append their value/label to internal map
    // error if already defined
    void assemble_const(Node* cnode);
    // DestNodes mark a jump destination - add the given label to internal map
    // with the current offset from start of file
    void assemble_dest(Node* dnode);
    // ValNodes can be longs or shorts (integers at top level get cast to longs)
    // generate their septavingtesmal representations and write to output trytes
    void assemble_value(Node* vnode);
    // StringNodes' string chars are converted to their ASCII equivalent ints
    // they are then converted to trytes and appended to assembly (with a final \0 char)
    void assemble_string(Node* snode);
    // each instruction gets converted into one or more trytes of machine code
    // any labels in instructions are copied verbatim with [] for short args, {} for long args
    // these must be resolved by the linker
    void assemble_instr(Node* inode);

    /*
    instruction helper functions
    - these check a given instruction has correct number and type of arguments
    - then creates machine code representation
    */
    void assemble_ADC(InstrNode* inode);
    void assemble_ADD(InstrNode* inode);
    void assemble_AND(InstrNode* inode);
    void assemble_BREAK(InstrNode* inode);
    void assemble_CMP(InstrNode* inode);
    void assemble_CPZ(InstrNode* inode);
    void assemble_DBG(InstrNode* inode);
    void assemble_DEC(InstrNode* inode);
    void assemble_GFL(InstrNode* inode);
    void assemble_GPC(InstrNode* inode);
    void assemble_GSTK(InstrNode* inode);
    void assemble_HLT(InstrNode* inode);
    void assemble_INC(InstrNode* inode);
    void assemble_JMP(InstrNode* inode);
    void assemble_JPH(InstrNode* inode);
    void assemble_LOAD(InstrNode* inode);
    void assemble_NAND(InstrNode* inode);
    void assemble_NEXT(InstrNode* inode);
    void assemble_NOP(InstrNode* inode);
    void assemble_NOR(InstrNode* inode);
    void assemble_NOT(InstrNode* inode);
    void assemble_OR(InstrNode* inode);
    void assemble_PEEK(InstrNode* inode);
    void assemble_PHF(InstrNode* inode);
    void assemble_PJP(InstrNode* inode);
    void assemble_POP(InstrNode* inode);
    void assemble_PPF(InstrNode* inode);
    void assemble_PREV(InstrNode* inode);
    void assemble_PRI(InstrNode* inode);
    void assemble_PUSH(InstrNode* inode);
    void assemble_RFI(InstrNode* inode);
    void assemble_SAVE(InstrNode* inode);
    void assemble_SBC(InstrNode* inode);
    void assemble_SCN(InstrNode* inode);
    void assemble_SCP(InstrNode* inode);
    void assemble_SCZ(InstrNode* inode);
    void assemble_SET(InstrNode* inode);
    void assemble_SFL(InstrNode* inode);
    void assemble_SHL(InstrNode* inode);
    void assemble_SHR(InstrNode* inode);
    void assemble_SLEEP(InstrNode* inode);
    void assemble_SKN(InstrNode* inode);
    void assemble_SKP(InstrNode* inode);
    void assemble_SKZ(InstrNode* inode);
    void assemble_SSN(InstrNode* inode);
    void assemble_SSP(InstrNode* inode);
    void assemble_SSTK(InstrNode* inode);
    void assemble_SSZ(InstrNode* inode);
    void assemble_SUB(InstrNode* inode);
    void assemble_TADD(InstrNode* inode);
    void assemble_TJMP(InstrNode* inode);
    void assemble_TMUL(InstrNode* inode);
    void assemble_TOP(InstrNode* inode);
    void assemble_ZERO(InstrNode* inode);

    /*
    auxillary functions
    */
    // check arguments for an instruction are correct
    // throws if number of arguments is wrong or types aren't correct
    // expected is vector of vectors indicating allowed types for each argument
    // this is really inefficient but it'll do for now
    void arg_check(InstrNode* inode, std::vector<std::vector<NodeType>> const& expected);

    // instructions of the form ABC
    void assemble_no_arg_instr(InstrNode* inode, int opcode);

    // instructions of the form ABC XL
    void assemble_one_short_reg_instr(InstrNode* inode, int8_t subcode);

    // instructions of the form ABC XL/i9
    void assemble_one_short_arg_instr(InstrNode* inode, int8_t subcode);

    // instructions of the form ABC X
    void assemble_one_long_reg_instr(InstrNode* inode, int8_t subcode);

    // instructions of the form ABC X/i18
    void assemble_one_long_arg_instr(InstrNode* inode, int8_t subcode);

    // instructions of the form ABC XL, YH/i9
    void assemble_two_short_arg_instr(InstrNode* inode, int8_t family);

    // instructions of the form ABC X, Y/i18
    void assemble_two_long_arg_instr(InstrNode* inode, int8_t family);

};

}