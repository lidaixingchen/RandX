	namespace detail
	{
		// @randx-include ../../common/sampling/weighted_sample_indices.inc

		template <class C>
		using WeightedSampleIterator = decltype(std::begin(std::declval<const C&>()));

		template <class C>
		using WeightedSampleWeight = typename std::iterator_traits<WeightedSampleIterator<C>>::value_type;

		template <class C, class = void>
		struct IsWeightedSampleContainer : std::false_type {};

		template <class C>
		struct IsWeightedSampleContainer<C, std::void_t<
			WeightedSampleWeight<C>,
			typename std::iterator_traits<WeightedSampleIterator<C>>::iterator_category,
			decltype(std::end(std::declval<const C&>())),
			decltype(*std::declval<WeightedSampleIterator<C>&>())>>
			: std::bool_constant<
				IsWeightedSampleWeight<WeightedSampleWeight<C>>
				&& std::is_base_of_v<std::forward_iterator_tag,
					typename std::iterator_traits<WeightedSampleIterator<C>>::iterator_category>
				&& std::is_same_v<WeightedSampleIterator<C>, decltype(std::end(std::declval<const C&>()))>
				&& std::is_convertible_v<decltype(*std::declval<WeightedSampleIterator<C>&>()), WeightedSampleWeight<C>>> {};
	}

	/// @brief 带权无放回抽样，返回按升序排列的原始位置索引
	/// @param weights 可多遍前向遍历的有限非负权重
	/// @param count 抽取数量，不能超过正权重位置数
	template <class WeightContainer,
		std::enable_if_t<detail::IsWeightedSampleContainer<WeightContainer>::value>* = nullptr>
	[[nodiscard]]
	inline std::vector<std::size_t> RandWeightedSampleIndices(const WeightContainer& weights, std::size_t count)
	{
		if (count == 0) return {};
		using Weight = detail::WeightedSampleWeight<WeightContainer>;
		const auto first = std::begin(weights);
		const auto last = std::end(weights);
		return detail::WeightedSampleIndices<Weight>(
			first, last, count, []() -> Xoshiro256StarStar& { return DefaultEngine(); });
	}

	/// @brief 使用指定引擎进行带权无放回索引抽样
	template <class Engine, class WeightContainer,
		std::enable_if_t<detail::is_random_engine_v<Engine>
			&& detail::IsWeightedSampleContainer<WeightContainer>::value>* = nullptr>
	[[nodiscard]]
	inline std::vector<std::size_t> RandWeightedSampleIndices(
		Engine& engine, const WeightContainer& weights, std::size_t count)
	{
		if (count == 0) return {};
		using Weight = detail::WeightedSampleWeight<WeightContainer>;
		const auto first = std::begin(weights);
		const auto last = std::end(weights);
		return detail::WeightedSampleIndices<Weight>(
			first, last, count, [&engine]() -> Engine& { return engine; });
	}
