// SPDX-License-Identifier: GPL-3.0-or-later
#include "Pocsag.h"

namespace sargen::dsp {

namespace {

// BCH(31,21) generator: x^10 + x^9 + x^8 + x^6 + x^5 + x^3 + 1
constexpr uint32_t kBchGenerator = 0x769u;

uint32_t bchRemainder(uint32_t info21)
{
    uint32_t reg = info21 << 10; // 31-bit value
    for (int bit = 30; bit >= 10; --bit) {
        if (reg & (1u << bit))
            reg ^= kBchGenerator << (bit - 10);
    }
    return reg & 0x3FFu;
}

bool evenParity(uint32_t v)
{
    v ^= v >> 16;
    v ^= v >> 8;
    v ^= v >> 4;
    v &= 0xF;
    return (0x6996 >> v) & 1;
}

// Numeric character set, values as sent on air (4 bits, LSB first, so
// they appear bit-reversed relative to BCD).
int numericNibble(char c)
{
    static const int reversedBcd[16] = {0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE,
                                        0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF};
    int bcd;
    switch (c) {
    case '0': case '1': case '2': case '3': case '4':
    case '5': case '6': case '7': case '8': case '9':
        bcd = c - '0';
        break;
    case '*': // spare / reserved
        bcd = 0xA;
        break;
    case 'U': case 'u': // urgency
        bcd = 0xB;
        break;
    case ' ':
        bcd = 0xC;
        break;
    case '-':
        bcd = 0xD;
        break;
    case ']': case ')':
        bcd = 0xE;
        break;
    case '[': case '(':
        bcd = 0xF;
        break;
    default:
        return -1;
    }
    return reversedBcd[bcd];
}

} // namespace

uint32_t pocsagCodeword(uint32_t info21)
{
    info21 &= 0x1FFFFFu;
    uint32_t cw = (info21 << 11) | (bchRemainder(info21) << 1);
    if (evenParity(cw))
        cw |= 1u;
    return cw;
}

bool pocsagCodewordValid(uint32_t codeword)
{
    if (evenParity(codeword))
        return false;
    uint32_t reg = codeword >> 1; // 31 bits
    for (int bit = 30; bit >= 10; --bit) {
        if (reg & (1u << bit))
            reg ^= kBchGenerator << (bit - 10);
    }
    return (reg & 0x3FFu) == 0;
}

PocsagEncoded encodePocsag(const PocsagParams &p)
{
    PocsagEncoded out;

    if (p.address > kPocsagMaxAddress) {
        out.error = "Address must be between 0 and 2097151";
        return out;
    }
    if (p.function < 0 || p.function > 3) {
        out.error = "Function bits must be between 0 and 3";
        return out;
    }
    if (p.baud != 512 && p.baud != 1200 && p.baud != 2400) {
        out.error = "Baud rate must be 512, 1200 or 2400";
        return out;
    }

    // Message codewords
    std::vector<uint32_t> msgWords;
    if (p.type == PocsagMessageType::Alphanumeric) {
        // 7-bit characters, LSB first, packed into 20-bit payloads.
        uint32_t acc = 0;
        int count = 0;
        auto pushBit = [&](uint32_t b) {
            acc = (acc << 1) | (b & 1u);
            if (++count == 20) {
                msgWords.push_back(pocsagCodeword((1u << 20) | acc));
                acc = 0;
                count = 0;
            }
        };
        for (unsigned char ch : p.message) {
            if (ch < 0x20 || ch > 0x7E) {
                out.error = "Alphanumeric messages accept printable 7-bit ASCII only";
                return out;
            }
            for (int i = 0; i < 7; ++i)
                pushBit((ch >> i) & 1u);
        }
        if (count > 0) {
            // Complete the last word. Remaining whole characters are filled with
            // NUL, which decoders and pagers ignore.
            while (count != 0)
                pushBit(0);
        }
    } else if (p.type == PocsagMessageType::Numeric) {
        uint32_t acc = 0;
        int nibbles = 0;
        for (char c : p.message) {
            const int v = numericNibble(c);
            if (v < 0) {
                out.error = "Numeric messages accept digits, space, '-', 'U', '*', '[', ']', '(' and ')'";
                return out;
            }
            acc = (acc << 4) | static_cast<uint32_t>(v);
            if (++nibbles == 5) {
                msgWords.push_back(pocsagCodeword((1u << 20) | acc));
                acc = 0;
                nibbles = 0;
            }
        }
        if (nibbles > 0) {
            while (nibbles < 5) {
                acc = (acc << 4) | static_cast<uint32_t>(numericNibble(' '));
                ++nibbles;
            }
            msgWords.push_back(pocsagCodeword((1u << 20) | acc));
        }
    }
    out.messageWords = static_cast<int>(msgWords.size());

    // Address codeword: flag 0, 18 high address bits, 2 function bits.
    const uint32_t addrInfo = ((p.address >> 3) << 2) | static_cast<uint32_t>(p.function & 3);
    const uint32_t addrWord = pocsagCodeword(addrInfo & 0xFFFFFu);
    const int frame = static_cast<int>(p.address & 7u);

    // Batches: sync + 16 codewords (8 frames of 2).
    std::vector<uint32_t> stream;
    size_t next = 0;
    bool addressSent = false;
    while (!addressSent || next < msgWords.size()) {
        stream.push_back(kPocsagSync);
        ++out.batches;
        for (int slot = 0; slot < 16; ++slot) {
            if (!addressSent) {
                if (slot == frame * 2) {
                    stream.push_back(addrWord);
                    addressSent = true;
                } else {
                    stream.push_back(kPocsagIdle);
                }
            } else if (next < msgWords.size()) {
                stream.push_back(msgWords[next++]);
            } else {
                stream.push_back(kPocsagIdle);
            }
        }
    }
    // A message that ends exactly at the end of a batch still needs a
    // terminating idle codeword so pagers know it is complete.
    if (stream.back() != kPocsagIdle) {
        stream.push_back(kPocsagSync);
        ++out.batches;
        for (int slot = 0; slot < 16; ++slot)
            stream.push_back(kPocsagIdle);
    }

    out.codewords = stream;
    out.bits.reserve(static_cast<size_t>(p.preambleBits) + stream.size() * 32);
    for (int i = 0; i < p.preambleBits; ++i)
        out.bits.push_back(static_cast<uint8_t>((i & 1) == 0 ? 1 : 0));
    for (uint32_t w : stream)
        for (int b = 31; b >= 0; --b)
            out.bits.push_back(static_cast<uint8_t>((w >> b) & 1u));

    out.ok = true;
    return out;
}

namespace {
std::vector<LevelSegment> bitSegments(const std::vector<uint8_t> &bits, int baud, bool invert,
                                      double lead, double &endTime)
{
    std::vector<LevelSegment> segs;
    segs.reserve(bits.size() + 2);
    const double tb = 1.0 / baud;
    if (lead > 0.0)
        segs.push_back({0.0, 0.0});
    for (size_t i = 0; i < bits.size(); ++i) {
        // Standard POCSAG: logical 1 = negative deviation (lower frequency).
        double level = bits[i] ? -1.0 : 1.0;
        if (invert)
            level = -level;
        segs.push_back({lead + static_cast<double>(i) * tb, level});
    }
    endTime = lead + static_cast<double>(bits.size()) * tb;
    return segs;
}
} // namespace

IqBuffer pocsagIq(const std::vector<uint8_t> &bits, int baud, double fs,
                  const PocsagModulation &mod)
{
    double end = 0.0;
    const auto segs = bitSegments(bits, baud, mod.invert, 0.0, end);
    const double rise = mod.transitionFraction / baud;
    const auto baseband = renderShapedLevels(segs, end, fs, rise);
    return frequencyModulate(baseband, fs, mod.deviationHz);
}

std::vector<float> pocsagAudio(const std::vector<uint8_t> &bits, int baud, int sampleRate,
                               bool invert, double leadSeconds, double tailSeconds)
{
    double end = 0.0;
    auto segs = bitSegments(bits, baud, invert, leadSeconds, end);
    if (tailSeconds > 0.0) {
        segs.push_back({end, 0.0});
        end += tailSeconds;
    }
    auto audio = renderShapedLevels(segs, end, sampleRate, 0.2 / baud);
    for (float &s : audio)
        s *= 0.8f;
    return audio;
}

} // namespace sargen::dsp
