#include "Scenes.h"
#include "Names.h"

#include "KEnvironment.h"
#include "CoreClasses/CKCamera.h"
#include "CoreClasses/CKCinematicNode.h"
#include "CoreClasses/CKDictionary.h"
#include "CoreClasses/CKGraphical.h"
#include "CoreClasses/CKHook.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKNode.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <set>

using namespace arthuritis;

namespace {
	// Found in the code of the game, see facts/how-cutscenes-work.md and facts/scene-cameras.md
	const uint32_t GOES_ON = 0x10, AFTER_TIME = 0x80, WHEN_READY = 0x100;
	const int START_SCENE = 0x0500, STOP_SCENE = 0x0501, START_DIALOGUE = 0x2701;	// the first two also work for single steps
	const float NEVER = 1e9f, LONGEST = 600.0f;

	std::vector<Vector3> pathOf(CKObject* line)
	{
		if (!line) return {};
		if (auto* spline = line->dyncast<CKSpline4L>()) return spline->cksPrecomputedPoints;
		if (auto* straight = line->dyncast<CKLine>()) return straight->points;
		auto* curve = line->dyncast<CKSpline4>();
		if (!curve) return {};
		const auto& p = curve->cksPoints;
		if (p.size() < 4 || p.size() % 3 != 1) return p;
		std::vector<Vector3> points = { p[0] };	// two points between every two corners bend the curve
		for (size_t i = 0; i + 3 < p.size(); i += 3)
			for (int k = 1; k <= 10; ++k) {
				const float t = k / 10.0f, u = 1.0f - t;
				points.push_back(p[i] * (u * u * u) + p[i + 1] * (3.0f * u * u * t) + p[i + 2] * (3.0f * u * t * t) + p[i + 3] * (t * t * t));
			}
		return points;
	}

	float lengthOf(const std::vector<Vector3>& points)
	{
		float length = 0.0f;
		for (size_t i = 1; i < points.size(); ++i) length += (points[i] - points[i - 1]).len3();
		return length;
	}

	float animationLength(KEnvironment& kenv, CKPlayAnimCinematicBloc* step, int sector)
	{
		CKCinematicSceneData* data = step->cbSceneData.get();
		auto* manager = kenv.levelObjects.getFirst<CAnimationManager>();
		CAnimationDictionary* list = nullptr;
		if (data) {
			// The editor does not bind this link after loading: it belongs to the sector of the scene
			KAnyPostponedRef link = data->animDict;
			if (!link.bound) link.bind(&kenv, sector - 1);
			list = link.ref ? link.ref->dyncast<CAnimationDictionary>() : nullptr;
		}
		if (!manager || !list || step->paAnimIndex < 0 || step->paAnimIndex >= (int)list->animIndices.size()) return 2.0f;
		const uint32_t index = list->animIndices[step->paAnimIndex], part = index >> 24;
		if (index == 0xFFFFFFFF || part >= manager->arSectors.size() || !manager->arSectors[part].bound || !manager->arSectors[part].get()) return 2.0f;
		auto& all = manager->arSectors[part]->anims;
		return (index & 0xFFFFFF) < all.size() ? std::clamp(all[index & 0xFFFFFF].rwAnim.duration, 0.1f, 30.0f) : 2.0f;
	}

	// Films have the number that the editor also gives to the common part of all doors (AND, OR, START...), so isSubclassOf() mixes them up
	bool isFilm(CKCinematicNode* node) { return node->getClassID() == CKPlayVideoCinematicBloc::CLASS_ID; }
	bool isDoor(CKCinematicNode* node) { return node->isSubclassOf<CKCinematicDoor>() && !isFilm(node); }

	CKObject* actorOf(CKCinematicNode* node)
	{
		auto* step = isDoor(node) ? nullptr : node->dyncast<CKCinematicBloc>();
		return step && step->cbSceneData ? step->cbSceneData->hook.get() : nullptr;
	}

	struct Player {
		struct State { bool running = false, done = false; float start = -1.0f, until = NEVER, end = -1.0f; int arrived = 0, restarts = 0; bool about = false; };
		struct Heard { const CKSekens* dialogue; float start, end; CKCinematicNode* by; };

		KEnvironment& kenv;
		CKCinematicScene* scene;
		const std::map<const CKSekens*, Speech>& speech;
		std::map<CKCinematicNode*, State> states;
		std::vector<CKCinematicNode*> order;		// as they were started
		std::vector<Heard> heard;
		std::map<CKCinematicNode*, CKCinematicNode*> groupEnds;	// last step of a group -> the group
		float now = 0.0f;
		bool over = false, repeats = false;
		int depth = 0, sector = 0;
		struct Outside { CKTrigger* trigger; std::vector<CKCinematicNode*> start, stop; };
		std::vector<Outside> outside;	// triggers that start or stop single steps
		std::vector<SceneScript::Wait> waits;
		std::map<CKCinematicNode*, CKTrigger*> startedBy;

		std::vector<CKCinematicNode*> after(CKCinematicNode* node, bool stopped) const
		{
			std::vector<CKCinematicNode*> list;
			const uint16_t from = node->cnStartOutEdge, other = node->cnFinishOutEdge;
			if (!node->cnNumOutEdges || from == 0xFFFF && other == 0xFFFF) return list;
			const size_t begin = from != 0xFFFF ? from : other, end = begin + node->cnNumOutEdges, middle = other != 0xFFFF ? other : end;
			for (size_t i = stopped ? middle : begin; i < (stopped ? end : std::min(middle, end)) && i < scene->cineNodes.size(); ++i)
				if (CKCinematicNode* next = scene->cineNodes[i].get()) list.push_back(next);
			return list;
		}

		float startTalk(const CKSekens* dialogue, CKCinematicNode* by)
		{
			float at = now;	// only one is heard at a time
			for (auto& one : heard) {
				if (one.dialogue == dialogue && one.end > now) return one.end;
				at = std::max(at, one.end);
			}
			auto it = speech.find(dialogue);
			const float length = it != speech.end() && !it->second.recordings.empty() ? it->second.recordings[0].length : 2.0f;
			heard.push_back({ dialogue, at, at + length, by });
			return at + length;
		}

		void finish(CKCinematicNode* node)
		{
			State& state = states[node];
			if (!state.running || depth > 200) return;
			state.running = false;
			state.done = true;
			state.end = now;
			if (node->isSubclassOf<CKEndDoor>()) {
				over = true;
				return;
			}
			++depth;
			if (node->cnFlags & GOES_ON || isDoor(node)) {
				for (auto* next : after(node, false)) start(next);
				for (auto* next : after(node, true)) finish(next);
			}
			if (auto it = groupEnds.find(node); it != groupEnds.end()) finish(it->second);
			--depth;
		}

		void start(CKCinematicNode* node)
		{
			State& state = states[node];
			if (state.running || over || depth > 200) return;
			if (auto* door = node->dyncast<CKLogicalAnd>(); door && ++state.arrived < (int)door->cdNumInEdges) return;
			state.arrived = 0;
			if (state.start >= 0.0f && state.end >= now) return;	// a circle without any time in it
			// An actor only does one thing, unless the older step starts this one
			if (CKObject* actor = actorOf(node))
				for (auto* other : std::vector<CKCinematicNode*>(order))
					if (other != node && states[other].running && actorOf(other) == actor && !isDoor(other)) {
						const auto next = after(other, false);
						if (std::find(next.begin(), next.end(), node) == next.end()) finish(other);
					}
			if (state.start < 0.0f) {
				state.start = now;
				order.push_back(node);
			}
			else if (++state.restarts >= 3) repeats = true;
			state.running = true;
			state.until = now;	// over at once: doors, teleports and everything that only tells others something
			if (auto* camera = node->dyncast<CKManageCameraCinematicBloc>()) {
				state.until = camera->cnFlags & AFTER_TIME ? now + camera->totalDuration : NEVER;
				CKCameraBase* shown = camera->ckmccbUnk0.get();
				if (camera->cnFlags & WHEN_READY && shown && (shown->isSubclassOf<CKCameraPathTrack>() || shown->isSubclassOf<CKCameraPassivePathTrack>()) && state.until == NEVER)
					state.until = now + std::max(camera->totalDuration, 2.0f), state.about = true;
			}
			else if (auto* talk = node->dyncast<CKSekensorCinematicBloc>()) {
				if (auto* dialogue = talk->sekensRef ? talk->sekensRef->dyncast<CKSekens>() : nullptr) state.until = startTalk(dialogue, node);
			}
			else if (auto* pause = node->dyncast<CKPauseCinematicBloc>()) state.until = now + pause->duration;
			else if (auto* animation = node->dyncast<CKPlayAnimCinematicBloc>()) state.until = now + animationLength(kenv, animation, sector), state.about = true;
			else if (node->isSubclassOf<CKPathFindingCinematicBloc>()) state.until = now + 2.0f, state.about = true;
			else if (auto* walk = node->dyncast<CKFlaggedPathCinematicBloc>()) {
				const auto points = pathOf(walk->fpFlaggedPath ? walk->fpFlaggedPath->line.get() : nullptr);
				state.until = now + (points.size() > 1 && walk->ckfpcbSpeed > 0.1f ? std::clamp(lengthOf(points) / walk->ckfpcbSpeed, 0.2f, 60.0f) : 3.0f);
				state.about = true;
			}
			else if (isFilm(node)) state.until = now + 3.0f, state.about = true;
			else if (auto* group = node->dyncast<CKGroupBlocCinematicBloc>()) {
				state.until = NEVER;
				if (group->gbSecondNode) groupEnds[group->gbSecondNode.get()] = node;
				if (group->gbFirstNode) ++depth, start(group->gbFirstNode.get()), --depth;
			}
			if (state.running && state.until <= now) finish(node);
		}

		// The dialogue that a step waits for
		const CKSekens* lineOf(CKCinematicNode* node) const
		{
			auto* step = node->dyncast<CKCinematicBloc>();
			return step && step->cbArSekens && step->cbSekensLineIndex != -1 ? step->cbArSekens->dyncast<CKSekens>() : nullptr;
		}

		// 0: not yet, 1: this line is over
		bool lineIsOver(const CKSekens* dialogue, int line) const
		{
			auto it = speech.find(dialogue);
			for (auto& one : heard) {
				if (one.dialogue != dialogue) continue;
				if (now >= one.end) return true;
				if (it == speech.end() || line + 1 >= (int)it->second.lines.size()) return false;
				const auto& next = it->second.lines[line + 1];
				return next.version == it->second.lines[line].version && now >= one.start + next.start;
			}
			return false;
		}

		void run()
		{
			if (!scene->startDoor) return;
			start(scene->startDoor.get());
			const float STEP = 0.05f;
			while (!over && now < LONGEST) {
				bool any = false;
				now += STEP;
				for (size_t i = 0; i < order.size() && !over; ++i) {
					CKCinematicNode* node = order[i];
					State& state = states[node];
					if (!state.running) continue;
					const CKSekens* dialogue = lineOf(node);
					const int line = dialogue ? node->cast<CKCinematicBloc>()->cbSekensLineIndex : -1;
					const bool talking = dialogue && std::any_of(heard.begin(), heard.end(), [&](auto& one) { return one.dialogue == dialogue; });
					any |= state.until < NEVER || talking;
					if (now >= state.until || dialogue && lineIsOver(dialogue, line)) finish(node);
				}
				if ((!any || repeats) && !goOn()) break;	// nothing more can happen
			}
		}

		// Steps that were not there yet and come after this one
		void collect(CKCinematicNode* node, std::set<CKCinematicNode*>& list)
		{
			if (!list.insert(node).second) return;
			for (bool stopped : { false, true })
				for (auto* next : after(node, stopped)) collect(next, list);
		}

		// The scene waits for a trigger. Of those that can change something, the one with the most steps ahead comes first:
		// the one that ends the scene would leave out the others
		bool goOn()
		{
			Outside* best = nullptr;
			size_t most = 0;
			for (auto& one : outside) {
				std::set<CKCinematicNode*> ahead;
				bool useful = false;
				for (auto* node : one.start) if (states[node].start < 0.0f) useful = true, collect(node, ahead);
				for (auto* node : one.stop) if (states[node].running) useful = true, collect(node, ahead);
				if (!useful) continue;
				const size_t count = 1 + std::count_if(ahead.begin(), ahead.end(), [&](auto* node) { return states[node].start < 0.0f; });
				if (count > most) most = count, best = &one;
			}
			if (!best) return false;
			waits.push_back({ best->trigger, now });
			repeats = false;
			for (auto* node : best->stop) finish(node);
			for (auto* node : best->start) {
				if (states[node].start < 0.0f) startedBy[node] = best->trigger;
				start(node);
			}
			return true;
		}
	};
}

std::vector<CKTrigger*> arthuritis::triggersWith(KEnvironment& kenv, const CKObject* target, int event)
{
	std::vector<CKTrigger*> list;
	for (CKObject* object : kenv.levelObjects.getClassType<CKTrigger>().objects) {
		auto* trigger = object->cast<CKTrigger>();
		for (auto& action : trigger->actions)
			if (action.event == event && action.target.bound && action.target.get() == target) {
				list.push_back(trigger);
				break;
			}
	}
	return list;
}

SceneScript arthuritis::scriptOf(KEnvironment& kenv, CKCinematicScene* scene, const std::map<const CKSekens*, Speech>& speech)
{
	SceneScript script;
	script.starters = triggersWith(kenv, scene, START_SCENE);
	Player player{ kenv, scene, speech };
	player.sector = sectorOfName(kenv.getObjectName(scene));
	for (CKObject* object : kenv.levelObjects.getClassType<CKTrigger>().objects) {
		auto* trigger = object->cast<CKTrigger>();
		Player::Outside one = { trigger };
		for (auto& action : trigger->actions) {
			if (action.event != START_SCENE && action.event != STOP_SCENE || !action.target.bound || !action.target.get()) continue;
			auto* node = action.target.get()->dyncast<CKCinematicNode>();
			if (node && node->cnScene.get() == scene) (action.event == START_SCENE ? one.start : one.stop).push_back(node);
		}
		if (!one.start.empty() || !one.stop.empty()) player.outside.push_back(std::move(one));
	}
	// The trigger can start a dialogue together with the scene
	for (CKTrigger* trigger : script.starters)
		for (auto& action : trigger->actions)
			if (action.event == START_DIALOGUE && action.target.bound && action.target.get())
				if (auto* dialogue = action.target.get()->dyncast<CKSekens>(); dialogue && player.heard.empty()) player.startTalk(dialogue, nullptr);
	player.run();
	script.ends = player.over;
	script.repeats = player.repeats;
	script.waits = player.waits;
	script.length = player.now;
	if (!player.over) {	// until the last thing that is known
		script.length = 0.0f;
		for (auto& [node, state] : player.states) script.length = std::max({ script.length, state.start, state.end });
		for (auto& one : player.heard) script.length = std::max(script.length, one.end);
	}

	auto add = [&](CKCinematicNode* node, const Player::State& state) {
		if (isDoor(node) || node->isSubclassOf<CKGroupBlocCinematicBloc>()) return;
		if (node->isSubclassOf<CKSekensorCinematicBloc>()) {
			if (state.start >= 0.0f) return;	// its lines are added below
		}
		SceneStep step;
		step.node = node;
		step.start = state.start;
		step.end = state.end;
		step.about = state.about;
		if (auto it = player.startedBy.find(node); it != player.startedBy.end()) step.by = it->second;
		if (state.start < 0.0f)
			for (auto& one : player.outside) if (std::find(one.start.begin(), one.start.end(), node) != one.start.end()) step.by = one.trigger;
		step.actor = actorOf(node);
		step.dialogue = player.lineOf(node);
		if (step.dialogue) step.line = node->cast<CKCinematicBloc>()->cbSekensLineIndex;
		if (auto* camera = node->dyncast<CKManageCameraCinematicBloc>()) {
			step.kind = SceneStep::CAMERA;
			step.camera = camera->ckmccbUnk0.get();
			step.glide = camera->camTransitionDuration;
			if (!step.actor && camera->ckmccbUnk3.bound) step.actor = camera->ckmccbUnk3.get();
		}
		else if (node->isSubclassOf<CKPlayAnimCinematicBloc>()) step.kind = SceneStep::ANIMATION;
		else if (node->isSubclassOf<CKPathFindingCinematicBloc>() || node->isSubclassOf<CKFlaggedPathCinematicBloc>()) step.kind = SceneStep::WALK;
		else if (node->isSubclassOf<CKTeleportCinematicBloc>()) step.kind = SceneStep::TELEPORT;
		else if (node->isSubclassOf<CKPauseCinematicBloc>()) step.kind = SceneStep::PAUSE;
		else if (isFilm(node)) step.kind = SceneStep::FILM;
		else if (node->isSubclassOf<CKDisplayPictureCinematicBloc>()) step.kind = SceneStep::PICTURE;
		else if (node->isSubclassOf<CKPlaySoundCinematicBloc>()) step.kind = SceneStep::SOUND;
		else if (node->isSubclassOf<CKStartEventCinematicBloc>()) step.kind = SceneStep::EVENT;
		else if (node->isSubclassOf<CKLockUnlockCinematicBloc>()) step.kind = SceneStep::LOCK;
		else if (auto* talk = node->dyncast<CKSekensorCinematicBloc>()) {	// never reached
			step.kind = SceneStep::LINE;
			step.dialogue = talk->sekensRef ? talk->sekensRef->dyncast<CKSekens>() : nullptr;
			step.line = 0;
		}
		script.steps.push_back(step);
	};
	for (auto* node : player.order) add(node, player.states[node]);
	for (auto& one : player.heard) {
		if (script.ends && one.start >= script.length) continue;
		script.talks.push_back({ one.dialogue, one.start });
		auto it = speech.find(one.dialogue);
		if (it == speech.end()) continue;
		for (size_t i = 0; i < it->second.lines.size(); ++i) {
			auto& line = it->second.lines[i];
			if (line.version || line.text.empty()) continue;
			SceneStep step;
			step.kind = SceneStep::LINE;
			step.node = one.by;
			step.dialogue = one.dialogue;
			step.line = (int)i;
			step.start = one.start + line.start;
			step.end = step.start + line.length;
			script.steps.push_back(step);
		}
	}
	std::stable_sort(script.steps.begin(), script.steps.end(), [](const SceneStep& a, const SceneStep& b) {
		// A shot that ends with a line is noticed up to one step later than the next line begins
		const long first = std::lround(a.start * 10.0f), second = std::lround(b.start * 10.0f);
		if (first != second) return first < second;
		auto rank = [](const SceneStep& step) { return step.kind == SceneStep::CAMERA ? 0 : step.kind == SceneStep::LINE ? 1 : 2; };
		return rank(a) < rank(b);
	});
	for (auto& type : kenv.levelObjects.categories[CKCinematicNode::CATEGORY].type)
		for (CKObject* object : type.objects)
			if (auto* node = object->dyncast<CKCinematicNode>(); node && node->cnScene.get() == scene && !player.states[node].done && player.states[node].start < 0.0f) add(node, player.states[node]);
	return script;
}

View arthuritis::viewOf(CKCameraBase* camera, float progress)
{
	View view = { camera->kcamPosition, camera->kcamLookAt };
	auto* travelling = camera->dyncast<CKCameraPathTrack>();
	const auto points = pathOf(travelling ? travelling->kcptSpline.get() : nullptr);
	if (points.size() > 1) {
		float left = std::clamp(progress, 0.0f, 1.0f) * lengthOf(points);
		const Vector3 way = view.to - view.from;
		view.from = points.back();
		for (size_t i = 1; i < points.size(); ++i) {
			const float part = (points[i] - points[i - 1]).len3();
			if (left <= part) {
				view.from = points[i - 1] + (points[i] - points[i - 1]) * (part > 1e-4f ? left / part : 0.0f);
				break;
			}
			left -= part;
		}
		view.to = view.from + way;
	}
	if ((view.to - view.from).len3() < 1e-3f) view.to = view.from + Vector3(0.0f, 0.0f, 1.0f);
	return view;
}

const char* arthuritis::cameraKind(CKCameraBase* camera)
{
	switch (camera->getClassID()) {
	case 1: return "Stands still";
	case 4: return "Travels along a path";
	case 5: return "Mosquito flight";
	case 6: return "Stands and turns";
	case 7: return "Follows along a line";
	case 10: return "Follows on a track";
	case 11: return "Shooting";
	case 12: return "Follows behind";
	}
	return "Other";
}

std::vector<CKCameraBase*> arthuritis::camerasOf(KEnvironment& kenv)
{
	std::vector<CKCameraBase*> list;
	for (auto& type : kenv.levelObjects.categories[CKCameraBase::CATEGORY].type)
		for (CKObject* object : type.objects)
			if (auto* camera = object->dyncast<CKCameraBase>()) list.push_back(camera);
	return list;
}
