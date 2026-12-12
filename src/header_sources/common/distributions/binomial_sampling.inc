		template <class Engine>
		inline double BinomialWaitingUnit(Engine& engine, int scale_bits)
		{
			constexpr int word_bits = std::numeric_limits<std::uint64_t>::digits;
			constexpr int smallest_exponent =
				std::numeric_limits<double>::min_exponent - std::numeric_limits<double>::digits;
			int exponent = -word_bits;
			std::uint64_t word = Generate64Bits(engine);
			// 首个格子仍可能跨越稀有事件的边界，按需补充低位直至浮点分辨率下限。
			while (word == 0 && exponent > smallest_exponent)
			{
				word = Generate64Bits(engine);
				exponent -= word_bits;
			}
			return std::ldexp(static_cast<double>(word) + 0.5, exponent + scale_bits);
		}

		inline double BinomialPivotLogOdds(std::uint64_t n, std::uint64_t rank, double probability,
			double right_scale, double log_factor_ratio)
		{
			// 分成两个可精确表示的整数，保留 rank - n*p 在大计数下的个位差值。
			constexpr int half_bits = std::numeric_limits<std::uint64_t>::digits / 2;
			constexpr auto half_range = std::uint64_t{1} << half_bits;
			const double high = static_cast<double>(n / half_range * half_range);
			const double low = static_cast<double>(n % half_range);
			const double offset = std::fma(-probability, low,
				std::fma(-probability, high, static_cast<double>(rank)));

			// 分界点的胜算为两份 Gamma 样本之比。尺度为 k-1/3 和 n-k+2/3，
			// 先相对 p/(1-p) 居中，再合并随机扰动，保留分界点逼近 p 时的差量。
			const double gap = offset - (1.0 + probability) / 3.0;
			return std::log1p(gap / (probability * right_scale)) + log_factor_ratio;
		}

		template <class Engine, class T>
		inline T SampleBinomialTail(Engine& engine, T trials, double probability)
		{
			// 每个等待时间消耗一个或多个随机字。按预期事件数选择逐个等待或次序统计量分解。
			constexpr double waiting_event_limit = 16;
			T events = 0;
			while (static_cast<double>(trials - events) * probability > waiting_event_limit)
			{
				// 将成功看作均匀样本落在 [0, probability) 中。第 k 个次序统计量
				// 服从 Beta(k, n-k+1)，取接近期望的 k 使剩余问题集中在分界点附近。
				const T n = static_cast<T>(trials - events);
				const T rank = static_cast<T>(static_cast<double>(n) * probability);
				const double left_scale = static_cast<double>(rank) - 1.0 / 3.0;
				const double right_scale = static_cast<double>(n - rank) + 2.0 / 3.0;
				const double left_factor = SampleGammaLogFactor(engine, left_scale);
				const double right_factor = SampleGammaLogFactor(engine, right_scale);
				const double log_odds = BinomialPivotLogOdds(n, rank, probability, right_scale,
					left_factor - right_factor);

				if (log_odds > 0)
				{
					// 成功只可能出现在左侧，递归统计其中越过阈值的个数。左侧至多约为原规模的一半。
					const T left = static_cast<T>(rank - 1);
					const double miss = (1.0 - probability) * -std::expm1(-log_odds);
					const T failures = SampleBinomial(engine, left, miss);
					return static_cast<T>(events + (left - failures));
				}

				// 分界点及左侧样本全部成功，右侧样本在 [pivot, 1) 内条件均匀。
				events += rank;
				probability *= -std::expm1(log_odds);
			}

			// 各试验的单位指数时钟在期限内响起的概率为 probability。
			// 以剩余时钟数放大时间轴，使等待量服从单位指数分布，避免除法把它舍入到次正规期限上。
			// 次正规概率下，先按整字放大期限和随机数。这个范围内 -log1p(-u) 与 u 同精度。
			const int scale_bits = probability < (std::numeric_limits<double>::min)()
				? std::numeric_limits<std::uint64_t>::digits : 0;
			double remaining = std::ldexp(-std::log1p(-probability), scale_bits) * static_cast<double>(trials - events);
			while (remaining > 0 && events < trials)
			{
				const double unit = BinomialWaitingUnit(engine, scale_bits);
				if (unit >= 1.0)
					break;
				const double wait = scale_bits ? unit : -std::log1p(-unit);
				if (wait >= remaining)
					break;
				remaining -= wait;
				// 一个时钟已响起，剩余期限的比例由 n 变为 n - 1。
				remaining -= remaining / static_cast<double>(trials - events);
				++events;
			}
			return events;
		}

		template <class Engine, class T>
		inline T SampleBinomial(Engine& engine, T trials, double probability)
		{
			if (trials == 0 || probability == 0.0)
				return T{0};
			if (probability == 1.0)
				return trials;

			const double rare = (std::min)(probability, 1.0 - probability);
			// 以双精度有效位的一半划分小概率与大计数，避免补概率或相近的大数相减时丢失精度。
			const double precision_limit = std::sqrt(std::numeric_limits<double>::epsilon());
			if (rare > precision_limit && static_cast<double>(trials) < 1.0 / precision_limit)
			{
				std::binomial_distribution<T> dist(trials, probability);
				return dist(engine);
			}

			const T events = SampleBinomialTail(engine, trials, rare);
			return probability == rare ? events : static_cast<T>(trials - events);
		}
