#pragma once

#include <functional>

namespace EditorUI {
	struct EditorInterface;

	// Building blocks of the toolbar
	struct ToolbarTools {
		std::function<void(const char* title, bool* show, int icon, const char* description)> button;
		std::function<void(const char* title)> groupStart;
		std::function<void()> groupEnd, separator;
	};

	// Another program around the same editor, such as Arthuritis: it brings its own toolbar and windows.
	// Without a shell, the editor is the classic XXL Editor.
	struct EditorShell {
		virtual ~EditorShell() = default;
		virtual const char* title() = 0;
		virtual void toolbar(EditorInterface& ui, const ToolbarTools& tools) = 0;
		virtual void windows(EditorInterface& ui) = 0;
	};
}
