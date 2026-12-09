#ifndef BUFFER_HPP
#define BUFFER_HPP

#include <cstddef>
#include <vector>
#include <optional>

#include "bid.hpp"

namespace qs
{
    using BuffIter = std::vector<std::optional<Bid>>::iterator;

    using CBuffIter = std::vector<std::optional<Bid>>::const_iterator;


    struct BidPackage
    {
        size_t sourceId_;
        size_t maxSourceNumber_;
    };


    class Buffer
    {
    public:

        explicit Buffer(size_t size);

        bool empty() const;
        bool full() const;

        size_t size() const noexcept;

        std::optional<Bid> insert(Bid& bid);

        std::optional<Bid> remove(BuffIter it);

        BuffIter findLowestPriority();

        std::optional<BidPackage> findHighestPriorityPackage() const;

        std::optional<Bid> removeFromPackage(const BidPackage& package);

        size_t getPackageSize(const BidPackage& package) const;

        bool containsPackage(const BidPackage& package) const;

        const std::vector<std::optional<Bid>>& getBody() const noexcept;


    private:
        std::vector<std::optional<Bid>> body_;
    };
}

#endif
