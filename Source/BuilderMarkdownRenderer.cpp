// BUILDER UI: English ASCII only - Source/Builder/BUILDER_UI_LOCALE.md
#include "BuilderMarkdownRenderer.h"
#include <cmath>

namespace BuilderMarkdownRenderer
{
namespace
{
const juce::Colour kBg { 0xff16161a };
const juce::Colour kText { 0xffe8e8ec };
const juce::Colour kMuted { 0xff8a8a94 };
const juce::Colour kAccent { 0xff5b9bd5 };
const juce::Colour kAccentDim { 0xff3d6a8a };
const juce::Colour kCodeBg { 0xff252530 };
const juce::Colour kTableHead { 0xff2a3240 };
const juce::Colour kTableBorder { 0xff3a3a48 };
const juce::Colour kQuoteBorder { 0xff5b9bd5 };
const juce::Colour kNoteBg { 0xff1e2a38 };
const juce::Colour kTipBg { 0xff1e3228 };
const juce::Colour kWarnBg { 0xff382820 };

constexpr int kPadX = 12;
constexpr int kPadY = 8;
constexpr int kBlockGap = 10;
constexpr int kLineGap = 4;

enum class BlockKind
{
    h1, h2, h3, paragraph, bullet, table, code, rule, quote, callout
};

struct Block
{
    BlockKind kind = BlockKind::paragraph;
    juce::String text;
    juce::String calloutLabel;
    int calloutStyle = 0;
    std::vector<juce::String> tableHeaders;
    std::vector<std::vector<juce::String>> tableRows;
};

bool isTableSeparatorRow (const juce::String& line)
{
    const auto t = line.trim();
    if (! t.startsWithChar ('|'))
        return false;
    for (int i = 0; i < t.length(); ++i)
    {
        const juce::juce_wchar c = t[i];
        if (c != '|' && c != '-' && c != ':' && c != ' ')
            return false;
    }
    return t.contains ("-");
}

std::vector<juce::String> splitTableRow (const juce::String& line)
{
    std::vector<juce::String> cells;
    auto parts = juce::StringArray::fromTokens (line, "|", "");
    for (auto& p : parts)
    {
        p = p.trim();
        if (p.isNotEmpty())
            cells.push_back (p);
    }
    return cells;
}

juce::AttributedString attributedFromInline (const juce::String& line, float fontSize, juce::Colour colour)
{
    juce::AttributedString out;
    out.setWordWrap (juce::AttributedString::WordWrap::byWord);
    out.setJustification (juce::Justification::topLeft);

    int i = 0;
    while (i < line.length())
    {
        const int boldStart = line.indexOf (i, "**");
        const int codeStart = line.indexOf (i, "`");
        int next = line.length();
        int kind = 0;
        int tokenLen = 0;
        if (boldStart >= 0 && (codeStart < 0 || boldStart <= codeStart))
        {
            next = boldStart;
            kind = 1;
            tokenLen = 2;
        }
        else if (codeStart >= 0)
        {
            next = codeStart;
            kind = 2;
            tokenLen = 1;
        }

        if (next > i)
        {
            out.append (line.substring (i, next), juce::FontOptions (fontSize), colour);
            i = next;
        }

        if (kind == 0)
            break;

        const int close = line.indexOf (i + tokenLen, kind == 1 ? "**" : "`");
        if (close < 0)
        {
            out.append (line.substring (i), juce::FontOptions (fontSize), colour);
            break;
        }

        const auto inner = line.substring (i + tokenLen, close);
        if (kind == 1)
            out.append (inner, juce::FontOptions (fontSize, juce::Font::bold), colour);
        else
            out.append (inner, juce::FontOptions (fontSize * 0.92f, juce::Font::plain), juce::Colour (0xffc8d4e8));

        i = close + tokenLen;
    }

    if (out.getNumAttributes() == 0)
        out.append (line, juce::FontOptions (fontSize), colour);

    return out;
}

std::vector<Block> parseMarkdown (const juce::String& markdown)
{
    std::vector<Block> blocks;
    const auto lines = juce::StringArray::fromLines (markdown);
    Block* tableAccum = nullptr;
    bool inCode = false;
    juce::String codeBody;

    for (int li = 0; li < lines.size(); ++li)
    {
        juce::String line = lines[li];
        const auto trimmed = line.trim();

        if (trimmed.startsWith ("```"))
        {
            if (inCode)
            {
                Block b;
                b.kind = BlockKind::code;
                b.text = codeBody.trimEnd();
                blocks.push_back (std::move (b));
                codeBody.clear();
                inCode = false;
            }
            else
            {
                inCode = true;
                codeBody.clear();
            }
            continue;
        }

        if (inCode)
        {
            codeBody << line << "\n";
            continue;
        }

        if (trimmed == "---" || trimmed == "***")
        {
            tableAccum = nullptr;
            Block b;
            b.kind = BlockKind::rule;
            blocks.push_back (std::move (b));
            continue;
        }

        if (trimmed.startsWith ("### "))
        {
            tableAccum = nullptr;
            Block b;
            b.kind = BlockKind::h3;
            b.text = trimmed.substring (4).trim();
            blocks.push_back (std::move (b));
            continue;
        }
        if (trimmed.startsWith ("## "))
        {
            tableAccum = nullptr;
            Block b;
            b.kind = BlockKind::h2;
            b.text = trimmed.substring (3).trim();
            blocks.push_back (std::move (b));
            continue;
        }
        if (trimmed.startsWith ("# "))
        {
            tableAccum = nullptr;
            Block b;
            b.kind = BlockKind::h1;
            b.text = trimmed.substring (2).trim();
            blocks.push_back (std::move (b));
            continue;
        }

        if (trimmed.startsWithIgnoreCase ("> [!NOTE]") || trimmed.startsWithIgnoreCase ("> [!TIP]")
            || trimmed.startsWithIgnoreCase ("> [!WARNING]"))
        {
            tableAccum = nullptr;
            Block b;
            b.kind = BlockKind::callout;
            if (trimmed.containsIgnoreCase ("[!WARNING]"))
            {
                b.calloutStyle = 2;
                b.calloutLabel = "Warning";
            }
            else if (trimmed.containsIgnoreCase ("[!TIP]"))
            {
                b.calloutStyle = 1;
                b.calloutLabel = "Tip";
            }
            else
            {
                b.calloutStyle = 0;
                b.calloutLabel = "Note";
            }
            b.text = trimmed.fromFirstOccurrenceOf ("]", false, false).trim();
            if (b.text.startsWithChar (' '))
                b.text = b.text.substring (1);
            blocks.push_back (std::move (b));
            continue;
        }

        if (trimmed.startsWithChar ('>'))
        {
            tableAccum = nullptr;
            Block b;
            b.kind = BlockKind::quote;
            b.text = trimmed.substring (1).trim();
            blocks.push_back (std::move (b));
            continue;
        }

        if (trimmed.startsWithChar ('|') && trimmed.containsChar ('|'))
        {
            if (isTableSeparatorRow (trimmed))
                continue;

            const auto cells = splitTableRow (trimmed);
            if (cells.empty())
                continue;

            if (tableAccum == nullptr)
            {
                blocks.push_back ({});
                tableAccum = &blocks.back();
                tableAccum->kind = BlockKind::table;
                tableAccum->tableHeaders = cells;
            }
            else
            {
                tableAccum->tableRows.push_back (cells);
            }
            continue;
        }

        tableAccum = nullptr;

        if (trimmed.startsWith ("- ") || trimmed.startsWith ("* "))
        {
            Block b;
            b.kind = BlockKind::bullet;
            b.text = trimmed.substring (2).trim();
            blocks.push_back (std::move (b));
            continue;
        }

        if (trimmed.isEmpty())
            continue;

        Block b;
        b.kind = BlockKind::paragraph;
        b.text = trimmed;
        blocks.push_back (std::move (b));
    }

    if (inCode && codeBody.isNotEmpty())
    {
        Block b;
        b.kind = BlockKind::code;
        b.text = codeBody.trimEnd();
        blocks.push_back (std::move (b));
    }

    return blocks;
}

int measureParagraph (const juce::String& text, int widthPx, float fontSize)
{
    const int textW = juce::jmax (40, widthPx - kPadX * 2);
    auto attr = attributedFromInline (text, fontSize, kText);
    juce::TextLayout layout;
    layout.createLayout (attr, (float) textW);
    return (int) std::ceil (layout.getHeight()) + kLineGap;
}

int measureBlock (const Block& b, int widthPx)
{
    switch (b.kind)
    {
        case BlockKind::h1:
            return 28 + kBlockGap;
        case BlockKind::h2:
            return 22 + kBlockGap;
        case BlockKind::h3:
            return 18 + kBlockGap;
        case BlockKind::rule:
            return 14 + kBlockGap;
        case BlockKind::bullet:
            return measureParagraph (b.text, widthPx - 14, 12.0f) + 2;
        case BlockKind::code:
        {
            const int textW = juce::jmax (40, widthPx - kPadX * 2 - 12);
            juce::AttributedString codeAttr;
            codeAttr.append (b.text, juce::FontOptions (11.0f, juce::Font::plain), juce::Colour (0xffc8d4e8));
            juce::TextLayout layout;
            layout.createLayout (codeAttr, (float) textW);
            return (int) std::ceil (layout.getHeight()) + 16 + kBlockGap;
        }
        case BlockKind::quote:
            return measureParagraph (b.text, widthPx - 20, 12.0f) + 14 + kBlockGap;
        case BlockKind::callout:
        {
            int h = 22;
            if (b.text.isNotEmpty())
                h += measureParagraph (b.text, widthPx - 24, 12.0f);
            return h + kBlockGap;
        }
        case BlockKind::table:
        {
            const int cols = juce::jmax ((int) b.tableHeaders.size(), 1);
            const int rows = 1 + (int) b.tableRows.size();
            return rows * 22 + 8 + kBlockGap;
        }
        case BlockKind::paragraph:
        default:
            return measureParagraph (b.text, widthPx, 12.5f) + kBlockGap;
    }
}

void paintParagraph (juce::Graphics& g, const juce::String& text, int x, int y, int w, float fontSize, juce::Colour colour)
{
    auto attr = attributedFromInline (text, fontSize, colour);
    juce::TextLayout layout;
    layout.createLayout (attr, (float) w);
    layout.draw (g, { (float) x, (float) y, (float) w, layout.getHeight() + 2.0f });
}

void paintBlock (juce::Graphics& g, const Block& b, int widthPx, int y)
{
    const int innerW = juce::jmax (40, widthPx - kPadX * 2);

    switch (b.kind)
    {
        case BlockKind::h1:
        {
            g.setFont (juce::FontOptions (17.0f, juce::Font::bold));
            g.setColour (kText);
            g.drawText (b.text, kPadX, y, innerW, 24, juce::Justification::centredLeft, true);
            g.setColour (kAccent);
            g.fillRect ((float) kPadX, (float) (y + 26), (float) juce::jmin (innerW, 120), 2.0f);
            break;
        }
        case BlockKind::h2:
        {
            g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
            g.setColour (kAccent.withAlpha (0.95f));
            g.drawText (b.text, kPadX, y, innerW, 20, juce::Justification::centredLeft, true);
            break;
        }
        case BlockKind::h3:
        {
            g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
            g.setColour (kText);
            g.drawText (b.text, kPadX, y, innerW, 18, juce::Justification::centredLeft, true);
            break;
        }
        case BlockKind::rule:
            g.setColour (kTableBorder);
            g.fillRect ((float) kPadX, (float) (y + 6), (float) innerW, 1.0f);
            break;
        case BlockKind::bullet:
        {
            g.setColour (kAccent);
            g.fillEllipse ((float) (kPadX + 2), (float) (y + 6), 4.0f, 4.0f);
            paintParagraph (g, b.text, kPadX + 14, y, innerW - 14, 12.0f, kText);
            break;
        }
        case BlockKind::code:
        {
            const auto r = juce::Rectangle<int> (kPadX, y, innerW, measureBlock (b, widthPx) - kBlockGap);
            g.setColour (kCodeBg);
            g.fillRoundedRectangle (r.toFloat(), 4.0f);
            paintParagraph (g, b.text, kPadX + 6, y + 8, innerW - 12, 11.0f, juce::Colour (0xffc8d4e8));
            break;
        }
        case BlockKind::quote:
        {
            g.setColour (kQuoteBorder);
            g.fillRect ((float) kPadX, (float) y, 3.0f, (float) (measureBlock (b, widthPx) - kBlockGap - 4));
            paintParagraph (g, b.text, kPadX + 12, y + 4, innerW - 12, 12.0f, kMuted);
            break;
        }
        case BlockKind::callout:
        {
            juce::Colour bg = kNoteBg;
            juce::Colour labelCol = kAccent;
            if (b.calloutStyle == 1)
            {
                bg = kTipBg;
                labelCol = juce::Colour (0xff6fcf97);
            }
            else if (b.calloutStyle == 2)
            {
                bg = kWarnBg;
                labelCol = juce::Colour (0xffe8a060);
            }
            const int boxH = measureBlock (b, widthPx) - kBlockGap;
            g.setColour (bg);
            g.fillRoundedRectangle ((float) kPadX, (float) y, (float) innerW, (float) boxH, 5.0f);
            g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
            g.setColour (labelCol);
            g.drawText (b.calloutLabel.toUpperCase(), kPadX + 10, y + 6, innerW - 16, 14, juce::Justification::centredLeft);
            if (b.text.isNotEmpty())
                paintParagraph (g, b.text, kPadX + 10, y + 20, innerW - 16, 12.0f, kText);
            break;
        }
        case BlockKind::table:
        {
            const int cols = juce::jmax ((int) b.tableHeaders.size(), 1);
            const int colW = innerW / cols;
            int x = kPadX;
            int rowY = y;
            auto drawRow = [&] (const std::vector<juce::String>& cells, bool header)
            {
                if (header)
                {
                    g.setColour (kTableHead);
                    g.fillRect ((float) kPadX, (float) rowY, (float) innerW, 22.0f);
                }
                g.setColour (kTableBorder);
                g.drawRect ((float) kPadX, (float) rowY, (float) innerW, 22.0f, 1.0f);
                x = kPadX;
                for (int c = 0; c < cols; ++c)
                {
                    juce::String cell = c < (int) cells.size() ? cells[(size_t) c] : "";
                    g.setFont (juce::FontOptions (header ? 10.5f : 11.0f, header ? juce::Font::bold : juce::Font::plain));
                    g.setColour (header ? kText : kMuted.brighter (0.15f));
                    g.drawText (cell, x + 4, rowY + 3, colW - 8, 18, juce::Justification::centredLeft, true);
                    if (c > 0)
                    {
                        g.setColour (kTableBorder.withAlpha (0.6f));
                        g.drawVerticalLine (x, (float) rowY, (float) rowY + 22.0f);
                    }
                    x += colW;
                }
                rowY += 22;
            };
            drawRow (b.tableHeaders, true);
            for (const auto& row : b.tableRows)
                drawRow (row, false);
            break;
        }
        case BlockKind::paragraph:
        default:
            paintParagraph (g, b.text, kPadX, y, innerW, 12.5f, kText);
            break;
    }
}

struct LayoutCache
{
    juce::String markdown;
    int widthPx = 0;
    int height = 0;
};

static LayoutCache layoutCache;

} // namespace

LayoutResult layout (const juce::String& markdown, const int widthPx)
{
    LayoutResult r;
    if (markdown.isEmpty() || widthPx <= 0)
        return r;

    layoutCache.markdown = markdown;
    layoutCache.widthPx = widthPx;

    const auto blocks = parseMarkdown (markdown);
    int y = kPadY;
    for (const auto& b : blocks)
        y += measureBlock (b, widthPx);

    layoutCache.height = y + kPadY;
    r.totalHeight = layoutCache.height;
    return r;
}

void paint (juce::Graphics& g, const juce::String& markdown, const int widthPx, const int yOrigin)
{
    if (markdown.isEmpty() || widthPx <= 0)
        return;

    const auto blocks = parseMarkdown (markdown);
    int y = yOrigin + (yOrigin > 0 ? 4 : kPadY);
    for (const auto& b : blocks)
    {
        paintBlock (g, b, widthPx, y);
        y += measureBlock (b, widthPx);
    }
}
} // namespace BuilderMarkdownRenderer
