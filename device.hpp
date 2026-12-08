#ifndef DEVICE_HPP
#define DEVICE_HPP
#include "bid.hpp"

namespace qs
{
  template< class M >
  class Device
  {
  public:
    Device(size_t id, M distLaw);
  private:
    size_t id_;
    M distLaw_;

    std::optional< Bid > currentBid_;
  };
}

template< class M >
qs::Device< M >::Device(size_t id, M distLaw):
  id_(id),
  distLaw_(distLaw)
{}

#endif
