#include "app/App.h"
#include "app/DebuggerWindow.h"
#include "common/constants.h"
#include "common/util.hpp"
#include "disasm/Disassembler.h"
#include "lib/imgui/imgui.h"
#include "trike/Debugger.h"

#include <array>
#include <format>
#include <string>

DebuggerWindow::DebuggerWindow(App& app) : AppWindow(app), m_debugger{m_app.trike.debugger}
{
}

DebuggerWindow::~DebuggerWindow()
{

}

void DebuggerWindow::draw()
{
    trike::CPU::State cpu_state = m_debugger.get_cpu_state();

    std::string cpu_state_string;
    switch (cpu_state)
    {
        case trike::CPU::State::OFF:
            cpu_state_string = "OFF";
            break;
        case trike::CPU::State::RUNNING:
            cpu_state_string = "ON";
            break;
        case trike::CPU::State::SLEEP:
            cpu_state_string = "SLEEP";
            break;
        case trike::CPU::State::DEBUG:
            cpu_state_string = "DEBUG";
            break;
        case trike::CPU::State::CRASH:
            cpu_state_string = "CRASH";
            break;
    }

    ImGui::Begin("Debugger", &m_open, ImGuiWindowFlags_None);
    ImGui::Text("CPU state: %s", cpu_state_string.c_str());

    if (m_looping)
    {
        ImGui::SameLine();
        ImGui::Text("   LOOPING");
    }

    if (cpu_state == trike::CPU::State::DEBUG)
    {
        if (ImGui::Button("Stop debugging"))
        {
            m_app.trike.stop_debug();
        }
    }
    else if (cpu_state == trike::CPU::State::RUNNING)
    {
        if (ImGui::Button("Start debugging"))
        {
            m_app.trike.start_debug();
        }
    }
    else if (cpu_state == trike::CPU::State::SLEEP)
    {
        if (ImGui::Button("Start debugging"))
        {
            m_app.trike.start_debug();
        }
    }
    else if (cpu_state == trike::CPU::State::OFF)
    {
        if (ImGui::Button("Start trike with debugger"))
        {
            m_app.start_trike(true);
        }
    }
    else if (cpu_state == trike::CPU::State::CRASH)
    {
        if (ImGui::Button("Restart trike with debugger"))
        {
            m_app.start_trike(true);
        }
    }

    ImGui::BeginDisabled(cpu_state != trike::CPU::State::DEBUG);

    ImGui::BeginDisabled(m_looping);
    if (ImGui::Button("Step") && cpu_state == trike::CPU::State::DEBUG)
    {
        m_prev_PC = m_debugger.get_PC();
        m_app.trike.tick();
    }
    ImGui::EndDisabled();

    ImGui::SameLine();
    if (cpu_state == trike::CPU::State::DEBUG)
    {
        if (m_looping)
        {
            if (ImGui::Button("Pause"))
            {
                m_looping = false;
            }
        }
        else
        {
            if (ImGui::Button("Loop"))
            {
                m_looping = true;
            }
        }
    }

    draw_registers();
    draw_special_regs();
    draw_flags();

    if (m_looping)
    {
        bool hit_breakpoint = false;
        // run up to 100,000 ticks per frame
        m_debugger.start_loop(100'000, hit_breakpoint);
        if (hit_breakpoint)
        {
            // if we hit a breakpoint, stop looping
            m_looping = false;
        }
    }

    ImGui::EndDisabled();

    draw_breakpoint_dialog();
    
    ImGui::End();
}

void DebuggerWindow::draw_registers()
{
    ImGui::SeparatorText("Registers");
    ImGui::BeginTable("Registers", 4, ImGuiTableFlags_Borders);

    for (int row = 0; row < 13; ++row)
    {
        int reg_index = row + 1;
        ImGui::TableNextRow();

        // draw high register name
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("%cH:", constants::tas::reg_chars[reg_index]);

        // draw high register text box
        ImGui::TableSetColumnIndex(1);
        t9& high = m_debugger.get_reg(-reg_index);
        std::string high_str = high.get_str();
        // to allow editing of text boxes to edit reg values, generate char buffers to hold user-input values
        char high_buf[4] = { high_str[0], high_str[1], high_str[2], '\0' };
        // draw text box
        std::string high_box_id = std::format("DebuggerWindow::{0}H", constants::tas::reg_chars[reg_index]);
        ImGui::PushID(high_box_id.c_str());
        bool high_modified = ImGui::InputTextWithHint("", high_str.c_str(), high_buf, 4);
        ImGui::PopID();
        if (high_modified)
        {
            try
            {
                high = t9(high_buf);
            }
            catch (std::invalid_argument&)
            {
                // do nothing if input is invalid
            }
        }

        // draw low register name
        ImGui::TableSetColumnIndex(2);
        ImGui::Text("%cL:", constants::tas::reg_chars[reg_index]);

        // draw low register text box
        ImGui::TableSetColumnIndex(3);
        t9& low = m_debugger.get_reg(reg_index);
        std::string low_str = low.get_str();
        // to allow editing of text boxes to edit reg values, generate char buffers to hold user-input values
        char low_buf[4] = { low_str[0], low_str[1], low_str[2], '\0' };
        // draw text box
        std::string low_box_id = std::format("DebuggerWindow::{0}L", constants::tas::reg_chars[reg_index]);
        ImGui::PushID(low_box_id.c_str());
        bool low_modified = ImGui::InputTextWithHint("", low_str.c_str(), low_buf, 4);
        ImGui::PopID();
        if (low_modified)
        {
            try
            {
                low = t9(low_buf);
            }
            catch (std::invalid_argument&)
            {
                // do nothing if input is invalid
            }
        }
    }

    ImGui::EndTable();
}

void DebuggerWindow::draw_special_regs()
{
    ImGui::BeginTable("Special regs", 3);
    ImGui::TableNextRow();
    //ImGui::PushItemWidth(m_window_width / 4);

    ImGui::TableSetColumnIndex(0);
    int& pc = m_debugger.get_PC();
    std::string pc_str = util::int_to_be_str(pc);
    char pc_buf[7] = { pc_str[0], pc_str[1], pc_str[2], pc_str[3], pc_str[4], pc_str[5], '\0' };
    bool pc_modified = ImGui::InputTextWithHint("PC", pc_str.c_str(), pc_buf, 7);
    if (pc_modified)
    {
        try
        {
            int new_pc = util::septavingt_str_to_int(pc_buf);
            // make sure PC stays in bounds (between $00MMMM-00mmmm)
            std::array<t9, 2> pc_trytes = util::int_to_trytes(new_pc);
            pc = pc_trytes[0].get_value() + 19683 * pc_trytes[1].get_low();
        }
        catch (std::invalid_argument&)
        {
            // do nothing if input is invalid
        }
    }

    ImGui::TableSetColumnIndex(1);
    t9& sp_low = m_debugger.get_SP_low();
    t9& sp_high = m_debugger.get_SP_high();

    std::string sp_str = sp_high.get_str() + sp_low.get_str();
    char sp_buf[7] = { sp_str[0], sp_str[1], sp_str[2], sp_str[3], sp_str[4], sp_str[5], '\0' };
    bool sp_modified = ImGui::InputTextWithHint("SP", sp_str.c_str(), sp_buf, 7);
    if (sp_modified)
    {
        try
        {
            sp_high = t9(sp_str.substr(0, 3));
            sp_low = t9(sp_str.substr(3, 3));
        }
        catch (std::invalid_argument&)
        {
            // do nothing if input is invalid
        }
    }

    if (!m_looping)
    {
        std::vector<t9> instr_trytes;
        for (int addr = m_prev_PC; addr < m_prev_PC + 7; ++addr)
        {
            instr_trytes.push_back(m_debugger.memory()[addr]);
        }
        disasm::Disassembler disassembler(&(m_debugger.memory()[m_prev_PC]), 7, m_prev_PC);
        std::vector<disasm::Instr> instrs = disassembler.disassemble();

        if (!instrs.empty())
        {
            ImGui::TableSetColumnIndex(2);
            ImGui::Text("PREV: %s", instrs[0].str.c_str());
        }
    }

    /*
    ImGui::TableSetColumnIndex(2);
    t9& prev = m_debugger.get_prev_opcode();
    std::string prev_str = prev.get_str();
    ImGui::Text("PREV: %s", prev_str.c_str());
    */

    //ImGui::PopItemWidth();
    ImGui::EndTable();
}

void DebuggerWindow::draw_flags()
{
    ImGui::SeparatorText("Flags");
    
    ImGui::Text("SIGN: %d CARRY: %d STACK: %d PRIORITY: %d",
        m_debugger.get_sign_flag(), m_debugger.get_carry_flag(),
        m_debugger.get_stack_flag(), m_debugger.get_priority());
}

void DebuggerWindow::draw_breakpoint_dialog()
{
    ImGui::SeparatorText("Breakpoints");

    ImGui::InputText(" ", m_new_breakpoint_addr_buf, ImGuiInputTextFlags_EnterReturnsTrue);

    ImGui::PushID("DebuggerWindow::New breakpoint");
    if (ImGui::Button("New breakpoint"))
    {
        if (util::string_is_addr(m_new_breakpoint_addr_buf))
        {
            int new_breakpoint = util::septavingt_str_to_int(m_new_breakpoint_addr_buf);
            m_debugger.add_breakpoint(new_breakpoint);
            m_app.settings.breakpoints[new_breakpoint] = true;
        }
    }
    ImGui::PopID();

    ImGui::BeginTable("Breakpoints", 3);
    std::map<int, bool> current_breakpoints = m_debugger.get_breakpoints();
    int button_index = 0;
    for (auto const& [addr, active] : current_breakpoints)
    {
        ImGui::TableNextRow();

        ImGui::TableSetColumnIndex(0);
        ImGui::Text("$%s", util::int_to_be_str(addr).c_str());

        ImGui::TableSetColumnIndex(1);
        if (active)
        {
            ImGui::PushID(std::format("DebuggerWindow::Disable{0}", button_index).c_str());
            if (ImGui::Button("Disable"))
            {
                m_debugger.disable_breakpoint(addr);
                m_app.settings.breakpoints[addr] = false;
            }
            ImGui::PopID();
            ++button_index;
        }
        else
        {
            ImGui::PushID(std::format("DebuggerWindow::Enable{0}", button_index).c_str());
            if (ImGui::Button("Enable"))
            {
                m_debugger.enable_breakpoint(addr);
                m_app.settings.breakpoints[addr] = true;
            }
            ImGui::PopID();
            ++button_index;
        }

        ImGui::TableSetColumnIndex(2);
        ImGui::PushID(std::format("DebuggerWindow::Remove{0}", button_index).c_str());
        if (ImGui::Button("Remove"))
        {
            m_debugger.remove_breakpoint(addr);
            m_app.settings.breakpoints.erase(addr);
        }
        ImGui::PopID();
        ++button_index;
    }
    ImGui::EndTable();
}