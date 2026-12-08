#ifndef BID_HPP
#define BID_HPP
#include <optional>

namespace qs
{
  struct Bid
  {
    size_t sourceId_;
    size_t sourceNumber_;

    size_t arrivalTime_;

    std::optional< size_t > serviceStartTime_;
    std::optional< size_t > serviceDuration_;
    std::optional< size_t > serviceEndTime_;
  };
}

#endif
