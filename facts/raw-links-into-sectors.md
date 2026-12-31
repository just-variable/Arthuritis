# Raw links from the common file into sectors

Found on 2026-12-30 while adding enemies. Checked in all 13 levels with the layouts and with a byte search: both find exactly the same places.

- Numbers of objects in a sector file start **after** the ones of the same type in the common (level) file. One more node in the common file shifts the numbers of that type in **every** sector.
- The editor corrects its own links. Links in types that are still raw bytes stayed wrong.
- Four types exist in both places and are used by raw links into sectors: nodes (11,3) and (11,9), and animation players (13,45), (13,53). Only things (category 2) have such links, for example save points (2,24), (2,26), the cage (2,28), (2,35), (2,36), (2,55), the locked gate (2,56), (2,65), (2,69).
- An enemy brings a life gauge (11,3), a node (11,9) and players (13,45), (13,53) in the common file. Without a correction, save points and cages would have pointed to the wrong nodes.
- **Since then:** the editor remembers the numbers of loading (`rawLinkBase`), corrects the raw links while saving (`moveRawLinks`), and puts them back in memory. When two people edit together, the guest takes over the base of the host.

## Dust effects too (found later on 2026-12-30)

- A fifth type: particle effects (11,19). A locked gate brings four of them into the common file.
- Raw links to them are in things (category 2), in groups (4,9), in particle sequences (6,50), and in the scene part (8,12), which has a class but keeps its links as numbers. Found in all levels, for example 155 in (6,50) of level 3.
- `moveRawLinks` corrects all of these now. Checked with a gate: 237 of 237 right.
