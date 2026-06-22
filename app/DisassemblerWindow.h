#pragma once

#include "app/App.h"
#include "app/AppWindow.h"
#include "common/constants.h"
#include "disasm/Disassembler.h"

#include <vector>

class DisassemblerWindow : public AppWindow
{
public:
    DisassemblerWindow(App& app);
    ~DisassemblerWindow();

    // make ImGui draw calls here
    void draw() override;
private:
    // buffer for disassembly start address input
    char m_disasm_start_addr_buf[7] = "00MMMM";
    int m_start_addr = constants::Addr::ROM_START;

    std::vector<disasm::Instr> m_instrs;

    // only disassemble so many trytes at once
    int const m_disasm_trytes_size = 81;
};