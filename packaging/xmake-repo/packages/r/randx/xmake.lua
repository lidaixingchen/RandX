package("randx")
    set_kind("library", {headeronly = true})
    set_homepage("https://github.com/lidaixingchen/RandX")
    set_description("Modern, fast, and header-only C++ pseudo-random number generator and distribution library (C++17/C++23).")
    set_license("MIT")

    add_urls("https://github.com/lidaixingchen/RandX/archive/refs/tags/v$(version).tar.gz")

    add_versions("2.1.0", "2ceb5d40cabe185972d3b211deea33d87eaa63e03dfc4adf6c73d4fdfd03dfcb")
    add_versions("2.0.0", "5ffe72db4785579eda15cf818399ec25a0237ced7923f3233ea153b9b9f245ed")
    add_versions("1.5.0", "58de552b77cf898b0d744368151d6d38a691e05b040087dbdbacf4bc23f2b5b1")
    add_versions("1.4.3", "2227db348490f72e0aa8aaff923b24b773dec268656ef60bec3fe997e2fbac61")
    add_versions("1.4.2", "25badb73e98b2e83456bea63bb60b1f335091576ec1d1c06ec2649ed92fc84bf")
    add_versions("1.4.0", "ecf611c6f340986df2abf3191def2222a3287f5e20ec4280c88996770a95eec7")
    add_versions("1.3.1", "f271bbcb26bea7747ee292646df895c2305b696bb0d58d69b54e84fe96fab3c1")

    if is_plat("windows", "mingw") then
        add_syslinks("bcrypt")
    elseif is_plat("macosx") then
        add_frameworks("Security")
    end

    on_install(function (package)
        os.cp("RandX.hpp", package:installdir("include"))
        os.cp("RandX_Cpp17.hpp", package:installdir("include"))
    end)

    on_test(function (package)
        assert(package:check_cxxsnippets({test = [[
            #include <RandX.hpp>
            #include <cstdint>
            static void test() {
                std::uint64_t v = RandX::RandInt<std::uint64_t>(0, 1000);
                std::uint8_t buf[16];
                RandX::SecureRandomBytes(buf, sizeof(buf));
                (void)v;
            }
        ]]}, {configs = {languages = "c++23", encodings = "utf-8"}}))
        assert(package:check_cxxsnippets({test = [[
            #include <RandX_Cpp17.hpp>
            #include <cstdint>
            static void test() {
                std::uint64_t v = RandX::RandInt<std::uint64_t>(0, 1000);
                std::uint8_t buf[16];
                RandX::SecureRandomBytes(buf, sizeof(buf));
                (void)v;
            }
        ]]}, {configs = {languages = "c++17", encodings = "utf-8"}}))
    end)
