#pragma once

#include <string>
#include <vector>

#include "app/App.h"
#include "app/AppWindow.h"
#include "common/Address.h"
#include "common/constants.h"

class MemoryWindow : public AppWindow
{
public:
    MemoryWindow(App& app);
    ~MemoryWindow();
    void draw();
private:
    // buffer for current address input
    char m_new_current_addr_buf[7] = "00MMMM";
    // display up to 729 trytes at once (possibly more?)
    // this is the current address we are looking at
    // $0xxxxM
    int m_current_addr = constants::Addr::ROM_START;

    std::vector<Address> m_shortcuts;
    std::vector<std::string> m_shortcut_combo_items;
    size_t m_shortcut_combo_index = 0;

    // address for editing
    // buffer for edited address input
    char m_new_edited_addr_buf[7] = "00MMMM";
    // select address to edit - can choose what to write there with a combo box
    int m_edited_addr = constants::Addr::ROM_START;
    std::vector<std::string> m_edit_addr_combo_items;
    size_t m_edit_addr_combo_index = 0;

    enum class EditType
    {
        TRYTE, // 9-trit tryte
        ADDR, // 18-trit address (six septavingt chars)
        SHORT_INT, // 9-trit signed integer
        //SHORT_UINT, // 9-trit unsigned integer
        LONG_INT, // 18-trit signed integer
        //LONG_UINT, // 18-trit unsigned integer
        CHAR, // ASCII char
        STRING // ASCII string
    };
    EditType m_edit_type = EditType::TRYTE;
    std::vector<EditType> m_edit_type_list;

    void edit_tryte();
    char m_edit_tryte_buf[4] = "000";

    void edit_addr();
    char m_edit_addr_buf[7] = "000000";

    void edit_short_int();
    int m_edit_short_int_val = 0;

    void edit_long_int();
    int m_edit_long_int_val = 0;

    void edit_char();
    char m_edit_char_buf[2] = "0";

    void edit_string();
    static int const STRING_BUF_LEN = 271;
    char m_edit_string_buf[STRING_BUF_LEN]; // 10*27 chars per string
};