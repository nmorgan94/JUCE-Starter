#include "PluginProcessor.h"
#include "shared/EffectSettings.h"
#include <BinaryData.h>
#include <webview_editor/webview_editor.h>

// As EDITOR_WIDTH and EDITOR_HEIGHT in ui/src/Editor.tsx
static constexpr int editorWidth = 440;
static constexpr int editorHeight = 312;

//==============================================================================
AudioPluginAudioProcessor::AudioPluginAudioProcessor()
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       )
{
}

AudioPluginAudioProcessor::~AudioPluginAudioProcessor()
{
}

PresetManager::Config AudioPluginAudioProcessor::createPresetConfig()
{
    PresetManager::Config config;
    config.fileExtension = PLUGIN_PRESET_EXTENSION;
    config.userDirectory = PresetManager::getDefaultUserDirectory (JucePlugin_Manufacturer, JucePlugin_Name);
    config.author        = JucePlugin_Manufacturer;
    config.formatVersion = Parameters::versionHint;

    // Factory presets are embedded from Assets/Presets
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        const auto* resource = BinaryData::namedResourceList[i];

        if (! juce::String (BinaryData::originalFilenames[i]).endsWithIgnoreCase (config.fileExtension))
            continue;

        int size = 0;

        if (const auto* data = BinaryData::getNamedResource (resource, size))
            config.factoryPresets.emplace_back (data, (size_t) size);
    }

    return config;
}

//==============================================================================
const juce::String AudioPluginAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool AudioPluginAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool AudioPluginAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool AudioPluginAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double AudioPluginAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int AudioPluginAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1. Presets are managed in the plugin UI instead.
}

int AudioPluginAudioProcessor::getCurrentProgram()
{
    return 0;
}

void AudioPluginAudioProcessor::setCurrentProgram (int index)
{
    juce::ignoreUnused (index);
}

const juce::String AudioPluginAudioProcessor::getProgramName (int index)
{
    juce::ignoreUnused (index);
    return {};
}

void AudioPluginAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void AudioPluginAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused (samplesPerBlock);
    effect.prepare (sampleRate);

   #if JUCE_MODULE_AVAILABLE_moonbase
    licence.prepare (sampleRate, getTotalNumOutputChannels(), samplesPerBlock);
   #endif
}

void AudioPluginAudioProcessor::numChannelsChanged()
{
    outputMeter.setNumChannels (getTotalNumOutputChannels());
}

void AudioPluginAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

bool AudioPluginAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}

void AudioPluginAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                              juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);

    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    // In case we have more outputs than inputs, this code clears any output
    // channels that didn't contain input data, (because these aren't
    // guaranteed to be empty - they may contain garbage).
    // This is here to avoid people getting screaming feedback
    // when they first compile a plugin, but obviously you don't need to keep
    // this code if your algorithm always overwrites all the output channels.
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    effect.setSettings (makeEffectSettings ([this] (const ParameterSpecs::Spec& spec) -> float
    {
        return *apvts.getRawParameterValue (spec.id);
    }));

    // Without a licence the input goes on as it came, which for an instrument is silence
   #if JUCE_MODULE_AVAILABLE_moonbase
    licence.keepInput (buffer, totalNumInputChannels);
   #endif

    effect.process (buffer, Transport::from (getPlayHead()));

   #if JUCE_MODULE_AVAILABLE_moonbase
    licence.restoreInput (buffer);
   #endif

    outputMeter.process (buffer);
}

//==============================================================================
bool AudioPluginAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

#if JUCE_MODULE_AVAILABLE_activation
licensing::Activation& AudioPluginAudioProcessor::getActivation()
{
    if (activation == nullptr)
        activation = std::make_unique<licensing::Activation>();

    return *activation;
}
#endif

#if JUCE_MODULE_AVAILABLE_updates
updates::UpdateCheck& AudioPluginAudioProcessor::getUpdateCheck()
{
    if (updateCheck == nullptr)
        updateCheck = std::make_unique<updates::UpdateCheck>();

    return *updateCheck;
}
#endif

juce::AudioProcessorEditor* AudioPluginAudioProcessor::createEditor()
{
    WebViewEditor::Plugin plugin { .specs = ParameterSpecs::all,
                                   .parameters = apvts,
                                   .presets = &presetManager,
                                   .meter = &outputMeter,
                                   .width = editorWidth,
                                   .height = editorHeight,
                                   // --color-background in ui/src/styles.css
                                   .background = juce::Colour (0xff0d0916) };

   #if JUCE_MODULE_AVAILABLE_activation
    plugin.activation = &getActivation();
   #endif

   #if JUCE_MODULE_AVAILABLE_updates
    plugin.updates = &getUpdateCheck();
   #endif

   #if JUCE_MODULE_AVAILABLE_moonbase
    licence.addTo (plugin);
   #endif

    return new WebViewEditor (*this, plugin);
}

//==============================================================================
void AudioPluginAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    presetManager.addPresetInfoTo (state);

    if (const auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void AudioPluginAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);

    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        presetManager.restoreState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AudioPluginAudioProcessor();
}
