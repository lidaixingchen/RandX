		template <class Engine>
		inline double BinomialWaitingUnit(Engine& engine)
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
			return std::ldexp(static_cast<double>(word) + 0.5, exponent);
		}

		template <class Engine, class T>
		inline T SampleBinomial(Engine& engine, T trials, double probability)
		{
			const double rare = (std::min)(probability, 1.0 - probability);
			constexpr double epsilon = std::numeric_limits<double>::epsilon();
			// 当 1 - rare 丢失过半有效位时使用等待时间法。
			// 期望开销以满幅 64 位试验次数、概率为 epsilon 时的事件数为限。
			constexpr double event_budget =
				static_cast<double>((std::numeric_limits<std::uint64_t>::max)()) * epsilon;
			if (trials == 0 || rare == 0.0 || rare > std::sqrt(epsilon)
				|| static_cast<double>(trials) * rare > event_budget)
			{
				std::binomial_distribution<T> dist(trials, probability);
				return dist(engine);
			}

			// 各试验的单位指数时钟在此期限内响起的概率为 rare。
			// 以剩余时钟数放大时间轴，使等待量服从单位指数分布，避免除法把它舍入到次正规期限上。
			double remaining = -std::log1p(-rare) * static_cast<double>(trials);
			T events = 0;
			while (events < trials)
			{
				const double unit = BinomialWaitingUnit(engine);
				if (unit >= 1.0)
					break;
				const double wait = -std::log1p(-unit);
				if (wait >= remaining)
					break;
				remaining -= wait;
				// 一个时钟已响起，剩余期限的比例由 n 变为 n - 1。
				remaining -= remaining / static_cast<double>(trials - events);
				++events;
			}
			return probability == rare ? events : static_cast<T>(trials - events);
		}
