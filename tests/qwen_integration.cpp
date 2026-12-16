// Only run explicitly. Downloads the pinned model into a fresh temporary directory.
#include "local_ai.hpp"
#include <iostream>

int main() {
    using namespace pr;
    fs::path dir;
    try {
        std::atomic_bool cancel{false};
        std::atomic_uint64_t progress{0};
        dir = fs::temp_directory_path() / ("pr-integration-" + std::to_string(GetCurrentProcessId()));
        if (!fs::create_directory(dir)) return 2;
        const auto path = dir / "qwen-test.gguf";
        std::cout << "Downloading pinned Qwen GGUF on the test runner" << std::endl;
        installModel(cancel, progress, path);
        std::cout << "Verified bytes " << progress.load() << std::endl;
        const std::string prompt = "青い立方体の小さなスツール";
        auto result = generateLocal(prompt, cancel, path, dir, 421);
        if (result.source != "qwen-local" || result.prompt != prompt ||
            result.parts.empty() || result.parts.size() > 8)
            throw std::runtime_error("Invalid response");
        Editor editor;
        editor.newRoom("Qwen QA", 2);
        if (!findSpace(editor.room(), result)) throw std::runtime_error("No valid placement");
        auto error = editor.commit(result);
        if (!error.empty()) throw std::runtime_error(error);
        auto saved = fromJson(Parser(dump(toJson(editor.project))).parse());
        if (saved.rooms.back().items.front().prompt != prompt) throw std::runtime_error("Prompt lost");
        std::cout << "Qwen CPU -> validated " << result.parts.size()
                  << " part(s) -> placed -> reloaded" << std::endl;
        fs::remove_all(dir);
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << std::endl;
        std::error_code ec;
        if (!dir.empty()) fs::remove_all(dir,ec);
        return 1;
    }
}
