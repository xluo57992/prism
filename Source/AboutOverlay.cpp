#include "AboutOverlay.h"

//==============================================================================
// 版本号：从 CMake 注入的 JucePlugin_VersionString 取，避免「关于」面板写死版本号后忘记更新
// （PrismEditorProbe 这个控制台目标没有插件宏，给个占位）
#ifndef JucePlugin_VersionString
 #define JucePlugin_VersionString "dev"
#endif

#define PRISM_VERSION_STR JucePlugin_VersionString

//==============================================================================
AboutOverlay::AboutOverlay (PrismProcessor& processorToUse, bool christmas)
    : spectrum (processorToUse),
      christmasSkin (christmas)
{
    closeButton.setButtonText (juce::String::fromUTF8 ("✕"));
    closeButton.setTooltip (juce::String::fromUTF8 ("关闭"));
    closeButton.onClick = [this] { setVisible (false); };
    closeButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0x33FFFFFF));
    closeButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0x55FFFFFF));
    addAndMakeVisible (closeButton);

    // 圣诞皮肤开关：从主界面右上角移进「关于」面板，避免占用顶栏
    skinButton.setButtonText (juce::String::fromUTF8 ("圣诞皮肤"));
    skinButton.setComponentID ("prismSkinButton");
    skinButton.setClickingTogglesState (true);
    skinButton.setToggleState (christmasSkin, juce::dontSendNotification);
    skinButton.setTooltip (juce::String::fromUTF8 ("圣诞皮肤：开 = 松林金红配色、星顶圣诞树与飘雪；关 = 原版棱镜。不改变声音。"));
    skinButton.onClick = [this]
    {
        if (onSkinToggle != nullptr)
            onSkinToggle();
    };
    addAndMakeVisible (skinButton);

    applyButtonColours();
    addAndMakeVisible (spectrum);
}

//==============================================================================
void AboutOverlay::applyButtonColours()
{
    const auto& sk = prism::skin::get (christmasSkin);

    closeButton.setColour (juce::TextButton::textColourOffId, sk.buttonText);
    closeButton.setColour (juce::TextButton::textColourOnId, sk.buttonTextOn);

    skinButton.setColour (juce::TextButton::textColourOffId, sk.buttonText);
    skinButton.setColour (juce::TextButton::textColourOnId, sk.buttonTextOn);
    skinButton.setToggleState (christmasSkin, juce::dontSendNotification);
}

//==============================================================================
void AboutOverlay::setChristmasSkin (bool shouldUseChristmas)
{
    if (christmasSkin == shouldUseChristmas)
        return;

    christmasSkin = shouldUseChristmas;
    applyButtonColours();
    repaint();
}

//==============================================================================
void AboutOverlay::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto& sk = prism::skin::get (christmasSkin);

    // 外圈柔光，让面板"浮"在背景上
    {
        juce::ColourGradient glow (sk.aboutGlow, bounds.getCentre(),
                                   sk.aboutGlow.withAlpha (0.0f), bounds.getCentre().translated (0.0f, bounds.getHeight() * 0.62f), true);
        g.setGradientFill (glow);
        g.fillRoundedRectangle (bounds.expanded (18.0f), 22.0f);
    }

    // 半透明面板本体：能透出一点背景，但不能透到影响读字
    g.setColour (sk.aboutPanel);
    g.fillRoundedRectangle (bounds, 14.0f);

    g.setColour (sk.aboutBorder);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 14.0f, 1.2f);

    //--------------------------------------------------------------------------
    // 标题
    //--------------------------------------------------------------------------
    g.setColour (sk.title);
    g.setFont (juce::Font (juce::FontOptions ("Microsoft YaHei UI", 26.0f, juce::Font::bold)));
    g.drawText (juce::String::fromUTF8 ("关于"),
                juce::Rectangle<float> (54.0f, 12.0f, 120.0f, 30.0f),
                juce::Justification::centredLeft);

    g.setColour (sk.aboutSubtitle);
    g.setFont (juce::Font (juce::FontOptions ("Microsoft YaHei UI", 14.0f, juce::Font::plain)));
    g.drawText (juce::String::fromUTF8 ("PRISM  ·  ALL-PASS DISPERSION  ·  v" PRISM_VERSION_STR),
                juce::Rectangle<float> (128.0f, 18.0f, 300.0f, 22.0f),
                juce::Justification::centredLeft);

    //--------------------------------------------------------------------------
    // 正文
    //--------------------------------------------------------------------------
    const auto bodyArea = juce::Rectangle<float> (24.0f, 56.0f, bounds.getWidth() - 48.0f,
                                                  bounds.getHeight() - 56.0f - 150.0f);

    g.setColour (sk.aboutBody);
    g.setFont (juce::Font (juce::FontOptions ("Microsoft YaHei UI", 15.0f, juce::Font::plain)));

    g.drawFittedText (juce::String::fromUTF8 (
                          "全通滤波器不改变音量，只让不同频率跑出不同的时间差：\n"
                          "瞬态被抹开，高频跑到低频之前。鼓组上像一层沙，贝斯上像黏稠的拖尾。\n"
                          "\n"
                          "强度　串联级数 0–50（0 = 旁通）　　频率　色散中心\n"
                          "Q　　越小，色散越集中在中心频率　　混音　干湿比（100% 为纯色散）\n"
                          "输出　仅用于 A/B 对齐响度，不影响音色\n"
                          "\n"
                          "双击旋钮复位　·　Ctrl / Alt + 拖动精细调节\n"
                          "右上角「总开关」旁通：射线会收回棱镜\n"
                          "右上角「频率视图」：另开窗口看群延迟分布\n"
                          "本面板右上角「圣诞皮肤」：切换圣诞皮肤 / 原版界面\n"
                          "\n"
                          "Yunshu_TSK　·　v" PRISM_VERSION_STR "　·　2026　·　GPLv3 开源\n"
                          "space.bilibili.com/1394063758\n"
                          "100% DeepSeek 4.1 Flash 制作\n"
                          "DSP 参考 AllPassPhase by enummusic（按算法重写，未使用其代码）\n"
                          "Built with JUCE 8"),
                      bodyArea.toNearestInt(), juce::Justification::topLeft, 14);

    //--------------------------------------------------------------------------
    // 频谱区标题
    //--------------------------------------------------------------------------
    g.setColour (sk.aboutSubtitle);
    g.setFont (juce::Font (juce::FontOptions ("Microsoft YaHei UI", 13.5f, juce::Font::plain)));
    g.drawText (juce::String::fromUTF8 ("FREQUENCY SPECTRUM  ·  输出"),
                juce::Rectangle<float> (24.0f, bounds.getHeight() - 152.0f, 300.0f, 18.0f),
                juce::Justification::centredLeft);
}

//==============================================================================
void AboutOverlay::resized()
{
    closeButton.setBounds (12, 10, 30, 28);
    skinButton.setBounds (getWidth() - 12 - 96, 10, 96, 28);

    spectrum.setBounds (20, getHeight() - 150, getWidth() - 40, 132);
}
