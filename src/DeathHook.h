#pragma once

// Version 2 death interception.
//
// Hooks PlayerCharacter's Actor::KillImpl (vtable slot 0x117, 1.10.163 layout).
// When the player would die, the kill is cancelled, the player is held at 1 HP,
// and the Papyrus external event "BloodDebt_PlayerDowned" is sent with the killer.
//
// Papyrus side (F4SE ScriptObject API):
//   RegisterForExternalEvent("BloodDebt_PlayerDowned", "OnPlayerDowned")
//   Function OnPlayerDowned(Actor akKiller, Float afDamage)
//
// While a death is pending, further kills are swallowed. The pending state ends when
// Papyrus calls EndDeathSequence() (respawn done) or KillPlayer() (true death).
// Fail-safes fall back to the vanilla death:
//   - interception is off until Papyrus turns it on (SetDeathInterception)
//   - no script is registered for the event
//   - a pending death is older than the timeout (Papyrus stalled or broken)
namespace BloodDebt::DeathHook
{
	inline constexpr auto kEventName = "BloodDebt_PlayerDowned"sv;

	void Install();

	void SetEnabled(bool a_enabled);
	bool IsEnabled();
	bool IsPending();
	void SetTimeout(float a_seconds);

	// Respawn finished: the next lethal hit starts a new death sequence.
	void EndDeathSequence();

	// True death: lets the vanilla kill run, crediting a_killer.
	void KillPlayer(RE::Actor* a_killer);

	// Clears a pending death left over from before a load or new game.
	void Reset();
}
