# Windows x64 CPU runtime

The packaged game includes llama-completion.exe, CPU libraries, and notices from the official [llama.cpp b12977 release](https://github.com/ggml-org/llama.cpp/releases/tag/b12977) (v1.1.1, commit 1579b02545274244eb159d204218d8dfab37baf0). The packaging script verifies the Windows CPU zip before extraction. The application launches this helper only for local Qwen generation. No server or cloud inference is needed.

For a source build, run tools/Stage-QwenRuntime.ps1 -Package ./out in PowerShell 7 after installing the CMake target. Extract the complete distribution into a clean directory. Keep runtime and assets next to PromptRoomDX12.exe. Do not mix DLLs from older releases.

The [official Qwen model](https://huggingface.co/Qwen/Qwen2.5-0.5B-Instruct-GGUF) is an optional in-game download, separate from the runtime. The downloader checks SHA-256. Model files and private prompt data are not part of the package.
