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

std::optional< qs::Bid > qs::Buffer::insert(Bid & bid)
{
  for (auto it = body_.begin(); it != body_.end(); ++it)
  {
    if (!it->has_value())
    {
      *it = std::move(bid);
      return std::nullopt;
    }
  }
  auto it = findLowestPriority();

  Bid rejectedBid = std::move(it->value());
  rejectedBid.rejectionTime_ = bid.generatrionTime_;

  *it = std::move(bid);

  return rejectedBid;
}

std::optional< qs::Bid > qs::Buffer::remove(BuffIter it)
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
  size_t srcId = std::numeric_limits< size_t >::max();
  size_t timeGen = 0;
  qs::BuffIter result = body_.end();

  for (auto it = body_.begin(); it != body_.end(); ++it)
  {
    if (!it->has_value())
    {
      continue;
    }

    if (it->value().sourceId_ < srcId)
    {
      srcId = it->value().sourceId_;
      timeGen = it->value().generatrionTime_;
      result = it;
    }
    else if (it->value().sourceId_ == srcId && it->value().generatrionTime_ > timeGen)
    {
      timeGen = it->value().generatrionTime_;
      result = it;
    }

  }

  return result;
}

std::optional< qs::BidPackage > qs::Buffer::findHighestPriorityPackage() const
{
  size_t highestPrioritySource = std::numeric_limits<size_t>::max();
  size_t maxSourceNumber = 0;

  bool found = false;

  for (const auto& bid : body_)
  {
    if (!bid.has_value())
    {
      continue;
    }

    if (!found || bid->sourceId_ < highestPrioritySource)
    {
      highestPrioritySource = bid->sourceId_;
      maxSourceNumber = bid->sourceNumber_;
      found = true;
    }
    else if (bid->sourceId_ == highestPrioritySource)
    {
      maxSourceNumber = std::max(maxSourceNumber, bid->sourceNumber_);
    }
  }

  if (!found)
  {
    return std::nullopt;
  }

  return BidPackage{ highestPrioritySource, maxSourceNumber };
}

std::optional< qs::Bid > qs::Buffer::removeFromPackage(const BidPackage & package)
{
  BuffIter selected = body_.end();

  for (auto it = body_.begin(); it != body_.end(); ++it)
  {
    if (!it->has_value())
    {
      continue;
    }

    const Bid & bid = it->value();

    if (bid.sourceId_ != package.sourceId_ || bid.sourceNumber_ > package.maxSourceNumber_)
    {
      continue;
    }

    if (selected == body_.end() || bid.sourceNumber_ < selected->value().sourceNumber_)
    {
      selected = it;
    }
}

  return remove(selected);
}

size_t qs::Buffer::getPackageSize(const BidPackage & package) const
{
  size_t result = 0;

  for (const auto& bid : body_)
  {
    if (bid.has_value() && bid->sourceId_ == package.sourceId_ && bid->sourceNumber_ <= package.maxSourceNumber_)
    {
      ++result;
    }
  }

  return result;
}

bool qs::Buffer::containsPackage(const BidPackage & package) const
{
    return getPackageSize(package) != 0;
}
