	{
		if (detail::UseStandardBinomial(t, p))
		{
			std::binomial_distribution<T> dist(t, p);
			return dist(engine);
		}
		return detail::SampleBinomialTail(engine, t, p);
	}
