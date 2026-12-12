	/// @brief 生成指数分布随机数
	/// @param lambda 速率参数（默认 1，均值 = 1/lambda）
	/// @return 服从 Exp(lambda) 的随机数
	template <class T = double, std::enable_if_t<std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandExp(T lambda = T{1})
// @randx-include ../../common/distributions/rand_exp_body.inc

	/// @brief 生成指数分布随机数（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param lambda 速率参数（默认 1，均值 = 1/lambda）
	/// @return 服从 Exp(lambda) 的随机数
	template <class Engine, class T = double,
		std::enable_if_t<detail::is_random_engine_v<Engine> && std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandExp(Engine& engine, T lambda = T{1})
// @randx-include ../../common/distributions/rand_exp_02_body.inc

	namespace detail
	{
		// @randx-include ../../common/distributions/integer_distribution_traits.inc

		template <class Engine, class T>
		inline T SampleBinomialTail(Engine& engine, T trials, double probability);
	}

	/// @brief 生成泊松分布随机数
	/// @tparam T 返回类型为 short、int、long、long long 或其对应的无符号类型
	/// @param mean 均值参数（默认 1.0）
	/// @return 服从 Poisson(mean) 的随机整数
	template <class T = int, std::enable_if_t<detail::IsStandardIntegerDistributionType<T>::value>* = nullptr>
	[[nodiscard]]
	inline T RandPoisson(double mean = 1.0)
	// @randx-include ../../common/distributions/rand_poisson_01_body.inc

	/// @brief 生成泊松分布随机数（指定引擎重载）
	/// @tparam T 返回类型为 short、int、long、long long 或其对应的无符号类型
	/// @param engine 自定义随机数引擎
	/// @param mean 均值参数（默认 1.0）
	/// @return 服从 Poisson(mean) 的随机整数
	template <class Engine, class T = int,
		std::enable_if_t<detail::is_random_engine_v<Engine> && detail::IsStandardIntegerDistributionType<T>::value>* = nullptr>
	[[nodiscard]]
	inline T RandPoisson(Engine& engine, double mean = 1.0)
	// @randx-include ../../common/distributions/rand_poisson_02_body.inc

	/// @brief 生成伽马分布随机数
	/// @param alpha 形状参数（默认 1）
	/// @param beta 尺度参数（默认 1）
	/// @return 服从 Gamma(alpha, beta) 的随机数
	template <class T = double, std::enable_if_t<std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandGamma(T alpha = T{1}, T beta = T{1})
// @randx-include ../../common/distributions/rand_gamma_body.inc

	/// @brief 生成伽马分布随机数（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param alpha 形状参数（默认 1）
	/// @param beta 尺度参数（默认 1）
	/// @return 服从 Gamma(alpha, beta) 的随机数
	template <class Engine, class T = double,
		std::enable_if_t<detail::is_random_engine_v<Engine> && std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandGamma(Engine& engine, T alpha = T{1}, T beta = T{1})
// @randx-include ../../common/distributions/rand_gamma_02_body.inc

	/// @brief 生成二项分布随机数
	/// @tparam T 返回类型为 short、int、long、long long 或其对应的无符号类型
	/// @param t 试验次数（默认 1）
	/// @param p 每次成功概率（默认 0.5）
	/// @return 服从 B(t, p) 的随机整数
	template <class T = int, std::enable_if_t<detail::IsStandardIntegerDistributionType<T>::value>* = nullptr>
	[[nodiscard]]
	inline T RandBinomial(T t = 1, double p = 0.5)
	// @randx-include ../../common/distributions/rand_binomial_01_body.inc

	/// @brief 生成二项分布随机数（指定引擎重载）
	/// @tparam T 返回类型为 short、int、long、long long 或其对应的无符号类型
	/// @param engine 自定义随机数引擎
	/// @param t 试验次数（默认 1）
	/// @param p 每次成功概率（默认 0.5）
	/// @return 服从 B(t, p) 的随机整数
	template <class Engine, class T = int,
		std::enable_if_t<detail::is_random_engine_v<Engine> && detail::IsStandardIntegerDistributionType<T>::value>* = nullptr>
	[[nodiscard]]
	inline T RandBinomial(Engine& engine, T t = 1, double p = 0.5)
	// @randx-include ../../common/distributions/rand_binomial_02_body.inc

	/// @brief 生成对数正态分布随机数
	/// @param mean 对数均值（默认 0）
	/// @param stddev 对数标准差（默认 1）
	/// @return 服从 LogNormal(mean, stddev) 的随机数
	template <class T = double, std::enable_if_t<std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandLogNormal(T mean = T{0}, T stddev = T{1})
// @randx-include ../../common/distributions/rand_log_normal_body.inc

	/// @brief 生成对数正态分布随机数（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param mean 对数均值（默认 0）
	/// @param stddev 对数标准差（默认 1）
	/// @return 服从 LogNormal(mean, stddev) 的随机数
	template <class Engine, class T = double,
		std::enable_if_t<detail::is_random_engine_v<Engine> && std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandLogNormal(Engine& engine, T mean = T{0}, T stddev = T{1})
// @randx-include ../../common/distributions/rand_log_normal_02_body.inc

	/// @brief 生成几何分布随机数（首次成功前的失败次数）
	/// @tparam T bool 以外的 cv 未限定整数类型，数值位数不超过 std::uint64_t 位宽；该范围内字符类型也受支持
	/// @param p 每次成功概率（默认 0.5）
	/// @return 服从 Geometric(p) 的随机整数
	/// @throw std::overflow_error 抽样值超出返回类型范围时抛出
	template <class T = int, std::enable_if_t<detail::IsGeometricDistributionType<T>::value>* = nullptr>
	[[nodiscard]]
	inline T RandGeometric(double p = 0.5)
// @randx-include ../../common/distributions/rand_geometric_body.inc

	/// @brief 生成几何分布随机数（指定引擎重载）
	/// @tparam T bool 以外的 cv 未限定整数类型，数值位数不超过 std::uint64_t 位宽；该范围内字符类型也受支持
	/// @param engine 自定义随机数引擎
	/// @param p 每次成功概率（默认 0.5）
	/// @return 服从 Geometric(p) 的随机整数
	/// @throw std::overflow_error 抽样值超出返回类型范围时抛出
	template <class Engine, class T = int,
		std::enable_if_t<detail::is_random_engine_v<Engine> && detail::IsGeometricDistributionType<T>::value>* = nullptr>
	[[nodiscard]]
	inline T RandGeometric(Engine& engine, double p = 0.5)
// @randx-include ../../common/distributions/geometric_body.inc

	/// @brief 生成柯西分布随机数
	/// @param a 位置参数（默认 0）
	/// @param b 尺度参数（默认 1）
	/// @return 服从 Cauchy(a, b) 的随机数
	template <class T = double, std::enable_if_t<std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandCauchy(T a = T{0}, T b = T{1})
// @randx-include ../../common/distributions/rand_cauchy_body.inc

	/// @brief 生成柯西分布随机数（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param a 位置参数（默认 0）
	/// @param b 尺度参数（默认 1）
	/// @return 服从 Cauchy(a, b) 的随机数
	template <class Engine, class T = double,
		std::enable_if_t<detail::is_random_engine_v<Engine> && std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandCauchy(Engine& engine, T a = T{0}, T b = T{1})
// @randx-include ../../common/distributions/rand_cauchy_02_body.inc

	/// @brief 生成韦布尔分布随机数
	/// @param a 形状参数（默认 1）
	/// @param b 尺度参数（默认 1）
	/// @return 服从 Weibull(a, b) 的随机数
	template <class T = double, std::enable_if_t<std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandWeibull(T a = T{1}, T b = T{1})
// @randx-include ../../common/distributions/rand_weibull_body.inc

	/// @brief 生成韦布尔分布随机数（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param a 形状参数（默认 1）
	/// @param b 尺度参数（默认 1）
	/// @return 服从 Weibull(a, b) 的随机数
	template <class Engine, class T = double,
		std::enable_if_t<detail::is_random_engine_v<Engine> && std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandWeibull(Engine& engine, T a = T{1}, T b = T{1})
// @randx-include ../../common/distributions/rand_weibull_02_body.inc

	/// @brief 生成极值分布（Gumbel）随机数
	/// @param a 位置参数（默认 0）
	/// @param b 尺度参数（默认 1）
	/// @return 服从 ExtremeValue(a, b) 的随机数
	template <class T = double, std::enable_if_t<std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandExtremeValue(T a = T{0}, T b = T{1})
// @randx-include ../../common/distributions/rand_extreme_value_body.inc

	/// @brief 生成极值分布随机数（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param a 位置参数（默认 0）
	/// @param b 尺度参数（默认 1）
	/// @return 服从 ExtremeValue(a, b) 的随机数
	template <class Engine, class T = double,
		std::enable_if_t<detail::is_random_engine_v<Engine> && std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandExtremeValue(Engine& engine, T a = T{0}, T b = T{1})
// @randx-include ../../common/distributions/rand_extreme_value_02_body.inc

	/// @brief 生成卡方分布随机数
	/// @param n 自由度（默认 1）
	/// @return 服从 ChiSquared(n) 的随机数
	template <class T = double, std::enable_if_t<std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandChiSquared(T n = T{1})
// @randx-include ../../common/distributions/rand_chi_squared_body.inc

	/// @brief 生成卡方分布随机数（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param n 自由度（默认 1）
	/// @return 服从 ChiSquared(n) 的随机数
	template <class Engine, class T = double,
		std::enable_if_t<detail::is_random_engine_v<Engine> && std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandChiSquared(Engine& engine, T n = T{1})
// @randx-include ../../common/distributions/rand_chi_squared_02_body.inc

	/// @brief 生成学生 t 分布随机数
	/// @param n 自由度（默认 1）
	/// @return 服从 StudentT(n) 的随机数
	template <class T = double, std::enable_if_t<std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandStudentT(T n = T{1})
// @randx-include ../../common/distributions/rand_student_t_body.inc

	/// @brief 生成学生 t 分布随机数（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param n 自由度（默认 1）
	/// @return 服从 StudentT(n) 的随机数
	template <class Engine, class T = double,
		std::enable_if_t<detail::is_random_engine_v<Engine> && std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandStudentT(Engine& engine, T n = T{1})
// @randx-include ../../common/distributions/rand_student_t_02_body.inc

	/// @brief 生成 Fisher F 分布随机数
	/// @param m 第一自由度（默认 1）
	/// @param n 第二自由度（默认 1）
	/// @return 服从 FisherF(m, n) 的随机数
	template <class T = double, std::enable_if_t<std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandFisherF(T m = T{1}, T n = T{1})
// @randx-include ../../common/distributions/rand_fisher_f_body.inc

	/// @brief 生成 Fisher F 分布随机数（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param m 第一自由度（默认 1）
	/// @param n 第二自由度（默认 1）
	/// @return 服从 FisherF(m, n) 的随机数
	template <class Engine, class T = double,
		std::enable_if_t<detail::is_random_engine_v<Engine> && std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandFisherF(Engine& engine, T m = T{1}, T n = T{1})
// @randx-include ../../common/distributions/rand_fisher_f_02_body.inc

	namespace detail
	{
		template <class T>
		using BetaWorkType = std::conditional_t<std::is_same_v<T, float>, double, T>;

		// @randx-include ../../common/distributions/beta_log_sampling.inc
		// @randx-include ../../common/distributions/binomial_sampling.inc
	}

	/// @brief 生成 Beta 分布随机数
	/// @param a 形状参数（默认 1）
	/// @param b 形状参数（默认 1）
	/// @return 服从 Beta(a, b) 的随机数
	/// @note 无 STL 对应，自实现 Gamma(a)/(Gamma(a)+Gamma(b))
	template <class T = double, std::enable_if_t<std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandBeta(T a = T{1}, T b = T{1})
	// @randx-include ../../common/distributions/rand_beta_01_body.inc

	/// @brief 生成 Beta 分布随机数（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param a 形状参数（默认 1）
	/// @param b 形状参数（默认 1）
	/// @return 服从 Beta(a, b) 的随机数
	template <class Engine, class T = double,
		std::enable_if_t<detail::is_random_engine_v<Engine> && std::is_floating_point_v<T>>* = nullptr>
	[[nodiscard]]
	inline T RandBeta(Engine& engine, T a = T{1}, T b = T{1})
	// @randx-include ../../common/distributions/rand_beta_02_body.inc
