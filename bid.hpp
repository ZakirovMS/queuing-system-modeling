#ifndef BID_HPP
#define BID_HPP

#include <optional>
#include <cstddef>

namespace qs
{
    struct Bid
    {
        size_t sourceId_;
        size_t sourceNumber_;

        size_t generatrionTime_;

        std::optional<size_t> startHandlingTime_;
        std::optional<size_t> endHandlingTime_;
        std::optional<size_t> rejectionTime_;
    };
}

#endif