	/// @brief 生成 [min, max] 范围内的随机整数（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param min 下界（含）
	/// @param max 上界（含）
	/// @return 均匀分布于 [min, max] 的随机整数
	template <class T, class Engine,
		std::enable_if_t<std::is_integral_v<T> && !std::is_same_v<std::remove_cv_t<T>, bool> && detail::is_random_engine_v<Engine>>*>
	[[nodiscard]]
	inline T RandInt(Engine& engine, T min, T max)
	// @randx-include ../../common/distributions/rand_int_03_body.inc

	/// @brief 采用无偏 Bit-Extraction 直通算法生成 [0, 1) 半开区间的随机浮点数（指定引擎重载）
	/// @tparam T 浮点数类型（float / double）
	/// @param engine 伪随机数生成引擎（自动兼容 32 位与 64 位输出引擎）
	/// @return [0, 1) 范围内的无偏伪随机浮点数
	template <typename T = double, class Engine,
	          typename std::enable_if_t<std::is_floating_point_v<T> && detail::is_random_engine_v<Engine>, int> = 0>
	[[nodiscard]] inline constexpr T RandCanonical(Engine& engine)
// @randx-include ../../common/distributions/rand_canonical_engine_body.inc

	namespace detail
	{
		// @randx-include ../../common/distributions/triangular_kernel.inc
	}

	/// @brief 生成三角分布随机数
	/// @param min 下界（含）
	/// @param peak 众数
	/// @param max 上界（不含）
	/// @return 服从以 peak 为众数的 [min, max) 三角分布随机数
	template <class T = double, std::enable_if_t<std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandTriangular(T min, T peak, T max)
// @randx-include ../../common/distributions/rand_triangular_default_body.inc

	/// @brief 生成三角分布随机数（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param min 下界（含）
	/// @param peak 众数
	/// @param max 上界（不含）
	/// @return 服从以 peak 为众数的 [min, max) 三角分布随机数
	template <class Engine, class T = double,
		std::enable_if_t<detail::is_random_engine_v<Engine> && std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandTriangular(Engine& engine, T min, T peak, T max)
// @randx-include ../../common/distributions/rand_triangular_body.inc

	/// @brief 生成 [min, max) 范围内的随机浮点数（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param min 下界（含，默认 0）
	/// @param max 上界（不含，默认 1）
	/// @return 均匀分布于 [min, max) 的随机浮点数
	template <class T = double, class Engine,
		std::enable_if_t<std::is_floating_point_v<T> && detail::is_random_engine_v<Engine>>* = nullptr>
	[[nodiscard]]
	inline T RandReal(Engine& engine, T min = T{0}, T max = T{1})
	// @randx-include ../../common/distributions/rand_real_02_body.inc
