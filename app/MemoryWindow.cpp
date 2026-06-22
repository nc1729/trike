#include <array>
#include <format>
#include <string>

#include "app/App.h"
#include "app/MemoryWindow.h"
#include "common/constants.h"
#include "common/util.hpp"
#include "lib/imgui/imgui.h"
#include "trike/Debugger.h"
#include "trike/Memory.h"

MemoryWindow::MemoryWindow(App& app) : AppWindow(app)
{
    // can probably do this all a little more smartly...
    m_shortcuts.emplace_back(constants::Addr::ROM_START);
    m_shortcuts.emplace_back(constants::Addr::STACK_START);
    m_shortcuts.emplace_back(constants::Addr::PPU_STATUS);
    m_shortcuts.emplace_back(constants::Addr::FRAME_COUNTER);
    m_shortcuts.emplace_back(constants::Addr::TILE_LAYER_0_OFFSET_X);
    m_shortcuts.emplace_back(constants::Addr::TILE_LAYER_0_OFFSET_Y);
    m_shortcuts.emplace_back(constants::Addr::DEVICE_STATUS);
    m_shortcuts.emplace_back(constants::Addr::DISK_CONTROL);
    m_shortcuts.emplace_back(constants::Addr::DISK_PAGE);
    m_shortcuts.emplace_back(constants::Addr::PALETTES);
    m_shortcuts.emplace_back(constants::Addr::TILE_BUFFER_0);
    m_shortcuts.emplace_back(constants::Addr::TILE_BUFFER_1);
    m_shortcuts.emplace_back(constants::Addr::TILE_BUFFER_2);
    m_shortcuts.emplace_back(constants::Addr::SPRITE_BUFFER);
    m_shortcuts.emplace_back(constants::Addr::AUDIO_CHANNELS);
    m_shortcuts.emplace_back(constants::Addr::DISK_INFO);
    m_shortcuts.emplace_back(constants::Addr::JUMP_TABLE_START);
    m_shortcuts.emplace_back(constants::Addr::DEVICE_BUFFERS);
    m_shortcuts.emplace_back(constants::Addr::DISK_BUFFER);
    m_shortcuts.emplace_back(constants::Addr::TILEMAP);
    m_shortcuts.emplace_back(constants::Addr::SPRITEMAP);
    m_shortcuts.emplace_back(constants::Addr::TRITMAP);
    m_shortcuts.emplace_back(constants::Addr::SYSTEM);
    m_shortcuts.emplace_back(constants::Addr::WORK_RAM);

    // set up UI strings for address shortcut combo box
    m_shortcut_combo_items.emplace_back(std::format("ROM START: ${0}", std::string(constants::Addr::ROM_START)));
    m_shortcut_combo_items.emplace_back(std::format("STACK START: ${0}", std::string(constants::Addr::STACK_START)));
    m_shortcut_combo_items.emplace_back(std::format("PPU STATUS: ${0}", std::string(constants::Addr::PPU_STATUS)));
    m_shortcut_combo_items.emplace_back(std::format("FRAME COUNTER: ${0}", std::string(constants::Addr::FRAME_COUNTER)));
    m_shortcut_combo_items.emplace_back(std::format("TILE LAYER 0 OFFSET X: ${0}", std::string(constants::Addr::TILE_LAYER_0_OFFSET_X)));
    m_shortcut_combo_items.emplace_back(std::format("TILE LAYER 0 OFFSET Y: ${0}", std::string(constants::Addr::TILE_LAYER_0_OFFSET_Y)));
    m_shortcut_combo_items.emplace_back(std::format("DEVICE STATUS: ${0}", std::string(constants::Addr::DEVICE_STATUS)));
    m_shortcut_combo_items.emplace_back(std::format("DISK CONTROL: ${0}", std::string(constants::Addr::DISK_CONTROL)));
    m_shortcut_combo_items.emplace_back(std::format("DISK PAGE: ${0}", std::string(constants::Addr::DISK_PAGE)));
    m_shortcut_combo_items.emplace_back(std::format("PALETTES: ${0}", std::string(constants::Addr::PALETTES)));
    m_shortcut_combo_items.emplace_back(std::format("TILE_BUFFER_0: ${0}", std::string(constants::Addr::TILE_BUFFER_0)));
    m_shortcut_combo_items.emplace_back(std::format("TILE_BUFFER_1: ${0}", std::string(constants::Addr::TILE_BUFFER_1)));
    m_shortcut_combo_items.emplace_back(std::format("TILE_BUFFER_2: ${0}", std::string(constants::Addr::TILE_BUFFER_2)));
    m_shortcut_combo_items.emplace_back(std::format("SPRITE_BUFFER: ${0}", std::string(constants::Addr::SPRITE_BUFFER)));
    m_shortcut_combo_items.emplace_back(std::format("AUDIO_CHANNELS: ${0}", std::string(constants::Addr::AUDIO_CHANNELS)));
    m_shortcut_combo_items.emplace_back(std::format("DISK INFO: ${0}", std::string(constants::Addr::DISK_INFO)));
    m_shortcut_combo_items.emplace_back(std::format("JUMP TABLE: ${0}", std::string(constants::Addr::JUMP_TABLE_START)));
    m_shortcut_combo_items.emplace_back(std::format("DEVICE BUFFERS: ${0}", std::string(constants::Addr::DEVICE_BUFFERS)));
    m_shortcut_combo_items.emplace_back(std::format("DISK BUFFER: ${0}", std::string(constants::Addr::DISK_BUFFER)));
    m_shortcut_combo_items.emplace_back(std::format("TILEMAP: ${0}", std::string(constants::Addr::TILEMAP)));
    m_shortcut_combo_items.emplace_back(std::format("SPRITEMAP: ${0}", std::string(constants::Addr::SPRITEMAP)));
    m_shortcut_combo_items.emplace_back(std::format("TRITMAP: ${0}", std::string(constants::Addr::TRITMAP)));
    m_shortcut_combo_items.emplace_back(std::format("SYSTEM: ${0}", std::string(constants::Addr::SYSTEM)));
    m_shortcut_combo_items.emplace_back(std::format("WORK RAM: ${0}", std::string(constants::Addr::WORK_RAM)));

    // set up UI strings for address edit combo box
    m_edit_addr_combo_items.emplace_back("Tryte");
    m_edit_addr_combo_items.emplace_back("Address");
    m_edit_addr_combo_items.emplace_back("9-trit integer");
    m_edit_addr_combo_items.emplace_back("18-trit integer");
    m_edit_addr_combo_items.emplace_back("ASCII char");
    m_edit_addr_combo_items.emplace_back("ASCII string (\\0 appended)");

    m_edit_type_list = { {EditType::TRYTE, EditType::ADDR, EditType::SHORT_INT,
        EditType::LONG_INT, EditType::CHAR, EditType::STRING} };

    for (int i = 0; i < STRING_BUF_LEN; ++i)
    {
        m_edit_string_buf[i] = '\0';
    }
}

MemoryWindow::~MemoryWindow()
{

}

void MemoryWindow::draw()
{
    /*
    memory view controls
    */
    ImGui::Begin("Memory viewer", &m_open);
    ImGui::Text("Address: $");
    ImGui::SameLine();
    std::string current_addr_str = util::int_to_be_str(m_current_addr);
    ImGui::PushID("MemoryViewer::CurrentAddressInputText");
    bool current_addr_changed = ImGui::InputTextWithHint("", current_addr_str.c_str(), m_new_current_addr_buf, 7);
    ImGui::PopID();
    if (current_addr_changed && util::string_is_addr(m_new_current_addr_buf))
    {
        // ensure top two chars are always zero to make sure we stay in range
        m_new_current_addr_buf[0] = '0';
        m_new_current_addr_buf[1] = '0';
        // and clamp last char to 'M' to make sure we begin at the start of a row
        m_new_current_addr_buf[5] = 'M';

        // make trytes out of char buffer
        // use t9's string_view constructor and some C-style pointer magic
        t9 addr_low(m_new_current_addr_buf + 3);
        // make a smaller C-string by adding a \0
        char temp = m_new_current_addr_buf[3];
        m_new_current_addr_buf[3] = '\0';
        t9 addr_high(m_new_current_addr_buf);
        // fix our C-string
        m_new_current_addr_buf[3] = temp;
        
        m_current_addr = util::trytes_to_int(addr_low, addr_high);
        // don't let display wrap around
        if (m_current_addr + 729 > constants::Addr::WORK_RAM_END)
        {
            m_current_addr = constants::Addr::WORK_RAM_END - 729;
        }
    }

    ImGui::SameLine();
    ImGui::Text("Jump to:");
    ImGui::SameLine();
    ImGui::PushID("MemoryViewer::JumpToCombo");
    bool new_item_selected = false;
    if (ImGui::BeginCombo("", m_shortcut_combo_items[m_shortcut_combo_index].c_str()))
    {
        for (int n = 0; n < m_shortcut_combo_items.size(); ++n)
        {
            bool const is_selected = (m_shortcut_combo_index == n);
            if (ImGui::Selectable(m_shortcut_combo_items[n].c_str(), is_selected))
            {
                new_item_selected = true;
                m_shortcut_combo_index = n;
            }

            if (is_selected)
            {
                ImGui::SetItemDefaultFocus();
            }
        }

        ImGui::EndCombo();
    }
    ImGui::PopID();

    if (new_item_selected)
    {
        // current address changes to new value from shortcut
        // make sure we jump to the start of a row
        std::array<t9, 2> new_addr = util::int_to_trytes(m_shortcuts[m_shortcut_combo_index]);
        m_current_addr = -13 + 27 * new_addr[0].get_mid() + 729 * new_addr[0].get_high() + 19683 * new_addr[1].get_value();
    }

    /*
    memory view display
    */
    ImGui::SeparatorText("Memory view");

    // draw big table to look into memory
    if (ImGui::BeginTable("Memory view", 30))
    {
        ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
        ImGui::TableSetupColumn("M", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("L");
        ImGui::TableSetupColumn("K");
        ImGui::TableSetupColumn("J");
        ImGui::TableSetupColumn("I");
        ImGui::TableSetupColumn("H");
        ImGui::TableSetupColumn("G");
        ImGui::TableSetupColumn("F");
        ImGui::TableSetupColumn("E");
        ImGui::TableSetupColumn("D");
        ImGui::TableSetupColumn("C");
        ImGui::TableSetupColumn("B");
        ImGui::TableSetupColumn("A");
        ImGui::TableSetupColumn("0");
        ImGui::TableSetupColumn("a");
        ImGui::TableSetupColumn("b");
        ImGui::TableSetupColumn("c");
        ImGui::TableSetupColumn("d");
        ImGui::TableSetupColumn("e");
        ImGui::TableSetupColumn("f");
        ImGui::TableSetupColumn("g");
        ImGui::TableSetupColumn("h");
        ImGui::TableSetupColumn("i");
        ImGui::TableSetupColumn("j");
        ImGui::TableSetupColumn("k");
        ImGui::TableSetupColumn("l");
        ImGui::TableSetupColumn("m");
        ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
        ImGui::TableSetupColumn("ASCII", ImGuiTableColumnFlags_WidthFixed);
        ImGui::TableHeadersRow();

        for (int row = 0; row < 27; ++row)
        {
            ImGui::TableNextRow();

            int row_start_addr = m_current_addr + 27 * row;
            std::vector<t9> row_trytes = m_app.trike.debugger.read_from_addr(row_start_addr, 27);

            // first column is current address plus row offset
            ImGui::TableSetColumnIndex(0);
            std::string row_addr = util::int_to_be_str(row_start_addr);
            ImGui::Text("$%s", row_addr.c_str());

            for (int tryte_index = 0; tryte_index < 27; ++tryte_index)
            {
                ImGui::TableSetColumnIndex(tryte_index + 1);
                ImGui::Text("%s", row_trytes[tryte_index].get_str().c_str());
            }

            // second-to-last column is current address plus row offset
            ImGui::TableSetColumnIndex(28);
            std::string row_end_addr = util::int_to_be_str(m_current_addr + 27 * row + 26);
            ImGui::Text("$%s", row_end_addr.c_str());

            // last column is ASCII string equivalent of the row
            ImGui::TableSetColumnIndex(29);
            std::string ascii_str;
            for (t9& tryte : row_trytes)
            {
                int tryte_val = tryte.get_value();
                if (tryte_val >= 32 && tryte_val < 256)
                {
                    ascii_str += static_cast<char>(tryte_val);
                }
                else
                {
                    // unprintable char
                    ascii_str += '.';
                }
            }
            ImGui::Text("%s", ascii_str.c_str());
        }

        ImGui::EndTable();
    }

    /*
    memory editor menu
    */
    ImGui::SeparatorText("Memory edit");

    ImGui::Text("Address to modify: $");
    ImGui::PushID("MemoryViewer::EditAddressInputText");
    std::string edited_addr_str = util::int_to_be_str(m_edited_addr);
    for (int i = 0; i < 6; ++i)
    {
        m_new_edited_addr_buf[i] = edited_addr_str[i];
    }
    bool edit_address_changed = ImGui::InputTextWithHint("", edited_addr_str.c_str(), m_new_edited_addr_buf, 7);
    ImGui::PopID();
    if (edit_address_changed)
    {
        if (util::string_is_addr(m_new_edited_addr_buf))
        {
            // fix top two trifles to '0' - any other addresses are invalid
            m_new_edited_addr_buf[0] = '0';
            m_new_edited_addr_buf[1] = '0';
            t9 addr_low(m_new_edited_addr_buf + 3);
            char temp = m_new_edited_addr_buf[3];
            m_new_edited_addr_buf[3] = '\0';
            t9 addr_high(m_new_edited_addr_buf);
            m_new_edited_addr_buf[3] = temp;
            m_edited_addr = util::trytes_to_int(addr_low, addr_high);
        }
    }

    ImGui::Text("Edit as:");
    ImGui::PushID("MemoryViewer::EditTypeCombo");
    if (ImGui::BeginCombo("", m_edit_addr_combo_items[m_edit_addr_combo_index].c_str()))
    {
        for (int n = 0; n < m_edit_addr_combo_items.size(); ++n)
        {
            bool const is_selected = (m_edit_addr_combo_index == n);
            if (ImGui::Selectable(m_edit_addr_combo_items[n].c_str(), is_selected))
            {
                m_edit_addr_combo_index = n;
            }
        }
        ImGui::EndCombo();
    }
    ImGui::PopID();

    m_edit_type = m_edit_type_list[m_edit_addr_combo_index];

    int step_length = 1;
    switch (m_edit_type)
    {
    case EditType::TRYTE:
        edit_tryte();
        break;
    case EditType::ADDR:
        edit_addr();
        step_length = 2;
        break;
    case EditType::SHORT_INT:
        edit_short_int();
        break;
    case EditType::LONG_INT:
        edit_long_int();
        step_length = 2;
        break;
    case EditType::CHAR:
        edit_char();
        break;
    case EditType::STRING:
        edit_string();
        break;
    }

    if (ImGui::Button("Next"))
    {
        // if we're editing addresses or long, jump 2 trytes
        m_edited_addr += step_length;
        if (m_edited_addr > constants::Addr::WORK_RAM_END)
        {
            // back to the start
            m_edited_addr = constants::Addr::ROM_START;
        }
    }

    /*
    ImGui::PushID("MemoryViewer::JumpToCombo");
    bool new_item_selected = false;
    if (ImGui::BeginCombo("", m_shortcut_combo_items[m_shortcut_combo_index].c_str()))
    {
        for (int n = 0; n < m_shortcut_combo_items.size(); ++n)
        {
            bool const is_selected = (m_shortcut_combo_index == n);
            if (ImGui::Selectable(m_shortcut_combo_items[n].c_str(), is_selected))
            {
                new_item_selected = true;
                m_shortcut_combo_index = n;
            }

            if (is_selected)
            {
                ImGui::SetItemDefaultFocus();
            }
        }

        ImGui::EndCombo();
    }
    ImGui::PopID();
    */


    ImGui::End();
}

void MemoryWindow::edit_tryte()
{
    ImGui::Text("New value:");
    std::string current_val_str = m_app.trike.debugger.memory()[m_edited_addr].get_str();
    ImGui::PushID("MemoryViewer::EditAsTryteInputText");
    bool current_val_changed = ImGui::InputTextWithHint("", current_val_str.c_str(), m_edit_tryte_buf, 4, ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::PopID();
    if (ImGui::Button("Set value"))
    {
        if (util::string_is_tryte(m_edit_tryte_buf))
        {
            t9 new_val(m_edit_tryte_buf);
            // set new value
            m_app.trike.debugger.memory()[m_edited_addr] = new_val;
        }
    }
}

void MemoryWindow::edit_addr()
{
    ImGui::Text("New value:");
    // get the big endian string value - swap trytes in memory around
    std::string current_val_str_low = m_app.trike.debugger.memory()[m_edited_addr].get_str();
    std::string current_val_str_high = m_app.trike.debugger.memory()[m_edited_addr + 1].get_str();
    std::string current_val_str = current_val_str_high + current_val_str_low;
    ImGui::PushID("MemoryViewer::EditAsAddrInputText");
    bool current_val_changed = ImGui::InputTextWithHint("", current_val_str.c_str(), m_edit_addr_buf, 7, ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::PopID();
    if (ImGui::Button("Set value"))
    {
        if (util::string_is_addr(m_edit_addr_buf))
        {
            t9 new_val_high(m_edit_addr_buf[0], m_edit_addr_buf[1], m_edit_addr_buf[2]);
            t9 new_val_low(m_edit_addr_buf[3], m_edit_addr_buf[4], m_edit_addr_buf[5]);
            // set new value - converting to little-endian
            m_app.trike.debugger.memory()[m_edited_addr] = new_val_low;
            m_app.trike.debugger.memory()[m_edited_addr + 1] = new_val_high;
        }
    }
}

void MemoryWindow::edit_short_int()
{
    ImGui::Text("New value:");
    int current_val = m_app.trike.debugger.memory()[m_edited_addr].get_value();
    ImGui::PushID("MemoryViewer::EditAsShortIntInputInt");
    ImGui::InputInt("", &m_edit_short_int_val, 1, 729);
    ImGui::PopID();

    if (ImGui::Button("Set value"))
    {
        t9 new_val(m_edit_short_int_val);
        // set new value
        m_app.trike.debugger.memory()[m_edited_addr] = new_val;
    }
}

void MemoryWindow::edit_long_int()
{
    ImGui::Text("New value:");
    int current_val = util::trytes_to_int(m_app.trike.debugger.memory()[m_edited_addr],
        m_app.trike.debugger.memory()[m_edited_addr + 1]);
    ImGui::PushID("MemoryViewer::EditAsLongIntInputInt");
    ImGui::InputInt("", &m_edit_long_int_val, 1, 729);
    ImGui::PopID();

    if (ImGui::Button("Set value"))
    {
        std::array<t9, 2> new_trytes = util::int_to_trytes(m_edit_long_int_val);
        // set new value
        m_app.trike.debugger.memory()[m_edited_addr] = new_trytes[0];
        m_app.trike.debugger.memory()[m_edited_addr + 1] = new_trytes[1];
    }
}

void MemoryWindow::edit_char()
{
    ImGui::Text("New value:");
    char current_val = static_cast<char>(m_app.trike.debugger.memory()[m_edited_addr].get_unsigned_value());
    std::string current_val_str;
    current_val_str += current_val;
    ImGui::PushID("MemoryViewer::EditAsCharInputText");
    ImGui::InputTextWithHint("", current_val_str.c_str(), m_edit_char_buf, 2, ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::PopID();
    if (ImGui::Button("Set value"))
    {
        try
        {
            t9 new_val(static_cast<int>(m_edit_char_buf[0]));
            // set new value
            m_app.trike.debugger.memory()[m_edited_addr] = new_val;
        }
        catch (const std::invalid_argument&)
        {
            // new value is no good - reset buffer to current address
            m_edit_char_buf[0] = current_val;
        }
    }
}

void MemoryWindow::edit_string()
{
    ImGui::Text("New value:");
    ImGui::PushID("MemoryViewer::EditAsStringInputText");
    ImGui::InputTextWithHint("", "Input string", m_edit_string_buf, STRING_BUF_LEN, ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::PopID();
    if (ImGui::Button("Set value"))
    {
        char c = '0';
        for (int i = 0; i < STRING_BUF_LEN && c != '\0'; ++i)
        {
            t9 new_val(static_cast<int>(m_edit_string_buf[i]));
            m_app.trike.debugger.memory()[m_edited_addr + i] = new_val;
        }
    }
}