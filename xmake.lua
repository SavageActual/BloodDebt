-- Blood Debt F4SE plugin, built for Fallout 4 1.10.163 (pre-next-gen).
-- Library: alandtse/CommonLibF4 (git submodule at lib/commonlibf4).
--
-- Configure once with the newer runtimes switched off:
--   xmake f -m releasedbg --fallout_f4=y --fallout_f4ng=n --fallout_f4vr=n

set_xmakever("2.8.2")

includes("lib/commonlibf4/CommonLibF4")

set_project("BloodDebt")
set_version("1.0.0")
set_license("GPL-3.0")
set_languages("c++23")
set_warnings("allextra")
set_encodings("utf-8")

add_rules("mode.debug", "mode.releasedbg")

add_requires("rsm-binary-io", "rsm-mmio")
add_requires("spdlog", { configs = { header_only = false, wchar = true, std_format = true } })

target("BloodDebt")
    add_deps("commonlibf4-ng")

    add_rules("commonlibf4-ng.plugin", {
        name = "BloodDebt",
        author = "Blood Debt",
        description = "Death and revenge: weapon/ammo transfer and XP reset natives for Papyrus"
    })

    add_files("src/**.cpp")
    add_headerfiles("src/**.h")
    add_includedirs("src")
    set_pcxxheader("src/pch.h")
