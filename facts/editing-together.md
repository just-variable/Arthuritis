# Editing a level together (window "Together")

Built on 2026-12-30, asked for by the user. The plan and the first thoughts are in [idea-multiplayer-editing.md](idea-multiplayer-editing.md).

**Confirmed by the user on 2026-12-30: joining from a second PC works.**

## How to use it

1. Both PCs need the same version of Arthuritis and the same `GAME.KWN`.
2. The one with the level opens it, then **Together > Host**. The window shows a code and an address. Windows may ask if Arthuritis may use the network: allow it for private networks.
3. The other one saves their own level, types address and code, and clicks **Join**. The level of the host opens.
4. You see each other as a head with name and distance. **Go there** flies to the other one.
5. A selected thing is locked for the others and has rings around it. Click somewhere else to let it go.
6. Only the host saves the level.

## "The two games are not the same (GAME.KWN)"

Asked by the user on 2026-12-30. Read from the code.

- There are two such files: the **original** in the game folder (726,582 bytes) and the **changed** one in the output folder of the project (732,872 bytes on the host PC), which knows the test level.
- At its start the editor takes the one in the **output folder**. Only if there is none, it takes the one in the game folder (`main.cpp`).
- So the host sends the one from the output folder, and the other PC puts it into **its output folder**, not over the original. Then restart Arthuritis: the file is only read at the start.
- **The guest does not need level 11.** Tested: a guest with only the `GAME.KWN` of the host in its output folder joined, and got the level from the host. With the original file it was refused.
- The Together window now shows which game file is used, and the message tells the number of shared objects on both PCs (1022 with the test level, 996 in the original).
- Only the list of shared objects is compared, not every byte (`gameSum` in `Together.cpp`).

## Good to know

- Works in the home network. Over the internet it needs a private network program (VPN) or an open port, TCP 27960. The connection is **not encrypted**, so do not simply open the port.
- If both change the same at the same moment, the first one wins. The other change is taken back with a message.
- A change is sent when the mouse button is let go, usually within a second. The editor then stops for about 0.1 seconds (test level).
- Not shared: own names, favourites, windows, shown sectors.
- After leaving, the guest still sees the level of the host. Saving then asks first, because it would replace the own level.

## How it works

- `LevelSync` gives every object a number (uid) that is the same on both sides, and remembers its bytes. It compares, and sends what is new, changed or gone. So all windows work, also the old ones.
- `Together` is the network part. The host decides the order. After every change, both compare a checksum of the whole level. If it differs, the guest is told to join again.
- Copying an object drops its triggers on purpose (for new things). `EventNodeX2::copyDatas` switches that off while a change is received.
- Links that are bound after loading (`KPostponedRef`) are bound at once while a change is received. Before this fix, a changed trigger group mixed up the targets of its triggers.

## Tests

- Receiving every object again: all 12 levels and the test level save exactly the same files.
- Two editors in one test program, over the network inside this PC: 8 runs with about 70 random actions on both sides at once. Always the same level in the end.
- **Not tested:** two real PCs, the question of the Windows firewall, more than one guest.
- Undoing or receiving can put two entries of the list of names in another order. The names still belong to the same objects.
