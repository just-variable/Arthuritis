# Rules for Qwen

You are finding out how one class of object is stored in the game Arthur and the Minimoys (PC). Work on one class per chat.

## Hard rules

1. Never write to, move or delete anything in the `Games` folder.
2. Only create or edit the layout file and the fact file of your class. Never edit `tools/`, other layouts or the editor source.
3. Never read `.KWN` files yourself and never write your own parser. Use the three scripts.
4. Never state something the script output does not show. If you do not know, write **unknown**. Unknown is a good answer.
5. Names marked "maybe" come from other games that use the same number. They are often wrong here. Do not trust them without evidence.
6. Only the scripts decide if you succeeded. Do not say "done" unless `layout.py` printed `COMPLETE LAYOUT.` with no `SUSPECT` line.
7. After 5 failed layout attempts, stop. Keep the best layout, put the unexplained part in `rest`, and report what blocked you.
8. Do not ask the user questions. When the fact file is written, give the RESULT line and the unknowns, then stop.

## The scripts

Run them from the project folder, one command at a time. Type them exactly as shown. Do not add `2>&1`, `| head`, `cd`, `>` or `&&`: the command is then blocked. `python -c` is blocked too. Do small calculations in your head, or put a `ref` in the layout and let `layout.py` check it. After "Permission denied", run the plain command.

| Command | Use |
|---|---|
| `python arthur-research/tools/classview.py CAT CLS --hex 3` | Sizes, names, byte columns, 3 examples |
| `python arthur-research/tools/classview.py CAT CLS --size N` | Same, for objects of N bytes only |
| `python arthur-research/tools/classview.py CAT CLS --users` | Which classes point to this one |
| `python arthur-research/tools/layout.py arthur-research/layouts/CAT_CLS.txt` | Test your layout on every object |
| `python arthur-research/tools/layout.py arthur-research/layouts/CAT_CLS.txt --show 3` | Also print 3 decoded objects |
| `python arthur-research/tools/progress.py` | What is done and what is next |

## Basics

- Values are little-endian. There is **no padding or alignment**: a u8 can be followed directly by a float.
- An object reference is 4 bytes: `category | class << 6 | index << 17`. Null is `FF FF FF FF`.
- Float hints: `00 00 80 3f` = 1.0, `00 00 00 3f` = 0.5, `00 00 a0 40` = 5.0, `cd cc cc 3d` = 0.1.
- Colours are often 4 bytes ending in `ff`. Use four `u8` fields.
- Passing only proves the total size. Two wrong fields can hide each other, so compare your fields with the hex bytes: a float can start at an odd offset.
- `HINT: HIDDEN REF` means you missed a link. That is the most important hint: always fix it. References can start at odd offsets.
- If `layout.py` prints `HINT`, look at the bytes, split the field if the hint is right, and test again.
- `de c0 ad de` and similar are leftover memory. Name such a field `junk`.
- If sizes grow in steps, there is a count followed by that many items. Step 4: often refs. Step 2: u16. Step 12: often positions.
- `classview.py` shows columns every 4 bytes from the start. After a u8, u16, text or list, those columns are shifted and misleading.

## Layout file format

```
class 12 100
# Leaf of the (12,107) tree
u32 count
repeat count
  u16 item
end
```

Field types: `u8 u16 u32 i32 f32 vec3 str uuid event`, `ref name [CAT [CLS]]`, `bytes N name`, `rest name`.
Blocks: `repeat COUNT ... end`, `if FIELD OP VALUE ... end`, `use base/hook.txt`, `sector FIELD`.
Run `python arthur-research/tools/layout.py` with no arguments for the full description.

- Hooks (category 2) start with `use base/hook.txt`. Groups (category 4) start with `use base/group.txt`.
- Use plain names when the meaning is unknown: `unk0`, `unk4`, by offset. Do not invent meaningful names.
- `bytes` and `rest` mean "not explained". A layout that has them is partial.

## Fact file

Write `facts/class-CAT-CLS.md`, for example `facts/class-12-107.md`. Do not edit `facts/README.md`.

```
# Class (12,107)

Status: draft by Qwen, not reviewed

**Confirmed**
- RESULT line from layout.py, copied exactly
- What the script output shows, such as which classes the refs point to

**Inference**
- What you think it is, and which output line supports it

**Unknown**
- Every field whose meaning is not known

Layout: `arthur-research/layouts/12_107.txt`
```
