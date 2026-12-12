// @randx-include ../../common/sampling/index_sampling.inc
// @randx-include ../../common/sampling/portable_sampling.inc

	/// @brief 从 [0, populationSize) 无放回抽取索引，使用指定引擎
	/// @return 部分抽取按选中顺序返回，全量抽取按索引升序返回
	template <class Engine, std::enable_if_t<detail::is_random_engine_v<Engine>, int> = 0>
	[[nodiscard]]
	inline std::vector<std::size_t> RandSampleIndices(
		Engine& engine, std::size_t populationSize, std::size_t count)
	{
		return detail::SampleOrdinaryIndexPopulation(populationSize, count,
			[&engine]() -> auto& { return engine; });
	}

	namespace detail
	{
		template <class C>
		using PortableIterator = decltype(range_access::Begin(std::declval<C&>()));

		template <class C, class = void>
		struct IsPortableShuffleRange : std::false_type {};

		template <class C>
		struct IsPortableShuffleRange<C, std::void_t<
			decltype(range_access::End(std::declval<C&>())),
			decltype(*std::declval<PortableIterator<C>&>())>>
			: std::bool_constant<
				is_random_access_iterator_v<PortableIterator<C>> &&
				std::is_same_v<PortableIterator<C>, decltype(range_access::End(std::declval<C&>()))> &&
				std::is_swappable_with_v<
					decltype(*std::declval<PortableIterator<C>&>()),
					decltype(*std::declval<PortableIterator<C>&>())>> {};
	}

	namespace portable
	{
		/// @brief 按固定整数映射在闭区间 [min, max] 内均匀抽取
		template <class T, class Engine,
			std::enable_if_t<detail::IsPortableInteger<T> && detail::IsPortableSamplingEngine<Engine>, int> = 0>
		[[nodiscard]]
		inline T RandInt(Engine& engine, T min, T max)
		{
			return detail::PortableInteger(engine, min, max);
		}

		/// @brief 按固定 Fisher–Yates 顺序打乱可交换元素的随机访问容器
		template <class Engine, class Container,
			std::enable_if_t<detail::IsPortableSamplingEngine<Engine> &&
				detail::IsPortableShuffleRange<Container>::value, int> = 0>
		inline void RandShuffle(Engine& engine, Container&& container)
		{
			using Iterator = detail::PortableIterator<Container>;
			const Iterator first = detail::range_access::Begin(container);
			const auto size = std::distance(first, detail::range_access::End(container));
			detail::PortableShuffle(engine, first, size,
				[](Iterator a, Iterator b) { std::iter_swap(a, b); });
		}

		/// @brief 按固定顺序从 [0, populationSize) 无放回抽取索引
		template <class Engine,
			std::enable_if_t<detail::IsPortableSamplingEngine<Engine>, int> = 0>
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
