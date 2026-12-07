#include "Papyrus.h"

#include "DeathHook.h"
#include "Experience.h"
#include "WeaponTransfer.h"

namespace BloodDebt::Papyrus
{
	namespace
	{
		std::int32_t GetVersion(std::monostate)
		{
			return kAPIVersion;
		}

		std::int32_t TransferWeaponAndAmmo(
			std::monostate,
			RE::Actor*   a_from,
			RE::Actor*   a_to,
			std::int32_t a_ammoMult,
			std::int32_t a_fallbackRounds,
			bool         a_equip)
		{
			return Weapon::TransferWeaponAndAmmo(a_from, a_to, a_ammoMult, a_fallbackRounds, a_equip);
		}

		XP::Mode ToMode(std::int32_t a_mode)
		{
			switch (a_mode) {
				case 1:
					return XP::Mode::kTotal;
				case 2:
					return XP::Mode::kProgress;
				default:
					return XP::Mode::kAuto;
			}
		}

		std::int32_t GetXPIntoCurrentLevel(std::monostate, std::int32_t a_mode)
		{
			return XP::GetXPIntoCurrentLevel(ToMode(a_mode));
		}

		std::int32_t ResetXPToLevelFloor(std::monostate, std::int32_t a_mode)
		{
			return XP::ResetXPToLevelFloor(ToMode(a_mode));
		}

		// --- v2 death interception ---

		void SetDeathInterception(std::monostate, bool a_enabled)
		{
			DeathHook::SetEnabled(a_enabled);
		}

		bool IsDeathInterceptionOn(std::monostate)
		{
			return DeathHook::IsEnabled();
		}

		bool IsDeathPending(std::monostate)
		{
			return DeathHook::IsPending();
		}

		void SetDeathSequenceTimeout(std::monostate, float a_seconds)
		{
			DeathHook::SetTimeout(a_seconds);
		}

		void EndDeathSequence(std::monostate)
		{
			DeathHook::EndDeathSequence();
		}

		void KillPlayer(std::monostate, RE::Actor* a_killer)
		{
			DeathHook::KillPlayer(a_killer);
		}
	}

	bool F4SEAPI Register(RE::BSScript::IVirtualMachine* a_vm)
	{
		if (!a_vm) {
			return false;
		}

		// taskletCallable = false: the VM runs these on the main thread, which the
		// inventory, equip and actor-value calls require.
		a_vm->BindNativeMethod(kScript, "GetVersion"sv, GetVersion, true);
		a_vm->BindNativeMethod(kScript, "TransferWeaponAndAmmo"sv, TransferWeaponAndAmmo, false);
		a_vm->BindNativeMethod(kScript, "GetXPIntoCurrentLevel"sv, GetXPIntoCurrentLevel, false);
		a_vm->BindNativeMethod(kScript, "ResetXPToLevelFloor"sv, ResetXPToLevelFloor, false);
		a_vm->BindNativeMethod(kScript, "SetDeathInterception"sv, SetDeathInterception, false);
		a_vm->BindNativeMethod(kScript, "IsDeathInterceptionOn"sv, IsDeathInterceptionOn, true);
		a_vm->BindNativeMethod(kScript, "IsDeathPending"sv, IsDeathPending, true);
		a_vm->BindNativeMethod(kScript, "SetDeathSequenceTimeout"sv, SetDeathSequenceTimeout, true);
		a_vm->BindNativeMethod(kScript, "EndDeathSequence"sv, EndDeathSequence, false);
		a_vm->BindNativeMethod(kScript, "KillPlayer"sv, KillPlayer, false);

		logger::info("Registered {} native functions (API v{})", kScript, kAPIVersion);
		return true;
	}
}
