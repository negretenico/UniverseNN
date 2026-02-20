project "Engine"
  language "C++"
  cppdialect "C++23"
  kind "ConsoleApp"
  targetdir "Bin/%{cfg.buildcfg}"
  objdir "Intermediate/%{cfg.buildcfg}"
  links { "Library" }

  filter "configurations:Debug"
    defines { "DEBUG" }
    runtime "Debug"
    symbols "On"

  filter "configurations:Release"
    defines { "RELEASE" }
    runtime "Release"
    optimize "On"