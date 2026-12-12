	{
		return detail::DrawWeightedIndex(weights, [&engine]() -> Engine& { return engine; });
	}
