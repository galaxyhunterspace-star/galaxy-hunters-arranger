#pragma once
#include <juce_core/juce_core.h>
#include <set>
#include <array>

enum class ChordRecognitionMode {
    Fingered = 0,
    OneFinger = 1,
    FullKeyboard = 2,
    MultiFinger = 3,
    FingeredOnBass = 4
};

enum class ChordQuality {
    Major,
    Minor,
    Dominant7,
    Major7,
    Minor7,
    HalfDiminished,
    Diminished,
    Augmented,
    Sus2,
    Sus4
};

struct DetectedChord {
    bool valid = false;
    int root = 0;
    int bass = 0;
    juce::String name = "-";
    ChordQuality quality = ChordQuality::Major;
};

class ChordDetector {
public:
    static int qualityAdjustmentForNote(int midiNote, int referenceRoot, ChordQuality quality) {
        const int interval = (((midiNote - referenceRoot) % 12) + 12) % 12;
        switch (quality) {
            case ChordQuality::Minor:
                if (interval == 4) return -1;
                break;
            case ChordQuality::Minor7:
                if (interval == 4 || interval == 11) return -1;
                break;
            case ChordQuality::HalfDiminished:
                if (interval == 4 || interval == 7 || interval == 11) return -1;
                break;
            case ChordQuality::Diminished:
                if (interval == 4 || interval == 7) return -1;
                break;
            case ChordQuality::Dominant7:
                if (interval == 3) return 1;
                if (interval == 11) return -1;
                break;
            case ChordQuality::Augmented:
                if (interval == 7) return 1;
                break;
            case ChordQuality::Sus2:
                if (interval == 3) return -1;
                if (interval == 4) return -2;
                break;
            case ChordQuality::Sus4:
                if (interval == 3) return 2;
                if (interval == 4) return 1;
                break;
            case ChordQuality::Major:
                if (interval == 3) return 1;
                break;
            case ChordQuality::Major7:
                if (interval == 3) return 1;
                if (interval == 10) return 1;
                break;
        }
        return 0;
    }

    static int qualityAdjustmentForNote(int midiNote, ChordQuality quality) {
        return qualityAdjustmentForNote(midiNote, 0, quality);
    }

    DetectedChord detect(const std::set<int>& notes, ChordRecognitionMode mode = ChordRecognitionMode::Fingered) const {
        DetectedChord out;
        if (notes.empty()) return out;

        static constexpr const char* names[12] = {
            "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"
        };

        const int lowest = *notes.begin();
        out.bass = ((lowest % 12) + 12) % 12;
        out.valid = true;

        std::array<bool, 12> pc{};
        int uniquePcCount = 0;
        for (int n : notes) {
            const size_t p = static_cast<size_t>(((n % 12) + 12) % 12);
            if (!pc[p]) {
                pc[p] = true;
                ++uniquePcCount;
            }
        }

        if (uniquePcCount == 1) {
            out.root = out.bass;
            out.name = names[out.root];
            out.quality = ChordQuality::Major;
            return out;
        }

        auto hasInterval = [&](int root, int interval) -> bool {
            return pc[static_cast<size_t>((root + interval) % 12)];
        };

        struct Candidate {
            int root = 0;
            int score = -100;
            juce::String suffix;
            ChordQuality quality = ChordQuality::Major;
        };
        Candidate best;

        for (int r = 0; r < 12; ++r) {
            if (!pc[static_cast<size_t>(r)]) continue;
            int score = 0;
            juce::String suffix;

            const bool M2 = hasInterval(r, 2);
            const bool m3 = hasInterval(r, 3);
            const bool M3 = hasInterval(r, 4);
            const bool P4 = hasInterval(r, 5);
            const bool d5 = hasInterval(r, 6);
            const bool P5 = hasInterval(r, 7);
            const bool A5 = hasInterval(r, 8);
            const bool M6 = hasInterval(r, 9);
            const bool m7 = hasInterval(r, 10);
            const bool M7 = hasInterval(r, 11);

            ChordQuality quality = ChordQuality::Major;
            if (M3 && P5 && M7)           { score = 100; suffix = "maj7"; quality = ChordQuality::Major7; }
            else if (M3 && P5 && m7)      { score = 95;  suffix = "7";    quality = ChordQuality::Dominant7; }
            else if (m3 && P5 && m7)      { score = 95;  suffix = "m7";   quality = ChordQuality::Minor7; }
            else if (m3 && d5 && M6)      { score = 92;  suffix = "dim7"; quality = ChordQuality::Diminished; }
            else if (m3 && d5 && m7)      { score = 90;  suffix = "m7b5"; quality = ChordQuality::HalfDiminished; }
            else if (M3 && M7)            { score = 90;  suffix = "maj7"; quality = ChordQuality::Major7; }
            else if (M3 && m7)            { score = 88;  suffix = "7";    quality = ChordQuality::Dominant7; }
            else if (m3 && m7)            { score = 88;  suffix = "m7";   quality = ChordQuality::Minor7; }
            else if (M3 && P5 && M6)      { score = 85;  suffix = "6";    quality = ChordQuality::Major; }
            else if (m3 && P5 && M6)      { score = 85;  suffix = "m6";   quality = ChordQuality::Minor; }
            else if (M3 && P5)            { score = 82;  suffix = "";     quality = ChordQuality::Major; }
            else if (m3 && P5)            { score = 82;  suffix = "m";    quality = ChordQuality::Minor; }
            else if (m3 && d5)            { score = 75;  suffix = "dim";  quality = ChordQuality::Diminished; }
            else if (M3 && A5)            { score = 75;  suffix = "aug";  quality = ChordQuality::Augmented; }
            else if (P4 && P5)            { score = 60;  suffix = "sus4"; quality = ChordQuality::Sus4; }
            else if (M2 && P5)            { score = 60;  suffix = "sus2"; quality = ChordQuality::Sus2; }
            else if (M3)                  { score = 50;  suffix = "";     quality = ChordQuality::Major; }
            else if (m3)                  { score = 50;  suffix = "m";    quality = ChordQuality::Minor; }
            else                          { score = 10;  suffix = "";     quality = ChordQuality::Major; }

            if (r == out.bass) score += 15;
            if (score > best.score) {
                best.root = r;
                best.score = score;
                best.suffix = suffix;
                best.quality = quality;
            }
        }

        out.root = best.root;
        out.quality = best.quality;
        out.name = juce::String(names[out.root]) + best.suffix;
        if ((mode == ChordRecognitionMode::FingeredOnBass || out.bass != out.root) &&
            out.bass != out.root && best.score >= 50)
            out.name += "/" + juce::String(names[out.bass]);

        return out;
    }
};
