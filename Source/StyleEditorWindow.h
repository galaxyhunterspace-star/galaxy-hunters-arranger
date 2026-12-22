#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "StyleParser.h"
class StyleEditorWindow final : public juce::DocumentWindow {
public: StyleEditorWindow(StyleParser&,juce::File,std::function<void(const juce::File&)> = {}); void closeButtonPressed() override;
private: class Content;
};