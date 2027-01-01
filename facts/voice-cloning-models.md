# Local models for new voice lines

Looked up 2026-12-31 for a graphics card with 12 GB. **Nothing was installed or tried yet.** The goal: the voices of the game, with emotions and sounds such as sighing and gulping.

| Model | Emotions and sounds | Memory | Licence | Fits? |
|---|---|---|---|---|
| [Fish Audio S2 Pro](https://huggingface.co/fishaudio/s2-pro) | free words in brackets, anywhere in the text: `[sigh]`, `[inhale]`, `[panting]`, `[whisper]` | full about 24 GB. [Q8 version](https://github.com/khimaros/s2.cpp): 5.6 GB file, for cards with 8 GB or more | free for hobby use, not commercial | yes, only the small versions. That program is at an early stage |
| [VoxCPM2](https://huggingface.co/openbmb/VoxCPM2) | describe the style in brackets before the text. No list of sounds | about 8 GB | Apache 2.0 | yes. **Can be trained on a voice** with 5 to 10 minutes of sound |
| [IndexTTS 2.5](https://huggingface.co/indexteam/indextts-2.5) | 8 emotions as sliders, or copied from another recording | about 6 GB | bilibili licence, ask for commercial use | yes. No sounds |
| [Chatterbox Turbo](https://huggingface.co/ResembleAI/chatterbox-turbo) | `[laugh]`, `[sigh]`, `[gasp]`, `[cough]`. English only | about 2.3 GB | MIT | yes, the easiest |
| [Higgs Audio v3](https://huggingface.co/bosonai/higgs-audio-v3-tts-4b) | 21 emotions, `sigh`, `crying`, `laughter`, `sniff` | not stated, files about 8 GB | research and hobby. **Forbids cloning a voice without consent** | not for this |

- **No model lists "gulp" as a sound.** Fish accepts any words, so `[gulp]` can be tried.
- **Voice conversion** (RVC, Seed-VC) turns a recording of yourself into the voice of a character. The performance stays yours, so this is the surest way to get a gulp.
- [TTS Audio Suite](https://github.com/diodiogod/TTS-Audio-Suite) for ComfyUI has all of these except Turbo by name in its table, and runs on Windows.
- The clean lines for cloning come from the window [Voice lines](voice-lines.md), as WAV.
- The voices belong to real actors. Before publishing new lines with them, they or the owner of the game should agree.

## Downloads

Links tested 2026-12-31.

- **ComfyUI** for Windows and NVIDIA, 2 GB: [v0.50.0](https://github.com/Comfy-Org/ComfyUI/releases/download/v0.50.0/ComfyUI_windows_portable_nvidia.7z)
- **TTS Audio Suite**: [v6.0.0](https://github.com/diodiogod/TTS-Audio-Suite/archive/refs/tags/v6.0.0.zip). It downloads models by itself on first use.
- **Fish Audio S2 Pro Q8**, 6.3 GB, the version for the Audio.cpp part of the suite: [file](https://huggingface.co/audio-cpp/audio.cpp-gguf/resolve/main/Fish-Audio-S2-Pro-GGUF/fish-audio-s2-pro-q8_0.gguf?download=true). The Q8 file of `rodrigomt/s2-pro-gguf` is for another program (s2.cpp), which has to be built first.
- **VoxCPM2**, 5 GB: [all files](https://huggingface.co/openbmb/VoxCPM2/tree/main), they go into `ComfyUI/models/TTS/audio.cpp/models/VoxCPM2` (corrected 2027-01-01). All steps: [setup](voice-cloning-setup.md).
- In the Audio.cpp part, sounds need a backslash: `\[sigh]`. Otherwise the suite takes the word for the name of a character.
