#include "common/constants.h"
#include "trike/AudioChannel.h"
#include "trike/APU.h"

#include <algorithm>
#include <vector>

namespace trike
{

APU::APU(Memory& memory, CPU& cpu) :
    m_memory{memory},
    m_cpu{cpu}
{
    m_ringbuffer.resize(constants::APU::RINGBUFFER_SAMPLE_SIZE * 2);
    m_silence.resize(constants::APU::PACKET_SAMPLE_SIZE * 2);
    std::fill(m_silence.begin(), m_silence.end(), 0);
}

int16_t const* APU::get_audiobuffer_ptr() const
{
    // get the next packet in the ringbuffer, if it's ready
    int16_t const* ptr = nullptr;
    if (m_app_packet_count < m_internal_packet_count)
    {
        ptr = m_ringbuffer.data() + m_app_packet_index * constants::APU::PACKET_SAMPLE_SIZE * 2;
        ++m_app_packet_index;
        if (m_app_packet_index == constants::APU::RINGBUFFER_PACKET_SIZE)
        {
            m_app_packet_index = 0;
        }
        ++m_app_packet_count;
    }
    else
    {
        // we are not ready - send silence
        ptr = m_silence.data();
    }

    return ptr;
}

void APU::init()
{
    // start tick count at a different value to offset this tick from all other devices
    m_tick_count = 1;
    m_app_packet_count = 0;
    m_app_packet_index = 0;
    m_internal_packet_count = 0;
    m_ringbuffer_index = 0;

    for (AudioChannel& channel : m_channels)
    {
        channel.init();
    }
}

void APU::tick()
{
    ++m_tick_count;
    if (m_tick_count == constants::APU::TICK_RATE)
    {
        generate_sample();
        m_tick_count = 0;
    }
}

void APU::generate_sample()
{
    double mix_left = 0.0;
    double mix_right = 0.0;

    for (AudioChannel& channel : m_channels)
    {
        channel.tick();
        mix_left += channel.get_left();
        mix_right += channel.get_right();
    }
    
    if (mix_left > 32767.0)
    {
        mix_left = 32767.0;
    }
    else if (mix_left < -32768.0)
    {
        mix_left = -32768.0;
    }

    if (mix_right > 32767.0)
    {
        mix_right = 32767.0;
    }
    else if (mix_right < -32768.0)
    {
        mix_right = -32768.0;
    }

    m_ringbuffer[m_ringbuffer_index] = static_cast<int16_t>(mix_left);
    m_ringbuffer[m_ringbuffer_index + 1] = static_cast<int16_t>(mix_right);
    m_ringbuffer_index += 2;
    m_packet_index += 2;

    if (m_packet_index == constants::APU::PACKET_SAMPLE_SIZE * 2)
    {
        // keep track of completed packets
        ++m_internal_packet_count;
        m_packet_index = 0;
    }

    if (m_ringbuffer_index == constants::APU::RINGBUFFER_SAMPLE_SIZE * 2)
    {
        m_ringbuffer_index = 0;
    }
}


}