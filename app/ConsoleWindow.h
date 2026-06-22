#pragma once

#include "app/App.h"
#include "app/AppWindow.h"
#include "common/constants.h"

#include <cstdint>
#include <queue>
#include <string>

class ConsoleWindow : public AppWindow
{
public:
    ConsoleWindow(App& app);
    ~ConsoleWindow();

    // make ImGui draw calls here
    void draw() override;
private:

    // trike console might not accept input from app immediately
    // (maybe trike is writing to the console buffer)
    // have somewhere for input to go, and try sending it again later
    std::queue<std::string> m_console_input;
    // somewhere for output from trike to go - dump this into cout text box when drawing window
    std::string m_console_output;

    /*
    C-array buffers for ImGui text boxes
    */
    // console output text box buffer
    // have this as a view into the main output buffer
    char* m_cout_text_box_buffer;
    size_t m_cout_text_box_buffer_size = 1024 * 16;

    // trike output buffer
    // when it gets too large, clear it out, copy current console output text buffer into it and start filling again
    char* m_output_buffer;
    size_t m_output_buffer_max_size = 100 * m_cout_text_box_buffer_size;
    size_t m_output_buffer_index = 0;

    void copy_trike_output_to_text_buffers();
    void draw_output_text_box();

    // console input text box buffer
    char* m_cin_text_box_buffer;
    size_t m_cin_text_box_buffer_size = 700; // pick a size smaller than constants::Device::BUF_SIZE
    // returns true if input was supplied this frame
    bool draw_input_text_box();

    // fetch output from trike (if any) and manage internal buffers
    //void handle_trike_output();

    // on each draw call...
    // fetch output from trike, append it to main output buffer
    // if output buffer grows too large,  copy the last text_box_buf_size chars to the beginning

    

    

    void handle_trike_input();

    
};