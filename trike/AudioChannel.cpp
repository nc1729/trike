#include "common/Address.h"
#include "common/constants.h"
#include "common/util.hpp"
#include "trike/AudioChannel.h"
#include "trike/CPU.h"
#include "trike/Memory.h"

#include <cassert>
#include <cstdlib> // std::rand
#include <cmath> // std::floor
#include <algorithm>
#include <vector>

namespace trike
{

AudioChannel::AudioChannel(Memory& memory, CPU& cpu, AudioChannelType type, int number) :
    m_type{type},
    m_number{number},
    m_channel_addr{constants::Addr::AUDIO_CHANNELS + constants::APU::CHANNEL_SIZE * m_number},
    m_mode{AudioChannelMode::STOP},
    m_phase{AudioChannelPhase::OFF},
    m_memory{memory},
    m_cpu{cpu}
{
}

void AudioChannel::init()
{
    set_channel_type();
}

void AudioChannel::tick()
{
    // first get command trits, set by user
    int command = m_memory[m_channel_addr + constants::APU::CONTROL].get_low();
    switch (command)
    {
        case constants::APU::STOP:
            m_mode = AudioChannelMode::STOP;
            break;
        case constants::APU::PLAY:
            m_mode = AudioChannelMode::PLAY;
            break;
        case constants::APU::LOOP:
            m_mode = AudioChannelMode::LOOP;
            break;
        default:
            m_mode = AudioChannelMode::STOP;
            break;
    }

    if (m_mode == AudioChannelMode::STOP)
    {
        // do nothing
        return;
    }

    // now what we do this tick depends on phase
    if (m_phase == AudioChannelPhase::OFF)
    {
        // if we get here, we have been ordered to play
        // but we're not currently playing
        cache_channel_data();
        if (m_cache.attack_timer_ms != 0)
        {
            set_channel_phase(AudioChannelPhase::ATTACK);
        }
        else if (m_cache.sustain_timer_ms != 0)
        {
            set_channel_phase(AudioChannelPhase::SUSTAIN);
        }
        else if (m_cache.decay_timer_ms != 0)
        {
            // start playing DECAY phase
            set_channel_phase(AudioChannelPhase::DECAY);
        }
        else
        {
            // we've been told to play, but there's no sound to play
            set_channel_phase(AudioChannelPhase::OFF);
        }
    }

    if (m_phase == AudioChannelPhase::ATTACK)
    {
        if (m_phase_tick_count == m_cache.attack_timer_ticks)
        {
            cache_channel_data();
            set_channel_phase(AudioChannelPhase::SUSTAIN);
        }
        else
        {
            // get volume for this tick
            m_left_volume = m_cache.left_volume_level * (m_phase_tick_count + 1.0) / static_cast<double>(m_cache.attack_timer_ticks);
            m_right_volume = m_cache.right_volume_level * (m_phase_tick_count + 1.0) / static_cast<double>(m_cache.attack_timer_ticks);

            generate_sample();
            increment_timers();
        }
    }

    if (m_phase == AudioChannelPhase::SUSTAIN)
    {
        if (m_phase_tick_count == m_cache.sustain_timer_ticks)
        {
            cache_channel_data();
            set_channel_phase(AudioChannelPhase::DECAY);
        }
        else
        {
            // get volume for this tick
            m_left_volume = m_cache.left_volume_level;
            m_right_volume = m_cache.right_volume_level;

            generate_sample();
            increment_timers();
        }
    }

    if (m_phase == AudioChannelPhase::DECAY)
    {
        if (m_phase_tick_count == m_cache.decay_timer_ticks)
        {
            if (m_mode == AudioChannelMode::PLAY)
            {
                // we've finished playing the note, and we should not repeat
                set_channel_phase(AudioChannelPhase::OFF);
                m_memory[m_channel_addr + constants::APU::CONTROL].set_low(constants::APU::STOP);
                m_mode = AudioChannelMode::STOP;

                // send an interrupt to signal to CPU that we're ready for more
                int8_t const priority = constants::APU::INTERRUPT_PRIORITY;
                int const interrupt_number = constants::Interrupt::Type::audio_channel_ready_interrupt_num(m_number);
                m_cpu.raise_interrupt(interrupt_number, priority, constants::Interrupt::Pin::APU);
            }
            else if (m_mode == AudioChannelMode::LOOP)
            {
                // go back to ATTACK phase
                cache_channel_data();
                m_memory[m_channel_addr + constants::APU::CONTROL].set_low(constants::APU::LOOP);
                set_channel_phase(AudioChannelPhase::ATTACK);
            }
        }
        else
        {
            // get volume for this tick
            m_left_volume = m_cache.left_volume_level * (m_cache.decay_timer_ticks - m_phase_tick_count) / static_cast<double>(m_cache.decay_timer_ticks);
            m_right_volume = m_cache.right_volume_level * (m_cache.decay_timer_ticks - m_phase_tick_count) / static_cast<double>(m_cache.decay_timer_ticks);

            generate_sample();
            increment_timers();
        }
    }
}

void AudioChannel::cache_channel_data()
{
    m_cache.frequency = m_memory[m_channel_addr + constants::APU::FREQUENCY].get_value();
    if (m_cache.frequency <= 0) m_cache.frequency += 19683; // treat 0 as 19683Hz

    m_cache.left_volume_level_trits = m_memory[m_channel_addr + constants::APU::VOLUME].get_mid();
    if (m_cache.left_volume_level_trits < 0) m_cache.left_volume_level_trits += 27;
    m_cache.left_volume_level = constants::APU::volume_values[m_cache.left_volume_level_trits];

    m_cache.right_volume_level_trits = m_memory[m_channel_addr + constants::APU::VOLUME].get_low();
    if (m_cache.right_volume_level_trits < 0) m_cache.right_volume_level_trits += 27;
    m_cache.right_volume_level = constants::APU::volume_values[m_cache.right_volume_level_trits];

    m_cache.attack_timer_ms = m_memory[m_channel_addr + constants::APU::ATTACK_TIME].get_unsigned_value();
	m_cache.attack_timer_ticks = m_cache.attack_timer_ms * constants::APU::SAMPLES_PER_MS;
    m_cache.sustain_timer_ms = m_memory[m_channel_addr + constants::APU::SUSTAIN_TIME].get_unsigned_value();
    m_cache.sustain_timer_ticks = m_cache.sustain_timer_ms * constants::APU::SAMPLES_PER_MS;
    m_cache.decay_timer_ms = m_memory[m_channel_addr + constants::APU::DECAY_TIME].get_unsigned_value();
    m_cache.decay_timer_ticks = m_cache.decay_timer_ms * constants::APU::SAMPLES_PER_MS;

    if (m_type == AudioChannelType::SQUARE)
    {
        // get the duty cycle
        int duty_trit = m_memory[m_channel_addr + constants::APU::DATA_LOW].get_trit(0);
        if (duty_trit == constants::APU::DUTY_ONE_HALF)
        {
            m_cache.m_duty_cycle = 1.0 / 2.0;
        }
        else if (duty_trit == constants::APU::DUTY_ONE_THIRD)
        {
            m_cache.m_duty_cycle = 1.0 / 3.0;
        }
        else if (duty_trit == constants::APU::DUTY_ONE_QUART)
        {
            m_cache.m_duty_cycle = 1.0 / 4.0;
        }
        else
        {
            assert(true); // should be impossible to get here...
            m_cache.m_duty_cycle = 1.0 / 2.0;
        }
    }
    else if (m_type == AudioChannelType::WAVEFORM)
    {
        refresh_waveform();
    }

    set_channel_type();
}

void AudioChannel::refresh_waveform()
{
    t9 waveform_ptr_low = m_memory[m_channel_addr + constants::APU::DATA_LOW];
    t9 waveform_ptr_high = m_memory[m_channel_addr + constants::APU::DATA_HIGH];
    int sample_addr = util::trytes_to_int_addr(waveform_ptr_low, waveform_ptr_high);
    for (int i = 0; i < 9; ++i)
    {
        m_cache.waveform_values[3 * i] = static_cast<double>(m_memory[sample_addr + i].get_high()) / 13.0;
        m_cache.waveform_values[3 * i + 1] = static_cast<double>(m_memory[sample_addr + i].get_mid()) / 13.0;
        m_cache.waveform_values[3 * i + 2] = static_cast<double>(m_memory[sample_addr + i].get_low()) / 13.0;
    }
}

void AudioChannel::set_channel_type()
{
    // set control tryte high trits
    int channel_type = 0;
    switch (m_type)
    {
        case AudioChannelType::SQUARE:
            channel_type = constants::APU::SQUARE;
            break;
        case AudioChannelType::SAWTOOTH:
            channel_type = constants::APU::SAWTOOTH;
            break;
        case AudioChannelType::TRIANGLE:
            channel_type = constants::APU::TRIANGLE;
            break;
        case AudioChannelType::WAVEFORM:
            channel_type = constants::APU::WAVEFORM;
            break;
        case AudioChannelType::NOISE:
            channel_type = constants::APU::NOISE;
            break;
    }

    m_memory[m_channel_addr + constants::APU::CONTROL].set_high(channel_type);
}

void AudioChannel::set_channel_phase(AudioChannelPhase phase)
{
    m_phase = phase;
    m_phase_tick_count = 0;
    m_ms_tick_count = 0;
    int phase_trits = 0;
    switch (phase)
    {
        case AudioChannelPhase::OFF:
            m_phase_ms_remaining = 0;
            phase_trits = constants::APU::QUIET;
            break;
        case AudioChannelPhase::ATTACK:
            m_phase_ms_remaining = m_cache.attack_timer_ms;
            phase_trits = constants::APU::ATTACK;
            break;
        case AudioChannelPhase::SUSTAIN:
            m_phase_ms_remaining = m_cache.sustain_timer_ms;
            phase_trits = constants::APU::SUSTAIN;
            break;
        case AudioChannelPhase::DECAY:
            m_phase_ms_remaining = m_cache.decay_timer_ms;
            phase_trits = constants::APU::DECAY;
            break;
        default:
            m_phase_ms_remaining = 0;
            phase_trits = constants::APU::QUIET;
            break;
    }
    m_memory[m_channel_addr + constants::APU::CONTROL].set_mid(phase_trits);
}

void AudioChannel::increment_timers()
{
    ++m_note_tick_count;
    ++m_phase_tick_count;
    ++m_ms_tick_count;
    if (m_ms_tick_count == constants::APU::SAMPLES_PER_MS)
    {
        m_ms_tick_count = 0;
        --m_phase_ms_remaining;
        m_memory[m_channel_addr + constants::APU::COUNTER] = t9(m_phase_ms_remaining);
    }
}


void AudioChannel::generate_sample()
{
    double sample = 0.0;
    switch (m_type)
    {
        case AudioChannelType::SQUARE:
			sample = square(static_cast<double>(m_cache.frequency) * m_note_tick_count / constants::APU::TICKS_PER_SECOND, m_cache.m_duty_cycle);
            break;
        case AudioChannelType::TRIANGLE:
			sample = triangle(static_cast<double>(m_cache.frequency) * m_note_tick_count / constants::APU::TICKS_PER_SECOND);
            break;
        case AudioChannelType::SAWTOOTH:
			sample = sawtooth(static_cast<double>(m_cache.frequency) * m_note_tick_count / constants::APU::TICKS_PER_SECOND);
            break;
        case AudioChannelType::WAVEFORM:
            sample = waveform(static_cast<double>(m_cache.frequency) * m_note_tick_count / constants::APU::TICKS_PER_SECOND);
            break;
        case AudioChannelType::NOISE:
			sample = noise(static_cast<double>(m_cache.frequency) * m_note_tick_count / constants::APU::TICKS_PER_SECOND);
            break;
    }

    m_sample_left = m_left_volume * sample;
    m_sample_right = m_right_volume * sample;
}

double AudioChannel::square(double x, double duty)
{
    // clamp x to be between 0 and 1
    assert(x >= 0.0);
    x -= static_cast<int>(x);

    assert(duty >= 0.0 && duty <= 1.0);

    if (x <= duty)
    {
        return 1.0;
    }
    else
    {
        return -1.0;
    }
}

double AudioChannel::triangle(double x)
{
    // clamp x to be between 0 and 1
    assert(x >= 0.0);
    x -= static_cast<int>(x);

    if (x <= 0.25)
    {
        return 4.0 * x;
    }
    else if (x <= 0.75)
    {
        return 2.0 - 4.0 * x;
    }
    else
    {
        return -4.0 + 4.0 * x ;
    }
}

double AudioChannel::sawtooth(double x)
{
    // clamp x to be between 0 and 1
    assert(x >= 0.0);
    x -= static_cast<int>(x);

    if (x <= 0.5)
    {
        return 2.0 * x;
    }
    else
    {
        return -2.0 + 2.0 * x;
    }
}

double AudioChannel::waveform(double x)
{
    // clamp x to be between 0 and 1
    assert(x >= 0.0);
    x -= static_cast<int>(x);

    int sample_index = static_cast<int>(std::floor(27 * x));

    return m_cache.waveform_values[sample_index];
}

double AudioChannel::noise(double x)
{
    (void)x; // appease -Werror=unused_parameter
    // obviously not the highest quality randomness but it'll do
    return static_cast<double>(std::rand()) / static_cast<double>(RAND_MAX);
}
}