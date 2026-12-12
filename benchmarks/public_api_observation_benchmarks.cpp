#include <benchmark/benchmark.h>

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <vector>

#if defined(RANDX_BENCHMARK_CPP17)
#include <RandX_Cpp17.hpp>
#else
#include <RandX.hpp>
#endif

namespace
{
using Engine = RandX::Xoshiro256StarStar;

constexpr auto kBenchmarkSeed = RandX::DefaultSeed;
constexpr std::int64_t kLargePopulation = 1 << 20;
constexpr std::int64_t kVerySparseCount = 8;
constexpr std::int64_t kSamplingPopulation = 1 << 16;
constexpr std::int64_t kEighthPopulation = kSamplingPopulation / 8;
constexpr std::int64_t kQuarterPopulation = kSamplingPopulation / 4;
constexpr std::int64_t kHalfPopulation = kSamplingPopulation / 2;
constexpr std::int64_t kNearHalfCount = kHalfPopulation - kSamplingPopulation / 16;
constexpr std::int64_t kStreamBatchSize = 64;
constexpr std::uint64_t kFirstStreamId = 0;
constexpr std::uint64_t kStreamCarryId = std::uint64_t{1} << std::numeric_limits<std::uint32_t>::digits;
constexpr std::uint64_t kCarryBatchFirstId = kStreamCarryId - kStreamBatchSize / 2;
constexpr std::int64_t kSmallWeightCount = 32;
constexpr std::int64_t kLargeWeightCount = 4096;
constexpr std::size_t kWeightCycle = 16;

template <bool Portable>
void BM_SampleIndices(benchmark::State& state)
{
    auto population = static_cast<std::size_t>(state.range(0));
    auto count = static_cast<std::size_t>(state.range(1));
    benchmark::DoNotOptimize(population);
    benchmark::DoNotOptimize(count);
    Engine engine{kBenchmarkSeed};

    for (auto _ : state)
    {
        auto result = [&] {
            if constexpr (Portable)
                return RandX::portable::RandSampleIndices(engine, population, count);
            else
                return RandX::RandSampleIndices(engine, population, count);
        }();
        auto size = result.size();
        auto* data = result.data();
        benchmark::DoNotOptimize(size);
        benchmark::DoNotOptimize(data);
        benchmark::ClobberMemory();
    }
    state.SetItemsProcessed(state.iterations() * state.range(1));
}

void SampleIndexArguments(benchmark::internal::Benchmark* observation)
{
    observation->ArgNames({"population", "count"})
        ->Args({kLargePopulation, kVerySparseCount})
        ->Args({kSamplingPopulation, kNearHalfCount});
    for (const auto count : {kEighthPopulation, kQuarterPopulation, kHalfPopulation})
    {
        observation->Args({kSamplingPopulation, count - 1})
            ->Args({kSamplingPopulation, count})
            ->Args({kSamplingPopulation, count + 1});
    }
}

BENCHMARK(BM_SampleIndices<false>)->Name("BM_RandSampleIndices")->Apply(SampleIndexArguments);
BENCHMARK(BM_SampleIndices<true>)->Name("BM_PortableRandSampleIndices")->Apply(SampleIndexArguments);

void BM_StreamSequenceNext(benchmark::State& state, std::uint64_t firstId)
{
    const RandX::StreamSequence<Engine> start{kBenchmarkSeed, firstId};

    for (auto _ : state)
    {
        // 每批从同一编号开始，定位和重置在计时区间外。
        state.PauseTiming();
        auto sequence = start;
        benchmark::DoNotOptimize(sequence);
        state.ResumeTiming();

        for (std::int64_t index = 0; index < kStreamBatchSize; ++index)
        {
            auto stream = sequence.next();
            benchmark::DoNotOptimize(stream);
        }
        benchmark::DoNotOptimize(sequence);
    }
    state.SetItemsProcessed(state.iterations() * kStreamBatchSize);
}

void BM_MakeStreamEngine(benchmark::State& state, std::uint64_t firstId)
{
    auto seed = kBenchmarkSeed;
    for (auto _ : state)
    {
        auto streamId = firstId;
        benchmark::DoNotOptimize(streamId);
        benchmark::DoNotOptimize(seed);
        for (std::int64_t index = 0; index < kStreamBatchSize; ++index, ++streamId)
        {
            auto stream = RandX::MakeStreamEngine<Engine>(streamId, seed);
            benchmark::DoNotOptimize(stream);
        }
    }
    state.SetItemsProcessed(state.iterations() * kStreamBatchSize);
}

BENCHMARK_CAPTURE(BM_StreamSequenceNext, ordinary_batch, kFirstStreamId);
BENCHMARK_CAPTURE(BM_StreamSequenceNext, carry_batch, kCarryBatchFirstId);
BENCHMARK_CAPTURE(BM_MakeStreamEngine, ordinary_batch, kFirstStreamId);
BENCHMARK_CAPTURE(BM_MakeStreamEngine, carry_batch, kCarryBatchFirstId);

std::vector<double> MakeWeights(std::size_t count)
{
    std::vector<double> weights(count);
    for (std::size_t index = 0; index < weights.size(); ++index)
        weights[index] = static_cast<double>(index % kWeightCycle);
    return weights;
}

void BM_WeightedIndexDistributionConstruct(benchmark::State& state)
{
    const auto weights = MakeWeights(static_cast<std::size_t>(state.range(0)));
    for (auto _ : state)
    {
        RandX::WeightedIndexDistribution distribution{weights};
        benchmark::DoNotOptimize(distribution);
        benchmark::ClobberMemory();
    }
    state.SetItemsProcessed(state.iterations());
}

void BM_WeightedIndexDistributionDraw(benchmark::State& state)
{
    const auto weights = MakeWeights(static_cast<std::size_t>(state.range(0)));
    RandX::WeightedIndexDistribution distribution{weights};
    Engine engine{kBenchmarkSeed};
    for (auto _ : state)
    {
        auto index = distribution(engine);
        benchmark::DoNotOptimize(index);
    }
    state.SetItemsProcessed(state.iterations());
}

void BM_RandWeighted(benchmark::State& state)
{
    const auto weights = MakeWeights(static_cast<std::size_t>(state.range(0)));
    Engine engine{kBenchmarkSeed};
    for (auto _ : state)
    {
        auto index = RandX::RandWeighted(engine, weights);
        benchmark::DoNotOptimize(index);
    }
    state.SetItemsProcessed(state.iterations());
}

void WeightArguments(benchmark::internal::Benchmark* observation)
{
    observation->ArgName("weights")->Arg(kSmallWeightCount)->Arg(kLargeWeightCount);
}

BENCHMARK(BM_WeightedIndexDistributionConstruct)->Apply(WeightArguments);
BENCHMARK(BM_WeightedIndexDistributionDraw)->Apply(WeightArguments);
BENCHMARK(BM_RandWeighted)->Apply(WeightArguments);
}

BENCHMARK_MAIN();
