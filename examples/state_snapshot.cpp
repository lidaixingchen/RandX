#if defined(RANDX_EXAMPLE_CPP17)
#include "RandX_Cpp17.hpp"
#else
#include "RandX.hpp"
#endif

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>

int main()
{
    constexpr std::uint64_t SimulationSeed = 12345;
    using Engine = RandX::Xoshiro256StarStar;

    Engine simulation{SimulationSeed};
    (void)simulation();
    const std::string snapshot = RandX::SaveState(simulation);
    const auto expected = simulation();

    Engine resumed;
    RandX::RestoreState(resumed, snapshot);
    const auto next = resumed();

    std::cout << snapshot << '\n';
    std::cout << next << '\n';
    return next == expected ? EXIT_SUCCESS : EXIT_FAILURE;
}
