#pragma once

#include "PrismProcessor.h"
#include "PrismLookAndFeel.h"
#include "AboutOverlay.h"
#include "FrequencyView.h"
#include <array>

//==============================================================================
// 棱镜编辑器（正方形，可缩放）
//
//   背景 = 程序化棱镜：白光入射 → 棱镜内折射 → 右侧散成光谱
//   常驻 = 一个大「强度」旋钮 + 底部 4 个参数旋钮（无抽屉，全部直接可见）
//
//   布局写在 720×720 的设计坐标系里，实际按窗口大小整体缩放（canvas + transform），
//   所以任何一个尺寸下控件都不会错位。
//==============================================================================
class PrismEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PrismEditor (PrismProcessor& processorToUse);
    ~PrismEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void visibilityChanged() override;

    // 皮肤切换：编辑器、频率视图、关于面板一起换色；不改任何音频参数
    void setChristmasSkin (bool shouldUseChristmas);

    // 触发一次树顶星星的点击动画（鼠标点击和界面回归截图共用）
    void triggerStarBurst();

    // 界面回归截图用：直接跳到某一时刻的雪景（正常运行时由 timer 推进）
    void setSnowTimeForPreview (float seconds);

    // 设计坐标系的画布：背景在这上面画，所有子控件也都挂在它下面
    void paintCanvas (juce::Graphics&);

private:
    // 把 paint 和鼠标事件转发回编辑器的 720×720 画布
    class Canvas final : public juce::Component
    {
    public:
        explicit Canvas (PrismEditor& editorToUse) : owner (editorToUse) {}

        void paint (juce::Graphics& g) override { owner.paintCanvas (g); }
        void resized() override {}

        // 画布坐标系就是 720×720 设计坐标；转发给编辑器处理星星的悬停 / 点击
        void mouseMove (const juce::MouseEvent& e) override { owner.handleCanvasMouseMove (e.position); }
        void mouseExit (const juce::MouseEvent&) override { owner.handleCanvasMouseExit(); }
        void mouseDown (const juce::MouseEvent& e) override { owner.handleCanvasMouseDown (e); }

    private:
        PrismEditor& owner;
    };

    void timerCallback() override;
    void toggleFrequencyView();

    struct Knob
    {
        KnobSlider slider;
        juce::Label nameLabel;
        juce::Label valueLabel;
        juce::String paramId;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    std::unique_ptr<Knob> createKnob (const juce::String& paramId, const juce::String& label, const juce::String& tip);
    juce::String formatValue (const juce::String& id, float value) const;
    float rawParam (const char* id, float fallback) const;
    void refreshValues();
    void drawBackground (juce::Graphics&);
    void drawChristmasDecorations (juce::Graphics&, float energy);
    void applySkinColours();
    void applyButtonColours (juce::Button&);

    // 圣诞树顶星：悬停高亮 + 可点击（旋转、弹跳、星屑爆发、彩灯闪烁）
    bool isOverStar (juce::Point<float> position) const;
    void handleCanvasMouseMove (juce::Point<float> position);
    void handleCanvasMouseExit();
    void handleCanvasMouseDown (const juce::MouseEvent& e);
    void updateStarAnimation (juce::uint32 nowMs);

    struct StarSpark
    {
        float angle = 0.0f;     // 飞出方向
        float speed = 0.0f;     // 飞出距离（设计坐标 px）
        float size = 0.0f;      // 星屑半径
        float life = 0.0f;      // 存活时间（秒）
        float delay = 0.0f;     // 延迟出现（秒）
        float rotation = 0.0f;  // 四角星的朝向
        juce::Colour colour;
    };

    std::vector<StarSpark> starSparks;

    // 距离上一次点击过去了多少秒；≈100 表示没有动画在进行
    float starBurstTime = 100.0f;
    bool starHovered = false;
    juce::uint32 lastStarTickMs = 0;

    // 动态飘雪：界面可见时按时间推进，隐藏时暂停（不空转重绘）
    float snowTime = 0.0f;
    juce::uint32 lastSnowTickMs = 0;

    PrismProcessor& processor;
    PrismLookAndFeel lookAndFeel;
    Canvas canvas { *this };

    //--------------------------------------------------------------------------
    // 常驻的大「强度」旋钮
    //--------------------------------------------------------------------------
    KnobSlider mixSlider;
    juce::Label mixValueLabel;
    juce::Label mixStateLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment;

    //--------------------------------------------------------------------------
    // 底部常驻的 4 个参数旋钮
    //--------------------------------------------------------------------------
    std::vector<std::unique_ptr<Knob>> drawerKnobs;

    bool christmasSkin = prism::skin::defaultChristmas();

    juce::TextButton aboutButton;
    juce::TextButton visualButton;      // 效果总开关（绑定 bypass 参数，可被宿主自动化）
    juce::TextButton freqButton;        // 打开独立的「频率视图」窗口
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> effectAttachment;

    // 频率视图是独立顶层窗口：编辑器销毁时一起销毁，✕ 只是隐藏
    std::unique_ptr<FrequencyViewWindow> frequencyWindow;

    // 光效开/关的过渡量（0 = 收起，1 = 完全展开），带非线性缓动
    float visualAmount = 1.0f;
    float visualTarget = 1.0f;

    std::unique_ptr<AboutOverlay> aboutOverlay;

    float lastMaster = -1.0f;

    // 音频驱动：背景的光强度跟着输出电平走
    float meterSmoothed = 0.0f;
    float lastMeter = -1.0f;

    // 「色散度 · xx 级」只在刚调过强度时显示，之后淡出
    float stateAlpha = 0.0f;
    juce::uint32 lastStateEditMs = 0;
};
