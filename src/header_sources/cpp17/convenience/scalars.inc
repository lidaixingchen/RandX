	// 重置默认引擎的种子（用于测试复现）
// @randx-include ../../common/engines/reseed_definition.inc

	// 重置为真随机种子
// @randx-include ../../common/engines/reseed_random_definition.inc

	/// @defgroup basic 基础生成
	/// @brief RandInt / RandReal / RandBool / RandChar / RandBits

	/// @brief 生成 [min, max] 范围内的随机整数
	/// @param min 下界（含）
	/// @param max 上界（含）
	/// @return 均匀分布于 [min, max] 的随机整数
	template <class T = int,
		std::enable_if_t<std::is_integral_v<T> && !std::is_same_v<std::remove_cv_t<T>, bool>>* = nullptr>
	[[nodiscard]]
	inline T RandInt(T min, T max)
	// @randx-include ../../common/distributions/rand_int_01_body.inc

	/// @brief 生成 [0, max] 范围内的随机整数
	/// @param max 上界（含）
	/// @return 均匀分布于 [0, max] 的随机整数
	template <class T = int,
		std::enable_if_t<std::is_integral_v<T> && !std::is_same_v<std::remove_cv_t<T>, bool>>* = nullptr>
	[[nodiscard]]
	inline T RandInt(T max)
	// @randx-include ../../common/distributions/rand_int_02_body.inc

	/// @brief 生成 [min, max) 范围内的随机浮点数
	/// @param min 下界（含，默认 0）
	/// @param max 上界（不含，默认 1）
	/// @return 均匀分布于 [min, max) 的随机浮点数
	template <class T = double, std::enable_if_t<std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandReal(T min = T{0}, T max = T{1})
	// @randx-include ../../common/distributions/rand_real_01_body.inc

	/// @brief 采用无偏 Bit-Extraction 直通算法生成 [0, 1) 半开区间的随机浮点数（默认线程引擎）
	/// @tparam T 浮点数类型（float / double）
	/// @return [0, 1) 范围内的无偏伪随机浮点数
	template <class T = double, std::enable_if_t<std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandCanonical()
	// @randx-include ../../common/distributions/rand_canonical_body.inc

	/// @brief 生成 [0.0, 1.0) 半开区间的双精度浮点数（直通 Bit-Extraction 极速 API）
	[[nodiscard]]
	inline double RandCanonicalDouble()
	// @randx-include ../../common/distributions/rand_canonical_double_body.inc

	/// @brief 生成 [0.0f, 1.0f) 半开区间的单精度浮点数（直通 Bit-Extraction 极速 API）
	[[nodiscard]]
	inline float RandCanonicalFloat()
	// @randx-include ../../common/distributions/rand_canonical_float_body.inc

	/// @brief 生成随机布尔值
	/// @param p 为 true 的概率（默认 0.5）
	/// @return 以概率 p 返回 true
// @randx-include ../../common/convenience/rand_bool_definition.inc

	/// @brief 生成随机布尔值（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param p 为 true 的概率（默认 0.5）
	/// @return 以概率 p 返回 true
	template <class Engine,
		std::enable_if_t<detail::is_random_engine_v<Engine>>* = nullptr>
	[[nodiscard]]
	inline bool RandBool(Engine& engine, double p = 0.5)
// @randx-include ../../common/convenience/rand_bool_body.inc

	/// @brief 伯努利分布（RandBool 的别名封装，对齐 \<random\> 命名）
	/// @param p 成功概率（默认 0.5）
	/// @return 以概率 p 返回 true
// @randx-include ../../common/distributions/rand_bernoulli_definition.inc

	/// @brief 伯努利分布（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param p 成功概率（默认 0.5）
	/// @return 以概率 p 返回 true
	template <class Engine,
		std::enable_if_t<detail::is_random_engine_v<Engine>>* = nullptr>
	[[nodiscard]]
	inline bool RandBernoulli(Engine& engine, double p = 0.5)
// @randx-include ../../common/distributions/rand_bernoulli_body.inc

	/// @brief 生成 [min, max] 范围内的随机字符
	/// @param min 下界字符（含）
	/// @param max 上界字符（含）
	/// @return 均匀分布于 [min, max] 的随机字符
	/// @note 内部用 int64_t 避免 char32_t 范围（最大 0xFFFFFFFF）溢出 int32_t
	template <class CharT,
		std::enable_if_t<detail::is_character_v<CharT>>* = nullptr>
	[[nodiscard]]
	inline CharT RandChar(CharT min, CharT max)
// @randx-include ../../common/convenience/rand_char_interval_body.inc

	/// @brief 生成 [CharT{}, max] 范围内的随机字符
	/// @param max 上界字符（含）
	/// @return 均匀分布于 [CharT{}, max] 的随机字符
	template <class CharT,
		std::enable_if_t<detail::is_character_v<CharT>>* = nullptr>
	[[nodiscard]]
	inline CharT RandChar(CharT max)
// @randx-include ../../common/convenience/rand_char_02_body.inc

	/// @brief 生成 [min, max] 范围内的随机字符（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param min 下界字符（含）
	/// @param max 上界字符（含）
	/// @return 均匀分布于 [min, max] 的随机字符
	template <class CharT, class Engine,
		std::enable_if_t<detail::is_character_v<CharT> && detail::is_random_engine_v<Engine>>* = nullptr>
	[[nodiscard]]
	inline CharT RandChar(Engine& engine, CharT min, CharT max)
// @randx-include ../../common/convenience/rand_char_interval_engine_body.inc

	/// @brief 生成 [CharT{}, max] 范围内的随机字符（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param max 上界字符（含）
	/// @return 均匀分布于 [CharT{}, max] 的随机字符
	template <class CharT, class Engine,
		std::enable_if_t<detail::is_character_v<CharT> && detail::is_random_engine_v<Engine>>* = nullptr>
	[[nodiscard]]
	inline CharT RandChar(Engine& engine, CharT max)
// @randx-include ../../common/convenience/rand_char_03_body.inc
