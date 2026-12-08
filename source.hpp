#ifndef SOURCE_HPP
#define SOURCE_HPP
#include <cstddef>

namespace qs
{
  template < class K >
  class Source
  {
  public:
    Source(size_t id, K distLaw);

  private:
    size_t id_;
    size_t bidGenerated_;
    K distLaw_;
  };
}

template < class K >
qs::Source< K >::Source(size_t id, K distLaw):
  id_(id),
  bidGenerated_(0),
  distLaw_(distLaw)
{}

#endif
