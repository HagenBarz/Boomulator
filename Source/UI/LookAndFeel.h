/*
  ==============================================================================

    Boomulator - UI/LookAndFeel.h
    Custom dark studio LookAndFeel, visual hierarchy (Hero / Medium / Compact
    knobs), PresetSelectorButton, and symmetrical section card helpers.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <cmath>

namespace BoomulatorUI
{
    namespace Palette
    {
        inline const juce::Colour bgDark        { 0xFF101318 };
        inline const juce::Colour cardBg        { 0xFF181D25 };
        inline const juce::Colour cardBgDeep    { 0xFF12161D };
        inline const juce::Colour cardBorder    { 0xFF283140 };
        inline const juce::Colour controlBg     { 0xFF202734 };
        inline const juce::Colour controlHover  { 0xFF2B3445 };
        inline const juce::Colour textPrimary   { 0xFFEEF2F8 };
        inline const juce::Colour textSecondary { 0xFF8E9AB0 };
        inline const juce::Colour textDim       { 0xFF5A6578 };

        // Section accent colors
        inline const juce::Colour accentBody    { 0xFFFF8C32 }; // Amber
        inline const juce::Colour accentAmp     { 0xFF26C6DA }; // Cyan
        inline const juce::Colour accentClick   { 0xFFF6C84C }; // Gold
        inline const juce::Colour accentSat     { 0xFFF2545B }; // Coral Red
        inline const juce::Colour accentFilter  { 0xFF34D399 }; // Mint
        inline const juce::Colour accentSub     { 0xFF8B7CFF }; // Violet
        inline const juce::Colour accentSample  { 0xFF60A5FA }; // Steel Blue
        inline const juce::Colour accentMaster  { 0xFFE2E8F0 }; // Crisp Silver
    }

    enum class KnobTier
    {
        Hero,    // Primary macro knobs (large diameter, bold arc + subtle scale ticks)
        Medium,  // Detail-tab knobs (medium diameter, crisp arc)
        Compact  // Secondary fine-shaping knobs underneath Hero knobs
    };

    enum class ArcStyle
    {
        Standard    = 0, // Fills from min -> pointer (or bipolar around 0)
        Inverted    = 1, // Fills from pointer -> max (EQ-style Lowpass cut indicator)
        PointerOnly = 2  // No filled arc; clean dial ring + glowing position dot (pitch / frequency)
    };

    class StudioLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        StudioLookAndFeel()
        {
            setColour (juce::ResizableWindow::backgroundColourId, Palette::bgDark);
            setColour (juce::ComboBox::backgroundColourId, Palette::controlBg);
            setColour (juce::ComboBox::textColourId, Palette::textPrimary);
            setColour (juce::ComboBox::outlineColourId, Palette::cardBorder);
            setColour (juce::ComboBox::arrowColourId, Palette::textSecondary);
            setColour (juce::PopupMenu::backgroundColourId, Palette::cardBg);
            setColour (juce::PopupMenu::textColourId, Palette::textPrimary);
            setColour (juce::PopupMenu::highlightedBackgroundColourId, Palette::accentBody.withAlpha (0.28f));
            setColour (juce::PopupMenu::highlightedTextColourId, Palette::textPrimary);
            setColour (juce::TextButton::buttonColourId, Palette::controlBg);
            setColour (juce::TextButton::buttonOnColourId, Palette::accentBody);
            setColour (juce::TextButton::textColourOffId, Palette::textPrimary);
            setColour (juce::TextButton::textColourOnId, Palette::bgDark);
            setColour (juce::Label::textColourId, Palette::textPrimary);
            setColour (juce::TooltipWindow::backgroundColourId, Palette::cardBgDeep);
            setColour (juce::TooltipWindow::textColourId, Palette::textPrimary);
            setColour (juce::TooltipWindow::outlineColourId, Palette::accentBody.withAlpha (0.65f));
        }

        void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                               float sliderPos, const float rotaryStartAngle,
                               const float rotaryEndAngle, juce::Slider& slider) override
        {
            const int tierInt = static_cast<int> (slider.getProperties().getWithDefault ("knobTier", 1));
            const auto tier = static_cast<KnobTier> (std::clamp (tierInt, 0, 2));

            const float pad = (tier == KnobTier::Hero) ? 4.0f : 2.5f;
            const auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                                        static_cast<float> (width), static_cast<float> (height)).reduced (pad);
            const float diameter  = std::min (bounds.getWidth(), bounds.getHeight());
            const float radius    = diameter * 0.5f;
            const auto centre     = bounds.getCentre();
            const float strokeW   = (tier == KnobTier::Hero) ? 3.4f : (tier == KnobTier::Medium ? 2.8f : 2.2f);
            const float tickInset = (tier == KnobTier::Hero) ? 4.0f : 1.5f;
            const float arcRadius = std::max (6.0f, radius - tickInset);
            const float angle     = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

            const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);

            // Subtle outer dial ticks on Hero knobs for hardware precision feel
            if (tier == KnobTier::Hero && radius > 20.0f)
            {
                constexpr int numTicks = 11;
                const float rInner = radius - 1.5f;
                const float rOuter = radius + 1.5f;
                for (int i = 0; i < numTicks; ++i)
                {
                    const float norm = static_cast<float> (i) / static_cast<float> (numTicks - 1);
                    const float a = rotaryStartAngle + norm * (rotaryEndAngle - rotaryStartAngle);
                    const float s = std::sin (a);
                    const float c = -std::cos (a);
                    const bool isMajor = (i == 0 || i == numTicks - 1 || i == numTicks / 2);
                    g.setColour (isMajor ? Palette::textDim.brighter (0.25f) : Palette::cardBorder.brighter (0.15f));
                    g.drawLine (centre.x + s * rInner, centre.y + c * rInner,
                                centre.x + s * rOuter, centre.y + c * rOuter,
                                isMajor ? 1.3f : 0.9f);
                }
            }

            // Background arc track
            juce::Path bgArc;
            bgArc.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                                 rotaryStartAngle, rotaryEndAngle, true);
            g.setColour (Palette::cardBorder.brighter (0.14f));
            g.strokePath (bgArc, juce::PathStrokeType (strokeW, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));

            // Active value arc (Standard / Bipolar / Inverted EQ-Lowpass / PointerOnly)
            const auto arcStyle = static_cast<ArcStyle> (std::clamp (
                static_cast<int> (slider.getProperties().getWithDefault ("arcStyle", 0)), 0, 2));

            if (arcStyle == ArcStyle::PointerOnly)
            {
                // Clean position marker dot on outer dial ring (no filled level arc)
                const float dotX = centre.x + std::sin (angle) * arcRadius;
                const float dotY = centre.y - std::cos (angle) * arcRadius;
                const float dotR = (tier == KnobTier::Hero) ? 3.2f : 2.6f;

                g.setColour (accent.withAlpha (0.30f));
                g.fillEllipse (dotX - dotR * 1.9f, dotY - dotR * 1.9f, dotR * 3.8f, dotR * 3.8f);
                g.setColour (accent.brighter (0.15f));
                g.fillEllipse (dotX - dotR, dotY - dotR, dotR * 2.0f, dotR * 2.0f);
            }
            else
            {
                float arcStart = rotaryStartAngle;
                float arcEnd   = angle;

                if (arcStyle == ArcStyle::Inverted)
                {
                    arcStart = angle;
                    arcEnd   = rotaryEndAngle;
                }
                else if (slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0)
                {
                    const float zeroPos = static_cast<float> ((0.0 - slider.getMinimum()) / (slider.getMaximum() - slider.getMinimum()));
                    const float zeroAngle = rotaryStartAngle + zeroPos * (rotaryEndAngle - rotaryStartAngle);
                    arcStart = std::min (zeroAngle, angle);
                    arcEnd   = std::max (zeroAngle, angle);
                }

                if (arcEnd - arcStart > 0.005f)
                {
                    juce::Path valArc;
                    valArc.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                                          arcStart, arcEnd, true);

                    g.setColour (accent.withAlpha (tier == KnobTier::Hero ? 0.26f : 0.18f));
                    g.strokePath (valArc, juce::PathStrokeType (strokeW + 3.2f, juce::PathStrokeType::curved,
                                                                juce::PathStrokeType::rounded));
                    g.setColour (accent);
                    g.strokePath (valArc, juce::PathStrokeType (strokeW, juce::PathStrokeType::curved,
                                                                juce::PathStrokeType::rounded));
                }
            }

            // Inner metallic knob cap with subtle depth shadow
            const float capGap = (tier == KnobTier::Hero) ? 5.8f : (tier == KnobTier::Medium ? 4.8f : 4.0f);
            const float capRadius = std::max (5.0f, arcRadius - capGap);

            if (tier == KnobTier::Hero)
            {
                g.setColour (juce::Colours::black.withAlpha (0.45f));
                g.fillEllipse (centre.x - capRadius, centre.y - capRadius + 2.0f, capRadius * 2.0f, capRadius * 2.0f);
            }

            juce::ColourGradient capGrad (juce::Colour (0xFF2E3646), centre.x, centre.y - capRadius,
                                          juce::Colour (0xFF151921), centre.x, centre.y + capRadius, false);
            g.setGradientFill (capGrad);
            g.fillEllipse (centre.x - capRadius, centre.y - capRadius, capRadius * 2.0f, capRadius * 2.0f);

            g.setColour (Palette::cardBorder.brighter (tier == KnobTier::Hero ? 0.30f : 0.18f));
            g.drawEllipse (centre.x - capRadius, centre.y - capRadius, capRadius * 2.0f, capRadius * 2.0f, 1.0f);

            // Pointer indicator
            const float pointerInner = capRadius * 0.28f;
            const float pointerOuter = capRadius * 0.84f;
            const float sinA = std::sin (angle);
            const float cosA = -std::cos (angle);

            g.setColour (accent.brighter (0.30f));
            g.drawLine (centre.x + sinA * pointerInner, centre.y + cosA * pointerInner,
                        centre.x + sinA * pointerOuter, centre.y + cosA * pointerOuter,
                        tier == KnobTier::Hero ? 2.5f : 1.9f);
        }

        void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                   const juce::Colour& backgroundColour,
                                   bool shouldDrawButtonAsHighlighted,
                                   bool shouldDrawButtonAsDown) override
        {
            const auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
            const bool toggled = button.getToggleState();

            auto base = toggled ? button.findColour (juce::TextButton::buttonOnColourId) : backgroundColour;
            if (shouldDrawButtonAsDown)
                base = base.darker (0.18f);
            else if (shouldDrawButtonAsHighlighted)
                base = base.brighter (0.12f);

            g.setColour (base);
            g.fillRoundedRectangle (bounds, 4.5f);

            g.setColour (toggled ? base.brighter (0.25f) : Palette::cardBorder.brighter (0.15f));
            g.drawRoundedRectangle (bounds, 4.5f, 1.0f);
        }

        void drawComboBox (juce::Graphics& g, int width, int height, bool,
                           int, int, int, int, juce::ComboBox& box) override
        {
            const auto bounds = juce::Rectangle<float> (0.5f, 0.5f,
                                                        static_cast<float> (width) - 1.0f,
                                                        static_cast<float> (height) - 1.0f);
            g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
            g.fillRoundedRectangle (bounds, 4.5f);

            g.setColour (box.findColour (juce::ComboBox::outlineColourId));
            g.drawRoundedRectangle (bounds, 4.5f, 1.0f);

            const float arrowX = static_cast<float> (width) - 11.5f;
            const float arrowY = static_cast<float> (height) * 0.5f;
            juce::Path arrow;
            arrow.startNewSubPath (arrowX - 3.2f, arrowY - 1.5f);
            arrow.lineTo (arrowX, arrowY + 2.2f);
            arrow.lineTo (arrowX + 3.2f, arrowY - 1.5f);

            g.setColour (Palette::textSecondary);
            g.strokePath (arrow, juce::PathStrokeType (1.5f, juce::PathStrokeType::mitered,
                                                       juce::PathStrokeType::rounded));
        }

        juce::Font getComboBoxFont (juce::ComboBox&) override
        {
            return juce::Font (juce::FontOptions (12.8f, juce::Font::plain));
        }

        juce::Font getTextButtonFont (juce::TextButton& btn, int) override
        {
            const float sz = static_cast<float> (btn.getProperties().getWithDefault ("fontSize", 12.2f));
            return juce::Font (juce::FontOptions (sz, juce::Font::bold));
        }
    };

    /** Preset dropdown button styled to match Room HH-N16 / Studio Spring Reverb. */
    class PresetSelectorButton : public juce::Button
    {
    public:
        PresetSelectorButton() : juce::Button ("PresetSelector") {}

        void paintButton (juce::Graphics& g, bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override
        {
            const auto area = getLocalBounds().toFloat().reduced (0.5f);
            auto fill = Palette::cardBgDeep;
            if (shouldDrawButtonAsDown)
                fill = fill.brighter (0.12f);
            else if (shouldDrawButtonAsHighlighted)
                fill = fill.brighter (0.06f);

            g.setColour (fill);
            g.fillRoundedRectangle (area, 5.0f);

            g.setColour (shouldDrawButtonAsHighlighted ? Palette::accentBody.withAlpha (0.72f)
                                                       : Palette::cardBorder.brighter (0.1f));
            g.drawRoundedRectangle (area, 5.0f, 1.0f);

            auto textArea = area.withTrimmedLeft (10.0f).withTrimmedRight (22.0f);
            g.setColour (Palette::textPrimary);
            g.setFont (juce::Font (juce::FontOptions (13.2f, juce::Font::bold)));
            g.drawFittedText (getButtonText(), textArea.toNearestInt(), juce::Justification::centredLeft, 1);

            const float cx = area.getRight() - 12.0f;
            const float cy = area.getCentreY();
            juce::Path arrow;
            arrow.startNewSubPath (cx - 3.8f, cy - 1.8f);
            arrow.lineTo (cx, cy + 2.4f);
            arrow.lineTo (cx + 3.8f, cy - 1.8f);
            g.setColour (Palette::accentBody);
            g.strokePath (arrow, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
        }
    };

    /** Self-contained labeled rotary knob supporting Hero / Medium / Compact tiers,
        ArcStyle modes, and clean Title <-> Value swap on hover/drag for larger knobs. */
    class LabeledKnob : public juce::Component
    {
    public:
        LabeledKnob (const juce::String& titleText, juce::Colour accentColour, KnobTier knobTier = KnobTier::Medium)
            : title (titleText), accent (accentColour), tier (knobTier)
        {
            slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
            slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                        juce::MathConstants<float>::pi * 2.75f, true);
            slider.setMouseDragSensitivity (tier == KnobTier::Hero ? 155 : 130);
            slider.getProperties().set ("knobTier", static_cast<int> (tier));
            slider.getProperties().set ("arcStyle", static_cast<int> (ArcStyle::Standard));
            slider.onValueChange = [this] { updateHeaderLabel(); };
            slider.onDragStart   = [this] { dragging = true;  updateHeaderLabel(); };
            slider.onDragEnd     = [this] { dragging = false; updateHeaderLabel(); };
            slider.addMouseListener (this, false);
            addAndMakeVisible (slider);

            const float titleSize = (tier == KnobTier::Hero) ? 12.2f : (tier == KnobTier::Medium ? 11.4f : 10.6f);

            nameLabel.setText (title, juce::dontSendNotification);
            nameLabel.setJustificationType (juce::Justification::centred);
            nameLabel.setFont (juce::Font (juce::FontOptions (titleSize, juce::Font::bold)));
            nameLabel.setInterceptsMouseClicks (false, false);
            addAndMakeVisible (nameLabel);

            updateHeaderLabel();
        }

        ~LabeledKnob() override
        {
            slider.removeMouseListener (this);
        }

        void setArcStyle (ArcStyle style)
        {
            slider.getProperties().set ("arcStyle", static_cast<int> (style));
            slider.repaint();
        }

        void attach (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId)
        {
            attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
                apvts, paramId, slider);
            if (auto* param = apvts.getParameter (paramId))
                slider.setDoubleClickReturnValue (true, static_cast<double> (param->convertFrom0to1 (param->getDefaultValue())));
            updateHeaderLabel();
        }

        void setCustomValueFormatter (std::function<juce::String (double)> fn)
        {
            customFormatter = std::move (fn);
            updateHeaderLabel();
        }

        void refreshValueText()
        {
            if (hovered || dragging)
                updateHeaderLabel();
        }

        void mouseEnter (const juce::MouseEvent&) override
        {
            if (! hovered)
            {
                hovered = true;
                updateHeaderLabel();
            }
        }

        void mouseExit (const juce::MouseEvent&) override
        {
            if (hovered && ! isMouseOver (true))
            {
                hovered = false;
                updateHeaderLabel();
            }
        }

        void resized() override
        {
            auto area = getLocalBounds();
            const int topH = (tier == KnobTier::Hero) ? 18 : (tier == KnobTier::Medium ? 17 : 15);
            nameLabel.setBounds (area.removeFromTop (topH));

            // Generous knob diameters freed up by on-demand hover/drag value display
            const int maxDiam = (tier == KnobTier::Hero) ? 88 : (tier == KnobTier::Medium ? 72 : 56);
            const int diam = std::min ({ area.getWidth(), area.getHeight(), maxDiam });
            slider.setBounds (area.withSizeKeepingCentre (diam, diam));
        }

        juce::Slider& getSlider() noexcept { return slider; }

    private:
        void updateHeaderLabel()
        {
            const bool showValue = hovered || dragging;
            if (showValue)
            {
                const juce::String txt = (customFormatter != nullptr)
                    ? customFormatter (slider.getValue())
                    : slider.getTextFromValue (slider.getValue());
                nameLabel.setColour (juce::Label::textColourId, Palette::textPrimary);
                nameLabel.setText (txt, juce::dontSendNotification);
            }
            else
            {
                nameLabel.setColour (juce::Label::textColourId,
                                     tier == KnobTier::Hero ? Palette::textPrimary.withAlpha (0.86f)
                                                            : Palette::textSecondary);
                nameLabel.setText (title, juce::dontSendNotification);
            }
        }

        juce::String title;
        juce::Colour accent;
        KnobTier tier;
        juce::Slider slider;
        juce::Label nameLabel;
        bool hovered  = false;
        bool dragging = false;
        std::function<juce::String (double)> customFormatter;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    /** Styled studio card with crisp top accent bar (matching Room HH-N16 visual language). */
    inline void drawSectionCard (juce::Graphics& g, juce::Rectangle<int> bounds,
                                 const juce::String& title, juce::Colour accent)
    {
        const auto fBounds = bounds.toFloat();
        g.setColour (Palette::cardBg);
        g.fillRoundedRectangle (fBounds, 8.0f);

        g.setColour (accent.withAlpha (0.85f));
        g.fillRoundedRectangle (fBounds.getX() + 12.0f, fBounds.getY() + 1.0f, 36.0f, 2.5f, 1.25f);

        g.setColour (Palette::cardBorder);
        g.drawRoundedRectangle (fBounds.reduced (0.5f), 8.0f, 1.0f);

        g.setColour (accent.withAlpha (0.94f));
        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        g.drawText (title, bounds.getX() + 12, bounds.getY() + 6, bounds.getWidth() - 24, 17,
                    juce::Justification::centredLeft, false);

        g.setColour (Palette::cardBorder.withAlpha (0.55f));
        g.drawHorizontalLine (bounds.getY() + 26, fBounds.getX() + 10.0f, fBounds.getRight() - 10.0f);
    }

    /** Symmetrical split studio card (Left | Right) with two accent strips and hairline divider. */
    inline void drawSplitSectionCard (juce::Graphics& g, juce::Rectangle<int> bounds,
                                      const juce::String& leftTitle, juce::Colour leftAccent,
                                      const juce::String& rightTitle, juce::Colour rightAccent)
    {
        const auto fBounds = bounds.toFloat();
        const float midX = fBounds.getCentreX();

        g.setColour (Palette::cardBg);
        g.fillRoundedRectangle (fBounds, 8.0f);

        g.setColour (leftAccent.withAlpha (0.85f));
        g.fillRoundedRectangle (fBounds.getX() + 12.0f, fBounds.getY() + 1.0f, 34.0f, 2.5f, 1.25f);

        g.setColour (rightAccent.withAlpha (0.85f));
        g.fillRoundedRectangle (midX + 12.0f, fBounds.getY() + 1.0f, 34.0f, 2.5f, 1.25f);

        g.setColour (Palette::cardBorder);
        g.drawRoundedRectangle (fBounds.reduced (0.5f), 8.0f, 1.0f);

        // Internal vertical divider
        g.setColour (Palette::cardBorder.withAlpha (0.55f));
        g.drawLine (midX, fBounds.getY() + 8.0f, midX, fBounds.getBottom() - 8.0f, 1.0f);

        g.setColour (Palette::cardBorder.withAlpha (0.55f));
        g.drawHorizontalLine (bounds.getY() + 26, fBounds.getX() + 10.0f, fBounds.getRight() - 10.0f);

        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        g.setColour (leftAccent.withAlpha (0.94f));
        g.drawText (leftTitle, bounds.getX() + 12, bounds.getY() + 6, bounds.getWidth() / 2 - 18, 17,
                    juce::Justification::centredLeft, false);

        g.setColour (rightAccent.withAlpha (0.94f));
        g.drawText (rightTitle, juce::roundToInt (midX) + 12, bounds.getY() + 6, bounds.getWidth() / 2 - 18, 17,
                    juce::Justification::centredLeft, false);
    }

    /** Symmetrical 3-column studio card (Left | Mid | Right) with individual accents and hairlines. */
    inline void drawTripleSectionCard (juce::Graphics& g, juce::Rectangle<int> bounds,
                                       const juce::String& title1, juce::Colour accent1,
                                       const juce::String& title2, juce::Colour accent2,
                                       const juce::String& title3, juce::Colour accent3)
    {
        const auto fBounds = bounds.toFloat();
        const float colW = fBounds.getWidth() / 3.0f;
        const float x1 = fBounds.getX();
        const float x2 = x1 + colW;
        const float x3 = x1 + colW * 2.0f;

        g.setColour (Palette::cardBg);
        g.fillRoundedRectangle (fBounds, 8.0f);

        g.setColour (accent1.withAlpha (0.85f));
        g.fillRoundedRectangle (x1 + 12.0f, fBounds.getY() + 1.0f, 34.0f, 2.5f, 1.25f);
        g.setColour (accent2.withAlpha (0.85f));
        g.fillRoundedRectangle (x2 + 12.0f, fBounds.getY() + 1.0f, 34.0f, 2.5f, 1.25f);
        g.setColour (accent3.withAlpha (0.85f));
        g.fillRoundedRectangle (x3 + 12.0f, fBounds.getY() + 1.0f, 34.0f, 2.5f, 1.25f);

        g.setColour (Palette::cardBorder);
        g.drawRoundedRectangle (fBounds.reduced (0.5f), 8.0f, 1.0f);

        g.setColour (Palette::cardBorder.withAlpha (0.55f));
        g.drawLine (x2, fBounds.getY() + 8.0f, x2, fBounds.getBottom() - 8.0f, 1.0f);
        g.drawLine (x3, fBounds.getY() + 8.0f, x3, fBounds.getBottom() - 8.0f, 1.0f);
        g.drawHorizontalLine (bounds.getY() + 26, fBounds.getX() + 10.0f, fBounds.getRight() - 10.0f);

        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        const int cw = juce::roundToInt (colW) - 16;

        g.setColour (accent1.withAlpha (0.94f));
        g.drawText (title1, juce::roundToInt (x1) + 12, bounds.getY() + 6, cw, 17, juce::Justification::centredLeft, false);
        g.setColour (accent2.withAlpha (0.94f));
        g.drawText (title2, juce::roundToInt (x2) + 12, bounds.getY() + 6, cw, 17, juce::Justification::centredLeft, false);
        g.setColour (accent3.withAlpha (0.94f));
        g.drawText (title3, juce::roundToInt (x3) + 12, bounds.getY() + 6, cw, 17, juce::Justification::centredLeft, false);
    }

    /** Unified 7-column 3-Phase Kick Generator card:
          Col 0:     1 CLICK (Gold)
          Cols 1-2:  2 PUNCH · PITCH (Amber)
          Cols 3-4:  AMP (Cyan)         \__ grouped inside 2 PUNCH
          Col 5:     OSC 2 (Amber)      /
          Col 6:     3 TAIL (Violet, POST-DRIVE)
    */
    inline void drawGeneratorStageCard (juce::Graphics& g, juce::Rectangle<int> bounds, int headerLineY)
    {
        const auto fBounds = bounds.toFloat();
        const float innerX = fBounds.getX() + 6.0f;
        const float colW   = (fBounds.getWidth() - 12.0f) / 7.0f;

        const float xClick = innerX;
        const float xPitch = innerX + colW * 1.0f;
        const float xAmp   = innerX + colW * 3.0f;
        const float xOsc2  = innerX + colW * 5.0f;
        const float xTail  = innerX + colW * 6.0f;

        g.setColour (Palette::cardBg);
        g.fillRoundedRectangle (fBounds, 8.0f);

        // Subtle phase accent strips along top edge
        g.setColour (Palette::accentClick.withAlpha (0.90f));
        g.fillRoundedRectangle (xClick + 6.0f, fBounds.getY() + 1.0f, 34.0f, 2.5f, 1.25f);

        g.setColour (Palette::accentBody.withAlpha (0.90f));
        g.fillRoundedRectangle (xPitch + 6.0f, fBounds.getY() + 1.0f, 52.0f, 2.5f, 1.25f);
        g.setColour (Palette::accentAmp.withAlpha (0.85f));
        g.fillRoundedRectangle (xAmp + 6.0f,   fBounds.getY() + 1.0f, 30.0f, 2.5f, 1.25f);
        g.setColour (Palette::accentBody.withAlpha (0.65f));
        g.fillRoundedRectangle (xOsc2 + 6.0f,  fBounds.getY() + 1.0f, 30.0f, 2.5f, 1.25f);

        g.setColour (Palette::accentSub.withAlpha (0.90f));
        g.fillRoundedRectangle (xTail + 6.0f,  fBounds.getY() + 1.0f, 34.0f, 2.5f, 1.25f);

        g.setColour (Palette::cardBorder);
        g.drawRoundedRectangle (fBounds.reduced (0.5f), 8.0f, 1.0f);

        // Stronger dividers between the 3 main phases (CLICK | PUNCH | TAIL)
        g.setColour (Palette::cardBorder.brighter (0.18f));
        g.drawLine (xPitch, fBounds.getY() + 6.0f, xPitch, fBounds.getBottom() - 6.0f, 1.2f);
        g.drawLine (xTail,  fBounds.getY() + 6.0f, xTail,  fBounds.getBottom() - 6.0f, 1.2f);

        // Softer internal sub-dividers inside 2 PUNCH (PITCH | AMP | OSC 2)
        g.setColour (Palette::cardBorder.withAlpha (0.45f));
        g.drawLine (xAmp,  fBounds.getY() + 10.0f, xAmp,  fBounds.getBottom() - 10.0f, 1.0f);
        g.drawLine (xOsc2, fBounds.getY() + 10.0f, xOsc2, fBounds.getBottom() - 10.0f, 1.0f);

        // Unified header bottom hairline
        g.setColour (Palette::cardBorder.withAlpha (0.55f));
        g.drawHorizontalLine (headerLineY, fBounds.getX() + 10.0f, fBounds.getRight() - 10.0f);

        // Phase & subsection titles
        g.setFont (juce::Font (juce::FontOptions (12.4f, juce::Font::bold)));

        g.setColour (Palette::accentClick.withAlpha (0.95f));
        g.drawText ("1  CLICK", juce::roundToInt (xClick) + 6, bounds.getY() + 6, juce::roundToInt (colW) - 10, 17,
                    juce::Justification::centredLeft, false);

        g.setColour (Palette::accentBody.withAlpha (0.95f));
        g.drawText (juce::String (juce::CharPointer_UTF8 ("2  PUNCH  \xc2\xb7  PITCH")),
                    juce::roundToInt (xPitch) + 6, bounds.getY() + 6, juce::roundToInt (colW * 2.0f) - 10, 17,
                    juce::Justification::centredLeft, false);

        g.setColour (Palette::accentAmp.withAlpha (0.95f));
        g.drawText ("AMP", juce::roundToInt (xAmp) + 6, bounds.getY() + 6, juce::roundToInt (colW * 2.0f) - 10, 17,
                    juce::Justification::centredLeft, false);

        g.setColour (Palette::accentBody.withAlpha (0.85f));
        g.drawText ("OSC 2", juce::roundToInt (xOsc2) + 6, bounds.getY() + 6, juce::roundToInt (colW) - 10, 17,
                    juce::Justification::centredLeft, false);

        g.setColour (Palette::accentSub.withAlpha (0.95f));
        g.drawText ("3  TAIL", juce::roundToInt (xTail) + 6, bounds.getY() + 6, juce::roundToInt (colW) - 10, 17,
                    juce::Justification::centredLeft, false);

        // Plain non-interactive routing label for 3 TAIL (no button box/border)
        g.setColour (Palette::textDim.brighter (0.26f));
        g.setFont (juce::Font (juce::FontOptions (10.4f, juce::Font::bold)));
        g.drawText ("POST-DRIVE", juce::roundToInt (xTail) + 6, bounds.getY() + 27,
                    juce::roundToInt (colW) - 12, 18, juce::Justification::centredLeft, false);
    }

    /** Symmetrical 2-column Right Stage card (DRIVE | MASTER) aligned with Generator card. */
    inline void drawRightStageCard (juce::Graphics& g, juce::Rectangle<int> bounds, int headerLineY)
    {
        const auto fBounds = bounds.toFloat();
        const float innerX = fBounds.getX() + 6.0f;
        const float colW   = (fBounds.getWidth() - 12.0f) / 2.0f;
        const float x1 = innerX;
        const float x2 = innerX + colW;

        g.setColour (Palette::cardBg);
        g.fillRoundedRectangle (fBounds, 8.0f);

        g.setColour (Palette::accentSat.withAlpha (0.88f));
        g.fillRoundedRectangle (x1 + 6.0f, fBounds.getY() + 1.0f, 34.0f, 2.5f, 1.25f);
        g.setColour (Palette::accentMaster.withAlpha (0.88f));
        g.fillRoundedRectangle (x2 + 6.0f, fBounds.getY() + 1.0f, 34.0f, 2.5f, 1.25f);

        g.setColour (Palette::cardBorder);
        g.drawRoundedRectangle (fBounds.reduced (0.5f), 8.0f, 1.0f);

        g.setColour (Palette::cardBorder.withAlpha (0.55f));
        g.drawLine (x2, fBounds.getY() + 8.0f, x2, fBounds.getBottom() - 8.0f, 1.0f);
        g.drawHorizontalLine (headerLineY, fBounds.getX() + 10.0f, fBounds.getRight() - 10.0f);

        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        const int cw = juce::roundToInt (colW) - 12;

        g.setColour (Palette::accentSat.withAlpha (0.95f));
        g.drawText ("DRIVE",  juce::roundToInt (x1) + 6, bounds.getY() + 6, cw, 16, juce::Justification::centredLeft, false);
        g.setColour (Palette::accentMaster.withAlpha (0.95f));
        g.drawText ("MASTER", juce::roundToInt (x2) + 6, bounds.getY() + 6, cw, 16, juce::Justification::centredLeft, false);
    }

    /** Crisp vector-drawn Triangle / Saw waveform selector (zero text abbreviations, scales cleanly). */
    class WaveformSelector : public juce::Component,
                             public juce::SettableTooltipClient
    {
    public:
        explicit WaveformSelector (juce::Colour accentColour)
            : accent (accentColour)
        {
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
            setTooltip ("Oscillator 2 Waveform: Triangle (left) or Sawtooth (right)");
        }

        void attach (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId)
        {
            if (auto* param = apvts.getParameter (paramId))
            {
                attachment = std::make_unique<juce::ParameterAttachment> (
                    *param,
                    [this] (float newVal)
                    {
                        selectedShape = (newVal >= 0.5f) ? 1 : 0;
                        repaint();
                    },
                    nullptr);
                attachment->sendInitialUpdate();
            }
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            const auto box = getSelectorBox();
            if (! box.contains (e.position))
                return;

            const int target = (e.position.x < box.getCentreX()) ? 0 : 1;
            if (target != selectedShape && attachment != nullptr)
                attachment->setValueAsCompleteGesture (static_cast<float> (target));
        }

        void mouseMove (const juce::MouseEvent& e) override
        {
            const auto box = getSelectorBox();
            int newHover = -1;
            if (box.contains (e.position))
                newHover = (e.position.x < box.getCentreX()) ? 0 : 1;
            if (newHover != hoverSide)
            {
                hoverSide = newHover;
                repaint();
            }
        }

        void mouseExit (const juce::MouseEvent&) override
        {
            if (hoverSide != -1)
            {
                hoverSide = -1;
                repaint();
            }
        }

        void paint (juce::Graphics& g) override
        {
            auto area = getLocalBounds();

            // Title swaps to active waveform name on hover, matching neighboring Hero knobs
            const bool showVal = (hoverSide >= 0);
            g.setColour (showVal ? Palette::textPrimary : Palette::textPrimary.withAlpha (0.86f));
            g.setFont (juce::Font (juce::FontOptions (12.2f, juce::Font::bold)));
            const juce::String headerText = showVal
                ? (selectedShape == 0 ? "Triangle" : "Sawtooth")
                : "WAVEFORM";
            g.drawText (headerText, area.removeFromTop (18), juce::Justification::centred, false);

            const auto box = getSelectorBox();
            const float halfW = box.getWidth() * 0.5f;
            const auto leftRect  = box.withWidth (halfW);
            const auto rightRect = box.withLeft (box.getX() + halfW);

            // Outer recessed container
            g.setColour (Palette::cardBgDeep);
            g.fillRoundedRectangle (box, 6.0f);

            // Active side highlight pill
            const auto activeRect = (selectedShape == 0 ? leftRect : rightRect).reduced (2.5f);
            g.setColour (accent.withAlpha (0.20f));
            g.fillRoundedRectangle (activeRect, 4.5f);
            g.setColour (accent.withAlpha (0.85f));
            g.drawRoundedRectangle (activeRect, 4.5f, 1.2f);

            // Subtle hover highlight on inactive side
            if (hoverSide >= 0 && hoverSide != selectedShape)
            {
                const auto hRect = (hoverSide == 0 ? leftRect : rightRect).reduced (2.5f);
                g.setColour (Palette::controlHover.withAlpha (0.5f));
                g.fillRoundedRectangle (hRect, 4.5f);
            }

            // Center hairline & outer border
            g.setColour (Palette::cardBorder);
            g.drawLine (box.getCentreX(), box.getY() + 4.0f, box.getCentreX(), box.getBottom() - 4.0f, 1.0f);
            g.drawRoundedRectangle (box, 6.0f, 1.0f);

            // Draw crisp Triangle wave icon (left)
            drawTriangleIcon (g, leftRect.reduced (9.0f, 13.0f), selectedShape == 0);

            // Draw crisp Sawtooth wave icon (right)
            drawSawIcon (g, rightRect.reduced (9.0f, 13.0f), selectedShape == 1);
        }

    private:
        juce::Rectangle<float> getSelectorBox() const noexcept
        {
            auto r = getLocalBounds().toFloat();
            r.removeFromTop (18.0f);
            const float w = std::min (r.getWidth() - 10.0f, 102.0f);
            const float h = std::min (r.getHeight() - 14.0f, 54.0f);
            return r.withSizeKeepingCentre (w, h);
        }

        void drawTriangleIcon (juce::Graphics& g, juce::Rectangle<float> r, bool active) const
        {
            const float x0 = r.getX();
            const float w  = r.getWidth();
            const float yMid = r.getCentreY();
            const float yTop = r.getY();
            const float yBot = r.getBottom();

            juce::Path p;
            p.startNewSubPath (x0, yMid);
            p.lineTo (x0 + w * 0.25f, yTop);
            p.lineTo (x0 + w * 0.75f, yBot);
            p.lineTo (x0 + w,         yMid);

            if (active)
            {
                g.setColour (accent.withAlpha (0.30f));
                g.strokePath (p, juce::PathStrokeType (4.5f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
            }
            g.setColour (active ? accent.brighter (0.15f) : Palette::textSecondary.withAlpha (0.75f));
            g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
        }

        void drawSawIcon (juce::Graphics& g, juce::Rectangle<float> r, bool active) const
        {
            const float x0 = r.getX();
            const float w  = r.getWidth();
            const float yTop = r.getY();
            const float yBot = r.getBottom();

            juce::Path p;
            p.startNewSubPath (x0,            yBot);
            p.lineTo (x0 + w * 0.48f,         yTop);
            p.lineTo (x0 + w * 0.48f,         yBot);
            p.lineTo (x0 + w,                 yTop);
            p.lineTo (x0 + w,                 yBot);

            if (active)
            {
                g.setColour (accent.withAlpha (0.30f));
                g.strokePath (p, juce::PathStrokeType (4.5f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
            }
            g.setColour (active ? accent.brighter (0.15f) : Palette::textSecondary.withAlpha (0.75f));
            g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
        }

        juce::Colour accent;
        int selectedShape = 0;
        int hoverSide = -1;
        std::unique_ptr<juce::ParameterAttachment> attachment;
    };

    /** Concentric API-550-style Tandem Knob:
        - Inner raised cap controls the primary parameter (e.g. Drive Amount)
        - Outer knurled ring controls the secondary parameter (e.g. Drive Mix)
        Supports vertical drag, fine Shift-drag, mouse wheel per ring, and double-click reset per ring.
    */
    class ConcentricDualKnob : public juce::Component,
                               public juce::SettableTooltipClient
    {
    public:
        ConcentricDualKnob (const juce::String& innerNameText, juce::Colour innerAccentCol,
                            const juce::String& outerNameText, juce::Colour outerAccentCol)
            : innerName (innerNameText), outerName (outerNameText),
              innerAccent (innerAccentCol), outerAccent (outerAccentCol)
        {
            setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
            setTooltip ("Concentric Tandem Knob: Drag inner cap for " + innerName
                        + ", outer ring for " + outerName + " (double-click to reset)");
        }

        void attach (juce::AudioProcessorValueTreeState& apvts,
                     const juce::String& innerParamId,
                     const juce::String& outerParamId)
        {
            if (auto* p = apvts.getParameter (innerParamId))
            {
                innerParam = p;
                innerDefault = p->getDefaultValue();
                innerAtt = std::make_unique<juce::ParameterAttachment> (
                    *p,
                    [this] (float rawVal)
                    {
                        if (innerParam != nullptr)
                            innerNorm = innerParam->convertTo0to1 (rawVal);
                        repaint();
                    },
                    nullptr);
                innerAtt->sendInitialUpdate();
            }

            if (auto* p = apvts.getParameter (outerParamId))
            {
                outerParam = p;
                outerDefault = p->getDefaultValue();
                outerAtt = std::make_unique<juce::ParameterAttachment> (
                    *p,
                    [this] (float rawVal)
                    {
                        if (outerParam != nullptr)
                            outerNorm = outerParam->convertTo0to1 (rawVal);
                        repaint();
                    },
                    nullptr);
                outerAtt->sendInitialUpdate();
            }
        }

        void mouseMove (const juce::MouseEvent& e) override
        {
            const Zone z = hitTestZone (e.position);
            if (z != hoverZone)
            {
                hoverZone = z;
                repaint();
            }
        }

        void mouseExit (const juce::MouseEvent&) override
        {
            if (hoverZone != Zone::None)
            {
                hoverZone = Zone::None;
                repaint();
            }
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            const Zone z = hitTestZone (e.position);
            if (z == Zone::None)
                return;

            activeZone = z;
            dragStartY = e.position.y;
            dragStartX = e.position.x;
            dragStartNorm = (activeZone == Zone::Inner) ? innerNorm : outerNorm;

            if (activeZone == Zone::Inner && innerAtt != nullptr)
                innerAtt->beginGesture();
            else if (activeZone == Zone::Outer && outerAtt != nullptr)
                outerAtt->beginGesture();

            repaint();
        }

        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (activeZone == Zone::None)
                return;

            const float sensitivity = e.mods.isShiftDown() ? 480.0f : 145.0f;
            const float delta = ((dragStartY - e.position.y) + (e.position.x - dragStartX) * 0.35f) / sensitivity;
            const float nextNorm = std::clamp (dragStartNorm + delta, 0.0f, 1.0f);

            if (activeZone == Zone::Inner && innerAtt != nullptr && innerParam != nullptr)
                innerAtt->setValueAsPartOfGesture (innerParam->convertFrom0to1 (nextNorm));
            else if (activeZone == Zone::Outer && outerAtt != nullptr && outerParam != nullptr)
                outerAtt->setValueAsPartOfGesture (outerParam->convertFrom0to1 (nextNorm));
        }

        void mouseUp (const juce::MouseEvent&) override
        {
            if (activeZone == Zone::Inner && innerAtt != nullptr)
                innerAtt->endGesture();
            else if (activeZone == Zone::Outer && outerAtt != nullptr)
                outerAtt->endGesture();

            activeZone = Zone::None;
            repaint();
        }

        void mouseDoubleClick (const juce::MouseEvent& e) override
        {
            const Zone z = hitTestZone (e.position);
            if (z == Zone::Inner && innerAtt != nullptr && innerParam != nullptr)
                innerAtt->setValueAsCompleteGesture (innerParam->convertFrom0to1 (innerDefault));
            else if (z == Zone::Outer && outerAtt != nullptr && outerParam != nullptr)
                outerAtt->setValueAsCompleteGesture (outerParam->convertFrom0to1 (outerDefault));
        }

        void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override
        {
            const Zone z = hitTestZone (e.position);
            if (z == Zone::None)
                return;

            const float step = wheel.deltaY * (e.mods.isShiftDown() ? 0.04f : 0.14f);
            if (z == Zone::Inner && innerAtt != nullptr && innerParam != nullptr)
                innerAtt->setValueAsCompleteGesture (innerParam->convertFrom0to1 (std::clamp (innerNorm + step, 0.0f, 1.0f)));
            else if (z == Zone::Outer && outerAtt != nullptr && outerParam != nullptr)
                outerAtt->setValueAsCompleteGesture (outerParam->convertFrom0to1 (std::clamp (outerNorm + step, 0.0f, 1.0f)));
        }

        void paint (juce::Graphics& g) override
        {
            auto area = getLocalBounds();
            const auto titleRect = area.removeFromTop (15);
            const auto valRect   = area.removeFromBottom (16);

            // Title: "AMOUNT / MIX" color-coded to inner & outer rings
            {
                const auto font = juce::Font (juce::FontOptions (10.5f, juce::Font::bold));
                g.setFont (font);

                const juce::String sep = " / ";
                const float w1 = juce::GlyphArrangement::getStringWidth (font, innerName);
                const float ws = juce::GlyphArrangement::getStringWidth (font, sep);
                const float w2 = juce::GlyphArrangement::getStringWidth (font, outerName);
                const float startX = static_cast<float> (titleRect.getCentreX()) - (w1 + ws + w2) * 0.5f;

                const bool innerLit = (activeZone == Zone::Inner || (activeZone == Zone::None && hoverZone == Zone::Inner));
                const bool outerLit = (activeZone == Zone::Outer || (activeZone == Zone::None && hoverZone == Zone::Outer));

                g.setColour (innerLit ? innerAccent.brighter (0.25f) : Palette::textPrimary.withAlpha (0.88f));
                g.drawText (innerName, juce::roundToInt (startX), titleRect.getY(), juce::roundToInt (w1) + 2, titleRect.getHeight(), juce::Justification::centredLeft, false);

                g.setColour (Palette::textDim);
                g.drawText (sep, juce::roundToInt (startX + w1), titleRect.getY(), juce::roundToInt (ws) + 2, titleRect.getHeight(), juce::Justification::centredLeft, false);

                g.setColour (outerLit ? outerAccent.brighter (0.25f) : outerAccent.withAlpha (0.82f));
                g.drawText (outerName, juce::roundToInt (startX + w1 + ws), titleRect.getY(), juce::roundToInt (w2) + 2, titleRect.getHeight(), juce::Justification::centredLeft, false);
            }

            // Concentric Hardware Knob Geometry
            const auto dialArea = getDialArea();
            const auto centre = dialArea.getCentre();
            const float outerRadius = dialArea.getWidth() * 0.5f;
            const float startAngle  = juce::MathConstants<float>::pi * 1.25f;
            const float endAngle    = juce::MathConstants<float>::pi * 2.75f;

            const float outerArcR  = outerRadius - 1.5f;
            const float skirtOutR  = outerRadius - 5.0f;
            const float innerArcR  = outerRadius * 0.59f;
            const float innerCapR  = outerRadius * 0.50f;

            const bool outerLit = (activeZone == Zone::Outer || (activeZone == Zone::None && hoverZone == Zone::Outer));
            const bool innerLit = (activeZone == Zone::Inner || (activeZone == Zone::None && hoverZone == Zone::Inner));

            // 1. Outer MIX value arc
            {
                juce::Path bg;
                bg.addCentredArc (centre.x, centre.y, outerArcR, outerArcR, 0.0f, startAngle, endAngle, true);
                g.setColour (Palette::cardBorder.brighter (0.12f));
                g.strokePath (bg, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

                const float a = startAngle + outerNorm * (endAngle - startAngle);
                if (a - startAngle > 0.005f)
                {
                    juce::Path val;
                    val.addCentredArc (centre.x, centre.y, outerArcR, outerArcR, 0.0f, startAngle, a, true);
                    g.setColour (outerAccent.withAlpha (outerLit ? 0.34f : 0.18f));
                    g.strokePath (val, juce::PathStrokeType (5.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    g.setColour (outerLit ? outerAccent.brighter (0.20f) : outerAccent);
                    g.strokePath (val, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                }
            }

            // 2. Outer Skirt Ring (API-550 outer fluted metal ring)
            {
                juce::ColourGradient skirtGrad (
                    juce::Colour (outerLit ? 0xFF394356 : 0xFF2B3242), centre.x, centre.y - skirtOutR,
                    juce::Colour (0xFF171C26), centre.x, centre.y + skirtOutR, false);
                g.setGradientFill (skirtGrad);
                g.fillEllipse (centre.x - skirtOutR, centre.y - skirtOutR, skirtOutR * 2.0f, skirtOutR * 2.0f);

                // Subtle knurling flutes around the outer ring
                constexpr int flutes = 24;
                g.setColour (juce::Colours::white.withAlpha (outerLit ? 0.14f : 0.07f));
                for (int i = 0; i < flutes; ++i)
                {
                    const float fa = (juce::MathConstants<float>::twoPi * static_cast<float> (i)) / static_cast<float> (flutes);
                    const float s = std::sin (fa);
                    const float c = -std::cos (fa);
                    g.drawLine (centre.x + s * (skirtOutR - 3.5f), centre.y + c * (skirtOutR - 3.5f),
                                centre.x + s * (skirtOutR - 0.8f), centre.y + c * (skirtOutR - 0.8f), 0.9f);
                }

                g.setColour (outerLit ? outerAccent.withAlpha (0.8f) : Palette::cardBorder.brighter (0.25f));
                g.drawEllipse (centre.x - skirtOutR, centre.y - skirtOutR, skirtOutR * 2.0f, skirtOutR * 2.0f, 1.0f);

                // Outer ring pointer indicator
                const float oa = startAngle + outerNorm * (endAngle - startAngle);
                const float os = std::sin (oa);
                const float oc = -std::cos (oa);
                g.setColour (outerLit ? outerAccent.brighter (0.35f) : outerAccent);
                g.drawLine (centre.x + os * (innerArcR + 2.5f), centre.y + oc * (innerArcR + 2.5f),
                            centre.x + os * (skirtOutR - 1.2f), centre.y + oc * (skirtOutR - 1.2f), 2.4f);
            }

            // 3. Recessed groove + Inner DRIVE value arc
            {
                const float grooveR = innerArcR + 1.8f;
                g.setColour (Palette::bgDark.withAlpha (0.85f));
                g.fillEllipse (centre.x - grooveR, centre.y - grooveR, grooveR * 2.0f, grooveR * 2.0f);

                juce::Path bg;
                bg.addCentredArc (centre.x, centre.y, innerArcR, innerArcR, 0.0f, startAngle, endAngle, true);
                g.setColour (Palette::cardBorder.brighter (0.10f));
                g.strokePath (bg, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

                const float ia = startAngle + innerNorm * (endAngle - startAngle);
                if (ia - startAngle > 0.005f)
                {
                    juce::Path val;
                    val.addCentredArc (centre.x, centre.y, innerArcR, innerArcR, 0.0f, startAngle, ia, true);
                    g.setColour (innerAccent.withAlpha (innerLit ? 0.35f : 0.22f));
                    g.strokePath (val, juce::PathStrokeType (4.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    g.setColour (innerLit ? innerAccent.brighter (0.20f) : innerAccent);
                    g.strokePath (val, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                }
            }

            // 4. Inner raised cap (API-550 center knob)
            {
                g.setColour (juce::Colours::black.withAlpha (0.55f));
                g.fillEllipse (centre.x - innerCapR, centre.y - innerCapR + 1.8f, innerCapR * 2.0f, innerCapR * 2.0f);

                juce::ColourGradient capGrad (
                    juce::Colour (innerLit ? 0xFF3E485C : 0xFF303848), centre.x, centre.y - innerCapR,
                    juce::Colour (0xFF161A22), centre.x, centre.y + innerCapR, false);
                g.setGradientFill (capGrad);
                g.fillEllipse (centre.x - innerCapR, centre.y - innerCapR, innerCapR * 2.0f, innerCapR * 2.0f);

                g.setColour (innerLit ? innerAccent.withAlpha (0.85f) : Palette::cardBorder.brighter (0.30f));
                g.drawEllipse (centre.x - innerCapR, centre.y - innerCapR, innerCapR * 2.0f, innerCapR * 2.0f, 1.0f);

                // Inner cap pointer
                const float ia = startAngle + innerNorm * (endAngle - startAngle);
                const float is = std::sin (ia);
                const float ic = -std::cos (ia);
                g.setColour (innerAccent.brighter (0.30f));
                g.drawLine (centre.x + is * (innerCapR * 0.22f), centre.y + ic * (innerCapR * 0.22f),
                            centre.x + is * (innerCapR * 0.85f), centre.y + ic * (innerCapR * 0.85f), 2.4f);
            }

            // 5. Bottom live numeric readout (highlights hovered/dragged ring)
            const juce::String innerText = juce::String (juce::roundToInt (innerNorm * 100.0f)) + "%";
            const juce::String outerText = juce::String (juce::roundToInt (outerNorm * 100.0f)) + "%";

            g.setFont (juce::Font (juce::FontOptions (10.6f, (innerLit || outerLit) ? juce::Font::bold : juce::Font::plain)));
            if (activeZone == Zone::Inner || (activeZone == Zone::None && hoverZone == Zone::Inner))
            {
                g.setColour (innerAccent.brighter (0.25f));
                g.drawText (innerName + " " + innerText, valRect, juce::Justification::centred, false);
            }
            else if (activeZone == Zone::Outer || (activeZone == Zone::None && hoverZone == Zone::Outer))
            {
                g.setColour (outerAccent.brighter (0.25f));
                g.drawText (outerName + " " + outerText, valRect, juce::Justification::centred, false);
            }
            else
            {
                g.setColour (Palette::textPrimary);
                g.drawText (innerText + " / " + outerText, valRect, juce::Justification::centred, false);
            }
        }

    private:
        enum class Zone { None, Inner, Outer };

        juce::Rectangle<float> getDialArea() const noexcept
        {
            auto r = getLocalBounds().toFloat();
            r.removeFromTop (15.0f);
            r.removeFromBottom (16.0f);
            const float diam = std::min ({ r.getWidth(), r.getHeight(), 74.0f });
            return r.withSizeKeepingCentre (diam, diam);
        }

        Zone hitTestZone (juce::Point<float> pos) const noexcept
        {
            const auto dial = getDialArea();
            const float dist = pos.getDistanceFrom (dial.getCentre());
            const float outerR = dial.getWidth() * 0.5f;
            if (dist > outerR + 4.0f)
                return Zone::None;
            if (dist <= outerR * 0.57f)
                return Zone::Inner;
            return Zone::Outer;
        }

        juce::String innerName;
        juce::String outerName;
        juce::Colour innerAccent;
        juce::Colour outerAccent;

        juce::RangedAudioParameter* innerParam = nullptr;
        juce::RangedAudioParameter* outerParam = nullptr;
        std::unique_ptr<juce::ParameterAttachment> innerAtt;
        std::unique_ptr<juce::ParameterAttachment> outerAtt;

        float innerNorm = 0.25f;
        float outerNorm = 1.0f;
        float innerDefault = 0.25f;
        float outerDefault = 1.0f;

        Zone hoverZone  = Zone::None;
        Zone activeZone = Zone::None;
        float dragStartY = 0.0f;
        float dragStartX = 0.0f;
        float dragStartNorm = 0.0f;
    };

    /** Vector-drawn Padlock toggle button (closed = locked / amber, open = unlocked / muted). */
    class PadlockButton : public juce::Button
    {
    public:
        explicit PadlockButton (juce::Colour lockedColour = Palette::accentBody)
            : juce::Button ("OutputLock"), accent (lockedColour)
        {
            setClickingTogglesState (true);
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
        }

        void paintButton (juce::Graphics& g, bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override
        {
            const auto bounds = getLocalBounds().toFloat().reduced (0.5f);
            const bool locked = getToggleState();

            auto bg = locked ? accent.withAlpha (0.18f) : Palette::controlBg;
            if (shouldDrawButtonAsDown)
                bg = bg.darker (0.15f);
            else if (shouldDrawButtonAsHighlighted)
                bg = bg.brighter (0.12f);

            g.setColour (bg);
            g.fillRoundedRectangle (bounds, 4.0f);

            g.setColour (locked ? accent.withAlpha (0.72f) : Palette::cardBorder.brighter (0.12f));
            g.drawRoundedRectangle (bounds, 4.0f, 1.0f);

            // Crisp vector padlock centered inside button
            const auto cx = bounds.getCentreX();
            const auto cy = bounds.getCentreY();
            const auto iconCol = locked ? accent.brighter (0.18f) : Palette::textSecondary;

            const float bodyW = 8.4f;
            const float bodyH = 6.2f;
            const float bodyX = cx - bodyW * 0.5f;
            const float bodyY = cy - 0.5f;

            // Shackle (closed when locked, lifted/open on right when unlocked)
            const float shR = 2.8f;
            const float shTopY = bodyY - 3.6f;
            juce::Path shackle;
            if (locked)
            {
                shackle.startNewSubPath (cx - shR, bodyY + 0.5f);
                shackle.lineTo (cx - shR, shTopY + shR);
                shackle.addCentredArc (cx, shTopY + shR, shR, shR, 0.0f,
                                       -juce::MathConstants<float>::halfPi,
                                        juce::MathConstants<float>::halfPi, false);
                shackle.lineTo (cx + shR, bodyY + 0.5f);
            }
            else
            {
                shackle.startNewSubPath (cx - shR, bodyY + 0.5f);
                shackle.lineTo (cx - shR, shTopY + shR - 1.2f);
                shackle.addCentredArc (cx, shTopY + shR - 1.2f, shR, shR, 0.0f,
                                       -juce::MathConstants<float>::halfPi,
                                        juce::MathConstants<float>::halfPi * 0.65f, false);
            }
            g.setColour (iconCol);
            g.strokePath (shackle, juce::PathStrokeType (1.45f, juce::PathStrokeType::curved,
                                                         juce::PathStrokeType::rounded));

            // Padlock body
            g.fillRoundedRectangle (bodyX, bodyY, bodyW, bodyH, 1.5f);

            // Tiny keyhole cutout
            g.setColour (Palette::bgDark);
            g.fillEllipse (cx - 1.0f, bodyY + 2.0f, 2.0f, 2.0f);
        }

    private:
        juce::Colour accent;
    };
}
