	namespace detail
	{
		// @randx-include ../../common/distributions/weight_value.inc

		template <class C, class = void>
		struct WeightAccess
		{
			template <class Range>
			static auto Begin(const Range& weights) -> decltype(range_access::Begin(weights))
			{
				return range_access::Begin(weights);
			}

			template <class Range>
			static auto End(const Range& weights) -> decltype(range_access::End(weights))
			{
				return range_access::End(weights);
			}
		};

		// 常量成员和自由函数都可用时，与范围 for 和 C++23 范围访问保持相同顺序。
		template <class C>
		struct WeightAccess<C, std::void_t<
			decltype(*std::declval<const C&>().begin()),
			decltype(std::declval<const C&>().begin() != std::declval<const C&>().end() ? true : false)>>
		{
			static auto Begin(const C& weights) { return weights.begin(); }
			static auto End(const C& weights) { return weights.end(); }
		};

		template <class C>
		using WeightIterator = decltype(WeightAccess<C>::Begin(std::declval<const C&>()));

		template <class C>
		using WeightSentinel = decltype(WeightAccess<C>::End(std::declval<const C&>()));

		template <class C>
		using WeightRangeValue = typename std::iterator_traits<WeightIterator<C>>::value_type;

		template <class C, class = void>
		struct IsWeightRange : std::false_type {};

		template <class C>
		struct IsWeightRange<C, std::void_t<
			WeightRangeValue<C>,
			typename std::iterator_traits<WeightIterator<C>>::iterator_category,
			decltype(*std::declval<WeightIterator<C>&>()),
			decltype(++std::declval<WeightIterator<C>&>()),
			decltype(std::declval<WeightIterator<C>&>() != std::declval<const WeightSentinel<C>&>() ? true : false)>>
			: std::bool_constant<
				IsWeightValue<WeightRangeValue<C>> &&
				std::is_base_of_v<std::forward_iterator_tag,
					typename std::iterator_traits<WeightIterator<C>>::iterator_category> &&
				std::is_convertible_v<decltype(*std::declval<WeightIterator<C>&>()), WeightRangeValue<C>>> {};

		template <class C>
		inline constexpr bool is_weight_range_v = IsWeightRange<C>::value;

		template <class C, class Visit>
		inline void VisitWeightRange(const C& weights, Visit&& visit)
		{
			auto it = WeightAccess<C>::Begin(weights);
			const WeightSentinel<C> last = WeightAccess<C>::End(weights);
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
		template <class Engine,
			std::enable_if_t<detail::is_random_engine_v<Engine>>* = nullptr>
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
	template <class Engine, class WeightContainer,
		std::enable_if_t<detail::is_random_engine_v<Engine>>* = nullptr>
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
	template <class Engine, class IntType,
		std::enable_if_t<detail::is_random_engine_v<Engine>>* = nullptr>
	[[nodiscard]]
	inline IntType RandWeighted(Engine& engine, std::discrete_distribution<IntType>& dist)
	// @randx-include ../../common/distributions/rand_weighted_04_body.inc
