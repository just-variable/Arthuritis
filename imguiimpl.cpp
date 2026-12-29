#include "imguiimpl.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "File.h"
#include "renderer.h"
#include "Image.h"
#include "window.h"
#include <cstdint>
#include <SDL2/SDL.h>
#include <SDL2/SDL_syswm.h>
#include <algorithm>
#include <string>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#endif


uint32_t g_imguiLastTime;
const char* g_imguiFontFile = "resources/UbuntuMono-R.ttf";
float g_imguiFontSize = 14;

#define BGRA_TO_RGBA(x) ( (((x)&0xFF)<<16) | (((x)&0xFF0000)>>16) | ((x)&0xFF00FF00) )

void ImGuiImpl_RenderDrawLists(ImDrawData *dr, Renderer *renderer)
{
	ImGuiIO &io = ImGui::GetIO();
	//if(winMinimized) return;

	renderer->initFormDrawing();
	const ImVec2 origin = dr->DisplayPos;
	if (dr->OwnerViewport && dr->OwnerViewport != ImGui::GetMainViewport()) {
		// Same as in initFormDrawing, but for another window
		Matrix m = Matrix::getZeroMatrix();
		m._11 = 2.0f / dr->DisplaySize.x;
		m._22 = -2.0f / dr->DisplaySize.y;
		m._41 = -1 - (1.0f + 2.0f * origin.x) / dr->DisplaySize.x;
		m._42 = 1 + (1.0f + 2.0f * origin.y) / dr->DisplaySize.y;
		m._44 = 1;
		renderer->setTransformMatrix(m);
	}
	renderer->enableScissor();

	for(int i = 0; i < dr->CmdListsCount; i++)
	{
		ImDrawList *cl = dr->CmdLists[i];

		RVertexBuffer *vb = renderer->createVertexBuffer(cl->VtxBuffer.size());
		RIndexBuffer *ib = renderer->createIndexBuffer(cl->IdxBuffer.size());
		RVertex *vm = vb->lock();
		for(int j = 0; j < cl->VtxBuffer.size(); j++)
		{
			ImDrawVert *a = &cl->VtxBuffer[j];
			vm[j].x = a->pos.x;
			vm[j].y = a->pos.y;
			vm[j].z = 0;
			vm[j].color = a->col;
			vm[j].u = a->uv.x;
			vm[j].v = a->uv.y;
		}
		vb->unlock();
		uint16_t *im = ib->lock();
		for(int j = 0; j < cl->IdxBuffer.size(); j++)
			im[j] = cl->IdxBuffer[j];
		ib->unlock();
		renderer->setVertexBuffer(vb);
		renderer->setIndexBuffer(ib);

		for(int j = 0; j < cl->CmdBuffer.size(); j++)
		{
			ImDrawCmd *cmd = &cl->CmdBuffer[j];
			renderer->bindTexture(0, (texture_t)cmd->TextureId);
			renderer->setScissorRect(
				(int)(cmd->ClipRect.x - origin.x), (int)(cmd->ClipRect.y - origin.y),
				(int)(cmd->ClipRect.z - cmd->ClipRect.x),
				(int)(cmd->ClipRect.w - cmd->ClipRect.y)
			);
			renderer->drawBuffer(cmd->IdxOffset, cmd->ElemCount, cmd->VtxOffset);
		}

		delete vb; delete ib;
	}

	renderer->disableScissor();
}

void ImGuiImpl_CreateFontsTexture(Renderer *gfx)
{
	ImGuiIO &io = ImGui::GetIO();
	uint8_t *pix; int w, h, bpp;
	ImFontGlyphRangesBuilder glyphes;
	ImVector<ImWchar> ranges;
	static const ImWchar myranges[] = {
		0x0100, 0x024F, // Latin Extended
		0x0370, 0x03FF, // Greek and Coptic
		0x2000, 0x206F, // General Punctuation
		0
	};
	glyphes.AddRanges(io.Fonts->GetGlyphRangesDefault());
	glyphes.AddRanges(io.Fonts->GetGlyphRangesCyrillic());
	glyphes.AddRanges(myranges);
	glyphes.BuildRanges(&ranges);
	ImFontConfig config;
	config.OversampleH = 1;
	config.OversampleV = 1;
	config.RasterizerMultiply = 1.4f;
	//if(g_imguiFontFile)
	//	io.Fonts->AddFontFromFileTTF(g_imguiFontFile, g_imguiFontSize, &config, ranges.Data);
	auto [fntptr, fntsize] = GetResourceContent("UbuntuMono-R.ttf");
	io.Fonts->AddFontFromMemoryTTF(fntptr, (int)fntsize, 14, &config, ranges.Data);
	io.Fonts->GetTexDataAsRGBA32(&pix, &w, &h, &bpp);
	Image bm;
	bm.width = w; bm.height = h; bm.bpp = 32; bm.pitch = w * 4;
	bm.pixels.resize(w*h * 4);
	memcpy(bm.pixels.data(), pix, w*h * 4);
	texture_t t = gfx->createTexture(bm);
	io.Fonts->TexID = (void*)t;
}

void ImGuiImpl_Init(Window *window)
{
	ImGui::CreateContext();
	//imguienabled = true;
	ImGuiIO &io = ImGui::GetIO();

	io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset;
	
#ifdef _WIN32
	SDL_SysWMinfo syswm;
	SDL_GetWindowWMInfo(window->getSDLWindow(), &syswm);
	HWND hWindow = syswm.info.win.window;
	//io.ImeWindowHandle = hWindow; // FIXME
#endif

	g_imguiLastTime = SDL_GetTicks();
}

// ----- Windows outside of the main window -----

static Window* s_mainWindow = nullptr;	// only set when enabled
static Renderer* s_gfx = nullptr;
static std::string s_iniFilename;
static bool s_resetWindows = false;
static ImVec2 s_mainPos;
static SDL_Rect s_mainNormalRect = {};	// place and size when not maximized

struct OutsideWindow {
	SDL_Window* window;
	Renderer::WindowTarget* target;
};

static SDL_Window* sdlOf(ImGuiViewport* viewport) { return (SDL_Window*)viewport->PlatformHandle; }

static HWND nativeOf(SDL_Window* window)
{
	SDL_SysWMinfo info;
	SDL_VERSION(&info.version);
	return SDL_GetWindowWMInfo(window, &info) ? info.info.win.window : nullptr;
}

static ImVec2 screenPosOf(SDL_Window* window)
{
	int x = 0, y = 0;
	SDL_GetWindowPosition(window, &x, &y);
	return ImVec2((float)x, (float)y);
}

static void createOutsideWindow(ImGuiViewport* viewport)
{
	Uint32 flags = SDL_WINDOW_HIDDEN | ((viewport->Flags & ImGuiViewportFlags_NoDecoration) ? SDL_WINDOW_BORDERLESS : SDL_WINDOW_RESIZABLE);
	if (viewport->Flags & ImGuiViewportFlags_NoTaskBarIcon) flags |= SDL_WINDOW_SKIP_TASKBAR;
	if (viewport->Flags & ImGuiViewportFlags_TopMost) flags |= SDL_WINDOW_ALWAYS_ON_TOP;
	SDL_Window* window = SDL_CreateWindow("Arthuritis", (int)(viewport->Pos.x + s_mainPos.x), (int)(viewport->Pos.y + s_mainPos.y), std::max(1, (int)viewport->Size.x), std::max(1, (int)viewport->Size.y), flags);
	viewport->PlatformHandle = window;
	viewport->PlatformUserData = new OutsideWindow{ window, nullptr };
	if (!window)
		return;
	const HWND native = nativeOf(window);
	viewport->PlatformHandleRaw = native;
	// Owned by the main window: stays in front of it, and is minimized together with it
	SetWindowLongPtrW(native, GWLP_HWNDPARENT, (LONG_PTR)nativeOf(s_mainWindow->getSDLWindow()));
}

static void setUpOutsideWindows()
{
	ImGuiPlatformIO& platform = ImGui::GetPlatformIO();
	platform.Platform_CreateWindow = createOutsideWindow;
	platform.Platform_DestroyWindow = [](ImGuiViewport* viewport) {
		if (OutsideWindow* outside = (OutsideWindow*)viewport->PlatformUserData) {
			if (outside->window)
				SDL_DestroyWindow(outside->window);
			delete outside;
		}
		viewport->PlatformUserData = viewport->PlatformHandle = viewport->PlatformHandleRaw = nullptr;
	};
	platform.Platform_ShowWindow = [](ImGuiViewport* viewport) {
		if (!sdlOf(viewport)) return;
		SDL_SetHint(SDL_HINT_WINDOW_NO_ACTIVATION_WHEN_SHOWN, (viewport->Flags & ImGuiViewportFlags_NoFocusOnAppearing) ? "1" : "0");
		SDL_ShowWindow(sdlOf(viewport));
	};
	platform.Platform_GetWindowPos = [](ImGuiViewport* viewport) {
		if (viewport == ImGui::GetMainViewport() || !sdlOf(viewport)) return ImVec2(0.0f, 0.0f);
		const ImVec2 pos = screenPosOf(sdlOf(viewport));
		return ImVec2(pos.x - s_mainPos.x, pos.y - s_mainPos.y);
	};
	platform.Platform_SetWindowPos = [](ImGuiViewport* viewport, ImVec2 pos) {
		if (sdlOf(viewport)) SDL_SetWindowPosition(sdlOf(viewport), (int)(pos.x + s_mainPos.x), (int)(pos.y + s_mainPos.y));
	};
	platform.Platform_GetWindowSize = [](ImGuiViewport* viewport) {
		int w = 1, h = 1;
		if (sdlOf(viewport)) SDL_GetWindowSize(sdlOf(viewport), &w, &h);
		return ImVec2((float)w, (float)h);
	};
	platform.Platform_SetWindowSize = [](ImGuiViewport* viewport, ImVec2 size) {
		if (sdlOf(viewport)) SDL_SetWindowSize(sdlOf(viewport), std::max(1, (int)size.x), std::max(1, (int)size.y));
	};
	platform.Platform_SetWindowFocus = [](ImGuiViewport* viewport) { if (sdlOf(viewport)) SDL_RaiseWindow(sdlOf(viewport)); };
	platform.Platform_GetWindowFocus = [](ImGuiViewport* viewport) { return sdlOf(viewport) && (SDL_GetWindowFlags(sdlOf(viewport)) & SDL_WINDOW_INPUT_FOCUS) != 0; };
	platform.Platform_GetWindowMinimized = [](ImGuiViewport* viewport) { return sdlOf(viewport) && (SDL_GetWindowFlags(sdlOf(viewport)) & SDL_WINDOW_MINIMIZED) != 0; };
	platform.Platform_SetWindowTitle = [](ImGuiViewport* viewport, const char* title) { if (sdlOf(viewport)) SDL_SetWindowTitle(sdlOf(viewport), title); };

	platform.Renderer_CreateWindow = [](ImGuiViewport* viewport) {
		if (sdlOf(viewport))
			((OutsideWindow*)viewport->PlatformUserData)->target = s_gfx->createWindowTarget(viewport->PlatformHandleRaw, (int)viewport->Size.x, (int)viewport->Size.y);
	};
	platform.Renderer_DestroyWindow = [](ImGuiViewport* viewport) {
		OutsideWindow* outside = (OutsideWindow*)viewport->PlatformUserData;
		if (outside && outside->target) {
			s_gfx->deleteWindowTarget(outside->target);
			outside->target = nullptr;
		}
	};
	platform.Renderer_SetWindowSize = [](ImGuiViewport* viewport, ImVec2 size) {
		OutsideWindow* outside = (OutsideWindow*)viewport->PlatformUserData;
		if (outside && outside->target)
			s_gfx->resizeWindowTarget(outside->target, (int)size.x, (int)size.y);
	};
	platform.Renderer_RenderWindow = [](ImGuiViewport* viewport, void*) {
		OutsideWindow* outside = (OutsideWindow*)viewport->PlatformUserData;
		if (!outside || !outside->target)
			return;
		const uint32_t background = ImGui::GetColorU32(ImGuiCol_WindowBg) | IM_COL32_A_MASK;
		if (s_gfx->beginWindowTarget(outside->target, background)) {
			ImGuiImpl_RenderDrawLists(viewport->DrawData, s_gfx);
			s_gfx->endWindowTarget(outside->target);
		}
	};
}

static void updateMonitors()
{
	ImVector<ImGuiPlatformMonitor>& monitors = ImGui::GetPlatformIO().Monitors;
	monitors.resize(0);
	for (int i = 0; i < SDL_GetNumVideoDisplays(); ++i) {
		SDL_Rect all, work;
		if (SDL_GetDisplayBounds(i, &all) != 0)
			continue;
		if (SDL_GetDisplayUsableBounds(i, &work) != 0 || work.w <= 0 || work.h <= 0)
			work = all;
		ImGuiPlatformMonitor monitor;
		monitor.MainPos = ImVec2(all.x - s_mainPos.x, all.y - s_mainPos.y);
		monitor.MainSize = ImVec2((float)all.w, (float)all.h);
		monitor.WorkPos = ImVec2(work.x - s_mainPos.x, work.y - s_mainPos.y);
		monitor.WorkSize = ImVec2((float)work.w, (float)work.h);
		monitors.push_back(monitor);
	}
	if (monitors.empty()) {
		ImGuiPlatformMonitor monitor;
		monitor.MainSize = monitor.WorkSize = ImGui::GetIO().DisplaySize;
		monitors.push_back(monitor);
	}
}

// Whether enough of a title bar is on a screen to grab it. All in screen coordinates
static bool isTitleReachable(float x, float y, float width)
{
	for (int i = 0; i < SDL_GetNumVideoDisplays(); ++i) {
		SDL_Rect r;
		if (SDL_GetDisplayUsableBounds(i, &r) == 0 && y >= r.y - 5 && y + 15 <= r.y + r.h && std::min(x + width, (float)(r.x + r.w)) - std::max(x, (float)r.x) >= std::min(80.0f, width))
			return true;
	}
	return false;
}

// Windows on a screen that is not there any more
static void bringBackLostWindows()
{
	ImGuiContext& g = *ImGui::GetCurrentContext();
	if (g.MovingWindow || ImGui::IsAnyMouseDown())
		return;
	float offset = 0.0f;
	for (ImGuiWindow* window : g.Windows) {
		if (!window->WasActive || !window->ViewportOwned || (window->Flags & (ImGuiWindowFlags_ChildWindow | ImGuiWindowFlags_Popup | ImGuiWindowFlags_Tooltip)))
			continue;
		if (isTitleReachable(window->Pos.x + s_mainPos.x, window->Pos.y + s_mainPos.y, window->Size.x))
			continue;
		const ImVec2 space = g.IO.DisplaySize;
		ImGui::SetWindowSize(window, ImVec2(std::min(window->SizeFull.x, space.x - 40.0f), std::min(window->SizeFull.y, space.y - 140.0f)), ImGuiCond_Always);
		ImGui::SetWindowPos(window, ImVec2(std::max(10.0f, (space.x - window->SizeFull.x) * 0.5f) + offset, 105.0f + offset), ImGuiCond_Always);
		offset += 20.0f;
	}
}

static void resetWindowsNow()
{
	ImGuiContext& g = *ImGui::GetCurrentContext();
	ImGui::ClearIniSettings();
	float offset = 0.0f;
	for (ImGuiWindow* window : g.Windows) {
		if (window->Flags & (ImGuiWindowFlags_ChildWindow | ImGuiWindowFlags_Popup | ImGuiWindowFlags_Tooltip | ImGuiWindowFlags_NoTitleBar))
			continue;
		// For windows without a first place. The others choose theirs again when they are drawn
		ImGui::SetWindowPos(window, ImVec2(360.0f + offset, 105.0f + offset), ImGuiCond_Always);
		ImGui::SetWindowCollapsed(window, false, ImGuiCond_Always);
		offset += 20.0f;
		window->SetWindowPosAllowFlags |= ImGuiCond_FirstUseEver;
		window->SetWindowSizeAllowFlags |= ImGuiCond_FirstUseEver;
	}
	ImGui::MarkIniSettingsDirty();
}

// The place of the main window is stored in the same file as the others
static void addMainWindowSettings()
{
	static int x, y, w, h, maximized;
	static bool found = false;
	ImGuiSettingsHandler handler;
	handler.TypeName = "MainWindow";
	handler.TypeHash = ImHashStr("MainWindow");
	handler.ReadOpenFn = [](ImGuiContext*, ImGuiSettingsHandler*, const char*) -> void* { return &found; };
	handler.ReadLineFn = [](ImGuiContext*, ImGuiSettingsHandler*, void*, const char* line) {
		if (sscanf_s(line, "Place=%i,%i,%i,%i,%i", &x, &y, &w, &h, &maximized) == 5)
			found = true;
	};
	handler.ApplyAllFn = [](ImGuiContext*, ImGuiSettingsHandler*) {
		if (!found || w < 400 || h < 300 || !isTitleReachable((float)x, (float)y - 25.0f, (float)w))
			return;
		SDL_Window* window = s_mainWindow->getSDLWindow();
		SDL_SetWindowSize(window, w, h);
		SDL_SetWindowPosition(window, x, y);
		s_mainNormalRect = { x, y, w, h };
		if (maximized)
			SDL_MaximizeWindow(window);
		// The other windows are placed right after this
		s_mainPos = screenPosOf(window);
		SDL_GetWindowSize(window, &w, &h);
		ImGui::GetIO().DisplaySize = ImVec2((float)w, (float)h);
		updateMonitors();
	};
	handler.WriteAllFn = [](ImGuiContext*, ImGuiSettingsHandler* handler, ImGuiTextBuffer* out) {
		const SDL_Rect& r = s_mainNormalRect;
		out->appendf("[%s][Place]\nPlace=%i,%i,%i,%i,%i\n\n", handler->TypeName, r.x, r.y, r.w, r.h, (SDL_GetWindowFlags(s_mainWindow->getSDLWindow()) & SDL_WINDOW_MAXIMIZED) ? 1 : 0);
	};
	ImGui::AddSettingsHandler(&handler);
}

void ImGuiImpl_EnableOutsideWindows(Window *window, Renderer *gfx, const char *iniFilename)
{
	s_mainWindow = window;
	s_gfx = gfx;
	// Next to the program, because the current folder can change while the program runs
	char* base = SDL_GetBasePath();
	s_iniFilename = std::string(base ? base : "") + iniFilename;
	SDL_free(base);

	// ImGui follows the mouse itself, and one click is enough to go to another window and press something
	SDL_SetHint(SDL_HINT_MOUSE_AUTO_CAPTURE, "0");
	SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");

	ImGuiIO& io = ImGui::GetIO();
	io.IniFilename = s_iniFilename.c_str();
	io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
	io.BackendFlags |= ImGuiBackendFlags_PlatformHasViewports | ImGuiBackendFlags_RendererHasViewports | ImGuiBackendFlags_HasMouseHoveredViewport;
	setUpOutsideWindows();
	ImGui::GetMainViewport()->PlatformHandle = window->getSDLWindow();
	ImGui::GetMainViewport()->PlatformHandleRaw = window->getNativeWindow();
	s_mainPos = screenPosOf(window->getSDLWindow());
	s_mainNormalRect = { (int)s_mainPos.x, (int)s_mainPos.y, window->getWidth(), window->getHeight() };
	addMainWindowSettings();
}

bool ImGuiImpl_OutsideWindowsEnabled() { return s_mainWindow != nullptr; }
void ImGuiImpl_ResetWindows() { s_resetWindows = true; }

void ImGuiImpl_Save()
{
	if (ImGui::GetCurrentContext() && ImGui::GetCurrentContext()->SettingsLoaded && ImGui::GetIO().IniFilename)
		ImGui::SaveIniSettingsToDisk(ImGui::GetIO().IniFilename);
}

void ImGuiImpl_RenderOutsideWindows()
{
	if (!s_mainWindow)
		return;
	ImGui::UpdatePlatformWindows();
	ImGui::RenderPlatformWindowsDefault();
}

static void newFrameOutsideWindows()
{
	SDL_Window* window = s_mainWindow->getSDLWindow();
	const ImVec2 pos = screenPosOf(window);
	if (pos.x != s_mainPos.x || pos.y != s_mainPos.y) {
		// The other windows stay where they are on the screen, so their relative places change
		s_mainPos = pos;
		ImVector<ImGuiViewport*>& viewports = ImGui::GetPlatformIO().Viewports;
		for (int i = 1; i < viewports.Size; ++i)
			viewports[i]->PlatformRequestMove = true;
	}
	if (!(SDL_GetWindowFlags(window) & (SDL_WINDOW_MAXIMIZED | SDL_WINDOW_MINIMIZED))) {
		const SDL_Rect now = { (int)pos.x, (int)pos.y, s_mainWindow->getWidth(), s_mainWindow->getHeight() };
		if (!SDL_RectEquals(&now, &s_mainNormalRect)) {
			s_mainNormalRect = now;
			ImGui::MarkIniSettingsDirty();
		}
	}
	updateMonitors();

	// Which of our windows is under the mouse
	ImGuiIO& io = ImGui::GetIO();
	io.MouseHoveredViewport = 0;
	if (ImGui::IsMousePosValid(&io.MousePos)) {
		const POINT point = { (LONG)(io.MousePos.x + s_mainPos.x), (LONG)(io.MousePos.y + s_mainPos.y) };
		const HWND under = WindowFromPoint(point);
		for (ImGuiViewport* viewport : ImGui::GetPlatformIO().Viewports)
			if (under && viewport->PlatformHandleRaw == under)
				io.MouseHoveredViewport = viewport->ID;
	}

	if (s_resetWindows)
		resetWindowsNow();
	else
		bringBackLostWindows();
	s_resetWindows = false;
}

void ImGuiImpl_NewFrame(Window *window)
{
	ImGuiIO &io = ImGui::GetIO();
	io.DisplaySize = ImVec2((float)window->getWidth(), (float)window->getHeight());

	uint32_t newtime = SDL_GetTicks();
	io.DeltaTime = (float)(newtime - g_imguiLastTime) / 1000.f;
	if (io.DeltaTime == 0.0f)
		io.DeltaTime = 1e-40f;
	g_imguiLastTime = newtime;
	if (s_mainWindow)
		newFrameOutsideWindows();

	ImGui::NewFrame();
}

void ImGuiImpl_Render(Renderer *gfx)
{
	ImGui::Render();
	ImGuiImpl_RenderDrawLists(ImGui::GetDrawData(), gfx);
}
