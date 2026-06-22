#pragma once

#include "common/constants.h"
#include "common/t9.h"
#include "trike/AudioChannel.h"

#include <array>
#include <cstdint>
#include <vector>

namespace trike
{

class Memory;
class CPU;

class APU
{
public:
    APU() = delete;
    APU(Memory& memory, CPU& cpu);

    // run on trike startup
    void init();
    // do work for this tick - tick all channels and mix their outputs into audio buffer
    void tick();

    // get current contents of audio buffer - SDL uses this to feed stream
    int16_t const* get_audiobuffer_ptr() const;

private:
    // access to trike memory
    Memory& m_memory;
    // CPU access for sending interrupts
    CPU& m_cpu;

    int m_tick_count = 0;

    // do work required to generate an audio sample
    // call this 48000 times a second
    void generate_sample();

    // ringbuffer that app reads sound data from
    std::vector<int16_t> m_ringbuffer;
    // which sample are we writing to?
    size_t m_ringbuffer_index = 0;
    // a packet of silence - if APU is not ready to send a packet send silence instead
    std::vector<int16_t> m_silence;

    // app requests audio data in packets - the ringbuffer is several of these
    // which packet are we sending to app?
    mutable size_t m_app_packet_index = 0;
    // total packets sent to app - use this to ensure app doesn't run ahead of APU
    mutable size_t m_app_packet_count = 0;
    // keep track of total packets processed - this should always be greater than
    // number of packets sent to app
    size_t m_internal_packet_count = 0;
    size_t m_packet_index = 0;

    std::array<AudioChannel, 9> m_channels{{
        {m_memory, m_cpu, AudioChannelType::SQUARE, 0},
        {m_memory, m_cpu, AudioChannelType::SQUARE, 1},
        {m_memory, m_cpu, AudioChannelType::SAWTOOTH, 2},
        {m_memory, m_cpu, AudioChannelType::SAWTOOTH, 3},
        {m_memory, m_cpu, AudioChannelType::TRIANGLE, 4},
        {m_memory, m_cpu, AudioChannelType::TRIANGLE, 5},
        {m_memory, m_cpu, AudioChannelType::WAVEFORM, 6},
        {m_memory, m_cpu, AudioChannelType::WAVEFORM, 7},
        {m_memory, m_cpu, AudioChannelType::NOISE, 8}
    }};

};

}
