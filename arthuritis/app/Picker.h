#pragma once

namespace arthuritis {
	struct MapWindow;

	// Lists to choose the target and the command of an action in the Triggers window: with a search, categories and clear names.
	// They only show what actions of the game really use. Everything else is there after a click on "Show everything".
	void installPickers(MapWindow& map);
}
