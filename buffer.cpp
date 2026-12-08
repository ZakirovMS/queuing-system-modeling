#include "buffer.hpp"
#include "bid.hpp"
#include <limits>

qs::Buffer::Buffer(size_t size):
  body_(size)
{}

bool qs::Buffer::empty() const
{
  for (auto it = body_.begin(); it != body_.end(); ++it)
  {
    if (it->has_value() == false)
    {
      return false;
    }
  }

  return true;
}

bool qs::Buffer::full() const
{
  for (auto it = body_.begin(); it != body_.end(); ++it)
  {
    if (it->has_value() == false)
    {
      return false;
    }
  }

  return true;
}

void qs::Buffer::insert(Bid & bid)
{
  if (full())
  {
    qs::BuffIter rejBid = findLowestPriority();
    rejBid->value().rejectionTime_ = bid.generatrionTime_;
    *rejBid = bid;
    return;
  }

  for (qs::BuffIter it = body_.begin(); it != body_.end(); ++it)
  {
    if (it->has_value() == false)
    {
      *it = bid;
      break;
    }
  }
}

std::optional< qs::Bid > qs::Buffer::remove(BuffIter it)
{

}

qs::BuffIter qs::Buffer::findLowestPriority()
{
  size_t srcId = std::numeric_limits< size_t >::max();
  size_t timeGen = 0;
  qs::BuffIter result = body_.end();

  for (auto it = body_.begin(); it != body_.end(); ++it)
  {
    if (it->value().sourceId_ < srcId)
    {
      srcId = it->value().sourceId_;
      timeGen = it->value().generatrionTime_;
      result = it;
    }
    else if (it->value().sourceId_ == srcId)
    {
      if (it->value().generatrionTime_ > timeGen)
      {
        timeGen = it->value().generatrionTime_;
        result = it;
      }
    }
  }

  return result;
}

std::optional< qs::Bid > qs::Buffer::getPriorityBid()
{
  
}

size_t qs::Buffer::getPackageSize(size_t id)
{
  size_t result = 0; 
  for (qs::BuffIter it = body_.begin(); it != body_.end(); ++it)
  {
    if (it->value().sourceId_ == id)
    {
      ++result;
    }
  }

  return result;
}
