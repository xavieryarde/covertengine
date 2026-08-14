#pragma once
#include <functional>
#include <memory>
#include <unordered_map>
#include "ce/ce_types.hpp"

namespace ce::platform
{

    class Input
    {
    public:
        virtual ~Input() = default;

        void bindKeyHeld(Key key, std::function<void(float)> fn) { m_heldMap[key] = std::move(fn); }
        void bindKeyPressed(Key key, std::function<void()> fn) { m_pressedMap[key] = std::move(fn); }
        void bindKeyReleased(Key key, std::function<void()> fn) { m_releasedMap[key] = std::move(fn); }

        virtual void update(float dt) = 0;

        void flush() { m_releasedMap.clear(); }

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

    protected:
        Input() = default;

        std::unordered_map<Key, std::function<void(float)>> m_heldMap;
        std::unordered_map<Key, std::function<void()>> m_pressedMap;
        std::unordered_map<Key, std::function<void()>> m_releasedMap;
    };

    /**
     * @brief Factory function for creating an input instance.
     * @return A unique pointer to the input instance.
     */
    [[nodiscard]] std::unique_ptr<Input> createInput();
}