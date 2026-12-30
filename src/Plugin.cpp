// Song Structure inside Ableton. Sound passes through untouched. The window is the page in web/page, and this file
// connects that page to the project: saving, the playhead, and the files shared with the helper script.
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <BinaryData.h>

class PluginProcessor final : public juce::AudioProcessor
{
public:
    PluginProcessor()
        : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                           .withOutput ("Output", juce::AudioChannelSet::stereo(), true)) {}

    void prepareToPlay (double, int) override  {}
    void releaseResources() override           {}

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    {
        const auto out = layouts.getMainOutputChannelSet();
        return out == layouts.getMainInputChannelSet()
            && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
    }

    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override
    {
        if (auto* head = getPlayHead())
            if (const auto position = head->getPosition())
            {
                beat = position->getPpqPosition().orFallback (0.0);
                playing = position->getIsPlaying();
            }
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                             { return true; }
    const juce::String getName() const override                 { return JucePlugin_Name; }
    bool acceptsMidi() const override                           { return false; }
    bool producesMidi() const override                          { return false; }
    double getTailLengthSeconds() const override                { return 0.0; }
    int getNumPrograms() override                               { return 1; }
    int getCurrentProgram() override                            { return 0; }
    void setCurrentProgram (int) override                       {}
    const juce::String getProgramName (int) override            { return {}; }
    void changeProgramName (int, const juce::String&) override  {}

    void getStateInformation (juce::MemoryBlock& destination) override
    {
        const auto text = getSong();
        destination.replaceAll (text.toRawUTF8(), text.getNumBytesAsUTF8());
    }

    void setStateInformation (const void* data, int size) override
    {
        const juce::ScopedLock guard (lock);
        song = juce::String::fromUTF8 (static_cast<const char*> (data), size);
        ++loads;
    }

    juce::String getSong() const   { const juce::ScopedLock guard (lock); return song; }

    void setSong (const juce::String& text)
    {
        {
            const juce::ScopedLock guard (lock);
            if (song == text)
                return;
            song = text;
        }
        updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
    }

    std::atomic<double> beat { 0.0 };
    std::atomic<bool> playing { false };
    std::atomic<int> loads { 0 };   // goes up when the project hands over a saved song

private:
    juce::CriticalSection lock;
    juce::String song;              // the page's own text (JSON), kept as it is

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};

class PluginEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PluginEditor (PluginProcessor& p) : AudioProcessorEditor (p), plugin (p)
    {
        const auto options = makeOptions();
        if (juce::WebBrowserComponent::areOptionsSupported (options))
        {
            browser = std::make_unique<juce::WebBrowserComponent> (options);
            addAndMakeVisible (*browser);
            browser->goToURL (juce::WebBrowserComponent::getResourceProviderRoot());
        }
        setResizable (true, true);
        setResizeLimits (640, 480, 2400, 1800);
        setSize (1120, 780);
        startTimerHz (20);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff17181c));
        if (browser == nullptr)
        {
            g.setColour (juce::Colours::white);
            g.setFont (juce::FontOptions (17.0f));
            g.drawFittedText ("This window needs Microsoft Edge WebView2. Install the WebView2 Runtime from Microsoft, then reopen it.",
                              getLocalBounds().reduced (40), juce::Justification::centred, 4);
        }
    }

    void resized() override
    {
        if (browser != nullptr)
            browser->setBounds (getLocalBounds());
    }

private:
    static juce::File folder()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("shmeeehan").getChildFile ("Song Structure");
    }

    static juce::var message (const juce::String& text)
    {
        auto* object = new juce::DynamicObject();
        object->setProperty ("text", text);
        return object;
    }

    juce::WebBrowserComponent::Options makeOptions()
    {
        using Options = juce::WebBrowserComponent::Options;
        return Options{}
            .withBackend (Options::Backend::webview2)
            .withWinWebView2Options (Options::WinWebView2{}
                .withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("shmeeehan Song Structure"))
                .withStatusBarDisabled()
                .withBackgroundColour (juce::Colour (0xff17181c)))
            .withKeepPageLoadedWhenBrowserIsHidden()
            .withNativeIntegrationEnabled()
            .withResourceProvider ([] (const juce::String& path) { return page (path); })
            .withEventListener ("ready",   [this] (juce::var)   { open = true; sendSong(); })
            .withEventListener ("save",    [this] (juce::var m) { plugin.setSong (m["text"].toString()); })
            .withEventListener ("request", [this] (juce::var m) { request (m["text"].toString()); })
            .withEventListener ("cancel",  [] (juce::var)       { folder().getChildFile ("request.json").deleteFile(); });
    }

    static std::optional<juce::WebBrowserComponent::Resource> page (const juce::String& path)
    {
        const auto give = [] (const char* data, int size, const char* type)
        {
            const auto* bytes = reinterpret_cast<const std::byte*> (data);
            return juce::WebBrowserComponent::Resource { std::vector<std::byte> (bytes, bytes + size), type };
        };
        if (path == "/" || path == "/index.html")
            return give (BinaryData::index_html, BinaryData::index_htmlSize, "text/html");
        if (path == "/structure.js")
            return give (BinaryData::structure_js, BinaryData::structure_jsSize, "text/javascript");
        return std::nullopt;
    }

    void request (const juce::String& text)
    {
        folder().createDirectory();
        folder().getChildFile ("request.json").replaceWithText (text, false, false, "\n"); // written whole, then moved into place
    }

    void sendSong()
    {
        seenLoads = plugin.loads;
        browser->emitEventIfBrowserIsVisible ("load", message (plugin.getSong()));
    }

    void timerCallback() override
    {
        if (browser == nullptr || ! open)
            return;
        if (seenLoads != plugin.loads)
            sendSong();

        const double beat = plugin.beat;
        const bool playing = plugin.playing;
        if (! juce::approximatelyEqual (beat, lastBeat) || playing != lastPlaying)
        {
            lastBeat = beat;
            lastPlaying = playing;
            auto* object = new juce::DynamicObject();
            object->setProperty ("beat", beat);
            object->setProperty ("playing", playing);
            browser->emitEventIfBrowserIsVisible ("host", object);
        }

        const auto status = folder().getChildFile ("status.json").loadFileAsString();
        if (status.isNotEmpty() && status != lastStatus)
        {
            lastStatus = status;
            browser->emitEventIfBrowserIsVisible ("status", message (status));
        }
    }

    PluginProcessor& plugin;
    std::unique_ptr<juce::WebBrowserComponent> browser;
    bool open = false, lastPlaying = false;
    int seenLoads = 0;
    double lastBeat = 0.0;
    juce::String lastStatus;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};

juce::AudioProcessorEditor* PluginProcessor::createEditor() { return new PluginEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()    { return new PluginProcessor(); }
