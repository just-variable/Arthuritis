#pragma once
#include <string>
#include <tuple>

#include <vector>
#include "rwrenderer.h"
#include "Camera.h"
#include "vecmat.h"
#include "window.h"
#include "GroundRenderer.h"
#include "GameLauncher.h"
#include "KObject.h"
#include "CKUtils.h"
#include "Encyclopedia.h"

struct KEnvironment;
struct Renderer;
struct CKSceneNode;
struct CKGroup;
struct RwClump;
struct CKGrpSquadEnemy;
struct CKEnemyCpnt;
struct CKPFGraphNode;
struct CKHook;
struct CSGBranch;
struct CKTrigger;
struct CKGrpSquadX2;
struct EventNode;
struct EventNodeX1;
struct EventNodeX2;
struct CKDetectorBase;
struct CAnyAnimatedNode;
struct LocaleEditor;
namespace GameX2 {
	struct CKGrpFightZone;
	struct IKGrpEnemy;
}

namespace EditorUI {

struct EditorInterface;
struct ImGuiMemberListener;

struct UISelection {
	EditorInterface &ui;
	Vector3 hitPosition;

	UISelection(EditorInterface &ui, const Vector3 &hitPos) : ui(ui), hitPosition(hitPos) {}
	virtual ~UISelection() = default;

	virtual int getTypeID() { return 0; }
	virtual bool hasTransform() { return false; }
	virtual Matrix getTransform() { return Matrix::getIdentity(); }
	virtual void setTransform(const Matrix &mat) {}
	virtual float getRadius() { return 1.0f; }	// how far it reaches from its position
	virtual void duplicate() {}
	virtual bool remove() { return false; }
	virtual void onSelected() {}
	virtual std::string getInfo() { return "Unimplemented"; }
	virtual void onDetails() {}

	template <class T> bool is() { return getTypeID() == T::ID; }
	template <class T> T* cast() { return (getTypeID() == T::ID) ? (T*)this : nullptr; }
};

struct EditorShell;

struct EditorInterface {
	KEnvironment &kenv;
	Window *g_window;

	Renderer *gfx;
	ProTexDict protexdict;
	std::vector<ProTexDict> str_protexdicts;
	ProGeoCache progeocache;
	GroundModelCache gndmdlcache;

	bool wndShowMain = true, wndShowTextures = false, wndShowClones = false,
		wndShowSceneGraph = false, wndShowBeacons = false, wndShowGrounds = false,
		wndShowEvents = false, wndShowSounds = false, wndShowSquads = false,
		wndShowHooks = false, wndShowPathfinding = false, wndShowMarkers = false,
		wndShowDetectors = false, wndShowObjects = false, wndShowMisc = false,
		wndShowCinematic = false, wndShowLocale = false, wndShowTriggers = false,
		wndShowCollision = false, wndShowLines = false, wndShowLevel = false,
		wndShowAbout = false, wndShowCamera = false, wndShowCounters = false,
		wndShowMusic = false, wndShowSekens = false, wndShowObjInspector = false,
		wndShowAnimViewer = false;

	int selTexID = 0;
	RwGeometry *selGeometry = nullptr; int selGeoCloneIndex;
	std::vector<uint32_t> selClones;
	Vector3 selgeoPos = Vector3(0, 0, 0);
	Camera camera = Camera(Vector3(2.0f, 11.0f, -7.0f), Vector3(-0.785f, 3.141f, 0.0f));
	float _camspeed = 21.0f; // units per second
	int levelNum = 0;

	int framesInSecond = 0;
	int lastFps = 0;
	uint32_t lastFpsTime;

	bool showTextures = true, showBeacons = true,
		showBeaconKlusterBounds = false, showSasBounds = true,
		showGroundBounds = false, showGrounds = false, showInfiniteWalls = false, showDynamicGrounds = false,
		showNodes = true, showInvisibleNodes = false, showClones = true, showBackgrounds = false,
		showLines = true, showSquadBoxes = false, showSquadChoreos = true,
		showPFGraph = false, showMarkers = true, showDetectors = true,
		showLights = false, showMsgActionBoxes = false;
	bool showImGuiDemo = false;
	int showingChoreography = 0;
	int showingChoreoKey = 0;
	bool enableAlphaClip = true;

	// Sectors to show, chosen by the user. Index 0 is the shared one, which is always shown
	std::vector<bool> shownSectors;
	int shownSectorsLevel = -1;

	KWeakRef<CKSceneNode> selNode;
	int selBeaconSector = -1, selBeaconKluster, selBeaconBing, selBeaconIndex;
	KWeakRef<CGround> selGround;
	KWeakRef<CKGrpSquadEnemy> selectedSquad; KWeakRef<CKGrpSquadX2> selectedX2Squad;
	KWeakRef<GameX2::CKGrpFightZone> selectedX2FightZone; bool viewFightZoneInsteadOfSquad = false;
	KWeakRef<CKPFGraphNode> selectedPFGraphNode;
	int selectedMarkerIndex = -1;
	KWeakRef<CKHook> selectedHook; KWeakRef<CKGroup> selectedGroup; bool viewGroupInsteadOfHook = false;
	int selectedEventSequence = 0;
	// What the user just selected, in any window or in the 3D view: a hook, group, trigger or scene node. The shell reads and clears it
	bool pickedNothing = false;	// a click in the 3D view that hit nothing, or something that is no object
	CKObject* picked = nullptr;
	int levelLoads = 0;	// changes with every loaded level
	int levelSaves = 0;
	// For editing together: the level of somebody else
	std::string noSaving;		// why the level cannot be saved now, or empty
	bool foreignLevel = false;	// saving would replace the own level with that of somebody else
	bool openLevel(int number, bool original = false);	// false if it does not exist
	std::string saveQuestion() const;	// empty if saving does not need a question
	const std::string& openedLevelText();	// "Level 3, your version (saved 29 Dec, 19:40)"
	KWeakRef<CKTrigger> selectedTrigger;
	bool jumpToHook = false, jumpToTrigger = false; // the window must show the selection, even while searching
	int selectedShapeType = -1; size_t selectedShapeIndex = -1;
	KWeakRef<CKDetectorBase> selectedX2Detector;
	KWeakRef<CKObject> selectedInspectorObjectRef;

	KWeakRef<CAnyAnimatedNode> selectedAnimatedNode;
	int selectedAnimationIndex = -1, selectedAnimationSector = 0;
	Vector3 selectedAnimRenderPos;
	bool showStickman = false;

	int numRayHits = 0;
	std::vector<std::unique_ptr<UISelection>> rayHits;
	UISelection *nearestRayHit = nullptr;
	// Camera mode: an object that the user holds and takes along
	struct Carry {
		bool active = false, moving = false;
		UISelection* selection = nullptr;
		Vector3 startPosition, startOrientation;
		Vector3 offset;			// from the camera: right, up, forward
		float distance = 0.0f;	// where it should be
		uint32_t lastTicks = 0;
	} carry;
	void selectBeacon(int sectorIndex, int klusterIndex, int handlerIndex, int beaconIndex);
	void selectDetector(CKDetectorBase* detector);
	bool walking = false;	// the shell moves the camera, on the floors of the level
	bool isInCrosshair(const Vector3& point) const;
	void startCarrying(UISelection* selection);
	void carrySelection();
	template <class T, class... Us> void select(Us ... args) {
		rayHits = {std::make_unique<T>(*this, args...)};
		nearestRayHit = &rayHits[0];
	}

	Vector3 cursorPosition;

	GameLauncher launcher;

	std::unique_ptr<RwClump> sphereModel, swordModel, spawnStarModel;

	std::map<CSGBranch*, int> nodeCloneIndexMap;
	std::set<std::vector<uint32_t>> cloneSet;

	int guizmoOperation = 0;

	Encyclopedia g_encyclo;
	EditorShell* shell = nullptr; // other toolbar and windows, see EditorShell.h
	std::unique_ptr<LocaleEditor> g_localeEditor;

	EditorInterface(KEnvironment &kenv, Window *window, Renderer *gfx, const std::string& gameModule);
	~EditorInterface();

	void prepareLevelGfx();
	void iter();
	void render();

	GameX2::IKGrpEnemy* getX2PlusEnemyGroup();

	// Select an object and show it in its window
	void goToHook(CKHook* hook);
	void goToGroup(CKGroup* group);
	void goToTrigger(CKTrigger* trigger);
	// Goes to the hook of a node, or of the nearest node above it. Returns false if there is none
	bool goToHookOfNode(CKSceneNode* node);
	CKSceneNode* mainNode(CKSceneNode* node);
	CKHook* hookOfNode(CKSceneNode* node);	// of the node or the nearest one above it, or nullptr
	void selectEverywhere(CKObject* object);	// in the 3D view and all windows, without opening any or reporting it as picked
	void selectSpot(CKObject* owner, int number);	// a red sphere of the shell, -1 = none
	int selectedSpot(CKObject* owner);

	// In Arthur, every sector contains rough copies of the places around it, which cover the real ones if both are shown
	bool isSectorShown(int sector) const { return sector <= 0 || sector < (int)shownSectors.size() && shownSectors[sector]; }
	void showOnlySector(int sector);
	void resetShownSectors();
	void IGSectorSelector();
	int sectorOfNode(CKSceneNode* node);	// 0: shared by all sectors
	void flyToSector(int sector);
	void flyToNode(CKSceneNode* node);
	// Plates and gates have grounds of their own, such as the barrier of a gate. They must follow the model
	void moveHook(CKHook* hook, const Matrix& place);
	void moveGroundsOfHook(CKHook* hook, const Matrix& before);	// after the node was moved. before: where it was

private:
	std::tuple<int, int, int> openedTextKey{ -1, -1, -1 };
	std::string openedText;
	void IGMain();
	void IGLocaleEditor();
	void checkNodeRayCollision(CKSceneNode *node, const Vector3 &rayDir, const Matrix &matrix);
	void checkMouseRay();
};

}