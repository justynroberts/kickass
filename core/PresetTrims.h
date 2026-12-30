// MIT License - Copyright (c) fintonlabs.com
// Written by `kickass_plugin_tests --trims core/PresetTrims.h`. Do not edit by hand.
// Each preset's output, measured on the hardest hit: turned down until the loudest 50 ms sits at -4.5 dB, and never turned up,
// so with Limit on no preset can pass full scale.
#pragma once
namespace kickass {
inline constexpr float kTrims[] = {
    -1.4f,   // Kick Ass
    -1.4f,   // Club Tight
    -1.5f,   // Club Knock
    -1.7f,   // Main Room
    -1.4f,   // Dark Room
    -1.3f,   // Peak Hour
    -1.0f,   // Melodic
    -1.8f,   // Tech House
    0.0f,   // Minimal
    0.0f,   // Trance
    -2.4f,   // Bass House
    -0.9f,   // Afro Deep
    -1.6f,   // Hard Techno
    -1.0f,   // Big Room
    -0.7f,   // Sub Boom
    -0.0f,   // Boom Short
    -0.6f,   // Boom Long
    0.0f,   // Boom Dirty
    -3.4f,   // Boom Clipped
    0.0f,   // Soft Sine
    -1.5f,   // Deep Thud
    -1.3f,   // Octave Under
    -1.4f,   // Tuned Bass
    -3.3f,   // Tuned Fuzz Bass
    -0.5f,   // Glass Boom
    -0.8f,   // Floor Punch
    -1.1f,   // Floor Long
    -2.1f,   // Floor Hard
    0.0f,   // Floor Soft
    0.0f,   // Chest
    0.0f,   // Tight Tick
    -2.2f,   // Snappy
    -2.2f,   // Round Square
    0.0f,   // Wood Block
    -1.4f,   // House Round
    0.0f,   // Deep House
    -1.1f,   // Garage Skip
    -0.8f,   // Disco Thump
    0.0f,   // Jackin
    -1.7f,   // Piano House
    -0.5f,   // Filter Thump
    -1.3f,   // Pedal House
    -0.9f,   // Techno Thud
    0.0f,   // Rumble
    0.0f,   // Warehouse
    -1.2f,   // Industrial
    0.0f,   // Dub Chamber
    -1.7f,   // Acid Kick
    -1.1f,   // Hypnotic
    -1.3f,   // Peak Time
    -0.5f,   // Broken Speaker
    -2.4f,   // Hard Dance
    -1.4f,   // Bite
    -2.5f,   // Raw Tail
    0.0f,   // Screech
    -3.4f,   // Hard Punch
    -2.0f,   // Up Tempo
    -1.7f,   // Trap Long
    -3.0f,   // Trap Distorted
    -0.3f,   // Trap Punch
    -1.7f,   // Drill Slide
    -3.9f,   // Speaker Blow
    -2.9f,   // Cloud
    0.0f,   // Tight Break
    -0.4f,   // Neuro
    -0.9f,   // Jungle Weight
    -0.7f,   // Dusty Break
    -0.5f,   // Half Time
    -0.7f,   // Electro Zap
    0.0f,   // Laser
    0.0f,   // Synth Tom
    0.0f,   // Bleep
    -1.5f,   // Robot
    0.0f,   // Resonant
    0.0f,   // Metal Hit
    0.0f,   // Crunch
    -1.1f,   // Eight Bit
    -1.2f,   // Tape Thump
    -0.7f,   // Cassette
    0.0f,   // Radio
    0.0f,   // Boxy
    0.0f,   // Rusty Kit
    0.0f,   // Rusty Open
    0.0f,   // Club Kit
    0.0f,   // Rock Buzz
    0.0f,   // Tight Studio
    0.0f,   // Cajon Pop
    0.0f,   // Marching
    0.0f,   // Parade Ground
    0.0f,   // Concert Hall
    0.0f,   // Timpani Low
    0.0f,   // Jazz Feather
    0.0f,   // Vintage Kit
    -1.1f,   // Sub And Skin
    -0.4f,   // Stadium
    -1.3f,   // Marching Sub
    -0.8f,   // Room Service
    -1.2f,   // Pedal Sub
    0.0f,   // Buzz Boom
    -2.2f,   // Skin On Synth
    0.0f,   // Pitched Down Kit
    -1.1f,   // Reverse Polarity
    0.0f,   // Late Room
    -1.1f,   // Cajon Sub
    -0.2f,   // Everything
};
inline constexpr int kNumTrims = 105;
}
