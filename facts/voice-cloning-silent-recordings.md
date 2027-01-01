# Cloned voice sounds like a stranger

Found 2027-01-01, with TTS Audio Suite 6.0.0 in ComfyUI. The user's first line came out in an unknown male voice, although the right recording was chosen.

**Cause:** the recordings of the game go up to full loudness, the lowest value is -32768. The suite divides by 32767 when loading, so the result is a tiny bit over 1.0. A second check takes everything over 1.0 for sound that was not converted yet, and divides by 32767 again. The model gets silence and makes up a voice. There is no error message, and the log looks right.

**Fix:** since 2027-01-01 Arthuritis exports voice lines a little quieter: the loudest place is at 90%, or 80% for MP3. Older exports must be exported again.

**Measured with Selenia, pitch of the voice:**

| | Hz |
|---|---|
| Her recording | 356 |
| Result with the old file | 159 |
| Result with the new file, in ComfyUI | 380 and 387 |
| Result without any recording | 181 to 214 |

- The setting `task` of the Audio.cpp node can stay on `auto`. `clon` gives the same sound.
- Other programs' recordings at full loudness would have the same problem.
- The code: `_patched_torchaudio_load` in `pytorch_patches.py`, then `safe_load_audio` in `utils/audio/processing.py`.
