#pragma once

#include <juce_core/juce_core.h>
#include <juce_graphics/juce_graphics.h>

//==============================================================================
// 皮肤调色板
//
// 原版（Classic）与圣诞版（Christmas）共用同一套绘制代码，只换颜色与少量装饰。
// 默认启用圣诞皮肤；设置环境变量 PRISM_SKIN=classic（或 off / 0）可以回到原版。
// 「关于」面板右上角的「圣诞皮肤」按钮也会在运行时切换。
//==============================================================================
namespace prism::skin
{
    inline bool defaultChristmas()
    {
        const auto value = juce::SystemStats::getEnvironmentVariable ("PRISM_SKIN", "christmas")
                               .trim().toLowerCase();

        return ! (value == "classic" || value == "off" || value == "0" || value == "old");
    }

    struct Palette
    {
        // 文字
        juce::Colour text;
        juce::Colour dimText;
        juce::Colour title;
        juce::Colour subtitle;
        juce::Colour valueText;

        // 主界面背景
        juce::Colour bgTop;
        juce::Colour bgBottom;
        juce::Colour fillAll;
        juce::Colour statePill;
        juce::Colour divider;

        // 光束 / 棱镜
        float rayHueStart = 0.72f;
        float rayHueEnd   = 0.0f;
        float raySaturation = 0.80f;
        juce::Colour fanGlow;
        juce::Colour exitGlow;
        juce::Colour glassTop;
        juce::Colour glassBottom;
        juce::Colour prismOutline;
        juce::Colour beam;
        juce::Colour bottomFade;
        juce::Colour topFade;
        juce::Colour treeGlow;

        // 强调色
        juce::Colour accent;
        juce::Colour accent2;

        // 旋钮
        juce::Colour knobTrack;
        juce::Colour knobBodyLight;
        juce::Colour knobBodyDark;
        juce::Colour knobHighlight;
        juce::Colour knobBorder;
        juce::Colour knobBorderHover;
        juce::Colour knobPointer;

        // 编辑器内的按钮（PrismLookAndFeel 自绘）
        juce::Colour buttonOff;
        juce::Colour buttonOn;
        juce::Colour buttonBorderOff;
        juce::Colour buttonBorderOn;
        juce::Colour buttonText;
        juce::Colour buttonTextOn;

        // 独立窗口里的按钮（JUCE 默认按钮外观，使用 colour id）
        juce::Colour freqButtonBg;
        juce::Colour freqButtonOnTint;
        juce::Colour freqButtonTextOff;
        juce::Colour freqButtonTextOn;

        // 频率视图
        juce::Colour windowBg;
        juce::Colour freqBgBottom;
        juce::Colour plotBg;
        juce::Colour grid;
        juce::Colour centreLine;
        juce::Colour hintBg;
        juce::Colour hoverLine;
        juce::Colour tooltipBg;
        juce::Colour tooltipText;
        juce::Colour clipColour;

        // 关于面板
        juce::Colour aboutGlow;
        juce::Colour aboutPanel;
        juce::Colour aboutBorder;
        juce::Colour aboutBody;
        juce::Colour aboutSubtitle;
    };

    inline Palette makeClassic()
    {
        Palette p;

        p.text       = juce::Colour (0xFFC6C7D0);
        p.dimText    = juce::Colour (0xFF7C7D88);
        p.title      = juce::Colour (0xFFE8E8EE);
        p.subtitle   = juce::Colour (0xFF7C7D88);
        p.valueText  = juce::Colour (0xFFEDEDF2);

        p.bgTop      = juce::Colour (0xFF080A0F);
        p.bgBottom   = juce::Colour (0xFF151821);
        p.fillAll    = juce::Colour (0xFF06070A);
        p.statePill  = juce::Colour (0x66000000);
        p.divider    = juce::Colour (0x14FFFFFF);

        p.rayHueStart   = 0.72f;
        p.rayHueEnd     = 0.0f;
        p.raySaturation = 0.80f;
        p.fanGlow       = juce::Colour (0xFFFFFFFF);
        p.exitGlow      = juce::Colour (0xFFFFF2D8);
        p.glassTop      = juce::Colour (0x12FFFFFF);
        p.glassBottom   = juce::Colour (0x06FFFFFF);
        p.prismOutline  = juce::Colour (0x77BFD4FF);
        p.beam          = juce::Colour (0xFFFFFFFF);
        p.bottomFade    = juce::Colour (0xC8000000);
        p.topFade       = juce::Colour (0x99000000);
        p.treeGlow      = juce::Colour (0x00000000);

        p.accent     = juce::Colour (0xFFD8A657);
        p.accent2    = juce::Colour (0xFFD8A657);

        p.knobTrack        = juce::Colour (0xFF2B2B31);
        p.knobBodyLight    = juce::Colour (0xFF4E4E58);
        p.knobBodyDark     = juce::Colour (0xFF141418);
        p.knobHighlight    = juce::Colour (0x30FFFFFF);
        p.knobBorder       = juce::Colour (0xFF303038);
        p.knobBorderHover  = juce::Colour (0xFF7A7A84);
        p.knobPointer      = juce::Colour (0xFFEDEDF2);

        p.buttonOff        = juce::Colour (0xFF202026);
        p.buttonOn         = juce::Colour (0xFF3B3B44);
        p.buttonBorderOff  = juce::Colour (0xFF3E3E47);
        p.buttonBorderOn   = juce::Colour (0xFF9AA6B8);
        p.buttonText       = juce::Colour (0xFFE8E8EE);
        p.buttonTextOn     = juce::Colour (0xFFEDEDF2);

        p.freqButtonBg        = juce::Colour (0xFF1C2028);
        p.freqButtonOnTint    = juce::Colour (0x33D8A657);
        p.freqButtonTextOff   = juce::Colour (0xFF8A8B96);
        p.freqButtonTextOn    = juce::Colour (0xFFE8C07A);

        p.windowBg     = juce::Colour (0xFF0B0D12);
        p.freqBgBottom = juce::Colour (0xFF141821);
        p.plotBg       = juce::Colour (0xFF0B0E14);
        p.grid         = juce::Colour (0x14FFFFFF);
        p.centreLine   = juce::Colour (0x40FFFFFF);
        p.hintBg       = juce::Colour (0xB014171E);
        p.hoverLine    = juce::Colour (0x55FFFFFF);
        p.tooltipBg    = juce::Colour (0xF014171E);
        p.tooltipText  = juce::Colour (0xFFEDEDF2);
        p.clipColour   = juce::Colour (0xFFE8896B);

        p.aboutGlow     = juce::Colour (0x88000000);
        p.aboutPanel    = juce::Colour (0xEA141418);
        p.aboutBorder   = juce::Colour (0x40D8A657);
        p.aboutBody     = juce::Colour (0xCCB9BAC2);
        p.aboutSubtitle = juce::Colour (0xFF8A8B96);

        return p;
    }

    inline Palette makeChristmas()
    {
        Palette p;

        // 松林夜色 + 暖白文字
        p.text       = juce::Colour (0xFFF0E6D2);
        p.dimText    = juce::Colour (0xFFB3A685);
        p.title      = juce::Colour (0xFFFFF3D6);
        p.subtitle   = juce::Colour (0xFFD4B878);
        p.valueText  = juce::Colour (0xFFFFF4D6);

        p.bgTop      = juce::Colour (0xFF05120C);
        p.bgBottom   = juce::Colour (0xFF0F2A1C);
        p.fillAll    = juce::Colour (0xFF04100A);
        p.statePill  = juce::Colour (0xB30C2117);
        p.divider    = juce::Colour (0x33F2C14E);

        // 光谱由松绿经琥珀金过渡到蔓越莓红
        p.rayHueStart   = 0.42f;
        p.rayHueEnd     = 0.0f;
        p.raySaturation = 0.72f;
        p.fanGlow       = juce::Colour (0xFFFFE6A8);
        p.exitGlow      = juce::Colour (0xFFFFDFA0);
        p.glassTop      = juce::Colour (0x1AFFE7A8);
        p.glassBottom   = juce::Colour (0x08FFF3D6);
        p.prismOutline  = juce::Colour (0xB3F2C14E);
        p.beam          = juce::Colour (0xFFFFF1D2);
        p.bottomFade    = juce::Colour (0xE60A1A12);
        p.topFade       = juce::Colour (0xB305120C);
        p.treeGlow      = juce::Colour (0xFFFFC65C);

        p.accent     = juce::Colour (0xFFF2C14E);   // 香槟金
        p.accent2    = juce::Colour (0xFFE56B6F);   // 蔓越莓红（受影响频段）

        p.knobTrack        = juce::Colour (0xFF223B2E);
        p.knobBodyLight    = juce::Colour (0xFF3B5A45);
        p.knobBodyDark     = juce::Colour (0xFF0C1D15);
        p.knobHighlight    = juce::Colour (0x40FFE9B8);
        p.knobBorder       = juce::Colour (0xFF33533F);
        p.knobBorderHover  = juce::Colour (0xFFE0A94B);
        p.knobPointer      = juce::Colour (0xFFFFF4D9);

        p.buttonOff        = juce::Colour (0xFF13271D);
        p.buttonOn         = juce::Colour (0xFF7C1F28);
        p.buttonBorderOff  = juce::Colour (0xFF355944);
        p.buttonBorderOn   = juce::Colour (0xFFE3AE52);
        p.buttonText       = juce::Colour (0xFFF4E7CF);
        p.buttonTextOn     = juce::Colour (0xFFFFE7B0);

        p.freqButtonBg        = juce::Colour (0xFF12241B);
        p.freqButtonOnTint    = juce::Colour (0x55A42632);
        p.freqButtonTextOff   = juce::Colour (0xFFCDB98F);
        p.freqButtonTextOn    = juce::Colour (0xFFFFE2A0);

        p.windowBg     = juce::Colour (0xFF06130D);
        p.freqBgBottom = juce::Colour (0xFF0F2A1C);
        p.plotBg       = juce::Colour (0xFF07150F);
        p.grid         = juce::Colour (0x1FF2C14E);
        p.centreLine   = juce::Colour (0x66FFE3A3);
        p.hintBg       = juce::Colour (0xCC0A1B12);
        p.hoverLine    = juce::Colour (0x66FFE9B8);
        p.tooltipBg    = juce::Colour (0xF2101F16);
        p.tooltipText  = juce::Colour (0xFFFFF3D6);
        p.clipColour   = juce::Colour (0xFFFF8E6E);

        p.aboutGlow     = juce::Colour (0x9906110C);
        p.aboutPanel    = juce::Colour (0xF00C1F16);
        p.aboutBorder   = juce::Colour (0x70F2C14E);
        p.aboutBody     = juce::Colour (0xE6D9CCB2);
        p.aboutSubtitle = juce::Colour (0xFFC7AE80);

        return p;
    }

    inline const Palette& get (bool christmas)
    {
        static const Palette classic = makeClassic();
        static const Palette xmas = makeChristmas();

        return christmas ? xmas : classic;
    }
}
