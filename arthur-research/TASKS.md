# Prompts for Qwen

**Setup:** Use OpenCode with a local model. Start a **new session for every class**.

## Main prompt

Replace `CAT` and `CLS`. Take the next class from `python arthur-research/tools/progress.py`.

```
Read arthur-research/QWEN-RULES.md and follow it exactly.

Your class is (CAT,CLS).

1. Run: python arthur-research/tools/classview.py CAT CLS --hex 3
2. Run: python arthur-research/tools/classview.py CAT CLS --users
3. Say in at most 5 lines what each part of the object seems to be.
4. Write arthur-research/layouts/CAT_CLS.txt
5. Run: python arthur-research/tools/layout.py arthur-research/layouts/CAT_CLS.txt --show 3
6. If it fails, fix the layout using the FAIL lines, and test again. At most 5 attempts.
7. Write facts/class-CAT-CLS.md using the template in the rules.
8. Finish with the RESULT line copied exactly, and a list of what is still unknown.

Do not guess what a number means. If the script output does not prove it, name the field by its offset, such as unk0 or unk4.
```

## Phase 0: test classes

Use the main prompt, and add this line: `Do not look in the editor source for this class.`

| Class | What it tests |
|---|---|
| (12,156) | Fixed size, numbers and references |
| (12,139) | A count followed by a list |
| (6,18) | Floats and single bytes, no references |

These classes are not on the to-do list, so check them with `layout.py` instead of `progress.py`. Send Claude the three layout files to compare with the known answers.

## Extra line for batch 2

```
The size varies. First compare two sizes with --size to find the count field, and explain how count and size are related, before writing the layout.
```

## Extra line for batches 3 to 5

```
Start from base/hook.txt (category 2) or base/group.txt (category 4). Decode from the start and put everything you cannot explain in a final "rest tail". Finding the references matters most. A partial layout is a good result.
```

For classes that show a name without "maybe", also add: `The editor knows the first fields. Find the class in GameClasses/ or CoreClasses/ and use its reflectMembers2 function.`

## First ten classes

Chosen because they are small, common, or used by many others.

| Order | Class | Objects | Size |
|---|---|---|---|
| 1 | (12,151) | 6,545 | 4 |
| 2 | (12,176) | 1,607 | 4 |
| 3 | (12,145) | 158 | 12 |
| 4 | (12,127) | 211 | 8 |
| 5 | (12,185) | 944 | 8 |
| 6 | (12,120) | 820 | 4 |
| 7 | (12,131) | 467 | 10 |
| 8 | (12,233) | 2,237 | 20 |
| 9 | (12,214) | 653 | 28 |
| 10 | (13,45) | 3,539 | 30 |

After these ten, ask Claude for a review before continuing. Mistakes in the method are cheaper to fix early.
