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

## Trigger names (finished 2026-12-27)

- Triggers, trigger groups and trigger conditions: 9,752 names have an English version. The rest are codes or read the same in English.
- Names that differ only in numbers were translated once: 8,729 texts, by a separate Claude conversation (Sonnet). `translate_names.py take` checked them and put the numbers back.
- Checked: number of `#` in every text, and two samples of about 100. In the random one about 2 of 90 were slightly off. Not every name was read.
- **Not started:** cutscenes and dialogues (1,009) and cameras (1,937). `translate_names.py more` gives the tasks to the local model.

Abbreviations. **Inference** from longer names next to the short ones:

| Short | Meaning |
|---|---|
| `Dct_` / `Dom_`, `DOM`, `SDom` | detector (12,160) / trigger group, subgroup (12,163) |
| `SQ` | squad |
| `ATT`, `DEG`, `DEP`, `DSP`, `REC`, `SP` | attack, clear out, overtake, despawn, reload, spawn |
| `BCha`, `BCam`, `SCam` | chained beacon, camera beacon, camera sector |
| `MES` | staged scene (mise en scene) |
| `FZ` | fight zone |
| `Enm`, `Cata` | enemy, catapult |
| `PPE` | probably the block that is pushed and stacked (pousser, empiler) |

**Unknown:** `GT`, `PE`, `PO`, `ZF`.
