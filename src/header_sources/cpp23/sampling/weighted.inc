	namespace detail
	{
		// @randx-include ../../common/sampling/weighted_sample_indices.inc
	}

	/// @brief 带权无放回抽样，返回按升序排列的原始位置索引
	/// @param weights 可多遍前向遍历的有限非负权重
	/// @param count 抽取数量，不能超过正权重位置数
	template <detail::WeightRange WeightContainer>
	[[nodiscard]]
	inline std::vector<std::size_t> RandWeightedSampleIndices(const WeightContainer& weights, std::size_t count)
	{
		if (count == 0) return {};
		using Weight = detail::WeightRangeValue<WeightContainer>;
		const auto first = std::ranges::begin(weights);
		const auto last = std::ranges::end(weights);
		return detail::WeightedSampleIndices<Weight>(
			first, last, count, []() -> Xoshiro256StarStar& { return DefaultEngine(); });
	}

	/// @brief 使用指定引擎进行带权无放回索引抽样
	template <detail::RandomEngine Engine, detail::WeightRange WeightContainer>
	[[nodiscard]]
	inline std::vector<std::size_t> RandWeightedSampleIndices(
		Engine& engine, const WeightContainer& weights, std::size_t count)
	{
		if (count == 0) return {};
		using Weight = detail::WeightRangeValue<WeightContainer>;
		const auto first = std::ranges::begin(weights);
		const auto last = std::ranges::end(weights);
		return detail::WeightedSampleIndices<Weight>(
			first, last, count, [&engine]() -> Engine& { return engine; });
	}
