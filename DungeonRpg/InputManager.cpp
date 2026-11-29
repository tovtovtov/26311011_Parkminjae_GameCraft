#include "InputManager.h"
#include "glc2d.h"

InputManager::InputManager()
    : m_keyboard(nullptr)
{
}

void InputManager::Update()
{
    m_keyboard = g2_GetKeyboard();
}

bool InputManager::IsDown(int key) const
{
    if (m_keyboard == nullptr || key < 0 || key >= 256)
    {
        return false;
    }

    return m_keyboard[key] == EINPUT_DOWN;
}

bool InputManager::IsPress(int key) const
{
    if (m_keyboard == nullptr || key < 0 || key >= 256)
    {
        return false;
    }

    return m_keyboard[key] == EINPUT_PRESS;
}

bool InputManager::IsUp(int key) const
{
    if (m_keyboard == nullptr || key < 0 || key >= 256)
    {
        return false;
    }

    return m_keyboard[key] == EINPUT_UP;
}

int InputManager::GetMouseX() const
{
    return g2_GetMouseX();
}

int InputManager::GetMouseY() const
{
    return g2_GetMouseY();
}

bool InputManager::IsMouseDown(int button) const
{
    if (button < 0 || button >= MAX_INPUT_BTN)
        return false;

    return g2_GetMouseEvent(button) == EINPUT_DOWN;
}

bool InputManager::IsMousePress(int button) const
{
    if (button < 0 || button >= MAX_INPUT_BTN)
        return false;

    return g2_GetMouseEvent(button) == EINPUT_PRESS;
}
