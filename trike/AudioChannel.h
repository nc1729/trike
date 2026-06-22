#pragma once

#include "trike/CPU.h"
#include "trike/Memory.h"

#include <vector>

namespace trike
{

enum class AudioChannelType
{
    SQUARE, // square/pulse wave (with duty cycle)
    TRIANGLE, // triangle wave
    SAWTOOTH, // sawtooth wave
    WAVEFORM, // use 9 trytes as 27 3-trit samples for waveform
    NOISE // random noise
};

enum class AudioChannelMode
{
    STOP, // channel is off, no sound playing
    PLAY,
    LOOP
};

enum class AudioChannelPhase
{
    OFF,
    ATTACK,
    SUSTAIN,
    DECAY
};

class AudioChannel
{
public:
    AudioChannel(Memory& memory, CPU& cpu, AudioChannelType type, int number);

    // do work on trike startup
    void init();

    // if needed, generate a tick's worth of sound for this channel
    void tick();

    double get_left() const { return m_sample_left; }
    double get_right() const { return m_sample_right; }

private:
    // the type of audio this channel will play
    AudioChannelType m_type = AudioChannelType::SQUARE;

    // channel number
    int const m_number;

    // address of channel's control trytes
    int const m_channel_addr;

    // channel status - has the user told this channel to play?
    AudioChannelMode m_mode = AudioChannelMode::STOP;

    // channel phase - if playing, what phase are we in? (ATTACK, SUSTAIN, DECAY)
    AudioChannelPhase m_phase = AudioChannelPhase::OFF;

    // access to trike memory
    Memory& m_memory;

    // access to trike CPU for interrupts
    CPU& m_cpu;

    // output samples for tick
    double m_sample_left = 0.0;
    double m_sample_right = 0.0;

    // on channel being switched on or changing state, make local copy of channel data
    // things like frequency of note to play, timers etc
    // this ensures sound behaves sensibly when trytes are changed in middle of note playing
    struct Cache
    {
        // frequency of sound (in Hz)
        int frequency = 1;
        int left_volume_level_trits = 0;
        int right_volume_level_trits = 0;
        double left_volume_level = 0.0;
		double right_volume_level = 0.0;
        int attack_timer_ms = 0;
        int attack_timer_ticks = 0;
        int sustain_timer_ms = 0;
        int sustain_timer_ticks = 0;
		int decay_timer_ms = 0;
        int decay_timer_ticks = 0;
        // internal copy of sample table used by WAVEFORM channels
        std::array<double, 27> waveform_values;
		// duty cycle for SQUARE wave channels - should be set to 1/2, 1/3 or 1/4 depending on CONTROL_LOW trit
        double m_duty_cycle = 0.5;
    };
    Cache m_cache;
    // parse channel tryte data and store a copy
    void cache_channel_data();
    // in waveform mode, regenerate internal sample table from pointer in DATA trytes
    void refresh_waveform();

    // write channel type trits to trike memory
    void set_channel_type();
    // update phase and reset timers
    void set_channel_phase(AudioChannelPhase phase);
    

    // volume can be raised or lowered during note playing, so we keep track of the current volume
    // this is linearly adjusted as we go through the note's envelope, and is used to generate samples
    double m_left_volume = 0.0;
    double m_right_volume = 0.0;

    // internal counters
    int m_phase_tick_count = 0;
    // keep track of ticks for this millisecond - use this to update COUNTER tryte
    int m_ms_tick_count = 0;
	int m_phase_ms_remaining = 0;
    // keep track of overall tick count for note (all phases)
    // this ensures continuity between phases
    int m_note_tick_count = 0;

    void increment_timers();

    

    // left_volume and right_volume should be adjusted values of m_left_volume and m_right_volume
    // given by the number of ticks we are into the note
    void generate_sample();

    /*
    waveforms
    these functions take values between 0 and 1 and return values between -1 and 1
    */
    double square(double x, double duty = 0.5);

    double triangle(double x);

    double sawtooth(double x);

    double waveform(double x);

    double noise(double x);
};
}