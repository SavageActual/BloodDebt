#pragma once

namespace BloodDebt::Weapon
{
	// Result codes returned to Papyrus (values >= 0 are the ammo count given).
	inline constexpr std::int32_t kNoWeapon = -1;    // nothing equipped, or only thrown weapons
	inline constexpr std::int32_t kQuestItem = -2;   // equipped weapon is a quest item: left alone
	inline constexpr std::int32_t kMoveFailed = -3;  // RemoveItem did not move the stack

	// Moves the exact equipped primary-weapon stack (weapon mods, legendary
	// effect, custom name and condition intact) from a_from to a_to, optionally
	// equips it on a_to, then grants ammo from the weapon's NPC Add Ammo List
	// x a_ammoMult. If the list is missing or rolls nothing, a_fallbackRounds
	// x a_ammoMult of the instance's ammo is given instead.
	//
	// Must run on the main thread (the Papyrus binding guarantees this).
	std::int32_t TransferWeaponAndAmmo(
		RE::Actor*   a_from,
		RE::Actor*   a_to,
		std::int32_t a_ammoMult,
		std::int32_t a_fallbackRounds,
		bool         a_equip);
}
