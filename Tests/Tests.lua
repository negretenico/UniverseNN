project "Tests"
  language "C++"
  cppdialect "C++23"
  kind "SharedLib"
  targetdir "Bin/%{cfg.buildcfg}"
  objdir "Intermediate/%{cfg.buildcfg}"
  links { "Library", "Engine" }

  filter "configurations:Debug"
    defines { "DEBUG" }
    runtime "Debug"
    symbols "On"

  filter "configurations:Release"
    defines { "RELEASE" }
    runtime "Release"
    optimize "On"