// SPDX-FileCopyrightText: 2026 Reion Wong <reionwong@gmail.com>
// SPDX-FileCopyrightText: 2026 vinicius
// SPDX-License-Identifier: BSD-3-Clause

#include "ui/window.h"

#include <chrono>
#include <cmath>

#include "base/event_loop.h"
#include "ui/application.h"
#include "ui/view.h"

namespace cutefish::ui {

namespace {

// A finger that moved less is still pressing what it came down on.
constexpr double kTouchSlop = 10;
// A drag this much more along one axis than the other is only along that one.
constexpr double kAxisRatio = 2.5;
// A finger that stays this long where it came down asks for the context menu.
constexpr auto kLongPress = std::chrono::milliseconds(500);

} // namespace

// The first touch point drives the pointer as synthesized mouse events, until
// it drags something that scrolls or stays down for a right click; the others
// are not taken.
void Window::handleTouchDown(int32_t id, double x, double y)
{
    if (m_touchId >= 0)
        return;
    m_touchId = id;
    m_touchStart = {x, y};
    m_touchDragDecided = false;
    m_touchScrolling = false;
    m_touchHeld = false;
    m_pointerDevice = PointerDevice::TouchScreen;
    handlePointerEnter(x, y);
    handlePointerButton(MouseButton::Left, true, m_modifiers);
    m_touchHoldTimer = Application::instance()->loop().startTimer(
        kLongPress, false, [self = std::weak_ptr<Window*>(m_self)] {
            if (const auto window = self.lock()) {
                (*window)->m_touchHoldTimer = 0;
                (*window)->handleTouchHold();
            }
        });
}

void Window::stopTouchHold()
{
    if (m_touchHoldTimer) {
        Application::instance()->loop().stopTimer(m_touchHoldTimer);
        m_touchHoldTimer = 0;
    }
}

void Window::handleTouchHold()
{
    stopTouchHold();
    if (m_touchId < 0 || m_touchDragDecided || m_touchHeld)
        return;
    if (m_pressed && m_pressed->dragsWithTouch())
        return;
    // The press it began with clicks nothing; the rest of the touch is the right button's.
    releaseTouchPress();
    m_touchHeld = true;
    handlePointerEnter(m_touchStart.x, m_touchStart.y);
    handlePointerButton(MouseButton::Right, true, m_modifiers);
    handlePointerButton(MouseButton::Right, false, m_modifiers);
}

void Window::handleTouchMotion(int32_t id, double x, double y)
{
    if (id != m_touchId || m_touchHeld)
        return;
    if (m_touchScrolling) {
        scrollByTouch({x, y});
        return;
    }
    if (!m_touchDragDecided && std::hypot(x - m_touchStart.x, y - m_touchStart.y) >= kTouchSlop) {
        m_touchDragDecided = true;
        stopTouchHold();
        if (beginTouchScroll({x, y}))
            return;
    }
    handlePointerMotion(x, y);
}

void Window::handleTouchUp(int32_t id)
{
    if (id != m_touchId)
        return;
    stopTouchHold();
    if (m_touchScrolling) {
        endTouchScroll();
        return;
    }
    if (!m_touchHeld)
        handlePointerButton(MouseButton::Left, false, m_modifiers);
    // A finger leaves no hover behind.
    handlePointerLeave();
    m_touchHeld = false;
    m_touchId = -1;
    m_pointerDevice = PointerDevice::TouchPad;
}

void Window::handleTouchCancel()
{
    if (m_touchId < 0)
        return;
    stopTouchHold();
    if (m_touchScrolling) {
        endTouchScroll();
        return;
    }
    if (m_touchHeld)
        handlePointerLeave();
    else
        releaseTouchPress();
    m_touchHeld = false;
    m_touchId = -1;
    m_pointerDevice = PointerDevice::TouchPad;
}

void Window::releaseTouchPress()
{
    // As an ungrab: the release lands nowhere, so nothing is clicked.
    m_pointer = {-1e9, -1e9};
    handlePointerButton(MouseButton::Left, false, m_modifiers);
    handlePointerLeave();
}

bool Window::beginTouchScroll(PointF position)
{
    if (m_pressed && m_pressed->dragsWithTouch())
        return false;
    PointF moved = position - m_touchStart;
    if (std::abs(moved.x) > kAxisRatio * std::abs(moved.y))
        moved.y = 0;
    else if (std::abs(moved.y) > kAxisRatio * std::abs(moved.x))
        moved.x = 0;

    // The content follows the finger, as it follows two on a touchpad.
    ScrollEvent event;
    event.deltaX = -moved.x;
    event.deltaY = -moved.y;
    event.precise = true;
    event.modifiers = m_modifiers;
    m_scrollTarget = nullptr;
    handlePointerScroll(event);
    if (!m_scrollTarget)
        return false;

    releaseTouchPress();
    m_touchScrolling = true;
    m_touchLast = position;
    return true;
}

void Window::scrollByTouch(PointF position)
{
    ScrollEvent event;
    event.deltaX = m_touchLast.x - position.x;
    event.deltaY = m_touchLast.y - position.y;
    event.precise = true;
    event.modifiers = m_modifiers;
    m_touchLast = position;
    handlePointerScroll(event);
}

void Window::endTouchScroll()
{
    // The view coasts on from the stop, as after a touchpad gesture.
    ScrollEvent event;
    event.precise = true;
    event.stop = true;
    event.modifiers = m_modifiers;
    handlePointerScroll(event);
    m_touchScrolling = false;
    m_touchId = -1;
    m_pointerDevice = PointerDevice::TouchPad;
}

} // namespace cutefish::ui
