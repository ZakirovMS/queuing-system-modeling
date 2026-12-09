#ifndef DEVICE_HPP
#define DEVICE_HPP

#include <cstddef>
#include <cstdint>
#include <optional>
#include <random>
#include <stdexcept>
#include <utility>

#include "bid.hpp"
#include "timeUtils.hpp"

namespace qs
{
    template<class M>
    class Device
    {
    public:

        Device(
            size_t id,
            M distLaw,
            uint64_t seed = 5489u
        );

        bool isFree() const noexcept;

        size_t getId() const noexcept;

        size_t startHandling(
            Bid bid,
            size_t currentTime
        );

        Bid finishHandling(size_t currentTime);

        size_t getTotalBusyTime() const noexcept;

        const std::optional<Bid>&
            getCurrentBid() const noexcept;


    private:

        size_t id_;

        M distLaw_;

        std::mt19937_64 generator_;

        std::optional<Bid> currentBid_;

        size_t totalBusyTime_;
    };
}


template<class M>
qs::Device<M>::Device(
    size_t id,
    M distLaw,
    uint64_t seed
):
    id_(id),
    distLaw_(std::move(distLaw)),
    generator_(
        seed ^
        (
            static_cast<uint64_t>(id) *
            0x9E3779B97F4A7C15ULL
        ) ^
        0x445643ULL
    ),
    currentBid_(std::nullopt),
    totalBusyTime_(0)
{
    if (id_ == 0)
    {
        throw std::invalid_argument(
            "Device ID cannot be zero"
        );
    }
}


template<class M>
bool qs::Device<M>::isFree() const noexcept
{
    return !currentBid_.has_value();
}


template<class M>
size_t qs::Device<M>::getId() const noexcept
{
    return id_;
}


template<class M>
size_t qs::Device<M>::startHandling(
    Bid bid,
    size_t currentTime
)
{
    if (!isFree())
    {
        throw std::logic_error(
            "Device is already busy"
        );
    }

    size_t handlingTime =
        detail::toPositiveTicks(
            distLaw_(generator_)
        );

    size_t endTime =
        detail::addTime(currentTime, handlingTime);

    bid.startHandlingTime_ = currentTime;
    bid.endHandlingTime_ = endTime;

    currentBid_ = std::move(bid);

    return endTime;
}


template<class M>
qs::Bid qs::Device<M>::finishHandling(
    size_t currentTime
)
{
    if (isFree())
    {
        throw std::logic_error(
            "Device is not busy"
        );
    }

    if (
        !currentBid_->startHandlingTime_.has_value() ||
        !currentBid_->endHandlingTime_.has_value()
    )
    {
        throw std::logic_error(
            "Invalid bid handling times"
        );
    }

    if (
        currentTime !=
        currentBid_->endHandlingTime_.value()
    )
    {
        throw std::logic_error(
            "Incorrect device release time"
        );
    }

    size_t busyTime =
        currentTime -
        currentBid_->startHandlingTime_.value();

    totalBusyTime_ =
        detail::addTime(totalBusyTime_, busyTime);

    Bid result = std::move(currentBid_.value());

    currentBid_.reset();

    return result;
}


template<class M>
size_t qs::Device<M>::getTotalBusyTime() const noexcept
{
    return totalBusyTime_;
}


template<class M>
const std::optional<qs::Bid>&
qs::Device<M>::getCurrentBid() const noexcept
{
    return currentBid_;
}

#endif
