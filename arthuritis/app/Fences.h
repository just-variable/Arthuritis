#pragma once

#include <string>
#include <utility>
#include <vector>

struct CGround;
struct CKObject;
struct CKSceneNode;
struct CNode;
struct KEnvironment;
struct Matrix;
struct Vector3;
namespace EditorUI { struct EditorInterface; }

namespace arthuritis {
	// Fences and barriers. In the game they are only scenery: a model that no trigger can use. What stops the heroes is an
	// invisible wall in the ground. A new one gets both. See facts/fences-and-barriers.md
	struct FenceKind {
		const char *model;					// start of the name of its model
		const char *english, *french;
		std::vector<int> levels;			// that have it
	};
	const std::vector<FenceKind>& fenceKinds();
	const FenceKind* fenceKind(const KEnvironment& kenv, CKObject* node);	// also for the ones of the game, or nullptr
	bool levelHasFence(KEnvironment& kenv, const FenceKind& kind);

	// source: a level that has it, can be the open one
	CNode* addFence(EditorUI::EditorInterface& ui, const FenceKind& kind, const Vector3& place, KEnvironment& source);
	bool isNewFence(const KEnvironment& kenv, CKObject* object);	// made with addFence
	CGround* wallOfFence(KEnvironment& kenv, CKObject* fence);
	bool isWallOfFence(const KEnvironment& kenv, CGround* ground);
	void fenceMoved(EditorUI::EditorInterface& ui, CKObject* fence);	// its wall follows
	int removeFence(EditorUI::EditorInterface& ui, CKObject* fence);	// how many parts could not be deleted

	// Short names for models of the scenery, such as "Moss 12". English and French
	std::pair<std::string, std::string> sceneryName(const KEnvironment& kenv, CKObject* node);
}
