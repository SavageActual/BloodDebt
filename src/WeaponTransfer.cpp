#include "WeaponTransfer.h"

namespace BloodDebt::Weapon
{
	namespace
	{
		struct EquippedWeapon
		{
			RE::TESObjectWEAP*                     weapon{ nullptr };
			std::uint32_t                          stackID{ 0 };
			RE::BSTSmartPointer<RE::ExtraDataList> extra;     // held so the pointer stays valid for matching
			RE::TESAmmo*                           ammo{ nullptr };      // what this instance actually fires
			RE::TESLevItem*                        ammoList{ nullptr };  // WEAP "NPC Add Ammo List"
			bool                                   questItem{ false };   // stack is held by a quest alias
		};

		// Finds the equipped, non-thrown weapon stack. Instance data wins over the
		// base record, so caliber-changing receivers are followed.
		std::optional<EquippedWeapon> FindEquippedPrimary(RE::Actor* a_actor)
		{
			auto list = a_actor ? a_actor->inventoryList : nullptr;
			if (!list) {
				return std::nullopt;
			}

			RE::BSAutoReadLock lock{ list->rwLock };
			for (auto& item : list->data) {
				const auto weapon = item.object ? item.object->As<RE::TESObjectWEAP>() : nullptr;
				if (!weapon || weapon->IsThrownWeapon()) {
					continue;
				}

				std::uint32_t id = 0;
				for (auto stack = item.stackData.get(); stack; stack = stack->nextStack.get(), ++id) {
					if (!stack->IsEquipped()) {
						continue;
					}

					const auto  instance = static_cast<RE::TESObjectWEAP::InstanceData*>(item.GetInstanceData(id));
					const auto& base = weapon->weaponData;

					EquippedWeapon out;
					out.weapon = weapon;
					out.stackID = id;
					out.extra = stack->extra;
					out.ammo = (instance && instance->ammo) ? instance->ammo : base.ammo;
					out.ammoList = (instance && instance->npcAddAmmoList) ? instance->npcAddAmmoList : base.npcAddAmmoList;
					// Quest objects in inventory carry an alias-instance extra (they fill a quest alias).
					out.questItem = stack->extra && stack->extra->HasType(RE::EXTRA_DATA_TYPE::kAliasInstanceArray);
					return out;
				}
			}

			return std::nullopt;
		}

		// Locates the stack that just arrived on a_actor: the same ExtraDataList if the
		// game moved it, otherwise the last stack of that weapon (the newest).
		std::optional<RE::BGSObjectInstance> FindArrivedStack(
			RE::Actor*                a_actor,
			RE::TESObjectWEAP*        a_weapon,
			const RE::ExtraDataList*  a_extra,
			std::uint32_t&            a_stackIDOut)
		{
			auto list = a_actor ? a_actor->inventoryList : nullptr;
			if (!list) {
				return std::nullopt;
			}

			RE::BSAutoReadLock lock{ list->rwLock };
			for (auto& item : list->data) {
				if (item.object != a_weapon) {
					continue;
				}

				std::optional<std::uint32_t> match;
				std::uint32_t                last = 0;
				std::uint32_t                id = 0;
				for (auto stack = item.stackData.get(); stack; stack = stack->nextStack.get(), ++id) {
					if (a_extra && stack->extra.get() == a_extra) {
						match = id;
					}
					last = id;
				}

				a_stackIDOut = match.value_or(last);
				return RE::BGSObjectInstance{ a_weapon, item.GetInstanceData(a_stackIDOut) };
			}

			return std::nullopt;
		}

		// Rolls the leveled list once at a_ref's level and returns the rounds of
		// ammo it produced, plus which ammo form it rolled.
		std::int32_t RollAmmoList(RE::TESLevItem* a_list, RE::TESObjectREFR* a_ref, RE::TESAmmo*& a_rolledAmmo)
		{
			a_rolledAmmo = nullptr;
			if (!a_list) {
				return 0;
			}

			RE::BSScrapArray<RE::CALCED_OBJECT> results;
			a_list->CalculateCurrentFormListForRef(a_ref, results, false);

			std::int32_t total = 0;
			for (const auto& entry : results) {
				const auto ammo = entry.object ? entry.object->As<RE::TESAmmo>() : nullptr;
				if (!ammo || entry.count <= 0) {
					continue;
				}
				if (!a_rolledAmmo) {
					a_rolledAmmo = ammo;
				}
				if (ammo == a_rolledAmmo) {
					total += entry.count;
				}
			}
			return total;
		}
	}

	std::int32_t TransferWeaponAndAmmo(
		RE::Actor*   a_from,
		RE::Actor*   a_to,
		std::int32_t a_ammoMult,
		std::int32_t a_fallbackRounds,
		bool         a_equip)
	{
		if (!a_from || !a_to || a_from == a_to) {
			return kNoWeapon;
		}

		auto found = FindEquippedPrimary(a_from);
		if (!found) {
			logger::info("TransferWeaponAndAmmo: no primary weapon equipped");
			return kNoWeapon;
		}

		if (found->questItem) {
			logger::info("TransferWeaponAndAmmo: {:08X} is a quest item, not taken", found->weapon->GetFormID());
			return kQuestItem;
		}

		// 1. Move the exact stack. Removing an equipped item unequips it first.
		const auto countBefore = a_to->GetInventoryObjectCount(found->weapon);

		RE::TESObjectREFR::RemoveItemData removal{ found->weapon, 1 };
		removal.stackData.push_back(found->stackID);
		removal.reason = RE::ITEM_REMOVE_REASON::kStoreContainer;
		removal.a_otherContainer = a_to;  // field name as spelled in this CommonLibF4 fork
		a_from->RemoveItem(removal);

		if (a_to->GetInventoryObjectCount(found->weapon) <= countBefore) {
			logger::warn("TransferWeaponAndAmmo: weapon {:08X} did not arrive on {:08X}",
				found->weapon->GetFormID(), a_to->GetFormID());
			return kMoveFailed;
		}

		// 2. Equip the arrived instance, not just "a copy of this weapon".
		if (a_equip) {
			std::uint32_t stackID = 0;
			if (auto instance = FindArrivedStack(a_to, found->weapon, found->extra.get(), stackID)) {
				if (auto manager = RE::ActorEquipManager::GetSingleton()) {
					manager->EquipObject(
						a_to, *instance, stackID, 1,
						nullptr,  // default slot
						false,    // queue
						true,     // force
						false,    // sounds
						true,     // apply now
						false);   // locked: let the NPC swap later if it wants
				}
			}
		}

		// 3. Ammo. Melee weapons fire nothing.
		if (!found->ammo || a_ammoMult <= 0) {
			return 0;
		}

		RE::TESAmmo* rolledAmmo = nullptr;
		std::int32_t rounds = RollAmmoList(found->ammoList, a_to, rolledAmmo);

		if (rounds <= 0) {
			rounds = std::max(a_fallbackRounds, 0);
			logger::info("TransferWeaponAndAmmo: no NPC ammo list result, using fallback {} rounds", rounds);
		} else if (rolledAmmo != found->ammo) {
			// Caliber mod: give the same count in the ammo the instance actually fires.
			logger::info("TransferWeaponAndAmmo: list rolled {:08X}, instance fires {:08X}; using instance ammo",
				rolledAmmo ? rolledAmmo->GetFormID() : 0u, found->ammo->GetFormID());
		}

		const auto give = static_cast<std::int32_t>(
			std::min<std::int64_t>(static_cast<std::int64_t>(rounds) * a_ammoMult, 65535));
		if (give > 0) {
			a_to->AddObjectToContainer(found->ammo, nullptr, give, nullptr, RE::ITEM_REMOVE_REASON::kNone);
		}

		logger::info("TransferWeaponAndAmmo: moved {:08X} to {:08X}, gave {} x {:08X}",
			found->weapon->GetFormID(), a_to->GetFormID(), give, found->ammo->GetFormID());
		return give;
	}
}
