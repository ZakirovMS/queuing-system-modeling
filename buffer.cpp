#include "buffer.hpp"
#include "bid.hpp"

#include <algorithm>
#include <limits>
#include <utility>


qs::Buffer::Buffer(size_t size):
    body_(size)
{}


bool qs::Buffer::empty() const
{
    for (const auto& bid : body_)
    {
        if (bid.has_value())
        {
            return false;
        }
    }

    return true;
}


bool qs::Buffer::full() const
{
    for (const auto& bid : body_)
    {
        if (!bid.has_value())
        {
            return false;
        }
    }

    return true;
}


size_t qs::Buffer::size() const noexcept
{
    return body_.size();
}


std::optional<qs::Bid> qs::Buffer::insert(Bid& bid)
{
    // Поиск первого свободного места.

    for (auto it = body_.begin(); it != body_.end(); ++it)
    {
        if (!it->has_value())
        {
            *it = std::move(bid);
            return std::nullopt;
        }
    }

    // Свободных мест нет.
    // Ищем заявку с наименьшим приоритетом.

    auto it = findLowestPriority();

    const size_t rejectionTime = bid.generatrionTime_;

    // Нулевая ёмкость либо отсутствие заявок для вытеснения.

    if (it == body_.end())
    {
        Bid rejectedBid = std::move(bid);

        rejectedBid.rejectionTime_ = rejectionTime;

        return rejectedBid;
    }

    // Извлекаем вытесняемую заявку.

    Bid rejectedBid = std::move(it->value());

    rejectedBid.rejectionTime_ = rejectionTime;

    // На её место помещаем новую заявку.

    *it = std::move(bid);

    return rejectedBid;
}


std::optional<qs::Bid> qs::Buffer::remove(BuffIter it)
{
    if (it == body_.end() || !it->has_value())
    {
        return std::nullopt;
    }

    Bid result = std::move(it->value());

    it->reset();

    return result;
}


qs::BuffIter qs::Buffer::findLowestPriority()
{
    size_t srcId = 0;
    size_t timeGen = 0;
    size_t sourceNumber = 0;

    bool found = false;

    qs::BuffIter result = body_.end();

    for (auto it = body_.begin(); it != body_.end(); ++it)
    {
        if (!it->has_value())
        {
            continue;
        }

        const Bid& bid = it->value();

        if (
            !found ||
            bid.sourceId_ > srcId ||
            (
                bid.sourceId_ == srcId &&
                bid.generatrionTime_ > timeGen
            ) ||
            (
                bid.sourceId_ == srcId &&
                bid.generatrionTime_ == timeGen &&
                bid.sourceNumber_ > sourceNumber
            )
        )
        {
            srcId = bid.sourceId_;
            timeGen = bid.generatrionTime_;
            sourceNumber = bid.sourceNumber_;

            result = it;
            found = true;
        }
    }

    return result;
}


std::optional<qs::BidPackage>
qs::Buffer::findHighestPriorityPackage() const
{
    size_t highestPrioritySource =
        std::numeric_limits<size_t>::max();

    size_t maxSourceNumber = 0;

    bool found = false;

    for (const auto& bid : body_)
    {
        if (!bid.has_value())
        {
            continue;
        }

        if (
            !found ||
            bid->sourceId_ < highestPrioritySource
        )
        {
            highestPrioritySource = bid->sourceId_;
            maxSourceNumber = bid->sourceNumber_;

            found = true;
        }
        else if (bid->sourceId_ == highestPrioritySource)
        {
            maxSourceNumber = std::max(
                maxSourceNumber,
                bid->sourceNumber_
            );
        }
    }

    if (!found)
    {
        return std::nullopt;
    }

    return BidPackage{
        highestPrioritySource,
        maxSourceNumber
    };
}


std::optional<qs::Bid>
qs::Buffer::removeFromPackage(const BidPackage& package)
{
    BuffIter selected = body_.end();

    for (auto it = body_.begin(); it != body_.end(); ++it)
    {
        if (!it->has_value())
        {
            continue;
        }

        const Bid& bid = it->value();

        if (
            bid.sourceId_ != package.sourceId_ ||
            bid.sourceNumber_ > package.maxSourceNumber_
        )
        {
            continue;
        }

        if (
            selected == body_.end() ||
            bid.sourceNumber_ <
                selected->value().sourceNumber_
        )
        {
            selected = it;
        }
    }

    return remove(selected);
}


size_t qs::Buffer::getPackageSize(
    const BidPackage& package
) const
{
    size_t result = 0;

    for (const auto& bid : body_)
    {
        if (
            bid.has_value() &&
            bid->sourceId_ == package.sourceId_ &&
            bid->sourceNumber_ <= package.maxSourceNumber_
        )
        {
            ++result;
        }
    }

    return result;
}


bool qs::Buffer::containsPackage(
    const BidPackage& package
) const
{
    return getPackageSize(package) != 0;
}


const std::vector<std::optional<qs::Bid>>&
qs::Buffer::getBody() const noexcept
{
    return body_;
}
