#include "app/App.h"
#include "app/AppWindow.h"
#include "app/DisassemblerWindow.h"
#include "common/constants.h"
#include "common/util.hpp"
#include "disasm/Disassembler.h"
#include "lib/imgui/imgui.h"

DisassemblerWindow::DisassemblerWindow(App& app) : AppWindow(app)
{

}

DisassemblerWindow::~DisassemblerWindow()
{

}

void DisassemblerWindow::draw()
{
    ImGui::Begin("Disassembler", &m_open);
    ImGui::Text("Start address: $");
    ImGui::SameLine();
    std::string start_addr_str = util::int_to_be_str(m_start_addr);
    ImGui::PushID("MemoryViewer::CurrentAddressInputText");
    bool start_addr_changed = ImGui::InputTextWithHint("", start_addr_str.c_str(), m_disasm_start_addr_buf, 7);
    ImGui::PopID();
    if (start_addr_changed && util::string_is_addr(m_disasm_start_addr_buf))
    {
        // ensure top two chars are always zero to make sure we stay in range
        m_disasm_start_addr_buf[0] = '0';
        m_disasm_start_addr_buf[1] = '0';

        // make trytes out of char buffer
        // use t9's string_view constructor and some C-style pointer magic
        t9 addr_low(m_disasm_start_addr_buf + 3);
        // make a smaller C-string by adding a \0
        char temp = m_disasm_start_addr_buf[3];
        m_disasm_start_addr_buf[3] = '\0';
        t9 addr_high(m_disasm_start_addr_buf);
        // fix our C-string
        m_disasm_start_addr_buf[3] = temp;

        m_start_addr = util::trytes_to_int(addr_low, addr_high);

        // ensure trytes don't run out of bounds
        if (m_start_addr + m_disasm_trytes_size > constants::Addr::WORK_RAM_END)
        {
            m_start_addr = constants::Addr::WORK_RAM_END - m_disasm_trytes_size;
        }
        
        disasm::Disassembler disassembler{ &(m_app.trike.debugger.memory()[m_start_addr]), m_disasm_trytes_size, m_start_addr};
        m_instrs = disassembler.disassemble();
    }

    // draw table
    ImGui::BeginTable("Disassembly table", 2);
    ImGui::TableSetupColumn("Address");
    ImGui::TableSetupColumn("Instruction");
    ImGui::TableHeadersRow();

    for (disasm::Instr const& instr : m_instrs)
    {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        std::string instr_addr = util::int_to_be_str(m_start_addr + instr.offset);
        ImGui::Text("$%s", instr_addr.c_str());

        ImGui::TableSetColumnIndex(1);
        ImGui::Text("%s", instr.str.c_str());
    }
    ImGui::EndTable();

    ImGui::End();
}