# Triggers

**Confirmed**
- Arthur uses the XXL2 trigger system, not XXL1 events.
- Structure: `CKSrvTrigger` > root `CKTriggerDomain` > subdomains and triggers. Each `CKTrigger` has one condition tree and a list of actions.
- **Domain** for Arthur: a reference, `activeSector`, flags, subdomains, triggers (`CoreClasses/CKLogic.cpp:1267-1299`).
- **Trigger:** condition, actions, then one byte that must be 1 (`CoreClasses/CKLogic.cpp:1351-1402`).
- **Action:** target, u16 event id, u32 value type, then the value. Types: 0 byte, 1 integer, 2 float, 3 object reference.
- **Combiner:** Arthur stores its children as a list. XXL2 uses a chain (`CoreClasses/CKLogic.cpp:1920-1967`).
- **Comparator:** a left and a right `CKComparedData`.
- **Compared data:** an object property, a constant or an event. The type is in bits 2-3 of `cmpdatType` (`CoreClasses/CKLogic.cpp:1890-1918`).

**Window** (`EditorUI/IGTriggerEditor.cpp`)
- Can add triggers and conditions, clear a condition, and edit all action fields.
- Our version can also edit comparisons and fixed values, see [the test](test-condition-change-in-game.md). It cannot delete a trigger.
- Drag an event from another window onto a trigger to add it as a condition.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
