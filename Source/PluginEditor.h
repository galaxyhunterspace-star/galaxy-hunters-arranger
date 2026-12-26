#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include <array>
#include <set>
#include <vector>

class Pa1000LookAndFeel : public juce::LookAndFeel_V4 {
public:
    Pa1000LookAndFeel();
    void releaseCachedImages() noexcept;
    const juce::Image& getPanelTexture() const noexcept;
    const juce::Image& getHardwareButtonImage() const noexcept;
    const juce::Image& getHardwareButtonSmallImage() const noexcept;
    const juce::Image& getRotaryKnobImage() const noexcept;
    const juce::Image& getVerticalFaderCapImage() const noexcept;
    const juce::Image& getHorizontalFaderCapImage() const noexcept;
    void setSkin(int newSkin) { skinIndex = juce::jlimit(0, 1, newSkin); }
    int getSkin() const { return skinIndex; }
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          const juce::Slider::SliderStyle style, juce::Slider& slider) override;

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;
    void drawButtonText(juce::Graphics& g, juce::TextButton& button,
                        bool shouldDrawButtonAsHighlighted,
                        bool shouldDrawButtonAsDown) override;
    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override;
    juce::Font getTextButtonFont(juce::TextButton& button, int buttonHeight) override;
    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& comboBox) override;
    juce::Font getComboBoxFont(juce::ComboBox& comboBox) override;
    juce::Font getLabelFont(juce::Label& label) override;
private:
    int skinIndex = 0;
    juce::Image panelTextureDark;
    juce::Image panelTextureLight;
    juce::Image hardwareButtonImage;
    juce::Image hardwareButtonSmallImage;
    juce::Image hardwareButtonImageSilver;
    juce::Image hardwareButtonSmallImageSilver;
    juce::Image rotaryKnobImage;
    juce::Image rotaryKnobImageNeon;
    juce::Image verticalFaderCapImage;
    juce::Image verticalFaderCapImageNeon;
    juce::Image horizontalFaderCapImage;
    juce::Image horizontalFaderCapImageNeon;
    juce::Image buttonWithShadowImage;
    juce::Image knobWithShadowImage;
    juce::Image panoramaKnobImage;
    juce::Image panoramaKnobShadowImage;
    juce::Image faderWithShadowImage;
    juce::Image pitchBenderWithShadowImage;
    juce::Image modulationWithShadowImage;
    juce::Image knobDownImage;
    juce::Image knobMiddleImage;
    juce::Image knobUpImage;
    juce::Image startWithShadowImage;
    juce::Image stopWithShadowImage;
};

class VstPathsOptionsWindow : public juce::DocumentWindow {
public:
    VstPathsOptionsWindow(GalaxyHunterOneProcessor& proc, Pa1000LookAndFeel& lookAndFeel,
                          std::function<void(bool)> onScanRequested);
    void closeButtonPressed() override;

private:
    class ContentComponent : public juce::Component {
    public:
        ContentComponent(GalaxyHunterOneProcessor& proc, VstPathsOptionsWindow& owner, std::function<void(bool)> onScanRequested);
        void paint(juce::Graphics& g) override;
        void resized() override;

    private:
        void refreshLists();
        void addFolder(bool forVst3);

        GalaxyHunterOneProcessor& processor;
        VstPathsOptionsWindow& ownerWindow;
        std::function<void(bool)> scanCallback;

        juce::TextButton addVst3Btn{"+ ADD VST3 FOLDER"};
        juce::TextButton removeVst3Btn{"REMOVE SELECTED VST3"};
        juce::ListBox vst3ListBox;

        juce::TextButton addVst2Btn{"+ ADD VST2 FOLDER (.DLL)"};
        juce::TextButton removeVst2Btn{"REMOVE SELECTED VST2"};
        juce::ListBox vst2ListBox;

        juce::ToggleButton rememberPluginsBtn{"REMEMBER SCANNED INSTRUMENTS"};
        juce::Label rememberPluginsCaption{"rememberPluginsCaption", "REMEMBER SCANNED INSTRUMENTS"};
        juce::Label transparencyLabel{"transparencyLabel", "WINDOW TRANSPARENCY"};
        juce::Slider transparencySlider;
        juce::TextButton scanNowBtn{"SCAN NOW"};
        juce::TextButton scanNewBtn{"SCAN NEW VSTi"};
        juce::TextButton closeBtn{"CLOSE"};
        juce::Label licenseTitle{"licenseTitle", "PRODUCT ACTIVATION"};
        juce::TextEditor licenseCodeInput;
        juce::TextButton activateLicenseBtn{"ACTIVATE"};
        juce::Label addVst3Caption{"addVst3Caption", "ADD VST3 FOLDER"};
        juce::Label removeVst3Caption{"removeVst3Caption", "REMOVE VST3"};
        juce::Label addVst2Caption{"addVst2Caption", "ADD VST2 FOLDER"};
        juce::Label removeVst2Caption{"removeVst2Caption", "REMOVE VST2"};
        juce::Label activateCaption{"activateCaption", "ACTIVATE"};
        juce::Label scanNowCaption{"scanNowCaption", "SCAN NOW"};
        juce::Label scanNewCaption{"scanNewCaption", "SCAN NEW VSTi"};
        juce::Label closeCaption{"closeCaption", "CLOSE"};
        juce::Label licenseStatusLabel{"licenseStatus", ""};

        class StringListModel : public juce::ListBoxModel {
        public:
            explicit StringListModel(juce::StringArray& itemsRef) : items(itemsRef) {}
            int getNumRows() override { return items.size(); }
            void paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override;
        private:
            juce::StringArray& items;
        };

        StringListModel vst3Model{processor.vst3ScanFolders};
        StringListModel vst2Model{processor.vst2ScanFolders};
        std::unique_ptr<juce::FileChooser> folderChooser;
    };

    std::unique_ptr<ContentComponent> content;
};

class HostedPluginEditorWindow : public juce::DocumentWindow {
public:
    explicit HostedPluginEditorWindow(juce::AudioPluginInstance& plugin, bool startPinned = true,
                                      std::function<void()> onClose = {});
    ~HostedPluginEditorWindow() override;
    void closeButtonPressed() override;
    bool hasPluginEditor() const { return pluginEditor != nullptr; }
    void setPinned(bool pinned);
    bool isPinned() const { return pinnedState; }

private:
    juce::AudioProcessorEditor* pluginEditor = nullptr;
    std::function<void()> onCloseCallback;
    juce::TextButton pinButton{"PIN"};
    bool pinnedState = true;
    void layoutPinButton();
};

class VstiStatusWindow : public juce::DocumentWindow {
public:
    VstiStatusWindow(GalaxyHunterOneProcessor& processor, Pa1000LookAndFeel& lookAndFeel,
                     std::function<juce::String(int)> trackNameProvider);
    void closeButtonPressed() override;
    void visibilityChanged() override;
    void refresh();
private:
    class Content : public juce::Component, private juce::Timer {
    public:
        Content(GalaxyHunterOneProcessor& processor, std::function<juce::String(int)> trackNameProvider);
        void paint(juce::Graphics& g) override;
        void setMonitoring(bool shouldMonitor);
    private:
        void timerCallback() override;
        GalaxyHunterOneProcessor& processor;
        std::function<juce::String(int)> getTrackName;
    };
    std::unique_ptr<Content> content;
};

class PanelResizeGrip : public juce::Component {
public:
    explicit PanelResizeGrip(std::function<void(float, float)> dragCallback);
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
private:
    std::function<void(float, float)> callback;
    juce::Point<float> lastPosition;
};

class PanelMoveGrip : public juce::Component {
public:
    explicit PanelMoveGrip(std::function<void(float, float)> dragCallback);
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
private:
    std::function<void(float, float)> callback;
    juce::Point<float> lastPosition;
};

class SplitPointMarker : public juce::Component {
public:
    explicit SplitPointMarker(std::function<void(int, const std::array<int, 3>&, const std::array<int, 3>&)> changed);
    void setLayerRanges(int chordSplit, const std::array<int, 3>& lows, const std::array<int, 3>& highs);
    void setKeySpan(int firstMidiNote, int whiteKeyCount);
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
private:
    static juce::String noteName(int midiNote);
    int noteFromX(float x) const;
    float xForNote(int midiNote) const;
    int firstMidiNote = 36;
    int whiteKeyCount = 42;
    int chordSplitNote = 60;
    std::array<int, 3> layerLow{{ 60, 72, 84 }};
    std::array<int, 3> layerHigh{{ 71, 83, 108 }};
    int activeHandle = 0; // 0=chord split, 1..6=layer low/high handles
    std::function<void(int, const std::array<int, 3>&, const std::array<int, 3>&)> onChanged;
};

class FiveOctaveKeyboard : public juce::Component {
public:
    explicit FiveOctaveKeyboard(std::function<void(int, bool)> noteCallback);
    void setHighlightedPitchClasses(const std::array<bool, 12>& activePC, int splitNote);
    void setLivePressedNotes(const std::array<bool, 128>& pressed);
    void setKeySpan(int firstMidiNote, int whiteKeyCount);
    void setSoloLayerRanges(int chordSplit, const std::array<int, 3>& lows, const std::array<int, 3>& highs);
    int getFirstMidiNote() const { return firstNote; }
    int getWhiteKeyCount() const { return numWhiteKeys; }
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;
private:
    int getNoteAt(juce::Point<float> position) const;
    void updateHeldNote(int newNote);
    std::function<void(int, bool)> callback;
    int heldNote = -1;
    int splitMidiNote = 60;
    int firstNote = 36;
    int numWhiteKeys = 46;
    int layerChordSplit = 60;
    std::array<int, 3> layerLow{{ 60, 72, 84 }};
    std::array<int, 3> layerHigh{{ 71, 83, 108 }};
    std::array<bool, 12> chordPitchClasses{};
    std::array<bool, 128> livePressedNotes{};
};

class SpringReturnPitchSlider : public juce::Slider {
public:
    SpringReturnPitchSlider() : juce::Slider() {}
    void mouseUp(const juce::MouseEvent& event) override {
        juce::Slider::mouseUp(event);
        setValue(0.0, juce::sendNotificationSync);
    }
};


class ZoneRoutingWindow : public juce::DocumentWindow {
public:
    explicit ZoneRoutingWindow(GalaxyHunterOneProcessor& processor);
    void closeButtonPressed() override;
    void refresh();

private:
    class Content : public juce::Component {
    public:
        explicit Content(GalaxyHunterOneProcessor& p) : processor(p) {}
        void paint(juce::Graphics& g) override;
    private:
        GalaxyHunterOneProcessor& processor;
    };
    Content* content = nullptr;
};

class GalaxyHunterOneEditor : public juce::AudioProcessorEditor,
                            public juce::KeyListener,
                            private juce::Timer {
public:
    explicit GalaxyHunterOneEditor(GalaxyHunterOneProcessor&);
    ~GalaxyHunterOneEditor() override;

    void paint(juce::Graphics&) override;
    void paintOverChildren(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key, juce::Component*) override;
    bool keyStateChanged(bool isKeyDown, juce::Component*) override;
    void mouseMove(const juce::MouseEvent& e) override;

private:
    void timerCallback() override;
    struct ShortcutBinding {
        juce::String id;
        juce::String label;
        juce::Button* button = nullptr;
        int keyCode = 0;
        int modifiers = 0;
        int midiNote = -1;
    };
    void registerShortcutButton(juce::Button& button, const juce::String& id,
                                const juce::String& label, int defaultKeyCode = 0);
    void openShortcutAssignment(juce::Button* button);
    void loadShortcutBindings();
    void saveShortcutBindings();
    void rebuildMidiShortcutMap();
    void triggerAsyncScan(bool onlyNew = false);
    void openVstOptionsDialog();
    void openStyleEditorWindow(int midiChannel = 0);
    void openPluginMenuForTrack(int trackIndex, juce::Button* targetButton = nullptr);
    void openPluginBatchSelectionMenu(bool drums = false);
    void applyPluginToInstrumentTracks(const juce::PluginDescription& selectedDescription, bool drums);
    void openPluginEditorForTrack(int trackIndex);
    void refreshStyleTrackLabels();
    void updateHostedPluginResidency();
    void applyTheme();
    int getBoundTrackForSlot(int slotIndex) const;
    int getActiveStyleTrackCount() const;
    int mapComputerKeyToNote(int keyCode) const;
    juce::String getSectionName(SectionType s) const;

    GalaxyHunterOneProcessor& processor;
    Pa1000LookAndFeel paLookAndFeel;

    juce::TextButton startStopBtn{"START / STOP"};
    juce::TextButton panicBtn{"MIDI PANIC"};
    juce::Label styleEditorLabel{"styleEditorLabel", "STYLE EDITOR"};
    std::array<juce::TextButton, 24> styleEditButtons;
    juce::TextButton arrangerMixerBtn{"ARRANGER MIXER"};
    juce::TextButton showVstiStatusBtn{"SHOW VSTi STATUS"};
    juce::TextButton soloSoundsBtn{"SOLO SOUNDS"};
    int nextFillIndex = 0;
    juce::ComboBox startModeSelector;
    juce::ComboBox chordModeSelector;
    juce::TextButton chordModeButton{"CHORD MODE"};
    juce::TextButton startModeButton{"START MODE"};
    juce::TextButton holdModeBtn{"HOLD"};
    SplitPointMarker splitPointMarker{[this](int chordSplit, const std::array<int, 3>& lows, const std::array<int, 3>& highs) {
        processor.splitPoint.store(chordSplit);
        for (int i = 0; i < 3; ++i) {
            const int low = juce::jlimit(chordSplit, 108, lows[static_cast<size_t>(i)]);
            const int high = juce::jlimit(low, 108, highs[static_cast<size_t>(i)]);
            processor.soloLayerLow[static_cast<size_t>(i)].store(low);
            processor.soloLayerHigh[static_cast<size_t>(i)].store(high);
        }
        processor.soloSplitPoint1.store(processor.soloLayerLow[1].load());
        processor.soloSplitPoint2.store(processor.soloLayerLow[2].load());
        processor.notifyStateChanged();
    }};
    juce::TextButton loadStyBtn{"SELECT STYLE"};
    juce::TextButton scanPluginsBtn{"SCAN VSTi"};
    juce::TextButton vstOptionsBtn{"OPTIONS"};
    juce::TextButton skinButton{"SKIN: BLUE"};
    int currentSkin = 0;
    juce::TextButton loadSelectedVstiBtn{"LOAD VSTi INSTRUMENTS"};
    juce::TextButton globalTransposeUpButton{"▲"};
    juce::TextButton globalTransposeDownButton{"▼"};
    juce::Label globalTransposeLabel{"globalTransposeLabel", "GLOBAL TRANSPOSE"};
    juce::TextButton loadDrumsVstiBtn{"LOAD VSTi DRUMS"};
    juce::TextButton applyStyleProgramChangeBtn{"AUTO ASSIGN + APPLY PC"};
    juce::TextButton jadeProgramTestBtn{"JADE PROGRAM TEST"};
    juce::ComboBox styleProgramModeSelector;
    juce::Label scanStatusLabel{"scanStatusLabel", ""};
    FiveOctaveKeyboard pianoKeyboard;


    std::array<juce::TextButton, kStyleSectionCount> sectionButtons;

    std::array<juce::Label, 24> trackNameLabels;
    std::array<juce::Label, 24> trackToneLabels;
    std::array<juce::ToggleButton, 24> soloButtons;
    std::array<float, 24> meterPeakHold{};
    std::array<juce::ToggleButton, 24> muteButtons;
    std::array<juce::Slider, 24> volSliders;
    std::array<juce::Label, 24> volumeValueLabels;
    std::array<juce::Slider, 24> panSliders;
    std::array<juce::Label, 24> panValueLabels;
    std::array<std::array<juce::Label, 3>, 24> panScaleLabels;
    juce::Slider tempoSlider;
    juce::TextButton tempoUpButton{"▲"};
    juce::TextButton tempoDownButton{"▼"};
    juce::ToggleButton dawSyncButton{"TEMPO SYNC"};
    juce::TextEditor leftHandReactionInput;
    juce::TextButton applyLeftHandReactionButton{"SET"};
    SpringReturnPitchSlider pitchWheelSlider;
    juce::Slider modulationWheelSlider;
    std::array<juce::TextButton,24> octaveDownButtons;
    std::array<juce::TextButton,24> octaveUpButtons;
    std::array<juce::TextButton, 24> pluginSelectButtons;
    std::array<juce::DrawableButton, 24> pluginOpenButtons;
    std::array<juce::TextButton, 3> soloSecondarySelectButtons;
    std::array<juce::DrawableButton, 3> soloSecondaryOpenButtons;


    int selectedPartSlot = 0;
    int selectedVariationSlot = 0;
    int blinkCounter = 0;
    bool blinkPhase = true;
    std::array<juce::String, 16> styleTrackLabels{{"RHY1","RHY2","BASS","CHD1","CHD2","PAD","PHR1","PHR2"}};
    std::array<int, 16> styleTrackIndices{{-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1}};
    juce::Rectangle<float> rightViewToggleRect{};
    juce::Rectangle<float> mixerBankSwitchRect{};
    std::array<juce::Rectangle<float>, kStyleSectionCount> partTiles{};
    std::array<SectionType, kStyleSectionCount> visibleSectionTypes{};
    int visibleSectionCount = 0;
    void rebuildVisibleSectionTiles();
    juce::Rectangle<float> breakBtnRect{};
    juce::Rectangle<float> transportPlayRect{};
    juce::Rectangle<float> transportStopRect{};

    std::set<int> pressedKeys;
    std::vector<ShortcutBinding> shortcutBindings;
    juce::Button* shortcutHoverButton = nullptr;
    bool shortcutAssignmentOpen = false;
    int pendingMidiShortcutBindingIndex = -1;
    std::unique_ptr<juce::FileChooser> fileChooser;
    std::unique_ptr<VstPathsOptionsWindow> optionsWindow;
    std::unique_ptr<juce::DocumentWindow> styleEditorWindow;
    std::array<std::unique_ptr<HostedPluginEditorWindow>, 24> pluginEditorWindows;
    std::unique_ptr<VstiStatusWindow> vstiStatusWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GalaxyHunterOneEditor)
};
