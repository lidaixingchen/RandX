		template <class T>
		struct IsStandardIntegerDistributionType : std::bool_constant<
			std::is_same_v<T, short> ||
			std::is_same_v<T, unsigned short> ||
			std::is_same_v<T, int> ||
			std::is_same_v<T, unsigned int> ||
			std::is_same_v<T, long> ||
			std::is_same_v<T, unsigned long> ||
			std::is_same_v<T, long long> ||
			std::is_same_v<T, unsigned long long>>
		{
		};

		template <class T>
		inline void ValidatePoissonMean(double mean)
		{
			if (!std::isfinite(mean) || mean < 0.0)
				throw std::invalid_argument("RandPoisson: mean must be non-negative");

			constexpr int PoissonDoublePrecisionDigits = std::numeric_limits<double>::digits;
			if constexpr (std::numeric_limits<T>::digits <= PoissonDoublePrecisionDigits)
			{
				if (mean > static_cast<double>((std::numeric_limits<T>::max)()))
					throw std::invalid_argument("RandPoisson: mean exceeds maximum value of return type");
			}
			else
			{
				const double maximumExclusiveMean = std::ldexp(1.0, std::numeric_limits<T>::digits);
				if (mean >= maximumExclusiveMean)
					throw std::invalid_argument("RandPoisson: mean exceeds maximum value of return type");
			}
		}

		template <class T>
		struct IsGeometricDistributionType : std::bool_constant<
			std::is_integral_v<T> &&
			std::is_same_v<T, std::remove_cv_t<T>> &&
			!std::is_same_v<T, bool> &&
			(std::numeric_limits<T>::digits <= std::numeric_limits<std::uint64_t>::digits)>
		{
		};

		template <class T>
		inline bool UseStandardBinomial(T trials, double probability)
		{
			if (trials < 0 || !std::isfinite(probability) || probability < 0.0 || probability > 1.0)
				throw std::invalid_argument("RandBinomial: invalid t or p");

			// 以双精度有效位的一半划分小概率与大计数，避免补概率或相近的大数相减时丢失精度。
			const double limit = std::sqrt(std::numeric_limits<double>::epsilon());
			return trials > 0 && static_cast<double>(trials) < 1.0 / limit &&
				probability > limit && probability < 1.0 - limit;
		}
