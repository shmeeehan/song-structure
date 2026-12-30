// Connects Engine.h to Ableton: controls, saving and the window. A new effect rarely needs changes here.
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"

namespace
{
const juce::Colour background { 0xff17181c }, track { 0xff34363e }, accent { (juce::uint32) PLUGIN_ACCENT }, text { 0xfff2f0ec };

double toValue (const fx::Param& p, double n)
{
    return p.logarithmic ? p.min * std::pow (p.max / p.min, n) : p.min + n * (p.max - p.min);
}

double toNormal (const fx::Param& p, double v)
{
    return p.logarithmic ? std::log (v / p.min) / std::log (p.max / p.min) : (v - p.min) / (p.max - p.min);
}

juce::String show (const fx::Param& p, double v)
{
    if (p.max - p.min > 500.0 && v >= 100.0)
        return juce::String (juce::roundToInt (v));
    return juce::String (v, p.max - p.min > 10.0 ? 1 : 2);
}
}

class PluginProcessor final : public juce::AudioProcessor
{
public:
    PluginProcessor()
        : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                           .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          state (*this, nullptr, "State", createParameters())
    {
        for (int i = 0; i < fx::numParams; ++i)
            values[(size_t) i] = state.getRawParameterValue (fx::params[i].id);
    }

    void prepareToPlay (double sampleRate, int) override { update(); engine.prepare (sampleRate); }
    void releaseResources() override                     {}
    void reset() override                                { engine.reset(); }

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    {
        const auto out = layouts.getMainOutputChannelSet();
        return out == layouts.getMainInputChannelSet()
            && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
    }

    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        const juce::ScopedNoDenormals noDenormals;
        if (buffer.getNumChannels() == 0)
            return;

        update();
        if (auto* head = getPlayHead())
            if (const auto position = head->getPosition())
                engine.setTransport (position->getBpm().orFallback (120.0),
                                     position->getPpqPosition().orFallback (0.0),
                                     position->getIsPlaying());

        engine.process (buffer.getWritePointer (0),
                        buffer.getWritePointer (buffer.getNumChannels() > 1 ? 1 : 0),
                        buffer.getNumSamples());
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                             { return true; }
    const juce::String getName() const override                 { return JucePlugin_Name; }
    bool acceptsMidi() const override                           { return false; }
    bool producesMidi() const override                          { return false; }
    double getTailLengthSeconds() const override                { return fx::tailSeconds; }
    int getNumPrograms() override                               { return 1; }
    int getCurrentProgram() override                            { return 0; }
    void setCurrentProgram (int) override                       {}
    const juce::String getProgramName (int) override            { return {}; }
    void changeProgramName (int, const juce::String&) override  {}

    void getStateInformation (juce::MemoryBlock& destination) override
    {
        if (const auto xml = state.copyState().createXml())
            copyXmlToBinary (*xml, destination);
    }

    void setStateInformation (const void* data, int size) override
    {
        if (const auto xml = getXmlFromBinary (data, size))
            if (xml->hasTagName (state.state.getType()))
                state.replaceState (juce::ValueTree::fromXml (*xml));
    }

    juce::AudioProcessorValueTreeState state;

private:
    void update()
    {
        for (int i = 0; i < fx::numParams; ++i)
            engine.set (i, *values[(size_t) i]);
    }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;
        for (const auto& p : fx::params)
        {
            const juce::ParameterID id { p.id, 1 };
            if (p.toggle)
            {
                layout.add (std::make_unique<juce::AudioParameterBool> (id, p.name, p.initial > 0.5));
                continue;
            }
            juce::NormalisableRange<float> range {
                (float) p.min, (float) p.max,
                [p] (float, float, float n) { return (float) toValue (p, n); },
                [p] (float, float, float v) { return (float) toNormal (p, v); },
                [p] (float, float, float v) { return juce::jlimit ((float) p.min, (float) p.max, v); } };
            layout.add (std::make_unique<juce::AudioParameterFloat> (id, p.name, range, (float) p.initial,
                juce::AudioParameterFloatAttributes().withLabel (p.unit)
                    .withStringFromValueFunction ([p] (float v, int) { return show (p, v); })));
        }
        return layout;
    }

    std::array<std::atomic<float>*, (size_t) fx::numParams> values {};
    fx::Engine engine;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};

class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor (PluginProcessor& p) : AudioProcessorEditor (p)
    {
        for (const auto& param : fx::params)
        {
            if (param.toggle)
            {
                auto* b = buttons.add (new juce::ToggleButton (param.name));
                b->setColour (juce::ToggleButton::textColourId, text);
                b->setColour (juce::ToggleButton::tickColourId, accent);
                b->setColour (juce::ToggleButton::tickDisabledColourId, text.withAlpha (0.5f));
                addAndMakeVisible (b);
                buttonLinks.add (new juce::AudioProcessorValueTreeState::ButtonAttachment (p.state, param.id, *b));
                continue;
            }
            auto* k = knobs.add (new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow));
            k->setColour (juce::Slider::rotarySliderFillColourId, accent);
            k->setColour (juce::Slider::rotarySliderOutlineColourId, track);
            k->setColour (juce::Slider::thumbColourId, text);
            k->setColour (juce::Slider::textBoxTextColourId, text);
            k->setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            k->setTitle (param.name);
            addAndMakeVisible (k);
            knobLinks.add (new juce::AudioProcessorValueTreeState::SliderAttachment (p.state, param.id, *k));
            k->setTextValueSuffix (" " + juce::String (param.unit));
            k->setDoubleClickReturnValue (true, param.initial);

            auto* l = labels.add (new juce::Label ({}, param.name));
            l->setJustificationType (juce::Justification::centred);
            l->setColour (juce::Label::textColourId, text);
            addAndMakeVisible (l);
        }
        columns = juce::jlimit (1, 4, juce::jmax (knobs.size(), 1));
        rows = (knobs.size() + columns - 1) / columns;
        setSize (juce::jmax (240, 40 + columns * 130), 64 + rows * 170 + (buttons.isEmpty() ? 0 : 40 + 34 * ((buttons.size() - 1) / columns)));
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (background);
        g.setColour (text);
        g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
        g.drawText (JucePlugin_Name, 0, 14, getWidth(), 24, juce::Justification::centred);
    }

    void resized() override
    {
        const int cell = (getWidth() - 40) / columns;
        for (int i = 0; i < knobs.size(); ++i)
        {
            const int x = 20 + (i % columns) * cell, y = 48 + (i / columns) * 170;
            labels[i]->setBounds (x, y, cell, 22);
            knobs[i]->setBounds (x + (cell - 120) / 2, y + 22, 120, 140);
        }
        for (int i = 0; i < buttons.size(); ++i)
            buttons[i]->setBounds (20 + (i % columns) * cell + (cell - 110) / 2, 52 + rows * 170 + (i / columns) * 34, 110, 28);
    }

private:
    int columns = 1, rows = 0;
    juce::OwnedArray<juce::Slider> knobs;
    juce::OwnedArray<juce::Label> labels;
    juce::OwnedArray<juce::ToggleButton> buttons;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> knobLinks;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::ButtonAttachment> buttonLinks;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};

juce::AudioProcessorEditor* PluginProcessor::createEditor() { return new PluginEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()    { return new PluginProcessor(); }
