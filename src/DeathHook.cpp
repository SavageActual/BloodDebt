#include "DeathHook.h"

#include <atomic>
#include <chrono>

namespace BloodDebt::DeathHook
{
	namespace
	{
		using clock = std::chrono::steady_clock;

		std::atomic_bool  g_enabled{ false };  // off until Papyrus has registered and switched it on
		std::atomic_bool  g_pending{ false };
		std::atomic_bool  g_bypass{ false };   // set while KillPlayer() runs the real kill
		std::atomic<float> g_timeoutSeconds{ 30.0f };
		clock::time_point g_pendingSince{};

		std::size_t CountEventListeners()
		{
			const auto papyrus = F4SE::GetPapyrusInterface();
			if (!papyrus) {
				return 0;
			}

			std::size_t count = 0;
			papyrus->GetExternalEventRegistrations(
				kEventName, &count,
				[](std::uint64_t, const char*, const char*, void* a_data) {
					++*static_cast<std::size_t*>(a_data);
				});
			return count;
		}

		// Brings health back above zero so the game stops trying to kill the player.
		void KeepAlive(RE::PlayerCharacter* a_player)
		{
			const auto values = RE::ActorValue::GetSingleton();
			if (!values || !values->health) {
				return;
			}
			const auto& health = *values->health;
			const float current = a_player->GetActorValue(health);
			if (current < 1.0f) {
				a_player->RestoreActorValue(health, 1.0f - current);
			}
		}

		bool PendingTimedOut()
		{
			const auto limit = std::chrono::duration<float>(g_timeoutSeconds.load());
			return clock::now() - g_pendingSince > limit;
		}

		struct PlayerKillImpl
		{
			static void thunk(RE::PlayerCharacter* a_this, RE::Actor* a_attacker, float a_damage, bool a_sendEvent, bool a_ragdollInstant)
			{
				if (g_bypass || !g_enabled) {
					return func(a_this, a_attacker, a_damage, a_sendEvent, a_ragdollInstant);
				}

				if (g_pending) {
					if (PendingTimedOut()) {
						logger::warn("Death sequence pending for over {:.0f} s; allowing vanilla death", g_timeoutSeconds.load());
						g_pending = false;
						return func(a_this, a_attacker, a_damage, a_sendEvent, a_ragdollInstant);
					}
					KeepAlive(a_this);  // already handling a death: swallow further kills
					return;
				}

				if (CountEventListeners() == 0) {
					logger::warn("No script registered for {}; allowing vanilla death", kEventName);
					return func(a_this, a_attacker, a_damage, a_sendEvent, a_ragdollInstant);
				}

				g_pending = true;
				g_pendingSince = clock::now();
				KeepAlive(a_this);

				// The player killing themselves (own grenade) has no NPC killer.
				RE::Actor* killer = (a_attacker && a_attacker != a_this) ? a_attacker : nullptr;

				logger::info("Player death intercepted: killer {:08X}, damage {:.1f}",
					killer ? killer->GetFormID() : 0u, a_damage);

				::Papyrus::detail::SendPapyrusExternalEvent(std::string{ kEventName }, killer, a_damage);
			}

			static inline REL::Relocation<decltype(thunk)> func;
		};
	}

	void Install()
	{
		REL::Relocation<std::uintptr_t> vtbl{ RE::VTABLE::PlayerCharacter[0] };
		PlayerKillImpl::func = REL::Relocation<decltype(PlayerKillImpl::thunk)>{ vtbl.write_vfunc(0x117, PlayerKillImpl::thunk) };
		logger::info("Hooked PlayerCharacter::KillImpl (vtable slot 0x117)");
	}

	void SetEnabled(bool a_enabled)
	{
		g_enabled = a_enabled;
		if (!a_enabled) {
			g_pending = false;
		}
		logger::info("Death interception {}", a_enabled ? "on" : "off");
	}

	bool IsEnabled() { return g_enabled; }

	bool IsPending() { return g_pending; }

	void SetTimeout(float a_seconds)
	{
		g_timeoutSeconds = std::clamp(a_seconds, 5.0f, 300.0f);
	}

	void EndDeathSequence()
	{
		g_pending = false;
		logger::info("Death sequence ended (respawn)");
	}

	void KillPlayer(RE::Actor* a_killer)
	{
		const auto player = RE::PlayerCharacter::GetSingleton();
		if (!player || !PlayerKillImpl::func.address()) {
			return;
		}

		logger::info("True death: killer {:08X}", a_killer ? a_killer->GetFormID() : 0u);
		g_bypass = true;
		PlayerKillImpl::func(player, a_killer, 0.0f, true, false);
		g_bypass = false;
		g_pending = false;
	}

	void Reset()
	{
		g_pending = false;
		g_bypass = false;
	}
}
