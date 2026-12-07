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

#include "animatedtext.h"

#include "game.h"
#include "gameconfig.h"
#include "map.h"
#include "framework/core/eventdispatcher.h"
#include "framework/core/graphicalapplication.h"
#include <framework/graphics/fontmanager.h>

AnimatedText::AnimatedText()
{
    m_cachedText.setFont(g_gameConfig.getAnimatedTextFont());
    m_cachedText.setAlign(Fw::AlignLeft);
}

// Vandora 2026-12-07: egen text (se animatedtext.h)
void AnimatedText::vandoraSetup(const Color& color, const uint8_t flags, const uint16_t durationMs, const int rise, const uint32_t followId, const std::string_view font)
{
    m_vandora = true;
    m_color = color;
    m_vFlags = flags;
    m_vDuration = std::clamp<uint16_t>(durationMs, 100, 60000);
    m_vRise = std::clamp(rise, 0, 200);
    m_vFollow = followId;
    if (!font.empty()) {
        if (const auto& f = g_fonts.getFont(font))
            m_cachedText.setFont(f);
    }
}

void AnimatedText::drawText(const Point& dest, const Rect& visibleRect)
{
    if (m_vandora) {
        const float scale = g_app.getAnimatedTextScale();
        const float tf = m_vDuration;
        const float t = std::min<float>(m_animationTimer.ticksElapsed(), tf);
        const auto& vSize = m_cachedText.getTextSize();

        Point p = dest;
        p.x += (24.f / scale - (vSize.width() / 2.f));
        p.y += (8.f / scale);
        if (m_vFlags & 1)
            p.y -= static_cast<int>(m_vRise * scale * t / tf);
        p += m_offset;

        if (!visibleRect.contains({ p, vSize }))
            return;

        p.scale(scale);

        float alpha = m_color.aF();
        if ((m_vFlags & 4) && t < tf * 0.2f)
            alpha *= t / (tf * 0.2f);
        if ((m_vFlags & 2) && t > tf * 0.4f)
            alpha *= std::max(0.f, 1.f - (t - tf * 0.4f) / (tf * 0.6f));

        Color color = m_color;
        color.setAlpha(alpha);
        m_cachedText.draw(Rect{ p, vSize }, color);
        return;
    }

    const float tf = g_gameConfig.getAnimatedTextDuration(),
        tftf = g_gameConfig.getAnimatedTextDuration() * g_gameConfig.getAnimatedTextDuration();

    const auto& textSize = m_cachedText.getTextSize();
    const float t = m_animationTimer.ticksElapsed();

    Point p = dest;
    p.x += (24.f / g_app.getAnimatedTextScale() - (textSize.width() / 2.f));
    if (g_game.getFeature(Otc::GameDiagonalAnimatedText)) {
        p.x -= (4 * g_app.getAnimatedTextScale() * t / tf) + (8 * g_app.getAnimatedTextScale() * t * t / tftf);
    }

    p.y += ((8.f / g_app.getAnimatedTextScale()) + ((-48.f * g_app.getAnimatedTextScale() * t) / tf));
    p += m_offset;

    if (!visibleRect.contains({ p, textSize }))
        return;

    p.scale(g_app.getAnimatedTextScale());

    const Rect& rect{ p, textSize };
    const float t0 = tf / 1.2;

    Color color = m_color;
    if (t > t0) {
        color.setAlpha(1 - (t - t0) / (tf - t0));
    }

    m_cachedText.draw(rect, color);
}

void AnimatedText::onAppear()
{
    m_animationTimer.restart();

    if (m_vandora) { // Vandora 2026-12-07: egen tid
        g_textDispatcher.scheduleEvent([self = asAnimatedText()] { g_map.removeAnimatedText(self); }, m_vDuration);
        return;
    }

    uint16_t textDuration = g_gameConfig.getAnimatedTextDuration();
    if (g_app.mustOptimize())
        textDuration /= 2;

    // schedule removal
    g_textDispatcher.scheduleEvent([self = asAnimatedText()] { g_map.removeAnimatedText(self); }, textDuration);
}

bool AnimatedText::merge(const AnimatedTextPtr& other)
{
    if (m_vandora || other->isVandora()) // Vandora 2026-12-07: egna texter slas aldrig ihop
        return false;

    if (other->getColor() != m_color)
        return false;

    if (other->getCachedText().getFont() != m_cachedText.getFont())
        return false;

    if (m_animationTimer.ticksElapsed() > g_gameConfig.getAnimatedTextDuration() / 2.5)
        return false;

    try {
        const int number = stdext::safe_cast<int>(m_cachedText.getText());
        const int otherNumber = stdext::safe_cast<int>(other->getCachedText().getText());
        m_cachedText.setText(fmt::format("{}", number + otherNumber));
        return true;
    } catch (...) {
        return false;
    }
}