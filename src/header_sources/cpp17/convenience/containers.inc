	namespace detail
	{
		template <class Container, class = void>
		struct is_std_shuffleable_container : std::false_type {};

		template <class Container>
		struct is_std_shuffleable_container<Container, std::void_t<
			decltype(std::begin(std::declval<Container&>())),
			decltype(std::end(std::declval<Container&>())),
			typename std::iterator_traits<decltype(std::begin(std::declval<Container&>()))>::value_type,
			decltype(*std::declval<decltype(std::begin(std::declval<Container&>()))&>())>>
			: std::bool_constant<
				is_random_access_container_v<Container>
				&& std::is_same_v<decltype(std::begin(std::declval<Container&>())),
					decltype(std::end(std::declval<Container&>()))>
				&& !std::is_const_v<std::remove_reference_t<Container>>
				&& std::is_move_constructible_v<typename std::iterator_traits<
					decltype(std::begin(std::declval<Container&>()))>::value_type>
				&& std::is_move_assignable_v<typename std::iterator_traits<
					decltype(std::begin(std::declval<Container&>()))>::value_type>
				&& std::is_swappable_with_v<
					decltype(*std::declval<decltype(std::begin(std::declval<Container&>()))&>()),
					decltype(*std::declval<decltype(std::begin(std::declval<Container&>()))&>())>> {};

		template <class Container>
		inline constexpr bool is_std_shuffleable_container_v =
			is_std_shuffleable_container<Container>::value;
	}

	/// @brief 随机打乱容器
	/// @param c 待打乱的容器
	template <class Container,
		std::enable_if_t<detail::is_std_shuffleable_container_v<Container>>* = nullptr>
	inline void RandShuffle(Container&& c)
	{
		std::shuffle(std::begin(c), std::end(c), DefaultEngine());
	}

	/// @brief 用 [min, max] 范围的随机整数填充迭代器区间
	/// @param first 起始迭代器
	/// @param last 结束迭代器
	/// @param min 随机数下界（含）
	/// @param max 随机数上界（含）
	/// @note T 从 min/max 推导，不从迭代器 value_type 推导。
	///       若容器元素类型与 min/max 字面量类型不一致，需显式指定 T 或用匹配类型的字面量。
	template <class It, class T,
		std::enable_if_t<detail::is_rand_fillable_v<It, T> && std::is_integral_v<T> && !std::is_same_v<std::remove_cv_t<T>, bool>>* = nullptr>
	inline void RandFill(It first, It last, T min, T max)
// @randx-include ../../common/convenience/rand_fill_02_body.inc

	namespace detail
	{
		// @randx-include ../../common/distributions/real_interval_kernel.inc
		// @randx-include ../../common/distributions/stable_gamma_log_sampling.inc
	}

	/// @brief 用 [min, max) 范围的随机浮点数填充迭代器区间
	/// @param first 起始迭代器
	/// @param last 结束迭代器
	/// @param min 随机数下界（含）
	/// @param max 随机数上界（不含）
	template <class It, class T,
		std::enable_if_t<detail::is_rand_fillable_v<It, T> && std::is_floating_point_v<T>>* = nullptr>
	inline void RandFill(It first, It last, T min, T max)
// @randx-include ../../common/convenience/rand_fill_04_body.inc

	/// @brief 用 [min, max] 范围的随机整数填充迭代器区间（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param first 起始迭代器
	/// @param last 结束迭代器
	/// @param min 随机数下界（含）
	/// @param max 随机数上界（含）
	template <class It, class T, class Engine,
		std::enable_if_t<detail::is_rand_fillable_v<It, T> && std::is_integral_v<T> && !std::is_same_v<std::remove_cv_t<T>, bool> && detail::is_random_engine_v<Engine>>* = nullptr>
	inline void RandFill(Engine& engine, It first, It last, T min, T max)
// @randx-include ../../common/convenience/rand_fill_03_body.inc

	/// @brief 用 [min, max) 范围的随机浮点数填充迭代器区间（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param first 起始迭代器
	/// @param last 结束迭代器
	/// @param min 随机数下界（含）
	/// @param max 随机数上界（不含）
	template <class It, class T, class Engine,
		std::enable_if_t<detail::is_rand_fillable_v<It, T> && std::is_floating_point_v<T> && detail::is_random_engine_v<Engine>>* = nullptr>
	inline void RandFill(Engine& engine, It first, It last, T min, T max)
// @randx-include ../../common/convenience/rand_fill_body.inc

	/// @brief 生成含 n 个随机整数的 vector
	/// @param min 随机数下界（含）
	/// @param max 随机数上界（含）
	/// @param n 生成数量
	/// @return 含 n 个均匀分布于 [min, max] 的随机整数 vector
	template <class T = int,
		std::enable_if_t<std::is_integral_v<T> && !std::is_same_v<std::remove_cv_t<T>, bool>>* = nullptr>
	[[nodiscard]]
	inline std::vector<T> RandVector(T min, T max, std::size_t n)
// @randx-include ../../common/convenience/rand_vector_03_body.inc

	/// @brief 生成含 n 个随机浮点数的 vector
	/// @param min 随机数下界（含）
	/// @param max 随机数上界（不含）
	/// @param n 生成数量
	/// @return 含 n 个均匀分布于 [min, max) 的随机浮点数 vector
	template <class T = double,
		std::enable_if_t<std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline std::vector<T> RandVector(T min, T max, std::size_t n)
// @randx-include ../../common/convenience/rand_vector_03_body.inc

	/// @brief 生成含 n 个随机整数的 vector（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param min 随机数下界（含）
	/// @param max 随机数上界（含）
	/// @param n 生成数量
	/// @return 含 n 个均匀分布于 [min, max] 的随机整数 vector
	template <class T, class Engine,
		std::enable_if_t<std::is_integral_v<T> && !std::is_same_v<std::remove_cv_t<T>, bool> && detail::is_random_engine_v<Engine>>* = nullptr>
	[[nodiscard]]
	inline std::vector<T> RandVector(Engine& engine, T min, T max, std::size_t n)
// @randx-include ../../common/convenience/rand_vector_02_body.inc

	/// @brief 生成含 n 个随机浮点数的 vector（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param min 随机数下界（含）
	/// @param max 随机数上界（不含）
	/// @param n 生成数量
	/// @return 含 n 个均匀分布于 [min, max) 的随机浮点数 vector
	template <class T, class Engine,
		std::enable_if_t<std::is_floating_point_v<T> && detail::is_random_engine_v<Engine>>* = nullptr>
	[[nodiscard]]
	inline std::vector<T> RandVector(Engine& engine, T min, T max, std::size_t n)
// @randx-include ../../common/convenience/rand_vector_body.inc
