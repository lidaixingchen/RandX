#if defined(RANDX_EXAMPLE_CPP17)
#include "RandX_Cpp17.hpp"
#else
#include "RandX.hpp"
#endif

#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>

int main()
{
    using Engine = RandX::Xoshiro256StarStar;
    constexpr auto kSeed = RandX::DefaultSeed;
    constexpr std::array kTasks{"需求模拟", "配送模拟", "库存模拟"};
    constexpr auto kLastTaskId = (std::numeric_limits<std::uint64_t>::max)();
    constexpr auto kFirstTaskId = kLastTaskId - (kTasks.size() - 1);

    RandX::StreamSequence<Engine> sequence(kSeed, kFirstTaskId);
    auto firstEngine = sequence.next();
    std::cout << kFirstTaskId << ' ' << kTasks.front() << ' ' << firstEngine() << '\n';

    // 种子与下一个编号用于恢复分配进度。已分配的引擎各自保存运行状态。
    const auto checkpoint = sequence.next_id();
    if (!checkpoint)
        return 0;

    RandX::StreamSequence<Engine> restored(kSeed, *checkpoint);
    for (std::size_t index = 1; index < kTasks.size(); ++index)
    {
        const auto id = restored.next_id();
        if (!id)
            break;
        auto taskEngine = restored.next();
        std::cout << *id << ' ' << kTasks[index] << ' ' << taskEngine() << '\n';
    }
    if (restored.exhausted())
        std::cout << "流编号已耗尽\n";
}
