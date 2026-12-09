#ifndef TIMEUTILS_HPP
#define TIMEUTILS_HPP

#include <cstddef>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace qs::detail
{
    template<class T>
    size_t toPositiveTicks(T value)
    {
        long double time = static_cast<long double>(value);

        if (!std::isfinite(time) || time < 0)
        {
            throw std::invalid_argument(
                "Invalid time interval"
            );
        }

        time = std::round(time);

        if (time < 1)
        {
            return 1;
        }

        if (time >= static_cast<long double>(
                std::numeric_limits<size_t>::max()))
        {
            throw std::overflow_error(
                "Time interval overflow"
            );
        }

        return static_cast<size_t>(time);
    }

    inline size_t addTime(
        size_t currentTime,
        size_t interval
    )
    {
        if (interval >
            std::numeric_limits<size_t>::max() - currentTime)
        {
            throw std::overflow_error(
                "Simulation time overflow"
            );
        }

        return currentTime + interval;
    }
}

#endif