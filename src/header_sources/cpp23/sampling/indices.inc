// @randx-include ../../common/sampling/index_sampling.inc
// @randx-include ../../common/sampling/portable_sampling.inc

	/// @brief 从 [0, populationSize) 无放回抽取索引，使用指定引擎
	/// @return 部分抽取按选中顺序返回，全量抽取按索引升序返回
	template <detail::RandomEngine Engine>
	[[nodiscard]]
	inline std::vector<std::size_t> RandSampleIndices(
		Engine& engine, std::size_t populationSize, std::size_t count)
	{
		return detail::SampleOrdinaryIndexPopulation(populationSize, count,
			[&engine]() -> auto& { return engine; });
	}

	namespace portable
	{
		/// @brief 按固定整数映射在闭区间 [min, max] 内均匀抽取
		template <class T, class Engine>
			requires detail::IsPortableInteger<T> && detail::IsPortableSamplingEngine<Engine>
		[[nodiscard]]
		inline T RandInt(Engine& engine, T min, T max)
		{
			return detail::PortableInteger(engine, min, max);
		}

		/// @brief 按固定 Fisher–Yates 顺序打乱可交换元素的随机访问容器
		template <class Engine, std::ranges::random_access_range Container>
			requires detail::IsPortableSamplingEngine<Engine> &&
				std::indirectly_swappable<std::ranges::iterator_t<Container>>
		inline void RandShuffle(Engine& engine, Container&& container)
		{
			const auto first = std::ranges::begin(container);
			const auto size = std::ranges::distance(first, std::ranges::end(container));
			detail::PortableShuffle(engine, first, size,
				[](auto a, auto b) { std::ranges::iter_swap(a, b); });
		}

		/// @brief 按固定顺序从 [0, populationSize) 无放回抽取索引
		template <class Engine>
			requires detail::IsPortableSamplingEngine<Engine>
		[[nodiscard]]
		inline std::vector<std::size_t> RandSampleIndices(
			Engine& engine, std::size_t populationSize, std::size_t count)
		{
			return detail::SampleIndexPopulation(populationSize, count,
				[&engine]() -> auto& { return engine; },
				[](auto& rng, std::size_t upper)
				{
					return static_cast<std::size_t>(detail::PortableIndex(rng, upper));
				});
		}
	}
