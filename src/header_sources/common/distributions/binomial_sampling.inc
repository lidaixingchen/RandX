		template <class Engine, class T>
		inline T SampleBinomial(Engine& engine, T trials, double probability)
		{
			const double rare = (std::min)(probability, 1.0 - probability);
			if (trials == 0 || rare == 0.0 || rare > std::numeric_limits<double>::epsilon())
			{
				std::binomial_distribution<T> dist(trials, probability);
				return dist(engine);
			}

			// 各试验的单位指数时钟在此期限内响起的概率为 rare。
			// 剩余 n 个时钟的最短等待时间服从速率为 n 的指数分布。
			double remaining = -std::log1p(-rare);
			T events = 0;
			while (events < trials)
			{
				constexpr int word_bits = std::numeric_limits<std::uint64_t>::digits;
				const double unit = std::ldexp(static_cast<double>(Generate64Bits(engine)) + 0.5, -word_bits);
				if (unit >= 1.0)
					break;
				const double wait = -std::log1p(-unit) / static_cast<double>(trials - events);
				if (wait > remaining)
					break;
				remaining -= wait;
				++events;
			}
			return probability == rare ? events : static_cast<T>(trials - events);
		}
