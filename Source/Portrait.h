#pragma once
#include "Town.h"
constexpr const char *haircuts[] = {"리본 땋기", "바람결 숏컷", "물결 단발", "높은 쪽머리"};
constexpr const char *expressions[] = {"평온", "인사", "결의", "놀람"};
constexpr unsigned hairTones[] = {0x491f31, 0xffe9b3, 0xbd5228, 0x182848, 0xe3d2cf, 0x6e5089, 0x328080, 0x754129};
constexpr unsigned irisTones[] = {0x34c8b5, 0xf8a136, 0x338bff, 0xbc7bfb, 0xf65f75, 0xb2c6da};
struct Appearance {
    int cut = 0, hair = -1, iris = 0;
    bool diadem = true;
    bool valid() const {
        return unsigned(cut) < size(haircuts) && hair >= -1 && hair < int(size(hairTones)) &&
               unsigned(iris) < size(irisTones);
    }
    int color(int race) const { return hair < 0 ? race : hair; }
    bool operator==(const Appearance &) const = default;
    NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(Appearance, cut, hair, iris, diadem)
};

// Use the vowel and final consonant of each Korean syllable for silent dialogue.
struct SpeechPose {
    float open = 0, width = .62f, roundness = 0, energy = 0, accent = 0;
};
inline SpeechPose syllableSample(string_view text, float time) {
    float cursor = .12f;
    int index = 0;
    for (size_t i = 0; i < text.size();) {
        unsigned char b = text[i++];
        int count = b < 128 ? 0 : b < 224 ? 1 : b < 240 ? 2 : 3;
        unsigned cp = count ? b & ((1 << (6 - count)) - 1) : b;
        for (int j = 0; j < count && i < text.size(); j++)
            cp = cp * 64 + (text[i++] & 63);
        bool syllable = cp >= 0xac00 && cp <= 0xd7a3;
        if (!syllable) {
            cursor += cp == '\n'                            ? .20f
                      : cp == ' '                           ? .044f
                      : cp == ','                           ? .146f
                      : cp == '.' || cp == '?' || cp == '!' ? .26f
                                                            : .097f;
            if (cursor > time)
                return {};
            continue;
        }
        unsigned v = (cp - 0xac00) / 28 % 21, first = (cp - 0xac00) / 588, last = (cp - 0xac00) % 28;
        float duration = .14f + (last ? .021f : 0) + .012f * sin(index * 1.735f);
        if (time < cursor)
            return {};
        if (time <= cursor + duration) {
            float u = (time - cursor) / duration;
            bool closed = first == 6 || first == 7 || first == 8 || first == 17;
            bool stops = last == 16 || last == 17 || last == 26;
            bool oval = v >= 8 && v <= 17;
            float strength =
                smooth((u - (closed ? .16f : 0)) / .228f) * (1 - smooth((u - (stops ? .53f : .73f)) / .27f));
            float peak = (v == 18 || v == 20) ? .29f : oval ? .65f : v == 0 || v == 2 || v == 4 ? .91f : .52f;
            return {strength * peak,
                    lerp(.62f,
                         v == 20 ? .79f
                         : oval  ? .663f
                                 : .71f,
                         strength),
                    oval ? strength : 0.f, 1.f, sin(index * .59f + .42f)};
        }
        cursor += duration;
        index++;
    }
    return {};
}
inline SpeechPose syllablePose(string_view text, float time) {
    // A short coarticulation window keeps adjacent vowels from snapping shut at frame boundaries.
    SpeechPose out{0, 0, 0, 0, 0};
    for (int tap = -2; tap <= 2; tap++) {
        auto a = syllableSample(text, time + .019f * tap);
        float w = (3 - abs(tap)) / 9.f;
        out.open += a.open * w;
        out.width += a.width * w;
        out.roundness += a.roundness * w;
        out.energy += a.energy * w;
        out.accent += a.accent * w;
    }
    return out;
}
struct FacePose {
    float eyes = 1, x = 0, y = 0, brow = 0, tilt = 0, smile = .58f;
    SpeechPose mouth;
};
inline FacePose facePose(float t, int mood, float hurt, float focus, SpeechPose speech = {}) {
    FacePose p;
    p.mouth = speech;
    p.eyes = 1 - .997f * max(smooth(1 - abs(remainder(t + 1.084f, 4.17f)) / .112f),
                             smooth(1 - abs(remainder(t - 2.713f, 7.91f)) / .092f));
    p.x = .057f * tanh(4 * sin(t * 1.66f)) + .021f * sin(4.2f * t);
    p.y = .041f * sin(2.413f * t) - hurt * .15f;
    p.brow = .005f * speech.accent + .003f * sin(1.5f * t);
    p.tilt = .061f * speech.accent;
    if (mood == 1) {
        p.smile = 1.42f;
        p.brow += .009f;
        p.tilt = -.141f;
        p.eyes *= .76f;
        p.mouth.width = .786f;
        p.mouth.open = max(p.mouth.open, .342f + .09f * sin(t * 4));
    } else if (mood == 2)
        focus = 1;
    else if (mood == 3) {
        p.smile = -.1f;
        p.brow = .022f;
        p.tilt = -.07f;
        p.mouth = {.86f, .65f, .9f, 0, 0};
    }
    p.tilt += .273f * focus - .181f * hurt;
    p.smile -= .95f * focus + hurt;
    p.eyes *= 1 - .21f * focus - .57f * hurt;
    return p;
}
