add_executable(Starfall WIN32 Main.cpp)
target_compile_features(Starfall PRIVATE cxx_std_20)
target_compile_options(Starfall PRIVATE /utf-8 /MP /EHsc)
target_compile_definitions(Starfall PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(Starfall PRIVATE MofuraRuntime MofuraRenderer MofuraImGui d3dcompiler windowscodecs)
set_target_properties(Starfall PROPERTIES RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_SOURCE_DIR}/..")
target_link_options(Starfall PRIVATE /DELAYLOAD:mfplat.dll /DELAYLOAD:mfreadwrite.dll)

add_executable(StarfallProfilerSmoke EXCLUDE_FROM_ALL ../Tools/ProfilerSmoke.cpp)
target_compile_features(StarfallProfilerSmoke PRIVATE cxx_std_20)
target_compile_options(StarfallProfilerSmoke PRIVATE /utf-8 /EHsc)
target_compile_definitions(StarfallProfilerSmoke PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(StarfallProfilerSmoke PRIVATE MofuraRuntime MofuraRenderer MofuraImGui shell32)
enable_testing()
add_test(NAME StarfallProfilerSmoke COMMAND StarfallProfilerSmoke)
set(STARFALL_SMOKE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../Saved/Validation/ProfilerSmoke")
file(MAKE_DIRECTORY "${STARFALL_SMOKE_DIR}")
set_tests_properties(StarfallProfilerSmoke PROPERTIES WORKING_DIRECTORY "${STARFALL_SMOKE_DIR}")

# Bake once per HLSL change, including for the standalone movie workers.
add_executable(StarfallShaderBake BakeShaders.cpp)
target_compile_features(StarfallShaderBake PRIVATE cxx_std_20)
target_compile_options(StarfallShaderBake PRIVATE /utf-8 /EHsc)
target_link_libraries(StarfallShaderBake PRIVATE d3dcompiler)
set(STARFALL_SHADER_FILE "${CMAKE_CURRENT_SOURCE_DIR}/../Content/Valley.hlsl")
set(STARFALL_SHADER_PACK "${CMAKE_CURRENT_BINARY_DIR}/CompiledShaders.cpp")
add_custom_command(OUTPUT "${STARFALL_SHADER_PACK}"
    COMMAND StarfallShaderBake "${STARFALL_SHADER_FILE}" "${STARFALL_SHADER_PACK}"
    DEPENDS StarfallShaderBake "${STARFALL_SHADER_FILE}"
    VERBATIM)
target_sources(Starfall PRIVATE "${STARFALL_SHADER_PACK}")
