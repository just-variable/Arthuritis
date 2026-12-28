# How Arthuritis collects the logic of a level

Found 2026-12-28 while building step 2.3. The code is `arthuritis/app/Logic.cpp`.

**Things and links.** Every object, group, rule, scene, sound, timer, detector and so on is a *thing*. A link means "this causes something in that":
- object to rule: the rule watches it (WHEN)
- rule to object: the rule does something with it (DO)

The steps inside a scene (class category 8) count as their scene.

**Who sends an event?** A rule does not say which object an event belongs to. It only points to the event, a (12,141) object. The sender holds a list of its events. Arthuritis looks in these places:
- the event lists of all decoded objects
- the event lists of movement paths (12,23), one for each point. In level 3 these are most events: "when the mosquito reaches beacon 1"
- the start and end events of scenes (12,37), and the events inside the steps of a scene
- the undecoded rest of objects: any 4 bytes that are the id of an event

**Checked in all levels:** 5777 of 6009 event conditions find their sender (96%). (Confirmed)

**Still open:** the other 4% are mostly start points (`..._Spwn_...`, "Start ou restart"), secret places (`Lieu mulmul ..`, "Lieu vide") and videos ("Fin de la Vidéo"). No object of the level itself has these names, so they are probably stored somewhere else. (Inference) To do in step 2.8.

**Speed:** the first time takes 10 to 31 ms, after that 1 to 20 ms. It is repeated once a second, so changes in the old windows show up in the map.

| Level | Things | Links |
|---|---|---|
| 1 | 682 | 987 |
| 2 | 2707 | 5219 |
| 3 | 2143 | 3652 |
| 6 | 2038 | 3607 |
| 14 | 371 | 259 |
