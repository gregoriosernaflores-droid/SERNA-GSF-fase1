#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout GsfProcessor::layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int i = 0; i < NumParams; ++i) {
        const auto& d = info[i];
        const juce::ParameterID id { d.id, 1 };
        if (d.kind == Switch)
            l.add(std::make_unique<juce::AudioParameterBool>(id, d.name, d.def > 0.5f));
        else if (d.kind == List) {
            const juce::StringArray items = i == sync
                ? juce::StringArray { "Libre", "1/4", "1/8 punt.", "1/8" }
                : juce::StringArray { "American Clean", "American Bright", "Modern Clean", "Modern Crunch", "Chicha Vintage" };
            l.add(std::make_unique<juce::AudioParameterChoice>(id, d.name, items, (int) d.def));
        } else
            l.add(std::make_unique<juce::AudioParameterFloat>(id, d.name,
                  juce::NormalisableRange<float>(d.min, d.max, 0.01f), d.def));
    }
    return l;
}

GsfProcessor::GsfProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "GSF", layout()) {
    for (int i = 0; i < NumParams; ++i) raw[(size_t) i] = apvts.getRawParameterValue(info[i].id);
}

bool GsfProcessor::isBusesLayoutSupported(const BusesLayout& b) const {
    const auto i = b.getMainInputChannelSet(), o = b.getMainOutputChannelSet();
    const auto mono = juce::AudioChannelSet::mono(), st = juce::AudioChannelSet::stereo();
    return (o == st && (i == st || i == mono)) || (o == mono && i == mono);
}

void GsfProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    const int n = buf.getNumSamples(), ins = getTotalNumInputChannels(), outs = getTotalNumOutputChannels();
    if (n == 0 || ins == 0) return;

    std::array<float, NumParams> p;
    for (size_t i = 0; i < p.size(); ++i) p[i] = raw[i]->load();

    double bpm = 120.0;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
            if (auto t = pos->getBpm()) bpm = *t;

    if (ins == 1 && outs > 1) buf.copyFrom(1, 0, buf, 0, 0, n);
    inPeak = juce::jmax(inPeak.load(), buf.getMagnitude(0, n) * juce::Decibels::decibelsToGain(p[input]));

    if (outs > 1)
        chain.process(buf.getWritePointer(0), buf.getWritePointer(1), n, bpm, p);
    else {                                             // salida mono
        spare.setSize(1, n, false, false, true);       // reutiliza memoria
        spare.copyFrom(0, 0, buf, 0, 0, n);
        auto* l = buf.getWritePointer(0); auto* r = spare.getWritePointer(0);
        chain.process(l, r, n, bpm, p);
        for (int s = 0; s < n; ++s) l[s] = 0.5f * (l[s] + r[s]);
    }
    const float peak = buf.getMagnitude(0, n);
    outPeak = juce::jmax(outPeak.load(), peak);
    if (peak >= 1.0f) clipped = true;
}

void GsfProcessor::applyPreset(int index) {
    if (index < 0 || index >= NumPresets) return;
    for (int i = 0; i < NumSound; ++i) {
        auto* par = apvts.getParameter(info[i].id);
        par->beginChangeGesture();
        par->setValueNotifyingHost(par->convertTo0to1(presets[index].v[i]));
        par->endChangeGesture();
    }
    apvts.state.setProperty("preset", index, nullptr);
}

bool GsfProcessor::savePreset(const juce::File& file) {
    auto xml = apvts.copyState().createXml();
    return xml != nullptr && xml->writeTo(file);
}
bool GsfProcessor::loadPreset(const juce::File& file) {
    auto xml = juce::XmlDocument::parse(file);
    if (xml == nullptr || ! xml->hasTagName(apvts.state.getType())) return false;
    apvts.replaceState(juce::ValueTree::fromXml(*xml));
    return true;
}
void GsfProcessor::getStateInformation(juce::MemoryBlock& data) {
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary(*xml, data);
}
void GsfProcessor::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType())) apvts.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessorEditor* GsfProcessor::createEditor() { return new GsfEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GsfProcessor(); }
