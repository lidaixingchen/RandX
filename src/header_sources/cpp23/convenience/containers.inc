	/// @brief 随机打乱容器
	/// @param c 待打乱的容器
	template <std::ranges::random_access_range Container>
		requires std::permutable<std::ranges::iterator_t<Container>>
	inline void RandShuffle(Container&& c)
	{
		std::ranges::shuffle(c, DefaultEngine());
	}

	/// @brief 用 [min, max] 范围的随机整数填充迭代器区间
	/// @param first 起始迭代器
	/// @param last 结束迭代器
	/// @param min 随机数下界（含）
	/// @param max 随机数上界（含）
	/// @note T 从 min/max 推导，不从迭代器 value_type 推导。
	///       若容器元素类型与 min/max 字面量类型不一致，需显式指定 T 或用匹配类型的字面量。
	template <class It, class Sentinel, class T>
		requires detail::RandFillable<It, T> && std::integral<T> && (!std::same_as<std::remove_cv_t<T>, bool>) && std::sentinel_for<Sentinel, It>
	inline void RandFill(It first, Sentinel last, T min, T max)
// @randx-include ../../common/convenience/rand_fill_02_body.inc

	namespace detail
	{
		// @randx-include ../../common/distributions/real_interval_kernel.inc
		// @randx-include ../../common/distributions/stable_gamma_log_sampling.inc
	}

	/// @brief 用 [min, max) 范围的随机浮点数填充迭代器区间
	/// @param first 起始迭代器
	/// @param last 结束迭代器/哨兵
	/// @param min 随机数下界（含）
	/// @param max 随机数上界（不含）
	template <class It, class Sentinel, std::floating_point T>
		requires std::output_iterator<It, T> && std::sentinel_for<Sentinel, It>
	inline void RandFill(It first, Sentinel last, T min, T max)
// @randx-include ../../common/convenience/rand_fill_04_body.inc

	/// @brief 用 [min, max] 范围的随机整数填充迭代器区间（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param first 起始迭代器
	/// @param last 结束迭代器/哨兵
	/// @param min 随机数下界（含）
	/// @param max 随机数上界（含）
	template <class It, class Sentinel, class T, detail::RandomEngine Engine>
		requires detail::RandFillable<It, T> && std::integral<T> && (!std::same_as<std::remove_cv_t<T>, bool>) && std::sentinel_for<Sentinel, It>
	inline void RandFill(Engine& engine, It first, Sentinel last, T min, T max)
// @randx-include ../../common/convenience/rand_fill_03_body.inc

	/// @brief 用 [min, max) 范围的随机浮点数填充迭代器区间（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param first 起始迭代器
	/// @param last 结束迭代器/哨兵
	/// @param min 随机数下界（含）
	/// @param max 随机数上界（不含）
	template <class It, class Sentinel, std::floating_point T, detail::RandomEngine Engine>
		requires std::output_iterator<It, T> && std::sentinel_for<Sentinel, It>
	inline void RandFill(Engine& engine, It first, Sentinel last, T min, T max)
// @randx-include ../../common/convenience/rand_fill_body.inc

	/// @brief 生成含 n 个随机整数的 vector
	/// @param min 随机数下界（含）
	/// @param max 随机数上界（含）
	/// @param n 生成数量
	/// @return 含 n 个均匀分布于 [min, max] 的随机整数 vector
	template <std::integral T = int>
		requires (!std::same_as<std::remove_cv_t<T>, bool>)
	[[nodiscard]]
	inline std::vector<T> RandVector(T min, T max, std::size_t n)
// @randx-include ../../common/convenience/rand_vector_03_body.inc

	/// @brief 生成含 n 个随机浮点数的 vector
	/// @param min 随机数下界（含）
	/// @param max 随机数上界（不含）
	/// @param n 生成数量
	/// @return 含 n 个均匀分布于 [min, max) 的随机浮点数 vector
	template <std::floating_point T = double>
	[[nodiscard]]
	inline std::vector<T> RandVector(T min, T max, std::size_t n)
// @randx-include ../../common/convenience/rand_vector_03_body.inc

	/// @brief 生成含 n 个随机整数的 vector（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param min 随机数下界（含）
	/// @param max 随机数上界（含）
	/// @param n 生成数量
	/// @return 含 n 个均匀分布于 [min, max] 的随机整数 vector
	template <std::integral T = int, detail::RandomEngine Engine>
		requires (!std::same_as<std::remove_cv_t<T>, bool>)
	[[nodiscard]]
	inline std::vector<T> RandVector(Engine& engine, T min, T max, std::size_t n)
// @randx-include ../../common/convenience/rand_vector_02_body.inc

	/// @brief 生成含 n 个随机浮点数的 vector（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param min 随机数下界（含）
	/// @param max 随机数上界（不含）
	/// @param n 生成数量
	/// @return 含 n 个均匀分布于 [min, max) 的随机浮点数 vector
	template <std::floating_point T = double, detail::RandomEngine Engine>
	[[nodiscard]]
	inline std::vector<T> RandVector(Engine& engine, T min, T max, std::size_t n)
// @randx-include ../../common/convenience/rand_vector_body.inc
