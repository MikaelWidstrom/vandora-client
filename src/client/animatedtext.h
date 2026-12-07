/*
 * Copyright (c) 2010-2026 OTClient <https://github.com/edubart/otclient>
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

#pragma once

#include "declarations.h"

#include "framework/core/timer.h"
#include <framework/graphics/cachedtext.h>
#include <framework/luaengine/luaobject.h>

// @bindclass
class AnimatedText final : public LuaObject
{
public:
    AnimatedText();
    AnimatedText(const std::string_view text, const int color) : AnimatedText() {
        setText(text);
        setColor(color);
    }

    void drawText(const Point& dest, const Rect& visibleRect);

    void onAppear();

    void setColor(const int color) { m_color = Color::from8bit(color); }
    void setText(const std::string_view text) { m_cachedText.setText(text); }
    void setOffset(const Point& offset) { m_offset = offset; }

    Color getColor() { return m_color; }
    const CachedText& getCachedText() const { return m_cachedText; }
    Point getOffset() { return m_offset; }
    Timer getTimer() const { return m_animationTimer; }
    std::string getText() { return m_cachedText.getText(); }

    bool merge(const AnimatedTextPtr& other);
    Position getPosition() const { return m_position; }
    void setPosition(const Position& position) { m_position = position; }

    AnimatedTextPtr asAnimatedText() { return static_self_cast<AnimatedText>(); }

    // Vandora 2026-12-07: egen text fran servern (Lua: vandoraAnimatedText, opcode 126).
    // flags: 1 = flyter uppat, 2 = tonar ut, 4 = tonar in. Utan flaggor star texten still hela tiden.
    void vandoraSetup(const Color& color, uint8_t flags, uint16_t durationMs, int rise, uint32_t followId, std::string_view font);
    bool isVandora() const { return m_vandora; }
    uint32_t getVandoraFollow() const { return m_vFollow; }

private:
    Color m_color{ Color::white };
    Timer m_animationTimer;
    CachedText m_cachedText;
    Point m_offset;
    Position m_position;

    // Vandora 2026-12-07
    bool m_vandora{ false };
    uint8_t m_vFlags{ 0 };
    uint16_t m_vDuration{ 0 };
    int m_vRise{ 48 };
    uint32_t m_vFollow{ 0 };
};
