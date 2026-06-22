#pragma once

#include "app/App.h"
#include "app/AppWindow.h"
#include "trike/Debugger.h"

class DebuggerWindow : public AppWindow
{
public:
    DebuggerWindow(App& app);
    ~DebuggerWindow();

    // make ImGui draw calls here
    void draw();

private:
    trike::Debugger& m_debugger;
    void draw_registers();
    void draw_special_regs();
    void draw_flags();
    void draw_breakpoint_dialog();

    char m_new_breakpoint_addr_buf[7] = "00MMMM";
    bool m_looping = false;
    int m_prev_PC = 0;
};