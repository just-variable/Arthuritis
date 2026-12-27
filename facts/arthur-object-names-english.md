# English names for Arthur's objects

Started 2026-12-27. The developers named most objects in French. The local Qwen model translates the names of gameplay objects (category 2) and groups (category 4).

- 1,848 different names in the 14 levels, without the sector prefix (`S03_`) and the counter at the end (`_012`).
- Glossary of 261 recurring words: `arthur-research/translation/glossary.tsv`. By Qwen, checked by Claude: 18 words corrected, 17 left open because they depend on the sentence.
- Result: `arthur-research/translation/names-en.tsv` (French, English, number of objects).
- Tool: `arthur-research/tools/translate_names.py`. It checks that no name is missing and that all numbers are kept. It does not check the meaning.
- The names in the game files are not changed.
- **Finished 2026-12-27.** Checked by Claude: flagged names and a random sample of 100, not every name. About 4 in 100 sampled names were wrong or half French; 113 names were then corrected by script. Expect some clumsy or wrong ones.

Useful abbreviations in the names:
- `mec_` = mechanism, `vie_` = living things, `MES` = mise en scène (staged scene). Inference.
- `Sel` = Sélénia (not "salt"), `Bet` / `Beta` = Bétamèche. Seen in names such as `BCha_Varappe_Sel` and `BCha_Varappe_Bet`.
- "Séide" (also Séïde, seide) = the enemy soldiers.

## Trigger names (started 2026-12-27)

- 10,771 names of triggers, trigger groups and trigger conditions. Names that differ only in numbers are translated once: 8,729 texts.
- Qwen was meant to do them, but its server went offline. A separate Claude conversation (Sonnet) translates them. Files: `arthur-research/translation/todo` and `done`. `translate_names.py take` checks them, `export` hands them to the editor.
- **Not started:** cutscenes and dialogues (1,009) and cameras (1,937). `translate_names.py more` gives the tasks to Qwen. It waits by itself when the model server is offline.
- Prefixes: `Dct_` = detector (class 12,160), `Dom_` = trigger group ("domaine", class 12,163).
