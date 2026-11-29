#include "../Project Reboot 3.0/SoloPracticePolicy.h"

#include <cassert>

int main()
{
	using namespace SoloPractice;
	assert(ParseBotCount("") == 0);
	assert(ParseBotCount("0") == 0);
	assert(ParseBotCount("1") == 1);
	assert(ParseBotCount("20") == MaxBots);
	assert(ParseBotCount("21") == 0);
	assert(ParseBotCount("-1") == 0);
	assert(ParseBotCount("2extra") == 0);
	assert(ParseBotCount("2147483648") == 0);
	assert(!CanShoot(ShotRange, ReactionSeconds - 0.01f));
	assert(!CanShoot(ShotRange + 1.f, ReactionSeconds));
	assert(!CanShoot(0.f, ReactionSeconds));
	assert(CanShoot(ShotRange, ReactionSeconds));
	assert(HitProbability(1000.f) > HitProbability(ShotRange));
	assert(HitProbability(ShotRange) > 0.f);
}
