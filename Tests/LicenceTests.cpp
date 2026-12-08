#include <catch2/catch_test_macros.hpp>

#include "TestHelpers.h"

// Only with PLUGIN_LICENSING=moonbase. The other tests run licensed
#if JUCE_MODULE_AVAILABLE_moonbase_licensing

using namespace TestHelpers;

//==============================================================================
TEST_CASE ("Without a licence the output is silent", "[licence]")
{
    MoonbaseLicence::stayOffline (false);
    const juce::ScopeGuard licensedAgain { [] { MoonbaseLicence::stayOffline (true); } };

    ProcessorFixture unlicensed;

    auto buffer = makeConstantBuffer (2, blockSize, 0.5f);
    process (unlicensed.processor, buffer);

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        CHECK (buffer.getMagnitude (channel, 0, blockSize) == 0.0f);
        CHECK (unlicensed.processor.getOutputMeter().readAndReset (channel) == 0.0f);
    }
}

#endif
