#include "PrismEditor.h"
#include "PrismLog.h"
#include <cmath>

namespace
{
    constexpr int winW = 720;
    constexpr int winH = 720;

    //--------------------------------------------------------------------------
    // 常驻的大「强度」旋钮
    //--------------------------------------------------------------------------
    constexpr int mixKnobSize = 160;
    constexpr int mixKnobX = (winW - mixKnobSize) / 2;
    constexpr int mixKnobY = 352;

    //--------------------------------------------------------------------------
    // 底部常驻的 4 个参数旋钮
    //--------------------------------------------------------------------------
    constexpr int drawerKnobSize = 52;
    constexpr int drawerKnobPitch = 140;
    constexpr int drawerKnobTop = 588;

    //--------------------------------------------------------------------------
    // 棱镜几何（背景绘制与光路共用）
    //--------------------------------------------------------------------------
    constexpr float apexX = 360.0f;
    constexpr float apexY = 150.0f;
    constexpr float baseY = 320.0f;
    constexpr float halfBase = 88.0f;

    // 圣诞树顶星（设计坐标）；点击判定半径比视觉半径大一圈，好点中
    constexpr float starCentreX = apexX;
    constexpr float starCentreY = apexY - 17.0f;
    constexpr float starHitRadius = 27.0f;

    // 星星点击动画总时长：星屑 + 旋转 + 问候语淡出都在这段时间内
    constexpr float starAnimDuration = 2.8f;

    // 三角形左右斜边在给定高度上的 x（y 在 apexY..baseY 之间）
    float prismEdgeX (float y, bool leftSide)
    {
        const float t = juce::jlimit (0.0f, 1.0f, (y - apexY) / (baseY - apexY));
        return leftSide ? apexX - t * halfBase : apexX + t * halfBase;
    }

    // 五角星：外接圆半径 outerR、内接圆半径 innerR，尖端朝上
    void addStar (juce::Path& star, float cx, float cy, float outerR, float innerR)
    {
        for (int i = 0; i < 10; ++i)
        {
            const float angle = -juce::MathConstants<float>::pi * 0.5f
                                  + (float) i * juce::MathConstants<float>::pi / 5.0f;
            const float radius = (i % 2 == 0) ? outerR : innerR;
            const float x = cx + std::cos (angle) * radius;
            const float y = cy + std::sin (angle) * radius;

            if (i == 0)
                star.startNewSubPath (x, y);
            else
                star.lineTo (x, y);
        }

        star.closeSubPath();
    }

    // 四角星屑：尖角 / 凹陷交替的 8 个点，适合做一闪一闪的粒子
    void addSparkle (juce::Path& sparkle, float cx, float cy, float radius, float rotation)
    {
        for (int i = 0; i < 8; ++i)
        {
            const float angle = rotation + (float) i * juce::MathConstants<float>::pi * 0.25f;
            const float r = (i % 2 == 0) ? radius : radius * 0.28f;
            const float x = cx + std::cos (angle) * r;
            const float y = cy + std::sin (angle) * r;

            if (i == 0)
                sparkle.startNewSubPath (x, y);
            else
                sparkle.lineTo (x, y);
        }

        sparkle.closeSubPath();
    }

    float easeOutCubic (float u)
    {
        u = juce::jlimit (0.0f, 1.0f, u);
        const float inv = 1.0f - u;
        return 1.0f - inv * inv * inv;
    }
}

//==============================================================================
PrismEditor::PrismEditor (PrismProcessor& processorToUse)
    : AudioProcessorEditor (&processorToUse),
      processor (processorToUse)
{
    setLookAndFeel (&lookAndFeel);
    lookAndFeel.setChristmas (christmasSkin);
    const auto& sk = prism::skin::get (christmasSkin);

    PrismLog ("--- editor ctor begin, intensity=" + juce::String (rawParam (PrismProcessor::pIntensity, -1.0f), 4) + " ---");

    addAndMakeVisible (canvas);

    // 默认尺寸；保持 1:1，可自由缩放
    setResizable (true, true);
    setResizeLimits (480, 480, 1200, 1200);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio (1.0);

    setSize (680, 680);

    //--------------------------------------------------------------------------
    // 常驻：大「强度」旋钮
    //--------------------------------------------------------------------------
    mixSlider.setLookAndFeel (&lookAndFeel);
    mixSlider.setColour (juce::Slider::rotarySliderFillColourId, sk.accent);
    mixSlider.setColour (juce::Slider::rotarySliderOutlineColourId, sk.knobTrack);
    mixSlider.setColour (juce::Slider::thumbColourId, sk.knobPointer);
    mixSlider.setTooltip (juce::String::fromUTF8 ("色散强度：串联的全通级数（0–50）。越大相位被抹得越开。双击复位。"));
    canvas.addAndMakeVisible (mixSlider);

    if (auto* param = processor.parameters.getParameter (PrismProcessor::pIntensity))
    {
        mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>
                            (processor.parameters, PrismProcessor::pIntensity, mixSlider);

        if (auto* floatParam = dynamic_cast<juce::AudioParameterFloat*> (param))
        {
            juce::AudioProcessorParameter* base = floatParam;
            mixSlider.setDoubleClickReturnValue (true, floatParam->convertFrom0to1 (base->getDefaultValue()));
        }
    }

    mixValueLabel.setJustificationType (juce::Justification::centred);
    mixValueLabel.setFont (prismFont (34.0f, juce::Font::bold));
    mixValueLabel.setColour (juce::Label::textColourId, sk.valueText);
    canvas.addAndMakeVisible (mixValueLabel);

    mixStateLabel.setJustificationType (juce::Justification::centredLeft);
    mixStateLabel.setFont (prismFont (16.0f));
    mixStateLabel.setColour (juce::Label::textColourId, sk.text);
    canvas.addAndMakeVisible (mixStateLabel);

    //--------------------------------------------------------------------------
    // 底部 4 个参数旋钮（常驻，不做抽屉）
    //--------------------------------------------------------------------------
    const std::pair<const char*, juce::String> paramDefs[] = {
        { PrismProcessor::pFrequency, juce::String::fromUTF8 ("频率")     },
        { PrismProcessor::pQ,         juce::String::fromUTF8 ("Q")        },
        { PrismProcessor::pMix,       juce::String::fromUTF8 ("混音")     },
        { PrismProcessor::pOutputDb,  juce::String::fromUTF8 ("输出增益") }
    };

    for (const auto& def : paramDefs)
        drawerKnobs.push_back (createKnob (def.first, def.second, def.second));

    //--------------------------------------------------------------------------
    // 关于（右上角）
    //--------------------------------------------------------------------------
    aboutButton.setButtonText (juce::String::fromUTF8 ("关于"));
    aboutButton.setComponentID ("prismAboutButton");
    aboutButton.setLookAndFeel (&lookAndFeel);
    aboutButton.onClick = [this]
    {
        if (aboutOverlay == nullptr)
            return;

        const bool show = ! aboutOverlay->isVisible();
        aboutOverlay->setVisible (show);

        PrismLog ("--- about click: visible=" + juce::String ((int) show) + " ---");

        if (show)
        {
            aboutOverlay->toFront (false);
            aboutOverlay->updateSpectrum();
            aboutOverlay->repaint();
        }
    };
    canvas.addAndMakeVisible (aboutButton);

    //--------------------------------------------------------------------------
    // 光效开关（右上角）：关闭时射线收回棱镜，再打开时反向展开
    //--------------------------------------------------------------------------
    visualButton.setButtonText (juce::String::fromUTF8 ("总开关"));
    visualButton.setLookAndFeel (&lookAndFeel);
    visualButton.setClickingTogglesState (true);
    canvas.addAndMakeVisible (visualButton);

    // 绑定到「效果」参数：按钮状态与宿主自动化双向同步
    effectAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>
                           (processor.parameters, PrismProcessor::pEffect, visualButton);

    //--------------------------------------------------------------------------
    // 频率视图（右上角）：另开一个窗口，看群延迟分布
    //--------------------------------------------------------------------------
    freqButton.setButtonText (juce::String::fromUTF8 ("频率视图"));
    freqButton.setComponentID ("prismFreqViewButton");
    freqButton.setLookAndFeel (&lookAndFeel);
    freqButton.setTooltip (juce::String::fromUTF8 ("另开一个窗口：看哪些频率被拖慢、拖慢了多少毫秒"));
    freqButton.onClick = [this] { toggleFrequencyView(); };
    canvas.addAndMakeVisible (freqButton);

    //--------------------------------------------------------------------------
    // 关于面板最后添加，保证盖在其它控件上面
    // 圣诞皮肤开关放在面板内部（不占顶栏）
    //--------------------------------------------------------------------------
    aboutOverlay = std::make_unique<AboutOverlay> (processor, christmasSkin);
    aboutOverlay->onSkinToggle = [this] { setChristmasSkin (! christmasSkin); };
    canvas.addAndMakeVisible (*aboutOverlay);
    aboutOverlay->setBounds (60, 88, 600, 474);
    aboutOverlay->setVisible (juce::SystemStats::getEnvironmentVariable ("PRISM_ABOUT", "0") == "1");

    // 调试用：PRISM_BYPASS=1 启动即旁通（截图用）
    if (juce::SystemStats::getEnvironmentVariable ("PRISM_BYPASS", "0") == "1")
        if (auto* prm = processor.parameters.getParameter (PrismProcessor::pEffect))
            prm->setValueNotifyingHost (0.0f);

    // 调试用：PRISM_FREQVIEW=1 启动即打开频率视图（截图用）
    if (juce::SystemStats::getEnvironmentVariable ("PRISM_FREQVIEW", "0") == "1")
        toggleFrequencyView();

    applySkinColours();
    refreshValues();

    lastStateEditMs = juce::Time::getMillisecondCounter();
    stateAlpha = 1.0f;

    // 关键：resized() 在构造早期被 setSize 触发过一次，那时旋钮/面板还不存在。
    // 这里再显式布局一次，保证不依赖宿主之后是否再 resize。
    resized();

    PrismLog ("--- editor ctor end, intensity=" + juce::String (rawParam (PrismProcessor::pIntensity, -1.0f), 4) + " ---");

    startTimerHz (30);
}

PrismEditor::~PrismEditor()
{
    PrismLog ("--- editor dtor ---");

    stopTimer();

    // 频率视图是独立顶层窗口，必须比编辑器先死（它持有 processor 引用）
    frequencyWindow.reset();

    setLookAndFeel (nullptr);
}

//==============================================================================
void PrismEditor::toggleFrequencyView()
{
    // 第一次点：建窗口并显示；之后再点就是显示/隐藏的切换
    if (frequencyWindow == nullptr)
    {
        frequencyWindow = std::make_unique<FrequencyViewWindow> (processor, christmasSkin);

        // 挂到宿主插件窗口上：跟着它显示/隐藏，但不会盖住宿主的对话框
        frequencyWindow->setHostWindow (*this);

        frequencyWindow->toFront (true);

        PrismLog ("--- frequency view opened ---");
        return;
    }

    const bool show = ! frequencyWindow->isVisible();
    frequencyWindow->setVisible (show);

    if (show)
    {
        frequencyWindow->toFront (true);
        frequencyWindow->view().repaint();
    }

    PrismLog ("--- frequency view visible=" + juce::String ((int) show) + " ---");
}

//==============================================================================
std::unique_ptr<PrismEditor::Knob> PrismEditor::createKnob (const juce::String& paramId, const juce::String& label, const juce::String& tip)
{
    auto knob = std::make_unique<Knob>();
    knob->paramId = paramId;
    auto& slider = knob->slider;
    const auto& sk = prism::skin::get (christmasSkin);
    slider.setLookAndFeel (&lookAndFeel);
    slider.setColour (juce::Slider::rotarySliderFillColourId, sk.accent);
    slider.setColour (juce::Slider::rotarySliderOutlineColourId, sk.knobTrack);
    slider.setColour (juce::Slider::thumbColourId, sk.knobPointer);
    slider.setTooltip (tip);
    canvas.addAndMakeVisible (slider);

    knob->nameLabel.setText (label, juce::dontSendNotification);
    knob->nameLabel.setJustificationType (juce::Justification::centred);
    knob->nameLabel.setFont (prismFont (16.0f));
    knob->nameLabel.setColour (juce::Label::textColourId, sk.text);
    canvas.addAndMakeVisible (knob->nameLabel);

    knob->valueLabel.setJustificationType (juce::Justification::centred);
    knob->valueLabel.setFont (prismFont (15.0f));
    knob->valueLabel.setColour (juce::Label::textColourId, sk.dimText);
    canvas.addAndMakeVisible (knob->valueLabel);

    if (auto* param = processor.parameters.getParameter (paramId))
    {
        knob->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>
                               (processor.parameters, paramId, slider);

        if (auto* floatParam = dynamic_cast<juce::AudioParameterFloat*> (param))
        {
            juce::AudioProcessorParameter* base = floatParam;
            slider.setDoubleClickReturnValue (true, floatParam->convertFrom0to1 (base->getDefaultValue()));
        }
    }

    return knob;
}

//==============================================================================
juce::String PrismEditor::formatValue (const juce::String& id, float value) const
{
    if (id == PrismProcessor::pFrequency)
    {
        if (value >= 1000.0f)
            return juce::String (value / 1000.0f, 2) + " kHz";

        return juce::String (juce::roundToInt (value)) + " Hz";
    }

    if (id == PrismProcessor::pQ)         return juce::String (value, 2);
    if (id == PrismProcessor::pIntensity) return juce::String (juce::roundToInt (value * 100.0f)) + " %";

    if (id == PrismProcessor::pMix)
    {
        if (value <= 0.0001f)
            return juce::String::fromUTF8 ("干声");

        return juce::String (juce::roundToInt (value * 100.0f)) + " %";
    }

    if (id == PrismProcessor::pOutputDb) return juce::String (value, 1) + " dB";

    return juce::String (value, 2);
}

//==============================================================================
float PrismEditor::rawParam (const char* id, float fallback) const
{
    if (auto* v = processor.parameters.getRawParameterValue (id))
        return v->load();

    return fallback;
}

//==============================================================================
void PrismEditor::refreshValues()
{
    for (const auto& k : drawerKnobs)
    {
        if (auto* p = dynamic_cast<juce::AudioParameterFloat*> (processor.parameters.getParameter (k->paramId)))
            k->valueLabel.setText (formatValue (k->paramId, p->get()), juce::dontSendNotification);
    }

    const float intensity = rawParam (PrismProcessor::pIntensity, 0.35f);

    mixValueLabel.setText (juce::String (juce::roundToInt (intensity * 100.0f)) + " %",
                           juce::dontSendNotification);
}

//==============================================================================
void PrismEditor::resized()
{
    // 画布永远按 720×720 排版，再整体缩放到窗口大小
    const float scale = (float) getWidth() / (float) winW;

    canvas.setBounds (0, 0, winW, winH);
    canvas.setTransform (juce::AffineTransform::scale (scale));

    // 常驻：强度主旋钮
    mixSlider.setBounds (mixKnobX, mixKnobY, mixKnobSize, mixKnobSize);
    mixValueLabel.setBounds (mixKnobX - 40, mixKnobY + mixKnobSize + 8, mixKnobSize + 80, 34);
    mixStateLabel.setBounds (24, 74, 320, 24);

    // 顶栏：三个按钮，右对齐（频率视图 / 总开关 / 关于）；圣诞皮肤开关在关于面板里
    constexpr int topButtonW = 76;
    constexpr int topButtonGap = 8;

    aboutButton.setBounds  (winW - 16 - topButtonW, 16, topButtonW, 28);
    visualButton.setBounds (winW - 16 - topButtonW * 2 - topButtonGap, 16, topButtonW, 28);
    freqButton.setBounds   (winW - 16 - topButtonW * 3 - topButtonGap * 2, 16, topButtonW, 28);

    // 底部 4 个参数旋钮：一行居中
    const int count = (int) drawerKnobs.size();
    const int totalW = (count - 1) * drawerKnobPitch + drawerKnobSize;
    const int firstX = (winW - totalW) / 2;

    for (int i = 0; i < count; ++i)
    {
        const int x = firstX + i * drawerKnobPitch;

        drawerKnobs[(size_t) i]->nameLabel.setBounds (x - 40, drawerKnobTop, drawerKnobSize + 80, 22);
        drawerKnobs[(size_t) i]->slider.setBounds (x, drawerKnobTop + 20, drawerKnobSize, drawerKnobSize);
        drawerKnobs[(size_t) i]->valueLabel.setBounds (x - 40, drawerKnobTop + 80, drawerKnobSize + 80, 22);
    }
}

//==============================================================================
void PrismEditor::visibilityChanged()
{
    // 宿主把插件窗口藏起来 / 切到别的插件时，别让频率视图还孤零零挂在桌面上
    if (frequencyWindow != nullptr && ! isVisible())
        frequencyWindow->setVisible (false);
}

//==============================================================================
void PrismEditor::timerCallback()
{
    refreshValues();

    const juce::uint32 nowMs = juce::Time::getMillisecondCounter();

    // 顶星点击动画（旋转 / 弹跳 / 星屑 / 问候语）：只在动画进行时重绘
    updateStarAnimation (nowMs);

    // 动态飘雪：圣诞皮肤 + 界面正在显示时，30Hz 推进；隐藏 / 原版皮肤时暂停
    if (christmasSkin && isShowing())
    {
        if (lastSnowTickMs == 0)
            lastSnowTickMs = nowMs;

        const float dt = juce::jlimit (0.0f, 0.10f, (float) (nowMs - lastSnowTickMs) / 1000.0f);
        lastSnowTickMs = nowMs;
        snowTime += dt;

        if (snowTime > 3600.0f)
            snowTime -= 3600.0f;

        canvas.repaint();
    }
    else
    {
        lastSnowTickMs = nowMs;
    }

    // 关于面板开着的时候刷频谱
    if (aboutOverlay != nullptr && aboutOverlay->isVisible())
    {
        aboutOverlay->updateSpectrum();
        aboutOverlay->repaint();
    }

    const float intensity = rawParam (PrismProcessor::pIntensity, 0.35f);

    // 音频电平（快起慢落已在音频线程做过，这里再做一次显示平滑）
    const float meter = juce::jlimit (0.0f, 1.0f, processor.meterLevel.load (std::memory_order_relaxed));
    meterSmoothed += (meter - meterSmoothed) * 0.35f;

    // 光效开关的缓动：目标是「效果」参数（旁通时收回射线），指数逼近 = 非线性
    visualTarget = processor.isEffectOn() ? 1.0f : 0.0f;

    if (std::abs (visualAmount - visualTarget) > 0.0015f)
    {
        const float rate = visualTarget > visualAmount ? 0.14f : 0.09f;
        visualAmount += (visualTarget - visualAmount) * rate;

        if (std::abs (visualAmount - visualTarget) <= 0.0015f)
            visualAmount = visualTarget;

        canvas.repaint();
    }

    if (std::abs (meterSmoothed - lastMeter) > 0.004f)
    {
        lastMeter = meterSmoothed;
        canvas.repaint();
    }

    // 画面跟着参数走（强度变化直接影响光谱张角，必须重绘）
    if (std::abs (intensity - lastMaster) > 0.001f)
    {
        lastMaster = intensity;
        lastStateEditMs = nowMs;
        canvas.repaint();
    }
    else if (nowMs - lastStateEditMs < 2400)
    {
        canvas.repaint();      // 状态文字淡出期间也刷
    }

    // 状态文字淡入淡出：刚调过 1.2 秒内显示，之后淡掉
    {
        const float elapsed = (float) (nowMs - lastStateEditMs) / 1000.0f;
        const float targetAlpha = elapsed < 1.2f ? 1.0f : 0.0f;

        if (std::abs (stateAlpha - targetAlpha) > 0.002f)
        {
            stateAlpha += (targetAlpha - stateAlpha) * 0.28f;

            if (stateAlpha < 0.01f) stateAlpha = 0.0f;
            if (stateAlpha > 0.99f) stateAlpha = 1.0f;

            mixStateLabel.setAlpha (stateAlpha);
        }
    }

    const int stages = juce::roundToInt (intensity * 50.0f);

    const juce::String state = stages == 0 ? juce::String::fromUTF8 ("旁通")
                                : (stages <= 12 ? juce::String::fromUTF8 ("轻微")
                                : (stages <= 30 ? juce::String::fromUTF8 ("明显")
                                                : juce::String::fromUTF8 ("彻底散开")));

    mixStateLabel.setText (juce::String::fromUTF8 ("色散度 · ") + state
                               + "  " + juce::String (stages) + juce::String::fromUTF8 (" 级"),
                           juce::dontSendNotification);
}

//==============================================================================
// 背景：程序化棱镜光谱
//
//   强度  → 光谱扇的张角（色散强弱）
//   频率  → 光束在棱镜上的入射高度 + 扇面倾角
//   Q     → 光束的粗细与亮度（越小越“捏”越锐）
//   混音  → 光谱整体浓度
//   输出  → 环境光亮度
//==============================================================================
void PrismEditor::drawBackground (juce::Graphics& g)
{
    const auto& sk = prism::skin::get (christmasSkin);

    const float intensity = juce::jlimit (0.0f, 1.0f, rawParam (PrismProcessor::pIntensity, 0.35f));
    const float freq      = juce::jmax (20.0f, rawParam (PrismProcessor::pFrequency, 1200.0f));
    const float qValue    = juce::jlimit (0.02f, 1.0f, rawParam (PrismProcessor::pQ, 0.5f));
    const float mixValue  = juce::jlimit (0.0f, 1.0f, rawParam (PrismProcessor::pMix, 1.0f));
    const float outDb     = juce::jlimit (-24.0f, 24.0f, rawParam (PrismProcessor::pOutputDb, 0.0f));

    const float freqNorm = juce::jlimit (0.0f, 1.0f,
                                         std::log (freq / 20.0f) / std::log (1000.0f));

    // 音频能量（电平一般到不了 1，放大一点再用）
    const float energy = juce::jlimit (0.0f, 1.0f, meterSmoothed * 1.5f);
    const float vis    = juce::jlimit (0.0f, 1.0f, visualAmount);
    const float qNorm = juce::jlimit (0.0f, 1.0f, (qValue - 0.02f) / 0.98f);

    //--------------------------------------------------------------------------
    // 底色
    //--------------------------------------------------------------------------
    g.setGradientFill (juce::ColourGradient (sk.bgTop, 0.0f, 0.0f,
                                             sk.bgBottom, 0.0f, (float) winH, false));
    g.fillRect (0, 0, winW, winH);

    //--------------------------------------------------------------------------
    // 圣诞夜：动态飘雪 + 棱镜背后的暖金光晕（都在光束和控件之下）
    //   每片雪花的位置/速度/摆动相位由固定种子生成，绘制时只按 snowTime 推进：
    //   下落 + 左右摇摆 + 环绕循环；界面不可见时不推进、不重绘
    //--------------------------------------------------------------------------
    if (christmasSkin)
    {
        const float t = snowTime;
        const float fallRange = (float) winH + 48.0f;
        juce::Random rng (0xC0FFEE);
        const juce::Colour snow (0xFFFFF0D0);
        const float twoPi = juce::MathConstants<float>::twoPi;

        // 远处虚化的大雪团：又小又慢、左右漂移，制造景深
        for (int i = 0; i < 9; ++i)
        {
            const float baseX = rng.nextFloat() * (float) winW;
            const float baseY = rng.nextFloat() * fallRange;
            const float speed = 8.0f + rng.nextFloat() * 10.0f;
            const float r = 4.0f + rng.nextFloat() * 5.0f;
            const float alpha = 0.035f + rng.nextFloat() * 0.035f;
            const float swayAmp = 6.0f + rng.nextFloat() * 10.0f;
            const float swayFreq = 0.20f + rng.nextFloat() * 0.25f;
            const float phase = rng.nextFloat() * twoPi;

            const float y = std::fmod (baseY + t * speed, fallRange) - 24.0f;
            const float x = baseX + std::sin (t * swayFreq + phase) * swayAmp;

            g.setColour (snow.withAlpha (alpha));
            g.fillEllipse (x - r, y - r, r * 2.0f, r * 2.0f);
        }

        // 小雪花：大小、下落速度、透明度、摆动频率都错开
        for (int i = 0; i < 112; ++i)
        {
            const float baseX = rng.nextFloat() * (float) winW;
            const float baseY = rng.nextFloat() * fallRange;
            const float speed = 16.0f + rng.nextFloat() * 38.0f;
            const float size = 0.8f + rng.nextFloat() * 2.2f;
            const float alpha = 0.10f + rng.nextFloat() * 0.32f;
            const float swayAmp = 4.0f + rng.nextFloat() * 14.0f;
            const float swayFreq = 0.35f + rng.nextFloat() * 0.65f;
            const float phase = rng.nextFloat() * twoPi;

            const float y = std::fmod (baseY + t * speed, fallRange) - 24.0f;
            const float x = baseX + std::sin (t * swayFreq + phase) * swayAmp;

            g.setColour (snow.withAlpha (alpha));
            g.fillEllipse (x - size, y - size, size * 2.0f, size * 2.0f);
        }

        // 近景六角雪晶：慢速下落 + 缓慢自转，给画面一点细节
        for (int i = 0; i < 6; ++i)
        {
            const float baseX = 70.0f + rng.nextFloat() * (float) (winW - 140);
            const float baseY = rng.nextFloat() * fallRange;
            const float speed = 9.0f + rng.nextFloat() * 10.0f;
            const float radius = 7.0f + rng.nextFloat() * 5.0f;
            const float alpha = 0.10f + rng.nextFloat() * 0.08f;
            const float swayAmp = 8.0f + rng.nextFloat() * 12.0f;
            const float swayFreq = 0.16f + rng.nextFloat() * 0.20f;
            const float phase = rng.nextFloat() * twoPi;
            const float spin = (rng.nextFloat() - 0.5f) * 0.6f;
            const float tilt = rng.nextFloat() * juce::MathConstants<float>::pi;

            const float y = std::fmod (baseY + t * speed, fallRange) - 24.0f;
            const float x = baseX + std::sin (t * swayFreq + phase) * swayAmp;
            const juce::Point<float> centre (x, y);
            const float rotation = tilt + t * spin;

            g.setColour (snow.withAlpha (alpha));

            for (int arm = 0; arm < 6; ++arm)
            {
                const float angle = rotation + (float) arm * juce::MathConstants<float>::pi / 3.0f;
                const juce::Point<float> dir (std::cos (angle), std::sin (angle));

                g.drawLine ({ centre, centre + dir * radius }, 1.0f);

                // 每条主臂在 62% 处生出一对小分叉
                const auto branchBase = centre + dir * (radius * 0.62f);
                const float branchLen = radius * 0.30f;

                for (int side = -1; side <= 1; side += 2)
                {
                    const float branchAngle = angle + (float) side * juce::MathConstants<float>::pi * 0.28f;
                    const juce::Point<float> branchDir (std::cos (branchAngle), std::sin (branchAngle));

                    g.drawLine ({ branchBase, branchBase + branchDir * branchLen }, 0.9f);
                }
            }

            g.fillEllipse (x - radius * 0.16f, y - radius * 0.16f, radius * 0.32f, radius * 0.32f);
        }

        // 树后的暖金光晕
        const juce::Point<float> glowCentre (apexX, 238.0f);
        const float glowRadius = 250.0f;
        juce::ColourGradient glow (sk.treeGlow.withAlpha (0.16f), glowCentre,
                                   sk.treeGlow.withAlpha (0.0f), glowCentre.translated (glowRadius, 0.0f), true);
        g.setGradientFill (glow);
        g.fillEllipse (glowCentre.x - glowRadius, glowCentre.y - glowRadius,
                       glowRadius * 2.0f, glowRadius * 2.0f);
    }

    //--------------------------------------------------------------------------
    // 光路几何：入射点 / 出射点严格落在两条斜边上
    //--------------------------------------------------------------------------
    // 低频打在棱镜下部、高频打在上部（和频谱图一致：低在下）
    const float entryY = juce::jmap (freqNorm, 282.0f, 236.0f);
    const float exitY  = entryY + 20.0f;

    const juce::Point<float> entryPoint (prismEdgeX (entryY, true),  entryY);
    const juce::Point<float> exitPoint  (prismEdgeX (exitY,  false), exitY);

    // 射线必须正好从棱镜表面出发。往里挪会在玻璃内部露出一截（0% 强度时特别明显）。
    const juce::Point<float> rayOrigin (exitPoint.x, exitPoint.y);

    // 背景不再画大范围环境光：之前那层 200px 半径的柔光在 100% 强度时
    // 会糊成一团白，而且线性渐变的终点会留下一圈看得见的边界。
    // 现在只靠光束自身的光晕 + 入射点的小光斑，画面干净很多。

    //--------------------------------------------------------------------------
    // 出射光谱扇
    //--------------------------------------------------------------------------
    const float spread = (juce::jmap (intensity, 0.0f, 0.40f) + energy * 0.05f) * vis;
    const float tilt   = juce::jmap (freqNorm, 0.12f, -0.06f);
    const int   numRays = 28;
    const float rayLength = 800.0f * (0.15f + 0.85f * vis);

    const float rayWidth = juce::jmap (qNorm, 1.4f, 3.6f);        // Q 越大越发散
    const float rayBoost = juce::jmap (qNorm, 1.0f, 0.55f);       // Q 越大越柔
    const float mixAmount = juce::jmap (mixValue, 0.20f, 1.0f) * (0.80f + 0.55f * energy) * vis;

    // 先铺一层整体扇形的柔光（一个路径，不会像逐条描边那样在起点叠成胶囊），
    // 再把细射线画在上面。
    {
        const float a0 = tilt - spread;
        const float a1 = tilt + spread;

        const juce::Point<float> endA (exitPoint.x + std::cos (a0) * rayLength,
                                       exitPoint.y + std::sin (a0) * rayLength);
        const juce::Point<float> endB (exitPoint.x + std::cos (a1) * rayLength,
                                       exitPoint.y + std::sin (a1) * rayLength);

        juce::Path wedge;
        wedge.startNewSubPath (exitPoint);
        wedge.lineTo (endA);
        wedge.lineTo (endB);
        wedge.closeSubPath();

        juce::ColourGradient fanGlow (sk.fanGlow.withAlpha (0.10f * mixAmount),
                                      exitPoint,
                                      sk.fanGlow.withAlpha (0.02f * mixAmount),
                                      exitPoint.translated (rayLength * 0.75f, 0.0f), false);
        g.setGradientFill (fanGlow);
        g.fillPath (wedge);
    }

    for (int i = 0; i < numRays; ++i)
    {
        const float t = (float) i / (float) (numRays - 1);
        // 原版：紫 → 红；圣诞版：松绿 → 琥珀金 → 蔓越莓红
        const float hue = sk.rayHueStart - (sk.rayHueStart - sk.rayHueEnd) * t;
        const auto colour = juce::Colour::fromHSV (hue, sk.raySaturation, 1.0f, 1.0f);

        const float angle = tilt + (t - 0.5f) * 2.0f * spread;
        const juce::Point<float> end (exitPoint.x + std::cos (angle) * rayLength,
                                      exitPoint.y + std::sin (angle) * rayLength);

        // 扇面边缘更淡，避免两条硬直线边界
        const float envelope = 0.30f + 0.70f * std::sin (juce::MathConstants<float>::pi * t);

        juce::Path ray;
        ray.startNewSubPath (rayOrigin);
        ray.lineTo (end);

        const juce::PathStrokeType thin (rayWidth,
                                         juce::PathStrokeType::curved,
                                         juce::PathStrokeType::rounded);

        g.setColour (colour.withAlpha ((0.26f + 0.20f * intensity) * mixAmount * rayBoost * envelope));
        g.strokePath (ray, thin);
    }
    // 出射点的柔光：弥合 28 条射线汇聚处的硬点
    {
        const float r = 26.0f + 46.0f * energy;
        juce::ColourGradient exitGlow (sk.exitGlow.withAlpha ((0.10f + 0.14f * energy) * vis), exitPoint,
                                       sk.exitGlow.withAlpha (0.0f), exitPoint.translated (r, 0.0f), true);
        g.setGradientFill (exitGlow);
        g.fillEllipse (exitPoint.x - r, exitPoint.y - r, r * 2.0f, r * 2.0f);
    }

    //--------------------------------------------------------------------------
    // 棱镜本体
    //--------------------------------------------------------------------------
    juce::Path prism;
    prism.addTriangle (apexX, apexY, apexX - halfBase, baseY, apexX + halfBase, baseY);

    {
        juce::ColourGradient glass (sk.glassTop, apexX, apexY,
                                    sk.glassBottom, apexX, baseY, false);
        g.setGradientFill (glass);
        g.fillPath (prism);
    }

    g.setColour (sk.prismOutline.withAlpha (0.45f + 0.45f * energy));
    g.strokePath (prism, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    //--------------------------------------------------------------------------
    // 入射白光 → 棱镜内折射段
    //--------------------------------------------------------------------------
    {
        // 光束：等宽（不做渐尖，不然像漏斗），垂直渐变截面保证上下无硬边。
        // 末端停在离棱镜表面 16px 处，由入射光斑盖住断口 —— 既没有硬切也不变漏斗。
        const float beamHalf = (6.0f + 15.0f * energy) * vis;

        // 芯层和光晕层错开结束：芯层提前 44px、光晕层提前 14px，
        // 两级硬边错位后看起来就是一段渐隐，配合入射光斑完全看不出断口。
        const float glowEnd = entryPoint.x + 2.0f;
        const float coreEnd = entryPoint.x + 2.0f;

        if (glowEnd > 0.0f)
        {
            juce::ColourGradient grad (sk.beam.withAlpha (0.0f), 0.0f, entryY - beamHalf,
                                       sk.beam.withAlpha (0.0f), 0.0f, entryY + beamHalf, false);
            grad.addColour (0.5, sk.beam.withAlpha ((0.07f + 0.10f * energy) * vis));
            g.setGradientFill (grad);
            g.fillRect (juce::Rectangle<float> (0.0f, entryY - beamHalf, glowEnd, beamHalf * 2.0f));
        }

        if (coreEnd > 0.0f)
        {
            const float coreHalf = beamHalf * 0.26f;
            juce::ColourGradient core (sk.beam.withAlpha (0.0f), 0.0f, entryY - coreHalf,
                                       sk.beam.withAlpha (0.0f), 0.0f, entryY + coreHalf, false);
            core.addColour (0.5, sk.beam.withAlpha ((0.55f + 0.22f * energy) * vis));
            g.setGradientFill (core);
            g.fillRect (juce::Rectangle<float> (0.0f, entryY - coreHalf, coreEnd, coreHalf * 2.0f));
        }

        // 光打在棱镜上的光斑：一直存在（低电平也有一点），电平越高越大
        {
            const float r = 26.0f + 34.0f * energy;
            juce::ColourGradient flash (sk.beam.withAlpha ((0.16f + 0.12f * energy) * vis), entryPoint,
                                        sk.beam.withAlpha (0.0f), entryPoint.translated (r, 0.0f), true);
            g.setGradientFill (flash);
            g.fillEllipse (entryPoint.x - r, entryPoint.y - r, r * 2.0f, r * 2.0f);
        }

        // 棱镜内部那一小段：从入射点走到出射点
        g.setColour (sk.beam.withAlpha (0.53f * vis));
        g.drawLine ({ entryPoint, exitPoint }, 1.6f);
    }

    // 圣诞装饰：星顶 + 两条斜边上的彩灯 + 玻璃里的挂饰
    if (christmasSkin)
        drawChristmasDecorations (g, energy);

    //--------------------------------------------------------------------------
    // 压暗 / 暗角
    //--------------------------------------------------------------------------
    juce::ColourGradient bottomFade (sk.bottomFade.withAlpha (0.0f), juce::Point<float> (0.0f, (float) winH * 0.62f),
                                     sk.bottomFade, juce::Point<float> (0.0f, (float) winH), false);
    g.setGradientFill (bottomFade);
    g.fillRect (0, (int) ((float) winH * 0.62f), winW, (int) ((float) winH * 0.38f));

    juce::ColourGradient topFade (sk.topFade, juce::Point<float> (0.0f, 0.0f),
                                  sk.topFade.withAlpha (0.0f), juce::Point<float> (0.0f, 120.0f), false);
    g.setGradientFill (topFade);
    g.fillRect (0, 0, winW, 120);
}

//==============================================================================
// 圣诞装饰（设计坐标 720×720）
//   顶点：发光的金色五角星
//   两条斜边：红 / 金 / 薄荷绿 / 暖白小彩灯，带柔和光晕
//   棱镜内部：几颗带高光与挂环的玻璃彩球
//==============================================================================
void PrismEditor::drawChristmasDecorations (juce::Graphics& g, float energy)
{
    //--------------------------------------------------------------------------
    // 顶星：悬停时稍微变大变亮，点击后弹跳 + 转一圈 + 闪出星屑
    //--------------------------------------------------------------------------
    const float t = starBurstTime;
    const bool bursting = t < starAnimDuration;
    const float burstEnv = bursting ? std::exp (-t * 4.0f) : 0.0f;
    const float hoverEnv = starHovered ? 1.0f : 0.0f;

    {
        const juce::Point<float> starCentre (starCentreX, starCentreY);
        const float glowR = 46.0f * (1.0f + 0.22f * hoverEnv + 0.60f * burstEnv);
        const float glowAlpha = juce::jlimit (0.0f, 0.95f, 0.46f + 0.18f * hoverEnv + 0.36f * burstEnv);

        juce::ColourGradient glow (juce::Colour (0xFFFFE6A0).withAlpha (glowAlpha), starCentre,
                                   juce::Colour (0x00FFE6A0), starCentre.translated (glowR, 0.0f), true);
        g.setGradientFill (glow);
        g.fillEllipse (starCentre.x - glowR, starCentre.y - glowR, glowR * 2.0f, glowR * 2.0f);

        // 弹跳：点击瞬间放大，然后阻尼回弹；悬停时保持 1.07 倍
        const float pop = bursting ? 0.45f * std::exp (-t * 3.2f) * std::cos (t * 10.0f) : 0.0f;
        const float scale = juce::jmax (0.7f, (1.0f + 0.07f * hoverEnv) * (1.0f + pop));

        // 旋转：0.75 秒内缓出一个整圈
        const float spinU = bursting ? juce::jlimit (0.0f, 1.0f, t / 0.75f) : 1.0f;
        const float rotation = juce::MathConstants<float>::twoPi * easeOutCubic (spinU);

        juce::Path star;
        addStar (star, 0.0f, 0.0f, 16.0f, 6.8f);
        const auto starTransform = juce::AffineTransform::rotation (rotation)
                                       .scaled (scale)
                                       .translated (starCentreX, starCentreY);
        star.applyTransform (starTransform);

        g.setColour (juce::Colour (0xFFFFD36E));
        g.fillPath (star);

        g.setColour (juce::Colour (0xFFFFF3C4).withAlpha (0.85f));
        g.strokePath (star, juce::PathStrokeType (1.0f));

        g.setColour (juce::Colour (0x66FFF7DA));
        g.fillEllipse (starCentre.x - 2.2f * scale, starCentre.y - 2.2f * scale,
                       4.4f * scale, 4.4f * scale);
    }

    //--------------------------------------------------------------------------
    // 斜边彩灯（点击星星后随着星屑一起亮一下）
    //--------------------------------------------------------------------------
    {
        const juce::Colour bulbs[] = {
            juce::Colour (0xFFFF5D5D),   // 红
            juce::Colour (0xFFFFD36E),   // 金
            juce::Colour (0xFF7DF0A8),   // 薄荷绿
            juce::Colour (0xFFFFF1C9)    // 暖白
        };
        constexpr float bulbT[] = { 0.17f, 0.32f, 0.47f, 0.62f, 0.77f, 0.92f };

        int bulbIndex = 0;

        for (int side = 0; side < 2; ++side)
        {
            for (float bulbPos : bulbT)
            {
                const float y = apexY + bulbPos * (baseY - apexY);
                const float x = prismEdgeX (y, side == 0);
                const auto colour = bulbs[bulbIndex % 4];

                // 点击星星后的彩灯余闪：每颗灯错开相位，像一串被拨动的灯
                const float twinkle = bursting
                                          ? juce::jmax (0.0f, burstEnv * std::sin (t * 26.0f - (float) bulbIndex * 0.85f))
                                          : 0.0f;

                const float bulge = 3.3f + 0.6f * energy + 1.1f * twinkle;
                const float halo = 11.0f + 5.0f * twinkle;

                juce::ColourGradient glow (colour.withAlpha (0.30f + 0.30f * twinkle), juce::Point<float> (x, y),
                                           colour.withAlpha (0.0f), juce::Point<float> (x, y).translated (halo, 0.0f), true);
                g.setGradientFill (glow);
                g.fillEllipse (x - halo, y - halo, halo * 2.0f, halo * 2.0f);

                g.setColour (colour);
                g.fillEllipse (x - bulge, y - bulge, bulge * 2.0f, bulge * 2.0f);

                // 左上角的小高光，让灯泡像在发光
                g.setColour (juce::Colour (0x99FFFFFF));
                g.fillEllipse (x - bulge * 0.42f, y - bulge * 0.55f, bulge * 0.62f, bulge * 0.62f);

                ++bulbIndex;
            }
        }
    }

    //--------------------------------------------------------------------------
    // 玻璃里的彩球
    //--------------------------------------------------------------------------
    {
        struct Bauble { float x, y, r; juce::Colour colour; };

        const Bauble baubles[] = {
            { 344.0f, 203.0f, 5.6f, juce::Colour (0xFFE5484D) },
            { 376.0f, 212.0f, 4.6f, juce::Colour (0xFFF2C14E) },
            { 351.0f, 230.0f, 4.4f, juce::Colour (0xFFFFF1C9) },
            { 370.0f, 243.0f, 5.8f, juce::Colour (0xFFE5484D) },
            { 360.0f, 262.0f, 4.2f, juce::Colour (0xFFF2C14E) }
        };

        for (const auto& b : baubles)
        {
            const float halo = b.r * 2.4f;

            juce::ColourGradient glow (b.colour.withAlpha (0.22f), juce::Point<float> (b.x, b.y),
                                       b.colour.withAlpha (0.0f), juce::Point<float> (b.x, b.y).translated (halo, 0.0f), true);
            g.setGradientFill (glow);
            g.fillEllipse (b.x - halo, b.y - halo, halo * 2.0f, halo * 2.0f);

            g.setColour (b.colour);
            g.fillEllipse (b.x - b.r, b.y - b.r, b.r * 2.0f, b.r * 2.0f);

            // 左上高光
            g.setColour (juce::Colour (0xAAFFFFFF));
            g.fillEllipse (b.x - b.r * 0.55f, b.y - b.r * 0.62f, b.r * 0.55f, b.r * 0.55f);

            // 顶部的小挂环
            g.setColour (juce::Colour (0xCCFFE3A3));
            g.fillRect (b.x - 0.8f, b.y - b.r - 2.2f, 1.6f, 2.2f);
        }
    }

    //--------------------------------------------------------------------------
    // 没在放动画时直接返回；悬停只保留星星本身的变亮 / 变大和手型光标，不显示文字
    //--------------------------------------------------------------------------
    if (! bursting)
        return;

    // 两圈先后扩散的金色光环
    for (int ring = 0; ring < 2; ++ring)
    {
        const float rt = t - 0.12f * (float) ring;

        if (rt <= 0.0f || rt >= 1.0f)
            continue;

        const float u = rt / 1.0f;
        const float radius = 17.0f + 78.0f * easeOutCubic (u);
        const float alpha = (1.0f - u) * (1.0f - u) * 0.55f;

        g.setColour (juce::Colour (0xFFFFDC8A).withAlpha (alpha));
        g.drawEllipse (starCentreX - radius, starCentreY - radius, radius * 2.0f, radius * 2.0f,
                       1.5f + 0.8f * (1.0f - u));
    }

    // 星屑
    for (const auto& s : starSparks)
    {
        const float st = t - s.delay;

        if (st <= 0.0f || st >= s.life)
            continue;

        const float u = st / s.life;
        const float ease = 1.0f - (1.0f - u) * (1.0f - u);
        const float dist = s.speed * ease;
        const float x = starCentreX + std::cos (s.angle) * dist;
        const float y = starCentreY + std::sin (s.angle) * dist * 0.92f + 16.0f * u * u;
        const float alpha = (1.0f - u) * (1.0f - u);
        const float r = s.size * (1.0f - 0.35f * u);

        // 柔和光晕
        g.setColour (s.colour.withAlpha (0.18f * alpha));
        g.fillEllipse (x - r * 2.6f, y - r * 2.6f, r * 5.2f, r * 5.2f);

        // 四角星屑（略微旋转，避免所有粒子一个朝向）
        juce::Path sparkle;
        addSparkle (sparkle, x, y, r * 1.9f, s.rotation + u * 1.2f);
        g.setColour (s.colour.withAlpha (alpha));
        g.fillPath (sparkle);
    }

    // 问候语：右侧淡入、停留、淡出
    {
        const float fadeIn = 0.22f;
        const float holdUntil = 1.55f;
        const float fadeOut = 2.65f;
        const float alpha = t < fadeIn ? t / fadeIn
                            : (t < holdUntil ? 1.0f
                            : juce::jmax (0.0f, 1.0f - (t - holdUntil) / (fadeOut - holdUntil)));

        if (alpha > 0.001f)
        {
            const auto area = juce::Rectangle<float> (starCentreX + 30.0f, starCentreY - 14.0f, 220.0f, 28.0f);

            // 先画一层放大的柔光当描边，再画正文
            g.setColour (juce::Colour (0xFFFFC95C).withAlpha (0.16f * alpha));
            g.setFont (prismFont (18.5f, juce::Font::bold));
            g.drawText (juce::String::fromUTF8 ("Merry Christmas"), area, juce::Justification::centredLeft);

            g.setColour (juce::Colour (0xFFFFE6A8).withAlpha (alpha));
            g.setFont (prismFont (17.0f, juce::Font::bold));
            g.drawText (juce::String::fromUTF8 ("Merry Christmas"), area, juce::Justification::centredLeft);
        }
    }
}

//==============================================================================
bool PrismEditor::isOverStar (juce::Point<float> position) const
{
    if (! christmasSkin)
        return false;

    return position.getDistanceFrom (juce::Point<float> (starCentreX, starCentreY)) <= starHitRadius;
}

//==============================================================================
void PrismEditor::setSnowTimeForPreview (float seconds)
{
    snowTime = juce::jlimit (0.0f, 3600.0f, seconds);
    canvas.repaint();
}

//==============================================================================
void PrismEditor::handleCanvasMouseMove (juce::Point<float> position)
{
    const bool over = isOverStar (position);

    if (over == starHovered)
        return;

    starHovered = over;
    canvas.setMouseCursor (juce::MouseCursor (over ? juce::MouseCursor::PointingHandCursor
                                                    : juce::MouseCursor::NormalCursor));
    canvas.repaint();
}

//==============================================================================
void PrismEditor::handleCanvasMouseExit()
{
    if (! starHovered)
        return;

    starHovered = false;
    canvas.setMouseCursor (juce::MouseCursor (juce::MouseCursor::NormalCursor));
    canvas.repaint();
}

//==============================================================================
void PrismEditor::handleCanvasMouseDown (const juce::MouseEvent& e)
{
    if (! e.mods.isLeftButtonDown())
        return;

    if (isOverStar (e.position))
        triggerStarBurst();
}

//==============================================================================
void PrismEditor::triggerStarBurst()
{
    if (! christmasSkin)
        return;

    starBurstTime = 0.0f;
    lastStarTickMs = juce::Time::getMillisecondCounter();

    starSparks.clear();

    juce::Random rng (juce::Time::getMillisecondCounter() ^ 0x5A17C0DE);

    const juce::Colour sparkColours[] = {
        juce::Colour (0xFFFFE38A),   // 香槟金
        juce::Colour (0xFFFFF6D8),   // 暖白
        juce::Colour (0xFFFF7B7B),   // 蔓越莓红
        juce::Colour (0xFF9CF3BE),   // 薄荷绿
        juce::Colour (0xFFF2C14E)    // 金
    };

    constexpr int sparkCount = 30;

    for (int i = 0; i < sparkCount; ++i)
    {
        StarSpark s;
        s.angle    = juce::MathConstants<float>::twoPi * ((float) i + rng.nextFloat() * 0.9f) / (float) sparkCount;
        s.speed    = 30.0f + rng.nextFloat() * 62.0f;
        s.size     = 2.0f + rng.nextFloat() * 2.6f;
        s.life     = 0.72f + rng.nextFloat() * 0.58f;
        s.delay    = rng.nextFloat() * 0.07f;
        s.rotation = rng.nextFloat() * juce::MathConstants<float>::pi;
        s.colour   = sparkColours[(size_t) rng.nextInt (5)];
        starSparks.push_back (s);
    }

    canvas.repaint();
    PrismLog ("--- star clicked ---");
}

//==============================================================================
void PrismEditor::updateStarAnimation (juce::uint32 nowMs)
{
    if (starBurstTime >= starAnimDuration)
        return;

    if (lastStarTickMs == 0)
        lastStarTickMs = nowMs;

    const float dt = juce::jlimit (0.0f, 0.12f, (float) (nowMs - lastStarTickMs) / 1000.0f);
    lastStarTickMs = nowMs;
    starBurstTime = juce::jmin (starAnimDuration, starBurstTime + dt);

    canvas.repaint();
}

//==============================================================================
void PrismEditor::applyButtonColours (juce::Button& button)
{
    const auto& sk = prism::skin::get (christmasSkin);

    button.setColour (juce::TextButton::textColourOffId, sk.buttonText);
    button.setColour (juce::TextButton::textColourOnId, sk.buttonTextOn);
}

//==============================================================================
void PrismEditor::applySkinColours()
{
    lookAndFeel.setChristmas (christmasSkin);
    const auto& sk = prism::skin::get (christmasSkin);

    auto styleSlider = [&sk] (juce::Slider& slider)
    {
        slider.setColour (juce::Slider::rotarySliderFillColourId, sk.accent);
        slider.setColour (juce::Slider::rotarySliderOutlineColourId, sk.knobTrack);
        slider.setColour (juce::Slider::thumbColourId, sk.knobPointer);
    };

    styleSlider (mixSlider);

    for (auto& knob : drawerKnobs)
    {
        styleSlider (knob->slider);
        knob->nameLabel.setColour (juce::Label::textColourId, sk.text);
        knob->valueLabel.setColour (juce::Label::textColourId, sk.dimText);
    }

    mixValueLabel.setColour (juce::Label::textColourId, sk.valueText);
    mixStateLabel.setColour (juce::Label::textColourId, sk.text);

    applyButtonColours (aboutButton);
    applyButtonColours (visualButton);
    applyButtonColours (freqButton);

    if (aboutOverlay != nullptr)
        aboutOverlay->setChristmasSkin (christmasSkin);

    if (frequencyWindow != nullptr)
        frequencyWindow->setChristmasSkin (christmasSkin);

    canvas.repaint();
    repaint();
}

//==============================================================================
void PrismEditor::setChristmasSkin (bool shouldUseChristmas)
{
    if (christmasSkin == shouldUseChristmas)
        return;

    christmasSkin = shouldUseChristmas;

    if (! christmasSkin)
    {
        // 回到原版时清掉进行中的星星动画与悬停状态
        starHovered = false;
        starBurstTime = 100.0f;
        starSparks.clear();
        canvas.setMouseCursor (juce::MouseCursor (juce::MouseCursor::NormalCursor));
    }

    applySkinColours();

    PrismLog (juce::String ("--- skin: christmas=") + (christmasSkin ? "1" : "0") + " ---");
}

//==============================================================================
void PrismEditor::paint (juce::Graphics& g)
{
    g.fillAll (prism::skin::get (christmasSkin).fillAll);
}

void PrismEditor::paintCanvas (juce::Graphics& g)
{
    const auto& sk = prism::skin::get (christmasSkin);
    g.fillAll (sk.fillAll);

    drawBackground (g);

    // 状态文字底衬
    if (stateAlpha > 0.001f)
    {
        const juce::Rectangle<float> pill (18.0f, 70.0f, 250.0f, 32.0f);
        g.setColour (sk.statePill.withMultipliedAlpha (stateAlpha));
        g.fillRoundedRectangle (pill, 6.0f);
    }


    // 顶部标题
    g.setColour (sk.title);
    g.setFont (prismFont (30.0f, juce::Font::bold));
    g.drawText (juce::String::fromUTF8 ("棱镜"), juce::Rectangle<float> (24.0f, 12.0f, 140.0f, 36.0f),
                juce::Justification::centredLeft);

    g.setColour (sk.subtitle);
    g.setFont (prismFont (15.0f));
    g.drawText (christmasSkin ? juce::String::fromUTF8 ("PRISM  ·  相位色散  ·  圣诞版")
                              : juce::String::fromUTF8 ("PRISM  ·  相位色散"),
                juce::Rectangle<float> (86.0f, 18.0f, 300.0f, 26.0f),
                juce::Justification::centredLeft);


    // 底部参数区的一条极细分隔线
    g.setColour (sk.divider);
    g.drawLine (24.0f, (float) drawerKnobTop - 26.0f, (float) winW - 24.0f, (float) drawerKnobTop - 26.0f, 1.0f);
}
