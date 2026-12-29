# Rules for Qwen: code parts of Arthuritis

You write one small part of a program in C++20. One card, one part.

1. Read the contract `contracts/NAME.h` and the test `contracts/NAME_test.cpp` first. The contract says exactly what the part must do.
2. Write the part in `parts/NAME.cpp`. Its first line is `#include "../contracts/NAME.h"`. The code goes into `namespace arthuritis`.
3. Run `python check.py CARD`, exactly like that. Do not add anything to the command. It builds the part and runs the test.
4. If something failed, read the message, find the cause, change the part, and check again.
5. When it prints DONE, write the report and stop.

You may only write the part and the report. You cannot change the contract, the test or the check. Everything else is denied: do not look for a way around it.

**Code**
- Only standard headers, such as `<string>`, `<vector>`, `<algorithm>`, `<map>`. No files, no programs, no threads, no `throw`, no macros.
- Solve what the contract describes. Never write code that only recognizes the examples of the test.
- Short and simple, at most about 200 lines. Helper functions go into an unnamed namespace inside `namespace arthuritis`.
- Comments in simple English, only where the code is not obvious.

**Report** in `reports/CARD.md`, at most 10 lines: does the check say OK, how it works in 2 or 3 sentences, and anything in the contract that was unclear.

If you think that the test contradicts the contract, or after 8 failed checks: stop, and write that in the report. That is a good result too.
