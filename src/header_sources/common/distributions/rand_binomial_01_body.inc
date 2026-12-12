	{
		if (detail::UseStandardBinomial(t, p))
		{
			std::binomial_distribution<T> dist(t, p);
			return dist(DefaultEngine());
		}
		return detail::SampleBinomialTail(DefaultEngine(), t, p);
	}
