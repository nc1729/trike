#include "app/App.h"
#include "app/ConsoleWindow.h"
#include "app/devices/TrikeConsole.h"
#include "lib/imgui/imgui.h"

#include <cassert>
#include <string>

ConsoleWindow::ConsoleWindow(App& app) : AppWindow(app)
{
    m_output_buffer = new char[m_output_buffer_max_size];
    for (size_t i = 0; i < m_output_buffer_max_size; ++i)
    {
        m_output_buffer[i] = '\0';
    }
    m_output_buffer_index = 0;

    m_cout_text_box_buffer = m_output_buffer;

    m_cin_text_box_buffer = new char[m_cin_text_box_buffer_size];
    for (size_t i = 0; i < m_cin_text_box_buffer_size; ++i)
    {
        m_cin_text_box_buffer[i] = '\0';
    }
}

ConsoleWindow::~ConsoleWindow()
{
    delete[] m_output_buffer;
    delete[] m_cin_text_box_buffer;
}

void ConsoleWindow::draw()
{
    ImGui::Begin("Console", &m_open);

    bool got_output = false;
    if (ImGui::IsWindowFocused() && m_app.trike.is_on())
    {
        got_output = m_app.console.read_output_from_buffer(m_console_output);
    }

    if (got_output)
    {
        copy_trike_output_to_text_buffers();
        // now we're done with the buffer, clear it up
        m_app.console.clear_buffer();
        m_app.console.set_idle();
    }

    draw_output_text_box();
    

    // draw input text box
    bool got_input = draw_input_text_box();

    if (got_input)
    {
        // stick it on the queue
        m_console_input.push(m_cin_text_box_buffer);
        // clear the input text buffer
        for (size_t i = 0; i < m_cin_text_box_buffer_size; ++i)
        {
            m_cin_text_box_buffer[i] = '\0';
        }
    }

    if (ImGui::IsWindowFocused() && m_app.trike.is_on())
    {
        if (m_console_input.empty())
        {
            // no input to send - ask trike for any output instead
            m_console_output.clear();
            m_app.console.send_write_request();
        }
        else
        {
            // we have input to send
            // try sending the next input in the queue to trike
            if (m_app.console.write_input_to_buffer(m_console_input.front()))
            {
                m_console_input.pop();
                m_app.console.send_read_request();
            }
        }
    }

    ImGui::End();
}

void ConsoleWindow::copy_trike_output_to_text_buffers()
{
    // does our output fit in the main text buffer?
    if (m_output_buffer_index + m_console_output.length() >= m_output_buffer_max_size)
    {
        // we have to rearrange everything
        // copy the textbox buffer to the start of the main buffer
        for (size_t i = 0; i < m_cout_text_box_buffer_size; ++i)
        {
            m_output_buffer[i] = m_cout_text_box_buffer[i];
        }

        // then append the new output
        for (size_t i = 0; i < m_console_output.length(); ++i)
        {
            m_output_buffer[m_cout_text_box_buffer_size + i] = m_console_output[i];
        }

        // then set pointers as necessary
        m_cout_text_box_buffer = m_output_buffer + m_console_output.length();
        m_output_buffer_index = m_cout_text_box_buffer_size + m_console_output.length();
    }
    else
    {
        // append new output to main buffer
        for (size_t i = 0; i < m_console_output.length(); ++i)
        {
            m_output_buffer[m_output_buffer_index + i] = m_console_output[i];
        }
        m_output_buffer_index += m_console_output.length();

        // set text box pointer as necessary
        if (m_output_buffer_index < m_cout_text_box_buffer_size)
        {
            m_cout_text_box_buffer = m_output_buffer;
        }
        else
        {
            m_cout_text_box_buffer = m_output_buffer + (m_output_buffer_index - m_cout_text_box_buffer_size);
        }
    }

    // sent our output out, so clear our copy of it
    m_console_output.clear();
}

void ConsoleWindow::draw_output_text_box()
{
    float footer_height = ImGui::GetFrameHeightWithSpacing();
    ImVec2 avail = ImGui::GetContentRegionAvail();
    ImGui::InputTextMultiline("##cout", m_cout_text_box_buffer, m_cout_text_box_buffer_size,
        ImVec2(avail.x, avail.y - footer_height),
        ImGuiInputTextFlags_ReadOnly | ImGuiInputTextFlags_WordWrap);
}

bool ConsoleWindow::draw_input_text_box()
{
    ImGui::Text(">>>: ");
    ImGui::SameLine();
    ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x);
    bool got_input = ImGui::InputText("##cin", m_cin_text_box_buffer, m_cin_text_box_buffer_size,
        ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::PopItemWidth();

    return got_input;
}

