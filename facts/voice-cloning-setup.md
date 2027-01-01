# Setting up the voice cloning in ComfyUI

Worked out 2027-01-01 from the files of TTS Audio Suite 6.0.0 and ComfyUI 0.50.0. The folders and the settings file were tested with the suite's own code. **It works for the user since 2027-01-01**, with Fish. Which model and why: [models](voice-cloning-models.md).

## Where things go

`BASE` is `C:\ComfyUI\ComfyUI_windows_portable\ComfyUI`.

| What | Where |
|---|---|
| ComfyUI, the 7z file | unpacked into `C:\ComfyUI` |
| TTS Audio Suite, the zip | unpacked into `BASE\custom_nodes` |
| Fish Audio S2 Pro Q8, one file | `BASE\models\TTS\audio.cpp\models\Fish-Audio-S2-Pro-GGUF` |
| VoxCPM2, original files | `BASE\models\TTS\audio.cpp\models\VoxCPM2` |
| Voices to clone | `BASE\models\voices`: `selenia.wav` and `selenia.reference.txt` with the exact words |

- **Fish needs no small files**, they are inside the big one.
- **VoxCPM2** needs `model.safetensors` (4.6 GB), `config.json`, `tokenizer.json` and `tokenizer_config.json` here. The `audiovae.pth` and the others are only on the list of the original program, but do no harm.
- **Open question, found 2027-01-01:** the description of the original VoxCPM2 in the suite also names `audiovae.safetensors`, but the official page only has `audiovae.pth`. So the original files may not run in Audio.cpp. The safer choice is the version in one file, 3 GB: package `voxcpm2_q8_0`, file `voxcpm2-q8_0.gguf` in the folder `VoxCPM2-GGUF`. It needs no other files.

## The Audio.cpp program

Both models run in a separate program, Audio.cpp, about 860 MB. The suite only installs it if asked. The button "Setup" does that through ComfyUI Manager, which the portable ComfyUI does not have switched on. Without it: write `{"install_runtime": true, "runtime_backend": "cuda"}` into `BASE\user\__tts_audio_suite\audio_cpp\settings.json` before running `install.py`. The file must not start with a BOM, so write it as ASCII from PowerShell.

**The install command from the README does not work in the portable ComfyUI** once Audio.cpp is wanted. ComfyUI has a folder `utils` too, and its Python finds that one first: "No module named 'utils.audio_cpp'". Tested with the Python of ComfyUI. This works, because it puts the folder of the suite first. Run it inside `BASE\custom_nodes\TTS-Audio-Suite-6.0.0`:

```
..\..\..\python_embeded\python.exe -c "import sys,runpy; sys.path.insert(0,'.'); runpy.run_path('install.py',run_name='__main__')"
```

## In ComfyUI

- The example workflow "Audio.cpp Integration" has everything. In the node "Audio.cpp Multi-TTS Engine" choose the family `fish_audio` and the package `fish_audio_s2_pro_q8_0`, or `voxcpm2` and `voxcpm2_safetensors`.
- Fish needs the recording **and** its exact text. The node "Character Voices" takes it from the `.reference.txt` by itself.
- **A longer sample:** export with "One file" in the window "Voice lines". Tried with Selenia, 1 to 8 lines joined, 8 to 48 seconds: Fish accepted all of them, and her pitch was right each time (258 to 309 Hz, her own 283). Pitch alone does not show if a longer sample sounds more like her.
- Sounds: `\[sigh]`, with the backslash. Without it the suite looks for a character called "sigh".
