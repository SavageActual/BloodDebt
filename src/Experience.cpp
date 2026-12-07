#include "Experience.h"

namespace BloodDebt::XP
{
	namespace
	{
		float GameSettingFloat(std::string_view a_name, float a_default)
		{
			const auto settings = RE::GameSettingCollection::GetSingleton();
			const auto setting = settings ? settings->GetSetting(a_name) : nullptr;
			if (setting && setting->GetType() == RE::Setting::SETTING_TYPE::kFloat) {
				return setting->GetFloat();
			}
			logger::warn("Game setting {} not found, using {}", a_name, a_default);
			return a_default;
		}

		struct PlayerXP
		{
			RE::PlayerCharacter*      player{ nullptr };
			const RE::ActorValueInfo* av{ nullptr };
			double                    value{ 0.0 };  // raw Experience actor value
			double                    floor{ 0.0 };  // value the reset writes
		};

		std::optional<PlayerXP> Read(Mode a_mode)
		{
			const auto player = RE::PlayerCharacter::GetSingleton();
			const auto values = RE::ActorValue::GetSingleton();
			if (!player || !values || !values->experience) {
				logger::error("Experience actor value unavailable");
				return std::nullopt;
			}

			PlayerXP xp;
			xp.player = player;
			xp.av = values->experience;
			xp.value = player->GetActorValue(*xp.av);

			const auto levelFloor = LevelFloor(player->GetLevel());

			auto mode = a_mode;
			if (mode == Mode::kAuto) {
				mode = xp.value >= levelFloor ? Mode::kTotal : Mode::kProgress;
			}
			xp.floor = mode == Mode::kTotal ? levelFloor : 0.0;

			logger::debug("XP read: value {:.1f}, level {}, floor {:.1f}, mode {}",
				xp.value, player->GetLevel(), xp.floor, mode == Mode::kTotal ? "total" : "progress");
			return xp;
		}
	}

	double LevelFloor(std::int32_t a_level)
	{
		const double base = GameSettingFloat("fXPLevelUpBase"sv, 200.0f);
		const double mult = GameSettingFloat("fXPLevelUpMult"sv, 75.0f);
		const double n = std::max(a_level, 1) - 1;  // level-ups completed
		return base * n + mult * n * (n - 1.0) / 2.0;
	}

	std::int32_t GetXPIntoCurrentLevel(Mode a_mode)
	{
		const auto xp = Read(a_mode);
		if (!xp) {
			return 0;
		}
		return static_cast<std::int32_t>(std::max(xp->value - xp->floor, 0.0));
	}

	std::int32_t ResetXPToLevelFloor(Mode a_mode)
	{
		const auto xp = Read(a_mode);
		if (!xp) {
			return 0;
		}

		const double removed = xp->value - xp->floor;
		if (removed <= 0.0) {
			return 0;
		}

		xp->player->SetActorValue(*xp->av, static_cast<float>(xp->floor));
		logger::info("XP reset: {:.0f} -> {:.0f} ({:.0f} removed)", xp->value, xp->floor, removed);
		return static_cast<std::int32_t>(removed);
	}
}
