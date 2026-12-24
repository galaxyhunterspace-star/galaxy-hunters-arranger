#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include <array>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

enum class StyleVendor { Auto = 0, Yamaha, Korg, Roland, Ketron, SMF };

enum class SectionType {
    Intro1 = 0, Intro2, Intro3,
    MainA, MainB, MainC, MainD,
    FillA, FillB, FillC, FillD,
    Outro1, Outro2, Outro3, Outro4,
    Break
};

static constexpr int kStyleSectionCount = 16;

struct StyleEvent {
    double beatOffset = 0.0;
    double durationBeats = 0.25;
    int trackIndex = 0;
    int midiChannel = 1;
    int noteNumber = 60;
    int velocity = 90;
};

struct StyleSectionData {
    int lengthBars = 1;
    // 0 follows the section length; positive values define an independent MIDI-channel loop.
    std::array<int, 16> trackLoopBars{{1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1}};
    bool present = false; // true when the source style explicitly contains this section marker
    std::vector<StyleEvent> events;
};

class StyleParser {
public:
    StyleParser() {
        channelPrograms.fill(-1);
        channelVolumes.fill(-1);
    }

    juce::String lastDiagnostic;
    StyleVendor detectedVendor = StyleVendor::SMF;
    double tempoBPM = 120.0;
    int timeSigNum = 4;
    int timeSigDen = 4;
    std::array<StyleSectionData, kStyleSectionCount> sections;
    std::array<int, 16> channelPrograms{}; // MIDI Program Change, 0-127; -1 when absent
    std::array<int, 16> channelBankMsb{};
    std::array<int, 16> channelBankLsb{};
    std::array<int, 16> channelVolumes{};  // MIDI CC7 volume, 0-127; -1 when absent
    std::array<bool, 16> channelIsPercussion{};
 
    bool isPercussionChannel(int midiChannel) const {
        const auto index = static_cast<size_t>(juce::jlimit(0, 15, midiChannel - 1));
        // MIDI channel 10 is the standard drum channel. Some Yamaha styles also
        // place a percussion bank (MSB 127) on channel 9 or another channel.
        return midiChannel == 10 || channelIsPercussion[index] || channelBankMsb[index] == 127;
    }

    bool hasSection(SectionType section) const {
        const auto index = static_cast<size_t>(section);
        return index < sections.size() && (sections[index].present || !sections[index].events.empty());
    }

    bool loadFromFile(const juce::File& file, StyleVendor preferred = StyleVendor::Auto) {
        if (!file.existsAsFile()) { lastDiagnostic = "File does not exist."; return false; }
        juce::MemoryBlock raw;
        if (!file.loadFileAsData(raw) || raw.getSize() < 16) { lastDiagnostic = "File is empty or too short."; return false; }
        clear();

        const auto ext = file.getFileExtension().toLowerCase();
        detectedVendor = (preferred != StyleVendor::Auto) ? preferred : detectVendor(ext, raw);
        const auto* rawBytes = static_cast<const uint8_t*>(raw.getData());
        const bool isKetronPat = raw.getSize() >= 4
            && std::memcmp(rawBytes, "KPAT", 4) == 0;

        // Ketron PAT is a native binary style container, not an SMF wrapper.
        // Do not pass it through the generic embedded-MIDI scanner: doing so
        // produces a misleading "missing MThd" error for every native PAT.
        if (isKetronPat) {
            // KPAT files carry a short identifying header before their native
            // style data. Report the visible fields without assuming that the
            // version byte or vendor tag have a fully documented meaning.
            const juce::String header = juce::String::toHexString(rawBytes, 16, 1).toUpperCase();
            const juce::String versionByte = "0x" + juce::String::toHexString(rawBytes[4]).toUpperCase();
            juce::String headerTag;
            for (size_t i = 5; i < 8; ++i) {
                const auto b = rawBytes[i];
                headerTag += (b >= 32 && b < 127)
                    ? juce::String::charToString(static_cast<juce::juce_wchar>(b))
                    : ".";
            }
            juce::String styleLabel;
            for (size_t i = 8; i < juce::jmin<size_t>(40, raw.getSize()); ++i) {
                const auto b = rawBytes[i];
                if (b == 0 || b < 32 || b >= 127) break;
                styleLabel += juce::String::charToString(static_cast<juce::juce_wchar>(b));
            }
            styleLabel = styleLabel.trim();
            lastDiagnostic = "Ketron KPAT native style detected (" + juce::String(raw.getSize())
                + " bytes). Header version byte: " + versionByte
                + "; header identifier: '" + headerTag + "'"
                + (styleLabel.isNotEmpty() ? "; style label: '" + styleLabel + "'" : juce::String())
                + ". Native KPAT decoding is not implemented yet; "
                  "the file is not a Standard MIDI sequence. Header bytes: " + header;
            return false;
        }

        juce::MidiFile midiFile;
        const bool parsedSmf = readEmbeddedMidi(raw, midiFile);

        if (!parsedSmf) {
            juce::String sig;
            for (size_t i = 0; i < juce::jmin<size_t>(8, raw.getSize()); ++i) {
                const auto b = rawBytes[i];
                sig += (b >= 32 && b < 127) ? juce::String::charToString(static_cast<juce::juce_wchar>(b)) : ".";
            }
            lastDiagnostic = "Could not locate a valid embedded Standard MIDI sequence. Header: '" + sig
                + "'. This file may use an unsupported native style container.";
            return false;
        }
        return populateFromMidiFile(midiFile, ext);
    }


    bool saveAsYamahaStyle(const juce::File& destination) {
        if (destination.getFullPathName().isEmpty()) {
            lastDiagnostic = "No destination file was selected.";
            return false;
        }
        constexpr int ppq = 480;
        const double beatsPerBar = juce::jmax(1.0, static_cast<double>(timeSigNum) * 4.0
                                                       / static_cast<double>(juce::jmax(1, timeSigDen)));
        juce::MidiMessageSequence midiTrack;
        auto addAt = [&midiTrack](juce::MidiMessage message, double tick) {
            message.setTimeStamp(tick);
            midiTrack.addEvent(message);
        };
        addAt(juce::MidiMessage::textMetaEvent(0x06, "SFF1"), 0.0);
        addAt(juce::MidiMessage::textMetaEvent(0x06, "SInt"), 0.0);
        addAt(juce::MidiMessage::tempoMetaEvent(60.0 / juce::jlimit(20.0, 400.0, tempoBPM)), 0.0);
        addAt(juce::MidiMessage::timeSignatureMetaEvent(juce::jlimit(1, 32, timeSigNum),
                                                        juce::jlimit(1, 32, timeSigDen)), 0.0);
        addAt(juce::MidiMessage::textMetaEvent(0x03, "Galaxy Hunter Style"), 0.0);

        std::array<bool, 16> usedChannels{};
        for (const auto& section : sections)
            for (const auto& event : section.events)
                usedChannels[static_cast<size_t>(juce::jlimit(0, 15, event.midiChannel - 1))] = true;
        for (int channel = 0; channel < 16; ++channel) {
            if (channelPrograms[static_cast<size_t>(channel)] >= 0
                || channelBankMsb[static_cast<size_t>(channel)] != 0
                || channelBankLsb[static_cast<size_t>(channel)] != 0)
                usedChannels[static_cast<size_t>(channel)] = true;
        }
        for (int channel = 0; channel < 16; ++channel) {
            if (!usedChannels[static_cast<size_t>(channel)]) continue;
            const int midiChannel = channel + 1;
            if (channelBankMsb[static_cast<size_t>(channel)] != 0)
                addAt(juce::MidiMessage::controllerEvent(midiChannel, 0,
                    channelBankMsb[static_cast<size_t>(channel)]), 0.0);
            if (channelBankLsb[static_cast<size_t>(channel)] != 0)
                addAt(juce::MidiMessage::controllerEvent(midiChannel, 32,
                    channelBankLsb[static_cast<size_t>(channel)]), 0.0);
            if (channelPrograms[static_cast<size_t>(channel)] >= 0)
                addAt(juce::MidiMessage::programChange(midiChannel,
                    juce::jlimit(0, 127, channelPrograms[static_cast<size_t>(channel)])), 0.0);
            if (channelVolumes[static_cast<size_t>(channel)] >= 0)
                addAt(juce::MidiMessage::controllerEvent(midiChannel, 7,
                    juce::jlimit(0, 127, channelVolumes[static_cast<size_t>(channel)])), 0.0);
        }

        std::vector<int> includedSections;
        double sectionStartTick = 0.0;
        for (int sectionIndex = 0; sectionIndex < kStyleSectionCount; ++sectionIndex) {
            const auto& section = sections[static_cast<size_t>(sectionIndex)];
            if (!section.present && section.events.empty()) continue;
            includedSections.push_back(sectionIndex);
            addAt(juce::MidiMessage::textMetaEvent(0x06,
                sectionDisplayName(static_cast<SectionType>(sectionIndex))), sectionStartTick);
            int exportBars = juce::jmax(1, section.lengthBars);
            for (const int bars : section.trackLoopBars)
                exportBars = juce::jmax(exportBars, bars);
            for (int channel = 0; channel < 16; ++channel) {
                const int bars = section.trackLoopBars[static_cast<size_t>(channel)];
                if (bars > 0)
                    addAt(juce::MidiMessage::textMetaEvent(0x01,
                        "GHLOOP:" + juce::String(sectionIndex) + ":" + juce::String(channel + 1)
                            + ":" + juce::String(bars)), sectionStartTick);
            }
            double sectionEndBeats = static_cast<double>(exportBars) * beatsPerBar;
            const double exportLengthBeats = sectionEndBeats;
            for (const auto& event : section.events) {
                const int channel = juce::jlimit(1, 16, event.midiChannel);
                const int channelIndex = channel - 1;
                const int note = juce::jlimit(0, 127, event.noteNumber);
                const int velocity = juce::jlimit(1, 127, event.velocity);
                const int trackBars = section.trackLoopBars[static_cast<size_t>(channelIndex)] > 0
                    ? section.trackLoopBars[static_cast<size_t>(channelIndex)]
                    : juce::jmax(1, section.lengthBars);
                const double trackLoopBeats = static_cast<double>(trackBars) * beatsPerBar;
                const double rawBeat = std::fmod(juce::jmax(0.0, event.beatOffset), trackLoopBeats);
                const double phase = rawBeat < 0.0 ? rawBeat + trackLoopBeats : rawBeat;
                const double duration = juce::jmax(0.01, event.durationBeats);
                // Yamaha style files use one shared section length, so expand shorter channel loops.
                for (double beat = phase; beat < exportLengthBeats - 1.0e-9; beat += trackLoopBeats) {
                    const double onTick = sectionStartTick + beat * ppq;
                    addAt(juce::MidiMessage::noteOn(channel, note, static_cast<juce::uint8>(velocity)), onTick);
                    addAt(juce::MidiMessage::noteOff(channel, note), onTick + duration * ppq);
                }
                sectionEndBeats = juce::jmax(sectionEndBeats, phase + duration);
            }
            sectionStartTick += std::ceil(sectionEndBeats / beatsPerBar) * beatsPerBar * ppq;
        }
        if (includedSections.empty()) {
            lastDiagnostic = "Add at least one section before saving a Yamaha style.";
            return false;
        }
        midiTrack.updateMatchedPairs();
        addAt(juce::MidiMessage::endOfTrack(), sectionStartTick + ppq);

        juce::MidiFile midiFile;
        midiFile.setTicksPerQuarterNote(ppq);
        midiFile.addTrack(midiTrack);
        juce::MemoryBlock midiData;
        juce::MemoryOutputStream midiOutput(midiData, false);
        if (!midiFile.writeTo(midiOutput, 0)) {
            lastDiagnostic = "Could not serialize the MIDI section of the Yamaha style.";
            return false;
        }
        midiOutput.flush();
        std::vector<uint8_t> output;
        const auto* midiBytes = static_cast<const uint8_t*>(midiData.getData());
        output.insert(output.end(), midiBytes, midiBytes + midiData.getSize());
        auto appendFourCC = [](std::vector<uint8_t>& target, const char* tag) {
            target.insert(target.end(), tag, tag + 4);
        };
        auto appendBE32 = [](std::vector<uint8_t>& target, uint32_t value) {
            target.push_back(static_cast<uint8_t>((value >> 24) & 0xff));
            target.push_back(static_cast<uint8_t>((value >> 16) & 0xff));
            target.push_back(static_cast<uint8_t>((value >> 8) & 0xff));
            target.push_back(static_cast<uint8_t>(value & 0xff));
        };

        // Yamaha SFF1 CASM: CSEG/Sdec plus classic 27-byte Ctab channel maps.
        std::vector<uint8_t> cseg;
        juce::StringArray sectionNames;
        for (const int index : includedSections)
            sectionNames.add(sectionDisplayName(static_cast<SectionType>(index)));
        const auto sdecText = sectionNames.joinIntoString(",");
        appendFourCC(cseg, "Sdec");
        appendBE32(cseg, static_cast<uint32_t>(sdecText.getNumBytesAsUTF8()));
        const auto* sdecBytes = sdecText.toRawUTF8();
        cseg.insert(cseg.end(), sdecBytes, sdecBytes + sdecText.getNumBytesAsUTF8());
        static const char* channelNames[16] = {
            "Track 1", "Track 2", "Track 3", "Track 4",
            "Track 5", "Track 6", "Track 7", "Track 8",
            "Rhy1", "Rhy2", "Bass", "Chd1", "Chd2", "Pad", "Phr1", "Phr2"
        };
        for (int channel = 0; channel < 16; ++channel) {
            if (!usedChannels[static_cast<size_t>(channel)]) continue;
            std::vector<uint8_t> table(27, 0);
            table[0] = static_cast<uint8_t>(channel);
            const juce::String channelName(channelNames[channel]);
            for (int n = 0; n < 8; ++n)
                table[static_cast<size_t>(1 + n)] = n < channelName.length()
                    ? static_cast<uint8_t>(channelName[n]) : static_cast<uint8_t>(' ');
            table[9] = static_cast<uint8_t>(channel);
            table[10] = 1;
            table[11] = 0x0f; table[12] = 0xff;
            const bool percussion = channel == 8 || channel == 9;
            table[13] = percussion ? 0x07 : 0x03;
            table[14] = 0xff; table[15] = 0xff; table[16] = 0xff; table[17] = 0xff;
            table[18] = 0; table[19] = 2; table[20] = 0;
            table[21] = percussion ? 0 : 2;
            table[22] = 8; table[23] = 0; table[24] = 127; table[25] = 2; table[26] = 0;
            appendFourCC(cseg, "Ctab");
            appendBE32(cseg, static_cast<uint32_t>(table.size()));
            cseg.insert(cseg.end(), table.begin(), table.end());
        }
        std::vector<uint8_t> casm;
        appendFourCC(casm, "CSEG");
        appendBE32(casm, static_cast<uint32_t>(cseg.size()));
        casm.insert(casm.end(), cseg.begin(), cseg.end());
        appendFourCC(output, "CASM");
        appendBE32(output, static_cast<uint32_t>(casm.size()));
        output.insert(output.end(), casm.begin(), casm.end());

        const bool saved = destination.replaceWithData(output.data(), output.size());
        lastDiagnostic = saved ? "Saved Yamaha SFF1 style: " + destination.getFileName()
                               : "Could not write the Yamaha STY file to the selected destination.";
        return saved;
    }


private:
    struct SectionMarker { double tick = 0.0; int sectionIndex = -1; };

    void clear() {
        for (auto& s : sections) {
            s.events.clear();
            s.lengthBars = 1;
            s.trackLoopBars.fill(1);
            s.present = false;
        }
        tempoBPM = 120.0; timeSigNum = 4; timeSigDen = 4;
        channelPrograms.fill(-1);
        channelBankMsb.fill(0);
        channelBankLsb.fill(0);
        channelVolumes.fill(-1);
        channelIsPercussion.fill(false);
         lastDiagnostic.clear();
    }

    static StyleVendor detectVendor(const juce::String& ext, const juce::MemoryBlock& raw) {
        if (ext == ".pat") return StyleVendor::Ketron;
        if (ext == ".sty" || ext == ".prs" || ext == ".bcs" || ext == ".sst") return StyleVendor::Yamaha;
        if (ext == ".korg" || ext == ".pcg") return StyleVendor::Korg;
        if (ext == ".stl") return StyleVendor::Roland;
        const juce::String header(static_cast<const char*>(raw.getData()), juce::jmin<size_t>(raw.getSize(), 64));
        if (header.containsIgnoreCase("KORG")) return StyleVendor::Korg;
        if (header.containsIgnoreCase("ROLAND")) return StyleVendor::Roland;
        if (header.containsIgnoreCase("KETRON")) return StyleVendor::Ketron;
        return StyleVendor::SMF;
    }

    static uint32_t readBE32(const uint8_t* p) noexcept {
        return (static_cast<uint32_t>(p[0]) << 24)
             | (static_cast<uint32_t>(p[1]) << 16)
             | (static_cast<uint32_t>(p[2]) << 8)
             |  static_cast<uint32_t>(p[3]);
    }

    // Yamaha SFF files are Standard MIDI File data followed by proprietary
    // chunks (CASM, OTSc, FNRc, MDB, MH...). Some MIDI readers reject the
    // trailing Yamaha chunks. Build a clean SMF containing only MThd/MTrk.
    static bool readCleanSmfAt(const uint8_t* bytes, size_t size, size_t start, juce::MidiFile& result) {
        if (start + 14 > size || std::memcmp(bytes + start, "MThd", 4) != 0) return false;
        const uint32_t headerLength = readBE32(bytes + start + 4);
        if (headerLength < 6 || headerLength > 1024 || start + 8u + headerLength > size) return false;
        const uint16_t trackCount = static_cast<uint16_t>((bytes[start + 10] << 8) | bytes[start + 11]);
        if (trackCount == 0 || trackCount > 64) return false;

        juce::MemoryBlock clean;
        clean.append(bytes + start, 8u + headerLength);
        size_t pos = start + 8u + headerLength;
        unsigned int tracksRead = 0;
        while (pos + 8 <= size && tracksRead < trackCount) {
            const uint32_t chunkLength = readBE32(bytes + pos + 4);
            if (chunkLength > size - pos - 8) return false;
            if (std::memcmp(bytes + pos, "MTrk", 4) == 0) {
                clean.append(bytes + pos, 8u + chunkLength);
                ++tracksRead;
            }
            pos += 8u + chunkLength;
        }
        if (tracksRead != trackCount) return false;
        juce::MemoryInputStream stream(clean.getData(), clean.getSize(), false);
        juce::MidiFile candidate;
        if (!candidate.readFrom(stream) || candidate.getNumTracks() == 0 || candidate.getTimeFormat() <= 0)
            return false;
        result = candidate;
        return true;
    }

    static bool readEmbeddedMidi(const juce::MemoryBlock& raw, juce::MidiFile& result) {
        const auto* bytes = static_cast<const uint8_t*>(raw.getData());
        const size_t size = raw.getSize();
        // Prefer a sanitized SMF parse, which deliberately ignores Yamaha's
        // non-MIDI chunks after the declared MIDI track(s).
        for (size_t i = 0; i + 14 <= size; ++i) {
            if (bytes[i] == 'M' && bytes[i + 1] == 'T' && bytes[i + 2] == 'h' && bytes[i + 3] == 'd')
                if (readCleanSmfAt(bytes, size, i, result)) return true;
        }
        // Plain SMF fallback for unusual but valid files.
        juce::MemoryInputStream direct(raw.getData(), raw.getSize(), false);
        return result.readFrom(direct) && result.getNumTracks() > 0 && result.getTimeFormat() > 0;
    }

    static juce::String compactLabel(juce::String label) {
        label = label.trim().toUpperCase();
        label = label.removeCharacters(" _-.:/\\\t\r\n");
        return label;
    }

    // Ketron Audya Style Compiler exports one MIDI marker for each section
    // and chord quality. The arranger can transpose the MAJ source pattern;
    // MIN/SEV variants are retained as boundaries but not merged into it.
    static bool ketronMarkerFromLabel(const juce::String& rawLabel, SectionType& out, bool& playable) {
        const auto s = compactLabel(rawLabel);
        const auto n = s.length();
        if (n < 6) return false;
        const auto quality = s.substring(n - 3);
        if (quality != "MAJ" && quality != "MIN" && quality != "SEV") return false;
        const auto part = s.substring(0, n - 3);
        playable = (quality == "MAJ");
        if (part == "ARRA") out = SectionType::MainA;
        else if (part == "ARRB") out = SectionType::MainB;
        else if (part == "ARRC") out = SectionType::MainC;
        else if (part == "ARRD") out = SectionType::MainD;
        else if (part == "FILA") out = SectionType::FillA;
        else if (part == "FILB") out = SectionType::FillB;
        else if (part == "FILC") out = SectionType::FillC;
        else if (part == "FILD") out = SectionType::FillD;
        else if (part == "BRKA") out = SectionType::Break;
        else if (part == "BRKB" || part == "BRKC" || part == "BRKD") playable = false; // model currently has one Break slot
        else if (part == "INT1") out = SectionType::Intro1;
        else if (part == "INT2") out = SectionType::Intro2;
        else if (part == "INT3") out = SectionType::Intro3;
        else if (part == "END1") out = SectionType::Outro1;
        else if (part == "END2") out = SectionType::Outro2;
        else if (part == "END3") out = SectionType::Outro3;
        else return false;
        return true;
    }

    static bool sectionFromLabel(const juce::String& rawLabel, SectionType& out) {
        const auto s = compactLabel(rawLabel);
        if (s == "SFF1" || s == "SFF2" || s == "SINT" || s == "ENDSEC" || s.isEmpty()) return false;
        if (s == "INTROA" || s == "INTRO1" || s == "INTROI") { out = SectionType::Intro1; return true; }
        if (s == "INTROB" || s == "INTRO2" || s == "INTROII") { out = SectionType::Intro2; return true; }
        if (s == "INTROC" || s == "INTRO3" || s == "INTROIII") { out = SectionType::Intro3; return true; }
        if (s == "MAINA" || s == "MAIN1" || s == "VAR1" || s == "VARIATIONA" || s == "VARIATION1") { out = SectionType::MainA; return true; }
        if (s == "MAINB" || s == "MAIN2" || s == "VAR2" || s == "VARIATIONB" || s == "VARIATION2") { out = SectionType::MainB; return true; }
        if (s == "MAINC" || s == "MAIN3" || s == "VAR3" || s == "VARIATIONC" || s == "VARIATION3") { out = SectionType::MainC; return true; }
        if (s == "MAIND" || s == "MAIN4" || s == "VAR4" || s == "VARIATIOND" || s == "VARIATION4") { out = SectionType::MainD; return true; }
        if (s == "BREAK" || s == "FILLINBA" || s == "FILLBA") { out = SectionType::Break; return true; }
        if (s == "FILLINAA" || s == "FILLAA" || s == "FILLA" || s == "FILL1") { out = SectionType::FillA; return true; }
        if (s == "FILLINBB" || s == "FILLBB" || s == "FILLB" || s == "FILL2") { out = SectionType::FillB; return true; }
        if (s == "FILLINCC" || s == "FILLCC" || s == "FILLC" || s == "FILL3") { out = SectionType::FillC; return true; }
        if (s == "FILLINDD" || s == "FILLDD" || s == "FILLD" || s == "FILL4") { out = SectionType::FillD; return true; }
        if (s == "ENDINGA" || s == "OUTROA" || s == "ENDING1" || s == "END1") { out = SectionType::Outro1; return true; }
        if (s == "ENDINGB" || s == "OUTROB" || s == "ENDING2" || s == "END2") { out = SectionType::Outro2; return true; }
        if (s == "ENDINGC" || s == "OUTROC" || s == "ENDING3" || s == "END3") { out = SectionType::Outro3; return true; }
        if (s == "ENDINGD" || s == "OUTROD" || s == "ENDING4" || s == "END4") { out = SectionType::Outro4; return true; }
        return false;
    }

    bool populateFromMidiFile(juce::MidiFile& midiFile, const juce::String& ext) {
        const short ppq = midiFile.getTimeFormat();
        if (ppq <= 0) { lastDiagnostic = "Unsupported MIDI time format (SMPTE instead of PPQ)."; return false; }

        std::vector<SectionMarker> markers;
        juce::StringArray markerLabelsSeen;
        std::vector<int> trackSections(static_cast<size_t>(midiFile.getNumTracks()), -1);
        std::vector<std::array<bool, 16>> trackChannels(static_cast<size_t>(midiFile.getNumTracks()));
        std::vector<juce::String> trackNames(static_cast<size_t>(midiFile.getNumTracks()));
        int noteCount = 0;

        // Read global tempo, meter, track names and Yamaha SFF section markers.
        for (int t = 0; t < midiFile.getNumTracks(); ++t) {
            const auto* seq = midiFile.getTrack(t);
            if (seq == nullptr) continue;
            for (int i = 0; i < seq->getNumEvents(); ++i) {
                const auto& msg = seq->getEventPointer(i)->message;
                if (msg.isNoteOnOrOff() || msg.isProgramChange() || msg.isController()) {
                    const int ch = juce::jlimit(0, 15, msg.getChannel() - 1);
                    trackChannels[static_cast<size_t>(t)][static_cast<size_t>(ch)] = true;
                    if (ch == 9) channelIsPercussion[static_cast<size_t>(ch)] = true;
                }
                if (msg.isProgramChange()) {
                    const int ch = juce::jlimit(0, 15, msg.getChannel() - 1);
                    channelPrograms[static_cast<size_t>(ch)] = msg.getProgramChangeNumber();
                } else if (msg.isController()) {
                    const int ch = juce::jlimit(0, 15, msg.getChannel() - 1);
                    const int cc = msg.getControllerNumber();
                    if (cc == 0) channelBankMsb[static_cast<size_t>(ch)] = msg.getControllerValue();
                    else if (cc == 32) channelBankLsb[static_cast<size_t>(ch)] = msg.getControllerValue();
                    else if (cc == 7) {
                        auto& initialVolume = channelVolumes[static_cast<size_t>(ch)];
                        if (initialVolume < 0) initialVolume = msg.getControllerValue();
                    }
                } else if (msg.isTempoMetaEvent()) {
                    const double spq = msg.getTempoSecondsPerQuarterNote();
                    if (spq > 0.0) tempoBPM = juce::jlimit(20.0, 400.0, 60.0 / spq);
                } else if (msg.isTimeSignatureMetaEvent()) {
                    msg.getTimeSignatureInfo(timeSigNum, timeSigDen);
                } else if (msg.isTrackNameEvent()) {
                    trackNames[static_cast<size_t>(t)] = msg.getTextFromTextMetaEvent().trim();
                    SectionType section;
                    if (sectionFromLabel(msg.getTextFromTextMetaEvent(), section)) {
                        trackSections[static_cast<size_t>(t)] = static_cast<int>(section);
                        sections[static_cast<size_t>(section)].present = true;
                    }
                } else if (msg.isMetaEvent()) {
                    // Yamaha style section labels are normally MIDI Marker
                    // meta-events (0x06). Accept Text (0x01), Cue Point (0x07)
                    // and Track Name (0x03) too: several converters/exporters
                    // write the same labels using those text-bearing event types.
                    const int metaType = msg.getMetaEventType();
                    if (metaType == 0x01 || metaType == 0x03 || metaType == 0x06 || metaType == 0x07) {
                        const auto label = msg.getTextFromTextMetaEvent().trim();
                        if (label.isNotEmpty() && !markerLabelsSeen.contains(label)) markerLabelsSeen.add(label);
                        if (metaType == 0x01 && label.startsWith("GHLOOP:")) {
                            juce::StringArray fields;
                            fields.addTokens(label, ":", "");
                            if (fields.size() == 4) {
                                const int sectionIndex = fields[1].getIntValue();
                                const int channel = fields[2].getIntValue();
                                const int bars = fields[3].getIntValue();
                                if (sectionIndex >= 0 && sectionIndex < kStyleSectionCount
                                    && channel >= 1 && channel <= 16 && bars >= 1 && bars <= 8)
                                    sections[static_cast<size_t>(sectionIndex)].trackLoopBars[static_cast<size_t>(channel - 1)] = bars;
                            }
                            continue;
                        }
                        SectionType section;
                        bool ketronPlayable = false;
                        if (ketronMarkerFromLabel(label, section, ketronPlayable)) {
                            detectedVendor = StyleVendor::Ketron;
                            const int sectionIndex = ketronPlayable ? static_cast<int>(section) : -1;
                            markers.push_back({ msg.getTimeStamp(), sectionIndex });
                            if (sectionIndex >= 0) {
                                sections[static_cast<size_t>(sectionIndex)].present = true;
                                if (metaType == 0x03)
                                    trackSections[static_cast<size_t>(t)] = sectionIndex;
                            }
                        } else if (sectionFromLabel(label, section)) {
                            const int sectionIndex = static_cast<int>(section);
                            markers.push_back({ msg.getTimeStamp(), sectionIndex });
                            sections[static_cast<size_t>(sectionIndex)].present = true;
                            if (metaType == 0x03)
                                trackSections[static_cast<size_t>(t)] = sectionIndex;
                        }
                    }
                }
            }
        }

         // Identify rhythm tracks from source names, including non-standard MIDI channel layouts.
        for (size_t t = 0; t < trackChannels.size(); ++t) {
            const auto name = trackNames[t].toLowerCase();
            const bool rhythm = name.contains("drum") || name.contains("perc") || name.contains("kit")
                || name.contains("rhy1") || name.contains("rhy2")
                || name.contains("rhythm 1") || name.contains("rhythm 2");
            if (rhythm)
                for (int ch = 0; ch < 16; ++ch)
                    if (trackChannels[t][static_cast<size_t>(ch)])
                        channelIsPercussion[static_cast<size_t>(ch)] = true;
        }

        std::stable_sort(markers.begin(), markers.end(), [](const auto& a, const auto& b) { return a.tick < b.tick; });
        // Multiple exporters can duplicate a marker at the same tick. Keep
        // only the last marker at that position, matching the actual section
        // boundary and avoiding zero-length phantom sections.
        if (!markers.empty()) {
            std::vector<SectionMarker> uniqueMarkers;
            for (size_t i = 0; i < markers.size();) {
                size_t j = i + 1;
                while (j < markers.size() && std::abs(markers[j].tick - markers[i].tick) < 0.0001) ++j;
                uniqueMarkers.push_back(markers[j - 1]);
                i = j;
            }
            markers.swap(uniqueMarkers);
        }
        const bool hasMarkers = !markers.empty();
        const double markerBeatsPerBar = juce::jmax(1.0, static_cast<double>(timeSigNum) * 4.0 / juce::jmax(1, timeSigDen));
        for (size_t i = 0; i + 1 < markers.size(); ++i) {
            const double spanTicks = markers[i + 1].tick - markers[i].tick;
            if (spanTicks <= 0.0) continue;
            if (markers[i].sectionIndex < 0 || markers[i].sectionIndex >= kStyleSectionCount) continue;
            auto& part = sections[static_cast<size_t>(markers[i].sectionIndex)];
            const int bars = juce::jlimit(1, 255, static_cast<int>(std::ceil((spanTicks / static_cast<double>(ppq)) / markerBeatsPerBar - 1.0e-9)));
            part.lengthBars = juce::jmax(part.lengthBars, bars);
        }
        bool hasTrackSectionNames = false;
        for (const int s : trackSections) if (s >= 0) { hasTrackSectionNames = true; break; }
        const bool isYamahaStyle = (detectedVendor == StyleVendor::Yamaha || ext == ".sty" || ext == ".prs" || ext == ".bcs" || ext == ".sst");

        if (!hasMarkers && !hasTrackSectionNames && isYamahaStyle) {
            lastDiagnostic = "Yamaha MIDI track loaded, but no recognized section markers were found. Text labels seen: "
                + (markerLabelsSeen.isEmpty() ? juce::String("<none>") : markerLabelsSeen.joinIntoString(" | "))
                + ". Expected markers such as Main A, Fill In AA, Intro A, Ending A.";
            return false;
        }

        const double beatsPerBar = juce::jmax(1.0, static_cast<double>(timeSigNum) * 4.0 / juce::jmax(1, timeSigDen));
        for (int t = 0; t < midiFile.getNumTracks(); ++t) {
            int activeMarker = -1;
            const auto* seq = midiFile.getTrack(t);
            if (seq == nullptr) continue;
            for (int i = 0; i < seq->getNumEvents(); ++i) {
                const auto& msg = seq->getEventPointer(i)->message;
                if (!msg.isNoteOn()) continue;
                const double tick = msg.getTimeStamp();
                int sectionIndex = -1;
                double sectionStartTick = 0.0;
                double sectionEndTick = -1.0;

                if (hasMarkers) {
                    while (activeMarker + 1 < static_cast<int>(markers.size()) && markers[static_cast<size_t>(activeMarker + 1)].tick <= tick)
                        ++activeMarker;
                    if (activeMarker >= 0) {
                        sectionIndex = markers[static_cast<size_t>(activeMarker)].sectionIndex;
                        sectionStartTick = markers[static_cast<size_t>(activeMarker)].tick;
                        if (activeMarker + 1 < static_cast<int>(markers.size()))
                            sectionEndTick = markers[static_cast<size_t>(activeMarker + 1)].tick;
                    }
                } else if (trackSections[static_cast<size_t>(t)] >= 0) {
                    sectionIndex = trackSections[static_cast<size_t>(t)];
                } else if (!hasTrackSectionNames) {
                    // Generic .mid/.kar files have no arranger semantics: keep a truthful single Main A fallback.
                    sectionIndex = static_cast<int>(SectionType::MainA);
                }

                if (sectionIndex < 0 || sectionIndex >= kStyleSectionCount) continue;
                auto& section = sections[static_cast<size_t>(sectionIndex)];
                section.present = true;
                StyleEvent ev;
                ev.beatOffset = juce::jmax(0.0, (tick - sectionStartTick) / static_cast<double>(ppq));
                ev.durationBeats = 0.25;
                ev.midiChannel = juce::jlimit(1, 16, msg.getChannel());
                ev.trackIndex = juce::jlimit(0, 15, ev.midiChannel - 1);
                ev.noteNumber = msg.getNoteNumber();
                ev.velocity = juce::jlimit(1, 127, static_cast<int>(msg.getVelocity()));
                double noteOffTick = tick + static_cast<double>(ppq) * 0.25;
                for (int nextIndex = i + 1; nextIndex < seq->getNumEvents(); ++nextIndex) {
                    const auto& nextMessage = seq->getEventPointer(nextIndex)->message;
                    const bool matchingOff = (nextMessage.isNoteOff()
                        || (nextMessage.isNoteOn() && nextMessage.getVelocity() <= 0))
                        && nextMessage.getChannel() == msg.getChannel()
                        && nextMessage.getNoteNumber() == msg.getNoteNumber();
                    if (matchingOff && nextMessage.getTimeStamp() > tick) {
                        noteOffTick = nextMessage.getTimeStamp();
                        break;
                    }
                }
                ev.durationBeats = juce::jmax(0.01, (noteOffTick - tick) / static_cast<double>(ppq));
                section.events.push_back(ev);
                ++noteCount;

                if (sectionEndTick > sectionStartTick) {
                    const int bars = juce::jlimit(1, 255, static_cast<int>(std::ceil(((sectionEndTick - sectionStartTick) / ppq) / beatsPerBar - 1.0e-9)));
                    section.lengthBars = juce::jmax(section.lengthBars, bars);
                }
            }
        }

        if (detectedVendor == StyleVendor::Ketron) {
            // Audya's documented MIDI layout uses channel 10 for Drum 1
            // and channel 9 for Drum 2/Groove.
            channelIsPercussion[8] = true;
            channelIsPercussion[9] = true;
        }

        if (noteCount == 0) {
            lastDiagnostic = "No playable NoteOn events were found inside recognized style sections.";
            return false;
        }

        int detectedSections = 0;
        juce::StringArray names;
        for (int i = 0; i < kStyleSectionCount; ++i) {
            auto& sec = sections[static_cast<size_t>(i)];
            if (!sec.present && sec.events.empty()) continue;
            ++detectedSections;
            if (!sec.events.empty()) {
                const auto maxBeat = std::max_element(sec.events.begin(), sec.events.end(),
                    [](const StyleEvent& a, const StyleEvent& b) { return a.beatOffset < b.beatOffset; })->beatOffset;
                const int noteBars = juce::jlimit(1, 255, static_cast<int>(std::ceil((maxBeat + 0.001) / beatsPerBar)));
                sec.lengthBars = juce::jmax(sec.lengthBars, noteBars);
            }
            names.add(sectionDisplayName(static_cast<SectionType>(i)));
        }

        lastDiagnostic = "Loaded " + juce::String(noteCount) + " notes in " + juce::String(detectedSections) +
            " sections: " + names.joinIntoString(", ") + " (" + juce::String(markers.size()) + " recognized section markers; "
            + juce::String(markerLabelsSeen.size()) + " text labels inspected)";
        return detectedSections > 0;
    }

    static juce::String sectionDisplayName(SectionType s) {
        switch (s) {
            case SectionType::Intro1: return "Intro A"; case SectionType::Intro2: return "Intro B"; case SectionType::Intro3: return "Intro C";
            case SectionType::MainA: return "Main A"; case SectionType::MainB: return "Main B"; case SectionType::MainC: return "Main C"; case SectionType::MainD: return "Main D";
            case SectionType::FillA: return "Fill In AA"; case SectionType::FillB: return "Fill In BB"; case SectionType::FillC: return "Fill In CC"; case SectionType::FillD: return "Fill In DD";
            case SectionType::Outro1: return "Ending A"; case SectionType::Outro2: return "Ending B"; case SectionType::Outro3: return "Ending C"; case SectionType::Outro4: return "Ending D";
            case SectionType::Break: return "Break";
        }
        return "Unknown";
    }
};
