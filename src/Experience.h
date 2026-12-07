#pragma once

namespace BloodDebt::XP
{
	// How the player's "Experience" actor value is read.
	//  kAuto:     decide per call (value >= level floor -> total XP, else progress into level)
	//  kTotal:    the value is lifetime XP; the floor is the XP needed to reach the current level
	//  kProgress: the value is XP into the current level; the floor is 0
	enum class Mode : std::int32_t
	{
		kAuto = 0,
		kTotal = 1,
		kProgress = 2
	};

	// Lifetime XP needed to reach a_level, from fXPLevelUpBase / fXPLevelUpMult.
	double LevelFloor(std::int32_t a_level);

	// XP the player has earned since their last level-up.
	std::int32_t GetXPIntoCurrentLevel(Mode a_mode);

	// Sets the player's XP back to the floor of their current level. Never lowers
	// the level. Returns the XP removed.
	std::int32_t ResetXPToLevelFloor(Mode a_mode);
}
