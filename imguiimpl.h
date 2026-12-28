#pragma once

struct Renderer;
struct Window;

extern const char *g_imguiFontFile;
extern float g_imguiFontSize;

void ImGuiImpl_Init(Window *window);
void ImGuiImpl_CreateFontsTexture(Renderer *gfx);
void ImGuiImpl_NewFrame(Window *window);
void ImGuiImpl_Render(Renderer *gfx);

// Lets the ImGui windows leave the main window, for example to another screen, and remembers all places in a file.
// All ImGui positions stay relative to the main window: (0, 0) is always its top left corner.
void ImGuiImpl_EnableOutsideWindows(Window *window, Renderer *gfx, const char *iniFilename);
bool ImGuiImpl_OutsideWindowsEnabled();
void ImGuiImpl_RenderOutsideWindows();	// after Renderer::endFrame
void ImGuiImpl_ResetWindows();	// all windows go back to their first place
void ImGuiImpl_Save();
