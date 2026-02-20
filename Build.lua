workspace "UniverseNN"
   architecture "x64"
   configurations { "Debug", "Release" }
   location "Build"

   include "Library/Library.lua"
   include "Engine/Engine.lua"
   include "Tests/Tests.lua"
