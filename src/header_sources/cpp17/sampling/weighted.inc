	namespace detail
	{
		// @randx-include ../../common/sampling/weighted_sample_indices.inc
	}

	/// @brief 带权无放回抽样，返回按升序排列的原始位置索引
	/// @param weights 可多遍前向遍历的有限非负权重
	/// @param count 抽取数量，不能超过正权重位置数
	template <class WeightContainer,
		std::enable_if_t<detail::is_weight_range_v<WeightContainer>>* = nullptr>
	[[nodiscard]]
	inline std::vector<std::size_t> RandWeightedSampleIndices(const WeightContainer& weights, std::size_t count)
	{
		if (count == 0) return {};
		using Weight = detail::WeightRangeValue<WeightContainer>;
		const auto first = detail::WeightAccess<WeightContainer>::Begin(weights);
		const auto last = detail::WeightAccess<WeightContainer>::End(weights);
		return detail::WeightedSampleIndices<Weight>(
			first, last, count, []() -> Xoshiro256StarStar& { return DefaultEngine(); });
	}

	/// @brief 使用指定引擎进行带权无放回索引抽样
	template <class Engine, class WeightContainer,
		std::enable_if_t<detail::is_random_engine_v<Engine>
			&& detail::is_weight_range_v<WeightContainer>>* = nullptr>
	[[nodiscard]]
	inline std::vector<std::size_t> RandWeightedSampleIndices(
		Engine& engine, const WeightContainer& weights, std::size_t count)
	{
		if (count == 0) return {};
		using Weight = detail::WeightRangeValue<WeightContainer>;
		const auto first = detail::WeightAccess<WeightContainer>::Begin(weights);
		const auto last = detail::WeightAccess<WeightContainer>::End(weights);
		return detail::WeightedSampleIndices<Weight>(
			first, last, count, [&engine]() -> Engine& { return engine; });
	}
