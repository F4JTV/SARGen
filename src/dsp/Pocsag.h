// SPDX-License-Identifier: GPL-3.0-or-later
// POCSAG (ITU-R M.584) encoder and 2-FSK modulator.
#pragma once

#include "DspCommon.h"

#include <string>

namespace sargen::dsp {

enum class PocsagMessageType {
    Alphanumeric = 0,
    Numeric = 1,
    ToneOnly = 2,
};

struct PocsagParams {
    uint32_t address = 60540;  // RIC / capcode, 21 bits (0..2097151)
    int function = 3;          // function bits 0..3 (alpha usually 3, numeric 0)
    PocsagMessageType type = PocsagMessageType::Alphanumeric;
    std::string message;       // 7-bit ASCII for alpha, digits and " -U[]()" for numeric
    int baud = 1200;           // 512, 1200 or 2400
    int preambleBits = 576;
};

struct PocsagEncoded {
    bool ok = false;
    std::string error;
    std::vector<uint32_t> codewords; // sync words, address, messages and idles, in order
    std::vector<uint8_t> bits;       // full bit stream including preamble
    int batches = 0;
    int messageWords = 0;
};

constexpr uint32_t kPocsagSync = 0x7CD215D8u;
constexpr uint32_t kPocsagIdle = 0x7A89C197u;
constexpr uint32_t kPocsagMaxAddress = 0x1FFFFFu;

// Builds a codeword from its 21 information bits (bit 20 = flag bit).
uint32_t pocsagCodeword(uint32_t info21);
// True when BCH(31,21) syndrome and even parity are both valid.
bool pocsagCodewordValid(uint32_t codeword);

PocsagEncoded encodePocsag(const PocsagParams &params);

struct PocsagModulation {
    double deviationHz = 4500.0;
    bool invert = false;        // false: bit 1 = lower frequency (standard)
    double transitionFraction = 0.2; // raised-cosine edge, fraction of a bit
};

// FSK IQ at sample rate fs.
IqBuffer pocsagIq(const std::vector<uint8_t> &bits, int baud, double fs,
                  const PocsagModulation &mod);

// Discriminator-style audio (what an NFM receiver outputs), e.g. for multimon-ng.
std::vector<float> pocsagAudio(const std::vector<uint8_t> &bits, int baud, int sampleRate,
                               bool invert, double leadSeconds = 0.2, double tailSeconds = 0.2);

// Signal duration in seconds for a bit stream.
inline double pocsagDuration(size_t nBits, int baud)
{
    return baud > 0 ? static_cast<double>(nBits) / baud : 0.0;
}

} // namespace sargen::dsp
