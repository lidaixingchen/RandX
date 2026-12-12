	////////////////////////////////////////////////////////////////
	//
	//	扩展便捷 API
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

	/// @brief 无放回抽样（随机访问迭代器版，hash-set / 索引数组双分支）
	/// @param first 范围起始迭代器
	/// @param last 范围结束迭代器/哨兵
	/// @param n 抽取数量
	/// @return 含 n 个随机选取元素的 vector
	// 路径 1：随机访问迭代器（hash-set / 索引数组双分支）
	template <std::random_access_iterator It, std::sentinel_for<It> Sentinel>
		requires detail::RandomAccessSampleIterator<It>
	[[nodiscard]]
	RANDX_DETAIL_SAMPLE_INLINE std::vector<std::iter_value_t<It>>
	RandSample(It first, Sentinel last, std::iter_difference_t<It> n)
	{
		using Diff = std::iter_difference_t<It>;
		using T = std::iter_value_t<It>;
		const Diff size = static_cast<Diff>(std::ranges::distance(first, last));
		// 整型差值使用空请求快路径；其他差值类型由内核判定。
		if constexpr (std::is_integral_v<Diff>)
			if (n <= 0 || size <= 0) return {};
		return detail::SampleRandomAccess<T, Diff, detail::SampleDistributionLifetime::Selection>(
			first, size, n, []() -> Xoshiro256StarStar& { return DefaultEngine(); });
	}

	/// @brief 无放回抽样：按索引从容器中随机抽取 n 个元素
	/// @param c 源容器（const 限定后仍支持随机访问遍历）
	/// @param n 抽取数量（若 n >= 容器大小则返回全部元素的副本）
	/// @return 含 n 个随机选取元素的 vector
	template <class Container>
		requires std::ranges::random_access_range<const Container>
			&& detail::RandomAccessSampleIterator<std::ranges::iterator_t<const Container>>
	[[nodiscard]]
	RANDX_DETAIL_SAMPLE_INLINE auto RandSample(const Container& c, std::size_t n)
	{
		using T = std::ranges::range_value_t<const Container>;
		using Diff = std::ranges::range_difference_t<const Container>;
		if (detail::IsEmptySampleRequest(n)) return std::vector<T>{};
		// @randx-include ../../common/sampling/sample_container_count.inc
		const auto first = std::ranges::begin(c);
		const auto last = std::ranges::end(c);
		const Diff size = std::ranges::distance(first, last);
		if (size <= 0) return std::vector<T>{};
		auto& engine = DefaultEngine();
		// @randx-include ../../common/sampling/sample_container_bitmap.inc
		return RandSample(engine, first, first + size, count);
	}

	/// @brief 无放回抽样（输入迭代器版，reservoir sampling Algorithm R）
	/// @note 元素须可由迭代器引用复制构造，并可由该引用赋值
	/// @param first 范围起始迭代器
	/// @param last 范围结束迭代器/哨兵
	/// @param n 抽取数量
	/// @return 含 n 个随机选取元素的 vector
	// 路径 2：输入迭代器（reservoir sampling, Algorithm R）
	template <std::input_iterator It, std::sentinel_for<It> Sentinel>
		requires (!std::random_access_iterator<It>)
			&& detail::ReservoirSampleIterator<It>
	[[nodiscard]]
	inline std::vector<std::iter_value_t<It>>
	RandSample(It first, Sentinel last, std::iter_difference_t<It> n)
	{
		using Diff = std::iter_difference_t<It>;
		using T = std::iter_value_t<It>;
		return detail::SampleReservoir<T, Diff>(first, last, n, []() -> Xoshiro256StarStar& { return DefaultEngine(); });
	}

	/// @brief 无放回抽样（指定引擎，随机访问迭代器版）
	/// @param engine 自定义随机数引擎
	/// @param first 范围起始迭代器
	/// @param last 范围结束迭代器/哨兵
	/// @param n 抽取数量
	/// @return 含 n 个随机选取元素的 vector
	// 引擎重载 —— 随机访问迭代器
	template <std::random_access_iterator It, std::sentinel_for<It> Sentinel, detail::RandomEngine Engine>
		requires detail::RandomAccessSampleIterator<It>
	[[nodiscard]]
	RANDX_DETAIL_SAMPLE_INLINE std::vector<std::iter_value_t<It>>
	RandSample(Engine& engine, It first, Sentinel last, std::iter_difference_t<It> n)
	{
		using Diff = std::iter_difference_t<It>;
		using T = std::iter_value_t<It>;
		const Diff size = static_cast<Diff>(std::ranges::distance(first, last));
		// 整型差值使用空请求快路径；其他差值类型由内核判定。
		if constexpr (std::is_integral_v<Diff>)
			if (n <= 0 || size <= 0) return {};
		return detail::SampleRandomAccess<T, Diff, detail::SampleDistributionLifetime::Draw>(
			first, size, n, [&engine]() -> Engine& { return engine; });
	}

	/// @brief 无放回抽样（指定引擎，输入迭代器版，reservoir sampling）
	/// @note 元素须可由迭代器引用复制构造，并可由该引用赋值
	/// @param engine 自定义随机数引擎
	/// @param first 范围起始迭代器
	/// @param last 范围结束迭代器/哨兵
	/// @param n 抽取数量
	/// @return 含 n 个随机选取元素的 vector
	// 引擎重载 —— 输入迭代器（reservoir）
	template <std::input_iterator It, std::sentinel_for<It> Sentinel, detail::RandomEngine Engine>
		requires (!std::random_access_iterator<It>)
			&& detail::ReservoirSampleIterator<It>
	[[nodiscard]]
	inline std::vector<std::iter_value_t<It>>
	RandSample(Engine& engine, It first, Sentinel last, std::iter_difference_t<It> n)
	{
		using Diff = std::iter_difference_t<It>;
		using T = std::iter_value_t<It>;
		return detail::SampleReservoir<T, Diff, detail::SampleDistributionLifetime::Draw>(first, last, n, [&engine]() -> Engine& { return engine; });
	}

	/// @brief 无放回抽样：从容器中随机抽取 n 个元素（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param c 源容器（const 限定后仍支持随机访问遍历）
	/// @param n 抽取数量
	/// @return 含 n 个随机选取元素的 vector
	template <detail::RandomEngine Engine, class Container>
		requires std::ranges::random_access_range<const Container>
			&& detail::RandomAccessSampleIterator<std::ranges::iterator_t<const Container>>
	[[nodiscard]]
	RANDX_DETAIL_SAMPLE_INLINE auto RandSample(Engine& engine, const Container& c, std::size_t n)
	{
		using T = std::ranges::range_value_t<const Container>;
		using Diff = std::ranges::range_difference_t<const Container>;
		if (detail::IsEmptySampleRequest(n)) return std::vector<T>{};
		// @randx-include ../../common/sampling/sample_container_count.inc
		const auto first = std::ranges::begin(c);
		const auto last = std::ranges::end(c);
		const Diff size = std::ranges::distance(first, last);
		if (size <= 0) return std::vector<T>{};
		// @randx-include ../../common/sampling/sample_container_bitmap.inc
		return RandSample(engine, first, first + size, count);
	}
#undef RANDX_DETAIL_SAMPLE_INLINE

	/// @brief 生成 [0, n) 的随机排列
	/// @param n 排列长度
	/// @return 含 0 到 n-1 随机排列的 vector
	[[nodiscard]]
	inline std::vector<std::size_t> RandPermutation(std::size_t n)
	// @randx-include ../../common/sampling/rand_permutation_body.inc

	/// @}
