	////////////////////////////////////////////////////////////////
	//
	//	扩展便捷 API
	//
	//



	// ============================================================
	// RandSample 迭代器版
	// 路径 1：随机访问迭代器 —— hash-set / 索引数组双分支
	// 路径 2：输入迭代器 —— reservoir sampling (Algorithm R)
	// ============================================================

	namespace detail
	{
		// 抽样适配与位图路径在调用点展开，索引操作内核持有分配与遍历。
#if defined(_MSC_VER)
#define RANDX_DETAIL_SAMPLE_INLINE __forceinline
#elif defined(__GNUC__) || defined(__clang__)
#define RANDX_DETAIL_SAMPLE_INLINE inline __attribute__((always_inline))
#else
#define RANDX_DETAIL_SAMPLE_INLINE inline
#endif
		// @randx-include ../../common/sampling/sample_bitmap_and_lifetime.inc

		template <class T, class Diff, SampleDistributionLifetime Lifetime, class It, class GetEngine>
		RANDX_DETAIL_SAMPLE_INLINE std::vector<T> SampleRandomAccess(It& first, Diff size, Diff n, GetEngine&& getEngine)
		// @randx-include ../../common/sampling/sample_random_access_body.inc


		template <class T, class Diff, SampleDistributionLifetime Lifetime = SampleDistributionLifetime::Selection, class It, class Sentinel, class GetEngine>
		RANDX_DETAIL_SAMPLE_INLINE std::vector<T> SampleReservoir(It& first, Sentinel& last, Diff n, GetEngine&& getEngine)
		// @randx-include ../../common/sampling/sample_reservoir_body.inc
	}

	// 路径 1：随机访问迭代器（hash-set / 索引数组双分支）
	template <class It,
		std::enable_if_t<detail::is_random_access_sample_iterator_v<It>>* = nullptr>
	[[nodiscard]]
	RANDX_DETAIL_SAMPLE_INLINE std::vector<typename std::iterator_traits<It>::value_type>
	RandSample(It first, It last, typename std::iterator_traits<It>::difference_type n)
	{
		using Diff = typename std::iterator_traits<It>::difference_type;
		using T = typename std::iterator_traits<It>::value_type;
		const Diff size = std::distance(first, last);
		// 整型差值使用空请求快路径；其他差值类型由内核判定。
		if constexpr (std::is_integral_v<Diff>)
			if (n <= 0 || size <= 0) return {};
		return detail::SampleRandomAccess<T, Diff, detail::SampleDistributionLifetime::Selection>(
			first, size, n, []() -> Xoshiro256StarStar& { return DefaultEngine(); });
	}

	// 路径 2：输入迭代器（reservoir sampling, Algorithm R）
	// 元素须可由迭代器引用复制构造，并可由该引用赋值。
	template <class It,
		std::enable_if_t<detail::is_input_iterator_v<It>
			&& !detail::is_random_access_iterator_v<It>
			&& detail::is_reservoir_sample_iterator_v<It>>* = nullptr>
	[[nodiscard]]
	inline std::vector<typename std::iterator_traits<It>::value_type>
	RandSample(It first, It last, typename std::iterator_traits<It>::difference_type n)
	{
		using Diff = typename std::iterator_traits<It>::difference_type;
		using T = typename std::iterator_traits<It>::value_type;
		return detail::SampleReservoir<T, Diff>(first, last, n, []() -> Xoshiro256StarStar& { return DefaultEngine(); });
	}

	// 引擎重载 —— 随机访问迭代器
	template <class It, class Engine,
		std::enable_if_t<detail::is_random_access_sample_iterator_v<It> && detail::is_random_engine_v<Engine>>* = nullptr>
	[[nodiscard]]
	RANDX_DETAIL_SAMPLE_INLINE std::vector<typename std::iterator_traits<It>::value_type>
	RandSample(Engine& engine, It first, It last, typename std::iterator_traits<It>::difference_type n)
	{
		using Diff = typename std::iterator_traits<It>::difference_type;
		using T = typename std::iterator_traits<It>::value_type;
		const Diff size = std::distance(first, last);
		// 整型差值使用空请求快路径；其他差值类型由内核判定。
		if constexpr (std::is_integral_v<Diff>)
			if (n <= 0 || size <= 0) return {};
		return detail::SampleRandomAccess<T, Diff, detail::SampleDistributionLifetime::Draw>(
			first, size, n, [&engine]() -> Engine& { return engine; });
	}

	// 引擎重载 —— 输入迭代器（reservoir）
	// 元素须可由迭代器引用复制构造，并可由该引用赋值。
	template <class It, class Engine,
		std::enable_if_t<detail::is_input_iterator_v<It>
			&& !detail::is_random_access_iterator_v<It>
			&& detail::is_random_engine_v<Engine>
			&& detail::is_reservoir_sample_iterator_v<It>>* = nullptr>
	[[nodiscard]]
	inline std::vector<typename std::iterator_traits<It>::value_type>
	RandSample(Engine& engine, It first, It last, typename std::iterator_traits<It>::difference_type n)
	{
		using Diff = typename std::iterator_traits<It>::difference_type;
		using T = typename std::iterator_traits<It>::value_type;
		return detail::SampleReservoir<T, Diff, detail::SampleDistributionLifetime::Draw>(first, last, n, [&engine]() -> Engine& { return engine; });
	}

	/// @brief 无放回抽样：按索引从容器中随机抽取 n 个元素
	/// @param c 源容器（const 限定后仍支持随机访问遍历）
	/// @param n 抽取数量（若 n >= 容器大小则返回全部元素的副本）
	/// @return 含 n 个随机选取元素的 vector
	template <class Container,
		std::enable_if_t<detail::is_random_access_sample_container_v<const Container>>* = nullptr>
	[[nodiscard]]
	RANDX_DETAIL_SAMPLE_INLINE auto RandSample(const Container& c, std::size_t n)
	{
		using T = typename std::iterator_traits<decltype(std::begin(c))>::value_type;
		using Diff = typename std::iterator_traits<decltype(std::begin(c))>::difference_type;
		if (detail::IsEmptySampleRequest(n)) return std::vector<T>{};
		// @randx-include ../../common/sampling/sample_container_count.inc
		const auto first = std::begin(c);
		const auto last = std::end(c);
		const Diff size = std::distance(first, last);
		if (size <= 0) return std::vector<T>{};
		auto& engine = DefaultEngine();
		// @randx-include ../../common/sampling/sample_container_bitmap.inc
		return RandSample(engine, first, last, count);
	}

	/// @brief 无放回抽样：从容器中随机抽取 n 个元素（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param c 源容器（const 限定后仍支持随机访问遍历）
	/// @param n 抽取数量
	/// @return 含 n 个随机选取元素的 vector
	template <class Engine, class Container,
		std::enable_if_t<detail::is_random_engine_v<Engine> && detail::is_random_access_sample_container_v<const Container>>* = nullptr>
	[[nodiscard]]
	RANDX_DETAIL_SAMPLE_INLINE auto RandSample(Engine& engine, const Container& c, std::size_t n)
	{
		using T = typename std::iterator_traits<decltype(std::begin(c))>::value_type;
		using Diff = typename std::iterator_traits<decltype(std::begin(c))>::difference_type;
		if (detail::IsEmptySampleRequest(n)) return std::vector<T>{};
		// @randx-include ../../common/sampling/sample_container_count.inc
		const auto first = std::begin(c);
		const auto last = std::end(c);
		const Diff size = std::distance(first, last);
		if (size <= 0) return std::vector<T>{};
		// @randx-include ../../common/sampling/sample_container_bitmap.inc
		return RandSample(engine, first, last, count);
	}
#undef RANDX_DETAIL_SAMPLE_INLINE

	/// @brief 生成 [0, n) 的随机排列
	/// @param n 排列长度
	/// @return 含 [0, n) 随机排列的 vector
	[[nodiscard]]
	inline std::vector<std::size_t> RandPermutation(std::size_t n)
	// @randx-include ../../common/sampling/rand_permutation_body.inc
