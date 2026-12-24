#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "ChordDetector.h"
#include "StyleParser.h"
#include "StyParser.h"
#include <array>
#include <cstdint>
#include <atomic>
#include <set>
#include <vector>
#include <memory>
#include <functional>

enum class ArrangerStartMode {
    Button = 0,
    SyncStart = 1,
    PlayUntilStop = 3
};

struct HostedTrackSlot {
    std::atomic<bool> muted{false};
    std::atomic<bool> solo{false};
    std::atomic<float> volume{0.8f};
    std::atomic<float> pan{0.0f}; // -1.0 = L, 0.0 = centre, +1.0 = R
    std::atomic<int> octaveTranspose{0};
    std::atomic<float> outputLevel{0.0f};
    juce::String hostedPluginName{};
    juce::String hostedPluginIdentifier;
    juce::String hostedPluginDescriptionXml;
    juce::String pendingPluginStateIdentifier;
    juce::String pendingPluginStateBase64;
    std::unique_ptr<juce::AudioPluginInstance> pluginInstance;
    juce::CriticalSection pluginUseLock; // serializes audio processing and VSTi lifecycle calls for this slot
    bool pluginPrepared = false; // guarded by pluginInstanceLock
    juce::MidiBuffer pendingMidi;
    std::atomic<int> pendingProgramBankMsb{0};
    std::atomic<int> pendingProgramBankLsb{0};
    std::atomic<int> pendingProgramNumber{-1};
    std::atomic<bool> pendingProgramChange{false};
    std::atomic<bool> recordArmed{false};
    juce::MidiMessageSequence recordedMidi;
    double recordedMidiOriginSeconds = -1.0;
};

class GalaxyHunterOneProcessor : public juce::AudioProcessor, private juce::Timer {
public:
    GalaxyHunterOneProcessor();
    ~GalaxyHunterOneProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Galaxy Hunter One"; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    void notifyStateChanged() { updateHostDisplay(juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged(true)); }

    juce::AudioPluginFormatManager pluginFormatManager;
    juce::KnownPluginList knownPlugins;
    std::atomic<bool> isScanningPlugins{false};
    std::atomic<bool> stopPluginScanRequested{false};
    void requestStopPluginScan() { stopPluginScanRequested.store(true); }
    std::atomic<bool> rememberScannedPlugins{true};
    juce::String lastPluginError;
    juce::String scanFailureDetails;
    juce::String currentScanningPlugin;
    juce::CriticalSection scanStatusLock;
    void setCurrentScanningPlugin(const juce::String& name);
    juce::String getCurrentScanningPlugin() const;
    juce::StringArray vst3ScanFolders;
    juce::StringArray vst2ScanFolders;

    void addVst3ScanFolder(const juce::File& folder);
    void addVst2ScanFolder(const juce::File& folder);
    void removeScanFolder(bool isVst3, int index);
    void saveScanFoldersToDisk() const;
    void loadScanFoldersFromDisk();
    bool isRememberingScannedPlugins() const { return rememberScannedPlugins.load(); }
    void setRememberScannedPlugins(bool shouldRemember);
    void saveKnownPluginsToDisk() const;
    void loadKnownPluginsFromDisk();

    static bool isInstrumentPlugin(const juce::PluginDescription& desc);
    void filterKnownPluginsToInstrumentsOnly();
    void scanDefaultVst3Plugins(bool onlyNew = false);
    void scanDefaultVst3PluginsAsync(bool onlyNew = false, std::function<void()> completion = {});
    bool loadPluginForTrack(int trackIndex, const juce::PluginDescription& desc,
                            std::function<void(bool, juce::String)> completion = {});
    bool selectBestProgramForTrack(int trackIndex, const juce::String& instrumentHint,
                                  juce::String* selectedProgramName = nullptr, int* matchScore = nullptr);
    juce::String getProgramInventoryInfoForTrack(int trackIndex);
    bool selectFirstMatchingProgramForTrack(int trackIndex, const juce::String& instrumentHint);
    bool queueProgramChangeForTrack(int trackIndex, int bankMsb, int bankLsb, int program);
    int queueStyleProgramChanges(bool includeBankSelect);
    bool isPluginLoadingForTrack(int trackIndex) const;
    bool unloadPluginInstanceForTrack(int trackIndex);
    bool isPluginLoadedForTrack(int trackIndex) const;
    int getLoadedHostedPluginCount() const;
    int getStoredUnloadedPluginCount() const;
    void clearPluginForTrack(int trackIndex);
    void clearAllHostedPlugins();
    bool exportRecordedMidi(int trackIndex, const juce::File& destination);
    void clearRecordedMidi(int trackIndex);
    bool isLicenseValid() const noexcept { return licenseValid.load(); }
    bool activateLicense(const juce::String& enteredCode);
    juce::String getLicenseStatus() const;

    std::array<HostedTrackSlot, 24> tracks;
    std::atomic<bool> isPlaying{false};
    std::atomic<bool> panicRequested{false};
    void requestMidiPanic() { panicRequested.store(true); }
    std::atomic<double> tempoBPM{120.0};
    std::atomic<int> splitPoint{60};
    // Legacy split values remain for migration from older saved projects.
    std::atomic<int> soloSplitPoint1{72};
    std::atomic<int> soloSplitPoint2{84};
    std::array<std::atomic<int>, 3> soloLayerLow{{ std::atomic<int>{60}, std::atomic<int>{72}, std::atomic<int>{84} }};
    std::array<std::atomic<int>, 3> soloLayerHigh{{ std::atomic<int>{71}, std::atomic<int>{83}, std::atomic<int>{108} }};
    std::array<std::atomic<int>, 3> soloZoneTrack{{ std::atomic<int>{0}, std::atomic<int>{1}, std::atomic<int>{2} }};
    std::array<std::atomic<int>, 3> soloZoneSecondaryTrack{{ std::atomic<int>{3}, std::atomic<int>{4}, std::atomic<int>{5} }};
    std::array<std::atomic<bool>, 3> soloLayerEnabled{{ std::atomic<bool>{true}, std::atomic<bool>{true}, std::atomic<bool>{true} }};
    std::atomic<int> liveInputTrack{0};
    std::atomic<bool> autoFillIn{true};
    std::atomic<bool> dawSync{false};
    std::atomic<int> preferredMainVariation{static_cast<int>(SectionType::MainA)};
    std::atomic<int> arrangerStartMode{1};
    juce::String keyboardShortcutState;
    juce::CriticalSection keyboardShortcutStateLock;
    std::array<std::atomic<int>, 128> midiShortcutActionByNote;
    std::atomic<int> midiShortcutLearnAction{-1};
    std::atomic<int> learnedMidiShortcutNote{-1};
    std::atomic<int> pendingMidiShortcutAction{-1};
    juce::MidiBuffer midiShortcutPassThrough;
    std::atomic<bool> leftHandStartRequest{false};
    std::atomic<int> masterTranspose{0};
    // Live performance controls: MIDI pitch wheel (0..16383, centre 8192) and modulation CC1 (0..127).
    std::atomic<int> pitchBendValue{8192};
    std::atomic<int> modulationValue{0};
    std::atomic<float> masterVolume{0.9f};
    std::atomic<int> windowTransparencyPercent{0};
    std::atomic<int> chordMode{0};
    std::atomic<int> preferredVendor{0};
    std::array<std::atomic<bool>, 128> livePressedNotes{};
    std::atomic<int> lastPressedMidiNote{-1};

    SectionType currentSection = SectionType::MainA;
    SectionType pendingSection = SectionType::MainA;
    int autoFillRotationIndex = 0;
    bool sectionChangePending = false;
    bool playingFillBeforeNext = false;
    SectionType postFillSection = SectionType::MainA;

    ChordDetector chordDetector;
    DetectedChord currentChord;
    int oneFingerRootNote = -1;
    void updateCurrentChordLocked();
    StyleParser styleParser;
    StyParser& styParser = styleParser;
    // Per-style, per-MIDI-channel octave correction inferred from source note registers.
    // Chord channels 12-14 are aligned dynamically against the source voicing at each hit.
    std::array<std::atomic<int>, 16> automaticOctaveTranspose{};
    void recalculateAutomaticOctaveTransposition();
    void resetBassTransposeTracking();

    void requestSection(SectionType next);
    void resetSectionSelectionToFirstAvailable();
    void setPlaying(bool play);
    void handleVirtualKeyNote(int midiNote, bool isDown);
    void queueStylePreviewNote(int midiChannel, int midiNote, bool isDown);
    struct StyleRecordEvent { int type = 0; int note = 60; int velocity = 90; double beat = 0.0; };
    void beginStyleRecording(int midiChannel, int sectionIndex, bool replaceMode, int quantizeId, int countInBars, bool waitForFirstKey = false);
    void stopStyleRecording();
    bool popStyleRecordEvent(StyleRecordEvent& event);
    bool isStyleRecordArmedOrActive() const { return styleRecordArmed.load() || styleRecordActive.load() || styleRecordCountingIn.load(); }
    bool isStyleRecordWaitingForFirstKey() const { return styleRecordArmed.load(); }
    bool isShuttingDown() const { return shuttingDown.load(); }
    bool isPluginRestorePending() const { return pluginRestoreRequested.load(); }
    int getStyleRecordChannel() const { return styleRecordChannel.load(); }
    int getStylePlaybackChannel() const { return stylePlaybackChannel.load(); }
    double getStyleRecordBeat() const { return styleRecordBeat.load(); }
    void setStyleMetronomeEnabled(bool enabled) { styleMetronomeEnabled.store(enabled); }
    void startStylePlayback(int midiChannel, int sectionIndex);
    void stopStylePlayback();
    bool isStylePlaybackActive() const { return stylePlaybackActive.load(); }

    juce::String loadedStyleName = "None (use .sty import)";
    juce::String loadedStylePath;

private:
    std::atomic<bool> licenseValid{false};
    juce::String activeLicenseCode;
    juce::StringArray consumedLicenseCodes;
    static juce::File getLicenseStateFile();
    void loadLicenseState();
    void saveLicenseState() const;
    double currentSampleRate = 44100.0;
    int currentBlockSize = 512;
    double currentBeat = 0.0;
    double recordingTimeSeconds = 0.0;
    int clockTickCounter = 0;
    int lastSentPitchBend = 8192;
    int lastSentModulation = 0;
    double currentSectionStartBeat = 0.0;
    struct ScheduledStyleNoteOff {
        double beat = 0.0;
        int trackIndex = 8;
        int channel = 1;
        int note = 60;
        int velocity = 90;
        int sourceRegister = 60;
        std::uint64_t groupId = 0;
    };
    std::vector<ScheduledStyleNoteOff> scheduledStyleNoteOffs;
    std::uint64_t nextScheduledStyleGroupId = 1;
    std::atomic<bool> flushStyleNotesRequested{false};

    std::set<int> heldLeftHandNotes;
    // Last non-empty left-hand chord confirmed after the 65 ms debounce.
    // It remains available after key release so style chord tracks never fall back to single notes.
    std::set<int> lastConfirmedLeftHandChordNotes;
    int chordDebounceSamplesRemaining = 0;
    bool chordUpdatePending = false;
    juce::MidiBuffer virtualMidiInput;
    std::array<juce::MidiBuffer, 24> stylePreviewMidi;
    // Live MIDI monitor for the armed Style Editor track; consumed only by its hosted VSTi.
    std::array<juce::MidiBuffer, 24> styleRecordMonitorMidi;
    std::atomic<bool> styleRecordArmed{false}, styleRecordActive{false}, styleRecordCountingIn{false};
    std::atomic<bool> styleRecordWaitForFirstKey{false};
    std::atomic<int> styleRecordChannel{1}, styleRecordSection{3}, styleRecordQuantizeId{1}, styleRecordCountInBars{1};
    std::atomic<bool> styleRecordReplaceMode{false}, styleMetronomeEnabled{false};
    std::atomic<double> styleRecordBeat{0.0}, styleRecordCountInElapsed{0.0};
    std::atomic<bool> stylePlaybackActive{false}, stylePlaybackStartRequested{false}, stylePlaybackStopRequested{false};
    std::atomic<int> stylePlaybackChannel{1}, stylePlaybackSection{3};
    std::atomic<int> stylePlaybackTransposeSemitones{0};
    double stylePlaybackBeat = 0.0; // audio-thread owned, in beats
    std::array<StyleRecordEvent, 2048> styleRecordQueue{};
    std::atomic<std::uint32_t> styleRecordWrite{0}, styleRecordRead{0};
    juce::CriticalSection virtualMidiLock;
    juce::CriticalSection stateLock;
    juce::CriticalSection pluginInstanceLock;
    juce::CriticalSection pluginLoadLock;
    juce::ThreadPool pluginLoadThread{ 1 };
    juce::ThreadPool pluginScanThread{ 1 };
    std::atomic<bool> shuttingDown{false};
    std::atomic<bool> audioDevicePrepared{false};
    std::atomic<bool> pluginRestoreRequested{false};
    std::array<std::atomic<std::uint64_t>, 24> pluginLoadGeneration{};
    std::array<std::atomic<bool>, 24> pluginLoading{};

    struct SynthVoice {
        bool active = false;
        int note = 0;
        int channel = 1;
        int trackIndex = 0;
        double phase = 0.0;
        float velocity = 0.0f;
        float env = 0.0f;
    };
    std::array<SynthVoice, 32> voices;
    struct SoloHeldNoteRoute { std::array<int, 8> outputNoteByTrack{{ -1, -1, -1, -1, -1, -1, -1, -1 }}; };
    // Audio-thread snapshot preserves exact NoteOn destinations and transposed pitches for NoteOff.
    std::array<std::array<SoloHeldNoteRoute, 128>, 16> soloHeldNoteRoutes{};
    double metronomeOscillatorPhase = 0.0;

    static juce::File getScanConfigFile();
    static juce::File getKnownPluginsFile();
    static juce::File getRememberSettingFile();
    static juce::String getTrackLabel(int trackIndex);
    static juce::String getGalaxyTrackLabel(int trackIndex);
    void triggerInternalVoice(int trackIndex, int channel, int note, float velocity, bool noteOn);
    int transposeNoteSTT(int note, int channel, int trackIndex);
    // Audio-thread state used to keep successive bass notes in the nearest octave.
    std::array<std::atomic<int>, 16> lastTransposedBassNote{};
    void advanceSectionAtBarBoundary();
    void timerCallback() override;
};
