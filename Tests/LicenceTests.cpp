#include <catch2/catch_test_macros.hpp>

#include "TestHelpers.h"

// Only with PLUGIN_LICENSING=moonbase. The other tests run licensed
#if JUCE_MODULE_AVAILABLE_moonbase

using namespace TestHelpers;

//==============================================================================
TEST_CASE ("Without a licence an effect passes its input on, and an instrument is silent", "[licence]")
{
    const Unlicensed noLicence;

    ProcessorFixture unlicensed;
    setParameter (unlicensed.processor, Parameters::masterGainId, -6.0f);

    constexpr float input = 0.5f;
    auto buffer = makeConstantBuffer (2, blockSize, input);
    process (unlicensed.processor, buffer);

   #if JucePlugin_IsSynth
    constexpr float expected = 0.0f;
   #else
    constexpr float expected = input;
   #endif

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        CHECK (juce::exactlyEqual (buffer.getSample (channel, 0), expected));
        CHECK (juce::exactlyEqual (buffer.getSample (channel, blockSize - 1), expected));
        CHECK (juce::exactlyEqual (unlicensed.processor.getOutputMeter().readAndReset (channel), expected));
    }
}

#endif
