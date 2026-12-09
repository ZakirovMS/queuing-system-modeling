#ifndef EVENT_HPP
#define EVENT_HPP

#include <cstddef>

namespace qs
{
    enum class EventType
    {
        SimulationStart,
        DeviceRelease,
        BidSubmission,
        SimulationEnd
    };


    struct Event
    {
        EventType eventType_;

        size_t eventTime_;

        size_t machineId_;

        size_t sequenceNum_;
    };
}

#endif
