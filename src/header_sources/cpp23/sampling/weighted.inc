	namespace detail
	{
		// @randx-include ../../common/sampling/weighted_sample_indices.inc

		template <class C>
		concept WeightedSampleContainer = std::ranges::forward_range<const C>
			&& IsWeightedSampleWeight<std::ranges::range_value_t<const C>>
			&& std::convertible_to<std::ranges::range_reference_t<const C>, std::ranges::range_value_t<const C>>;
	}

	/// @brief 带权无放回抽样，返回按升序排列的原始位置索引
	/// @param weights 可多遍前向遍历的有限非负权重
	/// @param count 抽取数量，不能超过正权重位置数
	template <detail::WeightedSampleContainer WeightContainer>
	[[nodiscard]]
	inline std::vector<std::size_t> RandWeightedSampleIndices(const WeightContainer& weights, std::size_t count)
	{
		if (count == 0) return {};
		using Weight = std::ranges::range_value_t<const WeightContainer>;
		const auto first = std::ranges::begin(weights);
		const auto last = std::ranges::end(weights);
		return detail::WeightedSampleIndices<Weight>(
			first, last, count, []() -> Xoshiro256StarStar& { return DefaultEngine(); });
	}

	/// @brief 使用指定引擎进行带权无放回索引抽样
	template <detail::RandomEngine Engine, detail::WeightedSampleContainer WeightContainer>
	[[nodiscard]]
	inline std::vector<std::size_t> RandWeightedSampleIndices(
		Engine& engine, const WeightContainer& weights, std::size_t count)
	{
		if (count == 0) return {};
		using Weight = std::ranges::range_value_t<const WeightContainer>;
		const auto first = std::ranges::begin(weights);
		const auto last = std::ranges::end(weights);
		return detail::WeightedSampleIndices<Weight>(
			first, last, count, [&engine]() -> Engine& { return engine; });
	}
