# Optional Qwen runtime

The game works in Demo mode with no model, runtime, server, or network.
For local Qwen, obtain a trusted official Windows x64 CPU build of llama.cpp from:
https://github.com/ggml-org/llama.cpp/releases

Check its vendor, release page and integrity before use. Extract the runtime executable llama-cli.exe and its required DLLs into this runtime folder. Do not add untrusted DLLs. No runtime is automatically downloaded or executed during application start.

The game invokes llama-cli as a direct child process only after selecting Qwen and generating. It requires CLI support for --offline, --single-turn, --simple-io, --grammar-file, --no-display-prompt, --log-disable, --no-show-timings, -m, -f, -n, -c, -t, -ngl and --temp. CLI versions are not yet tested/pinned. If the version is incompatible, Qwen mode reports an error and preserves the current room; Demo remains available. The external runtime is not yet bundled. Its license applies separately.

Use the game's Qwen model installation button to download the fixed official GGUF (about 491 MB) over HTTPS; SHA-256 is verified before installation and before every local inference. The model's license is Apache-2.0; see its model card:
https://huggingface.co/Qwen/Qwen2.5-0.5B-Instruct-GGUF
