#pragma once
#include <functional>
#include <memory>
#include <unordered_map>

#if defined(CE_PLATFORM_DESKTOP)
    #include <platform/desktop/ce_desktop_input.hpp>
#endif

namespace ce::platform
{
    enum class Key
    {
        Unknown,
        W, A, S, D,
        Up, Down, Left, Right,
        Space, Escape, Return,
        LeftShift, LeftCtrl,
    };

    struct InputCallbacks
    {
        std::function<void()> onQuit;
        std::function<void(int, int)> onWindowResized;
    };

    class Input
    {
    public:
        virtual ~Input() = default;

        virtual void processEvents(bool& isRunning) = 0;

        void bindKeyHeld(Key key, std::function<void(float)> fn) { m_heldMap[key] = std::move(fn); }
        void bindKeyPressed(Key key, std::function<void()> fn) { m_pressedMap[key] = std::move(fn); }
        void bindKeyReleased(Key key, std::function<void()> fn) { m_releasedMap[key] = std::move(fn); }

        virtual void update(float dt) = 0;

        void flush() { m_releasedMap.clear(); }

        void setCallbacks(const InputCallbacks& callbacks) { m_callbacks = callbacks; }

    protected:
        Input() = default;

        void onKeyDown(Key key)
        {
            auto it = m_pressedMap.find(key);
            if (it != m_pressedMap.end() && it->second)
                it->second();
        }

        void onKeyUp(Key key)
        {
            auto it = m_releasedMap.find(key);
            if (it != m_releasedMap.end() && it->second)
                it->second();
        }

        InputCallbacks m_callbacks;

        std::unordered_map<Key, std::function<void(float)>> m_heldMap;
        std::unordered_map<Key, std::function<void()>> m_pressedMap;
        std::unordered_map<Key, std::function<void()>> m_releasedMap;
    };

    /**
     * @brief Factory function for creating an Input instance.
     * @return A unique pointer to the Input instance.
     */
    [[nodiscard]] std::unique_ptr<Input> createInput()
    {
    #if defined(CE_PLATFORM_DESKTOP)
        return std::make_unique<DesktopInput>();
    #endif
    }
}