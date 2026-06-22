#pragma once

#include <map>
#include <string>
#include <vector>

#include "lib/nlohmann/json.hpp"
#include "tas/TASObjectFile.h"
#include "tas/Node.h"

namespace tas
{

class Linker
{
public:
    Linker(std::vector<TASObjectFile>& obj_files, int start_addr) :
        m_obj_files{obj_files}, m_start_addr{start_addr} {}

    bool link();

    std::string link_to_ternary();

private:
    std::vector<TASObjectFile>& m_obj_files;
    int m_start_addr = 0;

    nlohmann::json m_diskmap;

    // TASObjectFile containing "main:" jump label is moved to the front of the queue
    // all offsets are relative to this file; start file is assembled first
    // if no start file is found, the files are assembled in order of argument
    void sort_obj_files();

    // if we have a single file without a main jump label we can unambiguously
    // assume we begin at the beginning - flag if this occurs so we can do this
    bool m_no_main_found = false;

    // metadata from obj files
    // collect all jump destination offsets (as integers) from input obj files
    // offsets are relative to start jump label
    void get_jump_dests();
    std::map<std::string, std::map<std::string, int>> m_local_dests;
    std::map<std::string, int> m_global_dests;
    // collect all const declarations from input obj files
    void get_consts();
    std::map<std::string, std::map<std::string, std::string>> m_local_consts;
    std::map<std::string, std::string> m_global_consts;

    // convert stored asm string in obj to raw trytes using label definitions
    // in consts and dests
    void link_obj(TASObjectFile& obj_file);
    
    // labels can be arithmetic expressions containing one or more labels
    // this helper method expands these using already found definitions
    int parse_label(std::string const& label, std::string const& filename);
    std::vector<std::string> m_label_stack;
    int expand_label(LabelNode* lnode, std::string const& filename);
    int expand_binary(BinaryNode* bnode, std::string const& filename);
    int expand_paren(ParenNode* pnode, std::string const& filename);
    int expand_unary(UnaryNode* unode, std::string const& filename);
};
}