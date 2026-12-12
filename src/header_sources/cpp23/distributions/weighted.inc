	namespace detail
	{
		// @randx-include ../../common/distributions/weight_value.inc

		template <class C>
		using WeightRangeValue = std::ranges::range_value_t<const C>;

		template <class C>
		concept WeightRange = std::ranges::forward_range<const C>
			&& IsWeightValue<WeightRangeValue<C>>
			&& std::convertible_to<std::ranges::range_reference_t<const C>, WeightRangeValue<C>>;

		template <class C>
		inline constexpr bool is_weight_range_v = WeightRange<C>;

		template <class C, class Visit>
		inline void VisitWeightRange(const C& weights, Visit&& visit)
		{
			auto it = std::ranges::begin(weights);
			const auto last = std::ranges::end(weights);
			for (; it != last; ++it)
				visit(*it);
		}

		// @randx-include ../../common/distributions/prepared_weights.inc
	}

	/// @brief 复用固定权重的离散分布，返回权重在源容器中的下标
	class WeightedIndexDistribution
	{
	// @randx-include ../../common/distributions/weighted_index_distribution.inc

		/// @brief 使用指定引擎抽取原下标
		/// @pre 当前对象具有已构造的权重状态
		template <detail::RandomEngine Engine>
		[[nodiscard]] std::size_t operator()(Engine& engine)
		// @randx-include ../../common/distributions/weighted_index_distribution_draw.inc
	};

	/// @brief 按权重随机选取索引
	/// @param weights 权重容器（元素为数值类型）
	/// @return 按权重概率选中的索引值
	template <class WeightContainer>
	[[nodiscard]]
	inline typename WeightContainer::size_type RandWeighted(const WeightContainer& weights)
	// @randx-include ../../common/distributions/rand_weighted_01_body.inc

	/// @brief 按权重随机选取索引（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param weights 权重容器（元素为数值类型）
	/// @return 按权重概率选中的索引值
	template <detail::RandomEngine Engine, class WeightContainer>
	[[nodiscard]]
	inline typename WeightContainer::size_type RandWeighted(Engine& engine, const WeightContainer& weights)
	// @randx-include ../../common/distributions/rand_weighted_02_body.inc

	/// @brief 按预构建权重分布随机选取索引；支持分布对象复用，查找复杂度取决于标准库实现
	/// @param dist 预构建的 std::discrete_distribution 对象
	/// @return 按权重概率选中的索引值
	template <class IntType>
	[[nodiscard]]
	inline IntType RandWeighted(std::discrete_distribution<IntType>& dist)
	// @randx-include ../../common/distributions/rand_weighted_03_body.inc

	/// @brief 按预构建权重分布随机选取索引（指定引擎）；支持分布对象复用，查找复杂度取决于标准库实现
	/// @param engine 自定义随机数引擎
	/// @param dist 预构建的 std::discrete_distribution 对象
	/// @return 按权重概率选中的索引值
	template <detail::RandomEngine Engine, class IntType>
	[[nodiscard]]
	inline IntType RandWeighted(Engine& engine, std::discrete_distribution<IntType>& dist)
	// @randx-include ../../common/distributions/rand_weighted_04_body.inc
