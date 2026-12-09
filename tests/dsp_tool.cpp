// SPDX-License-Identifier: GPL-3.0-or-later
// Command-line harness for the DSP core (no Qt). Used for validation
// against external decoders (multimon-ng, dec406, SDR software).
#include "../src/dsp/BeaconSweep.h"
#include "../src/dsp/Cospas406.h"
#include "../src/dsp/Pocsag.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

using namespace sargen::dsp;

static int usage()
{
    std::fprintf(stderr,
                 "usage:\n"
                 "  dsp_tool beacon-wav <out.wav> [seconds] [linear]\n"
                 "  dsp_tool beacon-iq <out.cs8> [seconds]\n"
                 "  dsp_tool pocsag-wav <out.wav> <address> <func> <alpha|numeric|tone> <message> [baud] [invert]\n"
                 "  dsp_tool pocsag-iq <out.cs8> <address> <func> <alpha|numeric|tone> <message> [baud]\n"
                 "  dsp_tool 406-bits <lat> <lon> [country] [cert] [serial] [protocol] [selftest]\n"
                 "  dsp_tool 406-iq <out.cs8> <lat> <lon> <fm|pm> [deviation]\n"
                 "  dsp_tool 406-wav <out.wav> <lat> <lon> [repeats]\n");
    return 2;
}

static bool parsePocsag(int argc, char **argv, PocsagParams &p)
{
    if (argc < 7)
        return false;
    p.address = static_cast<uint32_t>(std::strtoul(argv[3], nullptr, 10));
    p.function = std::atoi(argv[4]);
    const std::string t = argv[5];
    p.type = t == "numeric" ? PocsagMessageType::Numeric
             : t == "tone"  ? PocsagMessageType::ToneOnly
                            : PocsagMessageType::Alphanumeric;
    p.message = argv[6];
    if (argc > 7)
        p.baud = std::atoi(argv[7]);
    return true;
}

static bool build406(const char *latS, const char *lonS, Beacon406Params &p)
{
    if (!parseCoordinate(latS, "NS", p.latitude) || !parseCoordinate(lonS, "EW", p.longitude)) {
        std::fprintf(stderr, "bad coordinates\n");
        return false;
    }
    return true;
}

int main(int argc, char **argv)
{
    if (argc < 2)
        return usage();
    const std::string cmd = argv[1];

    if (cmd == "beacon-wav" && argc >= 3) {
        BeaconParams p;
        const double secs = argc > 3 ? std::atof(argv[3]) : 8.0;
        if (argc > 4 && std::strcmp(argv[4], "linear") == 0)
            p.law = SweepLaw::Linear;
        return writeWav16(argv[2], beaconAudio(p, 8000, secs), 8000) ? 0 : 1;
    }
    if (cmd == "beacon-iq" && argc >= 3) {
        BeaconParams p;
        const double secs = argc > 3 ? std::atof(argv[3]) : 2.0;
        return writeCs8(argv[2], beaconIq(p, 2e6, secs)) ? 0 : 1;
    }
    if (cmd == "pocsag-wav" || cmd == "pocsag-iq") {
        PocsagParams p;
        if (!parsePocsag(argc, argv, p))
            return usage();
        const auto enc = encodePocsag(p);
        if (!enc.ok) {
            std::fprintf(stderr, "encode error: %s\n", enc.error.c_str());
            return 1;
        }
        bool bad = false;
        for (uint32_t w : enc.codewords)
            if (!pocsagCodewordValid(w)) bad = true;
        std::printf("batches=%d words=%zu msgwords=%d bits=%zu duration=%.3fs codewords_valid=%s\n",
                    enc.batches, enc.codewords.size(), enc.messageWords, enc.bits.size(),
                    pocsagDuration(enc.bits.size(), p.baud), bad ? "NO" : "yes");
        if (cmd == "pocsag-wav") {
            const bool invert = argc > 8 && std::strcmp(argv[8], "invert") == 0;
            return writeWav16(argv[2], pocsagAudio(enc.bits, p.baud, 22050, invert), 22050) ? 0 : 1;
        }
        PocsagModulation mod;
        return writeCs8(argv[2], pocsagIq(enc.bits, p.baud, 2e6, mod)) ? 0 : 1;
    }
    if (cmd == "406-bits" && argc >= 4) {
        Beacon406Params p;
        if (!build406(argv[2], argv[3], p))
            return 1;
        if (argc > 4) p.countryCode = std::atoi(argv[4]);
        if (argc > 5) p.typeApproval = std::atoi(argv[5]);
        if (argc > 6) p.serialNumber = std::atoi(argv[6]);
        if (argc > 7) p.protocol = static_cast<Protocol406>(std::strtol(argv[7], nullptr, 2));
        if (argc > 8) p.selfTest = std::strcmp(argv[8], "1") == 0;
        const auto f = build406Frame(p);
        for (uint8_t b : f.bits)
            std::putchar(b ? '1' : '0');
        std::printf("\nhex=%s bch=%s\n", f.hexMessage.c_str(), f.bchOk ? "ok" : "BAD");
        std::printf("input %.6f %.6f -> encoded %.6f %.6f (%s %s) error %.1f m\n", p.latitude,
                    p.longitude, f.encodedLatitude, f.encodedLongitude,
                    formatDms(f.encodedLatitude, true).c_str(),
                    formatDms(f.encodedLongitude, false).c_str(), f.positionErrorMeters);
        for (const auto &fd : f.fields)
            std::printf("  %-20s [%3d..%3d] %s\n", fd.name, fd.first, fd.first + fd.length - 1,
                        fd.value.c_str());
        return 0;
    }
    if (cmd == "406-iq" && argc >= 6) {
        Beacon406Params p;
        if (!build406(argv[3], argv[4], p))
            return 1;
        Modulation406Params m;
        m.mode = std::strcmp(argv[5], "pm") == 0 ? Modulation406::PmStandard : Modulation406::FmBiphase;
        if (argc > 6) m.fmDeviationHz = std::atof(argv[6]);
        return writeCs8(argv[2], burst406Iq(build406Frame(p), 2e6, m)) ? 0 : 1;
    }
    if (cmd == "406-wav" && argc >= 5) {
        Beacon406Params p;
        if (!build406(argv[3], argv[4], p))
            return 1;
        const int reps = argc > 5 ? std::atoi(argv[5]) : 3;
        return writeWav16(argv[2], burst406Audio(build406Frame(p), 48000, reps, 0.5), 48000) ? 0 : 1;
    }
    return usage();
}
