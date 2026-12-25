#pragma once

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include "SpectrumDisplay.h"
#include "PrismSkin.h"

class PrismProcessor;

//==============================================================================
// 关于面板：半透明悬浮窗。
//   左上角 ✕ 关闭
//   上半部分放正文（现在还是占位）
//   底部是频率频谱可视化
//==============================================================================
class AboutOverlay final : public juce::Component
{
public:
    explicit AboutOverlay (PrismProcessor& processorToUse,
                           bool christmas = prism::skin::defaultChristmas());

    void paint (juce::Graphics&) override;
    void resized() override;

    void updateSpectrum() { spectrum.update(); }

    // 跟随编辑器切换皮肤
    void setChristmasSkin (bool shouldUseChristmas);

    // 由编辑器注入：点「圣诞皮肤」时通知编辑器切换（会同步主界面 / 频率视图 / 本面板）
    std::function<void()> onSkinToggle;

    juce::TextButton closeButton;
    juce::TextButton skinButton;
    SpectrumDisplay spectrum;

private:
    void applyButtonColours();

    bool christmasSkin = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AboutOverlay)
};
