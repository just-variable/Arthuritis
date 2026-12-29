# Scene graph window: search and copying names

Added 2026-12-28 at the user's request.

**Search**
- Box above the tree. It searches all sectors, by name or type. Every word must match.
- For Arthur, English words also find the French ones, as in the [Hooks and Triggers windows](editor-easier-windows.md): "door" also finds "porte". In level 2 it finds 78 objects.
- The results are a flat list with the sector in front. Clicking one selects it.
- "Clear search" returns to the tree, which opens and scrolls to the selected object. The same happens after selecting an object in the 3D view.

**Copying a name**
- On the right, next to the button "Copy name", the full name can be highlighted with the mouse and copied with Ctrl+C. It cannot be changed there. The field "Name" below still changes it.
- In the tree and in the results: Ctrl+C copies the selected name, and right click offers "Copy name" and "Copy type".
- To drag the object into another field, use the line with the type above the name.

**Where:** `EditorUI/IGSceneNodeEditor.cpp`. Matches are remembered for a second, because comparing all names in every picture halved the speed.

**Checked** with simulated mouse and keyboard in levels 2 and 6: searching, selecting, all ways of copying, and that typing does not move the camera. The menu, clearing and jumping in the tree were checked in level 2. All 14 levels still draw.
