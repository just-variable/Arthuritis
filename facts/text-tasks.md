# Text tasks for a local model, as TSV

**Decided 2026-12-29 by the user:** translations and short names no longer go to Qwen. A script writes them to a TSV file, and the user gives it to a local Muse Glimmer model, which is much faster.

1. `python arthuritis/tools/text_tasks.py export` writes `names.tsv` and `names-prompt.txt` to `arthuritis/data/tasks`.
2. The user gives both to the model. It answers with one line for each name: the id, a tab, the short name.
3. `python arthuritis/tools/text_tasks.py import FILE` checks every answer and takes the good ones. What is left is exported again.

- **Checked by the import:** at most 30 characters, all numbers still there, no important word lost.
- Lines with other text, a header or repeated columns do no harm. The order does not matter, because every name has a fixed id.
- Tested on a copy with made-up answers: good ones are taken, answers that are empty, too long or have a wrong id are not, and other names stay unchanged. **Not tried yet** with real answers of the model.
- Left on 2026-12-29: 824 names, 350 that have no short name yet and 474 that lost an important word.
