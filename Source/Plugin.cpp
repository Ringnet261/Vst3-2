#include <juce_audio_utils/juce_audio_utils.h>
#include <cmath>

struct Proc : juce::AudioProcessor
{
    std::atomic<double> hostBpm { 0.0 }, manualBpm { 120.0 };
    std::atomic<bool> sync { true }, precise { false };

    Proc() : AudioProcessor (BusesProperties()
        .withInput ("In", juce::AudioChannelSet::stereo(), true)
        .withOutput ("Out", juce::AudioChannelSet::stereo(), true)) {}

    // Audio passes through untouched; we only read the host tempo.
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override
    {
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
                if (auto bpm = pos->getBpm())
                    hostBpm = *bpm;
    }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    const juce::String getName() const override { return "BPM to MS"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;

    void getStateInformation (juce::MemoryBlock& d) override
    {
        juce::MemoryOutputStream s (d, false);
        s.writeDouble (manualBpm); s.writeBool (sync); s.writeBool (precise);
    }
    void setStateInformation (const void* data, int size) override
    {
        if (size < 10) return;
        juce::MemoryInputStream s (data, (size_t) size, false);
        manualBpm = s.readDouble(); sync = s.readBool(); precise = s.readBool();
    }
};

struct Editor : juce::AudioProcessorEditor, private juce::Timer
{
    Proc& p;
    juce::Label bpmBox;
    juce::ToggleButton syncBtn { "Sync tempo FL Studio" }, precBtn { "Increase Precision" };
    juce::TextButton rows[7];
    const char* names[7] { "1/4", "1/8", "1/8T", "1/16", "1/32", "1/64", "1/128" };
    const double divs[7] { 1, 2, 3, 4, 8, 16, 32 };

    Editor (Proc& pr) : AudioProcessorEditor (pr), p (pr)
    {
        bpmBox.setEditable (true);
        bpmBox.setJustificationType (juce::Justification::centred);
        bpmBox.setFont (juce::FontOptions (40.0f));
        bpmBox.setColour (juce::Label::outlineColourId, juce::Colours::grey);
        bpmBox.onTextChange = [this] { apply (bpmBox.getText()); };
        bpmBox.onEditorShow = [this]
        {
            if (auto* ed = bpmBox.getCurrentTextEditor())
            {
                ed->setInputRestrictions (7, "0123456789.,");
                ed->onTextChange = [this, ed] { apply (ed->getText()); }; // update on every keystroke
            }
        };
        syncBtn.onClick = [this] { if (! syncBtn.getToggleState()) p.manualBpm = current();
                                   p.sync = syncBtn.getToggleState(); refresh(); };
        precBtn.onClick = [this] { p.precise = precBtn.getToggleState(); refresh(); };
        addAndMakeVisible (bpmBox);
        addAndMakeVisible (syncBtn);
        addAndMakeVisible (precBtn);
        for (int i = 0; i < 7; ++i)
        {
            rows[i].onClick = [this, i] { juce::SystemClipboard::copyTextToClipboard (value (i)); };
            addAndMakeVisible (rows[i]);
        }
        setSize (320, 450);
        refresh();
        startTimerHz (10);
    }

    void apply (const juce::String& text)
    {
        const auto v = text.replaceCharacter (',', '.').getDoubleValue();
        if (v > 0) { p.manualBpm = juce::jlimit (1.0, 999.0, v); p.sync = false; }
        refresh();
    }

    double current() const { return p.sync && p.hostBpm > 0 ? p.hostBpm.load() : p.manualBpm.load(); }

    juce::String value (int i) const
    {
        const double ms = 60000.0 / current() / divs[i];
        return p.precise ? juce::String (ms, 2) : juce::String ((int) std::round (ms));
    }

    void refresh()
    {
        syncBtn.setToggleState (p.sync, juce::dontSendNotification);
        precBtn.setToggleState (p.precise, juce::dontSendNotification);
        if (! bpmBox.isBeingEdited())
            bpmBox.setText (juce::String (std::round (current() * 1000.0) / 1000.0), juce::dontSendNotification);
        for (int i = 0; i < 7; ++i)
            rows[i].setButtonText (juce::String (names[i]) + "   =   " + value (i) + " ms");
    }
    void timerCallback() override { refresh(); }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff1b1d22));
        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions (16.0f));
        g.drawText ("BPM / Tempo", 0, 8, getWidth(), 24, juce::Justification::centred);
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (16);
        r.removeFromTop (20);
        bpmBox.setBounds (r.removeFromTop (56));
        syncBtn.setBounds (r.removeFromTop (28));
        precBtn.setBounds (r.removeFromTop (28));
        for (auto& b : rows) b.setBounds (r.removeFromTop (40).reduced (0, 3));
    }
};

juce::AudioProcessorEditor* Proc::createEditor() { return new Editor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Proc(); }
