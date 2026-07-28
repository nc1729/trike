#include "app/devices/TrikeConsole.h"
#include "common/constants.h"

#include <cassert>
#include <string>
#include <string_view>

bool TrikeConsole::write_input_to_buffer(std::string_view input)
{
    // console owner should make sure strings don't overfill the buffer
    assert(input.length() <= 728);

    if (input.length() == 0)
    {
        // nothing to send
        return false;
    }

    if (!is_trike_ready())
    {
        // don't do anything unless device is not in use
        return false;
    }

    // send input string to buffer
    for (int i = 0; i < constants::Device::BUF_SIZE; ++i)
    {
        if (i < static_cast<int>(input.length()))
        {
            m_buffer[i] = t9(static_cast<int64_t>(input[i]));
        }
        else
        {
            // write zeroes over everything else
            m_buffer[i].zero();
        }
    }

    return true;
}

bool TrikeConsole::read_output_from_buffer(std::string& output)
{
    if (m_status != constants::Device::Status::TRIKE_WRITE_COMPLETE)
    {
        return false;
    }

    // fetch output string from buffer
    int output_length = 0;
    for (int i = 0; i < constants::Device::BUF_SIZE; ++i)
    {
        if (!m_buffer[i].is_zero())
        {
            output += static_cast<char>(m_buffer[i].get_value());
            ++output_length;
        }
        else
        {
            // found the end of the string in buffer
            break;
        }
    }

    // if output_length is zero, we have no output at all - boolean signals this to console's owner
    return (output_length != 0);
}