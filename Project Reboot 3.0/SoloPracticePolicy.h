#pragma once

#include <charconv>
#include <string_view>

namespace SoloPractice
{
	constexpr int MaxBots = 20;
	constexpr float SightRange = 7000.f;
	constexpr float ShotRange = 5000.f;
	constexpr float ReactionSeconds = 0.55f;
	constexpr float ShotInterval = 0.75f;

	inline int ParseBotCount(std::string_view Value)
	{
		int Count = 0;
		if (Value.empty()) return 0;
		const auto End = Value.data() + Value.size();
		const auto Result = std::from_chars(Value.data(), End, Count);
		return Result.ec == std::errc{} && Result.ptr == End && Count > 0 && Count <= MaxBots ? Count : 0;
	}

	inline bool CanShoot(float Distance, float SeenSeconds)
	{
		return Distance > 0.f && Distance <= ShotRange && SeenSeconds >= ReactionSeconds;
	}

	inline float HitProbability(float Distance)
	{
		return 0.42f - 0.32f * Distance / ShotRange;
	}
}
