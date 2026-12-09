#ifndef SOURCE_HPP
#define SOURCE_HPP

#include <cstddef>
#include <cstdint>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>

#include "bid.hpp"
#include "timeUtils.hpp"

namespace qs
{
    template<class K>
    class Source
    {
    public:

        Source(
            size_t id,
            K distLaw,
            uint64_t seed = 5489u
        );

        Bid generateBid(size_t currentTime);

        size_t generateNextInterval();

        size_t getId() const noexcept;

        size_t getGeneratedCount() const noexcept;


    private:

        size_t id_;

        size_t bidGenerated_;

        K distLaw_;

        std::mt19937_64 generator_;
    };
}


template<class K>
qs::Source<K>::Source(
    size_t id,
    K distLaw,
    uint64_t seed
):
    id_(id),
    bidGenerated_(0),
    distLaw_(std::move(distLaw)),
    generator_(seed ^ (static_cast<uint64_t>(id) * 0x9E3779B97F4A7C15ULL) ^ 0x535243ULL)
{
    if (id_ == 0)
    {
        throw std::invalid_argument(
            "Source ID cannot be zero"
        );
    }
}


template<class K>
qs::Bid qs::Source<K>::generateBid(
    size_t currentTime
)
{
    if (bidGenerated_ == std::numeric_limits<size_t>::max())
    {
        throw std::overflow_error(
            "Bid number overflow"
        );
    }

    ++bidGenerated_;

    Bid bid{};

    bid.sourceId_ = id_;
    bid.sourceNumber_ = bidGenerated_;
    bid.generatrionTime_ = currentTime;

    return bid;
}


template<class K>
size_t qs::Source<K>::generateNextInterval()
{
    return detail::toPositiveTicks(
        distLaw_(generator_)
    );
}


template<class K>
size_t qs::Source<K>::getId() const noexcept
{
    return id_;
}


template<class K>
size_t qs::Source<K>::getGeneratedCount() const noexcept
{
    return bidGenerated_;
}

#endif
