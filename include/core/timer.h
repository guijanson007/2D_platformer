#pragma once

namespace Game
{
    class Timer
    {
    private:
        float m_length;
        float m_time = 0.0f;
        bool m_timeout = false;

    public:
        explicit Timer(float length) : m_length(length) {}

        bool step(float deltaTime)
        {
            if (m_length <= 0.0f)
            {
                return false;
            }

            m_time += deltaTime;
            if (m_time >= m_length)
            {
                m_time -= m_length;
                m_timeout = true;
                return true;
            }
            return false;
        }

        [[nodiscard]] bool isTimeout() const { return m_timeout; }
        [[nodiscard]] float getTime() const { return m_time; }
        [[nodiscard]] float getLength() const { return m_length; }
        void reset()
        {
            m_time = 0.0f;
            m_timeout = false;
        }
    };
} // namespace Game
