#include "PluginEditor.h"

namespace
{
constexpr int originX = 42, originY = 47, designW = 1260, designH = 652;

struct KnobSpec { const char* id; const char* title; int cx, cy, size; };
constexpr std::array<KnobSpec, 9> specs {{
    { "overdrive", "OVERDRIVE",  345, 534, 92 }, { "gate",     "NOISE REDUCTION", 1050, 365, 92 },
    { "gain",      "GAIN",       526, 534, 90 }, { "bass",     "BASS",      631, 534, 90 },
    { "mid",       "MID",        736, 534, 90 }, { "treble",   "TREBLE",    841, 534, 90 },
    { "presence",  "PRESENCE",   947, 534, 90 }, { "master",   "MASTER",   1053, 534, 90 },
    { "output",    "OUTPUT",    1160, 534, 90 } }};

void drawLabel (juce::Graphics& g, const juce::String& s, int cx, int cy, float size,
           juce::Colour colour = juce::Colour (0xffdcdddc))
{
    g.setFont (monoFont (size));
    g.setColour (colour);
    g.drawText (s, cx - 150, cy - 12, 300, 24, juce::Justification::centred, false);
}

void screw (juce::Graphics& g, float cx, float cy, float r)
{
    g.setGradientFill ({ juce::Colour (0xffa9abad), cx - r, cy - r, juce::Colour (0xff222326), cx + r, cy + r, false });
    g.fillEllipse (cx - r, cy - r, 2 * r, 2 * r);
    juce::Path hex;
    hex.addPolygon ({ cx, cy }, 6, r * 0.55f);
    g.setColour (juce::Colour (0xff0c0c0d));
    g.fillPath (hex);
}

void meter (juce::Graphics& g, juce::Rectangle<float> r, float level)
{
    const float db = juce::Decibels::gainToDecibels (level, -60.0f);
    const float fill = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
    constexpr int segments = 24;
    for (int i = 0; i < segments; ++i)
    {
        const float p = (float) i / segments;
        const auto c = p > 0.88f ? juce::Colour (0xffe0352b) : p > 0.65f ? juce::Colour (0xffe6b82e) : juce::Colour (0xff4ccb4a);
        g.setColour (p < fill ? c : c.withAlpha (0.18f));
        g.fillRect (r.getX() + p * r.getWidth(), r.getY(), r.getWidth() / segments - 1.0f, r.getHeight());
    }
}

void led (juce::Graphics& g, float cx, float cy, float r, float amount)
{
    const auto red = juce::Colour (0xffff3326);
    g.setColour (red.withAlpha (0.35f * amount));
    g.fillEllipse (cx - 2 * r, cy - 2 * r, 4 * r, 4 * r);
    g.setColour (juce::Colour (0xff3a0f0c).interpolatedWith (red, amount));
    g.fillEllipse (cx - r, cy - r, 2 * r, 2 * r);
}
} // namespace

void MonolithPanel::Chassis::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::translation (-originX, -originY));

    // Barra superior
    g.setColour (juce::Colour (0xff1b1c1f));
    g.fillRect (originX, originY, designW, 40);
    g.setFont (monoFont (18.0f));
    g.setColour (juce::Colours::white);
    g.drawText ("MONOLITH  |  Stereo High-Gain Amp Sim", 54, 54, 420, 24, juce::Justification::centredLeft);
    drawLabel (g, "Input", 1036, 66, 15.0f);
    drawLabel (g, "Output", 1158, 66, 15.0f);

    // Chasis de chapa diamantada
    const juce::Rectangle<float> body (42, 87, 1260, 612);
    g.setGradientFill ({ juce::Colour (0xff414346), 42, 87, juce::Colour (0xff1b1c1e), 1302, 699, false });
    g.fillRoundedRectangle (body, 14.0f);

    {
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (body.reduced (8).toNearestInt());
        for (int row = 0, y = 95; y < 700; y += 30, ++row)
            for (int x = 55; x < 1300; x += 44)
            {
                juce::Path p;
                p.addRoundedRectangle (-15.0f, -3.5f, 30.0f, 7.0f, 3.5f);
                const float angle = ((x / 44 + row) % 2 == 0) ? 0.75f : -0.75f;
                const auto t = juce::AffineTransform::rotation (angle).translated ((float) x + (row % 2) * 22.0f, (float) y);
                g.setColour (juce::Colours::black.withAlpha (0.55f));
                g.fillPath (p, t.translated (2.0f, 2.5f));
                g.setColour (juce::Colour (0xff6b6e72).withAlpha (0.55f));
                g.fillPath (p, t);
            }
    }

    g.setColour (juce::Colour (0xff0d0e0f));
    g.drawRect (95, 152, 1154, 476, 4);

    // Rejilla, valvulas ambar y malla
    const juce::Rectangle<int> grille (143, 183, 1058, 140);
    g.setColour (juce::Colour (0xff0b0909));
    g.fillRect (grille);
    for (int x : { 485, 612, 738, 857 })
    {
        g.setGradientFill ({ juce::Colour (0xc0ff6a1c), (float) x, 285.0f, juce::Colour (0x00ff2a00), (float) x + 55, 285.0f, true });
        g.fillRect (x - 55, 200, 110, 123);
        g.setColour (juce::Colour (0x50ffd9b0));
        g.drawRoundedRectangle ((float) x - 15, 222.0f, 30.0f, 101.0f, 14.0f, 2.0f);
    }
    g.setColour (juce::Colour (0xff4a4c50).withAlpha (0.85f));
    for (int x = grille.getX(); x < grille.getRight(); x += 11)  g.fillRect (x, grille.getY(), 3, grille.getHeight());
    for (int y = grille.getY(); y < grille.getBottom(); y += 11) g.fillRect (grille.getX(), y, grille.getWidth(), 3);

    // Placa del emblema
    juce::Path plate;
    plate.startNewSubPath (105, 269); plate.lineTo (636, 269); plate.lineTo (690, 334);
    plate.lineTo (636, 400); plate.lineTo (105, 400); plate.closeSubPath();
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillPath (plate, juce::AffineTransform::translation (4, 7));
    g.setGradientFill ({ juce::Colour (0xffc3c4c2), 105, 269, juce::Colour (0xff6c6e70), 690, 400, false });
    g.fillPath (plate);

    juce::GlyphArrangement glyphs;
    glyphs.addFittedText (juce::Font (juce::FontOptions ("Impact", 108.0f, juce::Font::plain)),
                          "MONOLITH", 172, 280, 440, 110, juce::Justification::centred, 1, 0.5f);
    juce::Path logo;
    glyphs.createPath (logo);
    g.setColour (juce::Colours::white.withAlpha (0.75f));
    g.fillPath (logo, juce::AffineTransform::translation (2.0f, 2.5f));
    g.setColour (juce::Colour (0xff7a1d16));
    g.fillPath (logo, juce::AffineTransform::translation (-1.5f, -2.0f));
    g.setGradientFill ({ juce::Colour (0xff26282a), 0, 290, juce::Colour (0xff5b5e61), 0, 385, false });
    g.fillPath (logo);

    for (auto p : { juce::Point<float> (128, 294), { 128, 376 }, { 660, 333 } })
        screw (g, p.x, p.y, 11);
    for (auto p : { juce::Point<float> (73, 121), { 671, 121 }, { 1269, 121 }, { 73, 664 }, { 671, 664 }, { 1269, 664 },
                    { 121, 181 }, { 1221, 181 }, { 122, 602 }, { 1221, 602 } })
        screw (g, p.x, p.y, 13);

    // Caja de Noise Reduction
    g.setColour (juce::Colour (0xf0202124));
    g.fillRoundedRectangle (963, 286, 176, 156, 8);
    drawLabel (g, "NOISE REDUCTION", 1051, 305, 19.0f);
    drawLabel (g, "THRESHOLD", 1051, 425, 17.0f);
    drawLabel (g, "GATE", 1115, 389, 14.0f);

    for (const auto& k : specs)
        if (juce::String (k.id) != "gate")
            drawLabel (g, k.title, k.cx, 473, 19.0f);

    drawLabel (g, "POWER", 170, 573, 17.0f);
    drawLabel (g, "STANDBY", 243, 573, 17.0f);
    drawLabel (g, "ACTIVE", 436, 573, 17.0f);
    drawLabel (g, "PRE-OD", 345, 592, 17.0f);
    drawLabel (g, "TS808: GAIN 0 / TONE 6 / VOL 10", 345, 608, 12.0f);
    drawLabel (g, "VOICING", 800, 355, 16.0f);
    drawLabel (g, "RAW", 745, 402, 13.0f);
    drawLabel (g, "VINTAGE", 800, 418, 13.0f);
    drawLabel (g, "MODERN", 858, 402, 13.0f);

    for (int y : { 107, 648 })
    {
        g.setFont (monoFont (15.0f));
        g.setColour (juce::Colours::white);
        g.drawText ("DUAL MONO", 122, y, 100, 16, juce::Justification::centredRight);
        g.drawText ("STEREO BUS", 122, y + 15, 100, 16, juce::Justification::centredRight);
        g.drawText ("L", 343, y, 14, 16, juce::Justification::centred);
        g.drawText ("R", 343, y + 15, 14, 16, juce::Justification::centred);
    }
}

void MonolithPanel::CabButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (2);
    g.setGradientFill ({ juce::Colour (0xffc9cbcd), 0, 0, juce::Colour (0xff45474a), r.getRight(), r.getBottom(), false });
    g.fillRoundedRectangle (r, 6);
    g.setColour (juce::Colour (down ? 0xff0e0f10 : over ? 0xff3b3d40 : 0xff252628));
    g.fillRoundedRectangle (r.reduced (8).withTrimmedBottom (14), 4);
    drawLabel (g, "CAB", getWidth() / 2, 34, 36.0f);
    drawLabel (g, "IR LOADER", getWidth() / 2, getHeight() - 14, 12.0f, juce::Colours::black);
    led (g, (float) getWidth() - 22.0f, 48.0f, 3.5f, lit ? 1.0f : 0.0f);
}

void MonolithPanel::CabButton::clicked (const juce::ModifierKeys& mods)
{
    if (mods.isPopupMenu()) { if (onRemove) onRemove(); }
    else if (onLoad) onLoad();
}

MonolithPanel::MonolithPanel (MonolithAudioProcessor& p) : processor (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (chassis);

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i];
        k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        k.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        k.setPopupDisplayEnabled (true, false, this);
        k.setTitle (specs[i].title);
        addAndMakeVisible (k);
        knobAttachments[i] = std::make_unique<SliderAttachment> (p.apvts, specs[i].id, k);
        if (auto* param = p.apvts.getParameter (specs[i].id))
            k.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    }

    voicing.setSliderStyle (juce::Slider::LinearHorizontal);
    voicing.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    voicing.setTitle ("Voicing");
    addAndMakeVisible (voicing);
    voicingAttachment = std::make_unique<SliderAttachment> (p.apvts, "voicing", voicing);

    power.setTitle ("Power");
    standby.setTitle ("Standby");
    active.setTitle ("Overdrive Active");
    for (auto* b : { &power, &standby, &active })
        addAndMakeVisible (*b);
    powerAttachment   = std::make_unique<ButtonAttachment> (p.apvts, "power", power);
    standbyAttachment = std::make_unique<ButtonAttachment> (p.apvts, "standby", standby);
    activeAttachment  = std::make_unique<ButtonAttachment> (p.apvts, "odActive", active);

    cab.onLoad = [this] { chooseImpulseResponse(); };
    cab.onRemove = [this] { processor.clearImpulseResponse(); };
    cab.setTooltip ("Clic: cargar IR. Clic derecho: quitar IR");
    addAndMakeVisible (cab);

    irName.setJustificationType (juce::Justification::centred);
    irName.setFont (monoFont (17.0f));
    irName.setColour (juce::Label::backgroundColourId, juce::Colour (0xff0c0d0e));
    irName.setColour (juce::Label::textColourId, juce::Colour (0xffdcdddc));
    irName.setMinimumHorizontalScale (0.6f);
    addAndMakeVisible (irName);

    startTimerHz (30);
}

MonolithPanel::~MonolithPanel()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void MonolithPanel::resized()
{
    // Los hijos usan coordenadas locales = maqueta menos el origen
    auto place = [] (juce::Component& c, int x, int y, int w, int h) { c.setBounds (x - originX, y - originY, w, h); };
    place (chassis, originX, originY, designW, designH);
    for (size_t i = 0; i < knobs.size(); ++i)
        place (knobs[i], specs[i].cx - specs[i].size / 2, specs[i].cy - specs[i].size / 2, specs[i].size, specs[i].size);
    place (power, 145, 505, 50, 58);
    place (standby, 218, 505, 50, 58);
    place (active, 411, 505, 50, 58);
    place (voicing, 760, 372, 80, 42);
    place (cab, 1112, 603, 92, 84);
    place (irName, 902, 640, 178, 28);
}

void MonolithPanel::paint (juce::Graphics& g) { g.fillAll (juce::Colours::black); }

void MonolithPanel::paintOverChildren (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::translation (-originX, -originY));
    for (int ch = 0; ch < 2; ++ch)
    {
        const auto i = static_cast<size_t> (ch);
        const float dy = (float) ch * 15.0f;
        meter (g, { 233, 109 + dy, 105, 11 }, outLevel[i]);
        meter (g, { 233, 650 + dy, 105, 11 }, outLevel[i]);
        meter (g, { 1058, 59 + (float) ch * 9.0f, 70, 6 }, inLevel[i]);
        meter (g, { 1185, 59 + (float) ch * 9.0f, 70, 6 }, outLevel[i]);
    }
    led (g, 170, 477, 13, power.getToggleState() ? 1.0f : 0.0f);
    led (g, 381, 575, 5, active.getToggleState() ? 1.0f : 0.0f);
    led (g, 1115, 406, 5, gateLed);
}

void MonolithPanel::timerCallback()
{
    for (size_t i = 0; i < 2; ++i)
    {
        inLevel[i]  = juce::jmax (processor.inputPeak[i].exchange (0.0f),  inLevel[i] * 0.82f);
        outLevel[i] = juce::jmax (processor.outputPeak[i].exchange (0.0f), outLevel[i] * 0.82f);
    }
    // Encendido = puerta abierta; se atenua segun la reduccion
    const bool gateOn = knobs[1].getValue() > -79.9;
    gateLed = gateOn ? juce::jlimit (0.0f, 1.0f, 1.0f - processor.gateReductionDb.load() / 40.0f) : 0.0f;

    cab.lit = processor.getImpulseResponseName().startsWith ("IR: ")
              && ! processor.getImpulseResponseName().contains ("interno");
    irName.setText (processor.getImpulseResponseName(), juce::dontSendNotification);
    cab.repaint();
    repaint (0, 0, designW, 110);      // medidores superiores
    repaint (90, 370, 1180, 270);      // LEDs y medidores inferiores
}

void MonolithPanel::chooseImpulseResponse()
{
    chooser = std::make_unique<juce::FileChooser> ("Cargar impulso de cabina",
        juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), "*.wav;*.aiff;*.aif");

    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [safe = juce::Component::SafePointer<MonolithPanel> (this)] (const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (safe == nullptr || file == juce::File()) return;
            if (! safe->processor.loadImpulseResponse (file))
                juce::NativeMessageBox::showAsync (juce::MessageBoxOptions()
                    .withTitle ("MONOLITH")
                    .withMessage ("No se pudo leer el IR. Usa un WAV o AIFF de menos de 10 segundos.")
                    .withButton ("OK"), nullptr);
        });
}

MonolithAudioProcessorEditor::MonolithAudioProcessorEditor (MonolithAudioProcessor& p)
    : AudioProcessorEditor (&p), panel (p)
{
    addAndMakeVisible (panel);
    setResizable (true, true);
    setResizeLimits (designW * 3 / 4, designH * 3 / 4, designW * 3 / 2, designH * 3 / 2);
    getConstrainer()->setFixedAspectRatio ((double) designW / designH);
    setSize (designW, designH);
}

void MonolithAudioProcessorEditor::resized()
{
    panel.setBounds (0, 0, designW, designH);
    panel.setTransform (juce::AffineTransform::scale ((float) getWidth() / designW));
}
