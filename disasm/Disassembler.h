#pragma once

#include "common/Address.h"
#include "common/t9.h"
#include "disasm/Instr.h"

#include <optional>
#include <string>
#include <vector>

namespace disasm
{

class Disassembler
{
public:
    //Disassembler(std::string_view input, Address const& start_addr);
    // allow construction from pre-made vector of trytes
    //Disassembler(std::vector<t9> const& trytes, Address const& start_addr);

    Disassembler(t9* start, int size, Address const& start_addr);

    std::vector<Instr> disassemble();

    // once disassembly is complete can optionally pretty-print the list
    std::string print();

private:
    Address m_start_addr;
    //std::vector<t9> m_input_trytes;
    int m_index = 0;
    int m_prev_index = 0;
    int m_size = 0;
    t9* m_start = nullptr;
    t9 m_opcode;

    std::vector<Instr> m_output;

    /*
    disassembly methods
    */
    void misc_long(int arg1, int arg2);
    void set_long(int arg1, int arg2);
    void trit_add(int arg1, int arg2);
    void jump_and_push(int arg1, int arg2);
    void trit_nor(int arg1, int arg2);
    void trit_nand(int arg1, int arg2);
    void top_const_op(int arg1, int arg2);
    void save_long(int arg1, int arg2);
    void save_short(int arg1, int arg2);
    void cmp_long(int arg1, int arg2);
    void sub_with_carry(int arg1, int arg2);
    void sub(int arg1, int arg2);
    void misc(int arg1, int arg2);
    void ternary_jump(int arg2);
    void add(int arg1, int arg2);
    void add_with_carry(int arg1, int arg2);
    void cmp_short(int arg1, int arg2);
    void load_short(int arg1, int arg2);
    void load_long(int arg1, int arg2);
    void top_var_op(int arg1, int arg2);
    void trit_and(int arg1, int arg2);
    void trit_or(int arg1, int arg2);
    void jump(int arg1, int arg2);
    void trit_mul(int arg1, int arg2);
    void set_short(int arg1, int arg2);
    void misc_short(int arg1, int arg2);

    /*
    helper methods
    */
    std::optional<t9> next();
    // get next two trytes if they're available
    // return true if they are, otherwise add DATA trytes to output and return false
    bool next_i18(int index, t9& low, t9& high);
    // get next trytes if they're available
    // return true if they are, otherwise add DATA trytes to output and return false
    bool next_trytes(int index, int number_of_trytes, std::vector<t9>& trytes);

    std::string get_long_reg(int index);
    std::string get_short_reg(int index);

};
}