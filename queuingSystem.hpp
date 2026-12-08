#ifndef QUEUINGSYSTEM_HPP
#define QUEUINGSYSTEM_HPP
#include <list>
#include <cstddef>
#include <vector>
#include "bid.hpp"
#include "device.hpp"
#include "event.hpp"
#include "source.hpp"

namespace qs
{
  template< class K, class M >
  class QueuingSystem
  {
  public:
    QueuingSystem(size_t srcNum, size_t buffSize, size_t deviceNum, K stcDistLaw, M dvcDistLaw);
  private:
    std::list< Event > eventsList_;

    std::vector< Source< K > > sourceList_;
    std::vector< Device< M > > deviceList_;

    Buffer buff_;
  };

  template< class K, class M >
  QueuingSystem< K, M >::QueuingSystem(size_t srcNum, size_t buffSize, size_t deviceNum, K srcDistLaw, M dvcDistLaw):
    eventsList_(),
    sourceList(srcNum),
    deviceList_(deviceNum),
    buff_()
  {
    for (size_t i = 0; i < srcNum; ++i)
    {
      sourceList[i](i + 1, srcDistLaw);
    }

    for (size_t i = 0; i < deviceNum; ++i)
    {
      sourceList[i](i + 1, dvcDistLaw);
    }

    eventsList_.push_back({SimulationStart, 0, 0, 0});
  }
}

#endif
