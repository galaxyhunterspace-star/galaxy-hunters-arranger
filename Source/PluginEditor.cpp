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
    // Skin 0: brushed-silver hardware, dark control wells and blue illumination.
    static const EditorPalette silver{
        juce::Colour(0xff16a8ff),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff303438),
        juce::Colour(0xff303438),
        juce::Colour(0xff303438),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3)
    };
    // Skin 1: graphite-black chassis, glass panels and intense cyan/blue neon.
    static const EditorPalette neon{
        juce::Colour(0xff00bfff),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff303438),
        juce::Colour(0xff303438),
        juce::Colour(0xff303438),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3),
        juce::Colour(0xff9da0a3)
    };
    return gArrangerSkin == 0 ? silver : neon;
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
    if (static_cast<bool>(button.getProperties()["squareSectionTile"]))
        return 0.0f;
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

// Generate the neon hardware variant from the same detailed source artwork.
// Warm, saturated indicator pixels are shifted to cyan; neutral metal,
// antialiasing, alpha edges and the original cast shadows are preserved.
juce::Image recolourWarmHardwareAccents(const juce::Image& source) {
    if (!source.isValid())
        return {};
    auto result = source.createCopy();
    for (int y = 0; y < result.getHeight(); ++y) {
        for (int x = 0; x < result.getWidth(); ++x) {
            const auto pixel = result.getPixelAt(x, y);
            if (pixel.getAlpha() < 0.02f || pixel.getSaturation() < 0.38f)
                continue;
            const float hue = pixel.getHue();
            if (hue >= 0.045f && hue <= 0.19f) {
                result.setPixelAt(x, y, juce::Colour::fromHSV(
                    0.535f, juce::jlimit(0.0f, 1.0f, pixel.getSaturation() * 1.08f),
                    pixel.getBrightness(), pixel.getAlpha()));
            }
        }
    }
    return result;
}
}

Pa1000LookAndFeel::Pa1000LookAndFeel()
    : panelTextureDark(decodeEmbeddedPng(BinaryData::brushed_panel_dark_png, BinaryData::brushed_panel_dark_pngSize)),
      panelTextureLight(decodeEmbeddedPng(BinaryData::brushed_panel_light_png, BinaryData::brushed_panel_light_pngSize)),
      hardwareButtonImage(decodeEmbeddedPng(BinaryData::neon_button_wide_png, BinaryData::neon_button_wide_pngSize)),
      hardwareButtonSmallImage(decodeEmbeddedPng(BinaryData::neon_button_narrow_png, BinaryData::neon_button_narrow_pngSize)),
      hardwareButtonImageSilver(decodeEmbeddedPng(BinaryData::hardware_button_light_png, BinaryData::hardware_button_light_pngSize)),
      hardwareButtonSmallImageSilver(decodeEmbeddedPng(BinaryData::hardware_button_small_png, BinaryData::hardware_button_small_pngSize)),
      rotaryKnobImage(decodeEmbeddedPng(BinaryData::hardware_knob_user_png, BinaryData::hardware_knob_user_pngSize)),
      verticalFaderCapImage(decodeEmbeddedPng(BinaryData::hardware_fader_user_png, BinaryData::hardware_fader_user_pngSize)),
      horizontalFaderCapImage(decodeEmbeddedPng(BinaryData::hardware_fader_user_horizontal_png, BinaryData::hardware_fader_user_horizontal_pngSize)),
      buttonWithShadowImage(decodeEmbeddedPng(BinaryData::button_with_shadow_png, BinaryData::button_with_shadow_pngSize)),
      knobWithShadowImage(decodeEmbeddedPng(BinaryData::knob_with_shadow_png, BinaryData::knob_with_shadow_pngSize)),
      panoramaKnobImage(decodeEmbeddedPng(BinaryData::gemini_knob_png, BinaryData::gemini_knob_pngSize)),
      faderWithShadowImage(decodeEmbeddedPng(BinaryData::fader_with_shadow_png, BinaryData::fader_with_shadow_pngSize)),
      pitchBenderWithShadowImage(decodeEmbeddedPng(BinaryData::pitch_bender_with_shadow_png, BinaryData::pitch_bender_with_shadow_pngSize)),
      modulationWithShadowImage(decodeEmbeddedPng(BinaryData::modulation_with_shadow_png, BinaryData::modulation_with_shadow_pngSize)),
      knobDownImage(decodeEmbeddedPng(BinaryData::knob_down_png, BinaryData::knob_down_pngSize)),
      knobMiddleImage(decodeEmbeddedPng(BinaryData::knob_middle_png, BinaryData::knob_middle_pngSize)),
      knobUpImage(decodeEmbeddedPng(BinaryData::knob_up_png, BinaryData::knob_up_pngSize)),
      startWithShadowImage(decodeEmbeddedPng(BinaryData::start_with_shadow_png, BinaryData::start_with_shadow_pngSize)),
      stopWithShadowImage(decodeEmbeddedPng(BinaryData::stop_with_shadow_png, BinaryData::stop_with_shadow_pngSize)) {
    rotaryKnobImageNeon = recolourWarmHardwareAccents(rotaryKnobImage);
    verticalFaderCapImageNeon = recolourWarmHardwareAccents(verticalFaderCapImage);
    horizontalFaderCapImageNeon = recolourWarmHardwareAccents(horizontalFaderCapImage);
}

void Pa1000LookAndFeel::releaseCachedImages() noexcept {
    panelTextureDark = {};
    panelTextureLight = {};
    hardwareButtonImage = {};
    hardwareButtonSmallImage = {};
    hardwareButtonImageSilver = {};
    hardwareButtonSmallImageSilver = {};
    rotaryKnobImage = {};
    rotaryKnobImageNeon = {};
    verticalFaderCapImage = {};
    verticalFaderCapImageNeon = {};
    horizontalFaderCapImage = {};
    horizontalFaderCapImageNeon = {};
    buttonWithShadowImage = {};
    knobWithShadowImage = {};
    panoramaKnobImage = {};
    faderWithShadowImage = {};
    pitchBenderWithShadowImage = {};
    modulationWithShadowImage = {};
    knobDownImage = {};
    knobMiddleImage = {};
    knobUpImage = {};
    startWithShadowImage = {};
    stopWithShadowImage = {};
}

const juce::Image& Pa1000LookAndFeel::getPanelTexture() const noexcept {
    return gArrangerSkin == 0 ? panelTextureLight : panelTextureDark;
}
const juce::Image& Pa1000LookAndFeel::getHardwareButtonImage() const noexcept {
    return buttonWithShadowImage;
}
const juce::Image& Pa1000LookAndFeel::getHardwareButtonSmallImage() const noexcept {
    return buttonWithShadowImage;
}
const juce::Image& Pa1000LookAndFeel::getRotaryKnobImage() const noexcept {
    return knobWithShadowImage;
}
const juce::Image& Pa1000LookAndFeel::getVerticalFaderCapImage() const noexcept {
    return faderWithShadowImage;
}
const juce::Image& Pa1000LookAndFeel::getHorizontalFaderCapImage() const noexcept {
    return faderWithShadowImage;
}

juce::Font Pa1000LookAndFeel::getTextButtonFont(juce::TextButton& button, int buttonHeight) {
    if (static_cast<bool>(button.getProperties()["largeOptionsText"])) {
        const float fontHeight = juce::jlimit(11.0f, 14.0f, static_cast<float>(buttonHeight) * 0.34f);
        return juce::Font(juce::FontOptions(fontHeight).withStyle("Bold"));
    }
    const float fontHeight = juce::jlimit(7.0f, 10.5f, static_cast<float>(buttonHeight) * 0.36f);
    return juce::Font(juce::FontOptions(fontHeight).withStyle("Bold"));
}

void Pa1000LookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                                       juce::Slider& slider) {
    const auto tip = slider.getTooltip();
    const bool pitch = tip.startsWithIgnoreCase("PITCH BEND");
    const bool modulation = tip.startsWithIgnoreCase("MODULATION");
    const bool panorama = tip.startsWithIgnoreCase("Pan:");
    const juce::Image& wheel = pitch ? pitchBenderWithShadowImage : modulationWithShadowImage;
    if (pitch || modulation) {
        if (!wheel.isValid()) return;
    } else if (panorama ? !panoramaKnobImage.isValid() : !knobWithShadowImage.isValid()) return;

    const auto centre = juce::Point<float>(x + width * 0.5f, y + height * 0.5f);
    if (pitch || modulation) {
        // The first skin uses the three supplied wheel-state PNGs at the exact
        // lower / neutral / upper positions. The second skin retains its original artwork.
        const juce::Image* stateImage = nullptr;
        if (gArrangerSkin == 0) {
            const double value = slider.getValue();
            const double minimum = slider.getMinimum();
            const double maximum = slider.getMaximum();
            const double range = juce::jmax(0.000001, maximum - minimum);
            const double position = juce::jlimit(0.0, 1.0, (value - minimum) / range);

            if (pitch) {
                // Pitch Bender has exactly three supplied visual states:
                // lower third, neutral middle third, and upper third.
                if (position < (1.0 / 3.0))
                    stateImage = &knobDownImage;
                else if (position > (2.0 / 3.0))
                    stateImage = &knobUpImage;
                else
                    stateImage = &knobMiddleImage;
            } else if (modulation) {
                // Modulation is a two-state control: lower half / upper half.
                stateImage = position < 0.5 ? &knobDownImage : &knobUpImage;
            }
        }
        if (stateImage != nullptr && stateImage->isValid()) {
            const auto stateBounds = juce::Rectangle<float>(
                static_cast<float>(x), static_cast<float>(y),
                static_cast<float>(width), static_cast<float>(height));
            const auto imageBounds = fitImageToBounds(*stateImage, stateBounds);
            g.drawImage(*stateImage, imageBounds, juce::RectanglePlacement::centred);
            return;
        }

        // Fallback artwork is used only if one of the supplied state PNGs is unavailable.
        const float travel = juce::jlimit(-1.0f, 1.0f,
            static_cast<float>(sliderPosProportional) * 2.0f - 1.0f);
        const float drawW = static_cast<float>(width) * 0.98f;
        const float nativeAspect = static_cast<float>(wheel.getHeight()) / static_cast<float>(wheel.getWidth());
        const float drawH = juce::jmin(drawW * nativeAspect, static_cast<float>(height) * 0.98f);
        const int dx = juce::roundToInt(centre.x - drawW * 0.5f);
        const int dy = juce::roundToInt(centre.y - drawH * 0.5f);
        g.drawImageWithin(wheel, dx, dy, juce::roundToInt(drawW), juce::roundToInt(drawH),
                          juce::RectanglePlacement::centred);
        const auto face = juce::Rectangle<int>(
            juce::roundToInt(wheel.getWidth() * 0.16f),
            juce::roundToInt(wheel.getHeight() * 0.24f),
            juce::roundToInt(wheel.getWidth() * 0.68f),
            juce::roundToInt(wheel.getHeight() * 0.52f));
        auto movingFace = wheel.getClippedImage(face);
        const int shiftY = juce::roundToInt(travel * drawH * 0.16f);
        g.saveState();
        g.reduceClipRegion(x, y, width, height);
        g.drawImageWithin(movingFace, dx + juce::roundToInt(drawW * 0.16f),
            dy + juce::roundToInt(drawH * 0.24f) + shiftY,
            juce::roundToInt(drawW * 0.68f), juce::roundToInt(drawH * 0.52f),
            juce::RectanglePlacement::centred);
        g.restoreState();
        return;
    }

    // Give the panorama control a taller component viewport while keeping the blue ring at its original diameter.
    // The extra vertical space prevents JUCE's component clip from cutting off the glow at the top and bottom.
    const float side = panorama
        ? juce::jmin(static_cast<float>(width), static_cast<float>(height) * 0.75f)
        : juce::jmin(static_cast<float>(width), static_cast<float>(height)) * 1.015f;
    const auto bounds = juce::Rectangle<float>(centre.x - side * 0.5f, centre.y - side * 0.5f, side, side);
    const auto& rotaryImage = panorama ? panoramaKnobImage : knobWithShadowImage;
    const auto faceBounds = fitImageToBounds(rotaryImage, bounds);

    if (panorama) {
        // Keep the supplied gala.png artwork as the final/topmost knob layer.
        // The blue position arc sits just outside the image edge, so it remains visible.
        const float ledRadius = side * 0.56f;
        const float zeroAngle = -juce::MathConstants<float>::halfPi;
        const float position = juce::jlimit(0.0f, 1.0f,
            static_cast<float>((slider.getValue() - slider.getMinimum())
                / juce::jmax(0.000001, slider.getMaximum() - slider.getMinimum())));
        const float sweepAngle = (position - 0.5f) * (rotaryEndAngle - rotaryStartAngle);
        const float currentAngle = zeroAngle + sweepAngle;
        const auto panLedColour = juce::Colour(0xff1844ad);

        if (std::abs(slider.getValue()) > 0.005) {
            juce::Path activeArc;
            constexpr int arcSegments = 96;
            for (int segment = 0; segment <= arcSegments; ++segment) {
                const float t = static_cast<float>(segment) / static_cast<float>(arcSegments);
                const float angle = zeroAngle + sweepAngle * t;
                const juce::Point<float> point(
                    centre.x + std::cos(angle) * ledRadius,
                    centre.y + std::sin(angle) * ledRadius);
                if (segment == 0) activeArc.startNewSubPath(point);
                else activeArc.lineTo(point);
            }
            // Soft light-cyan bloom beneath the saturated blue LED arc.
            // Several broad, low-alpha strokes create a smooth glow without
            // washing out the crisp central indicator.
            const auto panGlowColour = juce::Colour(0xff79dfff);
            g.setColour(panGlowColour.withAlpha(0.10f));
            g.strokePath(activeArc, juce::PathStrokeType(side * 0.16f,
                juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(panGlowColour.withAlpha(0.16f));
            g.strokePath(activeArc, juce::PathStrokeType(side * 0.105f,
                juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(panGlowColour.withAlpha(0.24f));
            g.strokePath(activeArc, juce::PathStrokeType(side * 0.055f,
                juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            // Crisp saturated blue core remains visible over the glow.
            g.setColour(panLedColour.withAlpha(0.98f));
            g.strokePath(activeArc, juce::PathStrokeType(side * 0.026f,
                juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            const juce::Point<float> endpoint(
                centre.x + std::cos(currentAngle) * ledRadius,
                centre.y + std::sin(currentAngle) * ledRadius);
            g.setColour(panGlowColour.withAlpha(0.22f));
            g.fillEllipse(endpoint.x - side * 0.085f, endpoint.y - side * 0.085f,
                          side * 0.17f, side * 0.17f);
            g.setColour(panLedColour);
            g.fillEllipse(endpoint.x - side * 0.04f, endpoint.y - side * 0.04f,
                          side * 0.08f, side * 0.08f);
        }

        const juce::Point<float> zeroPoint(
            centre.x + std::cos(zeroAngle) * ledRadius,
            centre.y + std::sin(zeroAngle) * ledRadius);
        g.setColour(panLedColour.withAlpha(0.45f));
        g.fillEllipse(zeroPoint.x - side * 0.03f, zeroPoint.y - side * 0.03f,
                      side * 0.06f, side * 0.06f);

        // Layer order: the dynamic pan ring is at the bottom, followed by a
        // procedurally drawn fixed shadow falling straight down (six o'clock).
        const float knobSide = side * 0.92f;
        const juce::Rectangle<float> knobBounds(
            centre.x - knobSide * 0.5f, centre.y - knobSide * 0.5f,
            knobSide, knobSide);

        // Build a soft, directional cast shadow from translucent ellipses.
        // Its upper half sits behind the knob; the lower edge remains visible.
        g.setOpacity(1.0f);
        for (int layer = 18; layer >= 0; --layer) {
            const float t = static_cast<float>(layer) / 18.0f;
            const float shadowWidth = knobSide * (0.62f + 0.34f * t);
            const float shadowHeight = knobSide * (0.10f + 0.15f * t);
            const float shadowX = centre.x;
            const float shadowY = centre.y + knobSide * (0.43f + 0.055f * t);
            const float alpha = 0.006f + 0.018f * (1.0f - t);
            g.setColour(juce::Colours::black.withAlpha(alpha));
            g.fillEllipse(shadowX - shadowWidth * 0.5f,
                          shadowY - shadowHeight * 0.5f,
                          shadowWidth, shadowHeight);
        }

        // The knob is the topmost layer; only this artwork rotates with the pan value.
        g.saveState();
        g.setOpacity(1.0f);
        g.addTransform(juce::AffineTransform::rotation(sweepAngle, centre.x, centre.y));
        g.drawImage(panoramaKnobImage, knobBounds, juce::RectanglePlacement::centred);
        g.restoreState();
        return;
    }

    // Non-panorama rotary controls retain their existing soft cast shadow and artwork.
    const float shadowCentreX = centre.x - side * 0.25f;
    const float shadowCentreY = bounds.getBottom() + side * 0.115f;
    for (int layer = 7; layer >= 0; --layer) {
        const float t = static_cast<float>(layer) / 7.0f;
        const float shadowW = side * (0.46f + 0.20f * t);
        const float shadowH = side * (0.08f + 0.10f * t);
        const float alpha = 0.105f * (1.0f - t) + 0.012f;
        g.setColour(juce::Colours::black.withAlpha(alpha));
        g.fillEllipse(shadowCentreX - shadowW * 0.5f,
                      shadowCentreY - shadowH * 0.5f,
                      shadowW, shadowH);
    }
    const float rotaryRange = rotaryEndAngle - rotaryStartAngle;
    const float rotaryAngle = rotaryStartAngle + sliderPosProportional * rotaryRange;
    g.saveState();
    g.addTransform(juce::AffineTransform::rotation(rotaryAngle, centre.x, centre.y));
    g.drawImage(rotaryImage, faceBounds, juce::RectanglePlacement::centred);
    g.restoreState();
}

int Pa1000LookAndFeel::getSliderThumbRadius(juce::Slider& slider) {
    const bool volumeFader = slider.getTooltip().startsWithIgnoreCase("MIDI CH ")
        || slider.getTooltip().startsWithIgnoreCase("Solo layer volume");
    return volumeFader ? 1 : juce::LookAndFeel_V4::getSliderThumbRadius(slider);
}

void Pa1000LookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                      float sliderPos, float, float,
                                      const juce::Slider::SliderStyle style, juce::Slider& slider) {
    const auto& palette = themePalette();
    const bool horizontal = style == juce::Slider::LinearHorizontal;
    const bool volumeFader = slider.getTooltip().startsWithIgnoreCase("MIDI CH ")
        || slider.getTooltip().startsWithIgnoreCase("Solo layer volume");
    const auto& capImage = horizontal ? getHorizontalFaderCapImage() : getVerticalFaderCapImage();

    if (horizontal) {
        const float left = static_cast<float>(x + 7);
        const float right = static_cast<float>(x + width - 7);
        const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
        const float px = juce::jlimit(left, right, sliderPos);
        g.setColour(juce::Colour(0xff9da0a3));
        g.fillRoundedRectangle(left, cy - 3.0f, right - left, 6.0f, 3.0f);
        g.setColour(juce::Colour(0xffe6e8e9));
        g.drawRoundedRectangle(left, cy - 3.0f, right - left, 6.0f, 3.0f, 1.0f);
        g.setColour(palette.accent.withAlpha(0.85f));
        g.fillRoundedRectangle(left, cy - 1.0f, juce::jmax(0.0f, px - left), 2.0f, 1.0f);
        const float capH = static_cast<float>(height) * 0.82f;
        const float aspect = capImage.isValid()
            ? static_cast<float>(capImage.getWidth()) / static_cast<float>(capImage.getHeight())
            : 1.7f;
        const float capW = juce::jmin(static_cast<float>(width) * 0.42f, capH * aspect);
        const juce::Rectangle<float> cap(px - capW * 0.5f, cy - capH * 0.5f, capW, capH);
        if (capImage.isValid())
            g.drawImageWithin(capImage, juce::roundToInt(cap.getX()), juce::roundToInt(cap.getY()),
                              juce::roundToInt(cap.getWidth()), juce::roundToInt(cap.getHeight()),
                              juce::RectanglePlacement::centred);
        return;
    }

    const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float top = volumeFader ? static_cast<float>(y + 1) : static_cast<float>(y + 4);
    const float bottom = volumeFader ? static_cast<float>(y + height - 1)
                                     : static_cast<float>(y + height - 4);
    const float travelTop = top;
    const float travelBottom = bottom;
    // Mixer fader guide: a single narrow black rail with fine calibration ticks.
    g.setColour(juce::Colour(0xff34383c));
    g.drawLine(cx, travelTop, cx, travelBottom, 1.8f);
    if (volumeFader) {
        g.setColour(juce::Colour(0xff34383c));
        constexpr int tickCount = 25;
        for (int tick = 0; tick <= tickCount; ++tick) {
            const float ty = travelTop + (travelBottom - travelTop) * static_cast<float>(tick) / tickCount;
            const bool midpoint = tick == tickCount / 2;
            const float tickW = midpoint ? 7.0f : ((tick % 4 == 0) ? 5.0f : 3.0f);
            g.drawLine(cx - 8.0f - tickW, ty, cx - 8.0f, ty, midpoint ? 1.4f : 0.8f);
        }
    }

    if (volumeFader)
        return; // Volume caps are painted by the parent after all children, outside the slider clip.

    const float proportion = static_cast<float>(const_cast<juce::Slider&>(slider).valueToProportionOfLength(slider.getValue()));
    const float capW = juce::jmin(static_cast<float>(width) * 0.82f, 76.0f);
    const float aspect = capImage.isValid()
        ? static_cast<float>(capImage.getHeight()) / static_cast<float>(capImage.getWidth())
        : 0.55f;
    const float capH = juce::jmin(static_cast<float>(height) * 0.40f, capW * aspect);
    const float thumbY = bottom - proportion * (bottom - top);
    const juce::Rectangle<float> cap(cx - capW * 0.5f, thumbY - capH * 0.5f, capW, capH);
    if (capImage.isValid())
        g.drawImageWithin(capImage, juce::roundToInt(cap.getX()), juce::roundToInt(cap.getY()),
                          juce::roundToInt(cap.getWidth()), juce::roundToInt(cap.getHeight()),
                          juce::RectanglePlacement::centred);
}


void Pa1000LookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                           const juce::Colour&, bool highlighted, bool down) {
    const bool shrinkPressed = static_cast<bool>(button.getProperties()["pressShrinkFive"])
        && (down || button.getToggleState()
            || static_cast<bool>(button.getProperties()["activeSection"]));
    if (shrinkPressed) {
        const auto centre = button.getLocalBounds().toFloat().getCentre();
        g.saveState();
        g.addTransform(juce::AffineTransform::translation(-centre.x, -centre.y)
            .scaled(0.95f).translated(centre.x, centre.y));
    }
    auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    const auto* textButton = dynamic_cast<const juce::TextButton*>(&button);
    const float captionHeight = textButton != nullptr ? getButtonCaptionBandHeight(*textButton) : 0.0f;
    bounds.removeFromTop(captionHeight);

    const juce::Image* image = &buttonWithShadowImage;
    if (static_cast<bool>(button.getProperties()["transportStartStop"]))
        image = static_cast<bool>(button.getProperties()["activeSection"])
            ? &stopWithShadowImage : &startWithShadowImage;

    const auto imageBounds = image->isValid() ? fitImageToBounds(*image, bounds) : bounds;
    if (image->isValid())
        g.drawImage(*image, imageBounds, juce::RectanglePlacement::centred);

    const auto cornerRadius = imageBounds.getHeight() * 0.16f;
    const bool red = static_cast<bool>(button.getProperties()["redPulse"])
                  || static_cast<bool>(button.getProperties()["redOutline"]);
    if (red) {
        g.setColour(juce::Colour(0xffff3030).withAlpha(
            static_cast<bool>(button.getProperties()["redPulse"]) ? 0.9f : 0.75f));
        g.drawRoundedRectangle(imageBounds.expanded(1.0f), cornerRadius, 2.5f);
    }
    if (static_cast<bool>(button.getProperties()["blueOutline"])) {
        const auto led = juce::Colour(0xff43c8ff);
        g.setColour(led.withAlpha(0.22f));
        g.drawRoundedRectangle(imageBounds.expanded(3.0f), cornerRadius + 2.0f, 5.0f);
        g.setColour(led.withAlpha(0.62f));
        g.drawRoundedRectangle(imageBounds.expanded(1.5f), cornerRadius + 1.0f, 2.8f);
        g.setColour(juce::Colour(0xffa6eaff));
        g.drawRoundedRectangle(imageBounds, cornerRadius, 1.15f);
    }
    // Hover is intentionally visually neutral: keep the supplied button artwork
    // and the explicit active/pressed outlines, but never draw a white hover frame.
    juce::ignoreUnused(highlighted);
    if (shrinkPressed) g.restoreState();
}

void Pa1000LookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button,
                                       bool highlighted, bool down) {
    const bool shrinkPressed = static_cast<bool>(button.getProperties()["pressShrinkFive"])
        && (down || button.getToggleState()
            || static_cast<bool>(button.getProperties()["activeSection"]));
    const auto text = button.getButtonText();
    const bool isArrow = (text == juce::String::charToString(0x25B2)
                       || text == juce::String::charToString(0x25BC));
    const float captionHeight = getButtonCaptionBandHeight(button);

    if (static_cast<bool>(button.getProperties()["squareSectionTile"])) {
        if (shrinkPressed) {
            const auto centre = button.getLocalBounds().toFloat().getCentre();
            g.saveState();
            g.addTransform(juce::AffineTransform::translation(-centre.x, -centre.y)
                .scaled(0.95f).translated(centre.x, centre.y));
        }
        auto textColour = (button.getToggleState()
            || static_cast<bool>(button.getProperties()["activeSection"]))
            ? juce::Colour(0xff67e8f9) : button.findColour(
                button.getToggleState() ? juce::TextButton::textColourOnId
                                        : juce::TextButton::textColourOffId);
        if (highlighted) textColour = textColour.brighter(0.12f);
        if (down) textColour = textColour.darker(0.1f);
        if (!button.isEnabled()) textColour = textColour.withMultipliedAlpha(0.5f);
        g.setColour(textColour);
        g.setFont(juce::Font(juce::FontOptions(7.2f).withStyle("Bold")));
        g.drawFittedText(text, button.getLocalBounds().reduced(2), juce::Justification::centred, 1);
        if (shrinkPressed) g.restoreState();
        return;
    }

    if (static_cast<bool>(button.getProperties()["largeOptionsText"])) {
        auto textColour = button.findColour(button.getToggleState()
            ? juce::TextButton::textColourOnId : juce::TextButton::textColourOffId);
        if (!button.isEnabled()) textColour = textColour.withMultipliedAlpha(0.5f);
        g.setColour(textColour);
        g.setFont(juce::Font(juce::FontOptions(
            juce::jlimit(11.0f, 13.5f, static_cast<float>(button.getHeight()) * 0.30f)).withStyle("Bold")));
        g.drawFittedText(text, button.getLocalBounds().reduced(6, 2), juce::Justification::centred, 1);
        return;
    }

    if (!isArrow && captionHeight <= 0.0f)
        return;

    if (isArrow) {
        if (shrinkPressed) {
            const auto centre = button.getLocalBounds().toFloat().getCentre();
            g.saveState();
            g.addTransform(juce::AffineTransform::translation(-centre.x, -centre.y)
                .scaled(0.95f).translated(centre.x, centre.y));
        }
        auto glyphColour = juce::Colour(0xff0b1220).withAlpha(button.isEnabled() ? 0.92f : 0.4f);
        if (highlighted) glyphColour = glyphColour.brighter(0.25f);
        g.setColour(glyphColour);
        g.setFont(juce::Font(juce::FontOptions(juce::jlimit(7.0f, 10.5f, button.getHeight() * 0.44f)).withStyle("Bold")));
        g.drawText(text, button.getLocalBounds(), juce::Justification::centred, false);
        if (shrinkPressed) g.restoreState();
        return;
    }

    const auto bounds = juce::Rectangle<int>(
        1, 0, juce::jmax(0, button.getWidth() - 2),
        juce::roundToInt(captionHeight)).reduced(1, 0);
    const int textColourId = button.getToggleState()
        ? juce::TextButton::textColourOnId : juce::TextButton::textColourOffId;
    auto textColour = (button.getToggleState()
        || static_cast<bool>(button.getProperties()["activeSection"])
        || static_cast<bool>(button.getProperties()["greenOutline"]))
        ? juce::Colour(0xff67e8f9) : button.findColour(textColourId);
    if (highlighted)
        textColour = textColour.brighter(0.12f);
    if (down)
        textColour = textColour.darker(0.1f);
    if (!button.isEnabled())
        textColour = textColour.withMultipliedAlpha(0.5f);
    g.setColour(textColour);
    g.setFont(juce::Font(juce::FontOptions(
        juce::jlimit(6.0f, 8.2f, captionHeight * 0.85f)).withStyle("Bold")));
    g.drawFittedText(text, bounds, juce::Justification::centred, 1);
    if (shrinkPressed) g.restoreState();
}

void Pa1000LookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                           bool shouldDrawButtonAsHighlighted,
                                           bool shouldDrawButtonAsDown) {
    const bool isOn = button.getToggleState();
    const auto& image = buttonWithShadowImage;
    const auto imageBounds = fitImageToBounds(image, button.getLocalBounds().toFloat().reduced(1.0f));
    if (!image.isValid() || imageBounds.isEmpty())
        return;

    const bool shrinkPressed = static_cast<bool>(button.getProperties()["pressShrinkFive"])
        && (isOn || shouldDrawButtonAsDown);
    if (shrinkPressed) {
        const auto centre = button.getLocalBounds().toFloat().getCentre();
        g.saveState();
        g.addTransform(juce::AffineTransform::translation(-centre.x, -centre.y)
            .scaled(0.95f).translated(centre.x, centre.y));
    }

    const bool isMute = button.getTooltip().startsWithIgnoreCase("Mute");
    const auto activeColour = isMute ? juce::Colour(0xffffa52e) : skinAccent();
    const bool illuminated = isOn || shouldDrawButtonAsDown;
    g.drawImage(image, imageBounds, juce::RectanglePlacement::centred);
    if (illuminated) {
        g.setColour(activeColour.withAlpha(0.18f));
        g.fillRoundedRectangle(imageBounds.reduced(3.0f), 2.0f);
        g.setColour(activeColour.withAlpha(0.85f));
        g.drawRoundedRectangle(imageBounds.reduced(1.5f), 3.0f, 1.6f);
    }
    // No hover outline: only the explicit active/down illumination remains.
    juce::ignoreUnused(shouldDrawButtonAsHighlighted);
    const auto text = button.getButtonText();
    g.setColour(juce::Colour(0xff050505));
    const bool largeOptionsToggle = static_cast<bool>(button.getProperties()["largeOptionsText"]);
    g.setFont(juce::Font(juce::FontOptions(largeOptionsToggle ? 14.0f : 7.0f).withStyle("Bold")));
    g.drawFittedText(text, button.getLocalBounds(), juce::Justification::centred, 1);
    if (shrinkPressed) g.restoreState();
}

void VstPathsOptionsWindow::ContentComponent::StringListModel::paintListBoxItem(
    int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) {
    if (rowNumber < 0 || rowNumber >= items.size()) return;
    if (rowIsSelected) g.fillAll(skinAccent().withAlpha(0.22f));
    else if (rowNumber % 2 == 1) g.fillAll(themePalette().panelTop);
    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(juce::FontOptions(14.0f)));
    g.drawText(items[rowNumber], 10, 0, width - 20, height, juce::Justification::centredLeft, true);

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
    setSize(1240, 800);
    vst3ListBox.setModel(&vst3Model);
    vst2ListBox.setModel(&vst2Model);
    vst3ListBox.setRowHeight(30);
    vst2ListBox.setRowHeight(30);
    addAndMakeVisible(addVst3Btn); addAndMakeVisible(removeVst3Btn); addAndMakeVisible(vst3ListBox);
    addAndMakeVisible(addVst2Btn); addAndMakeVisible(removeVst2Btn); addAndMakeVisible(vst2ListBox);
#if defined(UNIVERSAL_ARRANGER_HAS_VST2) && UNIVERSAL_ARRANGER_HAS_VST2
    addVst2Btn.setEnabled(true); removeVst2Btn.setEnabled(true); vst2ListBox.setEnabled(true);
#else
    addVst2Btn.setEnabled(false); removeVst2Btn.setEnabled(false); vst2ListBox.setEnabled(false);
#endif

    for (auto* largeButton : { &addVst3Btn, &removeVst3Btn, &addVst2Btn, &removeVst2Btn,
                               &scanNowBtn, &scanNewBtn, &closeBtn, &activateLicenseBtn })
        largeButton->getProperties().set("largeOptionsText", true);

    licenseTitle.setColour(juce::Label::textColourId, skinAccent());
    licenseTitle.setFont(juce::Font(juce::FontOptions(17.0f).withStyle("Bold")));
    addAndMakeVisible(licenseTitle);
    licenseCodeInput.setTextToShowWhenEmpty("Enter your Galaxy Hunter code", themePalette().mutedText);
    licenseCodeInput.setInputRestrictions(24, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-");
    licenseCodeInput.setFont(juce::Font(juce::FontOptions(15.0f)));
    addAndMakeVisible(licenseCodeInput);
    for (auto* caption : { &addVst3Caption, &removeVst3Caption, &addVst2Caption, &removeVst2Caption,
                            &activateCaption, &scanNowCaption, &scanNewCaption, &closeCaption }) {
        caption->setColour(juce::Label::textColourId, juce::Colour(0xff34383c));
        caption->setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
        caption->setJustificationType(juce::Justification::centred);
        caption->setInterceptsMouseClicks(false, false);
        addAndMakeVisible(*caption);
    }
    addVst3Btn.setButtonText(""); removeVst3Btn.setButtonText("");
    addVst2Btn.setButtonText(""); removeVst2Btn.setButtonText("");
    activateLicenseBtn.setButtonText("");
    scanNowBtn.setButtonText(""); scanNewBtn.setButtonText(""); closeBtn.setButtonText("");
    addAndMakeVisible(activateLicenseBtn);
    licenseStatusLabel.setColour(juce::Label::textColourId, processor.isLicenseValid() ? juce::Colour(0xff55dd88) : juce::Colour(0xffff6666));
    licenseStatusLabel.setText(processor.getLicenseStatus(), juce::dontSendNotification);
    licenseStatusLabel.setFont(juce::Font(juce::FontOptions(15.0f).withStyle("Bold")));
    addAndMakeVisible(licenseStatusLabel);
    activateLicenseBtn.onClick = [this]() {
        const bool ok = processor.activateLicense(licenseCodeInput.getText());
        licenseStatusLabel.setText(processor.getLicenseStatus(), juce::dontSendNotification);
        licenseStatusLabel.setColour(juce::Label::textColourId, ok ? juce::Colour(0xff55dd88) : juce::Colour(0xffff6666));
        licenseCodeInput.clear();
    };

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

    const float scale = juce::jmin(static_cast<float>(getWidth()) / 1240.0f,
                                   static_cast<float>(getHeight()) / 800.0f);
    const float margin = 28.0f * scale;
    const float listY1 = 44.0f * scale;
    const float listY2 = 266.0f * scale;
    const float listHeight = 112.0f * scale;
    const float listWidth = static_cast<float>(getWidth()) - margin * 2.0f;

    g.setColour(skinAccent());
    g.setFont(juce::Font(juce::FontOptions(14.0f * scale).withStyle("Bold")));
    g.drawText("VST3 INSTRUMENT PATHS (.vst3)",
               juce::Rectangle<int>(juce::roundToInt(margin), juce::roundToInt(14.0f * scale),
                                    juce::roundToInt(listWidth), juce::roundToInt(24.0f * scale)),
               juce::Justification::centredLeft);
#if defined(UNIVERSAL_ARRANGER_HAS_VST2) && UNIVERSAL_ARRANGER_HAS_VST2
    g.drawText("VST2 INSTRUMENT PATHS (.dll) | ACTIVE",
               juce::Rectangle<int>(juce::roundToInt(margin), juce::roundToInt(236.0f * scale),
                                    juce::roundToInt(listWidth), juce::roundToInt(24.0f * scale)),
               juce::Justification::centredLeft);
#else
    g.drawText("VST2 DLL (requires SDKs/VST2_SDK)",
               juce::Rectangle<int>(juce::roundToInt(margin), juce::roundToInt(236.0f * scale),
                                    juce::roundToInt(listWidth), juce::roundToInt(24.0f * scale)),
               juce::Justification::centredLeft);
#endif

    g.setColour(themePalette().panelEdge);
    g.drawRoundedRectangle(juce::Rectangle<float>(margin, listY1, listWidth, listHeight), 5.0f * scale, 1.0f);
    g.drawRoundedRectangle(juce::Rectangle<float>(margin, listY2, listWidth, listHeight), 5.0f * scale, 1.0f);

}

void VstPathsOptionsWindow::ContentComponent::resized() {
    const float scale = juce::jmin(static_cast<float>(getWidth()) / 1240.0f,
                                   static_cast<float>(getHeight()) / 800.0f);
    const int margin = juce::roundToInt(28.0f * scale);
    const int gap = juce::roundToInt(14.0f * scale);
    const int innerWidth = juce::jmax(1, getWidth() - margin * 2);
    const auto bounds = [scale](float x, float y, float w, float h) {
        return juce::Rectangle<int>(juce::roundToInt(x * scale), juce::roundToInt(y * scale),
                                    juce::roundToInt(w * scale), juce::roundToInt(h * scale));
    };

    const int halfWidth = (innerWidth - gap) / 2;
    const int rightWidth = innerWidth - halfWidth - gap;
    const int pathListHeight = juce::roundToInt(112.0f * scale);
    const int pathButtonHeight = juce::roundToInt(40.0f * scale);

    vst3ListBox.setBounds(margin, juce::roundToInt(44.0f * scale), innerWidth, pathListHeight);
    addVst3Btn.setBounds(margin, juce::roundToInt(166.0f * scale), halfWidth, pathButtonHeight);
    removeVst3Btn.setBounds(margin + halfWidth + gap, juce::roundToInt(166.0f * scale), rightWidth, pathButtonHeight);

    vst2ListBox.setBounds(margin, juce::roundToInt(266.0f * scale), innerWidth, pathListHeight);
    addVst2Btn.setBounds(margin, juce::roundToInt(388.0f * scale), halfWidth, pathButtonHeight);
    removeVst2Btn.setBounds(margin + halfWidth + gap, juce::roundToInt(388.0f * scale), rightWidth, pathButtonHeight);

    // Every button caption is a separate graphite label positioned directly below its button.
    const int captionHeight = juce::roundToInt(20.0f * scale);
    addVst3Caption.setBounds(margin, juce::roundToInt(208.0f * scale), halfWidth, captionHeight);
    removeVst3Caption.setBounds(margin + halfWidth + gap, juce::roundToInt(208.0f * scale), rightWidth, captionHeight);
    addVst2Caption.setBounds(margin, juce::roundToInt(430.0f * scale), halfWidth, captionHeight);
    removeVst2Caption.setBounds(margin + halfWidth + gap, juce::roundToInt(430.0f * scale), rightWidth, captionHeight);

    licenseTitle.setBounds(bounds(28.0f, 584.0f, static_cast<float>(innerWidth) / scale, 26.0f));
    const int activateWidth = juce::roundToInt(180.0f * scale);
    licenseCodeInput.setBounds(margin, juce::roundToInt(614.0f * scale),
                               juce::jmax(120, innerWidth - activateWidth - gap),
                               juce::roundToInt(40.0f * scale));
    activateLicenseBtn.setBounds(getWidth() - margin - activateWidth,
                                 juce::roundToInt(614.0f * scale), activateWidth,
                                 juce::roundToInt(40.0f * scale));
    activateCaption.setBounds(getWidth() - margin - activateWidth,
                              juce::roundToInt(656.0f * scale), activateWidth, captionHeight);
    licenseStatusLabel.setBounds(margin, juce::roundToInt(682.0f * scale),
                                 innerWidth, juce::roundToInt(24.0f * scale));

    const int bottomY = juce::roundToInt(714.0f * scale);
    const int bottomHeight = juce::roundToInt(42.0f * scale);
    const int thirdWidth = (innerWidth - gap * 2) / 3;
    const int lastWidth = innerWidth - thirdWidth * 2 - gap * 2;
    scanNowBtn.setBounds(margin, bottomY, thirdWidth, bottomHeight);
    scanNewBtn.setBounds(margin + thirdWidth + gap, bottomY, thirdWidth, bottomHeight);
    closeBtn.setBounds(margin + (thirdWidth + gap) * 2, bottomY, lastWidth, bottomHeight);
    scanNowCaption.setBounds(margin, juce::roundToInt(758.0f * scale), thirdWidth, captionHeight);
    scanNewCaption.setBounds(margin + thirdWidth + gap, juce::roundToInt(758.0f * scale), thirdWidth, captionHeight);
    closeCaption.setBounds(margin + (thirdWidth + gap) * 2, juce::roundToInt(758.0f * scale), lastWidth, captionHeight);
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

juce::Font Pa1000LookAndFeel::getLabelFont(juce::Label& label) {
    return juce::LookAndFeel_V4::getLabelFont(label);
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
    setResizeLimits(900, 760, 1800, 1200);
    centreWithSize(1240, 840);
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
    const float hTotal = static_cast<float>(getHeight());
    // One continuous graphite strip spans the complete keyboard width.
    g.setColour(juce::Colour(0xff34383c));
    g.fillRoundedRectangle(getLocalBounds().toFloat(), 3.0f);
    g.setColour(juce::Colour(0xff626a72));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(0.5f), 3.0f, 0.8f);
    const float labelH = juce::jmax(6.0f, hTotal * 0.25f);
    const float rowStep = (hTotal - labelH) / 3.0f;
    // The three range bars are approximately half their previous height.
    const float barH = juce::jmax(3.0f, rowStep - 1.2f);
    const float textSize = juce::jlimit(5.0f, 6.0f, barH * 0.82f);
    g.setColour(juce::Colour(0xffe2e8f0));
    g.setFont(juce::Font(juce::FontOptions(juce::jlimit(5.0f, 6.0f, labelH * 0.78f)).withStyle("Bold")));
    g.drawText("CHORD SPLIT " + noteName(chordSplitNote), 4, 0, 128, juce::roundToInt(labelH), juce::Justification::centredLeft);
    // Small triangular split marker points down toward the corresponding key.
    juce::Path splitTriangle;
    splitTriangle.startNewSubPath(splitX, hTotal - 1.0f);
    splitTriangle.lineTo(splitX - 5.0f, hTotal - 8.0f);
    splitTriangle.lineTo(splitX + 5.0f, hTotal - 8.0f);
    splitTriangle.closeSubPath();
    g.setColour(skinAccent());
    g.fillPath(splitTriangle);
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
    const float labelH = juce::jmax(6.0f, hTotal * 0.25f);
    const float rowStep = juce::jmax(1.0f, (hTotal - labelH) / 3.0f);
    const float splitX = xForNote(chordSplitNote);
    if ((e.position.y < labelH + 4.0f || e.position.y > hTotal - 10.0f)
        && std::abs(e.position.x - splitX) < 14.0f) activeHandle = 0;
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
    g.setColour(palette.wheelInset); g.fillRoundedRectangle(area, 5.0f);
    const int whiteKeyCount = juce::jmax(1, numWhiteKeys);
    const float whiteWidth = area.getWidth() / whiteKeyCount, blackWidth = whiteWidth * 0.58f, blackHeight = area.getHeight() * 0.62f;
    static constexpr int whiteSemitones[7] = { 0, 2, 4, 5, 7, 9, 11 };
    static constexpr bool hasBlackAfterWhite[7] = { true, true, false, true, true, true, false };
    // Zone range indicators are shown strictly in SplitPointMarker above the keyboard.

    for (int i = 0; i < whiteKeyCount; ++i) {
        const int note = juce::jlimit(21, 108, firstNote + (i / 7) * 12 + whiteSemitones[i % 7]);
        juce::Rectangle<float> key(i * whiteWidth, 0.0f, whiteWidth, area.getHeight());
        const bool pressed = livePressedNotes[static_cast<size_t>(juce::jlimit(0, 127, note))] || note == heldNote;
        // Raised key body: contact shadow, ceramic gradient, polished top lip
        // and a darker lower bevel. Note hit-testing and note callbacks are unchanged.
        g.setColour(juce::Colours::black.withAlpha(0.34f));
        g.fillRoundedRectangle(key.translated(0.7f, 2.0f).reduced(0.8f, 0.0f), 1.8f);
        const auto keyFace = key.reduced(0.55f, 0.0f);
        juce::ColourGradient whiteMetal(
            pressed ? skinAccent().brighter(0.26f) : juce::Colour(0xffffffff),
            keyFace.getX(), keyFace.getY(),
            pressed ? skinAccent().darker(0.18f) : juce::Colour(0xffcbd3da),
            keyFace.getX(), keyFace.getBottom(), false);
        g.setGradientFill(whiteMetal);
        g.fillRoundedRectangle(keyFace, 1.2f);
        if (!pressed) {
            g.setColour(juce::Colours::white.withAlpha(0.82f));
            g.drawLine(keyFace.getX() + 1.0f, keyFace.getY() + 1.0f,
                       keyFace.getRight() - 1.0f, keyFace.getY() + 1.0f, 0.8f);
            g.setColour(juce::Colour(0xff788694).withAlpha(0.72f));
            g.drawLine(keyFace.getX() + 1.0f, keyFace.getBottom() - 1.0f,
                       keyFace.getRight() - 1.0f, keyFace.getBottom() - 1.0f, 1.0f);
        } else {
            g.setColour(skinAccent().withAlpha(0.38f));
            g.drawRoundedRectangle(keyFace.expanded(1.0f), 1.8f, 1.4f);
        }
        g.setColour(juce::Colour(0xff4b5966).withAlpha(0.72f));
        g.drawRoundedRectangle(keyFace, 1.2f, 0.65f);
        if (i % 7 == 0) {
            g.setColour(juce::Colour(0xff64748b));
            g.setFont(juce::Font(juce::FontOptions(9.0f)));
            g.drawText("C" + juce::String((note / 12) - 1), key.toNearestInt().withHeight(14).withY(getHeight() - 16), juce::Justification::centred);
        }
    }
    for (int i = 0; i < whiteKeyCount; ++i) {
        const int pc = i % 7;
        if (!hasBlackAfterWhite[pc]) continue;
        const int note = juce::jlimit(21, 108, firstNote + (i / 7) * 12 + (pc == 0 ? 1 : pc == 1 ? 3 : pc == 3 ? 6 : pc == 4 ? 8 : 10));
        const float x = (i + 1.0f) * whiteWidth - blackWidth * 0.5f;
        juce::Rectangle<float> key(x, 0.0f, blackWidth, blackHeight);
        const bool pressed = livePressedNotes[static_cast<size_t>(juce::jlimit(0, 127, note))] || note == heldNote;
        g.setColour(juce::Colours::black.withAlpha(0.72f));
        g.fillRoundedRectangle(key.translated(1.0f, 2.6f).expanded(0.5f), 2.4f);
        juce::ColourGradient blackMetal(
            pressed ? skinAccent().brighter(0.34f) : juce::Colour(0xff46515d),
            key.getX(), key.getY(),
            pressed ? skinAccent().darker(0.26f) : juce::Colour(0xff070b10),
            key.getX(), key.getBottom(), false);
        g.setGradientFill(blackMetal);
        g.fillRoundedRectangle(key, 2.0f);
        g.setColour(pressed ? skinAccent().brighter(0.65f) : juce::Colour(0xffaeb9c4).withAlpha(0.58f));
        g.drawLine(key.getX() + 2.0f, key.getY() + 1.0f,
                   key.getRight() - 2.0f, key.getY() + 1.0f, 0.8f);
        g.setColour(juce::Colour(0xff03060a).withAlpha(0.9f));
        g.drawRoundedRectangle(key, 2.0f, 0.8f);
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
        setResizable(true, false);
        setResizeLimits(1100, 1164, 4400, 1164);
        setContentOwned(new Content(proc, initialChannel, initialSection, std::move(onChanged)), true);
        pinButton.setClickingTogglesState(true);
        pinButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1e293b));
        pinButton.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff0284c7));
        pinButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffcbd5e1));
        pinButton.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        pinButton.onClick = [this]() { setPinned(pinButton.getToggleState()); };
        addAndMakeVisible(pinButton);
        setPinned(true);
        centreWithSize(2480, 1164);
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
            displayBars = juce::jmax(2, sectionBars);
            setTimeSignature(numerator, denominator);
        }
        const std::set<int>& getSelectedBars() const noexcept { return selectedBars; }
        void setDisplayBars(int bars) {
            displayBars = juce::jlimit(2, 255, bars);
            updateCanvasSize();
            repaint();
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
        void setSelectedEvents(const std::set<int>& indices) {
            selectedEvents = indices;
            selectedEvent = indices.empty() ? -1 : *indices.begin();
            repaint();
        }
        void refresh() { repaint(); }

        void updateCanvasSize() {
            const double displayBeats = juce::jmax(2, displayBars) * beatsPerBar;
            const int fittedBeatWidth = availableWidth > keyWidth + 2
                ? juce::jmax(12, juce::roundToInt((availableWidth - keyWidth - 2)
                    / juce::jmax(1.0, displayBeats))) : 42;
            beatWidth = juce::jlimit(8, 240, juce::roundToInt(fittedBeatWidth * zoomX));
            rowHeight = juce::jlimit(7, 30, juce::roundToInt(12.0 * zoomY));
            setSize(juce::jmax(keyWidth + juce::roundToInt(displayBeats * beatWidth) + 2, availableWidth),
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
            for (int bar = 0; bar < visibleBars; ++bar) {
                const double barBeat = bar * beatsPerBar;
                const int x = keyWidth + juce::roundToInt(barBeat * beatWidth);
                const int barWidth = juce::jmax(1, juce::roundToInt(beatsPerBar * beatWidth));
                const bool selectedBar = selectedBars.find(bar) != selectedBars.end();
                if (selectedBar) {
                    g.setColour(juce::Colour(0xff38bdf8).withAlpha(0.10f));
                    g.fillRect(x, headerHeight, barWidth, getHeight() - headerHeight);
                    g.setColour(juce::Colour(0xff38bdf8).withAlpha(0.30f));
                    g.fillRect(x, 0, barWidth, headerHeight);
                }
                g.setColour(juce::Colour(0xff607487));
                g.drawVerticalLine(x, 0.0f, static_cast<float>(getHeight()));
                g.setColour(selectedBar ? juce::Colour(0xff7dd3fc) : juce::Colour(0xffd5e5f4));
                g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
                g.drawText("BAR " + juce::String(bar + 1), x + 4, 2,
                    juce::jmax(20, barWidth - 8),
                    headerHeight - 4, juce::Justification::centredLeft);
            }
            if (visibleBars > 0) {
                const int endX = keyWidth + juce::roundToInt(visibleBars * beatsPerBar * beatWidth);
                g.setColour(juce::Colour(0xff607487));
                g.drawVerticalLine(endX, 0.0f, static_cast<float>(getHeight()));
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
            // The ruler is an independent bar-range selector. Ctrl/Command toggles
            // individual bars; Shift extends a contiguous range from the anchor bar.
            if (e.y >= 0 && e.y < headerHeight && e.x >= keyWidth) {
                const int barWidth = juce::jmax(1, juce::roundToInt(beatsPerBar * beatWidth));
                const int bar = (e.x - keyWidth) / barWidth;
                if (bar >= 0 && bar < displayBars) {
                    if (e.mods.isShiftDown() && timelineAnchorBar >= 0) {
                        selectedBars.clear();
                        const int first = juce::jmin(timelineAnchorBar, bar);
                        const int last = juce::jmax(timelineAnchorBar, bar);
                        for (int i = first; i <= last; ++i) selectedBars.insert(i);
                    } else if (e.mods.isCtrlDown() || e.mods.isCommandDown()) {
                        if (selectedBars.find(bar) == selectedBars.end()) selectedBars.insert(bar);
                        else selectedBars.erase(bar);
                        timelineAnchorBar = bar;
                    } else {
                        selectedBars.clear();
                        selectedBars.insert(bar);
                        timelineAnchorBar = bar;
                    }
                    repaint();
                }
                return;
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
                std::vector<std::pair<int, StyleEvent>> sourceNotes;
                if (selectedEvents.find(hit) != selectedEvents.end()) {
                    for (const int index : selectedEvents) {
                        if (index >= 0 && index < static_cast<int>(events->size())
                            && (*events)[static_cast<size_t>(index)].midiChannel == channel)
                            sourceNotes.emplace_back(index, (*events)[static_cast<size_t>(index)]);
                    }
                }
                if (sourceNotes.empty())
                    sourceNotes.emplace_back(hit, (*events)[static_cast<size_t>(hit)]);

                selectedEvents.clear();
                dragOriginalEvents.clear();
                int draggedCopyIndex = -1;
                for (const auto& sourceNote : sourceNotes) {
                    events->push_back(sourceNote.second);
                    const int copyIndex = static_cast<int>(events->size()) - 1;
                    selectedEvents.insert(copyIndex);
                    dragOriginalEvents.emplace_back(copyIndex, sourceNote.second);
                    if (sourceNote.first == hit) {
                        draggedCopyIndex = copyIndex;
                        originalEvent = sourceNote.second;
                    }
                }
                if (draggedCopyIndex < 0 || dragOriginalEvents.empty()) {
                    dragOriginalEvents.clear();
                    return;
                }
                selectedEvent = draggedCopyIndex;
                dragging = true; dragChanged = true; ctrlDuplicating = true;
                dragMode = DragMode::Move;
                dragStart = e.position;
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
        std::set<int> selectedBars;
        int timelineAnchorBar = -1;
        bool lassoSelecting = false;
        juce::Point<float> lassoStart;
        juce::Rectangle<float> lassoRect;
        std::vector<std::pair<int, StyleEvent>> dragOriginalEvents;
        double sectionBeats = 4.0;
        int sectionBars = 1;
        int displayBars = 2;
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
                copySourceBox.setSelectedId(sectionBox.getSelectedId(), juce::dontSendNotification);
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
                refreshList(true); refreshProgram(); refreshTrackLoopBox(); refreshPianoRollSize();
            };

            addAndMakeVisible(loopLabel); loopLabel.setText("LOOP", juce::dontSendNotification);
            addAndMakeVisible(trackLoopBox);
            trackLoopBox.addItem("SECTION", 1);
            for (int bars = 1; bars <= 8; ++bars)
                trackLoopBox.addItem(juce::String(bars) + (bars == 1 ? " BAR" : " BARS"), bars + 1);
            trackLoopBox.setTooltip("Independent loop length for this MIDI track; SECTION follows the section length.");
            trackLoopBox.onChange = [this]() {
                auto& section = proc.styleParser.sections[static_cast<size_t>(selectedSection())];
                const int channel = juce::jlimit(1, 16, trackBox.getSelectedId());
                section.trackLoopBars[static_cast<size_t>(channel - 1)] =
                    trackLoopBox.getSelectedId() <= 1 ? 0 : juce::jlimit(1, 8, trackLoopBox.getSelectedId() - 1);
                refreshPianoRollSize();
                markChanged();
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

            addAndMakeVisible(transposeLabel);
            addAndMakeVisible(transposeEditor);
            addAndMakeVisible(transposeSelectedButton);
            transposeLabel.setText("TRANSPOSE SELECTED NOTES (-24 TO +24)", juce::dontSendNotification);
            transposeLabel.setColour(juce::Label::textColourId, juce::Colour(0xffd5e5f4));
            transposeLabel.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
            transposeEditor.setInputRestrictions(3, "-0123456789");
            transposeEditor.setText("0", juce::dontSendNotification);
            transposeEditor.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff0d141c));
            transposeEditor.setColour(juce::TextEditor::textColourId, juce::Colours::white);
            transposeEditor.setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff344454));
            addButton(transposeSelectedButton, "APPLY TRANSPOSE");
            transposeSelectedButton.onClick = [this]() { transposeSelectedNotes(); };
            transposeEditor.setTooltip("Semitones to add to the selected notes: -24 to +24");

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
                const double maxBeat = selectedTrackLoopBars()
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
                const double maxBeat = selectedTrackLoopBars()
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
            copySectionLabel.setText("COPY SECTION", juce::dontSendNotification);
            copySectionLabel.setColour(juce::Label::textColourId, juce::Colour(0xffd5e5f4));
            copySectionLabel.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
            addAndMakeVisible(copyScopeBox);
            copyScopeBox.addItem("SELECT ALL TO COPY", 1);
            copyScopeBox.addItem("SELECT CURRENT TO COPY", 2);
            copyScopeBox.setSelectedId(1, juce::dontSendNotification);
            copyScopeBox.setTooltip("Choose whether copying transfers every MIDI track or only the currently edited track");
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
                destination.getProperties().set("styleEditorControl", true);
                destination.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff0b3768));
                destination.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff14518d));
                destination.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffeaf6ff));
                destination.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
                destination.setTooltip("Copy the complete source section to " + juce::String(copySectionNames[i]));
                addAndMakeVisible(destination);
            }
            copySourceBox.setSelectedId(sectionBox.getSelectedId(), juce::dontSendNotification);
            copyDestinationButtons[4].setToggleState(true, juce::dontSendNotification);
            addButton(copySectionButton, "COPY SECTION");
            addAndMakeVisible(copySectionButton);
            copySectionButton.setTooltip("Copy all tracks or only the currently edited MIDI track to the checked destination sections");
            copySectionButton.onClick = [this]() {
                const int sourceIndex = juce::jlimit(0, kStyleSectionCount - 1, copySourceBox.getSelectedId() - 1);
                const auto source = proc.styleParser.sections[static_cast<size_t>(sourceIndex)];
                const bool copyAllTracks = copyScopeBox.getSelectedId() == 1;
                const int currentChannel = juce::jlimit(1, 16, trackBox.getSelectedId());
                bool copied = false;
                for (int i = 0; i < kStyleSectionCount; ++i) {
                    if (i == sourceIndex || !copyDestinationButtons[static_cast<size_t>(i)].getToggleState())
                        continue;

                    auto& destination = proc.styleParser.sections[static_cast<size_t>(i)];
                    if (copyAllTracks) {
                        // Full mode intentionally replaces the complete destination section.
                        destination = source;
                    } else {
                        // Track-only mode replaces just the channel being edited and leaves
                        // every other destination track and the destination section length intact.
                        destination.events.erase(
                            std::remove_if(destination.events.begin(), destination.events.end(),
                                [currentChannel](const StyleEvent& event) {
                                    return event.midiChannel == currentChannel;
                                }),
                            destination.events.end());
                        for (const auto& event : source.events)
                            if (event.midiChannel == currentChannel)
                                destination.events.push_back(event);
                        destination.trackLoopBars[static_cast<size_t>(currentChannel - 1)] =
                            source.trackLoopBars[static_cast<size_t>(currentChannel - 1)];
                        destination.present = destination.present || source.present;
                    }
                    copied = true;
                }
                if (copied) {
                    selectedEventIndex = -1;
                    refreshList(true);
                    if (copyAllTracks)
                        refreshSectionLength();
                    else {
                        refreshTrackLoopBox();
                        refreshPianoRollSize();
                    }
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
                s.present = false; s.events.clear(); s.trackLoopBars.fill(1);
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
                    section.trackLoopBars[static_cast<size_t>(ch - 1)] = 0;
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
                const double trackLoopBeats = selectedTrackLoopBars()
                    * static_cast<double>(proc.styleParser.timeSigNum) * 4.0
                    / juce::jmax(1, proc.styleParser.timeSigDen);
                e.beatOffset = std::fmod(e.beatOffset, trackLoopBeats);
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
            if (code == 'C') {
                auto& events = proc.styleParser.sections[static_cast<size_t>(selectedSection())].events;
                const int channel = juce::jlimit(1, 16, trackBox.getSelectedId());
                const auto selectedNotes = pianoRoll.getSelectedEvents();
                const auto selectedBars = pianoRoll.getSelectedBars();
                noteClipboard.clear();
                double origin = std::numeric_limits<double>::max();
                if (!selectedNotes.empty()) {
                    for (const int index : selectedNotes) {
                        if (index < 0 || index >= static_cast<int>(events.size())) continue;
                        const auto& event = events[static_cast<size_t>(index)];
                        if (event.midiChannel != channel) continue;
                        noteClipboard.push_back(event);
                        origin = juce::jmin(origin, event.beatOffset);
                    }
                } else if (!selectedBars.empty()) {
                    const int firstBar = *selectedBars.begin();
                    const int lastBar = *selectedBars.rbegin();
                    const double startBeat = firstBar * beatsPerBarForClipboard();
                    const double endBeat = (lastBar + 1) * beatsPerBarForClipboard();
                    origin = startBeat;
                    for (const auto& event : events) {
                        if (event.midiChannel == channel && event.beatOffset >= startBeat
                            && event.beatOffset < endBeat)
                            noteClipboard.push_back(event);
                    }
                }
                if (noteClipboard.empty()) return false;
                clipboardSpanBeats = 0.0;
                for (auto& event : noteClipboard) {
                    event.beatOffset -= origin;
                    clipboardSpanBeats = juce::jmax(clipboardSpanBeats,
                        event.beatOffset + event.durationBeats);
                }
                if (!selectedBars.empty() && selectedNotes.empty())
                    clipboardSpanBeats = juce::jmax(clipboardSpanBeats,
                        (*selectedBars.rbegin() - *selectedBars.begin() + 1) * beatsPerBarForClipboard());
                clipboardNextPasteBeat = -1.0;
                return true;
            }
            if (code == 'V') {
                if (noteClipboard.empty()) return false;
                auto& events = proc.styleParser.sections[static_cast<size_t>(selectedSection())].events;
                const int channel = juce::jlimit(1, 16, trackBox.getSelectedId());
                const auto selectedBars = pianoRoll.getSelectedBars();
                double targetBeat = 0.0;
                if (clipboardNextPasteBeat >= 0.0) {
                    targetBeat = clipboardNextPasteBeat;
                } else if (!selectedBars.empty()) {
                    targetBeat = *selectedBars.begin() * beatsPerBarForClipboard();
                } else {
                    const auto selected = pianoRoll.getSelectedEvents();
                    double selectedEnd = -1.0;
                    for (const int index : selected)
                        if (index >= 0 && index < static_cast<int>(events.size())
                            && events[static_cast<size_t>(index)].midiChannel == channel)
                            selectedEnd = juce::jmax(selectedEnd,
                                events[static_cast<size_t>(index)].beatOffset
                                + events[static_cast<size_t>(index)].durationBeats);
                    if (selectedEnd >= 0.0) targetBeat = selectedEnd;
                    else if (selectedEventIndex >= 0 && selectedEventIndex < static_cast<int>(events.size()))
                        targetBeat = events[static_cast<size_t>(selectedEventIndex)].beatOffset
                            + events[static_cast<size_t>(selectedEventIndex)].durationBeats;
                }
                const double sectionBeats = static_cast<double>(
                    proc.styleParser.sections[static_cast<size_t>(selectedSection())].lengthBars)
                    * beatsPerBarForClipboard();
                targetBeat = juce::jlimit(0.0, sectionBeats, targetBeat);
                std::set<int> pastedIndices;
                for (const auto& source : noteClipboard) {
                    auto copy = source;
                    copy.midiChannel = channel;
                    copy.beatOffset += targetBeat;
                    if (copy.beatOffset >= sectionBeats) continue;
                    copy.durationBeats = juce::jmin(copy.durationBeats, sectionBeats - copy.beatOffset);
                    if (copy.durationBeats <= 0.0) continue;
                    pastedIndices.insert(static_cast<int>(events.size()));
                    events.push_back(copy);
                }
                if (pastedIndices.empty()) return false;
                selectedEventIndex = *pastedIndices.begin();
                pianoRoll.setSelectedEvents(pastedIndices);
                clipboardNextPasteBeat = targetBeat + juce::jmax(clipboardSpanBeats, beatsPerBarForClipboard());
                refreshList(false);
                markChanged();
                pianoRoll.refresh();
                grabKeyboardFocus();
                return true;
            }
            if (code == 'Z') {
                if (key.getModifiers().isShiftDown()) redo(); else undo();
                return true;
            }
            if (code == 'Y') { redo(); return true; }
            return false;
        }
        double beatsPerBarForClipboard() const {
            return juce::jlimit(1, 16, proc.styleParser.timeSigNum) * 4.0
                / static_cast<double>(juce::jlimit(1, 16, proc.styleParser.timeSigDen));
        }
        bool keyPressed(const juce::KeyPress& key) override { return handleStyleEditorShortcut(key) || true; }
        bool keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) override {
            if (handleStyleEditorShortcut(key)) return true;
            // Let text fields receive normal typing; consume other keys while this editor is active.
            return dynamic_cast<juce::TextEditor*>(originatingComponent) == nullptr;
        }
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
            loopLabel.setBounds(516, 42, 42, 24); trackLoopBox.setBounds(558, 42, 82, 24);
            programLabel.setBounds(650, 42, 70, 24); programBox.setBounds(722, 42, 160, 24);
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
            transposeLabel.setBounds(rightX, y, fieldW, 18);
            transposeEditor.setBounds(rightX, y + 19, 76, 24);
            transposeSelectedButton.setBounds(rightX + 82, y + 19, 150, 24);
            y += 52;
            eventInfo.setBounds(rightX, y + 2, fieldW, 42);
            copySectionLabel.setBounds(rightX, y + 48, 142, 18);
            copyScopeBox.setBounds(rightX + 146, y + 46, fieldW - 146, 24);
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
            button.getProperties().set("styleEditorControl", true);
            button.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff0b3768));
            button.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff14518d));
            button.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffeaf6ff));
            button.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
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
            const int configuredLoopBars = section.trackLoopBars[static_cast<size_t>(ch - 1)] > 0
                ? section.trackLoopBars[static_cast<size_t>(ch - 1)] : juce::jmax(1, section.lengthBars);
            const double loopBeats = juce::jmax(0.25, configuredLoopBars * beatsPerBar);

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
                if (x.lengthBars != y.lengthBars || x.trackLoopBars != y.trackLoopBars
                    || x.present != y.present || x.events.size() != y.events.size())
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
            refreshTrackLoopBox();
        }
        void refreshSectionLength() {
            const auto& s = proc.styleParser.sections[static_cast<size_t>(selectedSection())];
            barsEditor.setText(juce::String(juce::jmax(1,s.lengthBars)),juce::dontSendNotification);
            refreshTrackLoopBox();
            refreshPianoRollSize();
        }
        void applySectionLength() {
            auto& s = proc.styleParser.sections[static_cast<size_t>(selectedSection())];
            s.lengthBars = juce::jlimit(1, 255, barsEditor.getText().getIntValue());
            const double sectionBeats = s.lengthBars * static_cast<double>(proc.styleParser.timeSigNum)
                * 4.0 / juce::jmax(1, proc.styleParser.timeSigDen);
            for (auto& event : s.events) {
                // Keep note editing and placement section-wide. The selected track's
                // playback loop remains independent and is not used as an edit barrier.
                event.durationBeats = juce::jlimit(0.0625, sectionBeats, event.durationBeats);
                event.beatOffset = juce::jlimit(0.0,
                    juce::jmax(0.0, sectionBeats - event.durationBeats), event.beatOffset);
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
        int selectedTrackLoopBars() const {
            const auto& section = proc.styleParser.sections[static_cast<size_t>(selectedSection())];
            const int channel = juce::jlimit(1, 16, trackBox.getSelectedId());
            const int configured = section.trackLoopBars[static_cast<size_t>(channel - 1)];
            return configured > 0 ? configured : juce::jmax(1, section.lengthBars);
        }
        void refreshTrackLoopBox() {
            const auto& section = proc.styleParser.sections[static_cast<size_t>(selectedSection())];
            const int channel = juce::jlimit(1, 16, trackBox.getSelectedId());
            const int configured = section.trackLoopBars[static_cast<size_t>(channel - 1)];
            trackLoopBox.setSelectedId(configured <= 0 ? 1 : juce::jlimit(2, 9, configured + 1),
                juce::dontSendNotification);
        }
        void refreshPianoRollSize(){
            const auto& section = proc.styleParser.sections[static_cast<size_t>(selectedSection())];
            // Editing spans the complete section, even when playback uses a shorter
            // per-track loop. This allows notes to be copied into newly added bars.
            pianoRoll.setSectionBarsAndSignature(
                juce::jmax(1, section.lengthBars),
                proc.styleParser.timeSigNum, proc.styleParser.timeSigDen);
            pianoRoll.setDisplayBars(juce::jmax(2, section.lengthBars));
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
            const double sectionBeats=juce::jmax(1,selectedTrackLoopBars())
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
            pianoRoll.setSectionBars(selectedTrackLoopBars());
            pianoRoll.refresh();markChanged();
        }
        void transposeSelectedNotes() {
            const int semitones = juce::jlimit(-24, 24, transposeEditor.getText().getIntValue());
            transposeEditor.setText(juce::String(semitones), juce::dontSendNotification);
            if (semitones == 0)
                return;

            auto& events = proc.styleParser.sections[static_cast<size_t>(selectedSection())].events;
            auto selected = pianoRoll.getSelectedEvents();
            if (selected.empty() && selectedEventIndex >= 0)
                selected.insert(selectedEventIndex);

            const int channel = juce::jlimit(1, 16, trackBox.getSelectedId());
            bool edited = false;
            for (const int index : selected) {
                if (index < 0 || index >= static_cast<int>(events.size()))
                    continue;
                auto& note = events[static_cast<size_t>(index)];
                if (note.midiChannel != channel)
                    continue;
                const int transposed = juce::jlimit(0, 127, note.noteNumber + semitones);
                edited = edited || transposed != note.noteNumber;
                note.noteNumber = transposed;
            }

            if (edited) {
                loadSelectedEvent();
                pianoRoll.refresh();
                markChanged();
                eventInfo.setText("Selected notes transposed by " + juce::String(semitones)
                    + " semitones.", juce::dontSendNotification);
            } else {
                eventInfo.setText("Select one or more notes on the current MIDI track.",
                    juce::dontSendNotification);
            }
            grabKeyboardFocus();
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
        juce::Label sectionLabel, trackLabel, loopLabel, programLabel;
        juce::ComboBox sectionBox,trackBox,trackLoopBox,programBox;
        juce::TextButton pencilToolButton, eraserToolButton, selectToolButton;
        juce::TextButton zoomXOutButton, zoomXInButton, zoomYOutButton, zoomYInButton;
        PianoRoll pianoRoll;
        juce::Viewport pianoViewport;
        VelocityRoll velocityRoll;
        juce::Viewport velocityViewport;
        int selectedEventIndex=-1;
        std::vector<StyleEvent> noteClipboard;
        double clipboardSpanBeats = 0.0;
        double clipboardNextPasteBeat = -1.0;
        juce::Label barsLabel, beatLabel, durationLabel, noteLabel, velocityLabel, eventInfo, transposeLabel;
        juce::TextEditor barsEditor, beatEditor, durationEditor, noteEditor, velocityEditor, transposeEditor;
        juce::TextButton transposeSelectedButton;
        juce::TextButton openButton, newButton, addSectionButton, removeSectionButton,
            addTrackButton, removeTrackButton, addEventButton, removeEventButton, saveButton,
            undoButton, redoButton, recordButton, stopRecordButton, recordModeButton,
            metronomeButton, clearTrackNotesButton;
        juce::ComboBox quantizeBox, countInBox, recordStartBox, copySourceBox, copyScopeBox, timeSignatureBox, gridQuantizeBox;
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

    // Open at 70% of the previous standard size while preserving the original layout proportions.
    setSize(1747, 757);
    setWantsKeyboardFocus(true);
    // JUCE forwards key events from this component and its child components to this listener.
    addKeyListener(this);
    addMouseListener(this, true);
    setLookAndFeel(&paLookAndFeel);
    // This build uses the single supplied hardware skin; keep the skin switch hidden.
    skinButton.setVisible(false);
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
    pitchWheelSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    pitchWheelSlider.setRange(-1.0, 1.0, 0.001);
    pitchWheelSlider.setValue((processor.pitchBendValue.load() - 8192) / 8192.0, juce::dontSendNotification);
    pitchWheelSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    pitchWheelSlider.setColour(juce::Slider::rotarySliderFillColourId, skinAccent());
    pitchWheelSlider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff9da0a3));
    pitchWheelSlider.setColour(juce::Slider::thumbColourId, juce::Colour(0xff7dd3fc));
    pitchWheelSlider.setTooltip("PITCH BEND: centre = neutral, up/down = bend");
    pitchWheelSlider.onValueChange = [this]() {
        const int bend = juce::jlimit(0, 16383, 8192 + juce::roundToInt(pitchWheelSlider.getValue() * 8191.0));
        processor.pitchBendValue.store(bend);
    };
    addAndMakeVisible(pitchWheelSlider);

    modulationWheelSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    modulationWheelSlider.setRange(0.0, 127.0, 1.0);
    modulationWheelSlider.setValue(processor.modulationValue.load(), juce::dontSendNotification);
    modulationWheelSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    modulationWheelSlider.setColour(juce::Slider::rotarySliderFillColourId, skinAccent());
    modulationWheelSlider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff9da0a3));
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

    leftHandReactionInput.setInputRestrictions(3, "0123456789");
    leftHandReactionInput.setJustification(juce::Justification::centred);
    leftHandReactionInput.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
    leftHandReactionInput.setText(juce::String(juce::jlimit(5, 100, processor.leftHandReactionMs.load())),
                                  juce::dontSendNotification);
    leftHandReactionInput.setTooltip("Left Hand Reaction in milliseconds (5-100 ms).");
    leftHandReactionInput.onReturnKey = [this]() { applyLeftHandReactionButton.triggerClick(); };
    addAndMakeVisible(leftHandReactionInput);
    
    applyLeftHandReactionButton.setButtonText("");
    applyLeftHandReactionButton.setTooltip("Apply the Left Hand Reaction time in milliseconds.");
    applyLeftHandReactionButton.onClick = [this]() {
        const auto entered = leftHandReactionInput.getText().trim();
        const int value = entered.getIntValue();
        if (entered.isEmpty() || value < 5 || value > 100) {
            leftHandReactionInput.setText(juce::String(processor.leftHandReactionMs.load()), juce::dontSendNotification);
            return;
        }
        processor.leftHandReactionMs.store(value);
        processor.notifyStateChanged();
        leftHandReactionInput.setText(juce::String(value), juce::dontSendNotification);
        repaint();
    };
    addAndMakeVisible(applyLeftHandReactionButton);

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
    styleEditorLabel.setColour(juce::Label::textColourId, juce::Colour(0xff34383c));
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

    scanStatusLabel.setFont(juce::Font(juce::FontOptions(8.0f).withStyle("Bold")));
    scanStatusLabel.setColour(juce::Label::textColourId, skinAccent());
    scanStatusLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(scanStatusLabel);
    pluginLoadWaitLabel.setFont(juce::Font(juce::FontOptions(17.0f).withStyle("Bold")));
    pluginLoadWaitLabel.setColour(juce::Label::textColourId, juce::Colour(0xffff3b4e));
    pluginLoadWaitLabel.setJustificationType(juce::Justification::centred);
    pluginLoadWaitLabel.setText("", juce::dontSendNotification);
    pluginLoadWaitLabel.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(pluginLoadWaitLabel);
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
        trackNameLabels[i].setColour(juce::Label::textColourId, juce::Colour(0xff34383c));
        trackNameLabels[i].setJustificationType(juce::Justification::centred);
        addAndMakeVisible(trackNameLabels[i]);

        trackToneLabels[i].setJustificationType(juce::Justification::centred);
        trackToneLabels[i].setFont(juce::Font(juce::FontOptions(7.5f)));
        trackToneLabels[i].setColour(juce::Label::textColourId, juce::Colour(0xff454a4f));
        addAndMakeVisible(trackToneLabels[i]);

        soloButtons[i].setButtonText("S");
        soloButtons[i].setColour(juce::ToggleButton::textColourId, juce::Colour(0xff34383c));
        soloButtons[i].setTooltip("Solo this track (S)");
        soloButtons[i].setToggleState(processor.tracks[i].solo.load(), juce::dontSendNotification);
        soloButtons[i].onClick = [this, i]() {
            const int trk = getBoundTrackForSlot(i);
            processor.tracks[trk].solo.store(soloButtons[i].getToggleState()); processor.notifyStateChanged();
        };
        addAndMakeVisible(soloButtons[i]);

        muteButtons[i].setButtonText("M");
        muteButtons[i].setColour(juce::ToggleButton::textColourId, juce::Colour(0xff34383c));
        muteButtons[i].setTooltip("Mute this track (M)");
        muteButtons[i].setToggleState(processor.tracks[i].muted.load(), juce::dontSendNotification);
        muteButtons[i].onClick = [this, i]() {
            const int trk = getBoundTrackForSlot(i);
            processor.tracks[trk].muted.store(muteButtons[i].getToggleState()); processor.notifyStateChanged();
        };
        addAndMakeVisible(muteButtons[i]);



        volSliders[i].setSliderStyle(juce::Slider::LinearVertical);
        volSliders[i].setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        volSliders[i].setRange(0.0, 1.0, 1.0 / 127.0);
        volSliders[i].setValue(processor.tracks[i].volume.load());
        volumeValueLabels[i].setJustificationType(juce::Justification::centred);
        volumeValueLabels[i].setFont(juce::Font(juce::FontOptions(8.0f).withStyle("Bold")));
        volumeValueLabels[i].setColour(juce::Label::textColourId, juce::Colour(0xff34383c));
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
        panSliders[i].setRange(-1.0, 1.0, 0.01);
        panSliders[i].setValue(processor.tracks[i].pan.load(), juce::dontSendNotification);
        panSliders[i].setDoubleClickReturnValue(true, 0.0);
        panSliders[i].setTextValueSuffix("");
        panSliders[i].setTooltip("Pan: L / Centre / R. Double-click to centre.");
        panValueLabels[i].setJustificationType(juce::Justification::centred);
        panValueLabels[i].setFont(juce::Font(juce::FontOptions(8.0f).withStyle("Bold")));
        panValueLabels[i].setColour(juce::Label::textColourId, juce::Colour(0xff34383c));
        panValueLabels[i].setInterceptsMouseClicks(false, false);
        for (int tick = 0; tick < 3; ++tick) {
            auto& scaleLabel = panScaleLabels[i][static_cast<size_t>(tick)];
            const int currentPan = juce::jlimit(-64, 64,
                juce::roundToInt(static_cast<float>(panSliders[i].getValue()) * 64.0f));
            scaleLabel.setText(tick == 1 ? juce::String(currentPan) : juce::String(),
                               juce::dontSendNotification);
            scaleLabel.setJustificationType(juce::Justification::centred);
            scaleLabel.setFont(juce::Font(juce::FontOptions(6.5f).withStyle("Bold")));
            scaleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff34383c));
            scaleLabel.setInterceptsMouseClicks(false, false);
            addAndMakeVisible(scaleLabel);
        }
        panSliders[i].onValueChange = [this, i]() {
            const int trk = getBoundTrackForSlot(i);
            const float pan = static_cast<float>(panSliders[i].getValue());
            processor.tracks[trk].pan.store(pan); processor.notifyStateChanged();
            const int panValue = juce::jlimit(-64, 64, juce::roundToInt(pan * 64.0f));
            panScaleLabels[i][1].setText(juce::String(panValue), juce::dontSendNotification);
            repaint();
        };
        addAndMakeVisible(panSliders[i]);
        panValueLabels[i].setVisible(false);
        for (auto& scaleLabel : panScaleLabels[i]) scaleLabel.setVisible(false);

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
        styleEditButtons[i].getProperties().set("blueOutline", false);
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
        pluginOpenButtons[i].onStateChange = [this, i]() {
            auto& button = pluginOpenButtons[i];
            if (button.isDown()) {
                const auto centre = button.getLocalBounds().toFloat().getCentre();
                button.setTransform(juce::AffineTransform::translation(-centre.x, -centre.y)
                    .scaled(0.95f).translated(centre.x, centre.y));
            } else {
                button.setTransform(juce::AffineTransform());
            }
        };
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
        soloSecondaryOpenButtons[layer].onStateChange = [this, layer]() {
            auto& button = soloSecondaryOpenButtons[layer];
            if (button.isDown()) {
                const auto centre = button.getLocalBounds().toFloat().getCentre();
                button.setTransform(juce::AffineTransform::translation(-centre.x, -centre.y)
                    .scaled(0.95f).translated(centre.x, centre.y));
            } else {
                button.setTransform(juce::AffineTransform());
            }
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

    skinButton.setButtonText(currentSkin == 0 ? "GRAY NEON" : "DARK NEON");
    skinButton.setTooltip(currentSkin == 0 ? "Current skin: Gray Neon. Click to switch to Dark Neon."
                                           : "Current skin: Dark Neon. Click to switch to Gray Neon.");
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
    globalTransposeLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    globalTransposeLabel.setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    globalTransposeLabel.setColour(juce::Label::outlineColourId, juce::Colours::transparentBlack);
    for (int i = 0; i < 24; ++i) {
        const auto mixerGraphite = juce::Colour(0xff34383c);
        trackNameLabels[i].setColour(juce::Label::textColourId, mixerGraphite);
        trackToneLabels[i].setColour(juce::Label::textColourId, mixerGraphite);
        volumeValueLabels[i].setColour(juce::Label::textColourId, mixerGraphite);
        panValueLabels[i].setColour(juce::Label::textColourId, mixerGraphite);
        soloButtons[i].setColour(juce::ToggleButton::textColourId, mixerGraphite);
        muteButtons[i].setColour(juce::ToggleButton::textColourId, mixerGraphite);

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

bool GalaxyHunterOneEditor::keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) {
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
    // Preserve text entry, but consume all other keys so DAW shortcuts do not fire over the plugin.
    return dynamic_cast<juce::TextEditor*>(originatingComponent) == nullptr;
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
    // The arranger mixer always reserves one stable slot for each MIDI channel.
    // Loading a style changes the channel labels and content, never the layout.
    return 16;
}

void GalaxyHunterOneEditor::refreshStyleTrackLabels() {
    const bool styleLoaded = processor.loadedStylePath.isNotEmpty();

    // Keep MIDI channel order stable across every style. Empty channels remain
    // visible and can still receive an instrument assignment from the mixer.
    for (int channel = 0; channel < 16; ++channel) {
        const auto slot = static_cast<size_t>(channel);
        styleTrackIndices[slot] = styleLoaded ? 8 + channel : -1;

        if (!styleLoaded) {
            styleTrackLabels[slot] = "MIDI CH " + juce::String(channel + 1) + "\nEMPTY";
            continue;
        }

        const int program = processor.styleParser.channelPrograms[slot];
        const int bankMsb = processor.styleParser.channelBankMsb[slot];
        const int bankLsb = processor.styleParser.channelBankLsb[slot];
        const int volume = processor.styleParser.channelVolumes[slot];
        const bool percussion = processor.styleParser.isPercussionChannel(channel + 1);
        juce::String programText = percussion
            ? juce::String("DRUM KIT") + (program >= 0 ? " " + juce::String(program + 1) : juce::String())
            : (program >= 0 ? gmProgramName(program) : juce::String("Program not set"));
        if (bankMsb != 0 || bankLsb != 0)
            programText += "  B" + juce::String(bankMsb) + ":" + juce::String(bankLsb);
        const juce::String volumeText = volume >= 0 ? ("VOL " + juce::String(volume)) : juce::String("VOL --");
        styleTrackLabels[slot] = "CH " + juce::String(channel + 1)
            + "\n" + programText + "  " + volumeText;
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
    repaint(); // Keep the beat LEDs synchronized with the tempo clock.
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
        // Every interactive button in the arranger mixer uses the same 5% active/pressed scale.
        soloButtons[i].getProperties().set("pressShrinkFive", true);
        muteButtons[i].getProperties().set("pressShrinkFive", true);
        octaveDownButtons[i].getProperties().set("pressShrinkFive", true);
        octaveUpButtons[i].getProperties().set("pressShrinkFive", true);
        pluginSelectButtons[i].getProperties().set("pressShrinkFive", true);
        pluginOpenButtons[i].getProperties().set("pressShrinkFive", true);
        styleEditButtons[i].getProperties().set("pressShrinkFive", true);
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
        if (!panSliders[i].isMouseButtonDown() && std::abs(panSliders[i].getValue() - processor.tracks[trk].pan.load()) > 0.005)
            panSliders[i].setValue(processor.tracks[trk].pan.load(), juce::dontSendNotification);
        const int panValue = juce::jlimit(-64, 64,
            juce::roundToInt(static_cast<float>(panSliders[i].getValue()) * 64.0f));
        if (panScaleLabels[i][1].getText() != juce::String(panValue))
            panScaleLabels[i][1].setText(juce::String(panValue), juce::dontSendNotification);
        // The outer pan scale endpoints remain fixed; the centre readout follows the knob.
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
    bool anyPluginLoading = false;
    for (int track = 0; track < 24; ++track) {
        if (processor.isPluginLoadingForTrack(track)) {
            anyPluginLoading = true;
            break;
        }
    }
    const juce::String loadWaitText = anyPluginLoading ? "LOAD VST WAIT" : juce::String();
    if (pluginLoadWaitLabel.getText() != loadWaitText)
        pluginLoadWaitLabel.setText(loadWaitText, juce::dontSendNotification);
    pluginLoadWaitLabel.setAlpha(anyPluginLoading && blinkPhase ? 1.0f : 0.0f);
    if (anyPluginLoading && blinkPhase)
        pluginLoadWaitLabel.repaint();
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
    const auto& texture = paLookAndFeel.getPanelTexture();
    const float virtH = 704.0f;
    const float scale = juce::jmin(getWidth() / 1600.0f, getHeight() / virtH);
    const float scaleX = scale;
    const float scaleY = scale;
    const float ox = (getWidth() - 1600.0f * scale) * 0.5f;
    const float oy = (getHeight() - virtH * scale) * 0.5f;
    g.addTransform(juce::AffineTransform(scaleX, 0.0f, ox, 0.0f, scaleY, oy));

    const auto baseBackground = juce::Colour(0xff9da0a3);
    g.fillAll(baseBackground);
    g.setColour(baseBackground);
    g.fillRoundedRectangle(3.0f, 3.0f, 1594.0f, 698.0f, 13.0f);
    g.setColour(juce::Colours::black.withAlpha(0.24f));
    g.drawRoundedRectangle(3.5f, 3.5f, 1593.0f, 697.0f, 13.0f, 1.4f);
    g.setColour(juce::Colours::white.withAlpha(0.20f));
    g.drawLine(18.0f, 5.0f, 1582.0f, 5.0f, 1.0f);

    // Compact product wordmark.
    g.setColour(palette.primaryText);
    g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
    g.drawFittedText("Galaxy Hunter One", 470, 74, 94, 20, juce::Justification::centredRight, 1);
    g.setColour(skinAccent());

    

    // SCREEN 1 (Display only: Style / Part / Variation matrix, expanded to fill left side cleanly)
    const juce::Rectangle<float> scr1(68.0f, 16.0f, 390.0f, 430.0f);
    juce::ColourGradient displayWell(palette.panelTop, scr1.getX(), scr1.getY(),
                                     palette.panelBottom, scr1.getRight(), scr1.getBottom(), false);
    g.setGradientFill(displayWell);
    g.fillRoundedRectangle(scr1, 7.0f);
    if (texture.isValid()) {
        g.setTiledImageFill(texture, 0, 0, 0.88f);
        g.fillRoundedRectangle(scr1, 7.0f);
    }
    // Recessed display surround with lower-right cast shadow and polished lip.
    g.setColour(juce::Colours::black.withAlpha(gArrangerSkin == 0 ? 0.34f : 0.70f));
    g.drawRoundedRectangle(scr1.translated(1.5f, 2.5f).expanded(1.0f), 8.0f, 3.0f);
    g.setColour(juce::Colours::white.withAlpha(gArrangerSkin == 0 ? 0.30f : 0.10f));
    g.drawLine(scr1.getX() + 9.0f, scr1.getY() + 1.5f,
               scr1.getRight() - 9.0f, scr1.getY() + 1.5f, 1.0f);
    g.setColour(palette.panelEdge.withAlpha(0.80f));
    g.drawRoundedRectangle(scr1.reduced(2.0f), 6.0f, 1.0f);
    g.setColour(skinAccent().withAlpha(0.72f));
    

    // ARRANGER STATUS is raised into the space formerly occupied by the separate style-name field.
    // The loaded style name now shares its header row inside this single black status frame.
    const juce::Rectangle<float> heroCard(scr1.getX() + 10.0f, scr1.getY() + 2.0f,
                                         scr1.getWidth() - 20.0f, 106.0f);
    g.setColour(juce::Colours::black);
    g.fillRoundedRectangle(heroCard, 6.0f);
    g.fillRoundedRectangle(heroCard, 6.0f);
    g.setColour(juce::Colour(0xff55595d));
    g.drawRoundedRectangle(heroCard, 6.0f, 1.0f);

    const int sectionIndex = static_cast<int>(processor.currentSection);
    const int sectionGroup = sectionIndex <= 2 ? 0 : sectionIndex <= 6 ? 1
        : sectionIndex <= 10 ? 2 : sectionIndex == 15 ? 3 : 4;
    const juce::String sectionName = getSectionName(processor.currentSection).toUpperCase();
    const bool playing = processor.isPlaying.load();
    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
    g.drawText("ARRANGER STATUS", heroCard.getX() + 12.0f, heroCard.getY() + 5.0f, 112.0f, 13.0f,
               juce::Justification::left);
    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
    g.drawFittedText("STYLE: " + processor.loadedStyleName,
        juce::Rectangle<int>(juce::roundToInt(heroCard.getX() + 124.0f),
                             juce::roundToInt(heroCard.getY() + 4.0f), 150, 15),
        juce::Justification::centredLeft, 1);
    g.setColour(playing ? juce::Colour(0xff32d583) : juce::Colour(0xff788391));
    g.fillRoundedRectangle(heroCard.getRight() - 63.0f, heroCard.getY() + 4.0f, 51.0f, 14.0f, 3.0f);
    g.setColour(juce::Colour(0xff07110d));
    g.setFont(juce::Font(juce::FontOptions(8.0f).withStyle("Bold")));
    g.drawText(playing ? "PLAYING" : "STOPPED", heroCard.getRight() - 62.0f, heroCard.getY() + 4.0f, 49.0f, 14.0f,
               juce::Justification::centred);

    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(juce::FontOptions(21.0f).withStyle("Bold")));
    g.drawText(sectionName, heroCard.getX() + 12.0f, heroCard.getY() + 21.0f, 145.0f, 27.0f,
               juce::Justification::left, true);
    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(juce::FontOptions(9.0f)));
    g.drawText(processor.currentChord.name.isNotEmpty() ? ("CHORD  " + processor.currentChord.name) : "CHORD  -" ,
               heroCard.getX() + 170.0f, heroCard.getY() + 27.0f, 150.0f, 16.0f,
               juce::Justification::centred, true);
    g.setColour(juce::Colours::white.withAlpha(0.95f));
    g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
    g.drawText("SELECT STYLE", 208, 88, 88, 16, juce::Justification::centredRight);

    // Captions follow the five-row matrix: Intro / Main / Fill / Ending / Actions.
    {
        const std::array<std::array<const char*, 4>, 5> captions{{
            {{"INTRO A", "INTRO B", "INTRO C", ""}},
            {{"MAIN A", "MAIN B", "MAIN C", "MAIN D"}},
            {{"FILL A", "FILL B", "FILL C", "FILL D"}},
            {{"ENDING 1", "ENDING 2", "ENDING 3", "BREAK"}},
            {{"START/STOP", "MIDI PANIC", "CHORD MODE", "START MODE"}}
        }};
        const float columnX = 99.0f;
        const float columnWidth = 52.0f;
        const float columnGap = 4.0f;
        const float firstY = 136.0f;
        const float rowPitch = 60.0f;
        g.setColour(juce::Colour(0xff303438));
        g.setFont(juce::Font(juce::FontOptions(7.0f).withStyle("Bold")));
        for (size_t row = 0; row < captions.size(); ++row) {
            for (size_t col = 0; col < captions[row].size(); ++col) {
                const auto caption = captions[row][col];
                if (caption == nullptr || caption[0] == '\0') continue;
                const float x = columnX + static_cast<float>(col) * (columnWidth + columnGap);
                const float y = firstY + static_cast<float>(row) * rowPitch - 4.0f;
                g.drawFittedText(caption, juce::Rectangle<int>(juce::roundToInt(x), juce::roundToInt(y),
                    juce::roundToInt(columnWidth), 8), juce::Justification::centred, 1);
            }
        }
    }

    // Horizontal graphite separators: one line between each row of square buttons.
    {
        const float firstY = 136.0f;
        const float rowPitch = 60.0f;
        g.setColour(juce::Colour(0xff55595d));
        for (int row = 1; row < 5; ++row) {
            const float y = firstY + static_cast<float>(row) * rowPitch - 4.0f;
            g.drawLine(88.0f, y, 344.0f, y, 1.0f);
        }
    }

    const char* groupNames[5] = {"INTRO", "MAIN", "FILL", "BREAK", "ENDING"};
    const float groupGap = 4.0f;
    const float groupY = heroCard.getY() + 49.0f;
    const float groupW = (heroCard.getWidth() - 24.0f - groupGap * 4.0f) / 5.0f;
    for (int i = 0; i < 5; ++i) {
        const float gx = heroCard.getX() + 12.0f + i * (groupW + groupGap);
        const bool active = i == sectionGroup;
        g.setColour(active ? juce::Colour(0xff34383c) : juce::Colour(0xff202326));
        g.fillRoundedRectangle(gx, groupY, groupW, 16.0f, 3.0f);
        g.setColour(juce::Colours::white);
        g.drawRoundedRectangle(gx, groupY, groupW, 16.0f, 3.0f, active ? 1.2f : 0.6f);
        g.setFont(juce::Font(juce::FontOptions(8.0f).withStyle("Bold")));
        g.drawText(groupNames[i], static_cast<int>(gx), static_cast<int>(groupY), static_cast<int>(groupW), 16,
                   juce::Justification::centred);
    }

    const int beatsPerBar = juce::jlimit(1, 4, arrangerDisplayBeatsPerBar.load());
    const int barNumber = juce::jmax(1, arrangerDisplayBar.load());
    const float beatStartX = heroCard.getX() + 13.0f;
    const float beatY = heroCard.getY() + 70.0f;
    for (int beat = 1; beat <= 4; ++beat) {
        const float bx = beatStartX + (beat - 1) * 17.0f;
        const bool firstBeat = beat == 1;
        const bool activeBeat = playing && arrangerDisplayBeat.load() == beat;
        const auto ledColour = firstBeat ? juce::Colour(0xff32e875)
                                         : juce::Colour(0xffff3038);
        // Only the current beat is illuminated; beat 1 is green and beats 2-4 are red.
        g.setColour(ledColour.withAlpha(activeBeat ? 0.38f : 0.10f));
        g.fillRoundedRectangle(bx - 1.0f, beatY - 1.0f, 12.0f, 12.0f, 1.0f);
        g.setColour(activeBeat ? ledColour : ledColour.darker(0.78f));
        g.fillRect(bx, beatY, 10.0f, 10.0f);
        if (activeBeat) {
            g.setColour(ledColour.withAlpha(0.32f));
            g.drawRect(bx - 1.0f, beatY - 1.0f, 12.0f, 12.0f, 1.0f);
        }
        g.setColour(juce::Colours::white.withAlpha(0.78f));
        g.setFont(juce::Font(juce::FontOptions(7.0f).withStyle("Bold")));
        g.drawText(juce::String(beat), static_cast<int>(bx), static_cast<int>(beatY + 11.0f), 10, 9,
                   juce::Justification::centred);
    }
    g.setColour(palette.secondaryText);
    g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
    g.drawText("BAR " + juce::String(barNumber), static_cast<int>(heroCard.getX() + 91.0f),
               static_cast<int>(heroCard.getY() + 70.0f), 48, 12, juce::Justification::left);

    juce::String nextText = "AUTO FILL " + juce::String(processor.autoFillIn.load() ? "ON" : "OFF");
    if (processor.sectionChangePending || processor.playingFillBeforeNext) {
        const auto nextSection = processor.sectionChangePending ? processor.pendingSection : processor.postFillSection;
        nextText = "NEXT  " + getSectionName(nextSection).toUpperCase();
    }
    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
    g.drawText(nextText, static_cast<int>(heroCard.getX() + 12.0f), static_cast<int>(heroCard.getY() + 89.0f),
               138, 12, juce::Justification::left, true);

    // Arranger section controls are real JUCE buttons on the transport strip.

    // SCREEN 2 (combined arranger + solo mixer)
    const juce::Rectangle<float> scr2(470.0f, 70.0f, 1068.0f, 380.0f);
    // The mixer surround must remain the same silver-grey as the outer chassis.
    g.setColour(juce::Colour(0xff9da0a3));
    g.fillRect(scr2.toNearestInt());

    {
        const int arrangerCount = getActiveStyleTrackCount();
        const int slotCount = arrangerCount + 3;
        const float trackStartX = scr2.getX() + 94.0f;
        const float trackAreaWidth = scr2.getRight() - 12.0f - trackStartX;
        const float colW = trackAreaWidth / static_cast<float>(juce::jmax(1, slotCount));
        const float arrangerWidth = colW * static_cast<float>(arrangerCount);
        const int labelX = static_cast<int>(scr2.getX());
        const int labelW = 84;
        auto drawParameterTag = [&](const juce::String& caption, int y, int h = 16) {
            const juce::Rectangle<int> tag(labelX, y, labelW, h);
            g.setColour(juce::Colour(0xff34383c));
            g.setFont(juce::Font(juce::FontOptions(7.0f).withStyle("Bold")));
            g.drawText(caption, tag, juce::Justification::centredRight);
        };
        drawParameterTag("CHANNEL", 112, 18);
        drawParameterTag("PATCH", 131, 16);
        drawParameterTag("SOLO / MUTE", 141, 27);
        drawParameterTag("PANORAMA", 324, 32);
        drawParameterTag("TRANSPOSE BY OCTAVE", 367, 19);
        drawParameterTag("INSTRUMENT", 388, 19);
        g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
        g.setColour(juce::Colour(0xff34383c));
        g.drawText("ARRANGER TRACKS", static_cast<int>(trackStartX), 74, static_cast<int>(arrangerWidth), 20, juce::Justification::left);
        g.drawText("SOLO SOUNDS", static_cast<int>(trackStartX + arrangerWidth), 74,
                   static_cast<int>(colW * 3.0f), 20, juce::Justification::centred);
        // Fine black separators define every mixer channel and the arranger/solo split.
        g.setColour(juce::Colour(0xff34383c).withAlpha(0.82f));
        for (int divider = 0; divider <= slotCount; ++divider) {
            const float dx = trackStartX + static_cast<float>(divider) * colW;
            g.drawLine(dx, scr2.getY() + 35.0f, dx, scr2.getBottom() - 8.0f, 1.0f);
        }
        g.drawLine(trackStartX, scr2.getY() + 35.0f,
                   scr2.getRight() - 8.0f, scr2.getY() + 35.0f, 1.0f);
        g.drawLine(trackStartX, scr2.getBottom() - 8.0f,
                   scr2.getRight() - 8.0f, scr2.getBottom() - 8.0f, 1.0f);
        for (int i = 0; i < slotCount; ++i) {
            const int trk = getBoundTrackForSlot(i);
            const float cx = trackStartX + i * colW;
            const juce::Rectangle<float> slot(cx + 2.0f, scr2.getY() + 40.0f, colW - 4.0f, scr2.getHeight() - 42.0f);
            // Every channel bay uses the same silver-grey as the surrounding panel.
            g.setColour(juce::Colour(0xff9da0a3));
            g.fillRoundedRectangle(slot, 5.0f);
            g.setColour(juce::Colour(0xff34383c));

            // Continuous post-fader level indicator, matching the reference console.
            const float ledX = slot.getRight() - 9.0f;
            const float ledTop = slot.getY() + 62.0f;
            const float ledHeight = 140.0f;
            const float signalLevel = juce::jlimit(0.0f, 1.0f,
                meterPeakHold[static_cast<size_t>(trk)]);
            const float ledBottom = ledTop + ledHeight;
            g.setColour(juce::Colour(0xff34383c));
            g.drawLine(ledX, ledTop, ledX, ledBottom, 4.5f);
            if (signalLevel > 0.001f) {
                g.setColour(juce::Colour(0xff1844ad));
                g.drawLine(ledX, ledBottom, ledX, ledBottom - ledHeight * signalLevel, 4.5f);
            }
        }
    }

    // Hardware transport & section bar above keyboard
    const juce::Rectangle<float> barRect(54.0f, 412.0f, 1492.0f, 64.0f);
    g.setColour(juce::Colour(0xff475569).withAlpha(0.32f));


    // The redundant Fill, arrow and bracket transport mini-buttons were removed.
    // Main START / STOP button remains the single transport control.

    // Pitch Bend and Modulation are rotary encoders; the keyboard below remains untouched.
    const juce::Rectangle<float> wheelBay(6.0f, 510.0f, 264.0f, 194.0f);
    g.setColour(juce::Colour(0xff9da0a3));
    g.fillRoundedRectangle(wheelBay, 8.0f);
    g.setColour(juce::Colour(0xffe6e8e9));
    g.drawRoundedRectangle(wheelBay, 8.0f, 1.0f);
    g.setColour(palette.primaryText);
    g.drawText("PITCH BEND", 28, 531, 60, 16, juce::Justification::centred);
    g.drawText("MODULATION", 188, 531, 64, 16, juce::Justification::centred);


    // Live zone routing remains internal; the obsolete floating zone window is not shown.


}

void GalaxyHunterOneEditor::paintOverChildren(juce::Graphics& g) {
    const auto& palette = themePalette();
    const float virtualHeight = 704.0f;
    const float uniformScale = juce::jmin(getWidth() / 1600.0f, getHeight() / virtualHeight);
    const float ox = (getWidth() - 1600.0f * uniformScale) * 0.5f;
    const float oy = (getHeight() - virtualHeight * uniformScale) * 0.5f;
    g.addTransform(juce::AffineTransform(uniformScale, 0.0f, ox, 0.0f, uniformScale, oy));

    // Compact tempo and sync controls occupy the gap between Pitch Bend and Modulation.
    g.setColour(palette.secondaryText.withAlpha(0.96f));
    g.setFont(juce::Font(juce::FontOptions(8.0f).withStyle("Bold")));
    g.drawText("BPM", 116, 544, 34, 11, juce::Justification::centred);
    g.setColour(palette.secondaryText.withAlpha(0.96f));
    g.setFont(juce::Font(juce::FontOptions(6.5f).withStyle("Bold")));
    g.drawText("LEFT HAND ms", 102, 603, 72, 10, juce::Justification::centred);
     g.setColour(palette.secondaryText.withAlpha(0.96f));
     g.setFont(juce::Font(juce::FontOptions(7.0f).withStyle("Bold")));
     g.drawText("SET", 102, 658, 72, 12, juce::Justification::centred);
    const bool syncActive = processor.dawSync.load();
    if (syncActive) {
        g.setColour(juce::Colour(0xff32d583).withAlpha(0.28f));
        g.fillEllipse(116.0f, 586.0f, 14.0f, 14.0f);
    }
    g.setColour(syncActive ? juce::Colour(0xff32d583) : juce::Colour(0xff718096));
    g.fillEllipse(119.0f, 589.0f, 8.0f, 8.0f);
    g.setColour(palette.secondaryText.withAlpha(0.96f));
    g.setFont(juce::Font(juce::FontOptions(7.5f).withStyle("Bold")));
    g.drawText("SYNC", 132, 587, 30, 12, juce::Justification::centred);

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
        const float dx = 118.0f, dy = 558.0f, digitW = 8.5f, digitH = 15.0f, gap = 1.5f;
        const juce::Rectangle<float> display(dx - 2.5f, dy - 2.5f, 33.5f, 20.0f);
        g.setColour(juce::Colours::black.withAlpha(0.62f));
        g.fillRoundedRectangle(display.translated(0.0f, 2.0f).expanded(1.0f), 4.5f);
        juce::ColourGradient glass(
            gArrangerSkin == 0 ? juce::Colour(0xff1a0809) : juce::Colour(0xff041421),
            display.getX(), display.getY(),
            juce::Colour(0xff020508), display.getX(), display.getBottom(), false);
        g.setGradientFill(glass);
        g.fillRoundedRectangle(display, 4.0f);
        g.setColour(gArrangerSkin == 0 ? juce::Colour(0xff6a2525) : juce::Colour(0xff0a6b96));
        g.drawRoundedRectangle(display, 4.0f, 1.2f);
        g.setColour(juce::Colours::white.withAlpha(0.16f));
        g.drawLine(display.getX() + 3.0f, display.getY() + 1.2f,
                   display.getRight() - 3.0f, display.getY() + 1.2f, 0.7f);
        for (int d = 0; d < 3; ++d) {
            const float x = dx + d * (digitW + gap);
            const juce::Rectangle<float> segs[7] = {
                {x+1.5f,dy,5.5f,1.5f}, {x+6.5f,dy+1.0f,1.5f,5.0f},
                {x+6.5f,dy+8.5f,1.5f,5.0f}, {x+1.5f,dy+13.5f,5.5f,1.5f},
                {x,dy+8.5f,1.5f,5.0f}, {x,dy+1.0f,1.5f,5.0f},
                {x+1.5f,dy+6.75f,5.5f,1.5f}
            };
            for (int s = 0; s < 7; ++s) {
                const auto activeSegment = gArrangerSkin == 0 ? juce::Colour(0xffff2929) : juce::Colour(0xff00c8ff);
                const auto inactiveSegment = gArrangerSkin == 0 ? juce::Colour(0xff351313) : juce::Colour(0xff08243a);
                g.setColour(segments[digits[d]][s] ? activeSegment : inactiveSegment);
                g.fillRoundedRectangle(segs[s], 1.5f);
                if (segments[digits[d]][s]) {
                    g.setColour((gArrangerSkin == 0 ? juce::Colour(0xffff5555) : juce::Colour(0xff20dfff)).withAlpha(0.28f));
                    g.drawRoundedRectangle(segs[s].expanded(1.0f), 2.0f, 1.0f);
                }
            }
        }
        g.setColour(gArrangerSkin == 0 ? juce::Colour(0xffff5555) : juce::Colour(0xff20dfff));
        g.setFont(juce::Font(juce::FontOptions(8.0f).withStyle("Bold")));
        
    }
    {
        const auto triangle = [&g](juce::Rectangle<float> r, bool up) {
            juce::Path p;
            if (up) { p.startNewSubPath(r.getCentreX(), r.getY()); p.lineTo(r.getRight(), r.getBottom()); p.lineTo(r.getX(), r.getBottom()); }
            else { p.startNewSubPath(r.getX(), r.getY()); p.lineTo(r.getRight(), r.getY()); p.lineTo(r.getCentreX(), r.getBottom()); }
            p.closeSubPath();
            g.setColour(gArrangerSkin == 0 ? juce::Colour(0xffff3030) : juce::Colour(0xff00c8ff)); g.fillPath(p);
        };
        triangle({155.0f, 559.0f, 7.0f, 4.5f}, true);
        triangle({155.0f, 573.0f, 7.0f, 4.5f}, false);
    }
    if (tempoSlider.isMouseButtonDown()) {
        const auto popup = juce::Rectangle<float>(116.0f, 605.0f, 42.0f, 18.0f);
        g.setColour(juce::Colour(0xff080b10));
        g.fillRoundedRectangle(popup, 4.0f);
        g.setColour(juce::Colour(0xffff3030));
        g.drawRoundedRectangle(popup, 4.0f, 1.6f);
        g.setColour(juce::Colours::white);
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        g.drawText(juce::String(juce::roundToInt(tempoSlider.getValue())), popup.toNearestInt(), juce::Justification::centred);
    }

    // Draw the complete Volume fader caps after every child. This lets the cap
    // travel across the full slider range while remaining visible beyond the
    // slider's own clipped bounds at both endpoints.
    const auto& volumeCap = paLookAndFeel.getVerticalFaderCapImage();
    if (volumeCap.isValid()) {
        const float capAspect = static_cast<float>(volumeCap.getHeight())
            / static_cast<float>(volumeCap.getWidth());
        for (const auto& slider : volSliders) {
            if (!slider.isVisible())
                continue;
            const auto bounds = slider.getBounds().toFloat();
            const float x = (bounds.getX() - ox) / uniformScale;
            const float y = (bounds.getY() - oy) / uniformScale;
            const float width = bounds.getWidth() / uniformScale;
            const float height = bounds.getHeight() / uniformScale;
            const float capW = juce::jmin(width * 0.82f, 76.0f);
            const float capH = juce::jmin(height * 0.40f, capW * capAspect);
            const float proportion = static_cast<float>(const_cast<juce::Slider&>(slider).valueToProportionOfLength(slider.getValue()));
            // drawLinearSlider receives a viewport already inset by the
            // one-pixel thumb radius. Its additional one-pixel scale inset
            // places the first/last tick two screen pixels inside the component.
            // Convert that exact screen-pixel inset into the virtual coordinates
            // used by paintOverChildren so labels and cap centre meet those ticks.
            const float scaleEndpointInset = 2.0f / uniformScale;
            const float railTop = y + scaleEndpointInset;
            const float railBottom = y + height - scaleEndpointInset;
            const float thumbY = railBottom - proportion * (railBottom - railTop);
            g.drawImageWithin(volumeCap,
                juce::roundToInt(x + (width - capW) * 0.5f),
                juce::roundToInt(thumbY - capH * 0.5f),
                juce::roundToInt(capW), juce::roundToInt(capH),
                juce::RectanglePlacement::centred);

            // Explicitly label the two scale endpoints beside the guide.
            g.setColour(juce::Colour(0xff34383c));
            g.setFont(juce::Font(juce::FontOptions(6.5f).withStyle("Bold")));
            const float endpointLabelX = x + width * 0.5f + 4.0f;
            const float endpointLabelW = juce::jmax(10.0f, width * 0.5f - 5.0f);
            g.drawText("127",
                juce::Rectangle<float>(endpointLabelX, railTop - 3.5f, endpointLabelW, 8.0f),
                juce::Justification::centredLeft, false);
            g.drawText("0",
                juce::Rectangle<float>(endpointLabelX, railBottom - 4.5f, endpointLabelW, 8.0f),
                juce::Justification::centredLeft, false);
        }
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
    if (vx < 114.0f || vx > 160.0f || vy < 554.0f || vy > 582.0f) return;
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

    for (int i = 0; i < kStyleSectionCount; ++i) {
        const auto section = static_cast<SectionType>(i);
        const bool available = processor.styleParser.hasSection(section);
        auto& button = sectionButtons[static_cast<size_t>(i)];
        button.setVisible(true);
        button.setEnabled(available);
        if (available)
            visibleSectionTypes[static_cast<size_t>(visibleSectionCount++)] = section;
    }

    // Row-major arranger matrix: Intro, Main, Fill, Ending/Break, then actions.
    // The fourth Intro cell is intentionally empty; the remaining rows use all four columns.
    const std::array<std::array<SectionType, 4>, 4> sectionGrid{{
        {{SectionType::Intro1, SectionType::Intro2, SectionType::Intro3, SectionType::Intro1}},
        {{SectionType::MainA, SectionType::MainB, SectionType::MainC, SectionType::MainD}},
        {{SectionType::FillA, SectionType::FillB, SectionType::FillC, SectionType::FillD}},
        {{SectionType::Outro1, SectionType::Outro2, SectionType::Outro3, SectionType::Break}}
    }};
    const std::array<juce::TextButton*, 4> actionButtons{{
        &startStopBtn, &panicBtn, &chordModeButton, &startModeButton
    }};

    const float columnX = 99.0f;
    const float columnWidth = 52.0f;
    const float columnGap = 4.0f;
    const float firstY = 136.0f;
    const float tileHeight = 52.0f;
    const float rowPitch = 60.0f;
    const float scale = juce::jmin(getWidth() / 1600.0f, getHeight() / 704.0f);
    const float offsetX = (getWidth() - 1600.0f * scale) * 0.5f;
    const float offsetY = (getHeight() - 704.0f * scale) * 0.5f;

    for (size_t row = 0; row < sectionGrid.size(); ++row) {
        for (size_t col = 0; col < sectionGrid[row].size(); ++col) {
            if (row == 0 && col == 3)
                continue;
            const auto section = sectionGrid[row][col];
            const int index = static_cast<int>(section);
            const float x = columnX + static_cast<float>(col) * (columnWidth + columnGap);
            const float y = firstY + static_cast<float>(row) * rowPitch;
            partTiles[static_cast<size_t>(index)] = { x, y, columnWidth, tileHeight };

            auto& button = sectionButtons[static_cast<size_t>(index)];
            button.getProperties().set("squareSectionTile", true);
            button.getProperties().set("pressShrinkFive", true);
            const bool available = processor.styleParser.hasSection(section);
            button.setVisible(true);
            button.setEnabled(available);
            button.setButtonText("");
            button.setTooltip("Play " + getSectionName(section));
            button.setBounds(
                juce::roundToInt(offsetX + x * scale),
                juce::roundToInt(offsetY + y * scale),
                juce::jmax(1, juce::roundToInt(columnWidth * scale)),
                juce::jmax(1, juce::roundToInt(tileHeight * scale)));
            button.getProperties().set("activeSection",
                static_cast<int>(processor.currentSection) == index);
        }
    }

    // Four action controls form the final row, aligned under the four matrix columns.
    const float actionY = firstY + 4.0f * rowPitch;
    for (size_t col = 0; col < actionButtons.size(); ++col) {
        auto* button = actionButtons[col];
        const float x = columnX + static_cast<float>(col) * (columnWidth + columnGap);
        button->getProperties().set("squareSectionTile", true);
        button->getProperties().set("pressShrinkFive", true);
        button->setButtonText("");
        button->getProperties().set("transportStartStop", button == &startStopBtn);
        button->setBounds(
            juce::roundToInt(offsetX + x * scale),
            juce::roundToInt(offsetY + actionY * scale),
            juce::jmax(1, juce::roundToInt(columnWidth * scale)),
            juce::jmax(1, juce::roundToInt(tileHeight * scale)));
    }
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
        volSliders[i].setVisible(false);
        volumeValueLabels[i].setVisible(false);
        panSliders[i].setVisible(false);
        panValueLabels[i].setVisible(false);
        for (auto& scaleLabel : panScaleLabels[i]) scaleLabel.setVisible(false);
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
    // START/STOP, MIDI PANIC, CHORD MODE and START MODE are placed by
    // rebuildVisibleSectionTiles() as the final item in their own columns.
    transportPlayRect = {};
    transportStopRect = {};
    dawSyncButton.setButtonText("");
    dawSyncButton.setBounds(toScreen(116.0f, 586.0f, 14.0f, 14.0f));
    leftHandReactionInput.setBounds(toScreen(102.0f, 616.0f, 72.0f, 20.0f));
    applyLeftHandReactionButton.setBounds(toScreen(102.0f, 640.0f, 72.0f, 16.0f));
    tempoSlider.setBounds(toScreen(116.0f, 558.0f, 42.0f, 20.0f));
    tempoUpButton.setBounds(toScreen(155.0f, 558.0f, 9.0f, 12.0f));
    tempoDownButton.setBounds(toScreen(155.0f, 572.0f, 9.0f, 12.0f));
    tempoUpButton.setAlpha(0.0f);
    tempoDownButton.setAlpha(0.0f);

    // Keep the interactive controls aligned with the two painted wheel wells.
    pitchWheelSlider.setBounds(toScreen(6.0f, 548.0f, 104.0f, 128.0f));
    modulationWheelSlider.setBounds(toScreen(166.0f, 548.0f, 104.0f, 128.0f));

    // SELECT STYLE sits inside the ARRANGER STATUS card with its caption painted to the left.
    loadStyBtn.setButtonText("");
    loadStyBtn.setBounds(toScreen(300.0f, 88.0f, 72.0f, 16.0f));
    // SELECT STYLE and OPTIONS live inside the black ARRANGER STATUS display.
    // OPTIONS matches the 36 px height used by the Style Editor track buttons.
    vstOptionsBtn.setBounds(toScreen(376.0f, 88.0f, 82.0f, 36.0f));
    // Global transpose label and its arrows share the same horizontal control row.
    const float topY = 18.0f, topH = 48.0f;
    loadSelectedVstiBtn.setButtonText("LOAD VST INSTRUMENTS");
    loadDrumsVstiBtn.setButtonText("LOAD VST DRUMS");
    globalTransposeLabel.setBounds(toScreen(790.0f, 34.0f, 122.0f, 16.0f));
     globalTransposeLabel.setJustificationType(juce::Justification::centred);
    globalTransposeUpButton.setBounds(toScreen(818.0f, 22.0f, 38.0f, 42.0f));
    globalTransposeDownButton.setBounds(toScreen(860.0f, 22.0f, 38.0f, 42.0f));
    loadDrumsVstiBtn.setBounds(toScreen(952.0f, topY, 120.0f, topH));
    pluginLoadWaitLabel.setBounds(toScreen(1078.0f, topY, 124.0f, topH));
    loadSelectedVstiBtn.setBounds(toScreen(1208.0f, topY, 140.0f, topH));
    skinButton.setBounds(toScreen(1356.0f, topY, 100.0f, topH));
    showVstiStatusBtn.setBounds(toScreen(1464.0f, topY, 130.0f, topH));
    scanPluginsBtn.setVisible(false);
    // Keep the live VST scan message inside the black ARRANGER STATUS card.
    // It shares the bottom row with AUTO FILL / NEXT, without covering the beat display.
    scanStatusLabel.setBounds(toScreen(230.0f, 104.0f, 210.0f, 14.0f));

    // Single combined mixer; the former bank-switch buttons are no longer displayed.
    arrangerMixerBtn.setVisible(false);
    soloSoundsBtn.setVisible(false);

    // Obsolete L1/L2/L3 enable, VST and track-routing controls were removed from the GUI.

    // Combined mixer with a fixed left-hand label rail.
    const int activeCount = getActiveStyleTrackCount() + 3;
    const float mixX = 564.0f, mixY = 112.0f, mixW = 962.0f, mixH = 330.0f;
    const float colW = mixW / static_cast<float>(juce::jmax(1, activeCount));
    for (int i = 0; i < activeCount; ++i) {
        // Every interactive button in the arranger mixer uses the same 5% active/pressed scale.
        soloButtons[i].getProperties().set("pressShrinkFive", true);
        muteButtons[i].getProperties().set("pressShrinkFive", true);
        octaveDownButtons[i].getProperties().set("pressShrinkFive", true);
        octaveUpButtons[i].getProperties().set("pressShrinkFive", true);
        pluginSelectButtons[i].getProperties().set("pressShrinkFive", true);
        pluginOpenButtons[i].getProperties().set("pressShrinkFive", true);
        styleEditButtons[i].getProperties().set("pressShrinkFive", true);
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
        const float toggleW = buttonHalfWidth;
        const float toggleH = 18.0f;
        const float soloX = tx + 4.0f;
        const float muteX = tx + 6.0f + buttonHalfWidth;
        soloButtons[i].setVisible(true);
        soloButtons[i].setToggleState(processor.tracks[trk].solo.load(), juce::dontSendNotification);
        soloButtons[i].setBounds(toScreen(soloX, mixY + 34.0f, toggleW, toggleH));
        soloButtons[i].setColour(juce::ToggleButton::textColourId, juce::Colour(0xff34383c));
        muteButtons[i].setVisible(true);
        muteButtons[i].setToggleState(processor.tracks[trk].muted.load(), juce::dontSendNotification);
        muteButtons[i].setBounds(toScreen(muteX, mixY + 34.0f, toggleW, toggleH));
        muteButtons[i].setColour(juce::ToggleButton::textColourId, juce::Colour(0xff34383c));
        volSliders[i].setVisible(true);
        volSliders[i].setValue(processor.tracks[trk].volume.load(), juce::dontSendNotification);
        // Hide the old numeric readout above the panorama knobs.
        volumeValueLabels[i].setVisible(false);
        volumeValueLabels[i].setText(juce::String(juce::roundToInt(volSliders[i].getValue() * 127.0)), juce::dontSendNotification);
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
        // Restore the original full-height Volume scale geometry from commit c768022.
        volSliders[i].setBounds(toScreen(tx + 2.0f, mixY + 60.0f, colW - 13.0f, 140.0f));
        panSliders[i].setVisible(true);
        panSliders[i].setValue(processor.tracks[trk].pan.load(), juce::dontSendNotification);
        // Expand the pan slider's drawing viewport vertically; retain the original ring diameter and move it slightly up to clear the scale label.
        panSliders[i].setBounds(toScreen(tx + 2.0f, mixY + 208.0f, colW - 4.0f, 40.0f));
        const float panScaleX = tx + 2.0f;
        const float panScaleWidth = (colW - 4.0f) / 3.0f;
        for (int tick = 0; tick < 3; ++tick) {
            auto& scaleLabel = panScaleLabels[i][static_cast<size_t>(tick)];
            scaleLabel.setVisible(tick == 1);
            if (tick == 1)
                scaleLabel.setBounds(toScreen(panScaleX, mixY + 249.0f,
                                              colW - 4.0f, 8.0f));
        }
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
            const float editW = juce::jmax(36.0f, colW - 6.0f);
            const float editX = tx + (colW - editW) * 0.5f;
            styleEditButtons[i].setBounds(toScreen(editX, mixY + 294.0f, editW, 36.0f));
        } else {
            styleEditButtons[i].setEnabled(false);
            styleEditButtons[i].setBounds(0, 0, 0, 0);
            const int layer = juce::jlimit(0, 2, i - arrangerCount);
            const int secTrk = juce::jlimit(0, 7, processor.soloZoneSecondaryTrack[static_cast<size_t>(layer)].load());
            soloSecondaryOpenButtons[layer].getProperties().set("pressShrinkFive", true);
            soloSecondarySelectButtons[layer].getProperties().set("pressShrinkFive", true);
            soloSecondaryOpenButtons[layer].setVisible(true);
            soloSecondaryOpenButtons[layer].setBounds(toScreen(tx + 3.0f, mixY + 298.0f, 20.0f, 18.0f));
            soloSecondarySelectButtons[layer].setVisible(true);
            soloSecondarySelectButtons[layer].setButtonText(processor.tracks[secTrk].hostedPluginName);
            soloSecondarySelectButtons[layer].setBounds(toScreen(tx + 25.0f, mixY + 298.0f,
                                                                 juce::jmax(1.0f, colW - 28.0f), 18.0f));
        }
    }


    // The left rail carries only the STYLE EDITOR caption; each arranger track owns its button.
    styleEditorLabel.setBounds(toScreen(477.0f, 414.0f, 84.0f, 19.0f));
    styleEditorLabel.setFont(juce::Font(juce::FontOptions(7.0f).withStyle("Bold")));
    styleEditorLabel.setColour(juce::Label::textColourId, juce::Colour(0xff34383c));
    styleEditorLabel.setJustificationType(juce::Justification::centredRight);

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
    const auto kbRect = toScreen(278.0f, 520.0f, 1274.0f, 184.0f);
    pianoKeyboard.setVisible(true);
    splitPointMarker.setVisible(true);
    pianoKeyboard.setBounds(kbRect);
    const auto markerRect = toScreen(278.0f, 488.0f, 1274.0f, 28.0f);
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

    // Keep every interactive control above decorative children and painted
    // panel elements after all bounds and visibility changes are applied.
    for (auto* child : getChildren()) {
        if (dynamic_cast<juce::Button*>(child) != nullptr
            || dynamic_cast<juce::Slider*>(child) != nullptr)
            child->toFront(false);
    }
    // Reassert the Volume faders as the final/topmost controls after all
    // decorative and interactive children have been reordered.
    for (auto& slider : volSliders)
        slider.toFront(false);
}
