#define NOMINMAX
#include "SceneWindow.h"
#include "Describe.h"
#include "MapWindow.h"
#include "Names.h"
#include "ThingList.h"

#include "EditorInterface.h"
#include "EditorUI/EditorUtils.h"
#include "KEnvironment.h"
#include "WavDocument.h"
#include "CoreClasses/CKCamera.h"
#include "CoreClasses/CKCinematicNode.h"
#include "CoreClasses/CKHook.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKNode.h"

#include <imgui/imgui.h>
#include <imgui/imgui_internal.h>
#include <fmt/format.h>

#include <algorithm>
#include <cmath>

using namespace EditorUI;
using namespace arthuritis;

namespace {
	struct KindInfo { const char* name; uint32_t color; };
	const KindInfo g_kinds[] = {	// in the order of SceneStep::Kind
		{ "Camera", 0xFFFFC070 }, { "Says", 0xFF80E0FF }, { "Moves", 0xFFA0D0A0 }, { "Walks", 0xFFA0D0A0 }, { "Jumps", 0xFFA0D0A0 }, { "Waits", 0xFFB0B0B0 },
		{ "Film", 0xFFE0A0FF }, { "Picture", 0xFFE0A0FF }, { "Sound", 0xFFFF90D0 }, { "Triggers", 0xFF90A0FF }, { "Lock", 0xFFB0B0B0 }, { "Other", 0xFFB0B0B0 }
	};

	std::string lower(std::string text)
	{
		for (char& c : text) if (c >= 'A' && c <= 'Z') c += 32;
		return text;
	}

	std::string cut(const std::string& text, size_t length)
	{
		if (text.size() <= length) return text;
		size_t end = length;
		while (end && (text[end] & 0xC0) == 0x80) --end;	// not in the middle of a letter
		return text.substr(0, end) + "...";
	}

	std::string seconds(float time) { return std::abs(time - std::round(time)) < 0.05f ? fmt::format("{:.0f} s", time) : fmt::format("{:.1f} s", time); }
	std::string clock(float time) { return fmt::format("{}:{:04.1f}", (int)(time / 60.0f), std::fmod(time, 60.0f)); }

	void setView(Camera& camera, const View& view)
	{
		const Vector3 way = (view.to - view.from).normal();
		const float up = std::asin(std::clamp(way.y, -1.0f, 1.0f));
		camera.position = view.from;
		camera.orientation = { std::clamp(up, -1.57f, 1.57f), std::atan2(-way.x, way.z), 0.0f };
	}

	bool isTravelling(CKCameraBase* camera) { return camera && camera->isSubclassOf<CKCameraPathTrack>(); }

	float shotLength(const SceneScript& script, const SceneStep& step)
	{
		float end = step.end >= 0.0f ? step.end : script.length;
		for (auto& other : script.steps)
			if (other.kind == SceneStep::CAMERA && other.start > step.start) end = std::min(end, other.start);
		return std::max(end - step.start, 0.1f);
	}
}

void SceneWindow::open(CKObject* object)
{
	m_changeTab = m_scroll = true;
	if (auto* scene = object->dyncast<CKCinematicScene>()) m_tab = SCENES, m_scene = scene, m_script = {}, m_version = -1;
	else if (auto* dialogue = object->dyncast<CKSekens>()) m_tab = DIALOGUES, m_dialogue = dialogue;
	else if (auto* camera = object->dyncast<CKCameraBase>()) m_tab = CAMERAS, m_camera = camera;
	show = true;
}

void SceneWindow::readLevel(EditorInterface& ui, MapWindow& map)
{
	KEnvironment& kenv = ui.kenv;
	const bool french = names().useFrench;
	m_speech = readSpeech(kenv, ui.levelNum, m_language);
	m_uses.clear();
	for (auto& rows : m_rows) rows.clear();
	auto nameOf = [&](CKObject* object) { return nameText(kenv, object); };

	std::vector<CKObject*> scenes;
	for (CKObject* object : kenv.levelObjects.getClassType<CKCinematicScene>().objects) scenes.push_back(object);
	auto addUse = [&](const CKObject* what, CKObject* by, std::string text) {
		if (!what) return;
		auto& list = m_uses[what];
		if (std::none_of(list.begin(), list.end(), [&](auto& use) { return use.object == by; })) list.push_back({ by, std::move(text) });
	};
	for (auto& type : kenv.levelObjects.categories[CKCinematicNode::CATEGORY].type)
		for (CKObject* object : type.objects) {
			auto* node = object->dyncast<CKCinematicNode>();
			CKCinematicScene* scene = node ? node->cnScene.get() : nullptr;
			if (!scene) continue;
			if (auto* camera = node->dyncast<CKManageCameraCinematicBloc>()) addUse(camera->ckmccbUnk0.get(), scene, "Cutscene");
			if (auto* talk = node->dyncast<CKSekensorCinematicBloc>()) addUse(talk->sekensRef.get(), scene, "Cutscene");
		}
	for (CKObject* object : kenv.levelObjects.getClassType<CKCameraSector>().objects)
		for (auto& camera : object->cast<CKCameraSector>()->ckcsCameras) addUse(camera.get(), object, "Area");

	for (CKObject* object : scenes) m_rows[SCENES].push_back({ object, sectorOfThing(ui, object), nameOf(object) });
	for (CKObject* object : kenv.levelObjects.getClassType<CKSekens>().objects) {
		Row row = { object, sectorOfThing(ui, object), nameOf(object) };
		for (CKTrigger* trigger : triggersWith(kenv, object, 0x2701)) addUse(object, trigger, "Trigger");
		if (auto it = m_speech.find(object->cast<CKSekens>()); it != m_speech.end())
			for (auto& line : it->second.lines)
				if (!line.text.empty()) {
					if (row.text.empty()) row.text = Voices::speakerName(line.speaker, french) + ": " + line.text;
					row.search += " " + Voices::speakerName(line.speaker, french) + " " + line.text;
				}
		if (!row.text.empty()) {	// the words say more than the name, which is mostly a code
			row.search += " " + row.name;
			std::swap(row.name, row.text);
			row.name = cut(row.name, 70);
		}
		m_rows[DIALOGUES].push_back(std::move(row));
	}
	for (CKCameraBase* camera : camerasOf(kenv)) {
		Row row = { camera, sectorOfThing(ui, camera), nameOf(camera), cameraKind(camera) };
		if (auto it = m_uses.find(camera); it != m_uses.end())
			for (auto& use : it->second) {
				row.search += " " + nameOf(use.object);
				if (!row.sector) row.sector = sectorOfThing(ui, use.object);
			}
		m_rows[CAMERAS].push_back(std::move(row));
	}
	for (auto& rows : m_rows) {
		for (auto& row : rows) row.search = lower(row.name + " " + row.text + row.search);
		std::stable_sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return std::tie(a.sector, a.name) < std::tie(b.sector, b.name); });
	}
	filter();

	// Forget what is gone
	auto isThere = [&](int tab, const void* object) { return std::any_of(m_rows[tab].begin(), m_rows[tab].end(), [&](auto& row) { return row.object == object; }); };
	if (!isThere(SCENES, m_scene)) m_scene = nullptr;
	if (!isThere(DIALOGUES, m_dialogue)) m_dialogue = nullptr;
	if (!isThere(CAMERAS, m_camera)) m_camera = nullptr;
	if (!isThere(CAMERAS, m_shown)) m_shown = nullptr;
	makeScript(ui, map);
}

void SceneWindow::filter()
{
	std::vector<std::string> words;
	for (const char* at = m_search; *at;) {
		const char* end = at;
		while (*end && *end != ' ') ++end;
		if (end != at) words.push_back(lower(std::string(at, end)));
		at = *end ? end + 1 : end;
	}
	for (int tab = 0; tab < 3; ++tab) {
		m_found[tab].clear();
		for (int i = 0; i < (int)m_rows[tab].size(); ++i)
			if (std::all_of(words.begin(), words.end(), [&](auto& word) { return m_rows[tab][i].search.find(word) != std::string::npos; })) m_found[tab].push_back(i);
	}
}

void SceneWindow::makeScript(EditorInterface& ui, MapWindow& map)
{
	m_script = m_scene ? scriptOf(ui.kenv, m_scene, m_speech) : SceneScript();
	m_texts.clear();
	for (auto& step : m_script.steps) m_texts.push_back(textOf(ui, map, step));
	m_pointed = -1;
}

std::string SceneWindow::textOf(EditorInterface& ui, MapWindow& map, const SceneStep& step)
{
	const bool french = names().useFrench;
	const std::string who = step.actor ? nameOfAny(ui, step.actor) : "";
	const std::string somebody = who.empty() ? "Someone" : who;
	const float length = step.end >= 0.0f ? step.end - step.start : -1.0f;
	const std::string about = length < 0.0f ? "" : step.about ? ", about " + seconds(length) : ", " + seconds(length);
	// The line that ends this step
	std::string until;
	if (step.dialogue && step.kind != SceneStep::LINE) {
		if (auto it = m_speech.find(step.dialogue); it != m_speech.end() && step.line < (int)it->second.lines.size() && !it->second.lines[step.line].text.empty()) {
			const auto& text = it->second.lines[step.line].text;
			until = "until \"" + (text.size() > 44 ? "..." + text.substr(text.find(' ', text.size() - 40) == std::string::npos ? text.size() - 30 : text.find(' ', text.size() - 40) + 1) : text) + "\"";
		}
		else until = "until the talking is over";
	}
	switch (step.kind) {
	case SceneStep::CAMERA: {
		std::string text = step.camera ? nameText(ui.kenv, step.camera) : "No camera";
		text += step.glide > 0.0f ? ": glides there in " + seconds(step.glide) : ": cut";
		if (step.camera && std::string(cameraKind(step.camera)) != "Stands still") text += ", " + lower(cameraKind(step.camera));
		if (!who.empty()) text += ", looks at " + who;
		if (!until.empty()) text += ", " + until;
		else if (step.end < 0.0f) text += ", stays";
		return text;
	}
	case SceneStep::LINE: {
		auto it = m_speech.find(step.dialogue);
		if (it == m_speech.end() || step.line >= (int)it->second.lines.size()) return "A dialogue";
		auto& line = it->second.lines[step.line];
		const size_t versions = it->second.recordings.size();
		return Voices::speakerName(line.speaker, french) + ": " + line.text + (versions > 1 ? fmt::format("  (1 of {} versions)", versions) : "");
	}
	case SceneStep::ANIMATION: return somebody + " does animation " + std::to_string(step.node->cast<CKPlayAnimCinematicBloc>()->paAnimIndex) + (until.empty() ? about : ", " + until);
	case SceneStep::WALK: return somebody + " walks" + (until.empty() ? about : ", " + until);
	case SceneStep::TELEPORT: return somebody + " jumps to another place";
	case SceneStep::PAUSE: return seconds(step.node->cast<CKPauseCinematicBloc>()->duration);
	case SceneStep::FILM: return "A film is shown";
	case SceneStep::PICTURE: return "A picture is shown";
	case SceneStep::SOUND: return "A sound";
	case SceneStep::EVENT: {
		// Its triggers, and what they change
		std::vector<std::string> names;
		for (auto& data : step.node->cast<CKStartEventCinematicBloc>()->seEvtNode.enx2.datas) {
			auto* event = data.get() ? std::get_if<CKComparedData::CmpDataEventNode>(&data->cmpdatValue) : nullptr;
			if (!event || !event->cmpdatT2Trigger) continue;
			for (auto& action : event->cmpdatT2Trigger->actions) {
				CKObject* target = action.target.bound ? action.target.get() : nullptr;
				if (!target) continue;
				std::string name = target->isSubclassOf<CKCinematicNode>() ? "steps of a cutscene" : nameOfAny(ui, target);
				if (!name.empty() && std::find(names.begin(), names.end(), name) == names.end()) names.push_back(std::move(name));
			}
		}
		std::string text;
		for (size_t i = 0; i < names.size() && i < 4; ++i) text += (i ? ", " : "Changes ") + names[i];
		if (names.size() > 4) text += fmt::format(" and {} more", names.size() - 4);
		return text.empty() ? "Nothing that the editor knows" : text;
	}
	case SceneStep::LOCK: return "Locks or unlocks something";
	}
	return (who.empty() ? "" : who + ": ") + step.node->getClassName() + about;
}

void SceneWindow::leave(EditorInterface& ui, CKObject* towards)
{
	if (!m_away) {
		m_away = true;
		m_position = ui.camera.position;
		m_orientation = ui.camera.orientation;
		m_sectors = ui.shownSectors;
	}
	// Show its sector too. Nothing is hidden
	if (const int sector = towards ? sectorOfThing(ui, towards) : 0; sector > 0 && sector < (int)ui.shownSectors.size()) ui.shownSectors[sector] = true;
}

void SceneWindow::lookThrough(EditorInterface& ui, CKCameraBase* camera, float progress)
{
	CKObject* place = camera;
	if (!sectorOfThing(ui, camera))
		if (auto it = m_uses.find(camera); it != m_uses.end() && !it->second.empty()) place = it->second[0].object;
	leave(ui, place);
	setView(ui.camera, viewOf(camera, progress));
	m_shown = camera;
}

void SceneWindow::stop(EditorInterface& ui)
{
	if (m_playing) EditorUI::StopSnd();
	m_playing = false;
	m_shown = nullptr;
	if (!m_away) return;
	m_away = false;
	ui.camera.position = m_position;
	ui.camera.orientation = m_orientation;
	if (ui.shownSectors.size() == m_sectors.size()) ui.shownSectors = m_sectors;
}

void SceneWindow::playVoice(VoiceLine line)
{
	m_message.clear();
	EditorUI::StopSnd();
	WavDocument sound;
	if (line.file.empty() || !readVoice(line, sound)) {
		m_message = "There is no voice for this.";
		return;
	}
	EditorUI::PlaySnd(sound);
}

void SceneWindow::playScene(EditorInterface& ui)
{
	if (!m_scene || m_script.steps.empty()) return;
	EditorUI::StopSnd();
	leave(ui, m_scene);
	m_playing = true;
	m_time = 0.0f;
	m_shot = -1;
	m_talk = 0;
	m_last = std::chrono::steady_clock::now();
}

void SceneWindow::playStep(EditorInterface& ui)
{
	if (!m_playing) return;
	const auto now = std::chrono::steady_clock::now();
	m_time += std::min(std::chrono::duration<float>(now - m_last).count(), 0.5f) * speed;
	m_last = now;
	if (m_time >= m_script.length) {
		stop(ui);
		return;
	}
	while (m_talk < m_script.talks.size() && m_script.talks[m_talk].start <= m_time) {
		auto it = m_speech.find(m_script.talks[m_talk++].dialogue);
		if (it != m_speech.end() && !it->second.recordings.empty()) playVoice(it->second.recordings[0]);
	}
	int shot = -1;
	for (int i = 0; i < (int)m_script.steps.size(); ++i)
		if (auto& step = m_script.steps[i]; step.kind == SceneStep::CAMERA && step.camera && step.start >= 0.0f && step.start <= m_time) shot = i;
	if (shot == -1) return;
	const SceneStep& step = m_script.steps[shot];
	if (shot != std::exchange(m_shot, shot)) {
		m_before = { ui.camera.position, ui.camera.position + ui.camera.direction };
		leave(ui, step.camera);
	}
	const float time = m_time - step.start;
	View view = viewOf(step.camera, isTravelling(step.camera) ? time / shotLength(m_script, step) : 0.0f);
	if (Vector3 place; step.camera->getClassID() != 1 && step.actor && placeOfThing(step.actor, place) && (place - view.from).len3() > 0.5f) view.to = place + Vector3(0.0f, 1.0f, 0.0f);
	if (time < step.glide) {	// starts and ends gently
		float part = time / step.glide;
		part = part * part * (3.0f - 2.0f * part);
		const Vector3 from = (m_before.to - m_before.from).normal(), to = (view.to - view.from).normal();
		view.from = m_before.from + (view.from - m_before.from) * part;
		Vector3 way = from + (to - from) * part;
		if (way.len3() < 0.01f) way = to;
		view.to = view.from + way;
	}
	setView(ui.camera, view);
	m_shown = step.camera;
}

void SceneWindow::choose(EditorInterface& ui, MapWindow& map, CKObject* object)
{
	if (m_playing) stop(ui);
	if (auto* scene = object->dyncast<CKCinematicScene>()) {
		m_scene = scene;
		makeScript(ui, map);
	}
	else if (auto* dialogue = object->dyncast<CKSekens>()) m_dialogue = dialogue;
	else if (auto* camera = object->dyncast<CKCameraBase>()) m_camera = camera;
	m_message.clear();
}

void SceneWindow::window(EditorInterface& ui, MapWindow& map)
{
	const bool newLevel = std::exchange(m_levelLoads, (int)ui.levelLoads) != (int)ui.levelLoads;
	if (newLevel || !ui.kenv.levelLoaded) {	// everything is gone
		if (m_playing) EditorUI::StopSnd();
		m_playing = m_away = false;
		m_scene = nullptr, m_dialogue = nullptr, m_camera = m_shown = nullptr, m_followed = nullptr;
		m_script = {};
		m_texts.clear();
		m_speech.clear();
		m_uses.clear();
		for (auto& rows : m_rows) rows.clear();
		for (auto& found : m_found) found.clear();
		m_version = -1;
	}
	if (!show) {
		if (m_away || m_playing) stop(ui);
		m_version = -1;		// the list is made again when the window opens
		return;
	}
	if (m_playing) {
		if (m_version != map.logic.version()) m_version = map.logic.version(), readLevel(ui, map);	// somebody else may have removed a camera
		playStep(ui);
		drawPlayer(ui);
		return;
	}
	ImGui::SetNextWindowPos({ 10.0f, 105.0f }, ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize({ 620.0f, 585.0f }, ImGuiCond_FirstUseEver);
	const bool visible = ImGui::Begin("Cutscenes and cameras###Scenes", &show);
	if (!ui.kenv.levelLoaded || ui.kenv.version != KEnvironment::KVERSION_ARTHUR) {
		if (visible) ImGui::TextUnformatted("Open a level first.");
		ImGui::End();
		return;
	}
	if (m_version != map.logic.version() || m_french != names().useFrench) {
		m_version = map.logic.version();
		m_french = names().useFrench;
		readLevel(ui, map);
	}
	// What is selected in the other windows is shown here too
	if (CKObject* selected = map.selected(); selected != m_followed) {
		m_followed = selected;
		if (selected)
			for (int tab = 0; tab < 3; ++tab)
				if (std::any_of(m_rows[tab].begin(), m_rows[tab].end(), [&](auto& row) { return row.object == selected; }) && selected != m_scene && selected != m_dialogue && selected != m_camera) {
					m_tab = (Tab)tab;
					m_changeTab = m_scroll = true;
					choose(ui, map, selected);
				}
	}
	if (visible) {
		ImGui::BeginChild("list", { 222.0f, 0.0f }, ImGuiChildFlags_ResizeX);
		drawList(ui, map);
		ImGui::EndChild();
		ImGui::SameLine();
		ImGui::BeginChild("content");
		if (m_away) {
			if (ImGui::Button("Back to my view")) stop(ui);
			if (m_shown) {
				ImGui::SameLine();
				ImGui::AlignTextToFramePadding();
				ImGui::Text("You are looking through: %s", nameText(ui.kenv, m_shown).c_str());
			}
		}
		if (m_tab == SCENES) drawScene(ui, map);
		else if (m_tab == DIALOGUES) drawDialogue(ui, map);
		else drawCamera(ui, map);
		if (!m_message.empty()) ImGui::TextDisabled("%s", m_message.c_str());
		ImGui::EndChild();
	}
	ImGui::End();
	if (m_marks && visible) drawMarks(ui);
}

void SceneWindow::drawList(EditorInterface& ui, MapWindow& map)
{
	ImGui::SetNextItemWidth(-1.0f);
	if (ImGui::InputTextWithHint("##search", m_tab == DIALOGUES ? "Search for words or names" : "Search", m_search, sizeof(m_search))) filter();
	static const char* const titles[] = { "Cutscenes", "Dialogues", "Cameras" };
	if (ImGui::BeginTabBar("tabs")) {
		const Tab wanted = m_tab;
		for (int tab = 0; tab < 3; ++tab)
			if (ImGui::BeginTabItem(titles[tab], nullptr, m_changeTab && wanted == tab ? ImGuiTabItemFlags_SetSelected : 0)) {
				if (!m_changeTab) m_tab = (Tab)tab;
				ImGui::EndTabItem();
			}
		m_changeTab = false;
		ImGui::EndTabBar();
	}
	if (!ImGui::BeginChild("rows")) {
		ImGui::EndChild();
		return;
	}
	const auto& rows = m_rows[m_tab];
	const auto& found = m_found[m_tab];
	const void* chosen = m_tab == SCENES ? (const void*)m_scene : m_tab == DIALOGUES ? (const void*)m_dialogue : m_camera;
	if (found.empty()) ImGui::TextDisabled(rows.empty() ? "This level has none." : "Nothing found.");
	// A heading for every sector
	struct Line { int row, sector; };
	std::vector<Line> lines;
	for (int index : found) {
		if (lines.empty() || rows[index].sector != lines.back().sector) lines.push_back({ -1, rows[index].sector });
		lines.push_back({ index, rows[index].sector });
	}
	ImGuiListClipper clipper;
	clipper.Begin((int)lines.size(), ImGui::GetTextLineHeightWithSpacing());
	if (m_scroll)
		for (int i = 0; i < (int)lines.size(); ++i)
			if (lines[i].row != -1 && rows[lines[i].row].object == chosen) clipper.IncludeItemByIndex(i);
	CKObject* clicked = nullptr;
	while (clipper.Step())
		for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
			if (lines[i].row == -1) {
				ImGui::TextDisabled("%s", lines[i].sector > 0 ? fmt::format("Sector {}", lines[i].sector).c_str() : "Whole level");
				continue;
			}
			const Row& row = rows[lines[i].row];
			ImGui::PushID(row.object);
			if (ImGui::Selectable(("  " + row.name).c_str(), row.object == chosen)) clicked = row.object;
			if (!row.text.empty()) ImGui::SetItemTooltip("%s", row.text.c_str());
			if (m_scroll && row.object == chosen) ImGui::SetScrollHereY(), m_scroll = false;
			ImGui::PopID();
		}
	ImGui::EndChild();
	if (clicked) {
		choose(ui, map, clicked);
		if (m_tab != CAMERAS) {
			map.selectAny(ui, clicked);
			m_followed = map.selected();
		}
	}
}

void SceneWindow::drawUses(EditorInterface& ui, MapWindow& map, const CKObject* object, const char* title)
{
	ImGui::SeparatorText(title);
	auto it = m_uses.find(object);
	if (it == m_uses.end()) {
		ImGui::TextDisabled("Nothing that the editor knows.");
		return;
	}
	CKObject* clicked = nullptr;
	for (auto& use : it->second) {
		ImGui::PushID(use.object);
		ImGui::TextDisabled("%s:", use.text.c_str());
		ImGui::SameLine();
		if (ImGui::TextLink(nameText(ui.kenv, use.object).c_str())) clicked = use.object;
		ImGui::PopID();
	}
	if (!clicked) return;
	if (clicked->isSubclassOf<CKCinematicScene>()) {
		m_tab = SCENES;
		m_changeTab = m_scroll = true;
		choose(ui, map, clicked);
	}
	map.selectAny(ui, clicked);
	m_followed = map.selected();
}

void SceneWindow::drawScene(EditorInterface& ui, MapWindow& map)
{
	if (!m_scene) {
		ImGui::TextWrapped("Choose a cutscene on the left. You will see what happens in it, step by step.");
		return;
	}
	ImGui::BeginDisabled(m_script.steps.empty());
	if (ImGui::Button("Play")) playScene(ui);
	ImGui::EndDisabled();
	ImGui::SetItemTooltip("Shows it through its cameras, with the voices. The characters do not move.\nYour view comes back at the end.");
	ImGui::SameLine();
	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted(m_script.repeats ? "Repeats itself" : ("About " + clock(m_script.length)).c_str());
	ImGui::Checkbox("Only cameras and voices", &m_onlyMain);
	ImGui::SameLine();
	ImGui::Checkbox("Show cameras", &m_marks);
	ImGui::SetItemTooltip("Numbers in the level show where the cameras stand, and lines where they look.");

	ImGui::TextDisabled("Started by:");
	if (m_script.starters.empty()) {
		ImGui::SameLine();
		ImGui::TextDisabled("no trigger");
	}
	CKObject* clicked = nullptr;
	for (size_t i = 0; i < m_script.starters.size() && i < 3; ++i) {
		ImGui::SameLine();
		ImGui::PushID((int)i);
		if (ImGui::TextLink(nameText(ui.kenv, m_script.starters[i]).c_str())) clicked = m_script.starters[i];
		ImGui::PopID();
	}
	if (m_script.starters.size() > 3) ImGui::SameLine(), ImGui::TextDisabled("and %d more", (int)m_script.starters.size() - 3);

	int pointed = -1, number = 0, look = -1, listen = -1;
	if (ImGui::BeginTable("steps", 4, ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV)) {
		ImGui::TableSetupScrollFreeze(0, 1);
		ImGui::TableSetupColumn("Time", ImGuiTableColumnFlags_WidthFixed, 52.0f);
		ImGui::TableSetupColumn("What", ImGuiTableColumnFlags_WidthFixed, 74.0f);
		ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
		ImGui::TableSetupColumn("##buttons", ImGuiTableColumnFlags_WidthFixed, 46.0f);
		ImGui::TableHeadersRow();
		bool separated = false;
		size_t wait = 0;
		for (int i = 0; i < (int)m_script.steps.size(); ++i) {
			const SceneStep& step = m_script.steps[i];
			if (step.kind == SceneStep::CAMERA) ++number;
			if (m_onlyMain && step.kind != SceneStep::CAMERA && step.kind != SceneStep::LINE) continue;
			for (; wait < m_script.waits.size() && (step.start < 0.0f || step.start >= m_script.waits[wait].time - 0.001f); ++wait) {
				ImGui::PushID((int)wait);
				ImGui::TableNextRow(0, 0.0f);
				ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, 0xFF303050);
				ImGui::TableSetColumnIndex(1);
				ImGui::TextDisabled("Waits for");
				ImGui::TableNextColumn();
				if (ImGui::TextLink(nameText(ui.kenv, m_script.waits[wait].trigger).c_str())) clicked = m_script.waits[wait].trigger;
				ImGui::SetItemTooltip("The cutscene goes on when this trigger fires.\nThe times below are as if that happens at once.");
				ImGui::PopID();
			}
			if (step.start < 0.0f && !separated) {
				separated = true;
				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(2);
				ImGui::TextDisabled("Only sometimes, or never:");
			}
			ImGui::PushID(i);
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			if (step.start >= 0.0f) ImGui::TextDisabled("%s", clock(step.start).c_str());
			ImGui::TableNextColumn();
			ImGui::PushStyleColor(ImGuiCol_Text, g_kinds[step.kind].color);
			if (step.kind == SceneStep::CAMERA) ImGui::Text("Camera %d", number);
			else ImGui::TextUnformatted(g_kinds[step.kind].name);
			ImGui::PopStyleColor();
			ImGui::TableNextColumn();
			ImGui::PushTextWrapPos(0.0f);
			ImGui::TextUnformatted(m_texts[i].c_str());
			if (step.start < 0.0f && step.by) {
				ImGui::TextDisabled("when:");
				ImGui::SameLine();
				if (ImGui::TextLink(nameText(ui.kenv, step.by).c_str())) clicked = step.by;
			}
			ImGui::PopTextWrapPos();
			ImGui::TableNextColumn();
			if (step.kind == SceneStep::CAMERA && step.camera) {
				if (ImGui::SmallButton("Look")) look = i;
				ImGui::SetItemTooltip("Look through this camera");
			}
			if (step.kind == SceneStep::LINE && step.start >= 0.0f) {
				if (ImGui::SmallButton("Play")) listen = i;
				ImGui::SetItemTooltip("Listen to this line");
			}
			if (ImGui::TableGetHoveredRow() == ImGui::TableGetRowIndex()) pointed = i;
			ImGui::PopID();
		}
		ImGui::EndTable();
	}
	m_pointed = pointed;
	if (look != -1) lookThrough(ui, m_script.steps[look].camera);
	if (listen != -1) {
		auto& speech = m_speech[m_script.steps[listen].dialogue];
		auto& line = speech.lines[m_script.steps[listen].line];
		if (line.version < (int)speech.recordings.size()) {
			VoiceLine voice = speech.recordings[line.version];
			voice.start = line.start;
			voice.end = line.start + line.length;
			playVoice(voice);
		}
	}
	if (clicked) {
		map.selectAny(ui, clicked);
		m_followed = map.selected();
	}
}

void SceneWindow::drawDialogue(EditorInterface& ui, MapWindow& map)
{
	if (!m_dialogue) {
		ImGui::TextWrapped("Choose a dialogue on the left. You will see who says what, and what starts it.");
		return;
	}
	auto it = m_speech.find(m_dialogue);
	if (it == m_speech.end()) return;
	const Speech& speech = it->second;
	for (int version = 0; version < (int)speech.recordings.size(); ++version) {
		ImGui::PushID(version);
		if (speech.recordings.size() > 1) ImGui::SeparatorText(fmt::format("Version {}", version + 1).c_str());
		if (ImGui::Button("Play all")) playVoice(speech.recordings[version]);
		ImGui::SameLine();
		if (ImGui::Button("Stop")) EditorUI::StopSnd();
		ImGui::SameLine();
		ImGui::AlignTextToFramePadding();
		ImGui::TextUnformatted(seconds(speech.recordings[version].length).c_str());
		if (ImGui::BeginTable("lines", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV)) {
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 52.0f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 135.0f);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 46.0f);
			for (size_t i = 0; i < speech.lines.size(); ++i) {
				auto& line = speech.lines[i];
				if (line.version != version || line.text.empty()) continue;
				ImGui::PushID((int)i);
				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				ImGui::TextDisabled("%s", clock(line.start).c_str());
				ImGui::TableNextColumn();
				ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(g_kinds[SceneStep::LINE].color), "%s", Voices::speakerName(line.speaker, names().useFrench).c_str());
				ImGui::TableNextColumn();
				ImGui::TextWrapped("%s", line.text.c_str());
				ImGui::TableNextColumn();
				if (ImGui::SmallButton("Play")) {
					VoiceLine voice = speech.recordings[version];
					voice.start = line.start;
					voice.end = line.start + line.length;
					playVoice(voice);
				}
				ImGui::PopID();
			}
			ImGui::EndTable();
		}
		ImGui::PopID();
	}
	drawUses(ui, map, m_dialogue, "Started by");
}

void SceneWindow::drawCamera(EditorInterface& ui, MapWindow& map)
{
	if (!m_camera) {
		ImGui::TextWrapped("Choose a camera on the left. You can look through it, and see where it is used.");
		return;
	}
	ImGui::TextUnformatted(nameText(ui.kenv, m_camera).c_str());
	ImGui::TextDisabled("%s", cameraKind(m_camera));
	if (ImGui::Button("Look through it")) lookThrough(ui, m_camera);
	ImGui::SameLine();
	ImGui::Checkbox("Show it in the level", &m_marks);
	drawUses(ui, map, m_camera, "Used by");
}

void SceneWindow::drawPlayer(EditorInterface& ui)
{
	if (!m_playing) return;
	const ImGuiViewport* screen = ImGui::GetMainViewport();
	const float width = std::min(760.0f, screen->Size.x - 20.0f);
	ImGui::SetNextWindowPos({ screen->Pos.x + screen->Size.x * 0.5f, screen->Pos.y + screen->Size.y - 34.0f }, ImGuiCond_Always, { 0.5f, 1.0f });
	ImGui::SetNextWindowSizeConstraints({ width, 0.0f }, { width, 300.0f });
	ImGui::SetNextWindowViewport(screen->ID);
	if (ImGui::Begin("##player", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoFocusOnAppearing)) {
		const bool pressed = ImGui::Button("Stop");
		ImGui::SameLine();
		ImGui::AlignTextToFramePadding();
		ImGui::Text("%s of %s", clock(m_time).c_str(), clock(m_script.length).c_str());
		int number = 0;
		for (int i = 0; i <= m_shot; ++i) number += m_script.steps[i].kind == SceneStep::CAMERA;
		if (m_shot != -1) {
			ImGui::SameLine(0.0f, 20.0f);
			ImGui::TextDisabled("Camera %d", number);
		}
		ImGui::SameLine();
		ImGui::ProgressBar(m_time / std::max(m_script.length, 0.1f), { -1.0f, 0.0f }, "");
		// What is said and done at this moment
		for (int i = 0; i < (int)m_script.steps.size(); ++i) {
			const SceneStep& step = m_script.steps[i];
			if (step.kind == SceneStep::CAMERA || step.start < 0.0f || step.start > m_time) continue;
			if (step.end >= 0.0f ? m_time >= std::max(step.end, step.start + 0.7f) : step.start + 3.0f < m_time) continue;	// short ones can still be read
			if (step.kind == SceneStep::LINE) ImGui::TextWrapped("%s", m_texts[i].c_str());
			else ImGui::TextDisabled("%s: %s", g_kinds[step.kind].name, m_texts[i].c_str());
		}
		if (pressed) stop(ui);
	}
	ImGui::End();
}

// Numbers where the cameras stand, and lines to where they look
void SceneWindow::drawMarks(EditorInterface& ui)
{
	struct Mark { View view; std::string text; bool bright; };
	std::vector<Mark> marks;
	if (m_tab == SCENES) {
		int number = 0;
		for (int i = 0; i < (int)m_script.steps.size(); ++i) {
			const SceneStep& step = m_script.steps[i];
			if (step.kind != SceneStep::CAMERA) continue;
			++number;
			if (!step.camera) continue;
			const View view = viewOf(step.camera);
			// Several shots can use the same camera
			auto same = std::find_if(marks.begin(), marks.end(), [&](auto& mark) { return (mark.view.from - view.from).len3() < 0.05f && (mark.view.to - view.to).len3() < 0.05f; });
			if (same != marks.end()) same->text += ", " + std::to_string(number), same->bright |= i == m_pointed;
			else marks.push_back({ view, std::to_string(number), i == m_pointed });
		}
	}
	else if (m_tab == CAMERAS && m_camera) marks.push_back({ viewOf(m_camera), "Camera", true });

	const ImVec2 screen = ImGui::GetMainViewport()->Size, corner = ImGui::GetMainViewport()->Pos;
	ImDrawList* draw = ImGui::GetBackgroundDrawList(ImGui::GetMainViewport());
	const Matrix& m = ui.camera.sceneMatrix;
	auto project = [&](const Vector3& p, float& w) {
		const float x = p.x * m._11 + p.y * m._21 + p.z * m._31 + m._41, y = p.x * m._12 + p.y * m._22 + p.z * m._32 + m._42;
		w = p.x * m._14 + p.y * m._24 + p.z * m._34 + m._44;
		return ImVec2(corner.x + (x / w + 1.0f) * 0.5f * screen.x, corner.y + (1.0f - y / w) * 0.5f * screen.y);
	};
	for (auto& mark : marks) {
		const Vector3 way = (mark.view.to - mark.view.from).normal();
		float near = 0.0f, far = 0.0f;
		const ImVec2 at = project(mark.view.from, near), end = project(mark.view.from + way * 2.0f, far);
		if (near < 0.3f) continue;
		const uint32_t color = mark.bright ? 0xFF40FFFF : 0xFFFFC070;
		if (far > 0.3f) {
			draw->AddLine(at, end, 0x90000000, 4.5f);
			draw->AddLine(at, end, color, 2.0f);
		}
		const ImVec2 size = ImGui::CalcTextSize(mark.text.c_str());
		const float half = std::max(size.x * 0.5f + 5.0f, 10.0f);
		draw->AddRectFilled({ at.x - half, at.y - 10.0f }, { at.x + half, at.y + 10.0f }, 0xE0000000, 10.0f);
		draw->AddRect({ at.x - half, at.y - 10.0f }, { at.x + half, at.y + 10.0f }, color, 10.0f, 0, mark.bright ? 2.5f : 1.5f);
		draw->AddText({ at.x - size.x * 0.5f, at.y - size.y * 0.5f }, color, mark.text.c_str());
	}
}
