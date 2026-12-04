#include "PluginEditor.h"

NoctraVoxAudioProcessorEditor::NoctraVoxAudioProcessorEditor(NoctraVoxAudioProcessor& p)
: AudioProcessorEditor(&p), processor(p)
{
    setSize(900, 650);
    brand.setText("NOCTRA", juce::dontSendNotification);
    brand.setFont(juce::Font(juce::FontOptions(30.0f, juce::Font::bold)));
    brand.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(brand);
    subtitle.setText("VOX  /  VOCAL PROCESSOR", juce::dontSendNotification);
    subtitle.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    subtitle.setColour(juce::Label::textColourId, juce::Colour(0xffff4545));
    addAndMakeVisible(subtitle);

    const std::pair<const char*, const char*> controls[] = {
        {"input","INPUT"},{"drive","PREAMP"},{"air","AIR"},
        {"eqLow","LOW"},{"eqLowMid","LOW MID"},{"eqMid","MID"},{"eqHighMid","HIGH MID"},{"eqHigh","HIGH"},{"eqTrim","TRIM"},
        {"comp","COMP"},{"deess","DE-ESS"},{"gate","GATE"},
        {"reverbMix","REVERB"},{"reverbSize","SIZE"},{"delayMix","DELAY"},{"delayTime","TIME"},{"duck","DUCK"},
        {"formant","FORMANT"},{"chorus","CHORUS"},{"autopan","AUTO PAN"},{"sat","SAT"},
        {"retune","RETUNE"},{"human","HUMANIZE"},{"vibrato","VIBRATO"},{"output","OUTPUT"}
    };
    for (auto [id, title] : controls) {
        auto* k = new Knob();
        k->slider = std::make_unique<juce::Slider>();
        k->slider->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        k->slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 18);
        k->slider->setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffef3038));
        k->slider->setColour(juce::Slider::thumbColourId, juce::Colours::white);
        k->slider->setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
        k->slider->setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff202024));
        k->label = std::make_unique<juce::Label>();
        k->label->setText(title, juce::dontSendNotification);
        k->label->setJustificationType(juce::Justification::centred);
        k->label->setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
        k->label->setColour(juce::Label::textColourId, juce::Colour(0xffdddddf));
        addAndMakeVisible(*k->slider);
        addAndMakeVisible(*k->label);
        k->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.parameters, id, *k->slider);
        knobs.add(k);
    }
}

void NoctraVoxAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff101013));
    g.setColour(juce::Colour(0xff1b1b20));
    g.fillRoundedRectangle(18.0f, 82.0f, (float)getWidth()-36.0f, (float)getHeight()-100.0f, 12.0f);
    g.setColour(juce::Colour(0xffe52b35));
    g.fillRect(18, 82, 4, getHeight()-100);
    g.setColour(juce::Colour(0xff33333a));
    g.drawHorizontalLine(68, 18.0f, (float)getWidth()-18.0f);
    g.setColour(juce::Colour(0xffef3038));
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    g.drawText("TUNE     PREAMP     EQ     DYNAMICS     SPACE     FX     AIR", 24, 54, getWidth()-48, 20, juce::Justification::centredLeft);
    g.setColour(juce::Colour(0xff77777f));
    g.drawText("VST3  •  64-BIT  •  REAL-TIME VOCAL CHAIN", 22, getHeight()-24, getWidth()-44, 14, juce::Justification::centredRight);
}

void NoctraVoxAudioProcessorEditor::resized()
{
    brand.setBounds(24, 12, 250, 38);
    subtitle.setBounds(250, 22, 260, 20);
    const int cols = 6;
    const int rows = 4;
    const int left = 34, top = 98, areaW = getWidth()-68, areaH = getHeight()-144;
    const int cellW = areaW / cols, cellH = areaH / rows;
    for (int i=0; i<knobs.size(); ++i) {
        const int r=i/cols, c=i%cols;
        const int x=left+c*cellW, y=top+r*cellH;
        knobs[i]->label->setBounds(x, y, cellW, 18);
        knobs[i]->slider->setBounds(x+4, y+18, cellW-8, cellH-20);
    }
}
