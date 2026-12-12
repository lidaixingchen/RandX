	{
		return detail::DrawWeightedIndex(weights, []() -> Xoshiro256StarStar& { return DefaultEngine(); });
	}
