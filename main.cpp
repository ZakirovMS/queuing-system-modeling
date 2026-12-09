#include <iostream>
#include <random>

#include "queuingSystem.hpp"

int main()
{
    std::uniform_int_distribution<size_t>
        sourceDistribution(2, 8);

    std::exponential_distribution<double>
        deviceDistribution(0.25);

    qs::QueuingSystem<
        decltype(sourceDistribution),
        decltype(deviceDistribution)
    > system(
        3,      // Количество источников
        10,     // Ёмкость буфера
        2,      // Количество приборов
        sourceDistribution,
        deviceDistribution
    );

    system.initialize(100);

    while (system.step())
    {
        system.displayState(std::cout);

        std::cout
            << "\nНажмите Enter для следующего события...";

        std::cin.get();
    }

    std::cout << "\nМоделирование завершено.\n";

    std::cout
        << "Сгенерировано: "
        << system.getGeneratedCount()
        << '\n';

    std::cout
        << "Обслужено: "
        << system.getCompletedBids().size()
        << '\n';

    std::cout
        << "Отказано: "
        << system.getRejectedBids().size()
        << '\n';
}
