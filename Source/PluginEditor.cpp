#include "PluginEditor.h"
namespace Colours = juce::Colours;
using juce::Colour; using Rf = juce::Rectangle<float>;

static juce::String utf(const char* s) { return juce::String::fromUTF8(s); }
static const int W = 1200, H = 780;

GsfLook::GsfLook() {
    setColour(juce::ComboBox::backgroundColourId, Colour(0xff101010));
    setColour(juce::TextButton::buttonColourId, Colour(0xff252525));
    setColour(juce::Label::textColourId, Colours::white);
}

void GsfLook::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos,
                               float a0, float a1, juce::Slider&) {
    const auto c = Rf((float) x, (float) y, (float) w, (float) h).getCentre();
    const float r = (float) juce::jmin(w, h) * 0.5f - 3.0f, a = a0 + pos * (a1 - a0);
    juce::Path arc; arc.addCentredArc(c.x, c.y, r + 1, r + 1, 0, a0, a, true);
    g.setColour(Colour(0xff35b7ff)); g.strokePath(arc, juce::PathStrokeType(2.5f));
    const auto body = Rf(r * 1.7f, r * 1.7f).withCentre(c);
    g.setGradientFill({ Colour(0xffe8e8e8), body.getTopLeft(), Colour(0xff555555), body.getBottomRight(), false });
    g.fillEllipse(body);
    g.setColour(Colour(0xff141414)); g.fillEllipse(body.reduced(r * 0.16f));
    g.setColour(Colours::white);
    g.drawLine({ c.getPointOnCircumference(r * 0.2f, a), c.getPointOnCircumference(r * 0.68f, a) }, 2.5f);
}

// Interruptor tipo footswitch con LED; el texto va debajo
void GsfLook::drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool over, bool) {
    auto r = b.getLocalBounds().toFloat();
    const auto text = r.removeFromBottom(14);
    const float d = juce::jmin(r.getHeight(), 40.0f);
    const bool on = b.getToggleState();
    const auto led = Rf(10, 10).withCentre({ r.getCentreX() - d * 0.5f - 12, r.getCentreY() });
    g.setColour(on ? Colour(0xffff3b30) : Colour(0xff401010)); g.fillEllipse(led);
    if (on) { g.setColour(Colour(0x55ff3b30)); g.fillEllipse(led.expanded(4)); }
    const auto cap = Rf(d, d).withCentre(r.getCentre());
    g.setGradientFill({ Colours::white, cap.getTopLeft(), Colour(0xff606060), cap.getBottomRight(), false });
    g.fillEllipse(cap);
    g.setColour(over ? Colour(0xffd0d0d0) : Colour(0xffa0a0a0)); g.fillEllipse(cap.reduced(d * 0.22f));
    g.setColour(Colours::white); g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
    g.drawText(b.getButtonText(), text, juce::Justification::centred);
}

void GsfEditor::addKnob(int id, const juce::String& text, int x, int y, int w) {
    auto* s = knobs.add(new juce::Slider(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox));
    board.addAndMakeVisible(s);
    s->setBounds(x, y, w, 62);
    s->setPopupDisplayEnabled(true, true, &board);
    knobLinks.add(new APVTS::SliderAttachment(proc.apvts, info[id].id, *s));
    s->setDoubleClickReturnValue(true, info[id].def);
    auto* l = labels.add(new juce::Label({}, text));
    board.addAndMakeVisible(l);
    l->setJustificationType(juce::Justification::centred);
    l->setFont(juce::FontOptions(13.0f, juce::Font::bold));
    l->setBounds(x, y + 60, w, 16);
}
void GsfEditor::addSwitch(int id, const juce::String& text, int x, int y, int w, int h) {
    auto* b = switches.add(new juce::ToggleButton(text));
    board.addAndMakeVisible(b); b->setBounds(x, y, w, h);
    switchLinks.add(new APVTS::ButtonAttachment(proc.apvts, info[id].id, *b));
}
void GsfEditor::addList(int id, int x, int y, int w) {
    auto* c = lists.add(new juce::ComboBox());
    board.addAndMakeVisible(c); c->setBounds(x, y, w, 24);
    c->addItemList(proc.apvts.getParameter(info[id].id)->getAllValueStrings(), 1);
    listLinks.add(new APVTS::ComboBoxAttachment(proc.apvts, info[id].id, *c));
}

GsfEditor::GsfEditor(GsfProcessor& p) : AudioProcessorEditor(p), proc(p) {
    setLookAndFeel(&look);
    addAndMakeVisible(board);
    board.setBounds(0, 0, W, H);

    // Pedales: cada uno mide 196 px, perillas en 2 columnas
    struct K { int id; const char* text; };
    const std::vector<K> pedal[6] = {
        { {sustain,"Sustain"}, {attack,"Attack"}, {release,"Release"}, {compMix,"Mix"}, {compOut,"Output"} },
        { {drive,"Drive"}, {tone,"Tone"}, {odLevel,"Level"}, {odMix,"Mix"} },
        { {rate,"Rate"}, {depth,"Depth"}, {chMix,"Mix"}, {width,"Width"} },
        { {dlTime,"Time"}, {feedback,"Feedback"}, {dlMix,"Mix"} },
        { {room,"Room"}, {decay,"Decay"}, {damp,"Damp"}, {rvMix,"Mix"} },
        { {gain,"Gain"}, {bass,"Bass"}, {mid,"Mid"}, {treble,"Treble"}, {presence,"Presence"}, {master,"Master"} } };
    const int onId[6] { compOn, odOn, chOn, dlOn, rvOn, ampOn };
    for (int i = 0; i < 6; ++i) {
        const int x = 6 + i * 199;
        for (int k = 0; k < (int) pedal[i].size(); ++k)
            addKnob(pedal[i][(size_t) k].id, pedal[i][(size_t) k].text, x + 14 + (k % 2) * 90, 205 + (k / 2) * 84, 78);
        addSwitch(onId[i], "ON / OFF", x + 40, 500, 116, 60);
    }
    addList(sync, 6 + 3 * 199 + 14, 380, 168);
    addSwitch(stereo, "Stereo", 6 + 3 * 199 + 40, 412, 116, 50);
    addList(model, 6 + 5 * 199 + 14, 464, 168);

    const int gen[4] { input, output, dryWet, gate }; const char* gn[4] { "Input", "Output", "Dry/Wet", "Gate" };
    for (int i = 0; i < 4; ++i) addKnob(gen[i], gn[i], 30 + i * 95, 610, 80);
    addSwitch(bypass, "Bypass", 420, 615, 110, 62);
    const int eq[4] { eqBass, eqMid, eqTreble, eqPres }; const char* en[4] { "Bass", "Mid", "Treble", "Presence" };
    for (int i = 0; i < 4; ++i) addKnob(eq[i], en[i], 790 + i * 95, 610, 80);

    board.addAndMakeVisible(presetBox);
    presetBox.setBounds(30, 50, 260, 32);
    for (int i = 0; i < NumPresets; ++i) presetBox.addItem(utf(presets[i].name), i + 1);
    presetBox.setSelectedId((int) proc.apvts.state.getProperty("preset", 0) + 1, juce::dontSendNotification);
    presetBox.onChange = [this] { proc.applyPreset(presetBox.getSelectedId() - 1); };

    auto button = [this](const juce::String& text, int x, int y, int w, int h) {
        auto* b = buttons.add(new juce::TextButton(text));
        board.addAndMakeVisible(b); b->setBounds(x, y, w, h); return b;
    };
    button("Save", 30, 100, 80, 34)->onClick = [this] { chooseFile(true); };
    button("Load", 120, 100, 80, 34)->onClick = [this] { chooseFile(false); };
    button("Carpeta", 210, 100, 80, 34)->onClick = [this] { presetFolder().revealToUser(); };
    const int quick[8] { 0, 8, 10, 11, 12, 14, 15, 9 };
    for (int i = 0; i < 8; ++i)
        button(utf(presets[quick[i]].name), 8 + i * 149, 710, 142, 54)->onClick = [this, n = quick[i]] { choosePreset(n); };

    setResizable(true, true);
    setResizeLimits(W * 2 / 3, H * 2 / 3, W * 3 / 2, H * 3 / 2);
    getConstrainer()->setFixedAspectRatio((double) W / H);
    setSize(W, H);
    startTimerHz(30);
}
GsfEditor::~GsfEditor() { setLookAndFeel(nullptr); }

void GsfEditor::resized() { board.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W)); }

void GsfEditor::choosePreset(int index) {
    presetBox.setSelectedId(index + 1, juce::dontSendNotification);
    proc.applyPreset(index);
}
juce::File GsfEditor::presetFolder() const {
    auto f = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("SERNA/GSF Presets");
    f.createDirectory();
    return f;
}
void GsfEditor::chooseFile(bool saving) {
    chooser = std::make_unique<juce::FileChooser>(saving ? "Guardar preset" : "Cargar preset", presetFolder(), "*.gsf");
    const int flags = juce::FileBrowserComponent::canSelectFiles
        | (saving ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
                  : juce::FileBrowserComponent::openMode);
    chooser->launchAsync(flags, [this, saving](const juce::FileChooser& fc) {
        const auto file = fc.getResult();
        if (file == juce::File()) return;
        const bool ok = saving ? proc.savePreset(file.withFileExtension("gsf")) : proc.loadPreset(file);
        if (! ok)
            juce::NativeMessageBox::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "GSF",
                                                        "No se pudo procesar el preset.");
    });
}
void GsfEditor::timerCallback() {
    inLevel = juce::jmax(proc.inPeak.exchange(0), inLevel * 0.85f);
    outLevel = juce::jmax(proc.outPeak.exchange(0), outLevel * 0.85f);
    board.repaint(1040, 10, 150, 145);
}

void GsfEditor::drawBoard(juce::Graphics& g) {
    g.setGradientFill({ Colour(0xff2a2a2e), 0, 0, Colour(0xff08080a), 0, (float) H, false });
    g.fillAll();
    auto text = [&g](const juce::String& s, Rf r, float size, Colour c, int style = juce::Font::bold) {
        g.setColour(c); g.setFont(juce::FontOptions(size, style));
        g.drawText(s, r, juce::Justification::centred);
    };
    // Logotipo SERNA cromado
    juce::GlyphArrangement ga;
    ga.addLineOfText(juce::Font(juce::FontOptions(88.0f, juce::Font::bold | juce::Font::italic)), "SERNA", 0, 0);
    juce::Path logo; ga.createPath(logo);
    logo.applyTransform(logo.getTransformToScaleToFit(Rf(430, 12, 340, 80), true));
    g.setGradientFill({ Colours::white, 0, 12, Colour(0xff777c85), 0, 92, false });
    g.fillPath(logo);
    text("GSF GUITAR", Rf(400, 94, 400, 30), 28, Colour(0xffffc61a));
    text("GUITAR EFFECTS PROCESSOR", Rf(400, 126, 400, 20), 15, Colours::white);
    g.setColour(Colour(0xffe02418)); g.fillRect(330, 108, 140, 3); g.fillRect(730, 108, 140, 3);
    text("PRESET:", Rf(30, 22, 80, 22), 17, Colour(0xffffc61a));
    text("Sonido Real", Rf(850, 40, 180, 26), 21, Colours::white, juce::Font::italic);
    text("de Cumbia y Chicha", Rf(850, 68, 180, 26), 18, Colours::white, juce::Font::italic);

    // Medidores IN / OUT (-48..0 dB) y clip
    const float level[2] { inLevel, outLevel };
    for (int m = 0; m < 2; ++m) {
        const float x = 1070.0f + 50.0f * (float) m;
        const float n = juce::jlimit(0.0f, 1.0f, juce::Decibels::gainToDecibels(level[m], -48.0f) / 48.0f + 1.0f);
        for (int s = 0; s < 16; ++s) {
            const Colour c = s > 13 ? Colours::red : s > 9 ? Colours::yellow : Colours::lime;
            g.setColour((float) s < n * 16.0f ? c : c.withAlpha(0.15f));
            g.fillRect(x, 120.0f - 6.0f * (float) s, 26.0f, 4.0f);
        }
        text(m == 0 ? "IN" : "OUT", Rf(x - 5, 128, 36, 18), 13, Colours::white);
    }
    // Indicador de clipping: queda encendido 1 s
    static int hold = 0;
    if (proc.clipped.exchange(false)) hold = 30;
    if (hold > 0) --hold;
    text("CLIP", Rf(1088, 8, 40, 16), 12, hold > 0 ? Colours::red : Colour(0xff553030));

    const char* names[6] { "COMPRESSOR", "OVERDRIVE", "CHORUS", "DELAY", "REVERB", "AMP SIM" };
    const juce::uint32 cols[6] { 0xff1554b8, 0xff9a7430, 0xff148548, 0xff5b2596, 0xff14809a, 0xff222226 };
    for (int i = 0; i < 6; ++i) {
        const Rf r(6.0f + 199.0f * (float) i, 162, 196, 408);
        g.setGradientFill({ Colour(cols[i]).brighter(0.3f), r.getTopLeft(), Colour(cols[i]).darker(0.5f), r.getBottomRight(), false });
        g.fillRoundedRectangle(r, 12);
        g.setColour(Colour(0xffb8bcc4)); g.drawRoundedRectangle(r, 12, 2);
        text(names[i], r.withHeight(40), 21, Colours::white);
    }
    for (auto r : { Rf(10, 580, 540, 120), Rf(770, 580, 420, 120) }) {
        g.setColour(Colour(0xff151518)); g.fillRoundedRectangle(r, 12);
        g.setColour(Colour(0xff777777)); g.drawRoundedRectangle(r, 12, 1.5f);
    }
    text("GENERAL", Rf(24, 584, 100, 22), 16, Colour(0xffffc61a));
    text("EQ GLOBAL", Rf(784, 584, 110, 22), 16, Colour(0xffffc61a));
    const char* tags[4] { "Sonido Limpio", "Rasgueo Brillante", "Punteo Suave", "Estilo Cumbia" };
    for (int i = 0; i < 4; ++i) text(tags[i], Rf(560, 590.0f + 26.0f * (float) i, 200, 22), 17, Colours::white, juce::Font::italic);
}
