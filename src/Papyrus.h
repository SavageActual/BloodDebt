#pragma once

namespace BloodDebt::Papyrus
{
	inline constexpr auto kScript = "BD_Native"sv;
	inline constexpr std::int32_t kAPIVersion = 1;

	bool F4SEAPI Register(RE::BSScript::IVirtualMachine* a_vm);
}
