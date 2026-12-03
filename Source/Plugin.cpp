#include <juce_audio_processors/juce_audio_processors.h>
#include "PitchShifter.h"

namespace
{
constexpr auto pitchId = "pitch";

class BasePitchAudioProcessor final : public juce::AudioProcessor
{
public:
    BasePitchAudioProcessor()
        : AudioProcessor(BusesProperties()
              .withInput("Input", juce::AudioChannelSet::stereo(), true)
              .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    {
    }

    const juce::String getName() const override { return "BasePitch"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.017; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    bool isBusesLayoutSupported(const BusesLayout& layout) const override
    {
        const auto& output = layout.getMainOutputChannelSet();
        return output == layout.getMainInputChannelSet()
            && (output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo());
    }

    void prepareToPlay(double sampleRate, int) override
    {
        shifter.prepare(sampleRate, pitch.load(std::memory_order_relaxed));
        setLatencySamples(shifter.getLatencySamples());
    }

    void releaseResources() override {}
    void reset() override { shifter.reset(pitch.load(std::memory_order_relaxed)); }

    using AudioProcessor::processBlock;
    using AudioProcessor::processBlockBypassed;

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        process(buffer, pitch.load(std::memory_order_relaxed));
    }

    void processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        process(buffer, 0.0f);
    }

    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;

    void getStateInformation(juce::MemoryBlock& data) override
    {
        if (const auto xml = parameters.copyState().createXml())
            copyXmlToBinary(*xml, data);
    }

    void setStateInformation(const void* data, int size) override
    {
        if (const auto xml = getXmlFromBinary(data, size); xml && xml->hasTagName(parameters.state.getType()))
            parameters.replaceState(juce::ValueTree::fromXml(*xml));
    }

    juce::AudioProcessorValueTreeState parameters { *this, nullptr, "BasePitchState", makeParameters() };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout makeParameters()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { pitchId, 1 }, "Pitch",
            juce::NormalisableRange<float> { -12.0f, 12.0f, 0.01f }, 0.0f,
            juce::AudioParameterFloatAttributes().withLabel("st")));
        return layout;
    }

    void process(juce::AudioBuffer<float>& buffer, float semitones) noexcept
    {
        const juce::ScopedNoDenormals noDenormals;
        shifter.process(buffer.getArrayOfWritePointers(), buffer.getNumChannels(),
                        buffer.getNumSamples(), semitones);
    }

    std::atomic<float>& pitch = *parameters.getRawParameterValue(pitchId);
    PitchShifter shifter;
};

class BasePitchEditor final : public juce::AudioProcessorEditor
{
public:
    explicit BasePitchEditor(BasePitchAudioProcessor& owner)
        : AudioProcessorEditor(owner)
    {
        knob.setName("Pitch");
        knob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        knob.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 84, 26);
        knob.setTextValueSuffix(" st");
        knob.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff8cdec6));
        knob.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff343d48));
        knob.setColour(juce::Slider::thumbColourId, juce::Colour(0xffdcf3eb));
        knob.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffe4ebf2));
        knob.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff222a34));
        knob.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff343d48));
        addAndMakeVisible(knob);
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            owner.parameters, pitchId, knob);
        setSize(220, 208);
    }

    void paint(juce::Graphics& graphics) override
    {
        graphics.fillAll(juce::Colour(0xff171d25));
        graphics.setColour(juce::Colour(0xffe4ebf2));
        graphics.setFont(juce::FontOptions(18.0f));
        graphics.drawText("Pitch", getLocalBounds().removeFromTop(48), juce::Justification::centred);
    }

    void resized() override
    {
        knob.setBounds(getLocalBounds().withTrimmedTop(48).withTrimmedBottom(20).reduced(38, 0));
    }

private:
    juce::Slider knob;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

juce::AudioProcessorEditor* BasePitchAudioProcessor::createEditor()
{
    return new BasePitchEditor(*this);
}
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BasePitchAudioProcessor();
}
