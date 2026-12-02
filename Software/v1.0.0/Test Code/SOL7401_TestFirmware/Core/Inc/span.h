#ifndef SOLDERED_SPAN_H
#define SOLDERED_SPAN_H

#if __cplusplus <= 201703L
#include <cstddef>
#include <utility>

namespace std
{
    template<class T> class span
    {
    public:
        constexpr span() noexcept
            : m_data(nullptr), m_size(0)
        {}

        constexpr span(T* data, size_t size)
            : m_data(data),
              m_size(size)
        {}

        template <typename Container> constexpr span(Container& c)
            : m_data(c.data()), m_size(c.size())
        {}

        template <typename Container> constexpr span(const Container& c)
            : m_data(c.data()), m_size(c.size())
        {}

        template <std::size_t N> constexpr span(T (&arr)[N])
            : m_data(arr),
              m_size(N)
        {}

        span(const std::pair<T*, size_t> params)
            : m_data(params.first),
              m_size(params.second)
        {}

        bool empty() const
        {
            return m_size == 0 || m_data == nullptr;
        }

        T& operator [](int index)
        {
            return m_data[index];
        }

        const T& operator [](int index) const
        {
            return m_data[index];
        }

        T* data() const
        {
            return m_data;
        }

        size_t size() const
        {
            return m_size;
        }

        span subspan(size_t pos) const
        {
            return span(m_data + pos, m_size - pos);
        }

    private:
        T*     m_data;
        size_t m_size;
    };
}
#else
    #include <span>
#endif

#endif
