#pragma once

#include "EditorShell.h"
#include "MapWindow.h"

namespace arthuritis {
	struct Shell : EditorUI::EditorShell {
		const char* title() override { return "Arthuritis, based on XXL Editor by AdrienTD"; }
		void toolbar(EditorUI::EditorInterface& ui, const EditorUI::ToolbarTools& tools) override;
		void windows(EditorUI::EditorInterface& ui) override;

		MapWindow map;
	};
}
