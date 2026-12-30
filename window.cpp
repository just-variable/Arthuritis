#include "window.h"
#include <SDL2/SDL.h>
#include "imgui/imgui.h"
#include "imguiimpl.h"
#include <SDL2/SDL_syswm.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <commdlg.h>
#endif

Window::Window()
{
	_sw = SDL_CreateWindow("XXL Editor", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, _width=1280, _height=720, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
}

static int igMouseIndex(int sdl) {
	switch (sdl) {
	case SDL_BUTTON_LEFT: return 0;
	case SDL_BUTTON_RIGHT: return 1;
	case SDL_BUTTON_MIDDLE: return 2;
	case SDL_BUTTON_X1: return 3;
	case SDL_BUTTON_X2: return 4;
	}
	return -1;
}

static ImGuiKey SdlToImGuiKey(SDL_Keycode code)
{
	switch (code) {
		case SDLK_TAB: return ImGuiKey_Tab;
		case SDLK_LEFT: return ImGuiKey_LeftArrow;
		case SDLK_RIGHT: return ImGuiKey_RightArrow;
		case SDLK_UP: return ImGuiKey_UpArrow;
		case SDLK_DOWN: return ImGuiKey_DownArrow;
		case SDLK_PAGEUP: return ImGuiKey_PageUp;
		case SDLK_PAGEDOWN: return ImGuiKey_PageDown;
		case SDLK_HOME: return ImGuiKey_Home;
		case SDLK_END: return ImGuiKey_End;
		case SDLK_DELETE: return ImGuiKey_Delete;
		case SDLK_BACKSPACE: return ImGuiKey_Backspace;
		case SDLK_SPACE: return ImGuiKey_Space;
		case SDLK_RETURN: return ImGuiKey_Enter;
		case SDLK_ESCAPE: return ImGuiKey_Escape;
		case SDLK_a: return ImGuiKey_A;
		case SDLK_f: return ImGuiKey_F;
		case SDLK_c: return ImGuiKey_C;
		case SDLK_v: return ImGuiKey_V;
		case SDLK_x: return ImGuiKey_X;
		case SDLK_y: return ImGuiKey_Y;
		case SDLK_z: return ImGuiKey_Z;
	}
	return ImGuiKey_None;
}

static void HandleImGui(const SDL_Event &event)
{
	ImGuiIO &igio = ImGui::GetIO();
	switch (event.type) {
	case SDL_MOUSEMOTION:
		igio.MousePos = ImVec2((float)event.motion.x, (float)event.motion.y);
		break;
	case SDL_WINDOWEVENT:
		if (!ImGuiImpl_OutsideWindowsEnabled())
			break;
		if (event.window.event == SDL_WINDOWEVENT_LEAVE && !ImGui::IsAnyMouseDown())
			igio.MousePos = ImVec2(-FLT_MAX, -FLT_MAX);
		if (ImGuiViewport* viewport = ImGui::FindViewportByPlatformHandle(SDL_GetWindowFromID(event.window.windowID)); viewport && viewport != ImGui::GetMainViewport()) {
			if (event.window.event == SDL_WINDOWEVENT_CLOSE) viewport->PlatformRequestClose = true;
			if (event.window.event == SDL_WINDOWEVENT_MOVED) viewport->PlatformRequestMove = true;
			if (event.window.event == SDL_WINDOWEVENT_RESIZED) viewport->PlatformRequestResize = true;
		}
		break;
	case SDL_MOUSEBUTTONDOWN: {
		int x = igMouseIndex(event.button.button);
		if (x != -1)
			igio.MouseDown[x] = true;
		break;
	}
	case SDL_MOUSEBUTTONUP: {
		int x = igMouseIndex(event.button.button);
		if (x != -1)
			igio.MouseDown[x] = false;
		break;
	}
	case SDL_MOUSEWHEEL:
		igio.MouseWheel += event.wheel.y;
		break;
	case SDL_KEYDOWN:
	case SDL_KEYUP: {
		auto kmod = event.key.keysym.mod;
		igio.AddKeyEvent(ImGuiKey_ModCtrl, kmod & KMOD_CTRL);
		igio.AddKeyEvent(ImGuiKey_ModShift, kmod & KMOD_SHIFT);
		igio.AddKeyEvent(ImGuiKey_ModAlt, kmod & KMOD_ALT);
		igio.AddKeyEvent(SdlToImGuiKey(event.key.keysym.sym), event.type == SDL_KEYDOWN);
		break;
	}
	case SDL_TEXTINPUT:
		igio.AddInputCharactersUTF8(event.text.text);
		break;
	}
}

void * Window::getNativeWindow()
{
	SDL_SysWMinfo syswm;
	SDL_VERSION(&syswm.version);
	SDL_GetWindowWMInfo(getSDLWindow(), &syswm);
	HWND hWindow = syswm.info.win.window;
	return (void*)hWindow;
}

void Window::setMouseLook(bool enable)
{
	if (_mouseLook == enable) return;
	_mouseLook = enable;
	SDL_SetRelativeMouseMode(enable ? SDL_TRUE : SDL_FALSE);
	for (bool& b : _mouseDown)
		b = false;
	_mouseDeltaX = _mouseDeltaY = 0;
	if (ImGui::GetCurrentContext()) {
		ImGuiIO& io = ImGui::GetIO();
		for (bool& b : io.MouseDown)
			b = false;
		if (enable) {
			// The windows must not react to the hidden mouse, nor keep the keyboard
			io.MousePos = ImVec2(-FLT_MAX, -FLT_MAX);
			ImGui::SetWindowFocus(nullptr);
		}
	}
	if (!enable) {
		_mouseX = _width / 2;
		_mouseY = _height / 2;
		SDL_WarpMouseInWindow(_sw, _mouseX, _mouseY);
	}
}

static bool isMouseEvent(const SDL_Event& event)
{
	return event.type == SDL_MOUSEMOTION || event.type == SDL_MOUSEBUTTONDOWN || event.type == SDL_MOUSEBUTTONUP || event.type == SDL_MOUSEWHEEL;
}

void Window::handle()
{
	SDL_Event event;
	bool imguion = ImGui::GetCurrentContext() != nullptr;
	for (int i = 0; i < SDL_NUM_SCANCODES; i++)
		_keyPressed[i] = false;
	_mouseWheel = 0;
	_mouseDeltaX = _mouseDeltaY = 0;
	_middleClicked = false;
	for (bool &b : _mousePressed)
		b = false;

	bool igWantsMouse = false, igWantsKeyboard = false;
	if (imguion && !_mouseLook) {
		ImGuiIO &io = ImGui::GetIO();
		igWantsMouse = io.WantCaptureMouse;
		igWantsKeyboard = io.WantCaptureKeyboard;
	}

	SDL_Keymod kmod = SDL_GetModState();
	_ctrlPressed = kmod & KMOD_CTRL;
	_shiftPressed = kmod & KMOD_SHIFT;
	_altPressed = kmod & KMOD_ALT;

	const Uint32 mainID = SDL_GetWindowID(_sw);
	while (SDL_PollEvent(&event)) {
		// Events of the ImGui windows outside of the main window. Mouse positions are made relative to the main window
		bool outside = false;
		if (isMouseEvent(event) || event.type == SDL_WINDOWEVENT) {
			// All these events have the window ID at the same place
			SDL_Window* other = (event.window.windowID != mainID) ? SDL_GetWindowFromID(event.window.windowID) : nullptr;
			outside = other != nullptr;
			if (outside && event.type == SDL_MOUSEMOTION) {
				int x, y, mainX, mainY;
				SDL_GetWindowPosition(other, &x, &y);
				SDL_GetWindowPosition(_sw, &mainX, &mainY);
				event.motion.x += x - mainX;
				event.motion.y += y - mainY;
			}
			if (ImGuiImpl_OutsideWindowsEnabled() && !_mouseLook && (event.type == SDL_MOUSEBUTTONDOWN || event.type == SDL_MOUSEBUTTONUP))
				SDL_CaptureMouse(SDL_GetGlobalMouseState(nullptr, nullptr) ? SDL_TRUE : SDL_FALSE);
		}
		if (imguion && !(_mouseLook && isMouseEvent(event)))
			HandleImGui(event);
		switch (event.type) {
		case SDL_QUIT:
			_quit = true;
			break;
		case SDL_KEYDOWN:
			if (igWantsKeyboard) break;
			_keyDown[event.key.keysym.scancode] = true;
			if (!event.key.repeat)
				_keyPressed[event.key.keysym.scancode] = true;
			break;
		case SDL_KEYUP:
			_keyDown[event.key.keysym.scancode] = false;
			break;
		case SDL_WINDOWEVENT:
			if (outside) {
				if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST)
					for (bool& b : _keyDown)
						b = false;
				break;
			}
			switch (event.window.event) {
			case SDL_WINDOWEVENT_SIZE_CHANGED:
				_width = event.window.data1;
				_height = event.window.data2;
				//printf("Resized! %i %i\n", _width, _height);
				//if (g_gfxRenderer)
				//	g_gfxRenderer->Reset();
				break;
			case SDL_WINDOWEVENT_CLOSE:
				// SDL only sends SDL_QUIT when no other window is open
				_quit = true;
				break;
			case SDL_WINDOWEVENT_FOCUS_LOST:
				// Give the mouse back, and do not keep flying
				setMouseLook(false);
				for (bool& b : _keyDown)
					b = false;
				break;
			}
			break;
		case SDL_MOUSEBUTTONDOWN:
			if (event.button.button == SDL_BUTTON_MIDDLE && !outside)
				_middleClicked = true;
			if (!igWantsMouse && !outside)
				_mouseDown[event.button.button] = true;
			break;
		case SDL_MOUSEBUTTONUP:
			_mouseDown[event.button.button] = false;
			if (!igWantsMouse && !outside)
				_mousePressed[event.button.button] = true;
			break;
		case SDL_MOUSEMOTION:
			_mouseX = event.motion.x;
			_mouseY = event.motion.y;
			_mouseDeltaX += event.motion.xrel;
			_mouseDeltaY += event.motion.yrel;
			break;
		case SDL_MOUSEWHEEL:
			if (!igWantsMouse && !outside)
				_mouseWheel += event.wheel.y;
			//printf("mouse wheel %i\n", g_mouseWheel);
			break;
		}
	}

	// Pause when the window is minimized, until it is visible again.
	while (SDL_GetWindowFlags(_sw) & SDL_WINDOW_MINIMIZED) {
		SDL_WaitEvent(&event);
		if (event.type == SDL_QUIT || (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE)) {
			_quit = true;
			break;
		}
	}
}
