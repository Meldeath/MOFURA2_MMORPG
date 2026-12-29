// Build-only utility. Link a copy of the shader source alongside the compiled
// programs so that editing Valley.hlsl still takes effect without a rebuild.
#include <windows.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>
#include <filesystem>

using Microsoft::WRL::ComPtr;
namespace fs = std::filesystem;

int wmain(int argc, wchar_t **argv) {
    if (argc != 3)
        return 1;
    const fs::path input(argv[1]), output(argv[2]);
    const fs::path temp(output.wstring() + L".tmp");
    std::ifstream src(input, std::ios::binary);
    std::string code{std::istreambuf_iterator<char>(src), {}};
    if (code.empty() || src.bad())
        return 1;
    std::ofstream out(temp, std::ios::binary | std::ios::trunc);
    if (!out)
        return 1;
    out << "#include <string_view>\nnamespace star::baked {\n";
    auto bytes = [&](std::string_view name, std::string_view data) {
        out << "alignas(4) static const unsigned char " << name << "[]={\n";
        int column = 0;
        for (unsigned char c : data) {
            out << unsigned(c) << ',';
            if (++column == 32) {
                column = 0;
                out << '\n';
            }
        }
        out << "};\n";
    };
    bytes("original", code);
    out << R"(template<size_t N> static std::string_view slice(const unsigned char (&data)[N]){
    return {reinterpret_cast<const char*>(data),N};
}
bool matches(std::string_view src){return src==slice(original);}
)";
    std::string lookup;
    for (const char *entry :
         {"sceneVS", "screen", "shadowVS", "rainVS", "mirrorVS", "world", "effect", "grovePS", "crownVS",
          "shelterVS", "crownDepth", "atmosphere", "mirrorPS", "mirrorAtmosphere", "finish"}) {
        const char *profile = std::string_view(entry).ends_with("VS") || std::string_view(entry) == "screen"
                                  ? "vs_5_1"
                                  : "ps_5_1";
        ComPtr<ID3DBlob> prog, error;
        HRESULT result = D3DCompile(code.data(), code.size(), "Content/Valley.hlsl", nullptr, nullptr, entry,
                                    profile, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &prog, &error);
        if (FAILED(result)) {
            if (error)
                std::cerr << static_cast<const char *>(error->GetBufferPointer());
            return 1;
        }
        bytes(entry, {static_cast<const char *>(prog->GetBufferPointer()), prog->GetBufferSize()});
        lookup += std::string("if(name==\"") + entry + "\" && type==\"" + profile + "\")return slice(" +
                  entry + ");\n";
    }
    out << "std::string_view find(std::string_view name,std::string_view type){\n"
        << lookup << "return {};\n}\n}\n";
    out.close();
    if (!out.good() ||
        !MoveFileExW(temp.c_str(), output.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return 1;
    return 0;
}
