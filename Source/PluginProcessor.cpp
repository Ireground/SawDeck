#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"
#include "Lfo.h"

using namespace juce;

static String timeText (float s, int)
{
    if (s < 1.0f) return String (roundToInt (s * 1000.0f)) + " ms";
    return String (s, 2) + " s";
}
static String pctText (float v, int)    { return String (roundToInt (v * 100.0f)) + "%"; }
static String bipctText (float v, int)  { auto i = roundToInt (v * 100.0f); return (i > 0 ? "+" : "") + String (i) + "%"; }

static NormalisableRange<float> timeRange (float lo, float hi, float centre)
{
    NormalisableRange<float> r (lo, hi);
    r.setSkewForCentre (centre);
    return r;
}

AudioProcessorValueTreeState::ParameterLayout SawDeckProcessor::createLayout()
{
    using F = AudioParameterFloat;  using I = AudioParameterInt;
    using B = AudioParameterBool;   using C = AudioParameterChoice;
    using Attr = AudioParameterFloatAttributes;

    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto pct   = Attr().withStringFromValueFunction (pctText);
    auto bipct = Attr().withStringFromValueFunction (bipctText);
    auto tm    = Attr().withStringFromValueFunction (timeText);

    // supersaw
    ps.push_back (std::make_unique<I> (ParameterID { "saws", 1 }, "Saws", 1, 16, 7));
    ps.push_back (std::make_unique<F> (ParameterID { "detune", 1 }, "Detune", NormalisableRange<float> (0.0f, 1.0f), 0.5f, pct));
    ps.push_back (std::make_unique<F> (ParameterID { "mix", 1 }, "Mix", NormalisableRange<float> (0.0f, 1.0f), 0.65f, pct));
    ps.push_back (std::make_unique<F> (ParameterID { "spread", 1 }, "Stereo Spread", NormalisableRange<float> (0.0f, 1.0f), 0.75f, pct));
    ps.push_back (std::make_unique<B> (ParameterID { "randPhase", 1 }, "Random Phase", true));
    ps.push_back (std::make_unique<B> (ParameterID { "jpHpf", 1 }, "JP High-Pass", true));

    // pitch
    ps.push_back (std::make_unique<I> (ParameterID { "octave", 1 }, "Octave", -2, 2, 0));
    ps.push_back (std::make_unique<F> (ParameterID { "fine", 1 }, "Fine", NormalisableRange<float> (-100.0f, 100.0f), 0.0f,
                                       Attr().withStringFromValueFunction ([] (float v, int) { auto i = roundToInt (v); return (i > 0 ? "+" : "") + String (i) + " ct"; })));
    ps.push_back (std::make_unique<F> (ParameterID { "sub", 1 }, "Sub", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));
    ps.push_back (std::make_unique<F> (ParameterID { "glide", 1 }, "Glide", timeRange (0.0f, 2.0f, 0.2f), 0.0f,
                                       Attr().withStringFromValueFunction ([] (float v, int) { return v < 0.0005f ? String ("Off") : timeText (v, 0); })));

    // filter
    ps.push_back (std::make_unique<C> (ParameterID { "fType", 1 }, "Filter Type", StringArray { "LP", "BP", "HP" }, 0));
    ps.push_back (std::make_unique<C> (ParameterID { "fModel", 1 }, "Filter Model", StringArray { "Moog Ladder", "Sallen-Key", "State Var", "Acid", "Scream" }, 2));
    ps.push_back (std::make_unique<C> (ParameterID { "fSlope", 1 }, "Filter Slope", StringArray { "6 dB", "12 dB", "24 dB" }, 1));
    ps.push_back (std::make_unique<F> (ParameterID { "fDrive", 1 }, "Filter Drive", NormalisableRange<float> (0.0f, 24.0f), 0.0f,
                                       Attr().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; })));
    ps.push_back (std::make_unique<F> (ParameterID { "cutoff", 1 }, "Cutoff", timeRange (20.0f, 20000.0f, 1000.0f), 20000.0f,
                                       Attr().withStringFromValueFunction ([] (float v, int) { return v >= 1000.0f ? String (v / 1000.0f, 1) + " kHz" : String (roundToInt (v)) + " Hz"; })));
    ps.push_back (std::make_unique<F> (ParameterID { "reso", 1 }, "Resonance", NormalisableRange<float> (0.0f, 1.0f), 0.1f, pct));
    ps.push_back (std::make_unique<F> (ParameterID { "fEnv", 1 }, "Filter Env", NormalisableRange<float> (-1.0f, 1.0f), 0.0f, bipct));
    ps.push_back (std::make_unique<F> (ParameterID { "keyTrk", 1 }, "Key Track", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));

    ps.push_back (std::make_unique<F> (ParameterID { "fA", 1 }, "Filter Attack",  timeRange (0.001f, 10.0f, 0.5f), 0.005f, tm));
    ps.push_back (std::make_unique<F> (ParameterID { "fD", 1 }, "Filter Decay",   timeRange (0.001f, 10.0f, 0.5f), 0.5f, tm));
    ps.push_back (std::make_unique<F> (ParameterID { "fS", 1 }, "Filter Sustain", NormalisableRange<float> (0.0f, 1.0f), 0.5f, pct));
    ps.push_back (std::make_unique<F> (ParameterID { "fR", 1 }, "Filter Release", timeRange (0.001f, 10.0f, 0.5f), 0.3f, tm));

    // amp
    ps.push_back (std::make_unique<F> (ParameterID { "aA", 1 }, "Amp Attack",  timeRange (0.001f, 10.0f, 0.5f), 0.005f, tm));
    ps.push_back (std::make_unique<F> (ParameterID { "aD", 1 }, "Amp Decay",   timeRange (0.001f, 10.0f, 0.5f), 0.4f, tm));
    ps.push_back (std::make_unique<F> (ParameterID { "aS", 1 }, "Amp Sustain", NormalisableRange<float> (0.0f, 1.0f), 1.0f, pct));
    ps.push_back (std::make_unique<F> (ParameterID { "aR", 1 }, "Amp Release", timeRange (0.001f, 10.0f, 0.5f), 0.35f, tm));
    ps.push_back (std::make_unique<F> (ParameterID { "vel", 1 }, "Velocity", NormalisableRange<float> (0.0f, 1.0f), 0.3f, pct));

    // noise oscillator
    ps.push_back (std::make_unique<F> (ParameterID { "nLevel", 1 }, "Noise Level", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));
    ps.push_back (std::make_unique<C> (ParameterID { "nColour", 1 }, "Noise Colour", StringArray { "White", "Pink", "Brown" }, 0));
    ps.push_back (std::make_unique<C> (ParameterID { "nChannels", 1 }, "Noise Channels", StringArray { "Stereo", "Mono" }, 0));
    ps.push_back (std::make_unique<F> (ParameterID { "nWidth", 1 }, "Noise Width", NormalisableRange<float> (0.0f, 2.0f), 1.0f, pct));

    // oversampling: separate settings for live playback and for REAPER's render
    const StringArray osNames { "Off", "2x", "4x", "8x" };
    ps.push_back (std::make_unique<C> (ParameterID { "osLive", 1 }, "Oversampling Live", osNames, 1));
    ps.push_back (std::make_unique<C> (ParameterID { "osRender", 1 }, "Oversampling Render", osNames, 3));

    // voice / output
    ps.push_back (std::make_unique<I> (ParameterID { "voices", 1 }, "Voices", 1, 16, 8));
    ps.push_back (std::make_unique<I> (ParameterID { "bend", 1 }, "Bend Range", 0, 12, 2));
    ps.push_back (std::make_unique<F> (ParameterID { "volume", 1 }, "Volume", NormalisableRange<float> (-36.0f, 6.0f), -3.0f,
                                       Attr().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; })));

    AudioProcessorValueTreeState::ParameterLayout layout { ps.begin(), ps.end() };
    LfoParams::add (layout, lfoTargets());
    return layout;
}

StringArray SawDeckProcessor::lfoTargets()
{
    return { "None", "Cutoff", "Resonance", "Drive", "Pitch", "Noise level", "Detune", "Mix", "Spread", "Volume" };
}

SawDeckProcessor::SawDeckProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SawDeck", createLayout())
{
    lfo.attach (apvts);
}

bool SawDeckProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == AudioChannelSet::stereo();
}

void SawDeckProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    baseRate = sampleRate;
    for (int i = 0; i < 3; ++i)
    {
        oversamplers[(size_t) i] = std::make_unique<dsp::Oversampling<float>> (2, (size_t) (i + 1), dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
        oversamplers[(size_t) i]->initProcessing ((size_t) samplesPerBlock);
    }
    osIndex = -1;
    gliding = false;
    lfo.prepare (sampleRate);
    volCurve.assign ((size_t) samplesPerBlock + 32, 1.0f);
    applyOversampling();
    engine.prepare (baseRate * (1 << osIndex));
    engine.setParams (getParamSnapshot());
    outGain.reset (sampleRate, 0.03);
    outGain.setCurrentAndTargetValue (Decibels::decibelsToGain (p ("volume")->load()));
    keyboardState.reset();
}

sawdeck::Params SawDeckProcessor::getParamSnapshot() const
{
    sawdeck::Params q;
    q.saws        = (int) p ("saws")->load();
    q.detune      = p ("detune")->load();
    q.mix         = p ("mix")->load();
    q.spread      = p ("spread")->load();
    q.randomPhase = p ("randPhase")->load() > 0.5f;
    q.jpHpf       = p ("jpHpf")->load() > 0.5f;
    q.octave      = (int) p ("octave")->load();
    q.fineCents   = p ("fine")->load();
    q.sub         = p ("sub")->load();
    q.glide       = p ("glide")->load();
    q.filterType  = (int) p ("fType")->load();
    q.filterModel = (int) p ("fModel")->load();
    q.slope       = (int) p ("fSlope")->load();
    q.drive       = p ("fDrive")->load();
    q.noiseLevel  = p ("nLevel")->load();
    q.noiseColour = (int) p ("nColour")->load();
    q.noiseMono   = p ("nChannels")->load() > 0.5f;
    q.noiseWidth  = p ("nWidth")->load();
    q.cutoff      = p ("cutoff")->load();
    q.reso        = p ("reso")->load();
    q.envAmt      = p ("fEnv")->load();
    q.keyTrack    = p ("keyTrk")->load();
    q.fA = p ("fA")->load(); q.fD = p ("fD")->load(); q.fS = p ("fS")->load(); q.fR = p ("fR")->load();
    q.aA = p ("aA")->load(); q.aD = p ("aD")->load(); q.aS = p ("aS")->load(); q.aR = p ("aR")->load();
    q.velSens     = p ("vel")->load();
    q.polyphony   = (int) p ("voices")->load();
    q.bendRange   = p ("bend")->load();
    return q;
}

// picks Live or Render oversampling; true if it changed
bool SawDeckProcessor::applyOversampling()
{
    const int want = jlimit (0, 3, (int) std::round (p (isNonRealtime() ? "osRender" : "osLive")->load()));
    if (want == osIndex) return false;
    osIndex = want;
    setLatencySamples (osIndex == 0 ? 0 : roundToInt (oversamplers[(size_t) osIndex - 1]->getLatencyInSamples()));
    return true;
}

sawdeck::Params SawDeckProcessor::modulated (const sawdeck::Params& base, float lv, float& volMul) const
{
    auto q = base;
    q.cutoffModOct = lfo.amountFor (1, lv) * 5.0f;
    q.reso       = jlimit (0.0f, 1.0f, q.reso + lfo.amountFor (2, lv));
    q.drive      = jlimit (0.0f, 24.0f, q.drive + lfo.amountFor (3, lv) * 24.0f);
    q.pitchMod   = lfo.amountFor (4, lv) * 24.0f;
    q.noiseLevel = jlimit (0.0f, 1.0f, q.noiseLevel + lfo.amountFor (5, lv));
    q.detune     = jlimit (0.0f, 1.0f, q.detune + lfo.amountFor (6, lv));
    q.mix        = jlimit (0.0f, 1.0f, q.mix + lfo.amountFor (7, lv));
    q.spread     = jlimit (0.0f, 1.0f, q.spread + lfo.amountFor (8, lv));
    volMul       = jlimit (0.0f, 1.0f, 1.0f + lfo.amountFor (9, lv));   // tremolo dips the volume
    return q;
}

void SawDeckProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    buffer.clear();

    if (applyOversampling())
        engine.prepare (baseRate * (1 << osIndex));   // live <-> render switch: start clean at the new rate

    keyboardState.processNextMidiBuffer (midi, 0, numSamples, true);
    auto base = getParamSnapshot();
    const std::array<float, 3> knobs { std::log2 (base.cutoff), base.reso, base.drive };
    if (! gliding) { glided = knobs; gliding = true; }
    lfo.beginBlock (getPlayHead());
    if ((int) volCurve.size() < numSamples) volCurve.resize ((size_t) numSamples, 1.0f);

    // render target: the oversampled block, or the buffer itself when oversampling is off
    dsp::AudioBlock<float> block (buffer);
    float* L; float* R;
    int factor = 1;
    std::optional<dsp::AudioBlock<float>> up;
    if (osIndex > 0)
    {
        auto& os = *oversamplers[(size_t) osIndex - 1];
        up = os.processSamplesUp (block.getSubsetChannelBlock (0, 2));
        L = up->getChannelPointer (0); R = up->getChannelPointer (1);
        FloatVectorOperations::clear (L, (int) up->getNumSamples());
        FloatVectorOperations::clear (R, (int) up->getNumSamples());
        factor = 1 << osIndex;
    }
    else { L = buffer.getWritePointer (0); R = buffer.getWritePointer (1); }

    auto renderRange = [&] (int from, int to)
    {
        for (int s = from; s < to; s += 32)   // the LFO updates every 32 samples (< 1 ms)
        {
            const int len = jmin (32, to - s);
            const float lv = lfo.advance (len);
            lfo.lastValue = lv;
            float vm = 1.0f;
            // filter knobs arrive in steps (mouse, automation): glide over about 15 ms, or a sweep sounds grainy
            const float k = 1.0f - std::exp (-(float) len / (0.015f * (float) baseRate));
            for (size_t i = 0; i < 3; ++i) glided[i] += (knobs[i] - glided[i]) * k;
            base.cutoff = std::exp2 (glided[0]); base.reso = glided[1]; base.drive = glided[2];
            engine.setParams (modulated (base, lv, vm));
            for (int i = s; i < s + len; ++i) volCurve[(size_t) i] = vm;
            engine.render (L, R, s * factor, len * factor);
        }
    };

    int pos = 0;
    for (const auto meta : midi)
    {
        const int evPos = jlimit (0, numSamples, meta.samplePosition);
        if (evPos > pos) { renderRange (pos, evPos); pos = evPos; }

        const auto m = meta.getMessage();
        if (m.isNoteOn())                     engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff())               engine.noteOff (m.getNoteNumber());
        else if (m.isPitchWheel())            engine.pitchBend (m.getPitchWheelValue());
        else if (m.isSustainPedalOn())        engine.sustainPedal (true);
        else if (m.isSustainPedalOff())       engine.sustainPedal (false);
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    }
    if (pos < numSamples) renderRange (pos, numSamples);

    if (osIndex > 0)
    {
        auto out = block.getSubsetChannelBlock (0, 2);
        oversamplers[(size_t) osIndex - 1]->processSamplesDown (out);
    }

    outGain.setTargetValue (Decibels::decibelsToGain (p ("volume")->load()));
    auto* oL = buffer.getWritePointer (0);
    auto* oR = buffer.getWritePointer (1);
    for (int i = 0; i < numSamples; ++i)
    {
        volSmooth += (volCurve[(size_t) i] - volSmooth) * 0.01f;
        const float g = outGain.getNextValue() * volSmooth;
        oL[i] *= g; oR[i] *= g;
    }
    activeVoices.store (engine.activeVoiceCount());
    peakL.store (jmax (peakL.load(), buffer.getMagnitude (0, 0, numSamples)));
    peakR.store (jmax (peakR.load(), buffer.getMagnitude (1, 0, numSamples)));
}

AudioProcessorEditor* SawDeckProcessor::createEditor() { return new SawDeckEditor (*this); }

// old projects/presets had a "24 dB" switch; it became the Slope selector
static void migrateOldState (XmlElement& xml)
{
    XmlElement* f24 = nullptr; bool hasSlope = false;
    for (auto* c : xml.getChildIterator())
    {
        if (c->getStringAttribute ("id") == "f24") f24 = c;
        if (c->getStringAttribute ("id") == "fSlope") hasSlope = true;
    }
    if (f24 != nullptr && ! hasSlope)
    {
        auto* n = xml.createNewChildElement ("PARAM");
        n->setAttribute ("id", "fSlope");
        n->setAttribute ("value", f24->getDoubleAttribute ("value") > 0.5 ? 2 : 1);
    }
}

// ---------------- presets ----------------
int SawDeckProcessor::getNumPrograms() { return (int) getFactoryPresets().size(); }

const String SawDeckProcessor::getProgramName (int index)
{
    auto& fp = getFactoryPresets();
    return isPositiveAndBelow (index, (int) fp.size()) ? String (fp[(size_t) index].name) : String();
}

void SawDeckProcessor::setCurrentProgram (int index)
{
    // some hosts call this right after restoring a session; don't wipe the sound then
    if (index == currentProgram) return;
    loadFactoryPreset (index);
}

StringArray SawDeckProcessor::getFactoryPresetNames() const
{
    StringArray s;
    for (auto& fp : getFactoryPresets()) s.add (fp.name);
    return s;
}

void SawDeckProcessor::resetAllToDefault()
{
    for (auto* param : getParameters())
        if (auto* rp = dynamic_cast<RangedAudioParameter*> (param))
            rp->setValueNotifyingHost (rp->getDefaultValue());
}

void SawDeckProcessor::loadFactoryPreset (int index)
{
    auto& fps = getFactoryPresets();
    if (! isPositiveAndBelow (index, (int) fps.size())) return;
    resetAllToDefault();
    for (auto& kv : fps[(size_t) index].values)
        if (auto* rp = apvts.getParameter (kv.first))
            rp->setValueNotifyingHost (rp->convertTo0to1 (kv.second));
    currentProgram = index;
    currentPresetName = fps[(size_t) index].name;
}

File SawDeckProcessor::getUserPresetFolder() const
{
    return File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("SawDeck Presets");
}

Array<File> SawDeckProcessor::getUserPresets() const
{
    auto files = getUserPresetFolder().findChildFiles (File::findFiles, false, "*.sawdeck");
    files.sort();
    return files;
}

bool SawDeckProcessor::saveUserPreset (const File& file)
{
    auto state = apvts.copyState();
    std::unique_ptr<XmlElement> xml (state.createXml());
    if (xml == nullptr) return false;
    file.getParentDirectory().createDirectory();
    if (! xml->writeTo (file)) return false;
    currentPresetName = file.getFileNameWithoutExtension();
    return true;
}

bool SawDeckProcessor::loadUserPreset (const File& file)
{
    auto xml = XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return false;
    migrateOldState (*xml);
    auto tree = ValueTree::fromXml (*xml);
    resetAllToDefault();
    for (auto* param : getParameters())
        if (auto* rp = dynamic_cast<RangedAudioParameter*> (param))
        {
            auto child = tree.getChildWithProperty ("id", rp->paramID);
            if (child.isValid() && child.hasProperty ("value"))
                rp->setValueNotifyingHost (rp->convertTo0to1 ((float) child.getProperty ("value")));
        }
    currentPresetName = file.getFileNameWithoutExtension();
    currentProgram = -1;
    return true;
}

// ---------------- state ----------------
void SawDeckProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<XmlElement> xml (state.createXml());
    xml->setAttribute ("uiW", uiWidth);
    xml->setAttribute ("uiH", uiHeight);
    xml->setAttribute ("presetName", currentPresetName);
    xml->setAttribute ("program", currentProgram);
    copyXmlToBinary (*xml, destData);
}

void SawDeckProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    uiWidth  = xml->getIntAttribute ("uiW", uiWidth);
    uiHeight = xml->getIntAttribute ("uiH", uiHeight);
    currentPresetName = xml->getStringAttribute ("presetName", currentPresetName);
    currentProgram = xml->getIntAttribute ("program", currentProgram);
    migrateOldState (*xml);
    apvts.replaceState (ValueTree::fromXml (*xml));
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SawDeckProcessor(); }
