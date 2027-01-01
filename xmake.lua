add_rules("mode.debug", "mode.release")

package("preloader")
    set_urls("https://github.com/LiteLDev/preloader-android.git")
    add_versions("main", "main")
    add_deps("cmake")
    on_install("android", function (package)
        import("package.tools.cmake").install(package)
    end)
package_end()

add_requires("preloader", "nlohmann_json v3.11.3", "glm", "entt", "fmt")

target("HUDium")
    set_kind("shared")
    set_languages("c++20")
    set_strip("all")
    add_files("src/**.cpp", "third_party/bedrocktools/src/*.cpp", "third_party/bedrocktools/src/core/Diag.cpp")
    add_includedirs("include", "src", "third_party/bedrocktools/include", "third_party/bedrocktools/src")
    add_defines("ENTT_PACKED_PAGE=128", "ENTT_SPARSE_PAGE=2048")
    add_packages("preloader", "nlohmann_json", "glm", "entt", "fmt")
    if is_plat("android") then
        set_runtimes("c++_shared")
        add_cxflags("-fPIC", "-O2", "-fexceptions")
        add_cxxflags("-fno-rtti")
        add_shflags("-Wl,-z,max-page-size=16384", "-Wl,-soname,libHUDium.so")
        add_links("android", "log", "EGL")
    end
    after_build(function (target)
        if target:is_plat("android") then
            os.vrunv("python3", {path.join(os.projectdir(), "scripts", "package.py"), target:targetfile(),
                path.join(target:targetdir(), "HUDium.mcmod")})
        end
    end)
