#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <editor/editor.h>
#include <samplerealm/PeakMeter.h>
#include "Parameters.h"
#include "dsp/Effect.h"

// Only with PLUGIN_LICENSING=moonbase
#if JUCE_MODULE_AVAILABLE_moonbase
 #include <moonbase/moonbase.h>
#endif

// Only with PLUGIN_LICENSING=samplerealm
#if JUCE_MODULE_AVAILABLE_activation
 #include <activation/activation.h>
#endif

// Not with PLUGIN_LICENSING=moonbase
#if JUCE_MODULE_AVAILABLE_updates
 #include <updates/updates.h>
#endif

//==============================================================================
class AudioPluginAudioProcessor final : public juce::AudioProcessor
{
public:
    //==============================================================================
    AudioPluginAudioProcessor();
    ~AudioPluginAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void numChannelsChanged() override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }
    PeakMeter& getOutputMeter()                    { return outputMeter; }
    PresetManager& getPresetManager()              { return presetManager; }

    static PresetManager::Config createPresetConfig();

   #if JUCE_MODULE_AVAILABLE_activation
    // Made on first use, by an editor: it reads the licence file
    licensing::Activation& getActivation();
   #endif

   #if JUCE_MODULE_AVAILABLE_updates
    // Made on first use, by an editor: it reads its file, and asks the website only once an editor opens
    updates::UpdateCheck& getUpdateCheck();
   #endif

private:
    juce::AudioProcessorValueTreeState apvts { *this, nullptr, "Parameters",
                                               createParameterLayout (ParameterSpecs::all, Parameters::versionHint) };
    PresetManager presetManager { apvts, createPresetConfig() };

    Effect effect;

    PeakMeter outputMeter { getTotalNumOutputChannels() };

   #if JUCE_MODULE_AVAILABLE_activation
    std::unique_ptr<licensing::Activation> activation;
   #endif

   #if JUCE_MODULE_AVAILABLE_updates
    std::unique_ptr<updates::UpdateCheck> updateCheck;
   #endif

   #if JUCE_MODULE_AVAILABLE_moonbase
    MoonbaseLicence licence;
   #endif

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioPluginAudioProcessor)
};
