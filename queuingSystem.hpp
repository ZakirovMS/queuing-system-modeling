#ifndef QUEUINGSYSTEM_HPP
#define QUEUINGSYSTEM_HPP

#include <cstddef>
#include <cstdint>
#include <list>
#include <vector>
#include <optional>
#include <stdexcept>
#include <limits>
#include <utility>
#include <ostream>
#include <string>

#include "bid.hpp"
#include "buffer.hpp"
#include "device.hpp"
#include "event.hpp"
#include "source.hpp"
#include "timeUtils.hpp"


namespace qs
{
    template<class K, class M>
    class QueuingSystem
    {
    public:

        QueuingSystem(
            size_t srcNum,
            size_t buffSize,
            size_t deviceNum,
            K stcDistLaw,
            M dvcDistLaw,
            uint64_t seed = 5489u
        );


        // Управление моделированием.

        void initialize(size_t maxGeneratedBids);

        bool step();

        void run(size_t maxGeneratedBids);


        // Отображение состояния.

        void displayState(std::ostream& out) const;


        // Получение текущего состояния.

        size_t getCurrentTime() const noexcept;

        size_t getGeneratedCount() const noexcept;

        bool isFinished() const noexcept;

        const std::vector<Bid>&
            getCompletedBids() const noexcept;

        const std::vector<Bid>&
            getRejectedBids() const noexcept;

        const std::vector<Source<K>>&
            getSources() const noexcept;

        const std::vector<Device<M>>&
            getDevices() const noexcept;

        const std::list<Event>&
            getEvents() const noexcept;

        const Buffer& getBuffer() const noexcept;

        const std::optional<Event>&
            getLastProcessedEvent() const noexcept;


    private:

        // Календарь событий.

        std::list<Event> eventsList_;


        // Источники и приборы.

        std::vector<Source<K>> sourceList_;

        std::vector<Device<M>> deviceList_;


        // Буфер.

        Buffer buff_;


        // Текущий пакет Д2Б5.

        std::optional<BidPackage> activePackage_;


        // Модельное время.

        size_t currentTime_;


        // Календарь событий.

        size_t nextSequenceNum_;

        std::optional<Event> lastProcessedEvent_;


        // Дисциплина Д2П2.

        size_t devicePointer_;


        // Параметры моделирования.

        size_t bufferCapacity_;

        size_t maxGeneratedBids_;

        size_t totalGeneratedBids_;


        // Состояния модели.

        bool generationStopped_;

        bool simulationEndScheduled_;

        bool started_;

        bool finished_;


        // Результаты моделирования.

        std::vector<Bid> completedBids_;

        std::vector<Bid> rejectedBids_;


        // Календарь событий.

        void scheduleEvent(
            EventType eventType,
            size_t eventTime,
            size_t entityId
        );

        Event takeNextEvent();

        static size_t getEventPriority(EventType eventType);

        static bool eventComesBefore(
            const Event& lhs,
            const Event& rhs
        );


        // Обработка событий.

        void processEvent(const Event& event);

        void processSimulationStart();

        void processBidSubmission(size_t sourceId);

        void processDeviceRelease(size_t deviceId);


        // Управление заявками.

        void assignBidToDevice(
            Bid bid,
            size_t deviceIndex
        );

        void dispatchBids();

        std::optional<size_t> findFreeDevice();


        // Завершение моделирования.

        void stopGeneration();

        bool allDevicesFree() const;

        void tryScheduleSimulationEnd();


        // Отображение.

        static std::string getEventTypeName(EventType type);
    };


    // ==================================================
    // КОНСТРУКТОР
    // ==================================================

    template<class K, class M>
    QueuingSystem<K, M>::QueuingSystem(
        size_t srcNum,
        size_t buffSize,
        size_t deviceNum,
        K stcDistLaw,
        M dvcDistLaw,
        uint64_t seed
    ):
        eventsList_(),

        sourceList_(),
        deviceList_(),

        buff_(buffSize),

        activePackage_(std::nullopt),

        currentTime_(0),

        nextSequenceNum_(0),
        lastProcessedEvent_(std::nullopt),

        devicePointer_(0),

        bufferCapacity_(buffSize),

        maxGeneratedBids_(0),
        totalGeneratedBids_(0),

        generationStopped_(false),
        simulationEndScheduled_(false),

        started_(false),
        finished_(false),

        completedBids_(),
        rejectedBids_()
    {
        if (srcNum == 0)
        {
            throw std::invalid_argument(
                "Source count cannot be zero"
            );
        }

        if (deviceNum == 0)
        {
            throw std::invalid_argument(
                "Device count cannot be zero"
            );
        }

        // Создание источников.

        for (size_t i = 0; i < srcNum; ++i)
        {
            sourceList_.emplace_back(
                i + 1,
                stcDistLaw,
                seed
            );
        }

        // Создание приборов.

        for (size_t i = 0; i < deviceNum; ++i)
        {
            deviceList_.emplace_back(
                i + 1,
                dvcDistLaw,
                seed
            );
        }
    }


    // ==================================================
    // ПРИОРИТЕТ ТИПОВ СОБЫТИЙ
    // ==================================================

    template<class K, class M>
    size_t QueuingSystem<K, M>::getEventPriority(
        EventType eventType
    )
    {
        switch (eventType)
        {
            case EventType::SimulationStart:
                return 0;

            case EventType::DeviceRelease:
                return 1;

            case EventType::BidSubmission:
                return 2;

            case EventType::SimulationEnd:
                return 3;
        }

        throw std::logic_error(
            "Unknown event type"
        );
    }


    // ==================================================
    // СРАВНЕНИЕ СОБЫТИЙ
    // ==================================================

    template<class K, class M>
    bool QueuingSystem<K, M>::eventComesBefore(
        const Event& lhs,
        const Event& rhs
    )
    {
        if (lhs.eventTime_ != rhs.eventTime_)
        {
            return lhs.eventTime_ < rhs.eventTime_;
        }

        size_t lhsPriority =
            getEventPriority(lhs.eventType_);

        size_t rhsPriority =
            getEventPriority(rhs.eventType_);

        if (lhsPriority != rhsPriority)
        {
            return lhsPriority < rhsPriority;
        }

        return lhs.sequenceNum_ < rhs.sequenceNum_;
    }


    // ==================================================
    // ДОБАВЛЕНИЕ СОБЫТИЯ В КАЛЕНДАРЬ
    // ==================================================

    template<class K, class M>
    void QueuingSystem<K, M>::scheduleEvent(
        EventType eventType,
        size_t eventTime,
        size_t entityId
    )
    {
        if (eventTime < currentTime_)
        {
            throw std::logic_error(
                "Cannot schedule an event in the past"
            );
        }

        if (
            nextSequenceNum_ ==
            std::numeric_limits<size_t>::max()
        )
        {
            throw std::overflow_error(
                "Event sequence number overflow"
            );
        }

        Event event{
            eventType,
            eventTime,
            entityId,
            nextSequenceNum_++
        };

        auto it = eventsList_.begin();

        while (
            it != eventsList_.end() &&
            !eventComesBefore(event, *it)
        )
        {
            ++it;
        }

        eventsList_.insert(it, event);
    }


    // ==================================================
    // ИЗВЛЕЧЕНИЕ БЛИЖАЙШЕГО СОБЫТИЯ
    // ==================================================

    template<class K, class M>
    Event QueuingSystem<K, M>::takeNextEvent()
    {
        if (eventsList_.empty())
        {
            throw std::logic_error(
                "Event calendar is empty"
            );
        }

        Event result = eventsList_.front();

        eventsList_.pop_front();

        return result;
    }


    // ==================================================
    // ИНИЦИАЛИЗАЦИЯ МОДЕЛИ
    // ==================================================

    template<class K, class M>
    void QueuingSystem<K, M>::initialize(
        size_t maxGeneratedBids
    )
    {
        if (started_)
        {
            throw std::logic_error(
                "Simulation has already been initialized"
            );
        }

        if (maxGeneratedBids == 0)
        {
            throw std::invalid_argument(
                "Maximum generated bids cannot be zero"
            );
        }

        maxGeneratedBids_ = maxGeneratedBids;

        currentTime_ = 0;

        totalGeneratedBids_ = 0;

        nextSequenceNum_ = 0;

        generationStopped_ = false;

        simulationEndScheduled_ = false;

        started_ = true;

        finished_ = false;

        lastProcessedEvent_.reset();

        scheduleEvent(
            EventType::SimulationStart,
            currentTime_,
            0
        );
    }


    // ==================================================
    // ПОШАГОВОЕ МОДЕЛИРОВАНИЕ
    // ==================================================

    template<class K, class M>
    bool qs::QueuingSystem<K, M>::step()
    {
        if (!started_)
        {
            throw std::logic_error(
                "Simulation has not been initialized"
            );
        }

        if (finished_)
        {
            return false;
        }

        if (eventsList_.empty())
        {
            tryScheduleSimulationEnd();

            if (eventsList_.empty())
            {
                throw std::logic_error(
                    "Simulation cannot continue: no events available"
                );
            }
        }

        // Извлекаем ближайшее событие.

        Event event = takeNextEvent();

        // Проверяем корректность времени.

        if (event.eventTime_ < currentTime_)
        {
            throw std::logic_error(
                "Event time is earlier than current simulation time"
            );
        }

        // Продвигаем модельное время.

        currentTime_ = event.eventTime_;

        // Сохраняем последнее событие.

        lastProcessedEvent_ = event;

        // Обрабатываем событие.

        processEvent(event);

        // Проверяем возможность завершения модели.

        tryScheduleSimulationEnd();

        return true;
    }


    // ==================================================
    // АВТОМАТИЧЕСКОЕ МОДЕЛИРОВАНИЕ
    // ==================================================

    template<class K, class M>
    void qs::QueuingSystem<K, M>::run(
        size_t maxGeneratedBids
    )
    {
        initialize(maxGeneratedBids);

        while (step())
        {
        }
    }


    // ==================================================
    // ОБРАБОТКА СОБЫТИЙ
    // ==================================================

    template<class K, class M>
    void QueuingSystem<K, M>::processEvent(
        const Event& event
    )
    {
        switch (event.eventType_)
        {
            case EventType::SimulationStart:
            {
                processSimulationStart();
                break;
            }

            case EventType::BidSubmission:
            {
                if (!generationStopped_)
                {
                    processBidSubmission(
                        event.machineId_
                    );
                }

                break;
            }

            case EventType::DeviceRelease:
            {
                processDeviceRelease(
                    event.machineId_
                );

                break;
            }

            case EventType::SimulationEnd:
            {
                finished_ = true;
                break;
            }
        }
    }


    // ==================================================
    // НАЧАЛО МОДЕЛИРОВАНИЯ
    // ==================================================

    template<class K, class M>
    void QueuingSystem<K, M>::processSimulationStart()
    {
        // Все источники начинают генерацию в момент t = 0.

        for (const auto& source : sourceList_)
        {
            scheduleEvent(
                EventType::BidSubmission,
                currentTime_,
                source.getId()
            );
        }
    }


    // ==================================================
    // ПОСТУПЛЕНИЕ ЗАЯВКИ
    // ==================================================

    template<class K, class M>
    void QueuingSystem<K, M>::processBidSubmission(
        size_t sourceId
    )
    {
        if (totalGeneratedBids_ >= maxGeneratedBids_)
        {
            return;
        }

        if (
            sourceId == 0 ||
            sourceId > sourceList_.size()
        )
        {
            throw std::out_of_range(
                "Invalid source ID"
            );
        }

        Source<K>& source =
            sourceList_[sourceId - 1];

        // Генерируем заявку.

        Bid bid = source.generateBid(currentTime_);

        ++totalGeneratedBids_;

        // Ищем свободный прибор.

        auto freeDevice = findFreeDevice();

        if (freeDevice.has_value())
        {
            // Направляем заявку сразу на обслуживание.

            assignBidToDevice(
                std::move(bid),
                freeDevice.value()
            );
        }
        else
        {
            // Все приборы заняты.
            // Используем буфер.

            if (bufferCapacity_ == 0)
            {
                bid.rejectionTime_ = currentTime_;

                rejectedBids_.push_back(
                    std::move(bid)
                );
            }
            else
            {
                auto rejected = buff_.insert(bid);

                if (rejected.has_value())
                {
                    rejectedBids_.push_back(
                        std::move(rejected.value())
                    );
                }
            }
        }

        // Планируем поступление следующей заявки.

        if (totalGeneratedBids_ >= maxGeneratedBids_)
        {
            stopGeneration();
        }
        else
        {
            size_t nextInterval =
                source.generateNextInterval();

            size_t nextGenerationTime =
                detail::addTime(
                    currentTime_,
                    nextInterval
                );

            scheduleEvent(
                EventType::BidSubmission,
                nextGenerationTime,
                sourceId
            );
        }
    }


    // ==================================================
    // ПОИСК СВОБОДНОГО ПРИБОРА ПО КОЛЬЦУ (Д2П2)
    // ==================================================

    template<class K, class M>
    std::optional<size_t>
    QueuingSystem<K, M>::findFreeDevice()
    {
        const size_t deviceCount = deviceList_.size();

        for (size_t i = 0; i < deviceCount; ++i)
        {
            size_t index =
                (devicePointer_ + i) % deviceCount;

            if (deviceList_[index].isFree())
            {
                // Перемещаем указатель
                // на следующий прибор.

                devicePointer_ =
                    (index + 1) % deviceCount;

                return index;
            }
        }

        return std::nullopt;
    }


    // ==================================================
    // НАЗНАЧЕНИЕ ЗАЯВКИ НА ПРИБОР
    // ==================================================

    template<class K, class M>
    void QueuingSystem<K, M>::assignBidToDevice(
        Bid bid,
        size_t deviceIndex
    )
    {
        if (deviceIndex >= deviceList_.size())
        {
            throw std::out_of_range(
                "Invalid device index"
            );
        }

        Device<M>& device =
            deviceList_[deviceIndex];

        if (!device.isFree())
        {
            throw std::logic_error(
                "Cannot assign bid to busy device"
            );
        }

        // Начинаем обслуживание.

        size_t releaseTime =
            device.startHandling(
                std::move(bid),
                currentTime_
            );

        // Создаём событие окончания обслуживания.

        scheduleEvent(
            EventType::DeviceRelease,
            releaseTime,
            device.getId()
        );
    }


    // ==================================================
    // ОСВОБОЖДЕНИЕ ПРИБОРА
    // ==================================================

    template<class K, class M>
    void QueuingSystem<K, M>::processDeviceRelease(
        size_t deviceId
    )
    {
        if (
            deviceId == 0 ||
            deviceId > deviceList_.size()
        )
        {
            throw std::out_of_range(
                "Invalid device ID"
            );
        }

        Device<M>& device =
            deviceList_[deviceId - 1];

        // Завершаем обслуживание заявки.

        Bid completedBid =
            device.finishHandling(currentTime_);

        completedBids_.push_back(
            std::move(completedBid)
        );

        // Пытаемся извлечь следующую заявку из буфера.

        dispatchBids();
    }


    // ==================================================
    // ДИСПЕТЧЕРИЗАЦИЯ ЗАЯВОК (Д2Б5)
    // ==================================================

    template<class K, class M>
    void QueuingSystem<K, M>::dispatchBids()
    {
        if (buff_.empty())
        {
            activePackage_.reset();
            return;
        }

        // Проверяем, остались ли заявки
        // текущего пакета.

        if (
            activePackage_.has_value() &&
            !buff_.containsPackage(activePackage_.value())
        )
        {
            // Предыдущий пакет завершён.

            activePackage_.reset();
        }

        // Если активного пакета нет,
        // выбираем новый пакет.

        if (!activePackage_.has_value())
        {
            activePackage_ =
                buff_.findHighestPriorityPackage();
        }

        if (!activePackage_.has_value())
        {
            return;
        }

        // Выбираем свободный прибор.

        auto freeDevice = findFreeDevice();

        if (!freeDevice.has_value())
        {
            return;
        }

        // Извлекаем заявку из активного пакета.

        auto bid =
            buff_.removeFromPackage(
                activePackage_.value()
            );

        if (!bid.has_value())
        {
            throw std::logic_error(
                "Active package does not contain a bid"
            );
        }

        assignBidToDevice(
            std::move(bid.value()),
            freeDevice.value()
        );

        // Активный пакет сохраняется.
        // Он будет сброшен при следующем освобождении
        // прибора, если в буфере больше нет его заявок.
    }


    // ==================================================
    // ОСТАНОВКА ГЕНЕРАЦИИ
    // ==================================================

    template<class K, class M>
    void QueuingSystem<K, M>::stopGeneration()
    {
        if (generationStopped_)
        {
            return;
        }

        generationStopped_ = true;

        // Удаляем запланированные поступления заявок.
        // События освобождения приборов сохраняем.

        auto it = eventsList_.begin();

        while (it != eventsList_.end())
        {
            if (
                it->eventType_ ==
                EventType::BidSubmission
            )
            {
                it = eventsList_.erase(it);
            }
            else
            {
                ++it;
            }
        }
    }


    // ==================================================
    // ПРОВЕРКА СОСТОЯНИЯ ПРИБОРОВ
    // ==================================================

    template<class K, class M>
    bool QueuingSystem<K, M>::allDevicesFree() const
    {
        for (const auto& device : deviceList_)
        {
            if (!device.isFree())
            {
                return false;
            }
        }

        return true;
    }


    // ==================================================
    // ПРОВЕРКА ЗАВЕРШЕНИЯ МОДЕЛИРОВАНИЯ
    // ==================================================

    template<class K, class M>
    void QueuingSystem<K, M>::tryScheduleSimulationEnd()
    {
        if (
            !generationStopped_ ||
            simulationEndScheduled_
        )
        {
            return;
        }

        // Буфер должен быть пуст.

        if (!buff_.empty())
        {
            return;
        }

        // Все приборы должны освободиться.

        if (!allDevicesFree())
        {
            return;
        }

        simulationEndScheduled_ = true;

        activePackage_.reset();

        scheduleEvent(
            EventType::SimulationEnd,
            currentTime_,
            0
        );
    }


    // ==================================================
    // НАЗВАНИЯ СОБЫТИЙ
    // ==================================================

    template<class K, class M>
    std::string QueuingSystem<K, M>::getEventTypeName(
        EventType type
    )
    {
        switch (type)
        {
            case EventType::SimulationStart:
                return "Начало моделирования";

            case EventType::DeviceRelease:
                return "Освобождение прибора";

            case EventType::BidSubmission:
                return "Поступление заявки";

            case EventType::SimulationEnd:
                return "Окончание моделирования";
        }

        return "Неизвестное событие";
    }


    // ==================================================
    // ОТОБРАЖЕНИЕ СОСТОЯНИЯ СМО (ОД1)
    // ==================================================

    template<class K, class M>
    void QueuingSystem<K, M>::displayState(
        std::ostream& out
    ) const
    {
        // Вспомогательный вывод заявки.

        auto printBid = [&out](const Bid& bid)
        {
            out
                << "И" << bid.sourceId_
                << ":" << bid.sourceNumber_
                << " (поступление: "
                << bid.generatrionTime_;

            if (bid.startHandlingTime_.has_value())
            {
                out << ", начало обслуживания: "
                    << bid.startHandlingTime_.value();
            }

            if (bid.endHandlingTime_.has_value())
            {
                out << ", окончание обслуживания: "
                    << bid.endHandlingTime_.value();
            }

            if (bid.rejectionTime_.has_value())
            {
                out << ", отказ: "
                    << bid.rejectionTime_.value();
            }

            out << ")";
        };


        // ----------------------------------------------
        // Общая информация
        // ----------------------------------------------

        out << "\n========================================\n";
        out << "              СОСТОЯНИЕ СМО\n";
        out << "========================================\n";

        out << "Модельное время: "
            << currentTime_ << '\n';

        out << "Сгенерировано заявок: "
            << totalGeneratedBids_ << " / "
            << maxGeneratedBids_ << '\n';

        out << "Обслужено заявок: "
            << completedBids_.size() << '\n';

        out << "Отказано заявок: "
            << rejectedBids_.size() << '\n';

        out << "Генерация остановлена: "
            << (generationStopped_ ? "да" : "нет")
            << '\n';

        out << "Моделирование завершено: "
            << (finished_ ? "да" : "нет")
            << '\n';


        // ----------------------------------------------
        // Последнее событие
        // ----------------------------------------------

        out << "\n--- Последнее событие ---\n";

        if (lastProcessedEvent_.has_value())
        {
            const Event& event =
                lastProcessedEvent_.value();

            out << "Тип: "
                << getEventTypeName(event.eventType_)
                << '\n';

            out << "Время: "
                << event.eventTime_
                << '\n';

            if (
                event.eventType_ ==
                EventType::BidSubmission
            )
            {
                out << "Источник: И"
                    << event.machineId_ << '\n';
            }
            else if (
                event.eventType_ ==
                EventType::DeviceRelease
            )
            {
                out << "Прибор: П"
                    << event.machineId_ << '\n';
            }
        }
        else
        {
            out << "События ещё не обрабатывались.\n";
        }


        // ----------------------------------------------
        // Источники
        // ----------------------------------------------

        out << "\n--- Источники ---\n";

        for (const auto& source : sourceList_)
        {
            out
                << "И" << source.getId()
                << ": сгенерировано "
                << source.getGeneratedCount()
                << '\n';
        }


        // ----------------------------------------------
        // Буфер
        // ----------------------------------------------

        out << "\n--- Буфер ---\n";

        const auto& body = buff_.getBody();

        for (size_t i = 0; i < body.size(); ++i)
        {
            out << "[" << i + 1 << "] ";

            if (body[i].has_value())
            {
                printBid(body[i].value());
            }
            else
            {
                out << "пусто";
            }

            out << '\n';
        }


        // Активный пакет.

        out << "Активный пакет: ";

        if (activePackage_.has_value())
        {
            out
                << "И" << activePackage_->sourceId_
                << ", максимальный номер заявки: "
                << activePackage_->maxSourceNumber_
                << '\n';

            out << "Заявок в пакете: "
                << buff_.getPackageSize(
                    activePackage_.value()
                )
                << '\n';
        }
        else
        {
            out << "отсутствует\n";
        }


        // ----------------------------------------------
        // Приборы
        // ----------------------------------------------

        out << "\n--- Приборы ---\n";

        for (const auto& device : deviceList_)
        {
            out << "П" << device.getId() << ": ";

            if (device.isFree())
            {
                out << "свободен";
            }
            else
            {
                out << "занят; заявка ";

                const auto& bid = device.getCurrentBid();

                if (bid.has_value())
                {
                    printBid(bid.value());
                }
            }

            out
                << "; суммарное время занятости: "
                << device.getTotalBusyTime()
                << '\n';
        }

        out << "Указатель Д2П2: П"
            << devicePointer_ + 1 << '\n';


        // ----------------------------------------------
        // Календарь событий
        // ----------------------------------------------

        out << "\n--- Календарь событий ---\n";

        if (eventsList_.empty())
        {
            out << "Календарь пуст.\n";
        }
        else
        {
            for (const auto& event : eventsList_)
            {
                out
                    << "Время: "
                    << event.eventTime_
                    << " | "
                    << getEventTypeName(event.eventType_);

                if (
                    event.eventType_ ==
                    EventType::BidSubmission
                )
                {
                    out << " | Источник: И"
                        << event.machineId_;
                }
                else if (
                    event.eventType_ ==
                    EventType::DeviceRelease
                )
                {
                    out << " | Прибор: П"
                        << event.machineId_;
                }

                out << " | № события: "
                    << event.sequenceNum_
                    << '\n';
            }
        }

        out << "========================================\n";
    }


    // ==================================================
    // GETTERS
    // ==================================================

    template<class K, class M>
    size_t QueuingSystem<K, M>::getCurrentTime() const noexcept
    {
        return currentTime_;
    }


    template<class K, class M>
    size_t QueuingSystem<K, M>::getGeneratedCount() const noexcept
    {
        return totalGeneratedBids_;
    }


    template<class K, class M>
    bool QueuingSystem<K, M>::isFinished() const noexcept
    {
        return finished_;
    }


    template<class K, class M>
    const std::vector<Bid>&
    QueuingSystem<K, M>::getCompletedBids() const noexcept
    {
        return completedBids_;
    }


    template<class K, class M>
    const std::vector<Bid>&
    QueuingSystem<K, M>::getRejectedBids() const noexcept
    {
        return rejectedBids_;
    }


    template<class K, class M>
    const std::vector<Source<K>>&
    QueuingSystem<K, M>::getSources() const noexcept
    {
        return sourceList_;
    }


    template<class K, class M>
    const std::vector<Device<M>>&
    QueuingSystem<K, M>::getDevices() const noexcept
    {
        return deviceList_;
    }


    template<class K, class M>
    const std::list<Event>&
    QueuingSystem<K, M>::getEvents() const noexcept
    {
        return eventsList_;
    }


    template<class K, class M>
    const Buffer&
    QueuingSystem<K, M>::getBuffer() const noexcept
    {
        return buff_;
    }


    template<class K, class M>
    const std::optional<Event>&
    QueuingSystem<K, M>::getLastProcessedEvent() const noexcept
    {
        return lastProcessedEvent_;
    }

}

#endif
