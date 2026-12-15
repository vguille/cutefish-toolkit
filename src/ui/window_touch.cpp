// SPDX-FileCopyrightText: 2026 Reion Wong <reionwong@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause

#include "ui/window.h"

namespace cutefish::ui {

// The first touch point drives the pointer as synthesized mouse events; the
// others are not taken.
void Window::handleTouchDown(int32_t id, double x, double y)
{
    if (m_touchId >= 0)
        return;
    m_touchId = id;
    m_pointerDevice = PointerDevice::TouchScreen;
    handlePointerEnter(x, y);
    handlePointerButton(MouseButton::Left, true, m_modifiers);
}

void Window::handleTouchMotion(int32_t id, double x, double y)
{
    if (id != m_touchId)
        return;
    handlePointerMotion(x, y);
}

void Window::handleTouchUp(int32_t id)
{
    if (id != m_touchId)
        return;
    handlePointerButton(MouseButton::Left, false, m_modifiers);
    // A finger leaves no hover behind.
    handlePointerLeave();
    m_touchId = -1;
    m_pointerDevice = PointerDevice::TouchPad;
}

void Window::handleTouchCancel()
{
    if (m_touchId < 0)
        return;
    // As an ungrab: the release lands nowhere, so nothing is clicked.
    m_pointer = {-1e9, -1e9};
    handlePointerButton(MouseButton::Left, false, m_modifiers);
    handlePointerLeave();
    m_touchId = -1;
    m_pointerDevice = PointerDevice::TouchPad;
}

} // namespace cutefish::ui
