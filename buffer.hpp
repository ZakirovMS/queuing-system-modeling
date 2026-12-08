#ifndef BUFFER_HPP
#define BUFFER_HPP
#include <cstddef>
#include <vector>
#include "bid.hpp"

namespace qs
{
  using BuffIter = std::vector< std::optional< Bid > >::iterator;
  using CBuffIter = std::vector< std::optional< Bid > >::const_iterator;

  class Buffer
  {
  public:
    Buffer(size_t size);

    bool empty() const;
    bool full() const;
    BuffIter findLowestPriority();

    void insert(Bid & bid);

    std::optional< Bid > remove(BuffIter it);
    std::optional< Bid > getPriorityBid();

    size_t getPackageSize(size_t id);
  private:
    std::vector< std::optional< Bid > > body_;
  };
}

#endif
