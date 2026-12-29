#include "PluginEditor.h"
#include <BinaryData.h>

using namespace juce;

DualDissonanceAudioProcessorEditor::DualDissonanceAudioProcessorEditor (DualDissonanceAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    // La ilustración se incrusta dentro del plugin: no depende de archivos externos al instalarlo.
    background = ImageFileFormat::loadFrom (BinaryData::background_png,
                                             (size_t) BinaryData::background_pngSize);

    setLookAndFeel (&lookAndFeel);
    auto setup = [this](Slider& s) {
        s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(Slider::NoTextBox, false, 0, 0);
        s.setLookAndFeel(&lookAndFeel);
        addAndMakeVisible(s);
    };
    setup(downPitch); setup(downMix); setup(masterMix); setup(upPitch); setup(upMix); setup(rate); setup(amount);

    auto label = [this](Label& l) {
        l.setJustificationType(Justification::centred);
        l.setColour(Label::textColourId, Colour(0xffffd7df));
        l.setColour(Label::backgroundColourId, Colour(0xe9000008));
        l.setFont(Font(17.0f, Font::bold));
        addAndMakeVisible(l);
    };
    label(downPitchValue); label(downMixValue); label(masterValue);
    label(upPitchValue); label(upMixValue); label(rateValue); label(amountValue);

    syncButton.setButtonText("FREE / SYNC");
    syncButton.setColour(ToggleButton::textColourId, Colour(0xffffd7df));
    addAndMakeVisible(syncButton);
    divisionBox.addItemList(processor.parameters.getParameter("DOWN_DIVISION")->getAllValueStrings(), 1);
    addAndMakeVisible(divisionBox);

    auto& state = processor.parameters;
    aDownPitch = std::make_unique<SliderAttachment>(state, "DOWN_PITCH", downPitch);
    aDownMix = std::make_unique<SliderAttachment>(state, "DOWN_MIX", downMix);
    aMaster = std::make_unique<SliderAttachment>(state, "MASTER_MIX", masterMix);
    aUpPitch = std::make_unique<SliderAttachment>(state, "UP_PITCH", upPitch);
    aUpMix = std::make_unique<SliderAttachment>(state, "UP_MIX", upMix);
    
    
    
    

    auto addListener = [this](Slider& s) { s.onValueChange = [this] { updateReadouts(); repaint(); }; };
    addListener(downPitch); addListener(downMix); addListener(masterMix);
    addListener(upPitch); addListener(upMix); addListener(rate); addListener(amount);
    label(downInfo); label(upInfo);
    for (auto* b : { &editDown, &editUp })
    {
        b->setColour(TextButton::buttonColourId, Colour(0xe9000008));
        b->setColour(TextButton::buttonOnColourId, Colour(0xffb3123c));
        addAndMakeVisible(*b);
    }
    editDown.onClick = [this] { selectVoice("DOWN"); };
    editUp.onClick = [this] { selectVoice("UP"); };
    syncButton.onStateChange = [this] { updateReadouts(); };
    divisionBox.onChange = [this] { updateReadouts(); };
    inputFader.setSliderStyle(Slider::LinearVertical);
    inputFader.setTextBoxStyle(Slider::NoTextBox, false, 0, 0);
    inputFader.setColour(Slider::backgroundColourId, Colour(0xee09000c));
    inputFader.setColour(Slider::trackColourId, Colour(0xffe01b46));
    inputFader.setColour(Slider::thumbColourId, Colour(0xffffc4d0));
    inputKnob.setSliderStyle(Slider::RotaryVerticalDrag);
    inputKnob.setTextBoxStyle(Slider::NoTextBox, false, 0, 0);
    inputKnob.setAlpha(0.0f);   // se dibuja en paint con la perilla de la ilustración
    addAndMakeVisible(inputFader); addAndMakeVisible(inputKnob); addAndMakeVisible(satButton);
    label(inputTitle); label(inputValue); label(inputMixValue);
    inputTitle.setText("PITCH 0-12  |  MIX", dontSendNotification);
    satButton.setClickingTogglesState(true);
    satButton.setColour(TextButton::buttonColourId, Colour(0xe9000008));
    satButton.setColour(TextButton::buttonOnColourId, Colour(0xffb3123c));
    auto inputText = [this] {
        inputValue.setText("+" + String(inputFader.getValue(), 2) + " st", dontSendNotification);
        inputMixValue.setText(String(roundToInt(inputKnob.getValue() * 100)) + "%", dontSendNotification);
        repaint();
    };
    inputFader.onValueChange = inputText; inputKnob.onValueChange = inputText;
    aInputPitch = std::make_unique<SliderAttachment>(processor.parameters, "INPUT_PITCH", inputFader);
    aInputMix = std::make_unique<SliderAttachment>(processor.parameters, "INPUT_MIX", inputKnob);
    aSaturation = std::make_unique<ButtonAttachment>(processor.parameters, "SATURATION", satButton);
    inputText();
    selectVoice("DOWN");
    divisionBox.setVisible(false);
    // Cambia la perilla entre Hz y divisiones, también al automatizar.
    watcher.tick = [this] {
        const bool sync = processor.parameters.getRawParameterValue(voice + "_SYNC")->load() > 0.5f;
        if (sync != boundSync) selectVoice(voice); else updateReadouts();
        repaint();
    };
    watcher.startTimerHz(15);
    setSize(1200, 670);
}

void DualDissonanceAudioProcessorEditor::paint (Graphics& g)
{
    g.fillAll(Colour(0xff10070d));
    if (background.isValid())
    {
        g.drawImage(background, getLocalBounds().toFloat(), RectanglePlacement::stretchToFit);
        // Conserva los aros/púas originales. Los discos centrales se recortan
        // de la propia ilustración y giran con cada control interactivo.
        // bakedAngle: ángulo (radianes) que ya tiene el indicador dibujado en la imagen.
        auto drawDial = [this, &g](float sx, float sy, float sourceR, juce::Slider& sl, float bakedAngle)
        {
            const float sc = (float)getWidth() / (float)background.getWidth();
            const float cx = sx * sc, cy = sy * sc, r = sourceR * sc;
            auto crop = background.getClippedImage(juce::Rectangle<int>((int)(sx-sourceR), (int)(sy-sourceR),
                                                                        (int)(sourceR*2), (int)(sourceR*2)));
            juce::Graphics::ScopedSaveState state(g);
            juce::Path circle;
            circle.addEllipse(cx-r, cy-r, 2*r, 2*r);
            g.reduceClipRegion(circle);   // evita que giren las esquinas del recorte
            const float angle = -2.35f + 4.70f * (float)sl.valueToProportionOfLength(sl.getValue());
            g.addTransform(juce::AffineTransform::rotation(angle - bakedAngle, cx, cy));
            g.drawImage(crop, juce::Rectangle<float>(cx-r, cy-r, 2*r, 2*r));
        };
        drawDial(175,386,40,downPitch,0.0f);  drawDial(364,386,40,downMix,0.96f);
        drawDial(842,570,128,masterMix,0.0f); drawDial(1318,386,40,upPitch,0.0f);
        drawDial(1504,386,40,upMix,0.0f);     drawDial(716,810,34,rate,0.0f);
        drawDial(969,810,34,amount,0.0f);

        // Perilla del efecto de entrada: copia de la perilla PITCH de la ilustración.
        {
            const float sc = (float)getWidth() / (float)background.getWidth();
            const float cx = 330*sc, cy = 180*sc, r = 68*sc;
            {
                juce::Graphics::ScopedSaveState state(g);
                juce::Path c; c.addEllipse(cx-r, cy-r, 2*r, 2*r); g.reduceClipRegion(c);
                g.drawImage(background.getClippedImage({107, 318, 136, 136}), juce::Rectangle<float>(cx-r, cy-r, 2*r, 2*r));
            }
            const float ir = 40*sc;
            juce::Graphics::ScopedSaveState state(g);
            juce::Path c; c.addEllipse(cx-ir, cy-ir, 2*ir, 2*ir); g.reduceClipRegion(c);
            g.addTransform(juce::AffineTransform::rotation(-2.35f + 4.70f * (float)inputKnob.getValue(), cx, cy));
            g.drawImage(background.getClippedImage({135, 346, 80, 80}), juce::Rectangle<float>(cx-ir, cy-ir, 2*ir, 2*ir));
        }
    }
    else {
        g.setColour(Colours::white);
        g.drawFittedText("No se encontró Resources/background.png", getLocalBounds(), Justification::centred, 1);
    }
}

void DualDissonanceAudioProcessorEditor::styleSlider (Slider&, Label&, const String&) {}

void DualDissonanceAudioProcessorEditor::selectVoice (const String& v)
{
    voice = v;
    auto& state = processor.parameters;
    aRate.reset(); aAmount.reset(); aSync.reset(); aDivision.reset();
    boundSync = state.getRawParameterValue(v + "_SYNC")->load() > 0.5f;
    aRate = std::make_unique<SliderAttachment>(state, v + (boundSync ? "_DIVISION" : "_RATE"), rate);
    aAmount = std::make_unique<SliderAttachment>(state, v + "_AMOUNT", amount);
    aSync = std::make_unique<ButtonAttachment>(state, v + "_SYNC", syncButton);
    
    editDown.setToggleState(v == "DOWN", dontSendNotification);
    editUp.setToggleState(v == "UP", dontSendNotification);
    updateReadouts();
    repaint();
}

void DualDissonanceAudioProcessorEditor::updateReadouts()
{
    // Resumen siempre visible de la modulación de ambas voces.
    auto summary = [this](const String& v) {
        auto& st = processor.parameters;
        const bool sync = st.getRawParameterValue(v + "_SYNC")->load() > 0.5f;
        const String speed = sync ? st.getParameter(v + "_DIVISION")->getCurrentValueAsText()
                                  : String(st.getRawParameterValue(v + "_RATE")->load(), 2) + " Hz";
        return v + ": " + speed + " / " + String(roundToInt(st.getRawParameterValue(v + "_AMOUNT")->load())) + "%";
    };
    downInfo.setText(summary("DOWN"), dontSendNotification);
    upInfo.setText(summary("UP"), dontSendNotification);

    downPitchValue.setText(String((int) std::round(downPitch.getValue())) + " cents", dontSendNotification);
    downMixValue.setText(String((int) std::round(downMix.getValue() * 100.0)) + "%", dontSendNotification);
    masterValue.setText(String((int) std::round(masterMix.getValue() * 100.0)) + "%", dontSendNotification);
    upPitchValue.setText("+" + String((int) std::round(upPitch.getValue())) + " cents", dontSendNotification);
    upMixValue.setText(String((int) std::round(upMix.getValue() * 100.0)) + "%", dontSendNotification);
    rateValue.setText(boundSync ? processor.parameters.getParameter(voice + "_DIVISION")->getCurrentValueAsText() : String(rate.getValue(), 2) + " Hz", dontSendNotification);
    amountValue.setText(String((int) std::round(amount.getValue())) + "%", dontSendNotification);
}

void DualDissonanceAudioProcessorEditor::resized()
{
    // Coordenadas normalizadas aproximadas a partir de la composición original.
    auto place = [this](Component& c, float x, float y, float w, float h) {
        c.setBounds((int)(x * getWidth()), (int)(y * getHeight()),
                    (int)(w * getWidth()), (int)(h * getHeight()));
    };
    // Cada control queda centrado en su perilla (píxeles de la imagen 1678 x 937).
    auto dial = [&place](Component& c, float cx, float cy, float r) {
        place(c, (cx-r)/1678.0f, (cy-r)/937.0f, 2*r/1678.0f, 2*r/937.0f);
    };
    dial(downPitch, 175, 386, 62); dial(downMix, 364, 386, 62);
    dial(masterMix, 842, 570, 140);
    dial(upPitch, 1318, 386, 62);  dial(upMix, 1504, 386, 62);
    dial(rate, 716, 810, 58);      dial(amount, 969, 810, 58);

    place(downPitchValue, .056f, .474f, .096f, .042f);
    place(downMixValue,   .169f, .474f, .096f, .042f);
    place(masterValue,    .447f, .680f, .110f, .040f);
    place(upPitchValue,   .737f, .474f, .096f, .042f);
    place(upMixValue,     .850f, .474f, .096f, .042f);
    place(rateValue,      .395f, .968f, .064f, .032f);
    place(amountValue,    .546f, .968f, .064f, .032f);
    place(editDown,   .270f, .835f, .095f, .050f);
    place(editUp,     .660f, .835f, .095f, .050f);
    place(syncButton, .250f, .895f, .095f, .040f);
    place(divisionBox,.250f, .940f, .095f, .040f);
    place(inputTitle,    .065f, .060f, .180f, .040f);
    place(inputFader,    .085f, .105f, .040f, .155f);
    dial(inputKnob, 330, 180, 68);
    place(inputValue,    .070f, .262f, .075f, .040f);
    place(inputMixValue, .167f, .280f, .060f, .040f);
    place(satButton,     .770f, .120f, .140f, .065f);
    place(downInfo,   .030f, .900f, .180f, .045f);
    place(upInfo,     .790f, .900f, .180f, .045f);
}

DualDissonanceAudioProcessorEditor::~DualDissonanceAudioProcessorEditor()
{
    for (auto* slider : { &downPitch, &downMix, &masterMix, &upPitch, &upMix, &rate, &amount })
        slider->setLookAndFeel(nullptr);
    setLookAndFeel(nullptr);
}
