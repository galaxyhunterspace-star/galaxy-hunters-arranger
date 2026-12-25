#include "PluginEditor.h"
#include "BinaryData.h"
#include <limits>
#include <cmath>
#include <utility>

namespace {
int gArrangerSkin = 0;

struct EditorPalette {
    juce::Colour accent;
    juce::Colour chassisTop, chassisBottom, chassisEdge;
    juce::Colour panelTop, panelBottom, panelHeader, panelEdge;
    juce::Colour cardTop, cardBottom, cardEdge;
    juce::Colour primaryText, secondaryText, mutedText;
    juce::Colour styleTrack, soloTrack;
    juce::Colour parameterTag, parameterAccent;
    juce::Colour wheelTop, wheelBottom, wheelInset;
    juce::Colour controlTop, controlBottom, controlEdge;
};

const EditorPalette& themePalette() {
    static const EditorPalette dark{
        juce::Colour(0xff22b8ff),
        juce::Colour(0xff343a43), juce::Colour(0xff11151b), juce::Colour(0xff68717d),
        juce::Colour(0xff202832), juce::Colour(0xff090d13), juce::Colour(0xff21130f), juce::Colour(0xff758392),
        juce::Colour(0xff25140f), juce::Colour(0xff090d12), juce::Colour(0xff593323),
        juce::Colour(0xfff1f5f9), juce::Colour(0xffcbd5e1), juce::Colour(0xff8491a0),
        juce::Colour(0xff0c1624), juce::Colour(0xff101c2a),
        juce::Colour(0xff111820), juce::Colour(0xffffbd83),
        juce::Colour(0xff242b34), juce::Colour(0xff080b10), juce::Colour(0xff070a0e),
        juce::Colour(0xff65798a), juce::Colour(0xff101923), juce::Colour(0xff8797a6)
    };
    static const EditorPalette light{
        juce::Colour(0xff126cc5),
        juce::Colour(0xfff6f8fa), juce::Colour(0xffcbd5df), juce::Colour(0xff7c8b99),
        juce::Colour(0xfff4f7f9), juce::Colour(0xffdfe6ec), juce::Colour(0xffd6e0e8), juce::Colour(0xff9aa9b7),
        juce::Colour(0xffe7edf2), juce::Colour(0xffd5dee6), juce::Colour(0xff94a4b2),
        juce::Colour(0xff172b3d), juce::Colour(0xff334a5e), juce::Colour(0xff687c8e),
        juce::Colour(0xffe8eef3), juce::Colour(0xffdce5ec),
        juce::Colour(0xffe5ebf0), juce::Colour(0xff245b91),
        juce::Colour(0xffeef2f5), juce::Colour(0xffd7e0e7), juce::Colour(0xffd1dbe3),
        juce::Colour(0xfff2f5f8), juce::Colour(0xffd8e1e8), juce::Colour(0xff8797a6)
    };
    static const EditorPalette obsidian{
        juce::Colour(0xff38d9ff),
        juce::Colour(0xff1c2129), juce::Colour(0xff0b0e13), juce::Colour(0xff4a5768),
        juce::Colour(0xff121821), juce::Colour(0xff070a0f), juce::Colour(0xff182230), juce::Colour(0xff38d9ff),
        juce::Colour(0xff131c28), juce::Colour(0xff080c12), juce::Colour(0xff2c4057),
        juce::Colour(0xfff0f6fc), juce::Colour(0xffb5c7db), juce::Colour(0xff72859a),
        juce::Colour(0xff0b131e), juce::Colour(0xff0e1724),
        juce::Colour(0xff0e1621), juce::Colour(0xff67e8f9),
        juce::Colour(0xff1d242e), juce::Colour(0xff06090d), juce::Colour(0xff05080b),
        juce::Colour(0xff3f4d5e), juce::Colour(0xff111822), juce::Colour(0xff5f738a)
    };
    static const EditorPalette walnut{
        juce::Colour(0xfff0a943),
        juce::Colour(0xff2a2018), juce::Colour(0xff140f0b), juce::Colour(0xff8e6b46),
        juce::Colour(0xff1c1611), juce::Colour(0xff0d0a07), juce::Colour(0xff2c2016), juce::Colour(0xffb58449),
        juce::Colour(0xff261b12), juce::Colour(0xff110c08), juce::Colour(0xff6e5031),
        juce::Colour(0xfff7ebd6), juce::Colour(0xffd6c1a3), juce::Colour(0xff9c8466),
        juce::Colour(0xff18120d), juce::Colour(0xff1f1710),
        juce::Colour(0xff221810), juce::Colour(0xffffcf70),
        juce::Colour(0xff2b2017), juce::Colour(0xff0c0806), juce::Colour(0xff090604),
        juce::Colour(0xff6b5036), juce::Colour(0xff1c140e), juce::Colour(0xff9c774c)
    };
    static const EditorPalette nordic{
        juce::Colour(0xffd94230),
        juce::Colour(0xffe4e8ec), juce::Colour(0xffc9d0d8), juce::Colour(0xff8a94a0),
        juce::Colour(0xffedf0f3), juce::Colour(0xffdce2e8), juce::Colour(0xffcfd6de), juce::Colour(0xff909aa6),
        juce::Colour(0xfff5f7f9), juce::Colour(0xffe2e7ec), juce::Colour(0xff9ba5b0),
        juce::Colour(0xff17202a), juce::Colour(0xff374554), juce::Colour(0xff667584),
        juce::Colour(0xffe3e8ed), juce::Colour(0xffd8dfe6),
        juce::Colour(0xffd9e0e7), juce::Colour(0xff2859b0),
        juce::Colour(0xffdfe4ea), juce::Colour(0xffc4ccd5), juce::Colour(0xffbcc5cf),
        juce::Colour(0xfff0f3f6), juce::Colour(0xffd3dae1), juce::Colour(0xff838f9b)
    };
    switch (gArrangerSkin) {
        case 1: return light;
        case 2: return obsidian;
        case 3: return walnut;
        case 4: return nordic;
        default: return dark;
    }
}

bool isLightSkin(int skin) noexcept {
    return skin == 1 || skin == 4;
}

const char* skinDisplayName(int skin) noexcept {
    switch (skin) {
        case 1: return "Light";
        case 2: return "Obsidian Glass";
        case 3: return "Modern Analog Walnut";
        case 4: return "Nordic Broadcast";
        default: return "Dark";
    }
}

juce::Colour skinAccent() {
    return themePalette().accent;
}

std::atomic<int> arrangerDisplayBeat{1};
std::atomic<int> arrangerDisplayBar{1};
std::atomic<int> arrangerDisplayBeatsPerBar{4};

juce::String gmProgramName(int program) {
    static const char* names[128] = {
        "Acoustic Grand Piano","Bright Piano","Electric Grand Piano","Honky-tonk Piano","Electric Piano 1","Electric Piano 2","Harpsichord","Clavinet",
        "Celesta","Glockenspiel","Music Box","Vibraphone","Marimba","Xylophone","Tubular Bells","Dulcimer",
        "Drawbar Organ","Percussive Organ","Rock Organ","Church Organ","Reed Organ","Accordion","Harmonica","Tango Accordion",
        "Acoustic Guitar (nylon)","Acoustic Guitar (steel)","Electric Guitar (jazz)","Electric Guitar (clean)","Electric Guitar (muted)","Overdriven Guitar","Distortion Guitar","Guitar Harmonics",
        "Acoustic Bass","Finger Bass","Picked Bass","Fretless Bass","Slap Bass 1","Slap Bass 2","Synth Bass 1","Synth Bass 2",
        "Violin","Viola","Cello","Contrabass","Tremolo Strings","Pizzicato Strings","Orchestral Harp","Timpani",
        "String Ensemble 1","String Ensemble 2","Synth Strings 1","Synth Strings 2","Choir Aahs","Voice Oohs","Synth Voice","Orchestra Hit",
        "Trumpet","Trombone","Tuba","Muted Trumpet","French Horn","Brass Section","Synth Brass 1","Synth Brass 2",
        "Soprano Sax","Alto Sax","Tenor Sax","Baritone Sax","Oboe","English Horn","Bassoon","Clarinet",
        "Piccolo","Flute","Recorder","Pan Flute","Blown Bottle","Shakuhachi","Whistle","Ocarina",
        "Lead 1 Square","Lead 2 Sawtooth","Lead 3 Calliope","Lead 4 Chiff","Lead 5 Charang","Lead 6 Voice","Lead 7 Fifths","Lead 8 Bass + Lead",
        "Pad 1 New Age","Pad 2 Warm","Pad 3 Polysynth","Pad 4 Choir","Pad 5 Bowed","Pad 6 Metallic","Pad 7 Halo","Pad 8 Sweep",
        "FX 1 Rain","FX 2 Soundtrack","FX 3 Crystal","FX 4 Atmosphere","FX 5 Brightness","FX 6 Goblins","FX 7 Echoes","FX 8 Sci-fi",
        "Sitar","Banjo","Shamisen","Koto","Kalimba","Bag Pipe","Fiddle","Shanai",
        "Tinkle Bell","Agogo","Steel Drums","Woodblock","Taiko Drum","Melodic Tom","Synth Drum","Reverse Cymbal",
        "Guitar Fret Noise","Breath Noise","Seashore","Bird Tweet","Telephone Ring","Helicopter","Applause","Gunshot"
    };
    return (program >= 0 && program < 128) ? juce::String(names[program]) : juce::String("Tone not specified");
}

juce::String gmDrumKitName(int program) {
    switch (program) {
        case 0: return "Standard Kit";
        case 8: return "Room Kit";
        case 16: return "Power Kit";
        case 24: return "Electronic Kit";
        case 25: return "TR-808 Kit";
        case 32: return "Jazz Kit";
        case 40: return "Brush Kit";
        case 48: return "Orchestra Kit";
        case 56: return "Sound FX Kit";
        default: return "Drum Kit";
    }
}

std::unique_ptr<juce::Drawable> createSynthIconDrawable(juce::Colour colour) {
    juce::DrawablePath dp;
    juce::Path p;
    p.addRoundedRectangle(2.0f, 3.0f, 20.0f, 18.0f, 2.5f);
    p.addLineSegment(juce::Line<float>(5.0f, 8.0f, 19.0f, 8.0f), 1.6f);
    p.addLineSegment(juce::Line<float>(8.0f, 13.0f, 8.0f, 20.0f), 1.3f);
    p.addLineSegment(juce::Line<float>(12.0f, 13.0f, 12.0f, 20.0f), 1.3f);
    p.addLineSegment(juce::Line<float>(16.0f, 13.0f, 16.0f, 20.0f), 1.3f);
    dp.setPath(p);
    dp.setFill(juce::FillType(juce::Colours::transparentBlack));
    dp.setStrokeFill(juce::FillType(colour));
    dp.setStrokeThickness(1.6f);
    return std::make_unique<juce::DrawablePath>(dp);
}

juce::Rectangle<float> fitImageToBounds(const juce::Image& image, juce::Rectangle<float> bounds) {
    if (!image.isValid())
        return {};

    const float scale = juce::jmin(bounds.getWidth() / static_cast<float>(image.getWidth()),
                                   bounds.getHeight() / static_cast<float>(image.getHeight()));
    const float width = image.getWidth() * scale;
    const float height = image.getHeight() * scale;
    return { bounds.getCentreX() - width * 0.5f, bounds.getCentreY() - height * 0.5f, width, height };
}

float getButtonCaptionBandHeight(const juce::TextButton& button) {
    const auto text = button.getButtonText();
    if (text.isEmpty()
        || text == juce::String::charToString(0x25B2)
        || text == juce::String::charToString(0x25BC))
        return 0.0f;
    const float height = static_cast<float>(button.getHeight());
    return juce::jmin(10.0f, height * 0.34f, juce::jmax(0.0f, height - 8.0f));
}

juce::Image decodeEmbeddedPng(const void* data, int dataSize) {
    juce::MemoryInputStream stream(data, static_cast<size_t>(dataSize), false);
    juce::PNGImageFormat png;
    return png.decodeImage(stream);
}

juce::Image decodeEmbeddedJpeg(const void* data, int dataSize) {
    juce::MemoryInputStream stream(data, static_cast<size_t>(dataSize), false);
    juce::JPEGImageFormat jpeg;
    return jpeg.decodeImage(stream);
}
}

Pa1000LookAndFeel::Pa1000LookAndFeel()
    : panelTextureDark(decodeEmbeddedPng(BinaryData::brushed_panel_dark_png, BinaryData::brushed_panel_dark_pngSize)),
      panelTextureLight(decodeEmbeddedPng(BinaryData::brushed_panel_light_png, BinaryData::brushed_panel_light_pngSize)),
      panelTextureObsidian(decodeEmbeddedJpeg(BinaryData::panel_obsidian_glass_jpg, BinaryData::panel_obsidian_glass_jpgSize)),
      panelTextureWalnut(decodeEmbeddedJpeg(BinaryData::panel_walnut_studio_jpg, BinaryData::panel_walnut_studio_jpgSize)),
      panelTextureNordic(decodeEmbeddedJpeg(BinaryData::panel_nordic_broadcast_jpg, BinaryData::panel_nordic_broadcast_jpgSize)),
      hardwareButtonImage(decodeEmbeddedPng(BinaryData::hardware_button_user_png, BinaryData::hardware_button_user_pngSize)),
      hardwareButtonOffImage(decodeEmbeddedPng(BinaryData::hardware_button_user_off_png, BinaryData::hardware_button_user_off_pngSize)),
      hardwareButtonSmallImage(decodeEmbeddedPng(BinaryData::hardware_button_small_png, BinaryData::hardware_button_small_pngSize)),
      hardwareButtonSmallOffImage(decodeEmbeddedPng(BinaryData::hardware_button_small_off_png, BinaryData::hardware_button_small_off_pngSize)),
      button3dObsidian(decodeEmbeddedPng(BinaryData::button_3d_bevel_png, BinaryData::button_3d_bevel_pngSize)),
      button3dWalnut(decodeEmbeddedPng(BinaryData::button_3d_walnut_png, BinaryData::button_3d_walnut_pngSize)),
      button3dNordic(decodeEmbeddedPng(BinaryData::button_3d_nordic_png, BinaryData::button_3d_nordic_pngSize)),
      rotaryKnobImage(decodeEmbeddedPng(BinaryData::hardware_knob_user_png, BinaryData::hardware_knob_user_pngSize)),
      rotaryKnobObsidian(decodeEmbeddedPng(BinaryData::knob_3d_titanium_png, BinaryData::knob_3d_titanium_pngSize)),
      rotaryKnobWalnut(decodeEmbeddedPng(BinaryData::knob_3d_walnut_png, BinaryData::knob_3d_walnut_pngSize)),
      rotaryKnobNordic(decodeEmbeddedPng(BinaryData::knob_3d_nordic_png, BinaryData::knob_3d_nordic_pngSize)),
      verticalFaderCapImage(decodeEmbeddedPng(BinaryData::hardware_fader_user_png, BinaryData::hardware_fader_user_pngSize)),
      horizontalFaderCapImage(decodeEmbeddedPng(BinaryData::hardware_fader_user_horizontal_png, BinaryData::hardware_fader_user_horizontal_pngSize)),
      faderCapObsidian(decodeEmbeddedPng(BinaryData::fader_3d_titanium_png, BinaryData::fader_3d_titanium_pngSize)),
      faderCapWalnut(decodeEmbeddedPng(BinaryData::fader_3d_walnut_png, BinaryData::fader_3d_walnut_pngSize)),
      faderCapNordic(decodeEmbeddedPng(BinaryData::fader_3d_nordic_png, BinaryData::fader_3d_nordic_pngSize)),
      performanceKnobDown(decodeEmbeddedPng(BinaryData::knob_down_png, BinaryData::knob_down_pngSize)),
      performanceKnobMiddle(decodeEmbeddedPng(BinaryData::knob_middle_png, BinaryData::knob_middle_pngSize)),
      performanceKnobUp(decodeEmbeddedPng(BinaryData::knob_up_png, BinaryData::knob_up_pngSize)) {}

void Pa1000LookAndFeel::releaseCachedImages() noexcept {
    panelTextureDark = {};
    panelTextureLight = {};
    panelTextureObsidian = {};
    panelTextureWalnut = {};
    panelTextureNordic = {};
    hardwareButtonImage = {};
    hardwareButtonOffImage = {};
    hardwareButtonSmallImage = {};
    hardwareButtonSmallOffImage = {};
    button3dObsidian = {};
    button3dWalnut = {};
    button3dNordic = {};
    rotaryKnobImage = {};
    rotaryKnobObsidian = {};
    rotaryKnobWalnut = {};
    rotaryKnobNordic = {};
    verticalFaderCapImage = {};
    horizontalFaderCapImage = {};
    faderCapObsidian = {};
    faderCapWalnut = {};
    faderCapNordic = {};
    performanceKnobDown = {};
    performanceKnobMiddle = {};
    performanceKnobUp = {};
}

const juce::Image& Pa1000LookAndFeel::getPanelTexture() const noexcept {
    switch (skinIndex) {
        case 1: return panelTextureLight;
        case 2: return panelTextureObsidian.isValid() ? panelTextureObsidian : panelTextureDark;
        case 3: return panelTextureWalnut.isValid() ? panelTextureWalnut : panelTextureDark;
        case 4: return panelTextureNordic.isValid() ? panelTextureNordic : panelTextureLight;
        default: return panelTextureDark;
    }
}
const juce::Image& Pa1000LookAndFeel::getHardwareButtonImage() const noexcept {
    if (skinIndex == 2 && button3dObsidian.isValid()) return button3dObsidian;
    if (skinIndex == 3 && button3dWalnut.isValid()) return button3dWalnut;
    if (skinIndex == 4 && button3dNordic.isValid()) return button3dNordic;
    return hardwareButtonImage;
}
const juce::Image& Pa1000LookAndFeel::getHardwareButtonOffImage() const noexcept {
    if (skinIndex == 2 && button3dObsidian.isValid()) return button3dObsidian;
    if (skinIndex == 3 && button3dWalnut.isValid()) return button3dWalnut;
    if (skinIndex == 4 && button3dNordic.isValid()) return button3dNordic;
    return hardwareButtonOffImage;
}
const juce::Image& Pa1000LookAndFeel::getHardwareButtonSmallImage() const noexcept {
    if (skinIndex == 2 && button3dObsidian.isValid()) return button3dObsidian;
    if (skinIndex == 3 && button3dWalnut.isValid()) return button3dWalnut;
    if (skinIndex == 4 && button3dNordic.isValid()) return button3dNordic;
    return hardwareButtonSmallImage;
}
const juce::Image& Pa1000LookAndFeel::getHardwareButtonSmallOffImage() const noexcept {
    if (skinIndex == 2 && button3dObsidian.isValid()) return button3dObsidian;
    if (skinIndex == 3 && button3dWalnut.isValid()) return button3dWalnut;
    if (skinIndex == 4 && button3dNordic.isValid()) return button3dNordic;
    return hardwareButtonSmallOffImage;
}
const juce::Image& Pa1000LookAndFeel::getRotaryKnobImage() const noexcept {
    if (skinIndex == 2 && rotaryKnobObsidian.isValid()) return rotaryKnobObsidian;
    if (skinIndex == 3 && rotaryKnobWalnut.isValid()) return rotaryKnobWalnut;
    if (skinIndex == 4 && rotaryKnobNordic.isValid()) return rotaryKnobNordic;
    return rotaryKnobImage;
}
const juce::Image& Pa1000LookAndFeel::getVerticalFaderCapImage() const noexcept {
    if (skinIndex == 2 && faderCapObsidian.isValid()) return faderCapObsidian;
    if (skinIndex == 3 && faderCapWalnut.isValid()) return faderCapWalnut;
    if (skinIndex == 4 && faderCapNordic.isValid()) return faderCapNordic;
    return verticalFaderCapImage;
}
const juce::Image& Pa1000LookAndFeel::getHorizontalFaderCapImage() const noexcept {
    if (skinIndex == 2 && faderCapObsidian.isValid()) return faderCapObsidian;
    if (skinIndex == 3 && faderCapWalnut.isValid()) return faderCapWalnut;
    if (skinIndex == 4 && faderCapNordic.isValid()) return faderCapNordic;
    return horizontalFaderCapImage;
}

juce::Font Pa1000LookAndFeel::getTextButtonFont(juce::TextButton&, int buttonHeight) {
    const float fontHeight = juce::jlimit(7.0f, 10.5f, static_cast<float>(buttonHeight) * 0.36f);
    return juce::Font(juce::FontOptions(fontHeight).withStyle("Bold"));
}

void Pa1000LookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPosProportional, float, float,
                                       juce::Slider& slider) {
    if (slider.getTooltip().startsWithIgnoreCase("Pan:")) {
        const auto& panKnob = getRotaryKnobImage();
        if (panKnob.isValid()) {
            const float side = juce::jmin(static_cast<float>(width), static_cast<float>(height)) * 0.94f;
            const juce::Rectangle<float> bounds(x + (width - side) * 0.5f,
                                                y + (height - side) * 0.5f, side, side);
            const auto centre = bounds.getCentre();
            const float pan = juce::jlimit(-1.0f, 1.0f, static_cast<float>(slider.getValue() / 64.0));
            const float angle = pan * juce::MathConstants<float>::pi * 0.75f;
            const auto imageToBounds = juce::AffineTransform::scale(
                    side / static_cast<float>(panKnob.getWidth()),
                    side / static_cast<float>(panKnob.getHeight()))
                .followedBy(juce::AffineTransform::translation(bounds.getX(), bounds.getY()))
                .followedBy(juce::AffineTransform::rotation(angle, centre.x, centre.y));
            g.drawImageTransformed(panKnob, imageToBounds);
            // Fixed zero reference: the red line stays at 12 o'clock while the knob turns.
            g.setColour(juce::Colour(0xffff3030));
            g.drawLine(centre.x, bounds.getY() + side * 0.045f,
                       centre.x, centre.y - side * 0.29f, juce::jmax(1.5f, side * 0.035f));
            return;
        }
    }

    const auto& knob = getRotaryKnobImage();
    if (!knob.isValid())
        return;

    const bool custom3d = skinIndex >= 2;
    const float side = juce::jmin(static_cast<float>(width), static_cast<float>(height)) * 0.98f;
    const auto bounds = juce::Rectangle<float>(x + (width - side) * 0.5f,
                                                y + (height - side) * 0.5f, side, side);
    const auto centre = bounds.getCentre();
    const float value = juce::jlimit(-1.0f, 1.0f, sliderPosProportional * 2.0f - 1.0f);
    const float maxSweep = juce::MathConstants<float>::pi * 0.75f;
    const float angle = value * maxSweep;

    const juce::Colour glowMain = (skinIndex == 2) ? juce::Colour(0xff38d9ff)
                                : (skinIndex == 3) ? juce::Colour(0xfff5b84b)
                                : (skinIndex == 4) ? juce::Colour(0xffd94230)
                                : juce::Colour(0xffffc800);
    const juce::Colour glowHalo = (skinIndex == 2) ? juce::Colour(0xff0ea5e9)
                                : (skinIndex == 3) ? juce::Colour(0xffc97d1d)
                                : (skinIndex == 4) ? juce::Colour(0xffb91c1c)
                                : juce::Colour(0xffffb703);
    const juce::Colour glowCore = (skinIndex == 2) ? juce::Colour(0xffe0faff)
                                : (skinIndex == 3) ? juce::Colour(0xfffff3cf)
                                : (skinIndex == 4) ? juce::Colour(0xffffe2de)
                                : juce::Colour(0xfffff3a0);

    const float knobSide = custom3d ? side * 0.78f : side;
    const auto knobBounds = juce::Rectangle<float>(centre.x - knobSide * 0.5f,
                                                   centre.y - knobSide * 0.5f,
                                                   knobSide, knobSide);

    if (custom3d) {
        // Recessed socket + optical ambient halo ring behind the 3D machined knob
        const float ringR = side * 0.44f;
        const float ringTrackW = juce::jmax(1.8f, side * 0.068f);
        g.setColour(juce::Colours::black.withAlpha(isLightSkin(skinIndex) ? 0.24f : 0.72f));
        g.fillEllipse(knobBounds.translated(0.0f, side * 0.06f).expanded(side * 0.04f));

        // Subtle outer optical collar track
        juce::Path collarTrack;
        collarTrack.addCentredArc(centre.x, centre.y, ringR, ringR, 0.0f, -maxSweep, maxSweep, true);
        g.setColour(isLightSkin(skinIndex)
            ? juce::Colour(0xff9aa5b1).withAlpha(0.65f)
            : juce::Colour(0xff141c26).withAlpha(0.95f));
        g.strokePath(collarTrack, juce::PathStrokeType(ringTrackW,
                     juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        if (skinIndex == 2) {
            // Obsidian Glass: luminous continuous cyan halo ring + crisp arc (Dune 3 / flagship VST3)
            juce::Path haloFull;
            haloFull.addCentredArc(centre.x, centre.y, ringR, ringR, 0.0f, -maxSweep, maxSweep, true);
            g.setColour(glowHalo.withAlpha(0.28f));
            g.strokePath(haloFull, juce::PathStrokeType(ringTrackW * 1.9f,
                         juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(glowMain.withAlpha(0.32f));
            g.strokePath(haloFull, juce::PathStrokeType(ringTrackW * 0.9f,
                         juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            if (std::abs(value) > 0.01f) {
                juce::Path activeArc;
                activeArc.addCentredArc(centre.x, centre.y, ringR, ringR, 0.0f, 0.0f, angle, true);
                g.setColour(glowMain.withAlpha(0.55f));
                g.strokePath(activeArc, juce::PathStrokeType(ringTrackW * 1.7f,
                             juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.setColour(glowCore);
                g.strokePath(activeArc, juce::PathStrokeType(ringTrackW * 0.72f,
                             juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
        } else {
            // Walnut & Nordic: 13 precision LED / tick dots around the 3D collar
            constexpr int kLedCount = 13;
            const float ledR = juce::jmax(1.0f, side * 0.028f);
            for (int i = 0; i < kLedCount; ++i) {
                const float norm = (static_cast<float>(i) / static_cast<float>(kLedCount - 1)) * 2.0f - 1.0f;
                const float a = norm * maxSweep;
                const float lx = centre.x + std::sin(a) * ringR;
                const float ly = centre.y - std::cos(a) * ringR;
                const bool isLit = (value >= 0.0f) ? (norm >= -0.02f && norm <= value + 0.04f)
                                                   : (norm <= 0.02f && norm >= value - 0.04f);
                if (isLit) {
                    g.setColour(glowHalo.withAlpha(0.42f));
                    g.fillEllipse(lx - ledR * 1.8f, ly - ledR * 1.8f, ledR * 3.6f, ledR * 3.6f);
                    g.setColour(glowMain);
                    g.fillEllipse(lx - ledR, ly - ledR, ledR * 2.0f, ledR * 2.0f);
                } else {
                    g.setColour(isLightSkin(skinIndex)
                        ? juce::Colour(0xff8e99a6).withAlpha(0.55f)
                        : juce::Colour(0xff4a3c2d).withAlpha(0.75f));
                    g.fillEllipse(lx - ledR * 0.85f, ly - ledR * 0.85f, ledR * 1.7f, ledR * 1.7f);
                }
            }
        }
    }

    g.drawImageWithin(knob, juce::roundToInt(knobBounds.getX()), juce::roundToInt(knobBounds.getY()),
                      juce::roundToInt(knobSide), juce::roundToInt(knobSide),
                      juce::RectanglePlacement::centred);

    const float arcRadius = custom3d ? side * 0.44f : side * 0.398f;
    const float arcWidth = juce::jmax(1.8f, side * 0.058f);
    if (!custom3d && std::abs(value) > 0.004f) {
        juce::Path indicator;
        indicator.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                                0.0f, angle, true);
        g.setColour(glowHalo.withAlpha(0.28f));
        g.strokePath(indicator, juce::PathStrokeType(arcWidth * 1.9f,
                      juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(glowMain);
        g.strokePath(indicator, juce::PathStrokeType(arcWidth * 0.88f,
                      juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(glowCore.withAlpha(0.92f));
        g.strokePath(indicator, juce::PathStrokeType(arcWidth * 0.30f,
                      juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Fixed 12 o'clock zero detent tick
    const float tickW = juce::jmax(1.2f, side * 0.032f);
    const float tickH = juce::jmax(2.4f, side * (custom3d ? 0.068f : 0.095f));
    const float tickY = centre.y - arcRadius - tickH * 0.5f;
    g.setColour(glowHalo.withAlpha(0.36f));
    g.fillRoundedRectangle(centre.x - tickW, tickY - 0.8f, tickW * 2.0f, tickH + 1.6f, tickW);
    g.setColour(custom3d ? glowCore : juce::Colour(0xffffe566));
    g.fillRoundedRectangle(centre.x - tickW * 0.5f, tickY, tickW, tickH, tickW * 0.5f);

    // Rotating glowing needle engraved on the 3D knob cap
    const float needleInner = knobSide * 0.12f;
    const float needleOuter = knobSide * (custom3d ? 0.38f : 0.258f);
    const float needleW = juce::jmax(1.4f, knobSide * 0.055f);
    const float sx = std::sin(angle);
    const float cyCos = -std::cos(angle);
    const juce::Point<float> p0(centre.x + sx * needleInner, centre.y + cyCos * needleInner);
    const juce::Point<float> p1(centre.x + sx * needleOuter, centre.y + cyCos * needleOuter);
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.drawLine(p0.x, p0.y + 0.6f, p1.x, p1.y + 0.6f, needleW * 1.45f);
    g.setColour(glowHalo.withAlpha(0.38f));
    g.drawLine(p0.x, p0.y, p1.x, p1.y, needleW * 2.0f);
    g.setColour(glowMain);
    g.drawLine(p0.x, p0.y, p1.x, p1.y, needleW);
    g.setColour(glowCore);
    g.drawLine(p0.x, p0.y, p1.x, p1.y, needleW * 0.38f);
}
void Pa1000LookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                      float sliderPos, float, float,
                                      const juce::Slider::SliderStyle style, juce::Slider& slider) {
    const bool horizontal = style == juce::Slider::LinearHorizontal;
    const auto& palette = themePalette();
    const auto& verticalCapImage = getVerticalFaderCapImage();
    const auto& horizontalCapImage = getHorizontalFaderCapImage();
    const auto& capImage = horizontal ? horizontalCapImage : verticalCapImage;

    // Always retain a clearly visible JUCE-drawn hardware cap as a fallback.
    // This prevents a missing/undecodable embedded PNG from making the fader appear absent.
    auto drawMetalCap = [&g](juce::Rectangle<float> r, bool pressed = false) {
        r = r.reduced(0.5f);
        g.setColour(juce::Colours::black.withAlpha(0.88f));
        g.fillRoundedRectangle(r.translated(0.0f, pressed ? 1.0f : 2.5f), 5.0f);
        g.setColour(juce::Colour(0xff9aa8b5));
        g.fillRoundedRectangle(r, 5.0f);
        auto face = r.reduced(1.5f);
        juce::ColourGradient body(juce::Colour(0xffe1e7ec), face.getX(), face.getY(),
                                  juce::Colour(0xff394653), face.getX(), face.getBottom(), false);
        g.setGradientFill(body);
        g.fillRoundedRectangle(face, 4.0f);
        g.setColour(juce::Colour(0xfff8fbff).withAlpha(0.72f));
        g.drawLine(face.getX() + 4.0f, face.getY() + 1.0f,
                   face.getRight() - 4.0f, face.getY() + 1.0f, 1.0f);
        g.setColour(juce::Colour(0xff1a2530).withAlpha(0.92f));
        g.fillRoundedRectangle(face.reduced(face.getWidth() * 0.18f, face.getHeight() * 0.25f),
                               2.5f);
        g.setColour(juce::Colour(0xffdce5ec).withAlpha(0.72f));
        g.drawLine(face.getX() + face.getWidth() * 0.25f, face.getCentreY(),
                   face.getRight() - face.getWidth() * 0.25f, face.getCentreY(), 0.8f);
    };

    if (horizontal) {
        const float left = x + 7.0f, right = x + width - 7.0f, cy = y + height * 0.5f;
        const float px = juce::jlimit(left, right, sliderPos);
        g.setColour(palette.secondaryText.withAlpha(0.82f));
        for (int i = 0; i <= 10; ++i) {
            const float tickX = left + (right - left) * static_cast<float>(i) / 10.0f;
            const float tickTop = (i % 5 == 0) ? cy - 9.0f : cy - 7.0f;
            g.drawLine(tickX, tickTop, tickX, cy - 4.5f, (i % 5 == 0) ? 1.0f : 0.7f);
        }
        g.setColour(palette.wheelInset);
        g.fillRoundedRectangle(left, cy - 4.5f, right - left, 9.0f, 4.5f);
        g.setColour(palette.controlEdge);
        g.drawRoundedRectangle(left, cy - 4.5f, right - left, 9.0f, 4.5f, 1.0f);
        g.setColour(palette.accent.withAlpha(0.92f));
        g.fillRoundedRectangle(left + 2.0f, cy - 1.0f,
                               juce::jmax(0.0f, px - left - 2.0f), 2.0f, 1.0f);
        const float capHeight = height * 0.88f;
        const float capAspect = capImage.isValid()
            ? static_cast<float>(capImage.getWidth()) / static_cast<float>(capImage.getHeight())
            : 44.0f / 26.0f;
        const float capWidth = capHeight * capAspect;
        const juce::Rectangle<float> cap(px - capWidth * 0.5f, cy - capHeight * 0.5f,
                                         capWidth, capHeight);
        g.setOpacity(1.0f);
        if (capImage.isValid())
            g.drawImageWithin(capImage, cap.getX(), cap.getY(), cap.getWidth(), cap.getHeight(),
                              juce::RectanglePlacement::centred);
        else
            drawMetalCap(cap);
        return;
    }

    const float cx = x + width * 0.5f;
    const bool pitch = slider.getTooltip().startsWithIgnoreCase("PITCH BEND");
    const bool volumeFader = slider.getTooltip().startsWithIgnoreCase("MIDI CH ")
        || slider.getTooltip().startsWithIgnoreCase("Solo layer volume");
    const bool custom3d = skinIndex >= 2;
    const bool modulation = slider.getTooltip().startsWithIgnoreCase("MODULATION");
    const float top = volumeFader ? 1.0f : static_cast<float>(y + 5);
    const float bottom = volumeFader
        ? static_cast<float>(juce::jmax(2, slider.getHeight() - 1))
        : static_cast<float>(y + height - 5);

    // Dedicated image-based performance wheels. Pitch uses down / centre / up
    // artwork; modulation uses the down image at zero and the up image at max.
    if ((pitch || modulation) && !volumeFader) {
        const float slotW = juce::jmin(static_cast<float>(width) - 4.0f, 32.0f);
        const float slotH = bottom - top;
        const juce::Rectangle<float> wheelWellRect(cx - slotW * 0.5f, top, slotW, slotH);
        g.setColour(juce::Colour(0xff05070a));
        g.fillRoundedRectangle(wheelWellRect, 4.0f);
        g.setColour(palette.controlEdge.withAlpha(0.85f));
        g.drawRoundedRectangle(wheelWellRect, 4.0f, 1.0f);
        const double current = slider.getValue();
        const juce::Image& wheelImage = pitch
            ? (current < -0.15 ? performanceKnobDown
                : current > 0.15 ? performanceKnobUp : performanceKnobMiddle)
            : (current < 63.5 ? performanceKnobDown : performanceKnobUp);
        if (wheelImage.isValid()) {
            const float knobW = juce::jmin(static_cast<float>(width) - 2.0f, 29.0f);
            const float aspect = static_cast<float>(wheelImage.getHeight())
                               / static_cast<float>(juce::jmax(1, wheelImage.getWidth()));
            const float knobH = juce::jmin(29.0f, knobW * aspect);
            const float knobY = juce::jlimit(top + knobH * 0.5f, bottom - knobH * 0.5f, sliderPos);
            g.drawImageWithin(wheelImage,
                juce::roundToInt(cx - knobW * 0.5f), juce::roundToInt(knobY - knobH * 0.5f),
                juce::roundToInt(knobW), juce::roundToInt(knobH),
                juce::RectanglePlacement::centred);
            return;
        }
    }

    // Photorealistic 3D ribbed Pitch & Modulation wheel drum on skins 2..4
    if (custom3d && !volumeFader) {
        const float slotW = juce::jmin(static_cast<float>(width) - 4.0f, 32.0f);
        const float slotH = bottom - top;
        const juce::Rectangle<float> wheelWellRect(cx - slotW * 0.5f, top, slotW, slotH);

        // Side optical glow rails (signature Obsidian Glass look)
        if (skinIndex == 2) {
            g.setColour(juce::Colour(0xff38d9ff).withAlpha(0.28f));
            g.fillRoundedRectangle(wheelWellRect.getX() - 4.0f, top + 6.0f, 3.0f, slotH - 12.0f, 1.5f);
            g.fillRoundedRectangle(wheelWellRect.getRight() + 1.0f, top + 6.0f, 3.0f, slotH - 12.0f, 1.5f);
            g.setColour(juce::Colour(0xff7ae9ff));
            g.fillRoundedRectangle(wheelWellRect.getX() - 3.0f, top + 8.0f, 1.5f, slotH - 16.0f, 0.8f);
            g.fillRoundedRectangle(wheelWellRect.getRight() + 1.5f, top + 8.0f, 1.5f, slotH - 16.0f, 0.8f);
        }

        // Deep dark recessed housing cavity
        g.setColour(juce::Colour(0xff05070a));
        g.fillRoundedRectangle(wheelWellRect, 4.0f);

        // Sculpted 3D cylindrical wheel drum inside the housing
        const auto drum = wheelWellRect.reduced(4.0f, 3.0f);
        const juce::Colour drumDark = (skinIndex == 3) ? juce::Colour(0xff1b140d)
                                    : (skinIndex == 4) ? juce::Colour(0xff525b66)
                                    : juce::Colour(0xff0d1117);
        const juce::Colour drumHi   = (skinIndex == 3) ? juce::Colour(0xff8c6d48)
                                    : (skinIndex == 4) ? juce::Colour(0xffdce2e8)
                                    : juce::Colour(0xff4f5b6b);
        juce::ColourGradient cylGrad(drumDark, drum.getX(), drum.getY(),
                                     drumDark, drum.getX(), drum.getBottom(), false);
        cylGrad.addColour(0.28, drumHi.darker(0.35f));
        cylGrad.addColour(0.46, drumHi);
        cylGrad.addColour(0.62, drumDark.interpolatedWith(drumHi, 0.45f));
        g.setGradientFill(cylGrad);
        g.fillRoundedRectangle(drum, 3.0f);

        // Horizontal specular edge shading across cylinder width
        juce::ColourGradient sideShade(juce::Colours::black.withAlpha(0.55f), drum.getX(), 0.0f,
                                       juce::Colours::black.withAlpha(0.55f), drum.getRight(), 0.0f, false);
        sideShade.addColour(0.22, juce::Colours::transparentBlack);
        sideShade.addColour(0.50, juce::Colours::white.withAlpha(skinIndex == 4 ? 0.25f : 0.14f));
        sideShade.addColour(0.78, juce::Colours::transparentBlack);
        g.setGradientFill(sideShade);
        g.fillRoundedRectangle(drum, 3.0f);

        // Rotating machined grip ribs + position notch indicator
        const float propVal = static_cast<float>(slider.valueToProportionOfLength(slider.getValue()));
        const float notchY = juce::jlimit(drum.getY() + 8.0f, drum.getBottom() - 8.0f,
                                          drum.getBottom() - propVal * drum.getHeight());
        const float phase = std::fmod(propVal * 6.0f, 1.0f);
        constexpr int kRibs = 18;
        for (int i = 0; i < kRibs; ++i) {
            const float ry = drum.getY() + ((static_cast<float>(i) + phase) / static_cast<float>(kRibs)) * drum.getHeight();
            if (ry <= drum.getY() + 2.0f || ry >= drum.getBottom() - 2.0f) continue;
            g.setColour(juce::Colours::black.withAlpha(0.58f));
            g.drawHorizontalLine(juce::roundToInt(ry), drum.getX() + 1.0f, drum.getRight() - 1.0f);
            g.setColour(juce::Colours::white.withAlpha(skinIndex == 4 ? 0.22f : 0.10f));
            g.drawHorizontalLine(juce::roundToInt(ry + 1.0f), drum.getX() + 1.5f, drum.getRight() - 1.5f);
        }

        // Illuminated position detent bar across the curved wheel drum
        const juce::Colour notchCol = (skinIndex == 2) ? juce::Colour(0xff7ae9ff)
                                    : (skinIndex == 3) ? juce::Colour(0xffffd27a)
                                    : juce::Colour(0xffd94230);
        g.setColour(notchCol.withAlpha(0.45f));
        g.fillRoundedRectangle(drum.getX() + 1.0f, notchY - 3.0f, drum.getWidth() - 2.0f, 6.0f, 1.5f);
        g.setColour(notchCol);
        g.fillRoundedRectangle(drum.getX() + 2.0f, notchY - 1.4f, drum.getWidth() - 4.0f, 2.8f, 1.2f);

        g.setColour(palette.controlEdge.withAlpha(0.75f));
        g.drawRoundedRectangle(wheelWellRect, 4.0f, 1.0f);
        return;
    }

    const float trackW = custom3d ? (skinIndex == 3 ? 8.0f : (skinIndex == 2 ? 6.0f : 5.0f))
                                  : (volumeFader ? 5.0f : (pitch ? 12.0f : 10.0f));

    g.setColour(custom3d ? juce::Colour(0xff06080c) : palette.wheelInset);
    g.fillRoundedRectangle(cx - trackW * 0.5f, top, trackW, bottom - top, trackW * 0.5f);
    g.setColour(custom3d
        ? (skinIndex == 3 ? juce::Colour(0xff9c774c) : skinIndex == 4 ? juce::Colour(0xff7a8694) : juce::Colour(0xff4a5a6e))
        : palette.controlEdge);
    g.drawRoundedRectangle(cx - trackW * 0.5f, top, trackW, bottom - top, trackW * 0.5f, 1.0f);
    if (!volumeFader) {
        g.setColour(palette.accent.withAlpha(0.78f));
        g.fillRoundedRectangle(cx - 1.0f, top + 3.0f, 2.0f,
                               juce::jmax(0.0f, sliderPos - top), 1.0f);
    } else if (custom3d) {
        const float fillProp = static_cast<float>(slider.valueToProportionOfLength(slider.getValue()));
        const float fillH = juce::jmax(0.0f, (bottom - top - 4.0f) * fillProp);
        const juce::Colour grooveCol = (skinIndex == 4) ? juce::Colour(0xff1e4fd6) : palette.accent;
        g.setColour(grooveCol.withAlpha(0.32f));
        g.fillRoundedRectangle(cx - trackW * 0.4f, bottom - 2.0f - fillH, trackW * 0.8f, fillH, 2.0f);
        g.setColour(grooveCol.withAlpha(0.95f));
        g.fillRoundedRectangle(cx - 1.0f, bottom - 2.0f - fillH, 2.0f, fillH, 1.0f);
    }

    // Engraved dB scale ticks (both sides on skins 2..4 for true console look)
    const juce::Colour tickCol = (skinIndex == 3) ? juce::Colour(0xffc99e63).withAlpha(0.80f)
                               : palette.secondaryText.withAlpha(0.78f);
    g.setColour(tickCol);
    const int ticks = pitch ? 9 : 11;
    for (int i = 0; i <= ticks; ++i) {
        const float ty = top + (bottom - top) * static_cast<float>(i) / static_cast<float>(ticks);
        const float len = (i % 2 == 0) ? 5.0f : 3.0f;
        g.drawLine(cx + trackW * 0.5f + 2.0f, ty,
                   cx + trackW * 0.5f + 2.0f + len, ty, 0.9f);
        if (custom3d) {
            g.drawLine(cx - trackW * 0.5f - 2.0f - len, ty,
                       cx - trackW * 0.5f - 2.0f, ty, 0.9f);
        }
    }

    const float baseCapW = juce::jmin(static_cast<float>(width) * (custom3d ? 0.94f : 0.72f),
                                      static_cast<float>(height) * 0.34f);
    const float capW = custom3d ? baseCapW : (baseCapW * (volumeFader ? 0.70f : 1.0f));
    const float capAspect = capImage.isValid()
        ? static_cast<float>(capImage.getHeight()) / static_cast<float>(capImage.getWidth())
        : 224.0f / 384.0f;
    const float capH = custom3d ? juce::jlimit(14.0f, 24.0f, capW * capAspect)
                                : (baseCapW * capAspect);
    const float propPos = volumeFader
        ? static_cast<float>(slider.valueToProportionOfLength(slider.getValue()))
        : 0.0f;
    const float mappedSliderPos = volumeFader
        ? ((bottom - capH * 0.5f) - propPos * ((bottom - top) - capH))
        : sliderPos;
    const float capPosition = juce::jlimit(top + capH * 0.5f, bottom - capH * 0.5f, mappedSliderPos);
    const juce::Rectangle<float> cap(cx - capW * 0.5f, capPosition - capH * 0.5f, capW, capH);

    // Realistic soft cast drop shadow directly beneath the 3D sculpted fader cap
    if (custom3d) {
        g.setColour(juce::Colours::black.withAlpha(isLightSkin(skinIndex) ? 0.32f : 0.78f));
        g.fillRoundedRectangle(cap.translated(0.0f, 3.5f).reduced(1.5f, 0.5f), 3.5f);
    }

    g.setOpacity(1.0f);
    if (capImage.isValid()) {
        g.drawImageWithin(capImage, cap.getX(), cap.getY(), cap.getWidth(), cap.getHeight(),
                          juce::RectanglePlacement::centred);
        if (custom3d) {
            // Glowing precision center line engraved across the 3D fader cap
            const juce::Colour lineCol = (skinIndex == 2) ? juce::Colour(0xff7ae9ff)
                                       : (skinIndex == 3) ? juce::Colour(0xfffff0c4)
                                       : juce::Colour(0xffd94230);
            g.setColour(lineCol.withAlpha(0.45f));
            g.fillRoundedRectangle(cap.getX() + 5.0f, cap.getCentreY() - 1.5f, cap.getWidth() - 10.0f, 3.0f, 1.5f);
            g.setColour(lineCol);
            g.fillRoundedRectangle(cap.getX() + 6.0f, cap.getCentreY() - 0.7f, cap.getWidth() - 12.0f, 1.4f, 0.7f);
        }
    } else {
        drawMetalCap(cap);
    }
}

void Pa1000LookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                           const juce::Colour&, bool highlighted, bool down) {
    const bool custom3dBtn = skinIndex >= 2;
    auto bounds = button.getLocalBounds().toFloat().reduced(custom3dBtn ? 0.8f : 1.0f);

    const auto& palette = themePalette();
    const auto* textButton = dynamic_cast<const juce::TextButton*>(&button);
    // On skins 2..4, draw full-height 3D beveled keycap with label engraved RIGHT ON the cap face!
    const float captionHeight = (!custom3dBtn && textButton != nullptr) ? getButtonCaptionBandHeight(*textButton) : 0.0f;
    const auto captionBounds = bounds.removeFromTop(captionHeight);
    juce::ignoreUnused(captionBounds);
    const auto r = down && custom3dBtn ? bounds.translated(0.0f, 1.0f) : bounds;

    const bool isActive = button.getToggleState()
                       || static_cast<bool>(button.getProperties()["greenPulse"])
                       || static_cast<bool>(button.getProperties()["greenOutline"])
                       || static_cast<bool>(button.getProperties()["activeSection"])
                       || (static_cast<bool>(button.getProperties()["styleEditorTool"]) && button.getToggleState());
    const bool red = static_cast<bool>(button.getProperties()["redPulse"])
                  || static_cast<bool>(button.getProperties()["redOutline"]);
    const bool useSmallButton = button.getProperties()["buttonSize"].toString() == "small";
    const auto& buttonImage = useSmallButton
        ? (isActive ? getHardwareButtonSmallImage() : getHardwareButtonSmallOffImage())
        : (isActive ? getHardwareButtonImage() : getHardwareButtonOffImage());
    const auto imageBounds = custom3dBtn ? r : fitImageToBounds(buttonImage, r);
    const auto faceBounds = imageBounds.isEmpty() ? r : imageBounds;
    const float cornerRadius = custom3dBtn ? juce::jmin(4.2f, r.getHeight() * 0.20f)
                                           : (faceBounds.getHeight() * 0.16f);

    // Physical contact shadow beneath the 3D keycap housing
    g.setColour(juce::Colours::black.withAlpha(isLightSkin(skinIndex) ? 0.26f : 0.82f));
    g.fillRoundedRectangle(faceBounds.translated(0.0f, down ? 0.8f : 2.2f), cornerRadius);
    if (custom3dBtn && isActive) {
        g.setColour((red ? juce::Colour(0xffef4444) : palette.accent).withAlpha(0.32f));
        g.drawRoundedRectangle(faceBounds.expanded(0.8f), cornerRadius + 0.6f, 2.2f);
    }

    if (buttonImage.isValid()) {
        if (custom3dBtn) {
            g.drawImage(buttonImage, r, juce::RectanglePlacement::stretchToFit);
            const auto btnCorner = cornerRadius;
            if (isActive || red) {
                const juce::Colour glowCol = red ? juce::Colour(0xffef4444) : palette.accent;
                g.setColour(glowCol.withAlpha(isLightSkin(skinIndex) ? 0.16f : 0.24f));
                g.fillRoundedRectangle(r.reduced(1.5f), btnCorner * 0.8f);
                g.setColour(glowCol.withAlpha(0.92f));
                g.drawRoundedRectangle(r.reduced(0.6f), btnCorner, 1.2f);
            }
            // Recessed top optical jewel LED bar inside the 3D keycap (only when tall enough)
            if (r.getHeight() >= 20.0f) {
                const float ledW = juce::jlimit(7.0f, 24.0f, r.getWidth() * 0.30f);
                const float ledH = 2.4f;
                const float ledX = r.getCentreX() - ledW * 0.5f;
                const float ledY = r.getY() + 2.6f;
                if (isActive || red) {
                    const juce::Colour ledCol = red ? juce::Colour(0xffff4545) : palette.accent;
                    g.setColour(ledCol.withAlpha(0.48f));
                    g.fillRoundedRectangle(ledX - 2.0f, ledY - 1.0f, ledW + 4.0f, ledH + 2.0f, ledH);
                    g.setColour(isLightSkin(skinIndex) ? ledCol : ledCol.brighter(0.4f));
                    g.fillRoundedRectangle(ledX, ledY, ledW, ledH, ledH * 0.5f);
                } else {
                    g.setColour(juce::Colours::black.withAlpha(isLightSkin(skinIndex) ? 0.22f : 0.65f));
                    g.fillRoundedRectangle(ledX, ledY, ledW, ledH, ledH * 0.5f);
                }
            }
            if (down) {
                g.setColour(juce::Colours::black.withAlpha(0.22f));
                g.fillRoundedRectangle(r, btnCorner);
            }
        } else {
            g.drawImage(buttonImage, imageBounds, juce::RectanglePlacement::centred);
            if (down) {
                g.setColour(juce::Colours::black.withAlpha(0.16f));
                g.fillRoundedRectangle(imageBounds, cornerRadius);
            }
        }
    } else {
        const auto face = r.reduced(2.0f);
        g.setColour(palette.controlEdge.withAlpha(0.92f));
        g.fillRoundedRectangle(face, juce::jmin(4.5f, face.getHeight() * 0.25f));
        auto inset = face.reduced(2.0f);
        juce::ColourGradient metal(palette.controlTop, inset.getX(), inset.getY(),
                                   palette.controlBottom, inset.getX(), inset.getBottom(), false);
        g.setGradientFill(metal);
        g.fillRoundedRectangle(inset, juce::jmin(3.2f, inset.getHeight() * 0.25f));
    }

    if (red) {
        g.setColour(juce::Colour(0xffff3030).withAlpha(
            static_cast<bool>(button.getProperties()["redPulse"]) ? 0.9f : 0.75f));
        g.drawRoundedRectangle(faceBounds.expanded(1.0f), cornerRadius, 2.5f);
    }
    if (highlighted) {
        g.setColour(juce::Colours::white.withAlpha(0.10f));
        const float inset = faceBounds.getHeight() * 0.08f;
        g.fillRoundedRectangle(faceBounds.reduced(inset), cornerRadius * 0.5f);
    }
}

void Pa1000LookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button,
                                       bool highlighted, bool down) {
    const auto text = button.getButtonText();
    if (text.isEmpty())
        return;
    const bool custom3dBtn = skinIndex >= 2;
    const bool isArrow = (text == juce::String::charToString(0x25B2)
                       || text == juce::String::charToString(0x25BC));

    if (isArrow) {
        auto glyphColour = custom3dBtn
            ? (isLightSkin(skinIndex) ? juce::Colour(0xff1b2530) : juce::Colour(0xffe9eff7))
            : juce::Colour(0xff0b1220);
        glyphColour = glyphColour.withAlpha(button.isEnabled() ? 0.94f : 0.4f);
        if (highlighted) glyphColour = glyphColour.brighter(0.25f);
        g.setColour(glyphColour);
        g.setFont(juce::Font(juce::FontOptions(juce::jlimit(7.0f, 10.5f, button.getHeight() * 0.44f)).withStyle("Bold")));
        g.drawText(text, button.getLocalBounds(), juce::Justification::centred, false);
        return;
    }

    const bool isActive = button.getToggleState()
                       || static_cast<bool>(button.getProperties()["activeSection"])
                       || static_cast<bool>(button.getProperties()["greenOutline"]);
    const juce::Colour activeCaption = (skinIndex == 1) ? juce::Colour(0xff0b5ea8)
                                     : (skinIndex == 2) ? juce::Colour(0xffa6f1ff)
                                     : (skinIndex == 3) ? juce::Colour(0xffffdfa0)
                                     : (skinIndex == 4) ? juce::Colour(0xff9f1d14)
                                     : juce::Colour(0xff67e8f9);
    const int textColourId = button.getToggleState()
        ? juce::TextButton::textColourOnId : juce::TextButton::textColourOffId;
    auto textColour = isActive ? activeCaption : button.findColour(textColourId);
    if (custom3dBtn && !isActive) {
        textColour = (skinIndex == 3) ? juce::Colour(0xffe8d8c2)
                   : (skinIndex == 4) ? juce::Colour(0xff18202a)
                   : juce::Colour(0xffdce4f0);
    }
    if (highlighted) textColour = textColour.brighter(0.12f);
    if (down) textColour = textColour.darker(0.1f);
    if (!button.isEnabled()) textColour = textColour.withMultipliedAlpha(0.48f);

    if (custom3dBtn) {
        // Engraved right on the 3D beveled keycap face (with room for top jewel LED if tall)
        const int topPad = button.getHeight() >= 20 ? 5 : 1;
        const int yShift = down ? 1 : 0;
        const auto textRect = button.getLocalBounds().withTrimmedTop(topPad).reduced(2, 0).translated(0, yShift);
        const float fontH = juce::jlimit(6.2f, 9.2f, static_cast<float>(button.getHeight()) * 0.36f);
        g.setFont(juce::Font(juce::FontOptions(fontH).withStyle("Bold")));
        g.setColour(isLightSkin(skinIndex)
            ? juce::Colours::white.withAlpha(0.55f)
            : juce::Colours::black.withAlpha(0.75f));
        g.drawFittedText(text, textRect.translated(0, 1), juce::Justification::centred, 1);
        g.setColour(textColour);
        g.drawFittedText(text, textRect, juce::Justification::centred, 1);
        return;
    }

    const float captionHeight = getButtonCaptionBandHeight(button);
    if (captionHeight <= 0.0f)
        return;
    const auto bounds = juce::Rectangle<int>(
        1, 0, juce::jmax(0, button.getWidth() - 2),
        juce::roundToInt(captionHeight)).reduced(1, 0);
    g.setColour(textColour);
    g.setFont(juce::Font(juce::FontOptions(
        juce::jlimit(6.0f, 8.2f, captionHeight * 0.85f)).withStyle("Bold")));
    g.drawFittedText(text, bounds, juce::Justification::centred, 1);
}

void Pa1000LookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                           bool shouldDrawButtonAsHighlighted,
                                           bool shouldDrawButtonAsDown) {
    const bool isOn = button.getToggleState();
    const bool custom3d = skinIndex >= 2;
    const auto& image = isOn ? getHardwareButtonImage() : getHardwareButtonOffImage();
    const auto r = button.getLocalBounds().toFloat().reduced(0.8f);
    const auto imageBounds = custom3d ? r : fitImageToBounds(image, r);
    if (!image.isValid() || imageBounds.isEmpty())
        return;

    const bool isMute = button.getTooltip().startsWithIgnoreCase("Mute");
    if (custom3d) {
        const float corner = juce::jmin(3.0f, r.getHeight() * 0.25f);
        g.setColour(juce::Colours::black.withAlpha(isLightSkin(skinIndex) ? 0.24f : 0.72f));
        g.fillRoundedRectangle(r.translated(0.0f, 1.4f), corner);
        g.drawImage(image, r, juce::RectanglePlacement::stretchToFit);
        const juce::Colour activeCol = isMute ? juce::Colour(0xffef4444) : themePalette().accent;
        if (isOn) {
            g.setColour(activeCol.withAlpha(0.32f));
            g.fillRoundedRectangle(r.reduced(1.0f), corner);
            g.setColour(activeCol);
            g.drawRoundedRectangle(r.reduced(0.5f), corner, 1.0f);
        }
        // Compact center glowing LED pill
        const float lw = juce::jlimit(5.0f, 10.0f, r.getWidth() * 0.48f);
        const float lh = 2.2f;
        g.setColour(isOn ? activeCol.brighter(0.25f) : juce::Colours::black.withAlpha(0.55f));
        g.fillRoundedRectangle(r.getCentreX() - lw * 0.5f, r.getCentreY() - lh * 0.5f, lw, lh, 1.1f);
        if (shouldDrawButtonAsHighlighted || shouldDrawButtonAsDown) {
            g.setColour(juce::Colours::white.withAlpha(shouldDrawButtonAsDown ? 0.22f : 0.12f));
            g.fillRoundedRectangle(r, corner);
        }
        return;
    }

    g.drawImage(image, imageBounds, juce::RectanglePlacement::centred);
    if (isOn && isMute) {
        g.setColour(juce::Colour(0xffff4545).withAlpha(0.28f));
        g.fillRoundedRectangle(imageBounds, imageBounds.getHeight() * 0.12f);
    } else if (!isOn && (shouldDrawButtonAsHighlighted || shouldDrawButtonAsDown)) {
        g.setColour(juce::Colours::white.withAlpha(shouldDrawButtonAsDown ? 0.25f : 0.12f));
        g.fillRoundedRectangle(imageBounds, imageBounds.getHeight() * 0.12f);
    }
}

void VstPathsOptionsWindow::ContentComponent::StringListModel::paintListBoxItem(
    int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) {
    if (rowNumber < 0 || rowNumber >= items.size()) return;
    if (rowIsSelected) g.fillAll(skinAccent().withAlpha(0.22f));
    else if (rowNumber % 2 == 1) g.fillAll(themePalette().panelTop);
    g.setColour(themePalette().primaryText);
    g.setFont(juce::Font(juce::FontOptions(12.0f)));
    g.drawText(items[rowNumber], 8, 0, width - 16, height, juce::Justification::centredLeft, true);

}

ZoneRoutingWindow::ZoneRoutingWindow(GalaxyHunterOneProcessor& processor)
    : juce::DocumentWindow("KEYBOARD ZONES", juce::Colour(0xff101923),
                           juce::DocumentWindow::closeButton)
{
    auto* c = new Content(processor);
    content = c;
    setContentOwned(c, true);
    setResizable(true, true);
    setResizeLimits(360, 92, 1400, 360);
    setUsingNativeTitleBar(true);
    setAlwaysOnTop(false);
    setSize(660, 116);
    setVisible(false);
}

void ZoneRoutingWindow::closeButtonPressed() { setVisible(false); }
void ZoneRoutingWindow::refresh() { if (content != nullptr) content->repaint(); }

void ZoneRoutingWindow::Content::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0b1119));
    const juce::Colour zoneColours[3] = {
        juce::Colour(0xfff59e0b), juce::Colour(0xff34d399), juce::Colour(0xffa78bfa)
    };
    const float gap = 8.0f;
    const float w = (getWidth() - 4.0f * gap) / 3.0f;
    for (int z = 0; z < 3; ++z) {
        const int trk = juce::jlimit(0, 7, processor.soloZoneTrack[static_cast<size_t>(z)].load());
        auto bounds = juce::Rectangle<float>(gap + z * (w + gap), gap, w, getHeight() - 2.0f * gap);
        g.setColour(juce::Colour(0xff121e2b));
        g.fillRoundedRectangle(bounds, 7.0f);
        g.setColour(zoneColours[z]);
        g.drawRoundedRectangle(bounds, 7.0f, 1.5f);
        g.setColour(juce::Colour(0xfff8fafc));
        g.setFont(juce::Font(juce::FontOptions(juce::jlimit(11.0f, 22.0f, getHeight() * 0.19f)).withStyle("Bold")));
        g.drawText("ZONE " + juce::String(z + 1), bounds.removeFromTop(bounds.getHeight() * 0.42f).toNearestInt(),
                   juce::Justification::centred);
        g.setColour(juce::Colour(0xffcbd5e1));
        g.setFont(juce::Font(juce::FontOptions(juce::jlimit(10.0f, 18.0f, getHeight() * 0.15f))));
        const int secTrk = juce::jlimit(0, 7, processor.soloZoneSecondaryTrack[static_cast<size_t>(z)].load());
        juce::String labelText = "T" + juce::String(trk + 1) + "  •  " + processor.tracks[trk].hostedPluginName;
        if (secTrk != trk && processor.tracks[secTrk].hostedPluginName.isNotEmpty()
            && !processor.tracks[secTrk].hostedPluginName.equalsIgnoreCase("INT"))
            labelText += "  +  " + processor.tracks[secTrk].hostedPluginName;
        g.drawText(labelText, bounds.toNearestInt().reduced(3, 0), juce::Justification::centred, true);
    }
}

VstPathsOptionsWindow::ContentComponent::ContentComponent(
    GalaxyHunterOneProcessor& proc, VstPathsOptionsWindow& owner, std::function<void(bool)> onScanRequested)
    : processor(proc), ownerWindow(owner), scanCallback(std::move(onScanRequested))
{
    setSize(620, 510);
    vst3ListBox.setModel(&vst3Model);
    vst2ListBox.setModel(&vst2Model);
    addAndMakeVisible(addVst3Btn); addAndMakeVisible(removeVst3Btn); addAndMakeVisible(vst3ListBox);
    addAndMakeVisible(addVst2Btn); addAndMakeVisible(removeVst2Btn); addAndMakeVisible(vst2ListBox);
#if defined(UNIVERSAL_ARRANGER_HAS_VST2) && UNIVERSAL_ARRANGER_HAS_VST2
    addVst2Btn.setEnabled(true); removeVst2Btn.setEnabled(true); vst2ListBox.setEnabled(true);
#else
    addVst2Btn.setEnabled(false); removeVst2Btn.setEnabled(false); vst2ListBox.setEnabled(false);
#endif

    rememberPluginsBtn.setToggleState(processor.isRememberingScannedPlugins(), juce::dontSendNotification);
    rememberPluginsBtn.onClick = [this]() { processor.setRememberScannedPlugins(rememberPluginsBtn.getToggleState()); };
    addAndMakeVisible(rememberPluginsBtn);
    transparencyLabel.setColour(juce::Label::textColourId, juce::Colour(0xffcbd5e1));
    transparencyLabel.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
    addAndMakeVisible(transparencyLabel);
    transparencySlider.setSliderStyle(juce::Slider::LinearHorizontal);
    transparencySlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 52, 22);
    transparencySlider.setRange(0.0, 50.0, 1.0);
    transparencySlider.setValue(processor.windowTransparencyPercent.load(), juce::dontSendNotification);
    transparencySlider.setTextValueSuffix(" %");
    transparencySlider.setTooltip("Requested editor-window transparency. The DAW host and operating system must support alpha-composited plug-in windows.");
    transparencySlider.onValueChange = [this]() { processor.windowTransparencyPercent.store(juce::jlimit(0, 50, juce::roundToInt(transparencySlider.getValue()))); };
    addAndMakeVisible(transparencySlider);
    addAndMakeVisible(scanNowBtn);
    addAndMakeVisible(scanNewBtn);
    addAndMakeVisible(closeBtn);

    addVst3Btn.onClick = [this]() { addFolder(true); };
    addVst2Btn.onClick = [this]() { addFolder(false); };
    removeVst3Btn.onClick = [this]() { const int s = vst3ListBox.getSelectedRow(); if (s >= 0) { processor.removeScanFolder(true, s); refreshLists(); } };
    removeVst2Btn.onClick = [this]() { const int s = vst2ListBox.getSelectedRow(); if (s >= 0) { processor.removeScanFolder(false, s); refreshLists(); } };
    scanNowBtn.onClick = [this]() { ownerWindow.setVisible(false); if (scanCallback) scanCallback(false); };
    scanNewBtn.setTooltip("Scan only VST3 and VST2 instruments that are not already in the remembered plugin list.");
    scanNewBtn.onClick = [this]() { ownerWindow.setVisible(false); if (scanCallback) scanCallback(true); };
    closeBtn.onClick = [this]() { ownerWindow.setVisible(false); };
    refreshLists();
}

void VstPathsOptionsWindow::ContentComponent::refreshLists() {
    vst3ListBox.updateContent(); vst3ListBox.repaint();
    vst2ListBox.updateContent(); vst2ListBox.repaint();
}

void VstPathsOptionsWindow::ContentComponent::addFolder(bool forVst3) {
    const juce::String title = forVst3 ? "Select VST3 instruments folder" : "Select VST2 instruments folder (.dll)";
    folderChooser = std::make_unique<juce::FileChooser>(title, juce::File{});
    folderChooser->launchAsync(
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
        [this, forVst3](const juce::FileChooser& fc) {
            const auto folder = fc.getResult();
            if (folder.isDirectory()) {
                if (forVst3) processor.addVst3ScanFolder(folder);
                else processor.addVst2ScanFolder(folder);
                refreshLists();
            }
        });
}

void VstPathsOptionsWindow::ContentComponent::paint(juce::Graphics& g) {
    g.fillAll(themePalette().panelBottom);
    g.setColour(skinAccent());
    g.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
    g.drawText("VST3 INSTRUMENT PATHS (.vst3)", 16, 12, 580, 20, juce::Justification::left);
#if defined(UNIVERSAL_ARRANGER_HAS_VST2) && UNIVERSAL_ARRANGER_HAS_VST2
    g.drawText("VST2 INSTRUMENT PATHS (.dll) — ACTIVE", 16, 198, 580, 20, juce::Justification::left);
#else
    g.drawText("VST2 DLL (requires SDKs/VST2_SDK)", 16, 198, 580, 20, juce::Justification::left);
#endif
    g.setColour(themePalette().panelEdge);
    g.drawRect(16, 36, 588, 120);
    g.drawRect(16, 222, 588, 120);
    g.setColour(themePalette().mutedText);
    g.drawText("0% = opaque   •   50% = maximum requested transparency", 16, 412, 588, 18, juce::Justification::left);
}

void VstPathsOptionsWindow::ContentComponent::resized() {
    addVst3Btn.setBounds(16, 162, 195, 26); removeVst3Btn.setBounds(218, 162, 195, 26); vst3ListBox.setBounds(17, 37, 586, 118);
    addVst2Btn.setBounds(16, 348, 215, 26); removeVst2Btn.setBounds(238, 348, 195, 26); vst2ListBox.setBounds(17, 223, 586, 118);
    rememberPluginsBtn.setBounds(16, 382, 330, 26);
    transparencyLabel.setBounds(16, 418, 180, 24);
    transparencySlider.setBounds(198, 416, 406, 28);
    scanNowBtn.setBounds(220, 466, 120, 30);
    scanNewBtn.setBounds(348, 466, 150, 30);
    closeBtn.setBounds(506, 466, 98, 30);
}

void Pa1000LookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                                      int buttonX, int buttonY, int buttonW, int buttonH,
                                      juce::ComboBox& comboBox) {
    const auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width),
                                                static_cast<float>(height)).reduced(1.0f);
    g.setColour(juce::Colours::black.withAlpha(0.82f));
    g.fillRoundedRectangle(bounds.translated(0.0f, 2.0f), 4.0f);
    const auto& palette = themePalette();
    juce::ColourGradient face(palette.controlTop, bounds.getX(), bounds.getY(),
                              palette.controlBottom, bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill(face);
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(palette.primaryText.withAlpha(0.24f));
    g.drawLine(bounds.getX() + 4.0f, bounds.getY() + 1.0f, bounds.getRight() - 4.0f,
               bounds.getY() + 1.0f, 0.8f);
    g.setColour(palette.controlEdge.withAlpha(0.75f));
    g.drawRoundedRectangle(bounds, 4.0f, 1.0f);
    const float cx = static_cast<float>(buttonX) + static_cast<float>(buttonW) * 0.5f;
    const float cy = static_cast<float>(buttonY) + static_cast<float>(buttonH) * 0.5f;
    juce::Path arrow;
    arrow.startNewSubPath(cx - 3.5f, cy - 1.5f);
    arrow.lineTo(cx, cy + 2.0f);
    arrow.lineTo(cx + 3.5f, cy - 1.5f);
    g.setColour(skinAccent().brighter(isButtonDown ? 0.6f : 0.2f));
    g.strokePath(arrow, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));
    juce::ignoreUnused(comboBox);
}

juce::Font Pa1000LookAndFeel::getComboBoxFont(juce::ComboBox& comboBox) {
    const float h = static_cast<float>(comboBox.getHeight());
    return juce::Font(juce::FontOptions(juce::jlimit(7.0f, 9.5f, h * 0.36f)).withStyle("Bold"));
}

VstiStatusWindow::Content::Content(GalaxyHunterOneProcessor& proc,
                                   std::function<juce::String(int)> trackNameProvider)
    : processor(proc), getTrackName(std::move(trackNameProvider)) {}
void VstiStatusWindow::Content::setMonitoring(bool shouldMonitor) {
    if (shouldMonitor) startTimerHz(2);
    else stopTimer();
}
void VstiStatusWindow::Content::timerCallback() { repaint(); }
void VstiStatusWindow::Content::paint(juce::Graphics& g) {
    const auto& palette = themePalette();
    auto bounds = getLocalBounds().toFloat();
    g.fillAll(palette.panelBottom);
    g.setColour(palette.primaryText);
    g.setFont(juce::Font(juce::FontOptions(17.0f).withStyle("Bold")));
    g.drawText("HOSTED VSTi MEMORY STATUS", 18, 12, getWidth() - 36, 25, juce::Justification::centredLeft);
    g.setFont(juce::Font(juce::FontOptions(10.5f)));
    g.setColour(palette.secondaryText);
    g.drawText("16 MIDI arranger tracks + 3 Live Layer zones (2 VSTi slots each). Loaded means the VSTi instance currently exists in memory.",
               18, 39, getWidth() - 36, 20, juce::Justification::centredLeft);
    const float margin = 18.0f, gap = 14.0f, top = 72.0f;
    const float columnWidth = (bounds.getWidth() - margin * 2.0f - gap) * 0.5f;
    const float rowHeight = juce::jmax(25.0f, (bounds.getHeight() - top - 18.0f) / 11.0f);
    for (int displayRow = 0; displayRow < 22; ++displayRow) {
        const int column = displayRow / 11, row = displayRow % 11;
        const float x = margin + column * (columnWidth + gap), y = top + row * rowHeight;
        const auto rowBounds = juce::Rectangle<float>(x, y, columnWidth, rowHeight - 4.0f);

        int trackIndex = 0;
        juce::String trackName;
        if (displayRow < 16) {
            trackIndex = displayRow + 8;
            trackName = getTrackName ? getTrackName(trackIndex)
                                     : juce::String("MIDI CH ") + juce::String(displayRow + 1);
        } else {
            const int soloRow = displayRow - 16;
            const int zone = soloRow / 2;
            const bool isSecondary = (soloRow % 2) == 1;
            trackIndex = juce::jlimit(0, 7, isSecondary
                ? processor.soloZoneSecondaryTrack[static_cast<size_t>(zone)].load()
                : processor.soloZoneTrack[static_cast<size_t>(zone)].load());
            const bool zoneEnabled = processor.soloLayerEnabled[static_cast<size_t>(zone)].load();
            trackName = "LIVE LAYER " + juce::String(zone + 1)
                      + (isSecondary ? " (VSTi 2)" : " (VSTi 1)")
                      + "  -  SLOT " + juce::String(trackIndex + 1)
                      + (zoneEnabled ? "  -  ACTIVE" : "  -  DISABLED");
        }

        const bool loading = processor.isPluginLoadingForTrack(trackIndex);
        const bool loaded = processor.isPluginLoadedForTrack(trackIndex);
        const auto& assignedName = processor.tracks[static_cast<size_t>(trackIndex)].hostedPluginName;
        const bool isEmpty = assignedName.isEmpty() || assignedName.equalsIgnoreCase("INT");
        juce::String status;
        juce::Colour statusColour;
        if (loading) { status = "LOADING"; statusColour = juce::Colour(0xfffbbf24); }
        else if (loaded) { status = "LOADED"; statusColour = juce::Colour(0xff34d399); }
        else if (isEmpty) { status = "EMPTY"; statusColour = palette.secondaryText; }
        else { status = "UNLOADED"; statusColour = juce::Colour(0xfff59e0b); }
        g.setColour(palette.cardTop); g.fillRoundedRectangle(rowBounds, 5.0f);
        g.setColour(palette.cardEdge); g.drawRoundedRectangle(rowBounds, 5.0f, 1.0f);
        g.setColour(palette.primaryText);
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText(trackName, rowBounds.getX() + 8.0f, rowBounds.getY() + 3.0f,
                   rowBounds.getWidth() - 16.0f, 13.0f, juce::Justification::centredLeft, true);
        const juce::String detail = isEmpty ? juce::String("No instrument loaded") : assignedName;
        g.setColour(palette.secondaryText); g.setFont(juce::Font(juce::FontOptions(9.0f)));
        g.drawText(detail, rowBounds.getX() + 8.0f, rowBounds.getY() + 15.0f,
                   rowBounds.getWidth() - 100.0f, 11.0f, juce::Justification::centredLeft, true);
        g.setColour(statusColour); g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
        g.drawText(status, rowBounds.getRight() - 96.0f, rowBounds.getY() + 7.0f,
                   88.0f, 14.0f, juce::Justification::centredRight, true);
    }
}
VstiStatusWindow::VstiStatusWindow(GalaxyHunterOneProcessor& proc, Pa1000LookAndFeel& lookAndFeel,
                                   std::function<juce::String(int)> trackNameProvider)
    : DocumentWindow("Galaxy Hunter's Arranger - VSTi Status", themePalette().panelBottom,
                     DocumentWindow::allButtons) {
    setLookAndFeel(&lookAndFeel);
    content = std::make_unique<Content>(proc, std::move(trackNameProvider));
    setContentNonOwned(content.get(), true);
    setResizable(true, true);
    centreWithSize(780, 530);
}
void VstiStatusWindow::closeButtonPressed() { setVisible(false); }
void VstiStatusWindow::visibilityChanged() {
    if (content != nullptr)
        content->setMonitoring(isVisible());
}
void VstiStatusWindow::refresh() { if (content != nullptr) content->repaint(); }

VstPathsOptionsWindow::VstPathsOptionsWindow(GalaxyHunterOneProcessor& proc,
                                             Pa1000LookAndFeel& lookAndFeel,
                                             std::function<void(bool)> onScanRequested)
    : DocumentWindow("VST3 / VST2 Instrument Scan Options", themePalette().panelBottom, DocumentWindow::closeButton) {
    setLookAndFeel(&lookAndFeel);
    content = std::make_unique<ContentComponent>(proc, *this, std::move(onScanRequested));
    setContentNonOwned(content.get(), true);
    setResizable(true, true);
    centreWithSize(getWidth(), getHeight());
    setVisible(true);
}
void VstPathsOptionsWindow::closeButtonPressed() { setVisible(false); }

HostedPluginEditorWindow::HostedPluginEditorWindow(juce::AudioPluginInstance& plugin, bool startPinned,
                                                   std::function<void()> onClose)
    : DocumentWindow(plugin.getName(), juce::Colour(0xff141a22), DocumentWindow::allButtons),
      onCloseCallback(std::move(onClose)) {
    setUsingNativeTitleBar(false);
    setResizable(true, true);
    pluginEditor = plugin.createEditorIfNeeded();
    if (pluginEditor != nullptr) {
        setContentNonOwned(pluginEditor, true);
        centreWithSize(juce::jlimit(420, 1600, pluginEditor->getWidth()), juce::jlimit(300, 1200, pluginEditor->getHeight()));
        pinButton.setClickingTogglesState(true);
        pinButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1e293b));
        pinButton.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff0284c7));
        pinButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffcbd5e1));
        pinButton.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        pinButton.onClick = [this]() { setPinned(pinButton.getToggleState()); };
        addAndMakeVisible(pinButton);
        setPinned(startPinned);
        layoutPinButton();
        setVisible(true);
        toFront(true);
    }
}
HostedPluginEditorWindow::~HostedPluginEditorWindow() { setContentNonOwned(nullptr, false); pluginEditor = nullptr; }
void HostedPluginEditorWindow::closeButtonPressed() {
    setVisible(false);
    if (onCloseCallback) {
        auto callback = std::move(onCloseCallback);
        juce::MessageManager::callAsync([callback = std::move(callback)]() mutable {
            if (callback) callback();
        });
    }
}
void HostedPluginEditorWindow::setPinned(bool pinned) {
    pinnedState = pinned;
    pinButton.setToggleState(pinned, juce::dontSendNotification);
    pinButton.setButtonText(pinned ? "PINNED" : "PIN");
    setAlwaysOnTop(pinned);
    if (pinned)
        toFront(false);
}
void HostedPluginEditorWindow::layoutPinButton() {
    const int titleH = getTitleBarHeight();
    if (titleH > 0)
        pinButton.setBounds(getWidth() - titleH * 3 - 86, 4, 76, juce::jmax(18, titleH - 8));
}

PanelResizeGrip::PanelResizeGrip(std::function<void(float, float)> dragCallback) : callback(std::move(dragCallback)) {
    setMouseCursor(juce::MouseCursor::BottomRightCornerResizeCursor);
}
void PanelResizeGrip::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(1.0f);
    g.setColour(juce::Colour(0xff273241)); g.fillRoundedRectangle(r, 3.0f);
    g.setColour(juce::Colour(0xff9fb0c3));
    for (int i = 0; i < 3; ++i)
        g.drawLine(r.getRight() - 4.0f - i * 3.0f, r.getBottom() - 3.0f, r.getRight() - 3.0f, r.getBottom() - 4.0f - i * 3.0f, 1.0f);
}
void PanelResizeGrip::mouseDown(const juce::MouseEvent& e) { lastPosition = e.position; }
void PanelResizeGrip::mouseDrag(const juce::MouseEvent& e) { auto d = e.position - lastPosition; lastPosition = e.position; if (callback) callback(d.x, d.y); }

PanelMoveGrip::PanelMoveGrip(std::function<void(float, float)> dragCallback) : callback(std::move(dragCallback)) {
    setMouseCursor(juce::MouseCursor::DraggingHandCursor);
    setInterceptsMouseClicks(true, false);
}
void PanelMoveGrip::paint(juce::Graphics& g) {
    if (isMouseOverOrDragging()) {
        g.setColour(skinAccent().withAlpha(0.10f));
        g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(1.0f), 8.0f);
    }
}
void PanelMoveGrip::mouseDown(const juce::MouseEvent& e) { lastPosition = e.position; }
void PanelMoveGrip::mouseDrag(const juce::MouseEvent& e) { auto d = e.position - lastPosition; lastPosition = e.position; if (callback) callback(d.x, d.y); }

SplitPointMarker::SplitPointMarker(
    std::function<void(int, const std::array<int, 3>&, const std::array<int, 3>&)> changed)
    : onChanged(std::move(changed)) { setMouseCursor(juce::MouseCursor::LeftRightResizeCursor); }
void SplitPointMarker::setKeySpan(int firstMidiNoteIn, int whiteKeyCountIn) {
    firstMidiNote = juce::jlimit(21, 60, firstMidiNoteIn);
    whiteKeyCount = juce::jlimit(21, 64, whiteKeyCountIn);
    repaint();
}
void SplitPointMarker::setLayerRanges(int chordSplit, const std::array<int, 3>& lows, const std::array<int, 3>& highs) {
    chordSplitNote = juce::jlimit(firstMidiNote, 108, chordSplit);
    for (int i = 0; i < 3; ++i) {
        layerLow[static_cast<size_t>(i)] = juce::jlimit(chordSplitNote, 108, lows[static_cast<size_t>(i)]);
        layerHigh[static_cast<size_t>(i)] = juce::jlimit(layerLow[static_cast<size_t>(i)], 108, highs[static_cast<size_t>(i)]);
    }
    repaint();
}
juce::String SplitPointMarker::noteName(int midiNote) {
    static constexpr const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int n = juce::jlimit(0, 127, midiNote);
    return juce::String(names[n % 12]) + juce::String((n / 12) - 1);
}
float SplitPointMarker::xForNote(int midiNote) const {
    static constexpr int whiteSemitones[7] = { 0, 2, 4, 5, 7, 9, 11 };
    const float whiteWidth = getWidth() / static_cast<float>(juce::jmax(1, whiteKeyCount));
    const int relative = juce::jlimit(0, 127, midiNote - firstMidiNote);
    const int octave = relative / 12, semitone = relative % 12;
    for (int i = 0; i < 7; ++i) {
        if (whiteSemitones[i] == semitone) return juce::jlimit(0.0f, static_cast<float>(getWidth()), (octave * 7 + i) * whiteWidth);
        if (i < 6 && whiteSemitones[i] < semitone && semitone < whiteSemitones[i + 1])
            return juce::jlimit(0.0f, static_cast<float>(getWidth()), (octave * 7 + i + 0.5f) * whiteWidth);
    }
    return juce::jlimit(0.0f, static_cast<float>(getWidth()), (octave * 7 + 7) * whiteWidth);
}
int SplitPointMarker::noteFromX(float x) const {
    static constexpr int whiteSemitones[7] = { 0, 2, 4, 5, 7, 9, 11 };
    const float whiteWidth = getWidth() / static_cast<float>(juce::jmax(1, whiteKeyCount));
    const float position = juce::jlimit(0.0f, static_cast<float>(whiteKeyCount), x / juce::jmax(1.0f, whiteWidth));
    const int whiteBoundary = juce::jlimit(0, whiteKeyCount - 1, static_cast<int>(std::floor(position)));
    const float fraction = position - whiteBoundary;
    if (fraction >= 0.25f && fraction <= 0.75f && whiteBoundary < whiteKeyCount - 1) {
        const int octave = whiteBoundary / 7, degree = whiteBoundary % 7;
        if (degree != 2 && degree != 6) return firstMidiNote + octave * 12 + whiteSemitones[degree] + 1;
    }
    const int nearest = juce::jlimit(0, whiteKeyCount - 1, static_cast<int>(std::round(position)));
    return juce::jlimit(firstMidiNote, 108, firstMidiNote + (nearest / 7) * 12 + whiteSemitones[nearest % 7]);
}
void SplitPointMarker::paint(juce::Graphics& g) {
    const juce::Colour colours[3] = { juce::Colour(0xfff59e0b), juce::Colour(0xff34d399), juce::Colour(0xffa78bfa) };
    const float splitX = xForNote(chordSplitNote);
    g.setColour(skinAccent()); g.fillRoundedRectangle(splitX - 3.0f, 0.0f, 6.0f, 6.0f, 2.0f);
    g.setColour(skinAccent().withAlpha(0.85f)); g.drawLine(splitX, 5.0f, splitX, static_cast<float>(getHeight()), 1.4f);
    const float hTotal = static_cast<float>(getHeight());
    const float labelH = juce::jmax(6.0f, hTotal * 0.22f);
    const float rowStep = (hTotal - labelH) / 3.0f;
    const float barH = juce::jmax(3.0f, rowStep - 2.0f);
    const float textSize = juce::jlimit(5.5f, 8.5f, barH * 0.80f);
    g.setColour(themePalette().secondaryText); g.setFont(juce::Font(juce::FontOptions(juce::jlimit(5.5f, 8.0f, labelH * 0.82f)).withStyle("Bold")));
    g.drawText("CHORD SPLIT " + noteName(chordSplitNote), 2, 0, 128, juce::roundToInt(labelH), juce::Justification::centredLeft);
    for (int layer = 0; layer < 3; ++layer) {
        const float y = labelH + layer * rowStep, h = barH;
        const float xLow = xForNote(layerLow[static_cast<size_t>(layer)]);
        const float xHigh = xForNote(layerHigh[static_cast<size_t>(layer)] + 1);
        juce::Rectangle<float> range(xLow, y, juce::jmax(3.0f, xHigh - xLow), h);
        g.setColour(colours[layer].withAlpha(0.23f)); g.fillRoundedRectangle(range, 2.5f);
        g.setColour(colours[layer]); g.drawRoundedRectangle(range, 2.5f, 1.0f);
        for (int edge = 0; edge < 2; ++edge) {
            const float x = edge == 0 ? xLow : xHigh;
            juce::Rectangle<float> grip(x - 3.5f, y - 0.5f, 7.0f, h + 1.0f);
            g.setColour(colours[layer].brighter(0.15f)); g.fillRoundedRectangle(grip, 2.0f);
            g.setColour(juce::Colour(0xff101820));
            g.drawLine(x - 1.0f, y + 1.5f, x - 1.0f, y + h - 1.5f, 1.0f);
            g.drawLine(x + 1.0f, y + 1.5f, x + 1.0f, y + h - 1.5f, 1.0f);
        }
        if (range.getWidth() > 40.0f) {
            g.setColour(juce::Colour(0xff101820)); g.setFont(juce::Font(juce::FontOptions(textSize).withStyle("Bold")));
            g.drawText("L" + juce::String(layer + 1) + " " + noteName(layerLow[static_cast<size_t>(layer)])
                + "-" + noteName(layerHigh[static_cast<size_t>(layer)]),
                range.reduced(4.0f, 0.0f).toNearestInt(), juce::Justification::centred, true);
        }
    }
}
void SplitPointMarker::mouseDown(const juce::MouseEvent& e) {
    const float hTotal = static_cast<float>(getHeight());
    const float labelH = juce::jmax(6.0f, hTotal * 0.22f);
    const float rowStep = juce::jmax(1.0f, (hTotal - labelH) / 3.0f);
    const float splitX = xForNote(chordSplitNote);
    if (e.position.y < labelH && std::abs(e.position.x - splitX) < 14.0f) activeHandle = 0;
    else {
        const int layer = juce::jlimit(0, 2, static_cast<int>((e.position.y - labelH) / rowStep));
        const float x = e.position.x;
        const float dl = std::abs(x - xForNote(layerLow[static_cast<size_t>(layer)]));
        const float dh = std::abs(x - xForNote(layerHigh[static_cast<size_t>(layer)] + 1));
        activeHandle = 1 + layer * 2 + (dh < dl ? 1 : 0);
    }
    mouseDrag(e);
}
void SplitPointMarker::mouseDrag(const juce::MouseEvent& e) {
    const int note = noteFromX(e.position.x);
    if (activeHandle == 0) {
        chordSplitNote = juce::jlimit(firstMidiNote, 108, note);
        for (int i = 0; i < 3; ++i) {
            layerLow[static_cast<size_t>(i)] = juce::jmax(chordSplitNote, layerLow[static_cast<size_t>(i)]);
            layerHigh[static_cast<size_t>(i)] = juce::jmax(layerLow[static_cast<size_t>(i)], layerHigh[static_cast<size_t>(i)]);
        }
    } else {
        const int layer = (activeHandle - 1) / 2;
        const bool highEnd = ((activeHandle - 1) % 2) != 0;
        auto& low = layerLow[static_cast<size_t>(layer)];
        auto& high = layerHigh[static_cast<size_t>(layer)];
        if (highEnd) high = juce::jlimit(low, 108, note);
        else low = juce::jlimit(chordSplitNote, high, note);
    }
    if (onChanged) onChanged(chordSplitNote, layerLow, layerHigh);
    repaint();
}
void SplitPointMarker::mouseUp(const juce::MouseEvent&) { repaint(); }

FiveOctaveKeyboard::FiveOctaveKeyboard(std::function<void(int, bool)> noteCallback) : callback(std::move(noteCallback)) {
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}
void FiveOctaveKeyboard::setHighlightedPitchClasses(const std::array<bool, 12>& activePC, int splitNote) {
    chordPitchClasses = activePC;
    splitMidiNote = splitNote;
    repaint();
}
void FiveOctaveKeyboard::setLivePressedNotes(const std::array<bool, 128>& pressed) {
    livePressedNotes = pressed;
    repaint();
}
void FiveOctaveKeyboard::setKeySpan(int firstMidiNote, int whiteKeyCount) {
    firstNote = juce::jlimit(21, 60, firstMidiNote);
    numWhiteKeys = juce::jlimit(21, 64, whiteKeyCount);
    repaint();
}
void FiveOctaveKeyboard::setSoloLayerRanges(int chordSplit, const std::array<int, 3>& lows, const std::array<int, 3>& highs) {
    layerChordSplit = chordSplit;
    for (int i = 0; i < 3; ++i) {
        layerLow[static_cast<size_t>(i)] = juce::jlimit(chordSplit, 108, lows[static_cast<size_t>(i)]);
        layerHigh[static_cast<size_t>(i)] = juce::jlimit(layerLow[static_cast<size_t>(i)], 108, highs[static_cast<size_t>(i)]);
    }
    repaint();
}
int FiveOctaveKeyboard::getNoteAt(juce::Point<float> pos) const {
    auto area = getLocalBounds().toFloat();
    if (!area.contains(pos) || area.getWidth() <= 0.0f || area.getHeight() <= 0.0f) return -1;
    const int whiteKeyCount = juce::jmax(1, numWhiteKeys);
    const float whiteWidth = area.getWidth() / whiteKeyCount, blackWidth = whiteWidth * 0.58f, blackHeight = area.getHeight() * 0.62f;
    static constexpr bool hasBlackAfterWhite[7] = { true, true, false, true, true, true, false };
    static constexpr int whiteSemitones[7] = { 0, 2, 4, 5, 7, 9, 11 };
    const int column = juce::jlimit(0, whiteKeyCount - 1, static_cast<int>(pos.x / whiteWidth));
    for (int cand = juce::jmax(0, column - 1); cand <= juce::jmin(whiteKeyCount - 2, column); ++cand) {
        const int pc = cand % 7;
        if (!hasBlackAfterWhite[pc]) continue;
        const float keyStart = (cand + 1.0f) * whiteWidth - blackWidth * 0.5f;
        if (juce::Rectangle<float>(keyStart, 0.0f, blackWidth, blackHeight).contains(pos)) {
            const int blackOffset = pc == 0 ? 1 : pc == 1 ? 3 : pc == 3 ? 6 : pc == 4 ? 8 : 10;
            return juce::jlimit(21, 108, firstNote + (cand / 7) * 12 + blackOffset);
        }
    }
    return juce::jlimit(21, 108, firstNote + (column / 7) * 12 + whiteSemitones[column % 7]);
}
void FiveOctaveKeyboard::updateHeldNote(int newNote) {
    if (newNote == heldNote) return;
    if (heldNote >= 0 && callback) callback(heldNote, false);
    heldNote = newNote;
    if (heldNote >= 0 && callback) callback(heldNote, true);
    repaint();
}
void FiveOctaveKeyboard::paint(juce::Graphics& g) {
    auto area = getLocalBounds().toFloat();
    const auto& palette = themePalette();
    const bool custom3d = gArrangerSkin >= 2;
    g.setColour(custom3d ? juce::Colour(0xff080a0d) : palette.wheelInset);
    g.fillRoundedRectangle(area, 5.0f);
    const int whiteKeyCount = juce::jmax(1, numWhiteKeys);
    const float whiteWidth = area.getWidth() / whiteKeyCount;
    const float blackWidth = whiteWidth * (custom3d ? 0.60f : 0.58f);
    const float blackHeight = area.getHeight() * (custom3d ? 0.63f : 0.62f);
    const float feltH = custom3d ? juce::jmax(3.5f, area.getHeight() * 0.032f) : 0.0f;
    static constexpr int whiteSemitones[7] = { 0, 2, 4, 5, 7, 9, 11 };
    static constexpr bool hasBlackAfterWhite[7] = { true, true, false, true, true, true, false };

    for (int i = 0; i < whiteKeyCount; ++i) {
        const int note = juce::jlimit(21, 108, firstNote + (i / 7) * 12 + whiteSemitones[i % 7]);
        juce::Rectangle<float> key(i * whiteWidth, feltH, whiteWidth, area.getHeight() - feltH);
        const bool pressed = livePressedNotes[static_cast<size_t>(juce::jlimit(0, 127, note))] || note == heldNote;
        if (custom3d) {
            const auto face = key.reduced(0.55f, 0.0f);
            if (pressed) {
                const juce::Colour pTop = (gArrangerSkin == 2) ? juce::Colour(0xff1b5c78)
                                        : (gArrangerSkin == 3) ? juce::Colour(0xffd99535)
                                        : juce::Colour(0xffd45646);
                const juce::Colour pBot = pTop.brighter(0.35f);
                juce::ColourGradient pg(pTop, face.getX(), face.getY(),
                                        pBot, face.getX(), face.getBottom(), false);
                g.setGradientFill(pg);
                g.fillRoundedRectangle(face, 2.0f);
            } else {
                const juce::Colour wTop = (gArrangerSkin == 2) ? juce::Colour(0xff78818c)
                                        : (gArrangerSkin == 3) ? juce::Colour(0xffcabfa8)
                                        : juce::Colour(0xffc9cfd6);
                const juce::Colour wMid = (gArrangerSkin == 2) ? juce::Colour(0xffc5cbd3)
                                        : (gArrangerSkin == 3) ? juce::Colour(0xfff4eddd)
                                        : juce::Colour(0xfff6f8fa);
                const juce::Colour wBot = (gArrangerSkin == 2) ? juce::Colour(0xff9aa3ae)
                                        : (gArrangerSkin == 3) ? juce::Colour(0xffdfd3bb)
                                        : juce::Colour(0xffe1e6ec);
                juce::ColourGradient wg(wTop, face.getX(), face.getY(),
                                        wBot, face.getX(), face.getBottom(), false);
                wg.addColour(0.10, wMid.darker(0.10f));
                wg.addColour(0.86, wMid);
                wg.addColour(0.93, wBot.darker(0.18f));
                g.setGradientFill(wg);
                g.fillRoundedRectangle(face, 2.0f);
                // Crisp subtle specular edge & bottom front lip shadow
                g.setColour(juce::Colours::white.withAlpha(0.38f));
                g.drawVerticalLine(juce::roundToInt(face.getX() + 0.8f), face.getY() + 2.0f, face.getBottom() - 4.0f);
                g.setColour(juce::Colours::black.withAlpha(0.28f));
                g.fillRect(face.getX(), face.getBottom() - 3.0f, face.getWidth(), 3.0f);
            }
            g.setColour(juce::Colours::black.withAlpha(0.55f));
            g.drawRect(key, 0.7f);
        } else {
            g.setColour(pressed ? juce::Colour(0xffffb35c) : juce::Colour(0xfff0f0eb));
            g.fillRect(key.reduced(0.5f, 0.0f));
            if (!pressed) {
                g.setColour(juce::Colour(0xffaab4bf).withAlpha(0.65f));
                g.drawRect(key.reduced(1.0f, 0.5f), 1.0f);
            }
            g.setColour(juce::Colour(0xff55585d));
            g.drawRect(key, 0.7f);
        }
        if (i % 7 == 0) {
            g.setColour(custom3d
                ? (gArrangerSkin == 2 ? juce::Colour(0xff2c3644) : juce::Colour(0xff5a5042))
                : juce::Colour(0xff64748b));
            g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
            g.drawText("C" + juce::String((note / 12) - 1),
                       key.toNearestInt().withHeight(13).withY(getHeight() - 17),
                       juce::Justification::centred);
        }
    }

    // Soft cast shadows beneath black keys onto white keys (skins 2..4)
    if (custom3d) {
        for (int i = 0; i < whiteKeyCount; ++i) {
            if (!hasBlackAfterWhite[i % 7]) continue;
            const float x = (i + 1.0f) * whiteWidth - blackWidth * 0.5f;
            g.setColour(juce::Colours::black.withAlpha(0.32f));
            g.fillRoundedRectangle(x + 2.2f, feltH, blackWidth + 1.5f, blackHeight + 3.5f, 2.5f);
        }
    }

    for (int i = 0; i < whiteKeyCount; ++i) {
        const int pc = i % 7;
        if (!hasBlackAfterWhite[pc]) continue;
        const int note = juce::jlimit(21, 108, firstNote + (i / 7) * 12 + (pc == 0 ? 1 : pc == 1 ? 3 : pc == 3 ? 6 : pc == 4 ? 8 : 10));
        const float x = (i + 1.0f) * whiteWidth - blackWidth * 0.5f;
        juce::Rectangle<float> key(x, feltH, blackWidth, blackHeight);
        const bool pressed = livePressedNotes[static_cast<size_t>(juce::jlimit(0, 127, note))] || note == heldNote;
        if (custom3d) {
            if (pressed) {
                g.setColour(skinAccent());
                g.fillRoundedRectangle(key, 2.0f);
                g.setColour(skinAccent().brighter(0.45f));
                g.fillRoundedRectangle(key.reduced(1.5f, 1.5f).withHeight(key.getHeight() * 0.80f), 1.5f);
            } else {
                // Glossy sculpted ebony key body
                juce::ColourGradient bg(juce::Colour(0xff0b0d11), key.getX(), key.getY(),
                                        juce::Colour(0xff232830), key.getX(), key.getBottom(), false);
                bg.addColour(0.76, juce::Colour(0xff101318));
                bg.addColour(0.88, juce::Colour(0xff38404c));
                g.setGradientFill(bg);
                g.fillRoundedRectangle(key, 2.2f);
                // Top glossy plane highlight + sloped front bevel
                const auto topFace = key.reduced(1.6f, 1.0f).withTrimmedBottom(key.getHeight() * 0.14f);
                juce::ColourGradient gloss(juce::Colour(0xff1f242c), topFace.getX(), topFace.getY(),
                                           juce::Colour(0xff343c48), topFace.getX(), topFace.getBottom(), false);
                g.setGradientFill(gloss);
                g.fillRoundedRectangle(topFace, 1.4f);
                g.setColour(juce::Colours::white.withAlpha(0.26f));
                g.fillRect(topFace.getX() + 0.5f, topFace.getBottom() - 1.2f, topFace.getWidth() - 1.0f, 1.2f);
                g.setColour(juce::Colours::black.withAlpha(0.85f));
                g.drawRoundedRectangle(key, 2.2f, 0.9f);
            }
        } else {
            g.setColour(pressed ? skinAccent() : juce::Colour(0xff17191d));
            g.fillRoundedRectangle(key, 2.0f);
            if (!pressed) {
                g.setColour(juce::Colour(0xff56616d));
                g.drawRoundedRectangle(key, 1.8f, 1.0f);
            }
        }
    }

    // Velvet keybed felt rail across the top edge (flagship synthesizer detail)
    if (custom3d) {
        const juce::Colour feltCol = (gArrangerSkin == 4) ? juce::Colour(0xff2c323a) : juce::Colour(0xff72131c);
        g.setColour(feltCol);
        g.fillRect(area.getX(), area.getY(), area.getWidth(), feltH);
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.fillRect(area.getX(), feltH - 1.0f, area.getWidth(), 1.8f);
    }
}
void FiveOctaveKeyboard::mouseDown(const juce::MouseEvent& e) { updateHeldNote(getNoteAt(e.position)); }
void FiveOctaveKeyboard::mouseDrag(const juce::MouseEvent& e) { updateHeldNote(getNoteAt(e.position)); }
void FiveOctaveKeyboard::mouseUp(const juce::MouseEvent&) { updateHeldNote(-1); }
void FiveOctaveKeyboard::mouseExit(const juce::MouseEvent&) { updateHeldNote(-1); }


namespace {
class StyleEditorWindow final : public juce::DocumentWindow {
public:
    StyleEditorWindow(GalaxyHunterOneProcessor& processor, int initialChannel, int initialSection, std::function<void()> onChanged)
        : juce::DocumentWindow("STYLE EDITOR / RECORDER", juce::Colour(0xff111820),
                               juce::DocumentWindow::allButtons), proc(processor) {
        setUsingNativeTitleBar(false);
        setResizable(true, true);
        setResizeLimits(1020, 820, 2200, 1600);
        setContentOwned(new Content(proc, initialChannel, initialSection, std::move(onChanged)), true);
        pinButton.setClickingTogglesState(true);
        pinButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1e293b));
        pinButton.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff0284c7));
        pinButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffcbd5e1));
        pinButton.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        pinButton.onClick = [this]() { setPinned(pinButton.getToggleState()); };
        addAndMakeVisible(pinButton);
        setPinned(true);
        centreWithSize(1240, 920);
        setVisible(true);
        toFront(true);
    }
    void closeButtonPressed() override { setVisible(false); }
    void resized() override {
        juce::DocumentWindow::resized();
        const int titleHeight = getTitleBarHeight();
        if (titleHeight > 0)
            pinButton.setBounds(getWidth() - 92, 3, 82, juce::jmax(18, titleHeight - 6));
    }

private:
    void setPinned(bool pinned) {
        pinnedState = pinned;
        pinButton.setToggleState(pinned, juce::dontSendNotification);
        pinButton.setButtonText(pinned ? "PINNED" : "PIN");
        setAlwaysOnTop(pinned);
        if (pinned)
            toFront(false);
    }
    bool pinnedState = true;
    juce::TextButton pinButton{"PIN"};
    class Content final : public juce::Component, private juce::Timer, public juce::KeyListener {
    class PianoRoll final : public juce::Component {
    public:
        enum class Tool { Pencil, Eraser, Select };
        using EventsProvider = std::function<std::vector<StyleEvent>*()>;
        using ChannelProvider = std::function<int()>;
        using SelectionCallback = std::function<void(int)>;
        using ChangeCallback = std::function<void()>;
        using PreviewCallback = std::function<void(int, bool)>;

        void setCallbacks(EventsProvider e, ChannelProvider c, SelectionCallback s,
                          ChangeCallback ch, PreviewCallback preview) {
            getEvents = std::move(e); getChannel = std::move(c);
            onSelection = std::move(s); onChanged = std::move(ch);
            onPreviewNote = std::move(preview);
            setWantsKeyboardFocus(true);
        }
        void setSectionBars(int bars) {
            sectionBars = juce::jlimit(1, 255, bars);
            sectionBeats = sectionBars * beatsPerBar;
            updateCanvasSize(); repaint();
        }
        void setTimeSignature(int numerator, int denominator) {
            beatsPerBar = juce::jlimit(1, 16, numerator) * 4.0
                / static_cast<double>(juce::jlimit(1, 16, denominator));
            sectionBeats = sectionBars * beatsPerBar;
            updateCanvasSize(); repaint();
        }
        void setSectionBarsAndSignature(int bars, int numerator, int denominator) {
            sectionBars = juce::jlimit(1, 255, bars);
            setTimeSignature(numerator, denominator);
        }
        void setSnapInterval(double interval) {
            snapInterval = interval > 0.0 ? juce::jlimit(1.0 / 96.0, 4.0, interval) : 0.0;
            repaint();
        }
        void setAvailableWidth(int width) {
            availableWidth = juce::jmax(0, width); updateCanvasSize();
        }
        void zoomInX() { zoomX = juce::jmin(4.0, zoomX * 1.2); updateCanvasSize(); }
        void zoomOutX() { zoomX = juce::jmax(0.5, zoomX / 1.2); updateCanvasSize(); }
        void zoomInY() { zoomY = juce::jmin(2.5, zoomY * 1.2); updateCanvasSize(); }
        void zoomOutY() { zoomY = juce::jmax(0.65, zoomY / 1.2); updateCanvasSize(); }
        int getBeatWidth() const noexcept { return beatWidth; }
        int getRowHeight() const noexcept { return rowHeight; }
        int getKeyWidth() const noexcept { return keyWidth; }
        void setTool(Tool nextTool) {
            tool = nextTool;
            if (tool == Tool::Pencil) setMouseCursor(juce::MouseCursor::CrosshairCursor);
            else if (tool == Tool::Eraser) setMouseCursor(juce::MouseCursor::PointingHandCursor);
            else setMouseCursor(juce::MouseCursor::NormalCursor);
            repaint();
        }
        void setSelectedEvent(int i) {
            selectedEvent = i;
            selectedEvents.clear();
            if (i >= 0) selectedEvents.insert(i);
            repaint();
        }
        const std::set<int>& getSelectedEvents() const noexcept { return selectedEvents; }
        void refresh() { repaint(); }

        void updateCanvasSize() {
            const int fittedBeatWidth = availableWidth > keyWidth + 2
                ? juce::jmax(12, juce::roundToInt((availableWidth - keyWidth - 2)
                    / juce::jmax(1.0, sectionBeats))) : 42;
            beatWidth = juce::jlimit(8, 240, juce::roundToInt(fittedBeatWidth * zoomX));
            rowHeight = juce::jlimit(7, 30, juce::roundToInt(12.0 * zoomY));
            setSize(juce::jmax(keyWidth + juce::roundToInt(sectionBeats * beatWidth) + 2, availableWidth),
                    headerHeight + 128 * rowHeight + 2);
            repaint();
        }

        void paint(juce::Graphics& g) override {
            g.fillAll(juce::Colour(0xff0b1118));
            g.setColour(juce::Colour(0xff1a2734));
            g.fillRect(0, 0, getWidth(), headerHeight);
            g.setColour(juce::Colour(0xffd5e5f4));
            g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
            g.drawText("PIANO KEYS", 3, 2, keyWidth - 6, headerHeight - 4, juce::Justification::centred);

            for (int n = 127; n >= 0; --n) {
                const int y = headerHeight + (127 - n) * rowHeight;
                const int pc = n % 12;
                const bool black = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
                g.setColour(black ? juce::Colour(0xff111a23) : juce::Colour(0xff17232e));
                g.fillRect(keyWidth, y, getWidth() - keyWidth, rowHeight);
                g.setColour(juce::Colour(0xff263746));
                g.drawHorizontalLine(y + rowHeight - 1, (float)keyWidth, (float)getWidth());
                g.setColour(black ? juce::Colour(0xff101820) : juce::Colour(0xff202d39));
                g.fillRect(0, y, keyWidth - 1, rowHeight);
                {
                    static const char* names[12] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
                    g.setColour(black ? juce::Colour(0xffaebdcb) : juce::Colour(0xffd5e2ee));
                    const float labelFont = juce::jlimit(6.0f, 8.5f, static_cast<float>(rowHeight) * 0.68f);
                    g.setFont(juce::Font(juce::FontOptions(labelFont).withStyle(pc == 0 ? "Bold" : "Regular")));
                    g.drawText(juce::String(names[pc]) + juce::String(n / 12 - 1), 5, y, keyWidth - 9,
                               rowHeight, juce::Justification::centredLeft);
                }
            }

            const double visibleBeats = static_cast<double>(getWidth() - keyWidth) / beatWidth;
            const double gridStep = snapInterval > 0.0 ? snapInterval : 0.25;
            for (double beat = 0.0; beat <= visibleBeats + 1.0e-6; beat += gridStep) {
                const int x = keyWidth + juce::roundToInt(beat * beatWidth);
                g.setColour(juce::Colour(0xff243441));
                g.drawVerticalLine(x, 0.0f, static_cast<float>(getHeight()));
            }
            for (int beat = 0; beat <= juce::roundToInt(std::ceil(visibleBeats)); ++beat) {
                const int x = keyWidth + beat * beatWidth;
                g.setColour(juce::Colour(0xff344553));
                g.drawVerticalLine(x, 0.0f, static_cast<float>(getHeight()));
            }
            const int visibleBars = juce::jmax(0, static_cast<int>(std::floor(visibleBeats / beatsPerBar)));
            for (int bar = 0; bar <= visibleBars; ++bar) {
                const double barBeat = bar * beatsPerBar;
                const int x = keyWidth + juce::roundToInt(barBeat * beatWidth);
                g.setColour(juce::Colour(0xff607487));
                g.drawVerticalLine(x, 0.0f, static_cast<float>(getHeight()));
                g.setColour(juce::Colour(0xffd5e5f4));
                g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
                g.drawText("BAR " + juce::String(bar + 1), x + 4, 2,
                    juce::jmax(20, juce::roundToInt(beatsPerBar * beatWidth) - 8),
                    headerHeight - 4, juce::Justification::centredLeft);
            }

            auto* events = getEvents ? getEvents() : nullptr;
            const int channel = getChannel ? getChannel() : 1;
            if (events == nullptr) return;
            for (size_t i = 0; i < events->size(); ++i) {
                const auto& event = (*events)[i];
                if (event.midiChannel != channel) continue;
                const float x = keyWidth + (float)event.beatOffset * beatWidth;
                const float y = (float)(headerHeight + (127 - event.noteNumber) * rowHeight + 1);
                const float width = juce::jmax(5.0f, (float)event.durationBeats * beatWidth - 2.0f);
                const juce::Rectangle<float> note(x, y, width, rowHeight - 2.0f);
                const bool selected = selectedEvents.find(static_cast<int>(i)) != selectedEvents.end();
                g.setColour(selected ? juce::Colour(0xffffc36a) : juce::Colour(0xff28a9d8));
                g.fillRoundedRectangle(note, 2.0f);
                g.setColour(selected ? juce::Colour(0xffffedc2) : juce::Colour(0xff8bdcff));
                g.drawRoundedRectangle(note, 2.0f, selected ? 1.5f : 0.8f);
            }

            if (lassoSelecting && !lassoRect.isEmpty()) {
                g.setColour(juce::Colour(0xff38bdf8).withAlpha(0.16f));
                g.fillRect(lassoRect);
                g.setColour(juce::Colour(0xff7dd3fc));
                g.drawRect(lassoRect, 1.0f);
            }

            if (hoveredEvent >= 0 && tool == Tool::Select) {
                const auto* events = getEvents ? getEvents() : nullptr;
                if (events != nullptr && hoveredEvent < (int)events->size()) {
                    const auto& event = (*events)[(size_t)hoveredEvent];
                    const float x = keyWidth + (float)event.beatOffset * beatWidth;
                    const float y = (float)(headerHeight + (127 - event.noteNumber) * rowHeight + 1);
                    const float width = juce::jmax(5.0f, (float)event.durationBeats * beatWidth - 2.0f);
                    const float edgeX = x + width;
                    g.setColour(juce::Colour(0xffffe0a6).withAlpha(0.9f));
                    g.drawVerticalLine((int)edgeX, y, y + rowHeight - 2.0f);
                }
            }
        }

        void mouseMove(const juce::MouseEvent& e) override {
            bool onResizeEdge = false;
            hoveredEvent = findNoteAt(e.position, &onResizeEdge);
            if (tool == Tool::Select && hoveredEvent >= 0)
                setMouseCursor(onResizeEdge ? juce::MouseCursor::LeftRightResizeCursor
                                            : juce::MouseCursor::UpDownLeftRightResizeCursor);
            else if (tool == Tool::Pencil)
                setMouseCursor(juce::MouseCursor::CrosshairCursor);
            else if (tool == Tool::Eraser)
                setMouseCursor(juce::MouseCursor::PointingHandCursor);
            else
                setMouseCursor(juce::MouseCursor::NormalCursor);
            repaint();
        }

        void mouseExit(const juce::MouseEvent&) override {
            if (previewedNote >= 0 && onPreviewNote) {
                onPreviewNote(previewedNote, false);
                previewedNote = -1;
            }
            hoveredEvent = -1;
            if (tool == Tool::Pencil) setMouseCursor(juce::MouseCursor::CrosshairCursor);
            else if (tool == Tool::Eraser) setMouseCursor(juce::MouseCursor::PointingHandCursor);
            else setMouseCursor(juce::MouseCursor::NormalCursor);
            repaint();
        }

        void mouseDown(const juce::MouseEvent& e) override {
            if (previewedNote >= 0 && onPreviewNote) {
                onPreviewNote(previewedNote, false);
                previewedNote = -1;
            }
            if (e.x >= 0 && e.x < keyWidth && e.y >= headerHeight
                && e.y < headerHeight + 128 * rowHeight) {
                previewedNote = juce::jlimit(0, 127,
                    127 - static_cast<int>((e.y - headerHeight) / rowHeight));
                if (onPreviewNote) onPreviewNote(previewedNote, true);
                return;
            }
            auto* events = getEvents ? getEvents() : nullptr;
            if (events == nullptr || e.x < keyWidth || e.y < headerHeight || sectionBeats < 1) return;
            const int channel = getChannel ? getChannel() : 1;
            bool onResizeEdge = false;
            const int hit = findNoteAt(e.position, &onResizeEdge);

            grabKeyboardFocus();
            if (hit >= 0 && (e.mods.isCtrlDown() || e.mods.isCommandDown())) {
                StyleEvent duplicate = (*events)[static_cast<size_t>(hit)];
                events->push_back(duplicate);
                selectedEvent = static_cast<int>(events->size()) - 1;
                selectedEvents.clear(); selectedEvents.insert(selectedEvent);
                dragging = true; dragChanged = true; ctrlDuplicating = true;
                dragMode = DragMode::Move;
                dragStart = e.position; originalEvent = duplicate;
                dragOriginalEvents.clear(); dragOriginalEvents.emplace_back(selectedEvent, duplicate);
                if (onSelection) onSelection(selectedEvent);
                repaint(); return;
            }
            if (tool == Tool::Pencil) {
                StyleEvent added;
                added.midiChannel = channel;
                added.trackIndex = channel - 1;
                added.noteNumber = juce::jlimit(0, 127, 127 - (int)((e.y - headerHeight) / rowHeight));
                added.velocity = 90;
                added.beatOffset = snapBeat(juce::jlimit(0.0, juce::jmax(0.0, (double)sectionBeats - 0.25),
                    ((double)e.x - keyWidth) / beatWidth));
                added.durationBeats = juce::jmin(0.5, juce::jmax(0.0625, (double)sectionBeats - added.beatOffset));
                events->push_back(added);
                selectedEvent = (int)events->size() - 1;
                selectedEvents.clear();
                selectedEvents.insert(selectedEvent);
                if (onSelection) onSelection(selectedEvent);
                if (onChanged) onChanged();
                repaint();
                return;
            }

            if (tool == Tool::Eraser) {
                if (hit >= 0) {
                    events->erase(events->begin() + hit);
                    selectedEvent = -1;
                    selectedEvents.clear();
                    hoveredEvent = -1;
                    if (onSelection) onSelection(-1);
                    if (onChanged) onChanged();
                    repaint();
                }
                return;
            }

            if (hit < 0) {
                selectedEvents.clear();
                selectedEvent = -1;
                lassoSelecting = true;
                lassoStart = e.position;
                lassoRect = {};
                if (onSelection) onSelection(-1);
                repaint();
                return;
            }
            if (selectedEvents.find(hit) == selectedEvents.end()) {
                selectedEvents.clear();
                selectedEvents.insert(hit);
            }
            selectedEvent = hit;
            // Keep the full lasso selection when resizing from the edge of a selected note.
            dragging = true;
            dragMode = onResizeEdge ? DragMode::Resize : DragMode::Move;
            dragStart = e.position;
            originalEvent = (*events)[static_cast<size_t>(selectedEvent)];
            dragOriginalEvents.clear();
            for (const int index : selectedEvents) {
                if (index >= 0 && index < static_cast<int>(events->size())
                    && (*events)[static_cast<size_t>(index)].midiChannel == channel)
                    dragOriginalEvents.emplace_back(index, (*events)[static_cast<size_t>(index)]);
            }
            if (onSelection) onSelection(selectedEvent);
            repaint();
        }

        void mouseDrag(const juce::MouseEvent& e) override {
            auto* events = getEvents ? getEvents() : nullptr;
            if ((tool != Tool::Select && !ctrlDuplicating) || events == nullptr) return;
            if (lassoSelecting) {
                const float left = juce::jmin(lassoStart.x, e.position.x);
                const float top = juce::jmin(lassoStart.y, e.position.y);
                lassoRect = { left, top, std::abs(e.position.x - lassoStart.x),
                              std::abs(e.position.y - lassoStart.y) };
                selectedEvents.clear();
                const int channel = getChannel ? getChannel() : 1;
                for (int i = 0; i < static_cast<int>(events->size()); ++i) {
                    const auto& candidate = (*events)[static_cast<size_t>(i)];
                    if (candidate.midiChannel != channel) continue;
                    const float nx = keyWidth + static_cast<float>(candidate.beatOffset) * beatWidth;
                    const float ny = static_cast<float>(headerHeight + (127 - candidate.noteNumber) * rowHeight + 1);
                    const float nw = juce::jmax(5.0f, static_cast<float>(candidate.durationBeats) * beatWidth - 2.0f);
                    if (lassoRect.intersects(juce::Rectangle<float>(nx, ny, nw, static_cast<float>(rowHeight - 2))))
                        selectedEvents.insert(i);
                }
                selectedEvent = selectedEvents.empty() ? -1 : *selectedEvents.begin();
                if (onSelection) onSelection(selectedEvent);
                repaint();
                return;
            }
            if (!dragging || selectedEvent < 0 || selectedEvent >= static_cast<int>(events->size())) return;
            const double beatDelta = (e.position.x - dragStart.x) / static_cast<double>(beatWidth);
            const int noteDelta = juce::roundToInt((dragStart.y - e.position.y) / static_cast<float>(rowHeight));
            if (dragMode == DragMode::Resize) {
                const double anchorLength = juce::jmax(0.0625, originalEvent.durationBeats);
                const double resizedAnchor = juce::jmax(0.0625,
                    snapBeat(originalEvent.durationBeats + beatDelta));
                const double lengthScale = resizedAnchor / anchorLength;
                for (const auto& original : dragOriginalEvents) {
                    auto& event = (*events)[static_cast<size_t>(original.first)];
                    event.beatOffset = original.second.beatOffset;
                    const double maxLength = juce::jmax(0.0625,
                        static_cast<double>(sectionBeats) - event.beatOffset);
                    event.durationBeats = juce::jlimit(0.0625, maxLength,
                        snapBeat(original.second.durationBeats * lengthScale));
                }
            } else {
                for (const auto& original : dragOriginalEvents) {
                    auto& event = (*events)[static_cast<size_t>(original.first)];
                    event.durationBeats = original.second.durationBeats;
                    event.beatOffset = juce::jlimit(0.0,
                        juce::jmax(0.0, static_cast<double>(sectionBeats) - event.durationBeats),
                        snapBeat(original.second.beatOffset + beatDelta));
                    event.noteNumber = juce::jlimit(0, 127, original.second.noteNumber + noteDelta);
                }
            }
            dragChanged = true;
            repaint();
        }

        void mouseUp(const juce::MouseEvent& e) override {
            if (previewedNote >= 0 && onPreviewNote) {
                onPreviewNote(previewedNote, false);
                previewedNote = -1;
            }
            const bool commitDrag = dragging && dragChanged;
            dragging = false;
            dragChanged = false;
            ctrlDuplicating = false;
            lassoSelecting = false;
            lassoRect = {};
            dragOriginalEvents.clear();
            if (commitDrag && onChanged) onChanged();
            mouseMove(e);
        }

    private:
        enum class DragMode { Move, Resize };
        static constexpr int keyWidth = 58, headerHeight = 26;
        int rowHeight = 12;
        double zoomX = 1.0, zoomY = 1.0;
        double snapBeat(double beat) const {
            return snapInterval > 0.0 ? std::round(beat / snapInterval) * snapInterval : beat;
        }

        int findNoteAt(juce::Point<float> point, bool* onResizeEdge = nullptr) const {
            if (onResizeEdge != nullptr) *onResizeEdge = false;
            if (point.x < keyWidth || point.y < headerHeight) return -1;
            auto* events = getEvents ? getEvents() : nullptr;
            if (events == nullptr) return -1;
            const int channel = getChannel ? getChannel() : 1;
            const int noteNumber = juce::jlimit(0, 127, 127 - (int)((point.y - headerHeight) / rowHeight));
            for (int i = (int)events->size() - 1; i >= 0; --i) {
                const auto& event = (*events)[(size_t)i];
                if (event.midiChannel != channel || event.noteNumber != noteNumber) continue;
                const float left = keyWidth + (float)event.beatOffset * beatWidth;
                const float right = left + (float)event.durationBeats * beatWidth;
                if (point.x >= left - 2.0f && point.x <= right + 2.0f) {
                    if (onResizeEdge != nullptr) *onResizeEdge = point.x >= right - 7.0f;
                    return i;
                }
            }
            return -1;
        }

        EventsProvider getEvents;
        ChannelProvider getChannel;
        SelectionCallback onSelection;
        ChangeCallback onChanged;
        PreviewCallback onPreviewNote;
        int previewedNote = -1;
        int selectedEvent = -1;
        int hoveredEvent = -1;
        std::set<int> selectedEvents;
        bool lassoSelecting = false;
        juce::Point<float> lassoStart;
        juce::Rectangle<float> lassoRect;
        std::vector<std::pair<int, StyleEvent>> dragOriginalEvents;
        double sectionBeats = 4.0;
        int sectionBars = 1;
        double beatsPerBar = 4.0;
        double snapInterval = 0.25;
        int beatWidth = 42;
        int availableWidth = 0;
        Tool tool = Tool::Select;
        DragMode dragMode = DragMode::Move;
        bool dragging = false;
        bool dragChanged = false;
        bool ctrlDuplicating = false;
        juce::Point<float> dragStart;
        StyleEvent originalEvent;
    };

    class VelocityRoll final : public juce::Component {
    public:
        using EventsProvider = std::function<std::vector<StyleEvent>*()>;
        using ChannelProvider = std::function<int()>;
        using SelectionProvider = std::function<std::set<int>()>;

        VelocityRoll() {
            setMouseCursor(juce::MouseCursor::CrosshairCursor);
        }

        void setCallbacks(EventsProvider events, ChannelProvider channel, SelectionProvider selection,
                          std::function<void()> changed) {
            getEvents = std::move(events);
            getChannel = std::move(channel);
            getSelection = std::move(selection);
            onChanged = std::move(changed);
        }

        void setMetrics(int keyWidthValue, int beatWidthValue) {
            keyWidth = keyWidthValue;
            beatWidth = juce::jmax(1, beatWidthValue);
            repaint();
        }

        void paint(juce::Graphics& g) override {
            g.fillAll(juce::Colour(0xff101923));
            g.setColour(juce::Colour(0xff263746));
            g.drawRect(getLocalBounds(), 1);

            g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
            g.setColour(juce::Colour(0xff9fb4c7));
            g.drawText("VELOCITY", 4, 2, keyWidth - 8, 14, juce::Justification::centred);

            auto* events = getEvents ? getEvents() : nullptr;
            if (events == nullptr)
                return;

            const int channel = getChannel ? getChannel() : 1;
            const auto selected = getSelection ? getSelection() : std::set<int>{};
            const float baseY = static_cast<float>(getHeight() - 7);
            const float usableHeight = static_cast<float>(juce::jmax(12, getHeight() - 25));

            // Velocity ruler: values increase upwards, matching the MIDI velocity range.
            g.setFont(juce::Font(juce::FontOptions(8.0f)));
            for (const int value : {1, 32, 64, 96, 127}) {
                const float y = baseY - usableHeight * static_cast<float>(value) / 127.0f;
                g.setColour(juce::Colour(0xff536879).withAlpha(0.65f));
                g.drawHorizontalLine(juce::roundToInt(y), static_cast<float>(keyWidth),
                                     static_cast<float>(getWidth()));
                g.setColour(juce::Colour(0xff9fb4c7));
                g.drawText(juce::String(value), 2, juce::roundToInt(y) - 6,
                           juce::jmax(24, keyWidth - 8), 12, juce::Justification::centredRight);
            }

            constexpr float barW = 7.0f;
            for (int i = 0; i < static_cast<int>(events->size()); ++i) {
                const auto& event = (*events)[static_cast<size_t>(i)];
                if (event.midiChannel != channel)
                    continue;

                const float x = static_cast<float>(keyWidth)
                              + static_cast<float>(event.beatOffset) * beatWidth
                              - barW * 0.5f;
                const float barH = usableHeight
                    * static_cast<float>(juce::jlimit(1, 127, event.velocity)) / 127.0f;
                const bool isSelected = selected.find(i) != selected.end();

                g.setColour(isSelected ? juce::Colour(0xffffc45c)
                                       : juce::Colour(0xff34d399).withAlpha(0.88f));
                g.fillRoundedRectangle(x, baseY - barH, barW, barH, 1.5f);
                g.setColour(isSelected ? juce::Colour(0xffffe0a3)
                                       : juce::Colour(0xffa7f3d0));
                g.drawLine(x + barW * 0.5f, baseY - barH,
                           x + barW * 0.5f, baseY, 0.8f);
            }
        }

        void mouseDown(const juce::MouseEvent& e) override {
            gestureChanged = false;
            activeEventIndex = findEventAt(e.position);
            editActiveEvent(e.position);
        }

        void mouseDrag(const juce::MouseEvent& e) override {
            editActiveEvent(e.position);
        }

        void mouseUp(const juce::MouseEvent&) override {
            if (gestureChanged && onChanged)
                onChanged();
            gestureChanged = false;
            activeEventIndex = -1;
        }

    private:
        int findEventAt(juce::Point<float> point) const {
            auto* events = getEvents ? getEvents() : nullptr;
            if (events == nullptr)
                return -1;

            const int channel = getChannel ? getChannel() : 1;
            const auto selected = getSelection ? getSelection() : std::set<int>{};
            const float baseY = static_cast<float>(getHeight() - 7);
            const float usableHeight = static_cast<float>(juce::jmax(12, getHeight() - 25));
            constexpr float barW = 7.0f;

            int best = -1;
            float bestDistance = std::numeric_limits<float>::max();
            // First hit-test the actual bar. This distinguishes nearby notes and prefers
            // the currently selected note when bars occupy the same horizontal position.
            for (int i = 0; i < static_cast<int>(events->size()); ++i) {
                const auto& event = (*events)[static_cast<size_t>(i)];
                if (event.midiChannel != channel)
                    continue;

                const float centreX = static_cast<float>(keyWidth)
                                    + static_cast<float>(event.beatOffset) * beatWidth;
                const float barH = usableHeight
                    * static_cast<float>(juce::jlimit(1, 127, event.velocity)) / 127.0f;
                const bool insideBar = std::abs(point.x - centreX) <= barW * 0.5f
                                    && point.y >= baseY - barH && point.y <= baseY;
                if (!insideBar)
                    continue;

                const float distance = std::abs(point.x - centreX);
                const bool candidateSelected = selected.find(i) != selected.end();
                const bool bestSelected = best >= 0 && selected.find(best) != selected.end();
                if (best < 0 || (candidateSelected && !bestSelected)
                    || (candidateSelected == bestSelected && distance < bestDistance)) {
                    best = i;
                    bestDistance = distance;
                }
            }

            // If the pointer is above a short bar, choose the closest bar center,
            // but never switch the target after mouseDown during the drag.
            if (best >= 0)
                return best;

            bestDistance = 12.0f;
            for (int i = 0; i < static_cast<int>(events->size()); ++i) {
                const auto& event = (*events)[static_cast<size_t>(i)];
                if (event.midiChannel != channel)
                    continue;
                const float centreX = static_cast<float>(keyWidth)
                                    + static_cast<float>(event.beatOffset) * beatWidth;
                const float distance = std::abs(point.x - centreX);
                if (distance < bestDistance) {
                    bestDistance = distance;
                    best = i;
                }
            }
            return best;
        }

        void editActiveEvent(juce::Point<float> point) {
            auto* events = getEvents ? getEvents() : nullptr;
            if (events == nullptr || activeEventIndex < 0
                || activeEventIndex >= static_cast<int>(events->size()))
                return;

            auto& event = (*events)[static_cast<size_t>(activeEventIndex)];
            const int channel = getChannel ? getChannel() : 1;
            if (event.midiChannel != channel)
                return;

            const float usableHeight = static_cast<float>(juce::jmax(12, getHeight() - 25));
            const int velocity = juce::jlimit(1, 127, juce::roundToInt(
                (static_cast<float>(getHeight() - 7) - point.y) / usableHeight * 127.0f));

            if (event.velocity != velocity) {
                event.velocity = velocity;
                gestureChanged = true;
                repaint();
            }
        }

        EventsProvider getEvents;
        ChannelProvider getChannel;
        SelectionProvider getSelection;
        std::function<void()> onChanged;
        bool gestureChanged = false;
        int activeEventIndex = -1;
        int keyWidth = 58, beatWidth = 42;
    };
    public:
        Content(GalaxyHunterOneProcessor& p, int initialChannel, int initialSection, std::function<void()> onChanged)
            : proc(p), changed(std::move(onChanged)), lastHistoryState(p.styleParser) {
            addAndMakeVisible(sectionLabel); sectionLabel.setText("SECTION", juce::dontSendNotification);
            addAndMakeVisible(sectionBox);
            static const char* names[kStyleSectionCount] = {
                "INTRO A","INTRO B","INTRO C","MAIN A","MAIN B","MAIN C","MAIN D",
                "FILL IN AA","FILL IN BB","FILL IN CC","FILL IN DD",
                "ENDING A","ENDING B","ENDING C","ENDING D","BREAK"
            };
            for (int i = 0; i < kStyleSectionCount; ++i) sectionBox.addItem(names[i], i + 1);
            sectionBox.setSelectedId(juce::jlimit(1, kStyleSectionCount, initialSection + 1), juce::dontSendNotification);
            sectionBox.onChange = [this]() {
                proc.stopStylePlayback();
                stopRecordButton.setToggleState(false, juce::dontSendNotification);
                refreshList(true); refreshSectionLength();
            };

            addAndMakeVisible(trackLabel); trackLabel.setText("MIDI TRACK / CHANNEL", juce::dontSendNotification);
            addAndMakeVisible(trackBox);
            for (int ch = 1; ch <= 16; ++ch) trackBox.addItem("CH " + juce::String(ch), ch);
            trackBox.setSelectedId(juce::jlimit(1, 16, initialChannel), juce::dontSendNotification);
            trackBox.onChange = [this]() {
                proc.stopStylePlayback();
                stopRecordButton.setToggleState(false, juce::dontSendNotification);
                refreshList(true); refreshProgram();
            };

            addAndMakeVisible(programLabel); programLabel.setText("GM PROGRAM", juce::dontSendNotification);
            addAndMakeVisible(programBox);
            for (int pnum = 0; pnum < 128; ++pnum)
                programBox.addItem(juce::String(pnum + 1).paddedLeft('0', 3) + " - " + gmProgramName(pnum), pnum + 1);
            programBox.onChange = [this]() {
                const int ch = juce::jlimit(1, 16, trackBox.getSelectedId());
                proc.styleParser.channelPrograms[static_cast<size_t>(ch - 1)] =
                    juce::jlimit(0, 127, programBox.getSelectedId() - 1);
                markChanged();
            };

            addAndMakeVisible(pianoViewport);
            pianoViewport.setViewedComponent(&pianoRoll,false);
            pianoViewport.setScrollBarsShown(true,true);
            addAndMakeVisible(velocityViewport);
            velocityViewport.setViewedComponent(&velocityRoll, false);
            velocityViewport.setScrollBarsShown(false, false);
            velocityRoll.setCallbacks(
                [this]()->std::vector<StyleEvent>*{return &proc.styleParser.sections[(size_t)selectedSection()].events;},
                [this](){return juce::jlimit(1,16,trackBox.getSelectedId());},
                [this](){return pianoRoll.getSelectedEvents();},
                [this](){markChanged();});
            velocityRoll.setMetrics(pianoRoll.getKeyWidth(), pianoRoll.getBeatWidth());
            pianoRoll.setCallbacks(
                [this]()->std::vector<StyleEvent>*{return &proc.styleParser.sections[(size_t)selectedSection()].events;},
                [this](){return juce::jlimit(1,16,trackBox.getSelectedId());},
                [this](int index){selectedEventIndex=index;loadSelectedEvent();},
                [this](){markChanged();},
                [this](int note, bool isDown) {
                    proc.queueStylePreviewNote(juce::jlimit(1, 16, trackBox.getSelectedId()), note, isDown);
                });
            pianoRoll.setSectionBarsAndSignature(1, proc.styleParser.timeSigNum, proc.styleParser.timeSigDen);
            addAndMakeVisible(pencilToolButton);
            addAndMakeVisible(eraserToolButton);
            addAndMakeVisible(selectToolButton);
            addButton(pencilToolButton, "INSERT NOTE");
            addButton(eraserToolButton, "ERASE NOTE");
            addButton(selectToolButton, "MOVE / SCALE");
            pencilToolButton.setTooltip("Insert Note — click in the Piano Roll to add a note");
            eraserToolButton.setTooltip("Erase Note — click an existing note to delete it");
            selectToolButton.setTooltip("Move / Scale — drag to move all selected notes; drag the right edge of a selected note to scale their lengths together");
            for (auto* toolButton : { &pencilToolButton, &eraserToolButton, &selectToolButton }) {
                toolButton->getProperties().set("styleEditorTool", true);
                toolButton->setClickingTogglesState(true);
                toolButton->setRadioGroupId(8101);
            }
            selectToolButton.setToggleState(true, juce::dontSendNotification);
            pianoRoll.setTool(PianoRoll::Tool::Select);
            pencilToolButton.onClick = [this]() { pianoRoll.setTool(PianoRoll::Tool::Pencil); };
            eraserToolButton.onClick = [this]() { pianoRoll.setTool(PianoRoll::Tool::Eraser); };
            selectToolButton.onClick = [this]() { pianoRoll.setTool(PianoRoll::Tool::Select); };

            for (auto* button : { &zoomXOutButton, &zoomXInButton, &zoomYOutButton, &zoomYInButton })
                addAndMakeVisible(*button);
            addButton(zoomXOutButton, "X -"); addButton(zoomXInButton, "X +");
            addButton(zoomYOutButton, "Y -"); addButton(zoomYInButton, "Y +");
            zoomXOutButton.setTooltip("Zoom Out — horizontal time axis");
            zoomXInButton.setTooltip("Zoom In — horizontal time axis");
            zoomYOutButton.setTooltip("Zoom Out — vertical note axis");
            zoomYInButton.setTooltip("Zoom In — vertical note axis");
            zoomXOutButton.onClick = [this]() {
                const int oldWidth = pianoRoll.getBeatWidth();
                const int centre = pianoViewport.getViewPositionX() + pianoViewport.getWidth() / 2;
                pianoRoll.zoomOutX();
                const int newCentre = pianoRoll.getKeyWidth() + juce::roundToInt(
                    static_cast<float>(centre - pianoRoll.getKeyWidth()) * pianoRoll.getBeatWidth()
                    / static_cast<float>(juce::jmax(1, oldWidth)));
                pianoViewport.setViewPosition(juce::jmax(0, newCentre - pianoViewport.getWidth() / 2),
                                              pianoViewport.getViewPositionY());
            };
            zoomXInButton.onClick = [this]() {
                const int oldWidth = pianoRoll.getBeatWidth();
                const int centre = pianoViewport.getViewPositionX() + pianoViewport.getWidth() / 2;
                pianoRoll.zoomInX();
                const int newCentre = pianoRoll.getKeyWidth() + juce::roundToInt(
                    static_cast<float>(centre - pianoRoll.getKeyWidth()) * pianoRoll.getBeatWidth()
                    / static_cast<float>(juce::jmax(1, oldWidth)));
                pianoViewport.setViewPosition(juce::jmax(0, newCentre - pianoViewport.getWidth() / 2),
                                              pianoViewport.getViewPositionY());
            };
            zoomYOutButton.onClick = [this]() {
                const int oldHeight = pianoRoll.getRowHeight();
                const int centre = pianoViewport.getViewPositionY() + pianoViewport.getHeight() / 2;
                pianoRoll.zoomOutY();
                const int newCentre = 26 + juce::roundToInt(static_cast<float>(centre - 26)
                    * pianoRoll.getRowHeight() / static_cast<float>(juce::jmax(1, oldHeight)));
                pianoViewport.setViewPosition(pianoViewport.getViewPositionX(),
                    juce::jmax(0, newCentre - pianoViewport.getHeight() / 2));
            };
            zoomYInButton.onClick = [this]() {
                const int oldHeight = pianoRoll.getRowHeight();
                const int centre = pianoViewport.getViewPositionY() + pianoViewport.getHeight() / 2;
                pianoRoll.zoomInY();
                const int newCentre = 26 + juce::roundToInt(static_cast<float>(centre - 26)
                    * pianoRoll.getRowHeight() / static_cast<float>(juce::jmax(1, oldHeight)));
                pianoViewport.setViewPosition(pianoViewport.getViewPositionX(),
                    juce::jmax(0, newCentre - pianoViewport.getHeight() / 2));
            };

            auto setupField = [this](juce::Label& label, juce::TextEditor& editor,
                                     const juce::String& name) {
                label.setText(name, juce::dontSendNotification);
                addAndMakeVisible(label); addAndMakeVisible(editor);
                editor.setInputRestrictions(16, "0123456789.-");
                editor.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff0d141c));
                editor.setColour(juce::TextEditor::textColourId, juce::Colours::white);
                editor.setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff344454));
                editor.onReturnKey=[this](){applyEventEdits();};
                editor.onFocusLost=[this](){applyEventEdits();};
            };
            setupField(barsLabel,barsEditor,"SECTION LENGTH (BARS)");
            barsEditor.onReturnKey=[this](){applySectionLength();markChanged();refreshPianoRollSize();};
            barsEditor.onFocusLost=[this](){applySectionLength();markChanged();refreshPianoRollSize();};
            setupField(beatLabel,beatEditor,"BEAT OFFSET");
            setupField(durationLabel, durationEditor, "NOTE LENGTH (BEATS)");
            setupField(noteLabel, noteEditor, "NOTE NUMBER (0-127)");
            setupField(velocityLabel, velocityEditor, "VELOCITY (1-127)");
            addAndMakeVisible(eventInfo);
            eventInfo.setText("Select a note to edit its timing, pitch and velocity.", juce::dontSendNotification);
            eventInfo.setColour(juce::Label::textColourId, juce::Colour(0xffa8bacb));
            eventInfo.setFont(juce::Font(juce::FontOptions(10.5f)));

            addButton(openButton, "OPEN STY");
            addButton(newButton, "NEW EMPTY");
            addButton(addSectionButton, "ADD SECTION");
            addButton(removeSectionButton, "REMOVE SECTION");
            addButton(addTrackButton, "ADD TRACK");
            addButton(removeTrackButton, "REMOVE TRACK");
            addButton(addEventButton, "ADD NOTE");
            addButton(removeEventButton, "REMOVE NOTE");
            addButton(saveButton, "SAVE AS .STY");
            addButton(undoButton, "UNDO");
            addButton(redoButton, "REDO");
            undoButton.setTooltip("Undo last Style Editor change (Ctrl+Z)");
            redoButton.setTooltip("Redo last Style Editor change (Ctrl+Y / Ctrl+Shift+Z)");
            undoButton.onClick = [this]() { grabKeyboardFocus(); undo(); };
            redoButton.onClick = [this]() { grabKeyboardFocus(); redo(); };

            addButton(recordButton, "REC");
            addButton(stopRecordButton, "START / STOP");
            addButton(recordModeButton, "OVERDUB");
            recordStartBox.addItem("START ON REC", 1);
            recordStartBox.addItem("START ON FIRST KEY", 2);
            recordStartBox.setSelectedId(1, juce::dontSendNotification);
            recordStartBox.setTooltip("Choose whether recording starts with REC or on the first MIDI key press");
            recordStartBox.onChange = [this]() {
                const bool firstKey = recordStartBox.getSelectedId() == 2;
                countInBox.setEnabled(!firstKey);
                countInBox.setTooltip(firstKey
                    ? "Count-in is bypassed in FIRST KEY mode; the first MIDI note starts the take"
                    : "Count-in before recording starts");
                grabKeyboardFocus();
            };
            recordButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff991b1b));
            recordButton.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffdc2626));
            recordButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
            recordButton.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
            recordButton.setTooltip("REC — click again to stop recording the selected Style Editor track");
            stopRecordButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff166534));
            stopRecordButton.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff15803d));
            stopRecordButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
            stopRecordButton.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
            stopRecordButton.setClickingTogglesState(true);
            stopRecordButton.setTooltip("START / STOP — play only the selected channel in this section through its hosted VSTi");
            addButton(metronomeButton, "METRONOME");
            addButton(clearTrackNotesButton, "CLEAR ALL NOTES");
            // Make the recorder and history controls actual visible child components.
            addAndMakeVisible(undoButton);
            addAndMakeVisible(redoButton);
            addAndMakeVisible(recordButton);
            addAndMakeVisible(stopRecordButton);
            addAndMakeVisible(recordModeButton);
            addAndMakeVisible(recordStartBox);
            addAndMakeVisible(metronomeButton);
            addAndMakeVisible(clearTrackNotesButton);
            addAndMakeVisible(quantizeBox);
            addAndMakeVisible(countInBox);

            // Whole-section copy controls: every destination checkbox applies to all MIDI tracks.
            addAndMakeVisible(timeSignatureLabel);
            addAndMakeVisible(gridQuantizeLabel);
            timeSignatureLabel.setText("TIME SIGNATURE", juce::dontSendNotification);
            gridQuantizeLabel.setText("GRID QUANTIZE", juce::dontSendNotification);
            for (auto* label : { &timeSignatureLabel, &gridQuantizeLabel }) {
                label->setColour(juce::Label::textColourId, juce::Colour(0xffd5e5f4));
                label->setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
            }
            addAndMakeVisible(timeSignatureBox);
            const std::pair<int, int> signatures[] = {
                {2,4},{3,4},{4,4},{5,4},{6,4},{2,2},{3,8},{5,8},{6,8},{7,8},{9,8},{12,8},{8,6},{4,16}
            };
            for (int i = 0; i < static_cast<int>(sizeof(signatures) / sizeof(signatures[0])); ++i)
                timeSignatureBox.addItem(juce::String(signatures[i].first) + "/" + juce::String(signatures[i].second), i + 1);
            refreshTimeSignatureBox();
            timeSignatureBox.setTooltip("Time signature — changes the bar length and Piano Roll grid");
            timeSignatureBox.onChange = [this]() {
                const auto value = timeSignatureBox.getText();
                const int slash = value.indexOfChar('/');
                if (slash > 0) {
                    proc.styleParser.timeSigNum = juce::jlimit(1, 16, value.substring(0, slash).getIntValue());
                    proc.styleParser.timeSigDen = juce::jlimit(1, 16, value.substring(slash + 1).getIntValue());
                    refreshPianoRollSize();
                    markChanged();
                }
            };
            addAndMakeVisible(gridQuantizeBox);
            for (int i = 0; i < 6; ++i)
                gridQuantizeBox.addItem(juce::StringArray{"1/4","1/8","1/16","1/32","1/8T","1/16T"}[i], i + 1);
            gridQuantizeBox.setSelectedId(3, juce::dontSendNotification);
            gridQuantizeBox.setTooltip("Piano Roll grid and selected-note quantize resolution");
            auto updateGridResolution = [this]() {
                static const double intervals[] = {1.0, 0.5, 0.25, 0.125, 1.0 / 3.0, 1.0 / 6.0};
                pianoRoll.setSnapInterval(intervals[juce::jlimit(0, 5, gridQuantizeBox.getSelectedId() - 1)]);
            };
            gridQuantizeBox.onChange = updateGridResolution;
            updateGridResolution();
            addAndMakeVisible(quantizeSelectedButton);
            addAndMakeVisible(quantizeLengthButton);
            addAndMakeVisible(deleteDoublesButton);
            addButton(quantizeSelectedButton, "QUANTIZE NOTES");
            addButton(quantizeLengthButton, "QUANTIZE LENGTH");
            addButton(deleteDoublesButton, "DELETE DOUBLES");
            quantizeSelectedButton.setTooltip("Snap selected note starts to the chosen grid; preserve note lengths");
            quantizeLengthButton.setTooltip("Snap selected note lengths to the chosen grid; preserve note starts");
            deleteDoublesButton.setTooltip("Remove duplicate notes from the current selection");
            auto selectedQuantizeInterval = [this]() {
                static const double intervals[] = {1.0,0.5,0.25,0.125,1.0/3.0,1.0/6.0};
                return intervals[juce::jlimit(0,5,gridQuantizeBox.getSelectedId()-1)];
            };
            quantizeSelectedButton.onClick = [this, selectedQuantizeInterval]() {
                auto& events = proc.styleParser.sections[static_cast<size_t>(selectedSection())].events;
                const auto selected = pianoRoll.getSelectedEvents();
                const int channel = juce::jlimit(1, 16, trackBox.getSelectedId());
                const double interval = selectedQuantizeInterval();
                const double maxBeat = proc.styleParser.sections[static_cast<size_t>(selectedSection())].lengthBars
                    * static_cast<double>(proc.styleParser.timeSigNum) * 4.0 / juce::jmax(1, proc.styleParser.timeSigDen);
                bool edited = false;
                for (const int index : selected) {
                    if (index < 0 || index >= static_cast<int>(events.size())) continue;
                    auto& note = events[static_cast<size_t>(index)];
                    if (note.midiChannel != channel) continue;
                    const double old = note.beatOffset;
                    note.beatOffset = juce::jlimit(0.0, juce::jmax(0.0, maxBeat - note.durationBeats),
                        std::round(old / interval) * interval);
                    edited = edited || std::abs(note.beatOffset - old) > 1.0e-8;
                }
                if (edited) { pianoRoll.refresh(); markChanged(); }
                grabKeyboardFocus();
            };
            quantizeLengthButton.onClick = [this, selectedQuantizeInterval]() {
                auto& events = proc.styleParser.sections[static_cast<size_t>(selectedSection())].events;
                const auto selected = pianoRoll.getSelectedEvents();
                const int channel = juce::jlimit(1, 16, trackBox.getSelectedId());
                const double interval = selectedQuantizeInterval();
                const double maxBeat = proc.styleParser.sections[static_cast<size_t>(selectedSection())].lengthBars
                    * static_cast<double>(proc.styleParser.timeSigNum) * 4.0 / juce::jmax(1, proc.styleParser.timeSigDen);
                bool edited = false;
                for (const int index : selected) {
                    if (index < 0 || index >= static_cast<int>(events.size())) continue;
                    auto& note = events[static_cast<size_t>(index)];
                    if (note.midiChannel != channel) continue;
                    const double old = note.durationBeats;
                    note.durationBeats = juce::jlimit(0.0625, juce::jmax(0.0625, maxBeat - note.beatOffset),
                        std::round(old / interval) * interval);
                    edited = edited || std::abs(note.durationBeats - old) > 1.0e-8;
                }
                if (edited) { pianoRoll.refresh(); markChanged(); }
                grabKeyboardFocus();
            };
            deleteDoublesButton.onClick = [this]() {
                auto& events = proc.styleParser.sections[static_cast<size_t>(selectedSection())].events;
                const auto selected = pianoRoll.getSelectedEvents();
                if (selected.size() < 2) return;
                const int channel = juce::jlimit(1, 16, trackBox.getSelectedId());
                std::vector<int> indices(selected.begin(), selected.end());
                std::sort(indices.begin(), indices.end());
                std::vector<int> keep;
                std::vector<bool> remove(events.size(), false);
                for (const int index : indices) {
                    if (index < 0 || index >= static_cast<int>(events.size())) continue;
                    const auto& candidate = events[static_cast<size_t>(index)];
                    if (candidate.midiChannel != channel) continue;
                    int duplicate = -1;
                    for (const int kept : keep) {
                        const auto& existing = events[static_cast<size_t>(kept)];
                        if (existing.midiChannel == candidate.midiChannel
                            && existing.noteNumber == candidate.noteNumber
                            && std::abs(existing.beatOffset - candidate.beatOffset) < 1.0e-6) {
                            duplicate = kept; break;
                        }
                    }
                    if (duplicate < 0) keep.push_back(index);
                    else {
                        auto& existing = events[static_cast<size_t>(duplicate)];
                        existing.durationBeats = juce::jmax(existing.durationBeats, candidate.durationBeats);
                        existing.velocity = juce::jmax(existing.velocity, candidate.velocity);
                        remove[static_cast<size_t>(index)] = true;
                    }
                }
                bool changedAny = false;
                for (int i = static_cast<int>(remove.size()) - 1; i >= 0; --i) {
                    if (remove[static_cast<size_t>(i)]) {
                        events.erase(events.begin() + i);
                        changedAny = true;
                    }
                }
                if (changedAny) {
                    selectedEventIndex = -1;
                    refreshList(false);
                    markChanged();
                }
                grabKeyboardFocus();
            };
            addAndMakeVisible(copySectionLabel);
            copySectionLabel.setText("COPY COMPLETE SECTION", juce::dontSendNotification);
            copySectionLabel.setColour(juce::Label::textColourId, juce::Colour(0xffd5e5f4));
            copySectionLabel.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
            addAndMakeVisible(copySourceBox);
            static const char* copySectionNames[kStyleSectionCount] = {
                "INTRO A","INTRO B","INTRO C","MAIN A","MAIN B","MAIN C","MAIN D",
                "FILL IN AA","FILL IN BB","FILL IN CC","FILL IN DD",
                "ENDING A","ENDING B","ENDING C","ENDING D","BREAK"
            };
            for (int i = 0; i < kStyleSectionCount; ++i) {
                copySourceBox.addItem(copySectionNames[i], i + 1);
                auto& destination = copyDestinationButtons[static_cast<size_t>(i)];
                destination.setButtonText(copySectionNames[i]);
                destination.setTooltip("Copy the complete source section to " + juce::String(copySectionNames[i]));
                addAndMakeVisible(destination);
            }
            copySourceBox.setSelectedId(4, juce::dontSendNotification);
            copyDestinationButtons[4].setToggleState(true, juce::dontSendNotification);
            addButton(copySectionButton, "COPY SECTION");
            addAndMakeVisible(copySectionButton);
            copySectionButton.setTooltip("Copy every MIDI event and the section length to all checked destinations");
            copySectionButton.onClick = [this]() {
                const int sourceIndex = juce::jlimit(0, kStyleSectionCount - 1, copySourceBox.getSelectedId() - 1);
                const auto source = proc.styleParser.sections[static_cast<size_t>(sourceIndex)];
                bool copied = false;
                for (int i = 0; i < kStyleSectionCount; ++i) {
                    if (i == sourceIndex || !copyDestinationButtons[static_cast<size_t>(i)].getToggleState())
                        continue;
                    proc.styleParser.sections[static_cast<size_t>(i)] = source;
                    copied = true;
                }
                if (copied) {
                    selectedEventIndex = -1;
                    refreshList(true);
                    refreshSectionLength();
                    markChanged();
                }
                grabKeyboardFocus();
            };
            for (int i = 0; i < 7; ++i)
                quantizeBox.addItem(juce::StringArray{"OFF", "1/4", "1/8", "1/16", "1/32", "1/8T", "1/16T"}[i], i + 1);
            quantizeBox.setSelectedId(1, juce::dontSendNotification);
            countInBox.addItem("COUNT-IN OFF", 1);
            countInBox.addItem("COUNT-IN 1 BAR", 2);
            countInBox.addItem("COUNT-IN 2 BARS", 3);
            countInBox.setSelectedId(2, juce::dontSendNotification);
            recordModeButton.setClickingTogglesState(true);
            recordModeButton.setTooltip("Toggle OVERDUB / REPLACE");
            metronomeButton.setClickingTogglesState(true);
            metronomeButton.setTooltip("Toggle metronome during recording");
            recordButton.onClick = [this]() {
                if (recordSnapshotValid) {
                    proc.stopStyleRecording();
                    recordButton.setButtonText("REC");
                    stopRecordButton.setEnabled(false);
                    finishRecordRequested = true;
                    grabKeyboardFocus();
                    return;
                }
                proc.stopStylePlayback();
                proc.setStyleMetronomeEnabled(true);
                metronomeButton.setToggleState(true, juce::dontSendNotification);
                stopRecordButton.setToggleState(false, juce::dontSendNotification);
                recordSnapshot = proc.styleParser;
                recordSnapshotValid = true;
                recordHadChanges = false;
                activeRecordedNotes.fill(-1.0);
                activeRecordedVelocities.fill(90);
                recordTargetSection = selectedSection();
                recordTargetChannel = juce::jlimit(1,16,trackBox.getSelectedId());
                recordTakeReplaceMode = recordModeButton.getToggleState();
                recordTakeQuantizeId = quantizeBox.getSelectedId();
                const bool waitForFirstKey = recordStartBox.getSelectedId() == 2;
                proc.beginStyleRecording(recordTargetChannel, recordTargetSection,
                    recordTakeReplaceMode, recordTakeQuantizeId, countInBox.getSelectedId() - 1,
                    waitForFirstKey);
                recordButton.setButtonText(waitForFirstKey ? "WAIT KEY" : "STOP REC");
                stopRecordButton.setEnabled(false);
                undoButton.setEnabled(false);
                redoButton.setEnabled(false);
                grabKeyboardFocus();
            };
            stopRecordButton.onClick = [this]() {
                if (recordSnapshotValid) {
                    stopRecordButton.setToggleState(false, juce::dontSendNotification);
                    return;
                }
                if (stopRecordButton.getToggleState())
                    proc.startStylePlayback(juce::jlimit(1,16,trackBox.getSelectedId()), selectedSection());
                else
                    proc.stopStylePlayback();
                grabKeyboardFocus();
            };
            recordModeButton.onClick = [this]() {
                recordModeButton.setButtonText(recordModeButton.getToggleState() ? "REPLACE" : "OVERDUB");
                grabKeyboardFocus();
            };
            metronomeButton.onClick = [this]() {
                proc.setStyleMetronomeEnabled(metronomeButton.getToggleState());
                grabKeyboardFocus();
            };
            clearTrackNotesButton.onClick = [this]() {
                auto& events = proc.styleParser.sections[static_cast<size_t>(selectedSection())].events;
                const int ch = juce::jlimit(1,16,trackBox.getSelectedId());
                const auto oldSize = events.size();
                events.erase(std::remove_if(events.begin(), events.end(),
                    [ch](const StyleEvent& e) { return e.midiChannel == ch; }), events.end());
                if (events.size() != oldSize) {
                    selectedEventIndex = -1;
                    refreshList(false);
                    markChanged();
                }
                grabKeyboardFocus();
            };
            setWantsKeyboardFocus(true);
            addKeyListener(this);
            pianoRoll.addKeyListener(this);
            stopRecordButton.setEnabled(true);
            openButton.onClick = [this]() { openStyle(); };
            newButton.onClick = [this]() {
                proc.styleParser = StyleParser{};
                proc.styleParser.tempoBPM = proc.tempoBPM.load();
                proc.styleParser.sections[static_cast<size_t>(SectionType::MainA)].present = true;
                proc.recalculateAutomaticOctaveTransposition();
                refreshTimeSignatureBox();
                proc.loadedStyleName = "New Style";
                proc.loadedStylePath.clear();
                sectionBox.setSelectedId(static_cast<int>(SectionType::MainA) + 1, juce::sendNotification);
                refreshList(true); refreshSectionLength(); markChanged();
            };
            addSectionButton.onClick = [this]() {
                auto& s = proc.styleParser.sections[static_cast<size_t>(selectedSection())];
                s.present = true; if (s.lengthBars < 1) s.lengthBars = 1;
                refreshList(false); refreshSectionLength(); markChanged();
            };
            removeSectionButton.onClick = [this]() {
                auto& s = proc.styleParser.sections[static_cast<size_t>(selectedSection())];
                s.present = false; s.events.clear();
                refreshList(false); refreshSectionLength(); markChanged();
            };
            addTrackButton.onClick = [this]() {
                std::array<bool, 16> used{};
                for (const auto& section : proc.styleParser.sections)
                    for (const auto& e : section.events)
                        used[static_cast<size_t>(juce::jlimit(0, 15, e.midiChannel - 1))] = true;
                for (int ch = 0; ch < 16; ++ch) {
                    if (!used[static_cast<size_t>(ch)]
                        && proc.styleParser.channelPrograms[static_cast<size_t>(ch)] < 0) {
                        proc.styleParser.channelPrograms[static_cast<size_t>(ch)] = 0;
                        trackBox.setSelectedId(ch + 1, juce::sendNotification);
                        refreshProgram(); markChanged(); return;
                    }
                }
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon,
                    "STYLE EDITOR", "All 16 MIDI channels are already assigned.");
            };
            removeTrackButton.onClick = [this]() {
                const int ch = juce::jlimit(1, 16, trackBox.getSelectedId());
                for (auto& section : proc.styleParser.sections) {
                    auto& events = section.events;
                    events.erase(std::remove_if(events.begin(), events.end(),
                        [ch](const StyleEvent& e) { return e.midiChannel == ch; }), events.end());
                }
                proc.styleParser.channelPrograms[static_cast<size_t>(ch - 1)] = -1;
                proc.styleParser.channelBankMsb[static_cast<size_t>(ch - 1)] = 0;
                proc.styleParser.channelBankLsb[static_cast<size_t>(ch - 1)] = 0;
                refreshList(false); refreshProgram(); markChanged();
            };
            addEventButton.onClick = [this]() {
                auto& s = proc.styleParser.sections[static_cast<size_t>(selectedSection())];
                s.present = true;
                StyleEvent e;
                e.midiChannel = juce::jlimit(1, 16, trackBox.getSelectedId());
                e.trackIndex = e.midiChannel - 1;
                e.beatOffset = s.events.empty() ? 0.0 : s.events.back().beatOffset + 0.5;
                e.durationBeats = 0.5;
                s.events.push_back(e);
                refreshList(false);selectedEventIndex=(int)s.events.size()-1;
                pianoRoll.setSelectedEvent(selectedEventIndex);loadSelectedEvent();
                refreshSectionLength();refreshPianoRollSize();markChanged();
            };
            removeEventButton.onClick = [this]() {
                auto& events=proc.styleParser.sections[(size_t)selectedSection()].events;
                if(selectedEventIndex<0||selectedEventIndex>=(int)events.size())return;
                events.erase(events.begin()+selectedEventIndex);selectedEventIndex=-1;
                refreshList(true); markChanged();
            };
            saveButton.onClick = [this]() { saveStyle(); };
            activeRecordedNotes.fill(-1.0);
            activeRecordedVelocities.fill(90);
            refreshProgram(); refreshList(true); refreshSectionLength();
            startTimerHz(30);
        }

        bool handleStyleEditorShortcut(const juce::KeyPress& key) {
            if (key.getKeyCode() == juce::KeyPress::deleteKey
                || key.getKeyCode() == juce::KeyPress::backspaceKey) {
                auto& events = proc.styleParser.sections[static_cast<size_t>(selectedSection())].events;
                const auto selected = pianoRoll.getSelectedEvents();
                if (selected.empty()) return false;
                const int channel = juce::jlimit(1, 16, trackBox.getSelectedId());
                std::vector<int> indices(selected.begin(), selected.end());
                std::sort(indices.rbegin(), indices.rend());
                bool removed = false;
                for (const int index : indices)
                    if (index >= 0 && index < static_cast<int>(events.size())
                        && events[static_cast<size_t>(index)].midiChannel == channel) {
                        events.erase(events.begin() + index); removed = true;
                    }
                if (removed) {
                    selectedEventIndex = -1; pianoRoll.setSelectedEvent(-1);
                    refreshList(false); markChanged(); grabKeyboardFocus();
                }
                return removed;
            }
            if (!key.getModifiers().isCommandDown() && !key.getModifiers().isCtrlDown())
                return false;
            const auto code = juce::CharacterFunctions::toUpperCase(static_cast<juce::juce_wchar>(key.getKeyCode()));
            if (code == 'Z') {
                if (key.getModifiers().isShiftDown()) redo(); else undo();
                return true;
            }
            if (code == 'Y') { redo(); return true; }
            return false;
        }
        bool keyPressed(const juce::KeyPress& key) override { return handleStyleEditorShortcut(key); }
        bool keyPressed(const juce::KeyPress& key, juce::Component*) override { return handleStyleEditorShortcut(key); }
        bool keyStateChanged(bool, juce::Component*) override { return false; }
        void paint(juce::Graphics& g) override {
            g.fillAll(juce::Colour(0xff111820));
            g.setColour(juce::Colour(0xff243545));
            g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(8.0f), 8.0f, 1.0f);
            g.setColour(juce::Colour(0xffd5e5f4));
            g.setFont(juce::Font(juce::FontOptions(15.0f).withStyle("Bold")));
            g.drawText("STYLE EDITOR / RECORDER - PIANO ROLL",18,8,getWidth()-36,24,juce::Justification::centredLeft);
        }
        void resized() override {
            const int w = getWidth();
            sectionLabel.setBounds(18, 42, 75, 24); sectionBox.setBounds(96, 42, 150, 24);
            trackLabel.setBounds(264, 42, 145, 24); trackBox.setBounds(412, 42, 90, 24);
            programLabel.setBounds(520, 42, 92, 24); programBox.setBounds(616, 42, 160, 24);
            const int leftWidth = juce::jmax(450, w - 390);
            constexpr int velocityHeight = 88;
            const int viewportHeight = juce::jmax(180, getHeight() - 82 - 190 - 92 - velocityHeight - 8);
            const int rollX = 74;
            const int rollWidth = juce::jmax(350, leftWidth - rollX);
            pianoViewport.setBounds(rollX, 82, rollWidth, viewportHeight);
            pianoRoll.setAvailableWidth(rollWidth - 18);
            velocityViewport.setBounds(rollX, 82 + viewportHeight + 6, rollWidth - 18, velocityHeight);
            velocityRoll.setSize(pianoRoll.getWidth(), velocityHeight);
            velocityRoll.setMetrics(pianoRoll.getKeyWidth(), pianoRoll.getBeatWidth());
            centerNotesInView();

            // Keep zoom controls below both editors and beside the note keyboard.
            zoomYOutButton.setBounds(18, 122, 48, 32);
            zoomYInButton.setBounds(18, 160, 48, 32);
            const int zoomControlsY = 82 + viewportHeight + velocityHeight + 14;
            zoomXOutButton.setBounds(rollX + 58, zoomControlsY, 56, 32);
            zoomXInButton.setBounds(rollX + 120, zoomControlsY, 56, 32);

            int recX = 18;
            const int recY = getHeight() - 230;
            recordButton.setBounds(recX, recY, 72, 32); recX += 80;
            stopRecordButton.setBounds(recX, recY, 104, 32); recX += 112;
            recordModeButton.setBounds(recX, recY, 94, 30); recX += 98;
            recordStartBox.setBounds(recX, recY + 3, 128, 24); recX += 134;
            quantizeBox.setBounds(recX, recY + 3, 92, 24); recX += 98;
            countInBox.setBounds(recX, recY + 3, 120, 24); recX += 126;
            metronomeButton.setBounds(recX, recY, 104, 30); recX += 108;
            clearTrackNotesButton.setBounds(recX, recY, 150, 30); recX += 158;

            const int toolButtonGap = 5;
            const int toolWidths[] = { 82, 82, 116 };
            const int toolStartX = w - (toolWidths[0] + toolWidths[1] + toolWidths[2] + toolButtonGap * 2) - 18;
            undoButton.setBounds(juce::jmax(18, toolStartX - 146), 38, 68, 34);
            redoButton.setBounds(juce::jmax(90, toolStartX - 74), 38, 68, 34);
            pencilToolButton.setBounds(toolStartX, 38, toolWidths[0], 34);
            eraserToolButton.setBounds(toolStartX + toolWidths[0] + toolButtonGap, 38, toolWidths[1], 34);
            selectToolButton.setBounds(toolStartX + toolWidths[0] + toolWidths[1] + toolButtonGap * 2, 38, toolWidths[2], 34);
            const int rightX = juce::jmax(485, w - 348);
            const int fieldW = 300;
            int y = 88;
            auto place = [&](juce::Label& l, juce::TextEditor& e) {
                l.setBounds(rightX, y, fieldW, 18);
                e.setBounds(rightX, y + 19, fieldW, 24);
                y += 52;
            };
            place(barsLabel, barsEditor); place(beatLabel, beatEditor);
            place(durationLabel, durationEditor); place(noteLabel, noteEditor);
            place(velocityLabel, velocityEditor);
            eventInfo.setBounds(rightX, y + 2, fieldW, 42);
            copySectionLabel.setBounds(rightX, y + 48, fieldW, 18);
            copySourceBox.setBounds(rightX, y + 68, fieldW, 24);
            for (int i = 0; i < kStyleSectionCount; ++i) {
                const int col = i % 4;
                const int row = i / 4;
                copyDestinationButtons[static_cast<size_t>(i)].setBounds(
                    rightX + col * 75, y + 96 + row * 23, 73, 22);
            }
            copySectionButton.setBounds(rightX, y + 190, fieldW, 30);

            timeSignatureLabel.setBounds(rightX, y + 222, 104, 16);
            gridQuantizeLabel.setBounds(rightX + 112, y + 222, 108, 16);
            timeSignatureBox.setBounds(rightX, y + 239, 104, 23);
            gridQuantizeBox.setBounds(rightX + 112, y + 239, 108, 23);
            quantizeSelectedButton.setBounds(rightX, y + 267, 96, 28);
            quantizeLengthButton.setBounds(rightX + 102, y + 267, 96, 28);
            deleteDoublesButton.setBounds(rightX + 204, y + 267, 96, 28);

            const int buttonY = getHeight() - 190;
            const int originalButtonWidth = (w - 48) / 5;
            const int buttonW = originalButtonWidth * 2;
            const int buttonH = 34;
            const int buttonGap = 4;
            const int gridW = buttonW * 2 + buttonGap;
            const int gridX = (w - gridW) / 2;
            juce::Component* buttons[] = { &openButton, &newButton, &addSectionButton,
                &removeSectionButton, &addTrackButton, &removeTrackButton,
                &addEventButton, &removeEventButton, &saveButton };
            for (int i = 0; i < 8; ++i) {
                const int row = i / 2, col = i % 2;
                buttons[i]->setBounds(gridX + col * (buttonW + buttonGap),
                                      buttonY + row * (buttonH + buttonGap), buttonW, buttonH);
            }
            buttons[8]->setBounds(gridX, buttonY + 4 * (buttonH + buttonGap), gridW, buttonH);
        }

    private:
        static void addButton(juce::TextButton& button, const juce::String& text) {
            button.setButtonText(text);
            button.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff18372f));
            button.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffdcefe6));
        }
        double quantizeBeat(double beat) const {
            const int id = recordTakeQuantizeId;
            double grid = 0.0;
            if (id == 2) grid = 1.0;
            else if (id == 3) grid = 0.5;
            else if (id == 4) grid = 0.25;
            else if (id == 5) grid = 0.125;
            else if (id == 6) grid = 1.0 / 3.0;
            else if (id == 7) grid = 1.0 / 6.0;
            return grid > 0.0 ? std::round(beat / grid) * grid : beat;
        }
        void applyRecordedNote(int note, int velocity, double startBeat, double endBeat) {
            const int ch = recordTargetChannel;
            auto& section = proc.styleParser.sections[static_cast<size_t>(recordTargetSection)];
            section.present = true;
            const double beatsPerBar = static_cast<double>(proc.styleParser.timeSigNum) * 4.0
                / juce::jmax(1, proc.styleParser.timeSigDen);
            const double loopBeats = juce::jmax(0.25, section.lengthBars * beatsPerBar);

            // Keep the incoming beat absolute while recording, then fold every take
            // back into the selected section's loop. This lets later passes overdub
            // or replace notes at the same musical positions instead of appending
            // them past the end of the section.
            const double quantizedStart = juce::jmax(0.0, quantizeBeat(startBeat));
            const double quantizedEnd = juce::jmax(quantizedStart + 0.0625, quantizeBeat(endBeat));
            double start = std::fmod(quantizedStart, loopBeats);
            if (start < 0.0)
                start += loopBeats;
            const double duration = juce::jlimit(0.0625, loopBeats, quantizedEnd - quantizedStart);

            auto addLoopSegment = [&](double segmentStart, double segmentLength) {
                if (segmentLength < 0.0625)
                    return;

                auto& events = section.events;
                const auto samePosition = [ch, note, segmentStart](const StyleEvent& e) {
                    return e.midiChannel == ch && e.noteNumber == note
                        && std::abs(e.beatOffset - segmentStart) < 0.001;
                };
                const auto existing = std::find_if(events.begin(), events.end(), samePosition);
                if (recordTakeReplaceMode) {
                    events.erase(std::remove_if(events.begin(), events.end(), samePosition), events.end());
                } else if (existing != events.end()) {
                    // Repeating the same note on a later pass must not create
                    // duplicate events at an identical loop position.
                    return;
                }

                StyleEvent added;
                added.midiChannel = ch;
                added.trackIndex = ch - 1;
                added.noteNumber = note;
                added.velocity = juce::jlimit(1, 127, velocity);
                added.beatOffset = segmentStart;
                added.durationBeats = segmentLength;
                events.push_back(added);
                recordHadChanges = true;
            };

            // Notes held across the loop boundary are split into two valid
            // section-local events so their tail is not clamped to the last beat.
            const double firstLength = juce::jmin(duration, loopBeats - start);
            addLoopSegment(start, firstLength);
            const double remaining = duration - firstLength;
            if (remaining >= 0.0625)
                addLoopSegment(0.0, juce::jmin(remaining, loopBeats));
        }
        ~Content() override {
            if (recordSnapshotValid) {
                proc.stopStyleRecording();
                finishRecordRequested = true;
                changed = {};
                timerCallback();
            }
            proc.stopStylePlayback();
            proc.setStyleMetronomeEnabled(false);
        }

        void timerCallback() override {
            GalaxyHunterOneProcessor::StyleRecordEvent event;
            while (proc.popStyleRecordEvent(event)) {
                if (event.type == 1) {
                    activeRecordedNotes[static_cast<size_t>(event.note)] = event.beat;
                    activeRecordedVelocities[static_cast<size_t>(event.note)] = event.velocity;
                } else {
                    const double start = activeRecordedNotes[static_cast<size_t>(event.note)];
                    if (start >= 0.0) {
                        applyRecordedNote(event.note, activeRecordedVelocities[static_cast<size_t>(event.note)],
                                           start, event.beat);
                        activeRecordedNotes[static_cast<size_t>(event.note)] = -1.0;
                    }
                }
            }
            if (finishRecordRequested) {
                finishRecordRequested = false;
                const double endBeat = juce::jmax(0.125, proc.getStyleRecordBeat());
                for (int note = 0; note < 128; ++note) {
                    const double start = activeRecordedNotes[static_cast<size_t>(note)];
                    if (start >= 0.0) {
                        applyRecordedNote(note, activeRecordedVelocities[static_cast<size_t>(note)], start, endBeat);
                        activeRecordedNotes[static_cast<size_t>(note)] = -1.0;
                    }
                }
                if (recordSnapshotValid) {
                    if (recordHadChanges && !sameStyleData(recordSnapshot, proc.styleParser)) {
                        undoHistory.push_back(recordSnapshot);
                        if (undoHistory.size() > 10) undoHistory.erase(undoHistory.begin());
                        redoHistory.clear();
                        lastHistoryState = proc.styleParser;
                        updateHistoryButtons();
                        proc.notifyStateChanged();
                        if (changed) changed();
                        refreshList(true);
                    } else {
                        updateHistoryButtons();
                    }
                    recordSnapshotValid = false;
                    recordButton.setButtonText("REC");
                    stopRecordButton.setEnabled(true);
                }
            }
            if (recordSnapshotValid)
                recordButton.setButtonText(proc.isStyleRecordWaitingForFirstKey() ? "WAIT KEY" : "STOP REC");
            const int x = pianoViewport.getViewPositionX();
            if (velocityViewport.getViewPositionX() != x)
                velocityViewport.setViewPosition(x, 0);
            velocityRoll.setMetrics(pianoRoll.getKeyWidth(), pianoRoll.getBeatWidth());
            velocityRoll.repaint();
        }
        void centerNotesInView() {
            if (pianoViewport.getHeight() <= 0) return;
            const auto& events = proc.styleParser.sections[static_cast<size_t>(selectedSection())].events;
            const int channel = juce::jlimit(1, 16, trackBox.getSelectedId());
            int minNote = 127, maxNote = 0;
            bool found = false;
            for (const auto& event : events) {
                if (event.midiChannel != channel) continue;
                minNote = juce::jmin(minNote, event.noteNumber);
                maxNote = juce::jmax(maxNote, event.noteNumber);
                found = true;
            }
            if (!found) return;
            const int centreNote = (minNote + maxNote) / 2;
            const int contentY = 26 + (127 - centreNote) * pianoRoll.getRowHeight()
                               + pianoRoll.getRowHeight() / 2;
            const int targetY = juce::jmax(0, contentY - pianoViewport.getHeight() / 2);
            pianoViewport.setViewPosition(pianoViewport.getViewPositionX(), targetY);
        }
        int selectedSection() const {
            return juce::jlimit(0, kStyleSectionCount - 1, sectionBox.getSelectedId() - 1);
        }
        static bool sameStyleData(const StyleParser& a, const StyleParser& b) {
            if (a.tempoBPM != b.tempoBPM || a.timeSigNum != b.timeSigNum
                || a.timeSigDen != b.timeSigDen || a.detectedVendor != b.detectedVendor
                || a.channelPrograms != b.channelPrograms || a.channelBankMsb != b.channelBankMsb
                || a.channelBankLsb != b.channelBankLsb || a.channelVolumes != b.channelVolumes
                || a.channelIsPercussion != b.channelIsPercussion)
                return false;
            for (int section = 0; section < kStyleSectionCount; ++section) {
                const auto& x = a.sections[static_cast<size_t>(section)];
                const auto& y = b.sections[static_cast<size_t>(section)];
                if (x.lengthBars != y.lengthBars || x.present != y.present || x.events.size() != y.events.size())
                    return false;
                for (size_t i = 0; i < x.events.size(); ++i) {
                    const auto& p = x.events[i]; const auto& q = y.events[i];
                    if (p.beatOffset != q.beatOffset || p.durationBeats != q.durationBeats
                        || p.trackIndex != q.trackIndex || p.midiChannel != q.midiChannel
                        || p.noteNumber != q.noteNumber || p.velocity != q.velocity)
                        return false;
                }
            }
            return true;
        }
        void updateHistoryButtons() {
            undoButton.setEnabled(!undoHistory.empty());
            redoButton.setEnabled(!redoHistory.empty());
        }
        void markChanged() {
            if (!sameStyleData(lastHistoryState, proc.styleParser)) {
                undoHistory.push_back(lastHistoryState);
                if (undoHistory.size() > 10) undoHistory.erase(undoHistory.begin());
                redoHistory.clear();
                lastHistoryState = proc.styleParser;
            }
            updateHistoryButtons();
            proc.notifyStateChanged();
            if (changed) changed();
        }
        void refreshAfterHistoryRestore() {
            lastHistoryState = proc.styleParser;
            refreshProgram();
            refreshTimeSignatureBox();
            refreshList(true);
            refreshSectionLength();
            updateHistoryButtons();
            proc.notifyStateChanged();
            if (changed) changed();
        }
        void undo() {
            if (undoHistory.empty()) return;
            redoHistory.push_back(proc.styleParser);
            if (redoHistory.size() > 10) redoHistory.erase(redoHistory.begin());
            proc.styleParser = undoHistory.back();
            undoHistory.pop_back();
            refreshAfterHistoryRestore();
        }
        void redo() {
            if (redoHistory.empty()) return;
            undoHistory.push_back(proc.styleParser);
            if (undoHistory.size() > 10) undoHistory.erase(undoHistory.begin());
            proc.styleParser = redoHistory.back();
            redoHistory.pop_back();
            refreshAfterHistoryRestore();
        }
        void refreshProgram() {
            const int ch = juce::jlimit(1, 16, trackBox.getSelectedId());
            const int program = proc.styleParser.channelPrograms[static_cast<size_t>(ch - 1)];
            programBox.setSelectedId(program >= 0 ? program + 1 : 1, juce::dontSendNotification);
        }
        void refreshSectionLength() {
            const auto& s = proc.styleParser.sections[static_cast<size_t>(selectedSection())];
            barsEditor.setText(juce::String(juce::jmax(1,s.lengthBars)),juce::dontSendNotification);
            refreshPianoRollSize();
        }
        void applySectionLength() {
            auto& s = proc.styleParser.sections[static_cast<size_t>(selectedSection())];
            s.lengthBars = juce::jlimit(1, 255, barsEditor.getText().getIntValue());
            const double sectionBeats = s.lengthBars * static_cast<double>(proc.styleParser.timeSigNum)
                * 4.0 / juce::jmax(1, proc.styleParser.timeSigDen);
            for (auto& event : s.events) {
                event.durationBeats = juce::jlimit(0.0625, sectionBeats, event.durationBeats);
                event.beatOffset = juce::jlimit(0.0, juce::jmax(0.0, sectionBeats - event.durationBeats), event.beatOffset);
            }
        }
        void refreshList(bool selectFirst) {
            visibleEvents.clear();
            const auto& events = proc.styleParser.sections[static_cast<size_t>(selectedSection())].events;
            const int channel = juce::jlimit(1, 16, trackBox.getSelectedId());
            for (size_t i = 0; i < events.size(); ++i)
                if (events[i].midiChannel == channel) visibleEvents.push_back(i);
            if(selectFirst&&!visibleEvents.empty()){selectedEventIndex=(int)visibleEvents.front();loadSelectedEvent();}
            else if(visibleEvents.empty()){selectedEventIndex=-1;clearFields();}
            pianoRoll.setSelectedEvent(selectedEventIndex);pianoRoll.refresh();repaint();
            if (selectFirst) centerNotesInView();
        }
        void clearFields(){beatEditor.clear();durationEditor.clear();noteEditor.clear();velocityEditor.clear();}
        void refreshTimeSignatureBox() {
            const juce::String current = juce::String(proc.styleParser.timeSigNum)
                + "/" + juce::String(proc.styleParser.timeSigDen);
            for (int id = 1; id <= timeSignatureBox.getNumItems(); ++id) {
                if (timeSignatureBox.getItemText(id - 1) == current) {
                    timeSignatureBox.setSelectedId(id, juce::dontSendNotification);
                    return;
                }
            }
            timeSignatureBox.addItem(current, 1000);
            timeSignatureBox.setSelectedId(1000, juce::dontSendNotification);
        }
        void refreshPianoRollSize(){
            pianoRoll.setSectionBarsAndSignature(
                proc.styleParser.sections[(size_t)selectedSection()].lengthBars,
                proc.styleParser.timeSigNum, proc.styleParser.timeSigDen);
        }
        void loadSelectedEvent(){
            const auto& events=proc.styleParser.sections[(size_t)selectedSection()].events;
            if(selectedEventIndex<0||selectedEventIndex>=(int)events.size()){clearFields();return;}
            const auto& e=events[(size_t)selectedEventIndex];
            beatEditor.setText(juce::String(e.beatOffset, 3), juce::dontSendNotification);
            durationEditor.setText(juce::String(e.durationBeats, 3), juce::dontSendNotification);
            noteEditor.setText(juce::String(e.noteNumber), juce::dontSendNotification);
            velocityEditor.setText(juce::String(e.velocity), juce::dontSendNotification);
        }
        void applyEventEdits() {
            auto& section=proc.styleParser.sections[(size_t)selectedSection()];
            auto& events=section.events;
            if(selectedEventIndex<0||selectedEventIndex>=(int)events.size())return;
            auto& e=events[(size_t)selectedEventIndex];
            const double sectionBeats=juce::jmax(1,section.lengthBars)
                * static_cast<double>(proc.styleParser.timeSigNum) * 4.0
                / juce::jmax(1, proc.styleParser.timeSigDen);
            e.durationBeats=juce::jlimit(0.0625,sectionBeats,durationEditor.getText().getDoubleValue());
            e.beatOffset=juce::jlimit(0.0,juce::jmax(0.0,sectionBeats-e.durationBeats),beatEditor.getText().getDoubleValue());
            e.noteNumber = juce::jlimit(0, 127, noteEditor.getText().getIntValue());
            const int editedVelocity = juce::jlimit(1, 127, velocityEditor.getText().getIntValue());
            const auto& selected = pianoRoll.getSelectedEvents();
            if (selected.size() > 1) {
                for (const int index : selected)
                    if (index >= 0 && index < static_cast<int>(events.size())
                        && events[static_cast<size_t>(index)].midiChannel == e.midiChannel)
                        events[static_cast<size_t>(index)].velocity = editedVelocity;
            } else {
                e.velocity = editedVelocity;
            }
            e.midiChannel = juce::jlimit(1, 16, trackBox.getSelectedId());
            e.trackIndex = e.midiChannel - 1;
            pianoRoll.setSectionBars(section.lengthBars);
            pianoRoll.refresh();markChanged();
        }
        void openStyle() {
            chooser = std::make_unique<juce::FileChooser>("Open style file", juce::File{},
                "*.sty;*.prs;*.bcs;*.sst;*.STY;*.PRS;*.BCS;*.SST");
            chooser->launchAsync(juce::FileBrowserComponent::openMode
                | juce::FileBrowserComponent::canSelectFiles,
                [this](const juce::FileChooser& fc) {
                    const auto file = fc.getResult();
                    if (!file.existsAsFile()) return;
                    if (proc.styleParser.loadFromFile(file)) {
                        // Calculate the source style's baseline register once on load.
                        // Subsequent piano-roll edits must not silently cancel pitch changes.
                        proc.recalculateAutomaticOctaveTransposition();
                        proc.loadedStyleName = file.getFileName();
                        proc.loadedStylePath = file.getFullPathName();
                        int firstAvailable = static_cast<int>(SectionType::MainA);
                        if (!proc.styleParser.hasSection(static_cast<SectionType>(firstAvailable))) {
                            for (int i = 0; i < kStyleSectionCount; ++i)
                                if (proc.styleParser.hasSection(static_cast<SectionType>(i))) {
                                    firstAvailable = i; break;
                                }
                        }
                        sectionBox.setSelectedId(firstAvailable + 1, juce::sendNotification);
                        refreshProgram(); refreshTimeSignatureBox(); refreshList(true); refreshSectionLength(); markChanged();
                    } else {
                        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                            "STYLE LOAD FAILED", proc.styleParser.lastDiagnostic);
                    }
                });
        }
        void saveStyle() {
            chooser = std::make_unique<juce::FileChooser>("Save style file",
                juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                    .getChildFile("New Style.STY"), "*.STY");
            chooser->launchAsync(juce::FileBrowserComponent::saveMode
                | juce::FileBrowserComponent::canSelectFiles
                | juce::FileBrowserComponent::warnAboutOverwriting,
                [this](const juce::FileChooser& fc) {
                    auto file = fc.getResult();
                    if (file == juce::File{}) return;
                    if (!file.getFileName().endsWithIgnoreCase(".STY"))
                        file = file.getSiblingFile(file.getFileNameWithoutExtension() + ".STY");
                    if (proc.styleParser.saveAsYamahaStyle(file)) {
                        proc.loadedStyleName = file.getFileName();
                        proc.loadedStylePath = file.getFullPathName();
                        markChanged();
                        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon,
                            "STYLE SAVED", proc.styleParser.lastDiagnostic);
                    } else {
                        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                            "STYLE SAVE FAILED", proc.styleParser.lastDiagnostic);
                    }
                });
        }


        GalaxyHunterOneProcessor& proc;
        std::function<void()> changed;
        juce::Label sectionLabel, trackLabel, programLabel;
        juce::ComboBox sectionBox,trackBox,programBox;
        juce::TextButton pencilToolButton, eraserToolButton, selectToolButton;
        juce::TextButton zoomXOutButton, zoomXInButton, zoomYOutButton, zoomYInButton;
        PianoRoll pianoRoll;
        juce::Viewport pianoViewport;
        VelocityRoll velocityRoll;
        juce::Viewport velocityViewport;
        int selectedEventIndex=-1;
        juce::Label barsLabel, beatLabel, durationLabel, noteLabel, velocityLabel, eventInfo;
        juce::TextEditor barsEditor, beatEditor, durationEditor, noteEditor, velocityEditor;
        juce::TextButton openButton, newButton, addSectionButton, removeSectionButton,
            addTrackButton, removeTrackButton, addEventButton, removeEventButton, saveButton,
            undoButton, redoButton, recordButton, stopRecordButton, recordModeButton,
            metronomeButton, clearTrackNotesButton;
        juce::ComboBox quantizeBox, countInBox, recordStartBox, copySourceBox, timeSignatureBox, gridQuantizeBox;
        juce::TextButton quantizeSelectedButton, quantizeLengthButton, deleteDoublesButton;
        juce::Label timeSignatureLabel, gridQuantizeLabel, copySectionLabel;
        std::array<juce::ToggleButton, kStyleSectionCount> copyDestinationButtons;
        juce::TextButton copySectionButton;
        std::array<double, 128> activeRecordedNotes{};
        std::array<int, 128> activeRecordedVelocities{};
        StyleParser recordSnapshot;
        int recordTargetSection = 3, recordTargetChannel = 1, recordTakeQuantizeId = 1;
        bool recordTakeReplaceMode = false;
        bool recordSnapshotValid = false, recordHadChanges = false, finishRecordRequested = false;
        std::vector<StyleParser> undoHistory, redoHistory;
        StyleParser lastHistoryState;
        std::vector<size_t> visibleEvents;
        std::unique_ptr<juce::FileChooser> chooser;
    };
    GalaxyHunterOneProcessor& proc;
};
} // namespace


GalaxyHunterOneEditor::GalaxyHunterOneEditor(GalaxyHunterOneProcessor& p)
    : AudioProcessorEditor(&p), processor(p),
      pianoKeyboard([this](int note, bool isDown) { processor.handleVirtualKeyNote(note, isDown); }),
      pluginOpenButtons{
          juce::DrawableButton{"open0", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open1", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open2", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open3", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open4", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open5", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open6", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open7", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open8", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open9", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open10", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open11", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open12", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open13", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open14", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open15", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open16", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open17", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open18", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open19", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open20", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open21", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open22", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"open23", juce::DrawableButton::ImageFitted}
      },
      soloSecondaryOpenButtons{
          juce::DrawableButton{"soloSecOpen0", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"soloSecOpen1", juce::DrawableButton::ImageFitted},
          juce::DrawableButton{"soloSecOpen2", juce::DrawableButton::ImageFitted}
      }
{
setResizable(true, true);
    setResizeLimits(760, 334, 10000, 4400);

    // Open at the requested compact arranger size; the virtual layout scales proportionally.
    setSize(960, 416);
    setWantsKeyboardFocus(true);
    addKeyListener(this);
    addMouseListener(this, true);
    setLookAndFeel(&paLookAndFeel);
    skinButton.onClick = [this]() {
        currentSkin = (currentSkin + 1) % 5;
        applyTheme();
    };
    addAndMakeVisible(skinButton);
    for (auto* selector : { &startModeSelector, &chordModeSelector }) {
        selector->setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff111315));
        selector->setColour(juce::ComboBox::textColourId, juce::Colours::white);
        selector->setColour(juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
        selector->setColour(juce::ComboBox::arrowColourId, skinAccent());
    }

    addAndMakeVisible(startStopBtn);
    // Dedicated manual Start Button transport; this does not change the selected
    // Sync Start Stop / Play Until Stop mode.
    startStopBtn.onClick = [this]() {
        processor.setPlaying(!processor.isPlaying.load());
    };


    // Functional performance wheels. Their visual wells are painted in paint(),
    // while these transparent vertical sliders provide mouse/touch interaction.
    pitchWheelSlider.setSliderStyle(juce::Slider::LinearVertical);
    pitchWheelSlider.setRange(-1.0, 1.0, 0.001);
    pitchWheelSlider.setValue((processor.pitchBendValue.load() - 8192) / 8192.0, juce::dontSendNotification);
    pitchWheelSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    pitchWheelSlider.setColour(juce::Slider::trackColourId, skinAccent());
    pitchWheelSlider.setColour(juce::Slider::thumbColourId, juce::Colour(0xff7dd3fc));
    pitchWheelSlider.setTooltip("PITCH BEND: centre = neutral, up/down = bend");
    pitchWheelSlider.onValueChange = [this]() {
        const int bend = juce::jlimit(0, 16383, 8192 + juce::roundToInt(pitchWheelSlider.getValue() * 8191.0));
        processor.pitchBendValue.store(bend);
    };
    addAndMakeVisible(pitchWheelSlider);

    modulationWheelSlider.setSliderStyle(juce::Slider::LinearVertical);
    modulationWheelSlider.setRange(0.0, 127.0, 1.0);
    modulationWheelSlider.setValue(processor.modulationValue.load(), juce::dontSendNotification);
    modulationWheelSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    modulationWheelSlider.setColour(juce::Slider::trackColourId, skinAccent());
    modulationWheelSlider.setColour(juce::Slider::thumbColourId, juce::Colour(0xff7dd3fc));
    modulationWheelSlider.setTooltip("MODULATION: MIDI CC1, 0-127");
    modulationWheelSlider.onValueChange = [this]() {
        processor.modulationValue.store(juce::jlimit(0, 127, juce::roundToInt(modulationWheelSlider.getValue())));
    };
    addAndMakeVisible(modulationWheelSlider);

    startModeSelector.addItem("START: BUTTON", 1);
    startModeSelector.addItem("SYNC START STOP", 2);
    startModeSelector.addItem("PLAY UNTIL STOP", 4);
    startModeSelector.setSelectedId(processor.arrangerStartMode.load() + 1, juce::dontSendNotification);
    startModeSelector.onChange = [this]() { processor.arrangerStartMode.store(startModeSelector.getSelectedId() - 1); };
    addAndMakeVisible(startModeSelector);
    startModeSelector.setVisible(false);

    startModeButton.onClick = [this]() {
        juce::PopupMenu menu;
        for (int i = 0; i < startModeSelector.getNumItems(); ++i) {
            const int itemId = startModeSelector.getItemId(i);
            menu.addItem(itemId, startModeSelector.getItemText(i), true, itemId == startModeSelector.getSelectedId());
        }
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&startModeButton),
            [this](int result) {
                if (result > 0)
                    startModeSelector.setSelectedId(result, juce::sendNotification);
            });
    };
    addAndMakeVisible(startModeButton);

    chordModeSelector.addItem("CHORD", 1);
    chordModeSelector.addItem("ONE FINGER", 2);
    chordModeSelector.setSelectedId(juce::jlimit(0, 1, processor.chordMode.load()) + 1, juce::dontSendNotification);
    chordModeSelector.setTooltip("CHORD recognizes full chords. ONE FINGER: one key = major; add the minor third to switch to minor.");
    chordModeSelector.onChange = [this]() { processor.chordMode.store(chordModeSelector.getSelectedId() - 1); };
    addAndMakeVisible(chordModeSelector);
    chordModeSelector.setVisible(false);

    chordModeButton.onClick = [this]() {
        juce::PopupMenu menu;
        for (int i = 0; i < chordModeSelector.getNumItems(); ++i) {
            const int itemId = chordModeSelector.getItemId(i);
            menu.addItem(itemId, chordModeSelector.getItemText(i), true, itemId == chordModeSelector.getSelectedId());
        }
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&chordModeButton),
            [this](int result) {
                if (result > 0)
                    chordModeSelector.setSelectedId(result, juce::sendNotification);
            });
    };
    addAndMakeVisible(chordModeButton);


    tempoSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    tempoSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    tempoSlider.setRange(40.0, 260.0, 1.0);
    tempoSlider.setValue(processor.tempoBPM.load(), juce::dontSendNotification);
    tempoSlider.setName("TEMPO");
    tempoSlider.setDoubleClickReturnValue(true, 120.0);
    tempoSlider.setTooltip("Tempo: turn the knob to adjust BPM; current value is shown on the display");
    tempoSlider.onValueChange = [this]() {
        processor.tempoBPM.store(tempoSlider.getValue());
        repaint();
    };
    addAndMakeVisible(tempoSlider);
    tempoSlider.setVisible(false); // The slider remains the tempo value model; the LED display is painted separately.
    tempoUpButton.setButtonText("");
    tempoDownButton.setButtonText("");
    tempoUpButton.setTooltip("Increase tempo by 1 BPM");
    tempoDownButton.setTooltip("Decrease tempo by 1 BPM");
    tempoUpButton.onClick = [this]() {
        if (!processor.dawSync.load())
            tempoSlider.setValue(juce::jmin(260.0, tempoSlider.getValue() + 1.0), juce::sendNotification);
    };
    tempoDownButton.onClick = [this]() {
        if (!processor.dawSync.load())
            tempoSlider.setValue(juce::jmax(40.0, tempoSlider.getValue() - 1.0), juce::sendNotification);
    };
    addAndMakeVisible(tempoUpButton);
    addAndMakeVisible(tempoDownButton);

    dawSyncButton.setClickingTogglesState(true);
    dawSyncButton.setToggleState(processor.dawSync.load(), juce::dontSendNotification);
    dawSyncButton.setTooltip("Follow tempo reported by the host DAW");
    dawSyncButton.onClick = [this]() {
        processor.dawSync.store(dawSyncButton.getToggleState());
        tempoSlider.setEnabled(!processor.dawSync.load());
        tempoUpButton.setEnabled(!processor.dawSync.load());
        tempoDownButton.setEnabled(!processor.dawSync.load());
    };
    tempoSlider.setEnabled(!processor.dawSync.load());
    addAndMakeVisible(dawSyncButton);

    {
        std::array<int, 3> lows{}, highs{};
        for (int i = 0; i < 3; ++i) {
            lows[static_cast<size_t>(i)] = processor.soloLayerLow[static_cast<size_t>(i)].load();
            highs[static_cast<size_t>(i)] = processor.soloLayerHigh[static_cast<size_t>(i)].load();
        }
        splitPointMarker.setLayerRanges(processor.splitPoint.load(), lows, highs);
        pianoKeyboard.setSoloLayerRanges(processor.splitPoint.load(), lows, highs);
    }
    if (dawSyncButton.getToggleState() != processor.dawSync.load())
        dawSyncButton.setToggleState(processor.dawSync.load(), juce::dontSendNotification);
    tempoSlider.setEnabled(!processor.dawSync.load());
    tempoUpButton.setEnabled(!processor.dawSync.load());
    tempoDownButton.setEnabled(!processor.dawSync.load());
    addAndMakeVisible(splitPointMarker);
    loadStyBtn.onClick = [this]() {
        fileChooser = std::make_unique<juce::FileChooser>("Select style (.sty / .prs / .pat / .mid)", juce::File{}, "*.sty;*.prs;*.bcs;*.sst;*.pat;*.mid;*.kar;*.STY;*.PRS;*.BCS;*.SST;*.PAT");
        fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.existsAsFile()) {
                    if (processor.styParser.loadFromFile(file)) {
                        // Establish the automatic octave baseline from the imported source style.
                        processor.recalculateAutomaticOctaveTransposition();
                        processor.loadedStyleName = file.getFileName();
                        processor.loadedStylePath = file.getFullPathName();
                        // Initialize each arranger channel from the style's MIDI CC7 value.
                        // Channels without CC7 keep the user's existing mixer setting.
                        for (int channel = 0; channel < 16; ++channel) {
                            const int styleVolume = processor.styleParser.channelVolumes[static_cast<size_t>(channel)];
                            if (styleVolume >= 0)
                                processor.tracks[8 + channel].volume.store(static_cast<float>(styleVolume) / 127.0f);
                        }
                        processor.resetSectionSelectionToFirstAvailable();
                        nextFillIndex = 0;
                        refreshStyleTrackLabels();
                        resized();
                        repaint();
                    } else {
                        processor.loadedStyleName = "Style load error";
                        if (file.getFileExtension().equalsIgnoreCase(".pat")) {
                            juce::AlertWindow::showMessageBoxAsync(
                                juce::MessageBoxIconType::WarningIcon,
                                "Ketron PAT — wymagany eksport MIDI",
                                "Ten plik jest natywnym plikiem Ketron KPAT. Format nie jest publicznie opisany, "
                                "więc plugin nie może obecnie bezpiecznie odczytać go bezpośrednio.\n\n"
                                "Aby go zaimportować: otwórz Audya Style Compiler, wybierz „Source from Audya Style”, "
                                "wskaż ten plik PAT i otwórz go. Program utworzy plik MIDI w tym samym folderze. "
                                "Następnie wróć tutaj i wybierz wygenerowany plik .MID przyciskiem SELECT STYLE.");
                        } else {
                            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Blad importu stylu",
                                "Failed to load style: " + file.getFileName() + "\nReason: " + processor.styParser.lastDiagnostic);
                        }
                    }
                }
            });
    };
    addAndMakeVisible(loadStyBtn);
    loadStyBtn.getProperties().set("redPulse", true);
    styleEditorLabel.setFont(juce::Font(juce::FontOptions(8.0f).withStyle("Bold")));
    styleEditorLabel.setColour(juce::Label::textColourId, skinAccent());
    styleEditorLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(styleEditorLabel);

    showVstiStatusBtn.setTooltip("Show VSTi status for 16 MIDI arranger tracks and 3 Live Layer zones");
    showVstiStatusBtn.onClick = [this]() {
        if (vstiStatusWindow == nullptr) {
            vstiStatusWindow = std::make_unique<VstiStatusWindow>(processor, paLookAndFeel,
                [this](int trackIndex) {
                    if (trackIndex >= 8) {
                        const int midiChannel = trackIndex - 8;
                        for (int slot = 0; slot < static_cast<int>(styleTrackIndices.size()); ++slot) {
                            if (styleTrackIndices[static_cast<size_t>(slot)] == trackIndex) {
                                auto label = styleTrackLabels[static_cast<size_t>(slot)];
                                label = label.replace("\n", " - ");
                                return "MIDI CH " + juce::String(midiChannel + 1) + "  " + label;
                            }
                        }
                        return "MIDI CH " + juce::String(midiChannel + 1) + "  TRACK " + juce::String(trackIndex + 1);
                    }
                    return "LIVE LAYER " + juce::String(trackIndex + 1);
                });
        }
        vstiStatusWindow->refresh();
        vstiStatusWindow->setVisible(true);
        vstiStatusWindow->toFront(true);
    };
    addAndMakeVisible(showVstiStatusBtn);

    panicBtn.setTooltip("MIDI PANIC: stop playback, release stuck notes and reset sustain/controllers on all hosted instruments");
    panicBtn.onClick = [this]() { processor.requestMidiPanic(); };
    addAndMakeVisible(panicBtn);

    scanPluginsBtn.onClick = [this]() {
        if (processor.isScanningPlugins.load()) {
            processor.requestStopPluginScan();
            scanPluginsBtn.setButtonText("STOPPING...");
            scanPluginsBtn.setEnabled(false);
        } else {
            triggerAsyncScan();
        }
    };
    scanPluginsBtn.setVisible(false);
    vstOptionsBtn.onClick = [this]() { openVstOptionsDialog(); };
    addAndMakeVisible(vstOptionsBtn);
    loadSelectedVstiBtn.onClick = [this]() { openPluginBatchSelectionMenu(false); };
    loadSelectedVstiBtn.setTooltip("Choose one scanned VST instrument and load it on every non-percussion style track");
    addAndMakeVisible(loadSelectedVstiBtn);

    globalTransposeLabel.setFont(juce::Font(juce::FontOptions(8.0f).withStyle("Bold")));
    globalTransposeLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    globalTransposeLabel.setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    globalTransposeLabel.setColour(juce::Label::outlineColourId, juce::Colours::transparentBlack);
    globalTransposeLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(globalTransposeLabel);
    globalTransposeUpButton.getProperties().set("buttonSize", "small");
    globalTransposeDownButton.getProperties().set("buttonSize", "small");
    globalTransposeUpButton.setButtonText(juce::String::charToString(0x25B2));
    globalTransposeDownButton.setButtonText(juce::String::charToString(0x25BC));
    globalTransposeUpButton.setTooltip("Global transpose up by one semitone (maximum +12)");
    globalTransposeDownButton.setTooltip("Global transpose down by one semitone (maximum -12)");
    globalTransposeUpButton.onClick = [this]() {
        const int current = processor.masterTranspose.load();
        const int next = juce::jlimit(-12, 12, current + 1);
        if (next != current) {
            processor.masterTranspose.store(next);
            processor.notifyStateChanged();
        }
    };
    globalTransposeDownButton.onClick = [this]() {
        const int current = processor.masterTranspose.load();
        const int next = juce::jlimit(-12, 12, current - 1);
        if (next != current) {
            processor.masterTranspose.store(next);
            processor.notifyStateChanged();
        }
    };
    addAndMakeVisible(globalTransposeUpButton);
    addAndMakeVisible(globalTransposeDownButton);

    loadDrumsVstiBtn.onClick = [this]() { openPluginBatchSelectionMenu(true); };
    loadDrumsVstiBtn.setTooltip("Choose one scanned VST instrument and load it on percussion style tracks");
    addAndMakeVisible(loadDrumsVstiBtn);

    scanStatusLabel.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
    scanStatusLabel.setColour(juce::Label::textColourId, skinAccent());
    scanStatusLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(scanStatusLabel);
    arrangerMixerBtn.setVisible(false);
    soloSoundsBtn.setVisible(false);
    addAndMakeVisible(pianoKeyboard);
    pianoKeyboard.setVisible(true);
    splitPointMarker.setVisible(true);

    for (int i = 0; i < kStyleSectionCount; ++i) {
        const auto section = static_cast<SectionType>(i);
        sectionButtons[static_cast<size_t>(i)].getProperties().set("buttonSize", "small");
        sectionButtons[static_cast<size_t>(i)].setButtonText(getSectionName(section).toUpperCase());
        sectionButtons[static_cast<size_t>(i)].onClick = [this, section]() {
            if (processor.styleParser.hasSection(section))
                processor.requestSection(section);
        };
        addAndMakeVisible(sectionButtons[static_cast<size_t>(i)]);
        sectionButtons[static_cast<size_t>(i)].setVisible(false);
    }

    static const char* trackNames[24] = {"T1","T2","T3","T4","T5","T6","T7","T8","MIDI 1","MIDI 2","MIDI 3","MIDI 4","MIDI 5","MIDI 6","MIDI 7","MIDI 8","MIDI 9","MIDI 10","MIDI 11","MIDI 12","MIDI 13","MIDI 14","MIDI 15","MIDI 16"};
    for (int i = 0; i < 24; ++i) {
        trackNameLabels[i].setText(trackNames[i], juce::dontSendNotification);
        trackNameLabels[i].setJustificationType(juce::Justification::centred);
        trackNameLabels[i].setFont(juce::Font(juce::FontOptions(8.0f).withStyle("Bold")));
        trackNameLabels[i].setColour(juce::Label::textColourId, juce::Colour(0xffdce8f5));
        trackNameLabels[i].setJustificationType(juce::Justification::centred);
        addAndMakeVisible(trackNameLabels[i]);

        trackToneLabels[i].setJustificationType(juce::Justification::centred);
        trackToneLabels[i].setFont(juce::Font(juce::FontOptions(7.5f)));
        trackToneLabels[i].setColour(juce::Label::textColourId, skinAccent().brighter(0.35f));
        addAndMakeVisible(trackToneLabels[i]);

        soloButtons[i].setButtonText("");
        soloButtons[i].setTooltip("Solo this track (S)");
        soloButtons[i].setToggleState(processor.tracks[i].solo.load(), juce::dontSendNotification);
        soloButtons[i].onClick = [this, i]() {
            const int trk = getBoundTrackForSlot(i);
            processor.tracks[trk].solo.store(soloButtons[i].getToggleState()); processor.notifyStateChanged();
        };
        addAndMakeVisible(soloButtons[i]);

        muteButtons[i].setButtonText("");
        muteButtons[i].setTooltip("Mute this track (M)");
        muteButtons[i].setToggleState(processor.tracks[i].muted.load(), juce::dontSendNotification);
        muteButtons[i].onClick = [this, i]() {
            const int trk = getBoundTrackForSlot(i);
            processor.tracks[trk].muted.store(muteButtons[i].getToggleState()); processor.notifyStateChanged();
        };
        addAndMakeVisible(muteButtons[i]);

        soloButtonLabels[i].setText("S", juce::dontSendNotification);
        soloButtonLabels[i].setJustificationType(juce::Justification::centred);
        soloButtonLabels[i].setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
        soloButtonLabels[i].setColour(juce::Label::textColourId, skinAccent().brighter(0.25f));
        addAndMakeVisible(soloButtonLabels[i]);

        muteButtonLabels[i].setText("M", juce::dontSendNotification);
        muteButtonLabels[i].setJustificationType(juce::Justification::centred);
        muteButtonLabels[i].setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
        muteButtonLabels[i].setColour(juce::Label::textColourId, juce::Colour(0xffef4545));
        addAndMakeVisible(muteButtonLabels[i]);

        volSliders[i].setSliderStyle(juce::Slider::LinearVertical);
        volSliders[i].setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        volSliders[i].setRange(0.0, 1.0, 1.0 / 127.0);
        volSliders[i].setValue(processor.tracks[i].volume.load());
        volumeValueLabels[i].setJustificationType(juce::Justification::centred);
        volumeValueLabels[i].setFont(juce::Font(juce::FontOptions(8.0f).withStyle("Bold")));
        volumeValueLabels[i].setColour(juce::Label::textColourId, juce::Colour(0xffdce8f5));
        volumeValueLabels[i].setText(juce::String(juce::roundToInt(volSliders[i].getValue() * 127.0)), juce::dontSendNotification);
        addAndMakeVisible(volumeValueLabels[i]);
        volSliders[i].onValueChange = [this, i]() {
            const int trk = getBoundTrackForSlot(i);
            const double val = volSliders[i].getValue();
            processor.tracks[trk].volume.store(static_cast<float>(val)); processor.notifyStateChanged();
            volumeValueLabels[i].setText(juce::String(juce::roundToInt(val * 127.0)), juce::dontSendNotification);
            repaint();
        };
        addAndMakeVisible(volSliders[i]);

        panSliders[i].setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        panSliders[i].setRotaryParameters(juce::MathConstants<float>::pi * 0.75f,
                                          juce::MathConstants<float>::pi * 2.25f, true);
        panSliders[i].setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        panSliders[i].setRange(-64.0, 64.0, 1.0);
        panSliders[i].setValue(processor.tracks[i].pan.load() * 64.0, juce::dontSendNotification);
        panSliders[i].setDoubleClickReturnValue(true, 0.0);
        panSliders[i].setTooltip("Pan: -64 to +64. Zero is fixed at 12 o'clock.");
        panValueLabels[i].setVisible(false);
        panSliders[i].onValueChange = [this, i]() {
            const int trk = getBoundTrackForSlot(i);
            const float pan = static_cast<float>(panSliders[i].getValue() / 64.0);
            processor.tracks[trk].pan.store(pan);
            processor.notifyStateChanged();
            repaint();
        };
        addAndMakeVisible(panSliders[i]);

        octaveDownButtons[i].setButtonText(juce::String::charToString(0x25BC));octaveUpButtons[i].setButtonText(juce::String::charToString(0x25B2));
        octaveDownButtons[i].setTooltip("Manual transpose down one octave. Automatic style-register correction is applied separately.");
        octaveUpButtons[i].setTooltip("Manual transpose up one octave. Automatic style-register correction is applied separately.");
        octaveDownButtons[i].onClick = [this, i]() {
            processor.tracks[getBoundTrackForSlot(i)].octaveTranspose.fetch_sub(1);
            processor.notifyStateChanged();
        };
        octaveUpButtons[i].onClick = [this, i]() {
            processor.tracks[getBoundTrackForSlot(i)].octaveTranspose.fetch_add(1);
            processor.notifyStateChanged();
        };
        addAndMakeVisible(octaveDownButtons[i]);addAndMakeVisible(octaveUpButtons[i]);

        pluginSelectButtons[i].setButtonText(processor.tracks[i].hostedPluginName);
        pluginSelectButtons[i].onClick = [this, i]() { openPluginMenuForTrack(getBoundTrackForSlot(i), &pluginSelectButtons[i]); };
        addAndMakeVisible(pluginSelectButtons[i]);

        styleEditButtons[i].getProperties().set("buttonSize", "small");
        styleEditButtons[i].setButtonText("");
        styleEditButtons[i].setTooltip("Open the Style Editor for this arranger MIDI track");
        styleEditButtons[i].onClick = [this, i]() {
            const int sourceIndex = styleTrackIndices[static_cast<size_t>(i)];
            if (sourceIndex >= 8 && sourceIndex <= 23)
                openStyleEditorWindow(sourceIndex - 8 + 1);
        };
        styleEditButtons[i].setVisible(false);
        addAndMakeVisible(styleEditButtons[i]);

        auto normalImg = createSynthIconDrawable(juce::Colour(0xff9fb0c3));
        auto overImg   = createSynthIconDrawable(skinAccent());
        auto downImg   = createSynthIconDrawable(juce::Colour(0xff34d399));
        pluginOpenButtons[i].setImages(normalImg.get(), overImg.get(), downImg.get());
        pluginOpenButtons[i].setTooltip("Open VST plugin window on this track");
        pluginOpenButtons[i].onClick = [this, i]() { openPluginEditorForTrack(getBoundTrackForSlot(i)); };
        addAndMakeVisible(pluginOpenButtons[i]);
    }

    for (int layer = 0; layer < 3; ++layer) {
        const int secTrk = juce::jlimit(0, 7, processor.soloZoneSecondaryTrack[static_cast<size_t>(layer)].load());
        soloSecondarySelectButtons[layer].setButtonText(processor.tracks[secTrk].hostedPluginName);
        soloSecondarySelectButtons[layer].onClick = [this, layer]() {
            const int trackIdx = juce::jlimit(0, 7, processor.soloZoneSecondaryTrack[static_cast<size_t>(layer)].load());
            openPluginMenuForTrack(trackIdx, &soloSecondarySelectButtons[layer]);
        };
        soloSecondarySelectButtons[layer].setVisible(false);
        addAndMakeVisible(soloSecondarySelectButtons[layer]);

        auto normalImg = createSynthIconDrawable(juce::Colour(0xff9fb0c3));
        auto overImg   = createSynthIconDrawable(skinAccent());
        auto downImg   = createSynthIconDrawable(juce::Colour(0xff34d399));
        soloSecondaryOpenButtons[layer].setImages(normalImg.get(), overImg.get(), downImg.get());
        soloSecondaryOpenButtons[layer].setTooltip("Open second VSTi plugin window on L" + juce::String(layer + 1));
        soloSecondaryOpenButtons[layer].onClick = [this, layer]() {
            const int trackIdx = juce::jlimit(0, 7, processor.soloZoneSecondaryTrack[static_cast<size_t>(layer)].load());
            openPluginEditorForTrack(trackIdx);
        };
        soloSecondaryOpenButtons[layer].setVisible(false);
        addAndMakeVisible(soloSecondaryOpenButtons[layer]);
    }

    registerShortcutButton(startStopBtn, "transport.startStop", "START / STOP", juce::KeyPress::spaceKey);
    registerShortcutButton(panicBtn, "transport.panic", "MIDI PANIC");
    for (int i = 0; i < 24; ++i)
        registerShortcutButton(styleEditButtons[static_cast<size_t>(i)],
            "editor.style.track." + juce::String(i + 1), "STYLE EDITOR");
    registerShortcutButton(arrangerMixerBtn, "view.arrangerMixer", "ARRANGER MIXER");
    registerShortcutButton(showVstiStatusBtn, "view.vstiStatus", "SHOW VSTi STATUS");
    registerShortcutButton(soloSoundsBtn, "view.soloSounds", "SOLO SOUNDS");
    registerShortcutButton(chordModeButton, "mode.chord", "CHORD MODE");
    registerShortcutButton(startModeButton, "mode.start", "START MODE");
    registerShortcutButton(loadStyBtn, "style.load", "SELECT STYLE");
    registerShortcutButton(scanPluginsBtn, "plugins.scan", "SCAN VSTi");
    registerShortcutButton(vstOptionsBtn, "plugins.options", "OPTIONS");
    registerShortcutButton(skinButton, "view.skin", "SKIN");
    registerShortcutButton(loadSelectedVstiBtn, "plugins.loadInstruments", "LOAD VST INSTRUMENTS");
    registerShortcutButton(loadDrumsVstiBtn, "plugins.loadDrums", "LOAD VST DRUMS");
    registerShortcutButton(applyStyleProgramChangeBtn, "style.applyPrograms", "AUTO ASSIGN + APPLY PC");
    registerShortcutButton(jadeProgramTestBtn, "style.jadeTest", "JADE PROGRAM TEST");
    registerShortcutButton(tempoUpButton, "tempo.increase", "TEMPO UP");
    registerShortcutButton(tempoDownButton, "tempo.decrease", "TEMPO DOWN");
    for (int i = 0; i < kStyleSectionCount; ++i)
        registerShortcutButton(sectionButtons[static_cast<size_t>(i)],
            "section." + juce::String(i), getSectionName(static_cast<SectionType>(i)));
    for (int i = 0; i < 24; ++i) {
        registerShortcutButton(pluginSelectButtons[static_cast<size_t>(i)],
            "track.pluginSelect." + juce::String(i), "TRACK " + juce::String(i + 1) + " PLUGIN");
        registerShortcutButton(pluginOpenButtons[static_cast<size_t>(i)],
            "track.pluginOpen." + juce::String(i), "TRACK " + juce::String(i + 1) + " OPEN PLUGIN");
        registerShortcutButton(soloButtons[static_cast<size_t>(i)],
            "track.solo." + juce::String(i), "TRACK " + juce::String(i + 1) + " SOLO");
        registerShortcutButton(muteButtons[static_cast<size_t>(i)],
            "track.mute." + juce::String(i), "TRACK " + juce::String(i + 1) + " MUTE");
        registerShortcutButton(octaveDownButtons[static_cast<size_t>(i)],
            "track.octaveDown." + juce::String(i), "TRACK " + juce::String(i + 1) + " OCTAVE DOWN");
        registerShortcutButton(octaveUpButtons[static_cast<size_t>(i)],
            "track.octaveUp." + juce::String(i), "TRACK " + juce::String(i + 1) + " OCTAVE UP");
    }
    for (int layer = 0; layer < 3; ++layer) {
        registerShortcutButton(soloSecondarySelectButtons[static_cast<size_t>(layer)],
            "solo.secondaryPluginSelect." + juce::String(layer), "L" + juce::String(layer + 1) + " VSTi 2 PLUGIN");
        registerShortcutButton(soloSecondaryOpenButtons[static_cast<size_t>(layer)],
            "solo.secondaryPluginOpen." + juce::String(layer), "L" + juce::String(layer + 1) + " VSTi 2 OPEN PLUGIN");
    }
    loadShortcutBindings();
    refreshStyleTrackLabels();
    // Establish the initial control bounds immediately so mixer channel headers
    // are visible as soon as the plugin window opens, without requiring a resize.
    applyTheme();
    resized();
    repaint();
    startTimerHz(15);
}

void GalaxyHunterOneEditor::openStyleEditorWindow(int midiChannel) {
    // Open the editor on the arranger part currently selected by the player, not
    // on the first part that happens to contain a note for this MIDI channel.
    int initialSection = static_cast<int>(processor.currentSection);
    if (!processor.styleParser.hasSection(static_cast<SectionType>(initialSection))) {
        initialSection = static_cast<int>(SectionType::MainA);
        for (int section = 0; section < kStyleSectionCount; ++section) {
            if (processor.styleParser.hasSection(static_cast<SectionType>(section))) {
                initialSection = section;
                break;
            }
        }
    }
    // Recreate even the global editor window so reopening it follows the currently active part.
    styleEditorWindow.reset();
    if (styleEditorWindow == nullptr)
        styleEditorWindow = std::make_unique<StyleEditorWindow>(processor, midiChannel > 0 ? midiChannel : 1, initialSection, [this]() {
            refreshStyleTrackLabels();
            resized();
            repaint();
        });
    styleEditorWindow->setVisible(true);
    styleEditorWindow->toFront(true);
}

GalaxyHunterOneEditor::~GalaxyHunterOneEditor() {
    // Stop the editor's periodic UI callback before tearing down any child windows
    // or controls. The processor has its own independent timer and shutdown path.
    stopTimer();
    processor.requestStopPluginScan();
    styleEditorWindow.reset();
    vstiStatusWindow.reset();
    for (auto& window : pluginEditorWindows) window.reset();
    optionsWindow.reset();
    updateHostedPluginResidency();
    setLookAndFeel(nullptr);
    // Release decoded skin bitmaps before the editor's native peer is destroyed.
    // Avoid leaving graphics resources for static DLL-detach cleanup.
    paLookAndFeel.releaseCachedImages();
    removeKeyListener(this);
}

void GalaxyHunterOneEditor::applyTheme() {
    gArrangerSkin = currentSkin;
    paLookAndFeel.setSkin(currentSkin);
    const auto& palette = themePalette();

    paLookAndFeel.setColour(juce::TextButton::textColourOffId, palette.primaryText);
    paLookAndFeel.setColour(juce::TextButton::textColourOnId, palette.primaryText);
    paLookAndFeel.setColour(juce::ToggleButton::textColourId, palette.primaryText);
    paLookAndFeel.setColour(juce::ComboBox::textColourId, palette.primaryText);
    paLookAndFeel.setColour(juce::Label::textColourId, palette.primaryText);
    paLookAndFeel.setColour(juce::PopupMenu::textColourId, palette.primaryText);
    paLookAndFeel.setColour(juce::PopupMenu::backgroundColourId, palette.panelBottom);

    skinButton.setButtonText("SKINS");
    const int nextSkin = (currentSkin + 1) % 5;
    skinButton.setTooltip("Skin " + juce::String(currentSkin + 1) + "/5: "
                          + juce::String(skinDisplayName(currentSkin))
                          + ". Click to switch to "
                          + juce::String(skinDisplayName(nextSkin)) + ".");
    for (auto* selector : { &startModeSelector, &chordModeSelector }) {
        selector->setColour(juce::ComboBox::backgroundColourId, palette.controlBottom);
        selector->setColour(juce::ComboBox::textColourId, palette.primaryText);
        selector->setColour(juce::ComboBox::outlineColourId, palette.controlEdge);
        selector->setColour(juce::ComboBox::arrowColourId, palette.accent);
    }

    pitchWheelSlider.setColour(juce::Slider::trackColourId, palette.accent);
    pitchWheelSlider.setColour(juce::Slider::thumbColourId, palette.controlEdge);
    modulationWheelSlider.setColour(juce::Slider::trackColourId, palette.accent);
    modulationWheelSlider.setColour(juce::Slider::thumbColourId, palette.controlEdge);

    scanStatusLabel.setColour(juce::Label::textColourId, palette.accent);
    globalTransposeLabel.setColour(juce::Label::textColourId, palette.primaryText);
    globalTransposeLabel.setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    globalTransposeLabel.setColour(juce::Label::outlineColourId, juce::Colours::transparentBlack);
    for (int i = 0; i < 24; ++i) {
        trackNameLabels[i].setColour(juce::Label::textColourId, palette.secondaryText);
        trackToneLabels[i].setColour(juce::Label::textColourId, palette.accent.brighter(0.2f));
        soloButtonLabels[i].setColour(juce::Label::textColourId, palette.accent);
        muteButtonLabels[i].setColour(juce::Label::textColourId, juce::Colour(0xffef4545));
        volumeValueLabels[i].setColour(juce::Label::textColourId, palette.secondaryText);
        panValueLabels[i].setColour(juce::Label::textColourId, palette.parameterAccent);

        auto normalImage = createSynthIconDrawable(palette.mutedText);
        auto overImage = createSynthIconDrawable(palette.accent);
        auto downImage = createSynthIconDrawable(juce::Colour(0xff34d399));
        pluginOpenButtons[i].setImages(normalImage.get(), overImage.get(), downImage.get());
    }
    for (int layer = 0; layer < 3; ++layer) {
        auto normalImage = createSynthIconDrawable(palette.mutedText);
        auto overImage = createSynthIconDrawable(palette.accent);
        auto downImage = createSynthIconDrawable(juce::Colour(0xff34d399));
        soloSecondaryOpenButtons[layer].setImages(normalImage.get(), overImage.get(), downImage.get());
    }

    for (int i = 0; i < getNumChildComponents(); ++i)
        getChildComponent(i)->repaint();
    repaint();
}

void GalaxyHunterOneEditor::triggerAsyncScan(bool onlyNew) {
    scanPluginsBtn.setEnabled(true);
    scanPluginsBtn.setButtonText("STOP SCAN");
    juce::Component::SafePointer<GalaxyHunterOneEditor> safeThis(this);
    processor.scanDefaultVst3PluginsAsync(onlyNew, [safeThis]() {
        if (safeThis == nullptr) return;
        safeThis->scanPluginsBtn.setEnabled(true);
        safeThis->scanPluginsBtn.setButtonText("SCAN VSTi");
        safeThis->scanPluginsBtn.setTooltip(safeThis->processor.lastPluginError);
        if (safeThis->processor.scanFailureDetails.isNotEmpty()) {
            juce::AlertWindow::showMessageBoxAsync(
                juce::MessageBoxIconType::WarningIcon,
                "VST plugin scan halted",
                "The scan was stopped because this plugin caused an error.\n\n"
                    + safeThis->processor.scanFailureDetails
                    + "\n\nThe arranger has not been closed. You can remove or disable this plugin and scan again.");
        }
    });
}

void GalaxyHunterOneEditor::openVstOptionsDialog() {
    juce::Component::SafePointer<GalaxyHunterOneEditor> safeThis(this);
    optionsWindow = std::make_unique<VstPathsOptionsWindow>(processor, paLookAndFeel, [safeThis](bool onlyNew) {
        if (safeThis != nullptr) safeThis->triggerAsyncScan(onlyNew);
    });
}

void GalaxyHunterOneEditor::openPluginEditorForTrack(int trackIndex) {
    if (trackIndex < 0 || trackIndex >= 24) return;
    auto& track = processor.tracks[static_cast<size_t>(trackIndex)];
    const juce::ScopedLock useLock(track.pluginUseLock);
    auto* plugin = track.pluginInstance.get();
    if (plugin == nullptr) return;
    if (pluginEditorWindows[trackIndex] == nullptr) {
        juce::Component::SafePointer<GalaxyHunterOneEditor> safeThis(this);
        pluginEditorWindows[trackIndex] = std::make_unique<HostedPluginEditorWindow>(*plugin, true,
            [safeThis, trackIndex]() {
                if (safeThis != nullptr)
                    safeThis->pluginEditorWindows[static_cast<size_t>(trackIndex)].reset();
            });
    }
    auto& window = pluginEditorWindows[trackIndex];
    if (!window->hasPluginEditor()) { window.reset(); return; }
    window->setPinned(true);
    window->setVisible(true);
    window->toFront(true);
}

void GalaxyHunterOneEditor::openPluginBatchSelectionMenu(bool drums) {
    if (processor.isScanningPlugins.load()) {
        scanStatusLabel.setText("Wait for the VSTi scan to finish before selecting an instrument.", juce::dontSendNotification);
        return;
    }

    std::vector<juce::PluginDescription> descriptions;
    for (const auto& desc : processor.knownPlugins.getTypes()) {
        if (GalaxyHunterOneProcessor::isInstrumentPlugin(desc))
            descriptions.push_back(desc);
    }
    std::stable_sort(descriptions.begin(), descriptions.end(), [](const auto& a, const auto& b) {
        const int byName = a.name.compareIgnoreCase(b.name);
        return byName == 0 ? a.pluginFormatName.compareIgnoreCase(b.pluginFormatName) < 0 : byName < 0;
    });

    if (descriptions.empty()) {
        scanStatusLabel.setText("No VST instruments found. Run SCAN VSTi first.", juce::dontSendNotification);
        return;
    }

    juce::PopupMenu menu;
    for (size_t index = 0; index < descriptions.size(); ++index) {
        const auto& desc = descriptions[index];
        menu.addItem(100 + static_cast<int>(index), desc.name + " [" + desc.pluginFormatName + "]");
    }

    juce::Component::SafePointer<GalaxyHunterOneEditor> safeThis(this);
    auto& targetButton = drums ? loadDrumsVstiBtn : loadSelectedVstiBtn;
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&targetButton),
        [safeThis, descriptions = std::move(descriptions), drums](int result) {
            if (safeThis == nullptr || result < 100
                || result - 100 >= static_cast<int>(descriptions.size()))
                return;
            safeThis->applyPluginToInstrumentTracks(descriptions[static_cast<size_t>(result - 100)], drums);
        });
}

void GalaxyHunterOneEditor::applyPluginToInstrumentTracks(const juce::PluginDescription& selectedDescription, bool drums) {
    if (processor.isScanningPlugins.load()) {
        scanStatusLabel.setText("Wait for the VSTi scan to finish before loading the instrument.", juce::dontSendNotification);
        return;
    }

    struct TargetTrack { int trackIndex; juce::String hint; };
    std::vector<TargetTrack> targets;
    const int arrangerCount = getActiveStyleTrackCount();
    for (int slot = 0; slot < arrangerCount; ++slot) {
        const int mappedTrack = getBoundTrackForSlot(slot);
        const int sourceIndex = styleTrackIndices[static_cast<size_t>(slot)];
        bool percussion = false;
        if (sourceIndex >= 8 && sourceIndex <= 23) {
            const int midiChannel = sourceIndex - 8 + 1;
            percussion = processor.styleParser.isPercussionChannel(midiChannel);
        } else {
            // Before a style is loaded, the first two default arranger slots are RHY1/RHY2.
            percussion = slot < 2;
        }
        if (percussion != drums) continue;

        juce::String hint;
        if (slot < static_cast<int>(styleTrackLabels.size()))
            hint = styleTrackLabels[static_cast<size_t>(slot)].fromFirstOccurrenceOf("\n", false, false)
                       .upToFirstOccurrenceOf("  VOL", false, false)
                       .upToFirstOccurrenceOf("  B", false, false).trim();
        if (hint.isEmpty() || hint == "Program not set")
            hint = styleTrackLabels[static_cast<size_t>(slot)].upToFirstOccurrenceOf("\n", false, false);
        targets.push_back({mappedTrack, hint});
    }

    if (targets.empty()) {
        scanStatusLabel.setText(drums ? "No percussion style tracks are available." : "No instrumental style tracks are available.", juce::dontSendNotification);
        return;
    }

    auto& activeLoadButton = drums ? loadDrumsVstiBtn : loadSelectedVstiBtn;
    activeLoadButton.setEnabled(false);
    activeLoadButton.setButtonText("LOADING...");
    scanStatusLabel.setText("Loading " + selectedDescription.name + " on "
                            + juce::String(static_cast<int>(targets.size()))
                            + (drums ? " percussion tracks..." : " instrumental tracks..."), juce::dontSendNotification);
    auto completed = std::make_shared<int>(0);
    auto loaded = std::make_shared<int>(0);
    auto presetMatched = std::make_shared<int>(0);
    const int total = static_cast<int>(targets.size());
    const juce::String selectedName = selectedDescription.name;
    juce::Component::SafePointer<GalaxyHunterOneEditor> safeThis(this);

    for (const auto& target : targets) {
        processor.loadPluginForTrack(target.trackIndex, selectedDescription,
            [safeThis, target, completed, loaded, presetMatched, total, selectedName, drums](bool ok, juce::String error) {
                if (safeThis == nullptr) return;
                if (ok) {
                    ++(*loaded);
                    if (safeThis->processor.selectFirstMatchingProgramForTrack(target.trackIndex, target.hint))
                        ++(*presetMatched);
                    safeThis->pluginSelectButtons[target.trackIndex].setButtonText(selectedName);
                } else {
                    if (error.isNotEmpty())
                        safeThis->scanStatusLabel.setTooltip(error);
                }
                ++(*completed);
                if (*completed == total) {
                    auto& completedButton = drums ? safeThis->loadDrumsVstiBtn : safeThis->loadSelectedVstiBtn;
                    completedButton.setEnabled(true);
                    completedButton.setButtonText(drums ? "LOAD VSTi DRUMS" : "LOAD VSTi INSTRUMENTS");
                    safeThis->scanStatusLabel.setText(
                        selectedName + " loaded: " + juce::String(*loaded) + "/" + juce::String(total)
                        + (drums ? " percussion tracks; matching presets selected: " : " instrumental tracks; matching presets selected: ") + juce::String(*presetMatched) + ".",
                        juce::dontSendNotification);
                }
            });
    }
}

void GalaxyHunterOneEditor::openPluginMenuForTrack(int trackIndex, juce::Button* targetButton) {
    if (trackIndex < 0 || trackIndex >= 24) return;
    juce::Component::SafePointer<juce::Button> safeButton(targetButton != nullptr ? targetButton : &pluginSelectButtons[trackIndex]);
    juce::PopupMenu menu;
    const bool hasPlugin = processor.isPluginLoadedForTrack(trackIndex);
    const auto assignedName = processor.tracks[trackIndex].hostedPluginName;
    const auto assignedIdentifier = processor.tracks[trackIndex].hostedPluginIdentifier;
    const bool hasAssignment = (assignedName.isNotEmpty() && !assignedName.equalsIgnoreCase("INT")) || assignedIdentifier.isNotEmpty();
    menu.addItem(1, "Clear slot (empty)", true, !hasAssignment);
    menu.addItem(3, "Open instrument window", hasPlugin);
    menu.addSeparator();
    std::vector<juce::PluginDescription> descs;
    for (const auto& desc : processor.knownPlugins.getTypes()) {
        if (!GalaxyHunterOneProcessor::isInstrumentPlugin(desc)) continue;
        descs.push_back(desc);
    }
    std::stable_sort(descs.begin(), descs.end(), [](const auto& a, const auto& b) {
        const int byName = a.name.compareIgnoreCase(b.name);
        return byName == 0 ? a.pluginFormatName.compareIgnoreCase(b.pluginFormatName) < 0 : byName < 0;
    });
    for (size_t index = 0; index < descs.size(); ++index) {
        const auto& desc = descs[index];
        const int id = 100 + static_cast<int>(index);
        const bool selectedAssignment = assignedIdentifier.isNotEmpty()
            ? assignedIdentifier == desc.createIdentifierString() : assignedName == desc.name;
        menu.addItem(id, desc.name + " [" + desc.pluginFormatName + "]", true, selectedAssignment);
    }
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(safeButton.getComponent()),
        [this, trackIndex, safeButton, descs = std::move(descs)](int result) {
            if (result == 1) {
                pluginEditorWindows[trackIndex].reset();
                processor.clearPluginForTrack(trackIndex);
                if (safeButton != nullptr) safeButton->setButtonText({});
                return;
            }
            if (result == 3) { openPluginEditorForTrack(trackIndex); return; }
            if (result >= 100 && result - 100 < static_cast<int>(descs.size())) {
                const auto desc = descs[static_cast<size_t>(result - 100)];
                pluginEditorWindows[trackIndex].reset();
                if (safeButton != nullptr) safeButton->setButtonText("...");
                juce::Component::SafePointer<GalaxyHunterOneEditor> safeThis(this);
                processor.loadPluginForTrack(trackIndex, desc, [safeThis, trackIndex, safeButton, desc](bool ok, juce::String) {
                    if (safeThis != nullptr) {
                        if (safeButton != nullptr)
                            safeButton->setButtonText(ok ? desc.name : juce::String{});
                        if (ok)
                            safeThis->openPluginEditorForTrack(trackIndex);
                    }
                });
            }
        });
}

juce::String GalaxyHunterOneEditor::getSectionName(SectionType s) const {
    switch (s) {
        case SectionType::Intro1: return "INTRO A"; case SectionType::Intro2: return "INTRO B"; case SectionType::Intro3: return "INTRO C";
        case SectionType::MainA:  return "MAIN A";  case SectionType::MainB:  return "MAIN B";
        case SectionType::MainC:  return "MAIN C";  case SectionType::MainD:  return "MAIN D";
        case SectionType::FillA:  return "FILL AA"; case SectionType::FillB:  return "FILL BB";
        case SectionType::FillC:  return "FILL CC"; case SectionType::FillD:  return "FILL DD";
        case SectionType::Outro1: return "ENDING 1"; case SectionType::Outro2: return "ENDING 2";
        case SectionType::Outro3: return "ENDING 3"; case SectionType::Outro4: return "ENDING 4"; case SectionType::Break: return "BREAK";
        default: return "-";
    }
}

int GalaxyHunterOneEditor::mapComputerKeyToNote(int keyCode) const {
    switch (juce::CharacterFunctions::toLowerCase(static_cast<juce::juce_wchar>(keyCode))) {
        case 'z': return 48; case 's': return 49; case 'x': return 50; case 'd': return 51;
        case 'c': return 52; case 'v': return 53; case 'g': return 54; case 'b': return 55;
        case 'h': return 56; case 'n': return 57; case 'j': return 58; case 'm': return 59;
        default: return -1;
    }
}

bool GalaxyHunterOneEditor::keyPressed(const juce::KeyPress& key, juce::Component*) {
    for (const auto& binding : shortcutBindings) {
        if (binding.button != nullptr && binding.keyCode != 0
            && binding.keyCode == static_cast<int>(juce::CharacterFunctions::toLowerCase(
                   static_cast<juce::juce_wchar>(key.getKeyCode())))
            && binding.modifiers == key.getModifiers().getRawFlags()) {
            binding.button->triggerClick();
            return true;
        }
    }
    int note = mapComputerKeyToNote(key.getKeyCode());
    if (note >= 0 && pressedKeys.find(note) == pressedKeys.end()) { pressedKeys.insert(note); processor.handleVirtualKeyNote(note, true); return true; }
    return false;
}
void GalaxyHunterOneEditor::registerShortcutButton(juce::Button& button, const juce::String& id,
                                                        const juce::String& label, int defaultKeyCode) {
    ShortcutBinding binding;
    binding.id = id;
    binding.label = label;
    binding.button = &button;
    binding.keyCode = defaultKeyCode;
    binding.modifiers = 0;
    shortcutBindings.push_back(binding);
}

void GalaxyHunterOneEditor::loadShortcutBindings() {
    juce::String state;
    {
        const juce::ScopedLock lock(processor.keyboardShortcutStateLock);
        state = processor.keyboardShortcutState;
    }
    if (state.isEmpty()) return;
    auto xml = juce::XmlDocument::parse(state);
    if (xml == nullptr) return;
    for (auto* child = xml->getFirstChildElement(); child != nullptr; child = child->getNextElement()) {
        if (!child->hasTagName("Binding")) continue;
        const auto id = child->getStringAttribute("id");
        for (auto& binding : shortcutBindings) {
            if (binding.id == id) {
                binding.keyCode = child->getIntAttribute("keyCode", 0);
                binding.modifiers = child->getIntAttribute("modifiers", 0);
                binding.midiNote = child->getIntAttribute("midiNote", -1);
                break;
            }
        }
    }
    rebuildMidiShortcutMap();
}

void GalaxyHunterOneEditor::saveShortcutBindings() {
    juce::XmlElement xml("KeyboardShortcuts");
    for (const auto& binding : shortcutBindings) {
        if (binding.keyCode == 0 && binding.midiNote < 0) continue;
        auto* node = xml.createNewChildElement("Binding");
        node->setAttribute("id", binding.id);
        node->setAttribute("keyCode", binding.keyCode);
        node->setAttribute("modifiers", binding.modifiers);
        node->setAttribute("midiNote", binding.midiNote);
    }
    {
        const juce::ScopedLock lock(processor.keyboardShortcutStateLock);
        processor.keyboardShortcutState = xml.toString();
    }
    processor.notifyStateChanged();
}

void GalaxyHunterOneEditor::rebuildMidiShortcutMap() {
    for (auto& action : processor.midiShortcutActionByNote) action.store(-1);
    for (size_t i = 0; i < shortcutBindings.size(); ++i) {
        const int note = shortcutBindings[i].midiNote;
        if (note >= 0 && note < 128)
            processor.midiShortcutActionByNote[static_cast<size_t>(note)].store(static_cast<int>(i));
    }
}

void GalaxyHunterOneEditor::openShortcutAssignment(juce::Button* button) {
    if (button == nullptr || shortcutAssignmentOpen) return;
    const auto found = std::find_if(shortcutBindings.begin(), shortcutBindings.end(),
        [button](const ShortcutBinding& item) { return item.button == button; });
    if (found == shortcutBindings.end()) return;

    const int bindingIndex = static_cast<int>(std::distance(shortcutBindings.begin(), found));
    shortcutAssignmentOpen = true;
    juce::Component::SafePointer<GalaxyHunterOneEditor> safeThis(this);

    auto* dialog = new juce::AlertWindow("ADD KEYBOARD SHORTCUT",
        "Enter a key or combination (for example Ctrl+Space, Alt+F1 or Shift+M).\n"
        "Leave empty to remove the computer-key shortcut. MIDI note: "
        + (found->midiNote >= 0 ? juce::String(found->midiNote) : juce::String("not assigned")),
        juce::AlertWindow::NoIcon, this);
    juce::String current;
    if (found->keyCode != 0)
        current = juce::KeyPress(found->keyCode, juce::ModifierKeys(found->modifiers), 0).getTextDescription();
    dialog->addTextEditor("shortcut", current, "Shortcut");
    dialog->addButton("SAVE", 1, juce::KeyPress(juce::KeyPress::returnKey));
    dialog->addButton("LEARN MIDI KEY", 2);
    dialog->addButton("CLEAR MIDI", 3);
    dialog->addButton("CANCEL", 0, juce::KeyPress(juce::KeyPress::escapeKey));

    dialog->enterModalState(true, juce::ModalCallbackFunction::create(
        [safeThis, dialog, bindingIndex](int dialogResult) {
            if (safeThis == nullptr) return;
            if (bindingIndex < 0 || bindingIndex >= static_cast<int>(safeThis->shortcutBindings.size())) {
                safeThis->shortcutAssignmentOpen = false;
                return;
            }

            auto& binding = safeThis->shortcutBindings[static_cast<size_t>(bindingIndex)];
            if (dialogResult == 3) {
                binding.midiNote = -1;
                safeThis->rebuildMidiShortcutMap();
                safeThis->saveShortcutBindings();
            }
            if (dialogResult == 2) {
                safeThis->pendingMidiShortcutBindingIndex = bindingIndex;
                safeThis->processor.midiShortcutLearnAction.store(bindingIndex);
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon,
                    "MIDI SHORTCUT LEARN", "Play one key on your MIDI keyboard now. That note will trigger "
                    + binding.label + " and will be removed from the arranger note stream.");
            }
            if (dialogResult == 1) {
                const auto description = dialog->getTextEditorContents("shortcut").trim();
                if (description.isEmpty()) {
                    binding.keyCode = 0;
                    binding.modifiers = 0;
                    safeThis->saveShortcutBindings();
                } else {
                    juce::StringArray tokens;
                    tokens.addTokens(description, "+", "");
                    tokens.trim();
                    tokens.removeEmptyStrings();
                    int modifiers = 0;
                    int keyCode = 0;
                    for (const auto& raw : tokens) {
                        const auto token = raw.toUpperCase();
                        if (token == "CTRL" || token == "CONTROL") modifiers |= juce::ModifierKeys::ctrlModifier;
                        else if (token == "SHIFT") modifiers |= juce::ModifierKeys::shiftModifier;
                        else if (token == "ALT") modifiers |= juce::ModifierKeys::altModifier;
                        else if (token == "CMD" || token == "COMMAND") modifiers |= juce::ModifierKeys::commandModifier;
                        else if (token == "SPACE") keyCode = juce::KeyPress::spaceKey;
                        else if (token == "ENTER" || token == "RETURN") keyCode = juce::KeyPress::returnKey;
                        else if (token == "TAB") keyCode = juce::KeyPress::tabKey;
                        else if (token == "ESC" || token == "ESCAPE") keyCode = juce::KeyPress::escapeKey;
                        else if (token.length() == 1)
                            keyCode = static_cast<int>(juce::CharacterFunctions::toLowerCase(token[0]));
                        else if (token.startsWith("F")) {
                            const int fn = token.substring(1).getIntValue();
                            if (fn >= 1 && fn <= 12) keyCode = juce::KeyPress::F1Key + fn - 1;
                        }
                    }
                    if (keyCode == 0) {
                        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                            "SHORTCUT NOT ASSIGNED", "Use a single key or a combination such as Ctrl+Space.");
                    } else {
                        const auto conflict = std::find_if(safeThis->shortcutBindings.begin(), safeThis->shortcutBindings.end(),
                            [&](const ShortcutBinding& item) {
                                return &item != &binding && item.keyCode == keyCode && item.modifiers == modifiers;
                            });
                        if (conflict != safeThis->shortcutBindings.end()) {
                            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                                "SHORTCUT CONFLICT", "This shortcut is already assigned to " + conflict->label + ".");
                        } else {
                            binding.keyCode = keyCode;
                            binding.modifiers = modifiers;
                            safeThis->saveShortcutBindings();
                        }
                    }
                }
            }
            safeThis->shortcutAssignmentOpen = false;
        }), true);
}

void GalaxyHunterOneEditor::mouseMove(const juce::MouseEvent& e) {
    if (!e.mods.isShiftDown()) {
        shortcutHoverButton = nullptr;
        return;
    }
    auto* button = dynamic_cast<juce::Button*>(e.eventComponent);
    if (button == nullptr || button == shortcutHoverButton) return;
    const auto found = std::find_if(shortcutBindings.begin(), shortcutBindings.end(),
        [button](const ShortcutBinding& item) { return item.button == button; });
    if (found == shortcutBindings.end()) return;
    shortcutHoverButton = button;
    openShortcutAssignment(button);
}

bool GalaxyHunterOneEditor::keyStateChanged(bool, juce::Component*) {
    static const char* keys = "zsxdcvgbhnjm";
    for (int i = 0; keys[i] != 0; ++i) {
        int note = 48 + i;
        bool down = juce::KeyPress::isKeyCurrentlyDown(keys[i]) || juce::KeyPress::isKeyCurrentlyDown(juce::CharacterFunctions::toUpperCase(keys[i]));
        if (!down && pressedKeys.find(note) != pressedKeys.end()) { pressedKeys.erase(note); processor.handleVirtualKeyNote(note, false); }
    }
    return false;
}
int GalaxyHunterOneEditor::getActiveStyleTrackCount() const {
    std::array<bool, 16> seen{};
    for (const auto& sec : processor.styleParser.sections) {
        for (const auto& ev : sec.events) {
            const int channel = juce::jlimit(0, 15, ev.midiChannel - 1);
            seen[static_cast<size_t>(channel)] = true;
        }
    }
    const int detected = static_cast<int>(std::count(seen.begin(), seen.end(), true));
    // Keep the eight standard arranger channels visible before a style is loaded.
    return detected == 0 ? 8 : detected;
}

void GalaxyHunterOneEditor::refreshStyleTrackLabels() {
     std::array<bool, 16> seen{};
    for (const auto& sec : processor.styleParser.sections) {
        for (const auto& ev : sec.events) {
            const int channel = juce::jlimit(0, 15, ev.midiChannel - 1);
            seen[static_cast<size_t>(channel)] = true;
        }
    }

    int slot = 0;
    for (int channel = 0; channel < 16; ++channel) {
        if (!seen[static_cast<size_t>(channel)]) continue;
        styleTrackIndices[static_cast<size_t>(slot)] = 8 + channel;
        const int program = processor.styleParser.channelPrograms[static_cast<size_t>(channel)];
        const int bankMsb = processor.styleParser.channelBankMsb[static_cast<size_t>(channel)];
        const int bankLsb = processor.styleParser.channelBankLsb[static_cast<size_t>(channel)];
        const int volume = processor.styleParser.channelVolumes[static_cast<size_t>(channel)];
        const bool percussion = processor.styleParser.isPercussionChannel(channel + 1);
        juce::String programText = percussion
            ? juce::String("DRUM KIT") + (program >= 0 ? " " + juce::String(program + 1) : juce::String())
            : (program >= 0 ? gmProgramName(program) : juce::String("Program not set"));
        if (bankMsb != 0 || bankLsb != 0)
            programText += "  B" + juce::String(bankMsb) + ":" + juce::String(bankLsb);
        const juce::String volumeText = volume >= 0 ? ("VOL " + juce::String(volume)) : juce::String("VOL --");
        styleTrackLabels[static_cast<size_t>(slot)] = "CH " + juce::String(channel + 1)
            + "\n" + programText + "  " + volumeText;
        ++slot;
    }
    for (; slot < 16; ++slot) {
        styleTrackIndices[static_cast<size_t>(slot)] = -1;
        styleTrackLabels[static_cast<size_t>(slot)].clear();
    }
}

int GalaxyHunterOneEditor::getBoundTrackForSlot(int slotIndex) const {
    const int arrangerCount = getActiveStyleTrackCount();
    if (slotIndex < arrangerCount) {
        const int slot = juce::jlimit(0, 15, slotIndex);
        const int mappedTrack = styleTrackIndices[static_cast<size_t>(slot)];
        return mappedTrack >= 8 && mappedTrack <= 23 ? mappedTrack : juce::jlimit(8, 23, 8 + slotIndex);
    }
    const int layer = juce::jlimit(0, 2, slotIndex - arrangerCount);
    return juce::jlimit(0, 7, processor.soloZoneTrack[static_cast<size_t>(layer)].load());
}

void GalaxyHunterOneEditor::updateHostedPluginResidency() {
    if (processor.isShuttingDown() || processor.isPluginRestorePending()
        || processor.isScanningPlugins.load())
        return;

    std::array<bool, 24> requiredTracks{};

    // Keep every arranger channel that contains notes in any style section,
    // not just the currently selected section or the notes sounding right now.
    for (const auto& section : processor.styleParser.sections) {
        for (const auto& event : section.events) {
            const int channel = juce::jlimit(0, 15, event.midiChannel - 1);
            requiredTracks[static_cast<size_t>(8 + channel)] = true;
        }
    }

    // Enabled Solo Sounds layers retain both configured instrument slots.
    for (int layer = 0; layer < 3; ++layer) {
        if (!processor.soloLayerEnabled[static_cast<size_t>(layer)].load())
            continue;
        const int primaryTrack = juce::jlimit(
            0, 7, processor.soloZoneTrack[static_cast<size_t>(layer)].load());
        const int secondaryTrack = juce::jlimit(
            0, 7, processor.soloZoneSecondaryTrack[static_cast<size_t>(layer)].load());
        requiredTracks[static_cast<size_t>(primaryTrack)] = true;
        requiredTracks[static_cast<size_t>(secondaryTrack)] = true;
    }

    // Protect live/recorded routes and tracks explicitly soloed in the mixer.
    for (int trackIndex = 0; trackIndex < 24; ++trackIndex) {
        if (processor.tracks[static_cast<size_t>(trackIndex)].recordArmed.load()
            || processor.tracks[static_cast<size_t>(trackIndex)].solo.load())
            requiredTracks[static_cast<size_t>(trackIndex)] = true;
    }
    const int liveTrack = processor.liveInputTrack.load();
    if (liveTrack >= 0 && liveTrack < 8)
        requiredTracks[static_cast<size_t>(liveTrack)] = true;

    if (processor.isStyleRecordArmedOrActive()) {
        const int channel = juce::jlimit(1, 16, processor.getStyleRecordChannel());
        requiredTracks[static_cast<size_t>(8 + channel - 1)] = true;
    }
    if (processor.isStylePlaybackActive()) {
        const int channel = juce::jlimit(1, 16, processor.getStylePlaybackChannel());
        requiredTracks[static_cast<size_t>(8 + channel - 1)] = true;
    }

    // The Style Editor may be used to add the first note to an otherwise empty
    // channel. While it is visible, retain all arranger slots so the user can
    // audition or record any of them without an unload/reload race.
    if (styleEditorWindow != nullptr && styleEditorWindow->isVisible()) {
        for (int trackIndex = 8; trackIndex < 24; ++trackIndex)
            requiredTracks[static_cast<size_t>(trackIndex)] = true;
    }

    // A hosted editor owns a direct reference to its VSTi. Keep that instance
    // alive even when its window is temporarily hidden.
    for (int trackIndex = 0; trackIndex < 24; ++trackIndex) {
        if (pluginEditorWindows[static_cast<size_t>(trackIndex)] != nullptr)
            requiredTracks[static_cast<size_t>(trackIndex)] = true;
    }

    bool unloadedAny = false;
    bool anyLoading = false;
    for (int trackIndex = 0; trackIndex < 24; ++trackIndex) {
        const bool loading = processor.isPluginLoadingForTrack(trackIndex);
        anyLoading = anyLoading || loading;
        if (!requiredTracks[static_cast<size_t>(trackIndex)] && !loading
            && processor.isPluginLoadedForTrack(trackIndex)) {
            unloadedAny = processor.unloadPluginInstanceForTrack(trackIndex) || unloadedAny;
        }
    }
    if (unloadedAny)
        processor.notifyStateChanged();

    const int liveCount = processor.getLoadedHostedPluginCount();
    const int storedCount = processor.getStoredUnloadedPluginCount();
    scanStatusLabel.setTooltip(
        "LIVE VSTi INSTANCES: " + juce::String(liveCount) + "/24\n"
        + "SAVED ASSIGNMENTS, UNLOADED: " + juce::String(storedCount) + "\n"
        + "The saved instrument identity and patch state are retained.");

    if (!anyLoading) {
        const auto status = "VSTi LIVE: " + juce::String(liveCount) + "/24"
            + " | STORED / UNLOADED: " + juce::String(storedCount);
        if (scanStatusLabel.getText() != status)
            scanStatusLabel.setText(status, juce::dontSendNotification);
    }
}

void GalaxyHunterOneEditor::timerCallback() {
    const int learnedMidiNote = processor.learnedMidiShortcutNote.exchange(-1);
    if (learnedMidiNote >= 0 && pendingMidiShortcutBindingIndex >= 0
        && pendingMidiShortcutBindingIndex < static_cast<int>(shortcutBindings.size())) {
        auto& binding = shortcutBindings[static_cast<size_t>(pendingMidiShortcutBindingIndex)];
        const auto conflict = std::find_if(shortcutBindings.begin(), shortcutBindings.end(),
            [&](const ShortcutBinding& item) { return &item != &binding && item.midiNote == learnedMidiNote; });
        if (conflict == shortcutBindings.end()) {
            binding.midiNote = learnedMidiNote;
            rebuildMidiShortcutMap();
            saveShortcutBindings();
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon,
                "MIDI SHORTCUT ASSIGNED", "MIDI note " + juce::String(learnedMidiNote)
                + " now triggers " + binding.label + ".");
        } else {
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                "MIDI SHORTCUT CONFLICT", "That MIDI note is already assigned to " + conflict->label + ".");
        }
        pendingMidiShortcutBindingIndex = -1;
    }
    const int pendingMidiAction = processor.pendingMidiShortcutAction.exchange(-1);
    if (pendingMidiAction >= 0 && pendingMidiAction < static_cast<int>(shortcutBindings.size())) {
        auto* button = shortcutBindings[static_cast<size_t>(pendingMidiAction)].button;
        if (button != nullptr) button->triggerClick();
    }
    const int transparency = juce::jlimit(0, 50, processor.windowTransparencyPercent.load());
    setAlpha(1.0f - static_cast<float>(transparency) / 100.0f);
    updateHostedPluginResidency();
    // Tempo-following beat display for the rhythm/transition monitor.
    static double beatClockMs = 0.0;
    static int beatCount = 1;
    static int barCount = 1;
    static int lastSectionIndex = -1;
    const int sectionIndexNow = static_cast<int>(processor.currentSection);
    const int beatsPerBar = juce::jlimit(1, 8, juce::roundToInt(
        static_cast<double>(processor.styleParser.timeSigNum) * 4.0
        / juce::jmax(1, processor.styleParser.timeSigDen)));
    arrangerDisplayBeatsPerBar.store(beatsPerBar);
    if (!processor.isPlaying.load()) {
        beatClockMs = 0.0;
        beatCount = 1;
        barCount = 1;
        lastSectionIndex = sectionIndexNow;
    } else {
        const double nowMs = juce::Time::getMillisecondCounterHiRes();
        const double beatIntervalMs = 60000.0 / juce::jlimit(40.0, 260.0, processor.tempoBPM.load());
        if (lastSectionIndex != sectionIndexNow) {
            beatCount = 1;
            barCount = 1;
            beatClockMs = nowMs;
            lastSectionIndex = sectionIndexNow;
        }
        if (beatClockMs <= 0.0)
            beatClockMs = nowMs;
        int advancedBeats = 0;
        while (nowMs - beatClockMs >= beatIntervalMs && advancedBeats < 8) {
            beatClockMs += beatIntervalMs;
            if (++beatCount > beatsPerBar) {
                beatCount = 1;
                ++barCount;
            }
            ++advancedBeats;
        }
    }
    arrangerDisplayBeat.store(beatCount);
    arrangerDisplayBar.store(barCount);
    bool anyMelodyLoaded = false;
    bool anyDrumLoaded = false;
    const int guidedCount = getActiveStyleTrackCount();
    bool hasDrumTracks = false;
    for (int slot = 0; slot < guidedCount; ++slot) {
        const int sourceIndex = styleTrackIndices[static_cast<size_t>(slot)];
        const bool percussion = sourceIndex >= 8 && sourceIndex <= 23
            ? processor.styleParser.isPercussionChannel(sourceIndex - 8 + 1) : slot < 2;
        const int track = getBoundTrackForSlot(slot);
        if (percussion) {
            hasDrumTracks = true;
            if (processor.isPluginLoadedForTrack(track)) anyDrumLoaded = true;
        } else if (processor.isPluginLoadedForTrack(track)) {
            anyMelodyLoaded = true;
        }
    }
    const bool styleReady = processor.loadedStylePath.isNotEmpty();
    // Keep opacity steady; the red border alone indicates the next required setup action.
    loadStyBtn.setAlpha(1.0f);
    loadSelectedVstiBtn.setAlpha(1.0f);
    loadDrumsVstiBtn.setAlpha(1.0f);
    if (!tempoSlider.isMouseButtonDown()
        && std::abs(tempoSlider.getValue() - processor.tempoBPM.load()) > 0.5)
        tempoSlider.setValue(processor.tempoBPM.load(), juce::dontSendNotification);
    if (++blinkCounter >= 5) { blinkCounter = 0; blinkPhase = !blinkPhase; }
    const int globalTranspose = juce::jlimit(-12, 12, processor.masterTranspose.load());
    const juce::String transposeText = globalTranspose > 0
        ? "+" + juce::String(globalTranspose) : juce::String(globalTranspose);
    globalTransposeLabel.setText("GLOBAL TRANSPOSE  " + transposeText + " ST", juce::dontSendNotification);
    globalTransposeUpButton.setEnabled(globalTranspose < 12);
    globalTransposeDownButton.setEnabled(globalTranspose > -12);
    const bool styleReadyNow = processor.loadedStylePath.isNotEmpty();
    startStopBtn.getProperties().set("activeSection", processor.isPlaying.load());
    loadStyBtn.getProperties().set("redPulse", !styleReadyNow && blinkPhase);
    loadStyBtn.getProperties().set("activeSection", styleReadyNow);
    loadSelectedVstiBtn.getProperties().set("redPulse", styleReadyNow && !anyMelodyLoaded && blinkPhase);
    loadSelectedVstiBtn.getProperties().set("greenOutline", anyMelodyLoaded);
    loadDrumsVstiBtn.getProperties().set("redPulse", styleReadyNow && anyMelodyLoaded && hasDrumTracks && !anyDrumLoaded && blinkPhase);
    loadDrumsVstiBtn.getProperties().set("greenOutline", anyDrumLoaded);
    // Child components need their own repaint after changing pulse properties.
    startStopBtn.repaint();
    loadStyBtn.repaint();
    loadSelectedVstiBtn.repaint();
    loadDrumsVstiBtn.repaint();
    for (int i = 0; i < kStyleSectionCount; ++i) {
        const bool active = static_cast<int>(processor.currentSection) == i;
        auto& sectionButton = sectionButtons[static_cast<size_t>(i)];
        sectionButton.getProperties().set("greenPulse", active && blinkPhase);
        sectionButton.repaint();
    }
    const int activeCount = getActiveStyleTrackCount() + 3;
    for (int i = 0; i < activeCount; ++i) {
        const int trk = getBoundTrackForSlot(i);
        const bool hasPlugin = processor.isPluginLoadedForTrack(trk);
        const bool isLoading = processor.isPluginLoadingForTrack(trk);
        const auto assignedName = processor.tracks[trk].hostedPluginName;
        pluginSelectButtons[i].setTooltip(isLoading
            ? ("LOADING: " + assignedName)
            : (hasPlugin ? ("ACTIVE VSTi: " + assignedName)
                         : (assignedName != "INT" ? ("STORED / UNLOADED: " + assignedName)
                                                   : "EMPTY SLOT")));
        pluginOpenButtons[i].setEnabled(hasPlugin);
        pluginOpenButtons[i].setAlpha(hasPlugin ? 1.0f : 0.35f);

        if (pluginSelectButtons[i].getButtonText() != assignedName)
            pluginSelectButtons[i].setButtonText(assignedName);
        const int arrangerCount = getActiveStyleTrackCount();
        const bool isArranger = i < arrangerCount;
        const juce::String trackTitle = isArranger
            ? styleTrackLabels[static_cast<size_t>(i)].upToFirstOccurrenceOf("\n", false, false)
            : juce::String("L") + juce::String(i - arrangerCount + 1);
        juce::String toneTitle;
        if (isArranger) {
            toneTitle = styleTrackLabels[static_cast<size_t>(i)].fromFirstOccurrenceOf("\n", false, false);
        } else {
            const int layer = juce::jlimit(0, 2, i - arrangerCount);
            const int secTrk = juce::jlimit(0, 7, processor.soloZoneSecondaryTrack[static_cast<size_t>(layer)].load());
            const bool hasPrim = assignedName.isNotEmpty() && !assignedName.equalsIgnoreCase("INT");
            const auto secName = processor.tracks[secTrk].hostedPluginName;
            const bool hasSec = (secTrk != trk) && secName.isNotEmpty() && !secName.equalsIgnoreCase("INT");
            if (hasPrim && hasSec) toneTitle = assignedName + " + " + secName;
            else if (hasPrim) toneTitle = assignedName;
            else if (hasSec) toneTitle = secName;
            else toneTitle = "EMPTY";

            const bool secHasPlugin = processor.isPluginLoadedForTrack(secTrk);
            const bool secLoading = processor.isPluginLoadingForTrack(secTrk);
            soloSecondarySelectButtons[layer].setTooltip(secLoading
                ? ("L" + juce::String(layer + 1) + " VSTi 2 LOADING: " + secName)
                : (secHasPlugin ? ("L" + juce::String(layer + 1) + " VSTi 2 ACTIVE: " + secName)
                                : (hasSec ? ("L" + juce::String(layer + 1) + " VSTi 2 STORED / UNLOADED: " + secName)
                                          : ("L" + juce::String(layer + 1) + " VSTi 2: EMPTY SLOT"))));
            soloSecondaryOpenButtons[layer].setEnabled(secHasPlugin);
            soloSecondaryOpenButtons[layer].setAlpha(secHasPlugin ? 1.0f : 0.35f);
            if (soloSecondarySelectButtons[layer].getButtonText() != secName)
                soloSecondarySelectButtons[layer].setButtonText(secName);
        }
        if (trackNameLabels[i].getText() != trackTitle)
            trackNameLabels[i].setText(trackTitle, juce::dontSendNotification);
        if (trackToneLabels[i].getText() != toneTitle)
            trackToneLabels[i].setText(toneTitle, juce::dontSendNotification);
        if (muteButtons[i].getToggleState() != processor.tracks[trk].muted.load())
            muteButtons[i].setToggleState(processor.tracks[trk].muted.load(), juce::dontSendNotification);
        if (soloButtons[i].getToggleState() != processor.tracks[trk].solo.load())
            soloButtons[i].setToggleState(processor.tracks[trk].solo.load(), juce::dontSendNotification);
        if (!volSliders[i].isMouseButtonDown() && std::abs(volSliders[i].getValue() - processor.tracks[trk].volume.load()) > 0.001)
            volSliders[i].setValue(processor.tracks[trk].volume.load(), juce::dontSendNotification);
        const int volumeValue = juce::jlimit(0, 127, juce::roundToInt(volSliders[i].getValue() * 127.0));
        if (volumeValueLabels[i].getText() != juce::String(volumeValue))
            volumeValueLabels[i].setText(juce::String(volumeValue), juce::dontSendNotification);
        const double storedPan = static_cast<double>(processor.tracks[trk].pan.load()) * 64.0;
        if (!panSliders[i].isMouseButtonDown()
            && std::abs(panSliders[i].getValue() - storedPan) > 0.25)
            panSliders[i].setValue(storedPan, juce::dontSendNotification);
        const double incomingPitch = (static_cast<double>(processor.pitchBendValue.load()) - 8192.0) / 8191.0;
        if (!pitchWheelSlider.isMouseButtonDown()
            && std::abs(pitchWheelSlider.getValue() - incomingPitch) > 0.001)
            pitchWheelSlider.setValue(juce::jlimit(-1.0, 1.0, incomingPitch), juce::dontSendNotification);
        if (!modulationWheelSlider.isMouseButtonDown()
            && std::abs(modulationWheelSlider.getValue() - processor.modulationValue.load()) > 0.5)
            modulationWheelSlider.setValue(processor.modulationValue.load(), juce::dontSendNotification);
        const bool percussion = isArranger
            && processor.styleParser.isPercussionChannel(styleTrackIndices[static_cast<size_t>(i)] - 8 + 1);
        octaveDownButtons[i].setEnabled(!percussion);
        octaveUpButtons[i].setEnabled(!percussion);
        if (percussion) processor.tracks[trk].octaveTranspose.store(0);

        float rms = juce::jmax(0.0f, processor.tracks[trk].outputLevel.load());
        if (!isArranger) {
            const int layer = juce::jlimit(0, 2, i - arrangerCount);
            const int secTrk = juce::jlimit(0, 7, processor.soloZoneSecondaryTrack[static_cast<size_t>(layer)].load());
            if (secTrk != trk) {
                const float secRms = juce::jmax(0.0f, processor.tracks[secTrk].outputLevel.load());
                rms = std::sqrt(rms * rms + secRms * secRms);
            }
        }
        // Calibrated console scale (-48..0+ dBFS) so fader moves visibly change LED level:
        // 1..8 green (-48..-18 dBFS), 9..14 yellow (-18..-3 dBFS), 15..16 red (>-3 dBFS).
        const float db = rms > 0.00001f ? 20.0f * std::log10(rms) : -90.0f;
        float targetSegments = 0.0f;
        if (db > -48.0f) {
            if (db <= -18.0f)
                targetSegments = 8.0f * ((db + 48.0f) / 30.0f);
            else if (db <= -3.0f)
                targetSegments = 8.0f + 6.0f * ((db + 18.0f) / 15.0f);
            else if (db <= 0.0f)
                targetSegments = 14.0f + ((db + 3.0f) / 3.0f);
            else
                targetSegments = 15.0f + juce::jlimit(0.0f, 1.0f, db / 3.0f);
        }
        const float targetLevel = juce::jlimit(0.0f, 1.0f, targetSegments / 16.0f);
        float& displayedLevel = meterPeakHold[static_cast<size_t>(trk)];
        const float response = targetLevel > displayedLevel ? 0.65f : 0.22f;
        displayedLevel += (targetLevel - displayedLevel) * response;
        if (displayedLevel < 0.005f && targetLevel == 0.0f)
            displayedLevel = 0.0f;
        // Red LEDs are reserved for hot/clipping levels above -3 dBFS.
        if (db > -3.0f)
            displayedLevel = juce::jmax(displayedLevel, 14.001f / 16.0f);
        else
            displayedLevel = juce::jmin(displayedLevel, 14.0f / 16.0f);
    }

    std::array<bool, 128> pressedNotes{};
    for (int n = 0; n < 128; ++n)
        pressedNotes[static_cast<size_t>(n)] = processor.livePressedNotes[static_cast<size_t>(n)].load();
    pianoKeyboard.setLivePressedNotes(pressedNotes);

    const int curStartMode = processor.arrangerStartMode.load();
    if (startModeSelector.getSelectedId() != curStartMode + 1)
        startModeSelector.setSelectedId(curStartMode + 1, juce::dontSendNotification);
    const int currentChordMode = juce::jlimit(0, 1, processor.chordMode.load());
    if (chordModeSelector.getSelectedId() != currentChordMode + 1)
        chordModeSelector.setSelectedId(currentChordMode + 1, juce::dontSendNotification);
    {
        std::array<int, 3> lows{}, highs{};
        for (int i = 0; i < 3; ++i) {
            lows[static_cast<size_t>(i)] = processor.soloLayerLow[static_cast<size_t>(i)].load();
            highs[static_cast<size_t>(i)] = processor.soloLayerHigh[static_cast<size_t>(i)].load();
        }
        splitPointMarker.setLayerRanges(processor.splitPoint.load(), lows, highs);
        pianoKeyboard.setSoloLayerRanges(processor.splitPoint.load(), lows, highs);
    }
    if (dawSyncButton.getToggleState() != processor.dawSync.load())
        dawSyncButton.setToggleState(processor.dawSync.load(), juce::dontSendNotification);
    tempoSlider.setEnabled(!processor.dawSync.load());
    tempoUpButton.setEnabled(!processor.dawSync.load());
    tempoDownButton.setEnabled(!processor.dawSync.load());
    repaint();
    for (int i = 0; i < kStyleSectionCount; ++i)
        sectionButtons[i].getProperties().set("activeSection", static_cast<int>(processor.currentSection) == i);
    if (processor.isScanningPlugins.load()) {
        const auto cur = processor.getCurrentScanningPlugin();
        scanStatusLabel.setText(cur.isNotEmpty() ? ("SCAN: " + cur) : "SCANNING...", juce::dontSendNotification);
        scanStatusLabel.setColour(juce::Label::textColourId, juce::Colour(0xfff59e0b));
    } else if (processor.lastPluginError.isNotEmpty()) {
        scanStatusLabel.setText(processor.lastPluginError, juce::dontSendNotification);
        scanStatusLabel.setColour(juce::Label::textColourId, juce::Colour(0xff34d399));
    } else {
        scanStatusLabel.setText("", juce::dontSendNotification);
    }
    startStopBtn.getProperties().set("activeSection", processor.isPlaying.load());
    // Refresh the painted arranger-section tiles after a style is loaded or changed.
    rebuildVisibleSectionTiles();
    repaint();
}

void GalaxyHunterOneEditor::paint(juce::Graphics& g) {
    const auto& palette = themePalette();
    const float virtH = 704.0f;
    const float scale = juce::jmin(getWidth() / 1600.0f, getHeight() / virtH);
    const float scaleX = scale;
    const float scaleY = scale;
    const float ox = (getWidth() - 1600.0f * scale) * 0.5f;
    const float oy = (getHeight() - virtH * scale) * 0.5f;
    g.addTransform(juce::AffineTransform(scaleX, 0.0f, ox, 0.0f, scaleY, oy));

    // Unified machined-aluminium chassis. All interactive controls are painted live by JUCE.
    g.fillAll(palette.chassisBottom);
    juce::ColourGradient chassis(palette.chassisTop, 0.0f, 0.0f,
                                 palette.chassisBottom, 0.0f, 704.0f, false);
    g.setGradientFill(chassis);
    g.fillRoundedRectangle(3.0f, 3.0f, 1594.0f, 698.0f, 13.0f);
    const auto& texture = paLookAndFeel.getPanelTexture();
    if (texture.isValid()) {
        if (gArrangerSkin >= 2) {
            juce::Path chassisClip;
            chassisClip.addRoundedRectangle(3.0f, 3.0f, 1594.0f, 698.0f, 13.0f);
            juce::Graphics::ScopedSaveState clipState(g);
            g.reduceClipRegion(chassisClip);
            g.drawImage(texture, juce::Rectangle<float>(3.0f, 3.0f, 1594.0f, 698.0f),
                        juce::RectanglePlacement::stretchToFit);
            // Ultra-light vignette only so walnut cheeks, carbon weave & silver aluminum pop cleanly!
            g.setColour(isLightSkin(gArrangerSkin)
                ? juce::Colour(0xffeaf0f5).withAlpha(0.08f)
                : juce::Colour(0xff06080b).withAlpha(0.10f));
            g.fillRect(3.0f, 3.0f, 1594.0f, 698.0f);
        } else {
            g.setTiledImageFill(texture, 0, 0, 0.92f);
            g.fillRoundedRectangle(3.0f, 3.0f, 1594.0f, 698.0f, 13.0f);
        }
    }
    if (gArrangerSkin == 2) {
        // Signature Obsidian Glass glowing cyan optical perimeter bezel wrapping the instrument bay
        const juce::Rectangle<float> haloFrame(56.0f, 58.0f, 1494.0f, 404.0f);
        g.setColour(juce::Colour(0xff38d9ff).withAlpha(0.18f));
        g.drawRoundedRectangle(haloFrame.expanded(2.5f), 11.0f, 5.5f);
        g.setColour(juce::Colour(0xff38d9ff).withAlpha(0.45f));
        g.drawRoundedRectangle(haloFrame, 10.0f, 2.2f);
        g.setColour(juce::Colour(0xffa6f1ff).withAlpha(0.90f));
        g.drawRoundedRectangle(haloFrame, 10.0f, 1.0f);
    } else if (gArrangerSkin == 3) {
        // Signature Modern Analog Walnut chamfered brushed-brass bezel framing the wood cheeks
        const juce::Rectangle<float> brassFrame(56.0f, 58.0f, 1494.0f, 404.0f);
        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.drawRoundedRectangle(brassFrame.expanded(2.0f), 10.0f, 3.2f);
        juce::ColourGradient brassGrad(juce::Colour(0xffe0be82), brassFrame.getX(), brassFrame.getY(),
                                       juce::Colour(0xff8c6638), brassFrame.getRight(), brassFrame.getBottom(), true);
        g.setGradientFill(brassGrad);
        g.drawRoundedRectangle(brassFrame, 9.5f, 2.4f);
        g.setColour(juce::Colour(0xfff5dfb3).withAlpha(0.50f));
        g.drawRoundedRectangle(brassFrame.reduced(1.5f), 8.5f, 0.9f);
    } else if (gArrangerSkin == 4) {
        // Nordic Broadcast precision recessed aluminum frame
        const juce::Rectangle<float> aluFrame(56.0f, 58.0f, 1494.0f, 404.0f);
        g.setColour(juce::Colour(0xff7f8a96).withAlpha(0.65f));
        g.drawRoundedRectangle(aluFrame, 8.0f, 1.2f);
        g.setColour(juce::Colours::white.withAlpha(0.65f));
        g.drawRoundedRectangle(aluFrame.reduced(1.0f), 7.5f, 0.8f);
    }
    g.setColour(palette.chassisEdge.withAlpha(0.72f));
    g.drawRoundedRectangle(3.5f, 3.5f, 1593.0f, 697.0f, 13.0f, 1.2f);
    g.setColour(juce::Colours::black.withAlpha(0.72f));
    g.drawRoundedRectangle(8.0f, 8.0f, 1584.0f, 688.0f, 10.0f, 2.0f);
    for (int y = 14; y < 704; y += 6) {
        g.setColour(juce::Colours::white.withAlpha((y % 12 == 2) ? 0.012f : 0.006f));
        g.drawHorizontalLine(y, 12.0f, 1588.0f);
    }

    // Compact product wordmark.
    g.setColour(palette.primaryText);
    g.setFont(juce::Font(juce::FontOptions(15.0f).withStyle("Bold")));
    g.drawText("Galaxy Hunter One", 104, 24, 360, 28, juce::Justification::left);
    g.setColour(skinAccent());

    g.drawLine(76.0f, 39.0f, 92.0f, 39.0f, 1.8f);

    // SCREEN 1 (Display only: Style / Part / Variation matrix, expanded to fill left side cleanly)
    const juce::Rectangle<float> scr1(68.0f, 70.0f, 390.0f, 380.0f);
    juce::ColourGradient displayWell(palette.panelTop, scr1.getX(), scr1.getY(),
                                     palette.panelBottom, scr1.getRight(), scr1.getBottom(), false);
    g.setGradientFill(displayWell);
    g.fillRoundedRectangle(scr1, 7.0f);
    if (texture.isValid() && gArrangerSkin < 2) {
        g.setTiledImageFill(texture, 0, 0, 0.88f);
        g.fillRoundedRectangle(scr1, 7.0f);
    } else if (gArrangerSkin >= 2) {
        g.setColour(juce::Colours::white.withAlpha(isLightSkin(gArrangerSkin) ? 0.20f : 0.045f));
        g.fillRoundedRectangle(scr1.getX() + 2.0f, scr1.getY() + 2.0f, scr1.getWidth() - 4.0f, 26.0f, 5.0f);
    }
    g.setColour(palette.panelEdge.withAlpha(0.65f));
    g.drawRoundedRectangle(scr1.reduced(2.0f), 6.0f, 1.0f);
    g.setColour(skinAccent().withAlpha(0.72f));
    g.drawRoundedRectangle(scr1, 7.0f, 1.0f);

    // Top bar inside Screen 1
    g.setColour(palette.panelHeader);
    g.fillRoundedRectangle(scr1.getX() + 4.0f, scr1.getY() + 4.0f, scr1.getWidth() - 8.0f, 26.0f, 5.0f);
    g.setColour(skinAccent());
    g.fillRoundedRectangle(scr1.getX() + 10.0f, scr1.getY() + 8.0f, 20.0f, 18.0f, 3.0f);
    g.setColour(palette.primaryText);
    g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
    g.drawText("Style: " + processor.loadedStyleName, static_cast<int>(scr1.getX() + 36.0f), static_cast<int>(scr1.getY() + 7.0f), 260, 20, juce::Justification::left, true);
    // Tempo is displayed only in the dedicated LED readout.

    // ARRANGER STATUS: jet-black / warm-amber glass OLED display on skins 2..4!
    const bool oledDark = gArrangerSkin >= 2;
    const juce::Rectangle<float> heroCard(scr1.getX() + 10.0f, scr1.getY() + 36.0f, scr1.getWidth() - 20.0f, 104.0f);
    const juce::Colour oledTop = (gArrangerSkin == 2) ? juce::Colour(0xff080d14)
                               : (gArrangerSkin == 3) ? juce::Colour(0xff180f07)
                               : (gArrangerSkin == 4) ? juce::Colour(0xff0d1015)
                               : palette.cardTop;
    const juce::Colour oledBot = (gArrangerSkin == 2) ? juce::Colour(0xff03060a)
                               : (gArrangerSkin == 3) ? juce::Colour(0xff0b0602)
                               : (gArrangerSkin == 4) ? juce::Colour(0xff050709)
                               : palette.cardBottom;
    const juce::Colour oledEdge = (gArrangerSkin == 2) ? juce::Colour(0xff38d9ff).withAlpha(0.75f)
                                : (gArrangerSkin == 3) ? juce::Colour(0xffc99244).withAlpha(0.85f)
                                : (gArrangerSkin == 4) ? juce::Colour(0xff2c333c)
                                : palette.cardEdge;
    const juce::Colour oledTextMain = (gArrangerSkin == 2) ? juce::Colour(0xff9cf2ff)
                                    : (gArrangerSkin == 3) ? juce::Colour(0xffffc85a)
                                    : (gArrangerSkin == 4) ? juce::Colour(0xfff5f7fa)
                                    : (isLightSkin(gArrangerSkin) ? skinAccent().darker(0.15f) : skinAccent().brighter(0.35f));
    const juce::Colour oledTextSub = oledDark
                                    ? (gArrangerSkin == 3 ? juce::Colour(0xffd4a96a) : juce::Colour(0xff9cb3c9))
                                    : palette.secondaryText;
    const juce::Colour oledBeatLit = (gArrangerSkin == 2) ? juce::Colour(0xff5de2ff)
                                   : (gArrangerSkin == 3) ? juce::Colour(0xfff5a623)
                                   : (gArrangerSkin == 4) ? juce::Colour(0xffe04230)
                                   : juce::Colour(0xffff613f);

    juce::ColourGradient heroGrad(oledTop, heroCard.getX(), heroCard.getY(),
                                  oledBot, heroCard.getRight(), heroCard.getBottom(), false);
    g.setGradientFill(heroGrad);
    g.fillRoundedRectangle(heroCard, 6.0f);
    if (oledDark) {
        // Subtle diagonal studio glass reflection across the OLED screen
        juce::ColourGradient sheen(juce::Colours::white.withAlpha(0.08f), heroCard.getX(), heroCard.getY(),
                                   juce::Colours::transparentBlack, heroCard.getCentreX(), heroCard.getBottom(), true);
        g.setGradientFill(sheen);
        g.fillRoundedRectangle(heroCard.reduced(1.5f), 5.0f);
    }
    g.setColour(oledEdge);
    g.drawRoundedRectangle(heroCard, 6.0f, oledDark ? 1.2f : 1.0f);

    const int sectionIndex = static_cast<int>(processor.currentSection);
    const int sectionGroup = sectionIndex <= 2 ? 0 : sectionIndex <= 6 ? 1
        : sectionIndex <= 10 ? 2 : sectionIndex == 15 ? 3 : 4;
    const juce::String sectionName = getSectionName(processor.currentSection).toUpperCase();
    const bool playing = processor.isPlaying.load();
    g.setColour(oledTextSub);
    g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
    g.drawText("ARRANGER STATUS", heroCard.getX() + 12.0f, heroCard.getY() + 7.0f, 130.0f, 13.0f,
               juce::Justification::left);
    g.setColour(playing ? juce::Colour(0xff32d583) : (oledDark ? juce::Colour(0xff4c5664) : juce::Colour(0xff788391)));
    g.fillRoundedRectangle(heroCard.getRight() - 63.0f, heroCard.getY() + 7.0f, 51.0f, 14.0f, 3.0f);
    g.setColour(playing ? juce::Colour(0xff07110d) : (oledDark ? juce::Colours::white : juce::Colour(0xff07110d)));
    g.setFont(juce::Font(juce::FontOptions(8.0f).withStyle("Bold")));
    g.drawText(playing ? "PLAYING" : "STOPPED", heroCard.getRight() - 62.0f, heroCard.getY() + 7.0f, 49.0f, 14.0f,
               juce::Justification::centred);

    g.setColour(oledTextMain);
    g.setFont(juce::Font(juce::FontOptions(21.0f).withStyle("Bold")));
    g.drawText(sectionName, heroCard.getX() + 12.0f, heroCard.getY() + 23.0f, 145.0f, 27.0f,
               juce::Justification::left, true);
    g.setColour(oledTextSub);
    g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
    g.drawText(processor.currentChord.name.isNotEmpty() ? ("CHORD  " + processor.currentChord.name) : "CHORD  —",
               heroCard.getX() + 92.0f, heroCard.getY() + 30.0f, 92.0f, 16.0f,
               juce::Justification::centred, true);
    g.setColour(oledDark ? oledTextSub.brighter(0.25f) : palette.primaryText.withAlpha(0.95f));
    g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
    g.drawText("SELECT STYLE", 308, 132, 80, 18, juce::Justification::centredRight);

    const char* groupNames[5] = {"INTRO", "MAIN", "FILL", "BREAK", "ENDING"};
    const float groupGap = 4.0f;
    const float groupY = heroCard.getY() + 53.0f;
    const float groupW = (heroCard.getWidth() - 24.0f - groupGap * 4.0f) / 5.0f;
    for (int i = 0; i < 5; ++i) {
        const float gx = heroCard.getX() + 12.0f + i * (groupW + groupGap);
        const bool active = i == sectionGroup;
        g.setColour(active ? palette.accent.darker(0.45f)
                           : (oledDark ? juce::Colour(0xff181e27) : palette.panelTop));
        g.fillRoundedRectangle(gx, groupY, groupW, 16.0f, 3.0f);
        g.setColour(active ? oledTextMain : (oledDark ? oledTextSub.withAlpha(0.55f) : palette.mutedText));
        g.drawRoundedRectangle(gx, groupY, groupW, 16.0f, 3.0f, active ? 1.2f : 0.6f);
        g.setFont(juce::Font(juce::FontOptions(8.0f).withStyle("Bold")));
        g.drawText(groupNames[i], static_cast<int>(gx), static_cast<int>(groupY), static_cast<int>(groupW), 16,
                   juce::Justification::centred);
    }

    const int beatsPerBar = juce::jlimit(1, 8, arrangerDisplayBeatsPerBar.load());
    const int activeBeat = juce::jlimit(1, beatsPerBar, arrangerDisplayBeat.load());
    const int barNumber = juce::jmax(1, arrangerDisplayBar.load());
    const float beatStartX = heroCard.getX() + 13.0f;
    const float beatY = heroCard.getY() + 81.0f;
    for (int beat = 1; beat <= beatsPerBar; ++beat) {
        const float bx = beatStartX + (beat - 1) * 18.0f;
        const bool lit = playing && beat == activeBeat;
        if (oledDark && lit) {
            g.setColour(oledBeatLit.withAlpha(0.42f));
            g.fillRoundedRectangle(bx - 2.0f, beatY - 2.0f, 15.0f, 15.0f, 3.5f);
        }
        g.setColour(lit ? oledBeatLit : (oledDark ? juce::Colour(0xff232a34) : juce::Colour(0xff35404d)));
        g.fillRoundedRectangle(bx, beatY, 11.0f, 11.0f, 2.2f);
        g.setColour(lit ? juce::Colours::white.withAlpha(0.75f) : juce::Colour(0xff526070).withAlpha(0.5f));
        g.drawRoundedRectangle(bx + 0.4f, beatY + 0.4f, 10.2f, 10.2f, 2.0f, 0.8f);
        g.setColour(lit ? oledTextMain : oledTextSub.withAlpha(0.7f));
        g.setFont(juce::Font(juce::FontOptions(7.0f).withStyle("Bold")));
        g.drawText(juce::String(beat), static_cast<int>(bx), static_cast<int>(beatY + 11.5f), 11, 9,
                   juce::Justification::centred);
    }
    g.setColour(oledTextSub);
    g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
    g.drawText("BAR " + juce::String(barNumber), static_cast<int>(heroCard.getX() + 94.0f),
               static_cast<int>(heroCard.getY() + 81.0f), 48, 12, juce::Justification::left);

    juce::String nextText = "AUTO FILL " + juce::String(processor.autoFillIn.load() ? "ON" : "OFF");
    if (processor.sectionChangePending || processor.playingFillBeforeNext) {
        const auto nextSection = processor.sectionChangePending ? processor.pendingSection : processor.postFillSection;
        nextText = "NEXT  " + getSectionName(nextSection).toUpperCase();
    }
    g.setColour(oledTextMain);
    g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
    g.drawText(nextText, static_cast<int>(heroCard.getX() + 145.0f), static_cast<int>(heroCard.getY() + 82.0f),
               static_cast<int>(heroCard.getWidth() - 157.0f), 13, juce::Justification::right, true);

    // Arranger section controls are real JUCE buttons on the transport strip.

    // SCREEN 2 (combined arranger + solo mixer)
    const juce::Rectangle<float> scr2(470.0f, 70.0f, 1068.0f, 380.0f);
    juce::ColourGradient mixerWell(palette.panelTop, scr2.getX(), scr2.getY(),
                                   palette.panelBottom, scr2.getRight(), scr2.getBottom(), false);
    g.setGradientFill(mixerWell);
    g.fillRoundedRectangle(scr2, 7.0f);
    if (texture.isValid() && gArrangerSkin < 2) {
        g.setTiledImageFill(texture, 0, 0, 0.88f);
        g.fillRoundedRectangle(scr2, 7.0f);
    } else if (gArrangerSkin >= 2) {
        g.setColour(juce::Colours::white.withAlpha(isLightSkin(gArrangerSkin) ? 0.20f : 0.045f));
        g.fillRoundedRectangle(scr2.getX() + 2.0f, scr2.getY() + 2.0f, scr2.getWidth() - 4.0f, 26.0f, 5.0f);
    }
    g.setColour(palette.panelEdge.withAlpha(0.62f));
    g.drawRoundedRectangle(scr2.reduced(2.0f), 6.0f, 1.0f);
    g.setColour(skinAccent().withAlpha(0.72f));
    g.drawRoundedRectangle(scr2, 7.0f, 1.0f);

    g.setColour(palette.panelHeader);
    g.fillRoundedRectangle(scr2.getX() + 4.0f, scr2.getY() + 4.0f, scr2.getWidth() - 8.0f, 28.0f, 5.0f);

    {
        const int arrangerCount = getActiveStyleTrackCount();
        const int slotCount = arrangerCount + 3;
        const float trackStartX = scr2.getX() + 94.0f;
        const float trackAreaWidth = scr2.getRight() - 12.0f - trackStartX;
        const float colW = trackAreaWidth / static_cast<float>(juce::jmax(1, slotCount));
        const float arrangerWidth = colW * static_cast<float>(arrangerCount);
        const int labelX = static_cast<int>(scr2.getX() + 9.0f);
        const int labelW = 78;
        auto drawParameterTag = [&](const juce::String& caption, int y, int h = 16) {
            const juce::Rectangle<float> tag(static_cast<float>(labelX), static_cast<float>(y),
                                              static_cast<float>(labelW), static_cast<float>(h));
            g.setColour(palette.parameterTag);
            g.fillRoundedRectangle(tag, 4.0f);
            g.setColour(palette.panelEdge);

            g.setColour(palette.parameterAccent);
            g.setFont(juce::Font(juce::FontOptions(caption.length()>14?6.0f:7.2f).withStyle("Bold")));
            g.drawText(caption, tag.toNearestInt().reduced(3, 0), juce::Justification::centredLeft);
        };
        drawParameterTag("CHANNEL", 112, 18);
        drawParameterTag("PATCH", 131, 16);
        drawParameterTag("SOLO / MUTE", 149, 27);
        drawParameterTag("PANORAMA", 333, 32);
        drawParameterTag("TRANSPOSE BY OCTAVE", 367, 19);
        drawParameterTag("INSTRUMENT", 388, 19);
        g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
        g.setColour(palette.primaryText);
        g.drawText("ARRANGER TRACKS", static_cast<int>(trackStartX), 74, static_cast<int>(arrangerWidth), 20, juce::Justification::left);
        g.drawText("SOLO SOUNDS", static_cast<int>(trackStartX + arrangerWidth), 74,
                   static_cast<int>(colW * 3.0f), 20, juce::Justification::centred);
        if (arrangerCount > 0) {
            g.setColour(skinAccent());
            g.drawVerticalLine(static_cast<int>(trackStartX + arrangerWidth), scr2.getY() + 35.0f, scr2.getBottom() - 8.0f);
        }
        for (int i = 0; i < slotCount; ++i) {
            const int trk = getBoundTrackForSlot(i);
            const float cx = trackStartX + i * colW;
            const juce::Rectangle<float> slot(cx + 2.0f, scr2.getY() + 40.0f, colW - 4.0f, scr2.getHeight() - 42.0f);
            if (gArrangerSkin >= 2) {
                juce::ColourGradient stripGrad(
                    (i >= arrangerCount ? palette.soloTrack : palette.styleTrack).brighter(gArrangerSkin == 4 ? 0.04f : 0.14f),
                    slot.getX(), slot.getY(),
                    (i >= arrangerCount ? palette.soloTrack : palette.styleTrack).darker(gArrangerSkin == 4 ? 0.06f : 0.25f),
                    slot.getX(), slot.getBottom(), false);
                g.setGradientFill(stripGrad);
                g.fillRoundedRectangle(slot, 5.0f);
                g.setColour(gArrangerSkin == 4
                    ? juce::Colour(0xff9aa5b1).withAlpha(0.55f)
                    : gArrangerSkin == 3
                        ? juce::Colour(0xff7d5c38).withAlpha(0.45f)
                        : juce::Colour(0xff38d9ff).withAlpha(i == arrangerCount ? 0.55f : 0.18f));
                g.drawRoundedRectangle(slot.reduced(0.4f), 5.0f, 0.8f);
            } else {
                g.setColour(i >= arrangerCount ? palette.soloTrack : palette.styleTrack);
                g.fillRoundedRectangle(slot, 5.0f);
            }
            g.setColour(i == arrangerCount ? skinAccent() : skinAccent().darker(0.45f));

            // The segmented green/yellow/red LED ladder is the single audio meter.

            // 16-segment audio level meter: driven by smoothed post-fader block RMS.
            const float ledX = slot.getRight() - 9.0f;
            // Match the LED ladder's vertical travel to the adjacent Volume fader.
            const float ledTop = slot.getY() + 77.0f;
            const float ledHeight = 133.0f;
            constexpr int ledCount = 16;
            constexpr float ledGap = 1.5f;
            const float ledSegmentHeight = (ledHeight - ledGap * (ledCount - 1)) / ledCount;
            const float signalLevel = meterPeakHold[static_cast<size_t>(trk)];
            const int litSegments = signalLevel > 0.0f
                ? juce::jlimit(1, ledCount, static_cast<int>(std::ceil(signalLevel * ledCount)))
                : 0;
            if (gArrangerSkin == 4) {
                // Nordic Broadcast (Braun/SSL): sleek continuous cobalt-blue vertical bar meter
                const juce::Rectangle<float> meterWell(ledX - 0.5f, ledTop, 5.5f, ledHeight);
                g.setColour(juce::Colour(0xffc6cfd9));
                g.fillRoundedRectangle(meterWell, 2.0f);
                g.setColour(juce::Colour(0xff8e99a6).withAlpha(0.7f));
                g.drawRoundedRectangle(meterWell, 2.0f, 0.7f);
                if (signalLevel > 0.0f) {
                    const float barH = juce::jlimit(2.0f, ledHeight, signalLevel * ledHeight);
                    g.setColour(signalLevel > 0.87f ? juce::Colour(0xffd94230) : juce::Colour(0xff1e4fd6));
                    g.fillRoundedRectangle(meterWell.getX() + 0.5f, meterWell.getBottom() - barH,
                                           meterWell.getWidth() - 1.0f, barH, 1.5f);
                }
            } else {
                if (gArrangerSkin >= 2) {
                    g.setColour(juce::Colours::black.withAlpha(0.65f));
                    g.fillRoundedRectangle(ledX - 1.0f, ledTop - 1.0f, 6.5f, ledHeight + 2.0f, 2.0f);
                }
                for (int led = 0; led < ledCount; ++led) {
                    const float y = ledTop + ledHeight - (led + 1) * (ledSegmentHeight + ledGap) + ledGap;
                    const juce::Colour ledColour =
                        (gArrangerSkin == 2)
                            ? (led >= 14 ? juce::Colour(0xfff87171) : led >= 9 ? juce::Colour(0xff38d9ff) : juce::Colour(0xffd6e6f5))
                        : (gArrangerSkin == 3)
                            ? (led >= 14 ? juce::Colour(0xffef4444) : led >= 9 ? juce::Colour(0xfff59e0b) : juce::Colour(0xff84cc16))
                        : (led >= 14 ? juce::Colour(0xffef4444) : led >= 8 ? juce::Colour(0xffeab308) : juce::Colour(0xff22c55e));
                    const bool isLit = led < litSegments;
                    if (gArrangerSkin >= 2 && isLit) {
                        g.setColour(ledColour.withAlpha(0.32f));
                        g.fillRoundedRectangle(ledX - 0.8f, y - 0.5f, 6.1f, ledSegmentHeight + 1.0f, 2.0f);
                    }
                    g.setColour(isLit ? ledColour : ledColour.withAlpha(0.14f));
                    g.fillRoundedRectangle(ledX, y, 4.5f, ledSegmentHeight, gArrangerSkin == 3 ? ledSegmentHeight * 0.5f : 1.0f);
                }
            }
        }
    }

    // Hardware transport & section bar above keyboard
    const juce::Rectangle<float> barRect(54.0f, 412.0f, 1492.0f, 64.0f);
    g.setColour(juce::Colour(0xff475569).withAlpha(0.32f));


    // The redundant Fill, arrow and bracket transport mini-buttons were removed.
    // Main START / STOP button remains the single transport control.

    // Left pitch & mod wheels beside keyboard
    const juce::Rectangle<float> wheelBay(10.0f, 510.0f, 128.0f, 194.0f);
    juce::ColourGradient wheelWell(palette.wheelTop, wheelBay.getX(), wheelBay.getY(),
                                   palette.wheelBottom, wheelBay.getRight(), wheelBay.getBottom(), false);
    g.setGradientFill(wheelWell);
    g.fillRoundedRectangle(wheelBay, 8.0f);
    g.setColour(palette.panelEdge.withAlpha(0.35f));
    g.drawRoundedRectangle(wheelBay, 8.0f, 0.8f);
    for (int w = 0; w < 2; ++w) {
        const float wx = 20.0f + w * 54.0f;
        g.setColour(palette.wheelInset);
        g.fillRoundedRectangle(wx, 534.0f, 36.0f, 154.0f, 5.0f);
        // The moving wheel thumb is drawn by the slider LookAndFeel above this recessed well.
        g.setColour(juce::Colour(0xff64748b).withAlpha(0.45f));
        g.drawLine(wx + 18.0f, 540.0f, wx + 18.0f, 682.0f, 0.7f);
        g.setColour(palette.secondaryText);
        g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
        g.drawText(w == 0 ? "PITCH BEND" : "MODULATION", static_cast<int>(wx - 7), 514, 50, 14, juce::Justification::centred);
    }

    // Live zone routing remains internal; the obsolete floating zone window is not shown.


}

void GalaxyHunterOneEditor::paintOverChildren(juce::Graphics& g) {
    const auto& palette = themePalette();
    const float scaleX = getWidth() / 1600.0f;
    const float scaleY = getHeight() / 704.0f;
    const float ox = (getWidth() - 1600.0f * scaleX) * 0.5f;
    const float oy = (getHeight() - 704.0f * scaleY) * 0.5f;
    g.addTransform(juce::AffineTransform(scaleX,0.0f,ox,0.0f,scaleY,oy));
    const std::pair<float,float> mixerRows[]={{112,18},{131,16},{149,27},{333,32},{367,19},{388,19},{408,37}};
    for(size_t r=0;r<7;++r){juce::Rectangle<float> a(478,mixerRows[r].first,1052,mixerRows[r].second);g.setColour((r%2==0?palette.accent:palette.parameterAccent).withAlpha(0.045f));g.fillRoundedRectangle(a,3);g.setColour(palette.panelEdge.withAlpha(0.16f));g.drawRoundedRectangle(a,3,0.55f);}
    // TEMPO SYNC label directly underneath its toggle button; LED sync dot and BPM display on the right side of ARRANGER STYLES.
    g.setColour(palette.secondaryText.withAlpha(0.96f));
    g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
    g.drawText("TEMPO SYNC", 304, 412, 76, 12, juce::Justification::centred);
    const bool syncActive = processor.dawSync.load();
    if (syncActive) {
        g.setColour(juce::Colour(0xff32d583).withAlpha(0.28f));
        g.fillEllipse(365.0f, 395.0f, 14.0f, 14.0f);
    }
    g.setColour(syncActive ? juce::Colour(0xff32d583) : juce::Colour(0xff718096));
    g.fillEllipse(368.0f, 398.0f, 8.0f, 8.0f);

    // Horizontal blue divider lines are replaced by full-width highlighted row fields.
    // Three-digit red 7-segment LED tempo display, with dark inactive segments.
    {
        const int bpm = juce::jlimit(40, 260, juce::roundToInt(processor.tempoBPM.load()));
        const int digits[3] = { bpm / 100, (bpm / 10) % 10, bpm % 10 };
        static constexpr bool segments[10][7] = {
            {true,true,true,true,true,true,false}, {false,true,true,false,false,false,false},
            {true,true,false,true,true,false,true}, {true,true,true,true,false,false,true},
            {false,true,true,false,false,true,true}, {true,false,true,true,false,true,true},
            {true,false,true,true,true,true,true}, {true,true,true,false,false,false,false},
            {true,true,true,true,true,true,true}, {true,true,true,true,false,true,true}
        };
        const float dx = 386.0f, dy = 393.0f, digitW = 8.5f, digitH = 15.0f, gap = 1.5f;
        const juce::Rectangle<float> display(dx - 2.5f, dy - 2.5f, 33.5f, 20.0f);
        g.setColour(juce::Colour(0xff08090a));
        g.fillRoundedRectangle(display, 4.0f);
        g.setColour(juce::Colour(0xff4a1717));
        g.drawRoundedRectangle(display, 4.0f, 1.2f);
        for (int d = 0; d < 3; ++d) {
            const float x = dx + d * (digitW + gap);
            const juce::Rectangle<float> segs[7] = {
                {x+1.5f,dy,5.5f,1.5f}, {x+6.5f,dy+1.0f,1.5f,5.0f},
                {x+6.5f,dy+8.5f,1.5f,5.0f}, {x+1.5f,dy+13.5f,5.5f,1.5f},
                {x,dy+8.5f,1.5f,5.0f}, {x,dy+1.0f,1.5f,5.0f},
                {x+1.5f,dy+6.75f,5.5f,1.5f}
            };
            for (int s = 0; s < 7; ++s) {
                g.setColour(segments[digits[d]][s] ? juce::Colour(0xffff2929) : juce::Colour(0xff351313));
                g.fillRoundedRectangle(segs[s], 1.5f);
                if (segments[digits[d]][s]) {
                    g.setColour(juce::Colour(0xffff5555).withAlpha(0.28f));
                    g.drawRoundedRectangle(segs[s].expanded(1.0f), 2.0f, 1.0f);
                }
            }
        }
        g.setColour(juce::Colour(0xffff5555));
        g.setFont(juce::Font(juce::FontOptions(8.0f).withStyle("Bold")));
        g.drawText("BPM", 384, 376, 34, 11, juce::Justification::centred);
    }
    {
        const auto triangle = [&g](juce::Rectangle<float> r, bool up) {
            juce::Path p;
            if (up) { p.startNewSubPath(r.getCentreX(), r.getY()); p.lineTo(r.getRight(), r.getBottom()); p.lineTo(r.getX(), r.getBottom()); }
            else { p.startNewSubPath(r.getX(), r.getY()); p.lineTo(r.getRight(), r.getY()); p.lineTo(r.getCentreX(), r.getBottom()); }
            p.closeSubPath();
            g.setColour(juce::Colour(0xffff3030)); g.fillPath(p);
        };
        triangle({429.0f, 393.0f, 7.0f, 4.5f}, true);
        triangle({429.0f, 408.0f, 7.0f, 4.5f}, false);
    }
    if (tempoSlider.isMouseButtonDown()) {
        const auto popup = juce::Rectangle<float>(380.0f, 420.0f, 42.0f, 18.0f);
        g.setColour(juce::Colour(0xff080b10));
        g.fillRoundedRectangle(popup, 4.0f);
        g.setColour(juce::Colour(0xffff3030));
        g.drawRoundedRectangle(popup, 4.0f, 1.6f);
        g.setColour(juce::Colours::white);
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        g.drawText(juce::String(juce::roundToInt(tempoSlider.getValue())), popup.toNearestInt(), juce::Justification::centred);
    }
}

void GalaxyHunterOneEditor::mouseDown(const juce::MouseEvent& e) {
    // The BPM display is painted into the editor; double-click it for manual entry.
    if (e.getNumberOfClicks() < 2) return;
    const float sx = getWidth() / 1600.0f;
    const float sy = getHeight() / 704.0f;
    if (sx <= 0.0f || sy <= 0.0f) return;
    const float vx = e.position.x / sx;
    const float vy = e.position.y / sy;
    if (vx < 380.0f || vx > 422.0f || vy < 386.0f || vy > 416.0f) return;
    juce::Component::SafePointer<GalaxyHunterOneEditor> safeThis(this);
    auto* dialog = new juce::AlertWindow("Set tempo", "Enter tempo in BPM (40-260).",
                                         juce::AlertWindow::NoIcon, this);
    dialog->addTextEditor("bpm", juce::String(juce::roundToInt(processor.tempoBPM.load())), "BPM");
    dialog->addButton("APPLY", 1, juce::KeyPress(juce::KeyPress::returnKey));
    dialog->addButton("CANCEL", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    dialog->enterModalState(true, juce::ModalCallbackFunction::create(
        [safeThis, dialog](int result) {
            if (safeThis == nullptr || result != 1) return;
            const double bpm = dialog->getTextEditorContents("bpm").getDoubleValue();
            if (std::isfinite(bpm) && bpm >= 40.0 && bpm <= 260.0)
                safeThis->tempoSlider.setValue(bpm, juce::sendNotification);
            else
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                    "INVALID TEMPO", "Enter a tempo from 40 to 260 BPM.");
        }), true);
}

void GalaxyHunterOneEditor::rebuildVisibleSectionTiles() {
    for (auto& tile : partTiles) tile = {};
    visibleSectionCount = 0;

    constexpr float x = 78.0f;
    constexpr float y = 226.0f;
    constexpr float tileWidth = 88.0f;
    constexpr float gapX = 1.0f;
    constexpr float gapY = 1.0f;
    constexpr float tileHeight = 24.0f;
    const float virtualHeight = 704.0f;
    const float scale = juce::jmin(getWidth() / 1600.0f, getHeight() / virtualHeight);
    const float offsetX = (getWidth() - 1600.0f * scale) * 0.5f;
    const float offsetY = (getHeight() - virtualHeight * scale) * 0.5f;

    auto placeTile = [&](SectionType section, int row, int col) {
        const int index = static_cast<int>(section);
        auto& button = sectionButtons[static_cast<size_t>(index)];
        const bool available = processor.styleParser.hasSection(section);
        button.setVisible(available);
        if (!available) return;
        const float tileX = x + col * (tileWidth + gapX);
        const float tileY = y + row * (tileHeight + gapY);
        if (visibleSectionCount < static_cast<int>(partTiles.size())) {
            partTiles[static_cast<size_t>(visibleSectionCount)] = { tileX, tileY, tileWidth, tileHeight };
            visibleSectionTypes[static_cast<size_t>(visibleSectionCount)] = section;
            ++visibleSectionCount;
        }
        const auto fullName = getSectionName(section);
        button.setButtonText(fullName.toUpperCase());
        button.setTooltip("Play " + fullName);
        button.setBounds(
            juce::roundToInt(offsetX + tileX * scale),
            juce::roundToInt(offsetY + tileY * scale),
            juce::jmax(1, juce::roundToInt(tileWidth * scale)),
            juce::jmax(1, juce::roundToInt(tileHeight * scale)));
        button.getProperties().set("activeSection", static_cast<int>(processor.currentSection) == index);
    };

    // Row 0: INTRO 1..3 (optional Outro4 in slot 3 if style provides 4 endings)
    placeTile(SectionType::Intro1, 0, 0);
    placeTile(SectionType::Intro2, 0, 1);
    placeTile(SectionType::Intro3, 0, 2);
    // Row 1: MAIN A..D
    placeTile(SectionType::MainA, 1, 0);
    placeTile(SectionType::MainB, 1, 1);
    placeTile(SectionType::MainC, 1, 2);
    placeTile(SectionType::MainD, 1, 3);
    // Row 2: FILL A..D
    placeTile(SectionType::FillA, 2, 0);
    placeTile(SectionType::FillB, 2, 1);
    placeTile(SectionType::FillC, 2, 2);
    placeTile(SectionType::FillD, 2, 3);
    // Row 3: ENDING 1..3 + BREAK in one row (if style also has Outro4, put it in Row 0 col 3)
    placeTile(SectionType::Outro1, 3, 0);
    placeTile(SectionType::Outro2, 3, 1);
    placeTile(SectionType::Outro3, 3, 2);
    placeTile(SectionType::Break,  3, 3);
    placeTile(SectionType::Outro4, 0, 3);
}

void GalaxyHunterOneEditor::resized() {
    const float virtH = 704.0f;
    const float scale = juce::jmin(getWidth() / 1600.0f, getHeight() / virtH);
    const float scaleX = scale;
    const float scaleY = scale;
    const float ox = (getWidth() - 1600.0f * scale) * 0.5f;
    const float oy = (getHeight() - virtH * scale) * 0.5f;
    auto toScreen = [&](float px, float py, float pw, float ph) {
        return juce::Rectangle<int>(juce::roundToInt(ox + px * scaleX), juce::roundToInt(oy + py * scaleY),
                                    juce::jmax(1, juce::roundToInt(pw * scaleX)), juce::jmax(1, juce::roundToInt(ph * scaleY)));
    };

    for (int i = 0; i < 24; ++i) {
        trackNameLabels[i].setVisible(false);
        trackToneLabels[i].setVisible(false);
        soloButtons[i].setVisible(false);
        muteButtons[i].setVisible(false);
        soloButtonLabels[i].setVisible(false);
        muteButtonLabels[i].setVisible(false);
        volSliders[i].setVisible(false);
        volumeValueLabels[i].setVisible(false);
        panSliders[i].setVisible(false);
        panValueLabels[i].setVisible(false);
        octaveDownButtons[i].setVisible(false);
        octaveUpButtons[i].setVisible(false);
        pluginSelectButtons[i].setVisible(false);
        pluginOpenButtons[i].setVisible(false);
    }
    for (int layer = 0; layer < 3; ++layer) {
        soloSecondarySelectButtons[layer].setVisible(false);
        soloSecondaryOpenButtons[layer].setVisible(false);
    }

    // Screen 1 section tiles are rebuilt from the currently loaded style.
    rebuildVisibleSectionTiles();

    // Dynamic section buttons are positioned and shown by rebuildVisibleSectionTiles().

    breakBtnRect = {};
    startStopBtn.setBounds(toScreen(78.0f, 338.0f, 88.0f, 28.0f));
    panicBtn.setBounds(toScreen(170.0f, 338.0f, 88.0f, 28.0f));
    chordModeButton.setBounds(toScreen(262.0f, 338.0f, 88.0f, 28.0f));
    startModeButton.setBounds(toScreen(354.0f, 338.0f, 88.0f, 28.0f));
    transportPlayRect = {};
    transportStopRect = {};
    dawSyncButton.setButtonText("");
    dawSyncButton.setBounds(toScreen(326.0f, 395.0f, 32.0f, 14.0f));
    tempoSlider.setBounds(toScreen(382.0f, 389.0f, 40.0f, 24.0f));
    tempoUpButton.setBounds(toScreen(424.0f, 389.0f, 20.0f, 13.0f));
    tempoDownButton.setBounds(toScreen(424.0f, 404.0f, 20.0f, 13.0f));
    tempoUpButton.setAlpha(0.0f);
    tempoDownButton.setAlpha(0.0f);

    // Keep the interactive controls aligned with the two painted wheel wells.
    pitchWheelSlider.setBounds(toScreen(23.0f, 534.0f, 30.0f, 154.0f));
    modulationWheelSlider.setBounds(toScreen(77.0f, 534.0f, 30.0f, 154.0f));

    // SELECT STYLE sits inside the ARRANGER STATUS card with its caption painted to the left.
    loadStyBtn.setButtonText("");
    loadStyBtn.setBounds(toScreen(392.0f, 132.0f, 44.0f, 18.0f));
    // Compact single-row utility strip; plugin scanning lives inside OPTIONS.
    const float topY = 18.0f, topH = 30.0f;
    loadSelectedVstiBtn.setButtonText("LOAD VST INSTRUMENTS");
    loadDrumsVstiBtn.setButtonText("LOAD VST DRUMS");
    globalTransposeUpButton.setBounds(toScreen(906.0f, topY, 28.0f, 22.0f));
    globalTransposeDownButton.setBounds(toScreen(938.0f, topY, 28.0f, 22.0f));
    globalTransposeLabel.setBounds(toScreen(870.0f, topY + 24.0f, 132.0f, 13.0f));
    showVstiStatusBtn.setBounds(toScreen(1012.0f, topY, 108.0f, topH));
    loadSelectedVstiBtn.setBounds(toScreen(1130.0f, topY, 136.0f, topH));
    loadDrumsVstiBtn.setBounds(toScreen(1276.0f, topY, 110.0f, topH));
    vstOptionsBtn.setBounds(toScreen(1396.0f, topY, 86.0f, topH));
    skinButton.setBounds(toScreen(1498.0f, topY + 6.0f, 90.0f, 18.0f));
    scanPluginsBtn.setVisible(false);
    scanStatusLabel.setBounds(toScreen(1190.0f, 99.0f, 398.0f, 14.0f));

    // Single combined mixer; the former bank-switch buttons are no longer displayed.
    arrangerMixerBtn.setVisible(false);
    soloSoundsBtn.setVisible(false);

    // Obsolete L1/L2/L3 enable, VST and track-routing controls were removed from the GUI.

    // Combined mixer with a fixed left-hand label rail.
    const int activeCount = getActiveStyleTrackCount() + 3;
    const float mixX = 564.0f, mixY = 112.0f, mixW = 962.0f, mixH = 330.0f;
    const float colW = mixW / static_cast<float>(juce::jmax(1, activeCount));
    for (int i = 0; i < activeCount; ++i) {
        const int trk = getBoundTrackForSlot(i);
        const float tx = mixX + i * colW;
        trackNameLabels[i].setVisible(true);
        trackToneLabels[i].setVisible(true);
        const int arrangerCount = getActiveStyleTrackCount();
        const bool isArranger = i < arrangerCount;
        const juce::String lbl = isArranger
            ? styleTrackLabels[static_cast<size_t>(i)].upToFirstOccurrenceOf("\n", false, false)
            : juce::String("L") + juce::String(i - arrangerCount + 1);
        juce::String toneName;
        if (isArranger) {
            toneName = styleTrackLabels[static_cast<size_t>(i)].fromFirstOccurrenceOf("\n", false, false);
        } else {
            const int layer = juce::jlimit(0, 2, i - arrangerCount);
            const int secTrk = juce::jlimit(0, 7, processor.soloZoneSecondaryTrack[static_cast<size_t>(layer)].load());
            const auto primName = processor.tracks[trk].hostedPluginName;
            const auto secName = processor.tracks[secTrk].hostedPluginName;
            const bool hasPrim = primName.isNotEmpty() && !primName.equalsIgnoreCase("INT");
            const bool hasSec = (secTrk != trk) && secName.isNotEmpty() && !secName.equalsIgnoreCase("INT");
            if (hasPrim && hasSec) toneName = primName + " + " + secName;
            else if (hasPrim) toneName = primName;
            else if (hasSec) toneName = secName;
            else toneName = "EMPTY";
        }
        trackNameLabels[i].setText(lbl, juce::dontSendNotification);
        trackToneLabels[i].setText(toneName, juce::dontSendNotification);
        trackNameLabels[i].setBounds(toScreen(tx + 2.0f, mixY + 1.0f, colW - 4.0f, 18.0f));
        trackToneLabels[i].setBounds(toScreen(tx + 2.0f, mixY + 19.0f, colW - 4.0f, 16.0f));
        const float buttonHalfWidth = (colW - 10.0f) * 0.5f;
        const float toggleW = 20.0f;
        const float toggleH = 12.0f;
        const float soloX = tx + 4.0f + (buttonHalfWidth - toggleW) * 0.5f;
        const float muteX = tx + 6.0f + buttonHalfWidth + (buttonHalfWidth - toggleW) * 0.5f;
        soloButtons[i].setVisible(true);
        soloButtons[i].setToggleState(processor.tracks[trk].solo.load(), juce::dontSendNotification);
        soloButtons[i].setBounds(toScreen(soloX, mixY + 38.0f, toggleW, toggleH));
        soloButtonLabels[i].setVisible(true);
        soloButtonLabels[i].setBounds(toScreen(soloX, mixY + 52.0f, toggleW, 11.0f));
        muteButtons[i].setVisible(true);
        muteButtons[i].setToggleState(processor.tracks[trk].muted.load(), juce::dontSendNotification);
        muteButtons[i].setBounds(toScreen(muteX, mixY + 38.0f, toggleW, toggleH));
        muteButtonLabels[i].setVisible(true);
        muteButtonLabels[i].setBounds(toScreen(muteX, mixY + 52.0f, toggleW, 11.0f));
        volSliders[i].setVisible(true);
        volSliders[i].setValue(processor.tracks[trk].volume.load(), juce::dontSendNotification);
        volumeValueLabels[i].setVisible(true);
        volumeValueLabels[i].setText(juce::String(juce::roundToInt(volSliders[i].getValue() * 127.0)), juce::dontSendNotification);
        volumeValueLabels[i].setBounds(toScreen(tx + 2.0f, mixY + 207.0f, colW - 4.0f, 9.0f));
        if (isArranger) {
            const int channel = trk - 8;
            const int program = processor.styleParser.channelPrograms[static_cast<size_t>(channel)];
            const int styleVolume = processor.styleParser.channelVolumes[static_cast<size_t>(channel)];
            volSliders[i].setTooltip("MIDI CH " + juce::String(channel + 1)
                + " | Program Change: " + (program >= 0 ? gmProgramName(program) : juce::String("not set"))
                + " | Style CC7 Volume: " + (styleVolume >= 0 ? juce::String(styleVolume) : juce::String("not set")));
        } else {
            volSliders[i].setTooltip("Solo layer volume");
        }
        // Match the Volume fader's top edge and 133 px height to its LED ladder.
        volSliders[i].setBounds(toScreen(tx + 5.0f, mixY + 75.0f, colW - 19.0f, 133.0f));
        panSliders[i].setVisible(true);
        panSliders[i].setValue(processor.tracks[trk].pan.load() * 64.0, juce::dontSendNotification);
        panValueLabels[i].setVisible(false);
        panSliders[i].setBounds(toScreen(tx + 4.0f, mixY + 216.0f, colW - 8.0f, 28.0f));
        octaveDownButtons[i].setVisible(true);octaveUpButtons[i].setVisible(true);
        const float tw=juce::jmax(12.0f,(colW-10.0f)*0.5f);
        octaveDownButtons[i].setBounds(toScreen(tx+3.0f,mixY+255.0f,tw,18.0f));
        octaveUpButtons[i].setBounds(toScreen(tx+5.0f+tw,mixY+255.0f,tw,18.0f));
        pluginSelectButtons[i].setVisible(true);
        pluginSelectButtons[i].setButtonText(processor.tracks[trk].hostedPluginName);
        pluginSelectButtons[i].setBounds(toScreen(tx + 25.0f, mixY + 276.0f, juce::jmax(1.0f, colW - 28.0f), 18.0f));
        pluginOpenButtons[i].setVisible(true);
        pluginOpenButtons[i].setBounds(toScreen(tx + 3.0f, mixY + 276.0f, 20.0f, 18.0f));
        styleEditButtons[i].setVisible(isArranger);
        if (isArranger) {
            const int sourceIndex = styleTrackIndices[static_cast<size_t>(i)];
            const bool hasChannel = sourceIndex >= 8 && sourceIndex <= 23;
            styleEditButtons[i].setEnabled(hasChannel);
            const float editW = juce::jmax(18.0f, (colW - 6.0f) * 0.5f);
            const float editX = tx + (colW - editW) * 0.5f;
            styleEditButtons[i].setBounds(toScreen(editX, mixY + 306.0f, editW, 18.0f));
        } else {
            styleEditButtons[i].setEnabled(false);
            styleEditButtons[i].setBounds(0, 0, 0, 0);
            const int layer = juce::jlimit(0, 2, i - arrangerCount);
            const int secTrk = juce::jlimit(0, 7, processor.soloZoneSecondaryTrack[static_cast<size_t>(layer)].load());
            soloSecondaryOpenButtons[layer].setVisible(true);
            soloSecondaryOpenButtons[layer].setBounds(toScreen(tx + 3.0f, mixY + 298.0f, 20.0f, 18.0f));
            soloSecondarySelectButtons[layer].setVisible(true);
            soloSecondarySelectButtons[layer].setButtonText(processor.tracks[secTrk].hostedPluginName);
            soloSecondarySelectButtons[layer].setBounds(toScreen(tx + 25.0f, mixY + 298.0f,
                                                                 juce::jmax(1.0f, colW - 28.0f), 18.0f));
        }
    }


    // The left rail carries only the STYLE EDITOR caption; each arranger track owns its button.
    styleEditorLabel.setBounds(toScreen(479.0f, 408.0f, 78.0f, 37.0f));

    // Six-octave keyboard: C2 through B7 (42 white keys), raised toward the upper panel. Widening the window
    // increases key width instead of extending past MIDI 108 and duplicating notes.
    pianoKeyboard.setKeySpan(36, 42);
    splitPointMarker.setKeySpan(36, 42);
    {
        std::array<int, 3> lows{}, highs{};
        for (int i = 0; i < 3; ++i) {
            lows[static_cast<size_t>(i)] = processor.soloLayerLow[static_cast<size_t>(i)].load();
            highs[static_cast<size_t>(i)] = processor.soloLayerHigh[static_cast<size_t>(i)].load();
        }
        pianoKeyboard.setSoloLayerRanges(processor.splitPoint.load(), lows, highs);
    }
    const auto kbRect = toScreen(148.0f, 520.0f, 1404.0f, 184.0f);
    pianoKeyboard.setVisible(true);
    splitPointMarker.setVisible(true);
    pianoKeyboard.setBounds(kbRect);
    const auto markerRect = toScreen(148.0f, 456.0f, 1404.0f, 54.0f);
    splitPointMarker.setBounds(markerRect.getX(), markerRect.getY(),
                                markerRect.getWidth(), juce::jmax(18, kbRect.getY() - markerRect.getY() - juce::roundToInt(6.0f * scaleY)));
    {
        std::array<int, 3> lows{}, highs{};
        for (int i = 0; i < 3; ++i) {
            lows[static_cast<size_t>(i)] = processor.soloLayerLow[static_cast<size_t>(i)].load();
            highs[static_cast<size_t>(i)] = processor.soloLayerHigh[static_cast<size_t>(i)].load();
        }
        splitPointMarker.setLayerRanges(processor.splitPoint.load(), lows, highs);
    }
}
