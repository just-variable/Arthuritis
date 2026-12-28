#pragma once

struct SDL_Window;

struct Window {
private:
	SDL_Window *_sw;
	int _width, _height;
	bool _keyDown[512] = {}, _keyPressed[512] = {};
	bool _ctrlPressed = false, _shiftPressed = false, _altPressed = false;
	bool _mouseDown[16] = {}, _mousePressed[16] = {};
	int _mouseX, _mouseY, _mouseWheel = 0;
	int _mouseDeltaX = 0, _mouseDeltaY = 0;
	bool _mouseLook = false, _middleClicked = false;
	bool _quit = false;

public:
	Window();

	int getWidth() { return _width; }
	int getHeight() { return _height; }
	bool getKeyDown(int key) { return _keyDown[key]; }
	bool getKeyPressed(int key) { return _keyPressed[key]; }
	bool isCtrlPressed() { return _ctrlPressed; }
	bool isShiftPressed() { return _shiftPressed; }
	bool isAltPressed() { return _altPressed; }
	bool getMouseDown(int button) { return _mouseDown[button]; }
	bool getMousePressed(int button) { return _mousePressed[button]; }
	// With mouse look on, the mouse turns the camera and points at the center of the window
	int getMouseX() { return _mouseLook ? _width / 2 : _mouseX; }
	int getMouseY() { return _mouseLook ? _height / 2 : _mouseY; }
	int getMouseDeltaX() { return _mouseDeltaX; }
	int getMouseDeltaY() { return _mouseDeltaY; }
	bool isMouseLook() { return _mouseLook; }
	void setMouseLook(bool enable);
	bool getMiddleClicked() { return _middleClicked; } // also when the mouse is over an ImGui window
	int getMouseWheel() { return _mouseWheel; }
	bool quitted() { return _quit; }
	SDL_Window *getSDLWindow() { return _sw; }
	void *getNativeWindow();

	void handle();
};