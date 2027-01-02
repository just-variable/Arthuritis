#include "VoiceWindow.h"

#include "Names.h"

#include "EditorInterface.h"
#include "EditorUI/EditorUtils.h"
#include "GuiUtils.h"
#include "KEnvironment.h"

#include <fmt/format.h>
#include <imgui/imgui.h>

#include <algorithm>
#include <map>
#include <set>

using namespace arthuritis;
using EditorUI::EditorInterface;

static std::string lowerCase(const std::string& text)
{
	std::wstring wide = GuiUtils::utf8ToWchar(text);
	for (wchar_t& c : wide) c = towlower(c);
	return GuiUtils::wcharToUtf8(wide);
}

static std::string sectorsText(const VoiceLine& line)
{
	if (line.sectors.empty()) return "Whole level";
	std::string text;
	for (int sector : line.sectors) text += (text.empty() ? "" : ", ") + std::to_string(sector);
	return text;
}

void VoiceWindow::window(EditorInterface& ui)
{
	if (!show) return;
	ImGui::SetNextWindowPos({ 60.0f, 110.0f }, ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize({ 1100.0f, 560.0f }, ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSizeConstraints({ 800.0f, 280.0f }, { 10000.0f, 10000.0f });
	ImGui::SetNextWindowBgAlpha(1.0f);
	if (!ImGui::Begin("Voice lines", &show)) {
		ImGui::End();
		return;
	}
	if (m_started && m_game != ui.kenv.gamePath) m_started = m_read = false;
	if (!m_started) {
		m_voices.start(ui.kenv);
		m_groups.load();
		m_game = ui.kenv.gamePath;
		m_started = true;
		m_playing = m_lastClicked = -1;
	}
	else if (!m_read) {
		m_read = !m_voices.step(ui.kenv);
		if (m_read) {
			m_selected.assign(m_voices.lines.size(), 0);
			filter();
		}
	}
	if (!m_read) {
		const int count = std::max(m_voices.levelCount(), 1);
		ImGui::TextUnformatted("Reading the voices of all levels. This is only needed once.");
		ImGui::ProgressBar((float)m_voices.levelsRead() / count, { 320.0f, 0.0f }, m_voices.nextLevel() == -1 ? "" : fmt::format("Level {}", m_voices.nextLevel()).c_str());
	}
	else if (m_voices.lines.empty() && m_voices.levelCount() == 0)
		ImGui::TextUnformatted("There are no voices in the game folder.");
	else {
		filters(ui);
		exportButtons(ui);
		table();
	}
	ImGui::End();
}

void VoiceWindow::filters(EditorInterface& ui)
{
	const bool french = names().useFrench;
	bool changed = false;
	auto combo = [&](const char* label, float width, int& value, const std::vector<std::pair<int, std::string>>& choices) {
		auto now = std::find_if(choices.begin(), choices.end(), [&](auto& c) { return c.first == value; });
		if (now == choices.end()) {
			now = choices.begin();
			value = now->first;
			changed = true;
		}
		ImGui::SetNextItemWidth(width);
		if (ImGui::BeginCombo(label, now->second.c_str(), ImGuiComboFlags_HeightLarge)) {
			for (auto& [number, text] : choices)
				if (ImGui::Selectable((text + "##" + std::to_string(number)).c_str(), number == value) && number != value) {
					value = number;
					changed = true;
				}
			ImGui::EndCombo();
		}
		ImGui::SameLine();
	};

	std::map<int, int> speakers;
	std::map<int, int> groups;
	std::set<int> levels, sectors;
	for (auto& line : m_voices.lines) {
		levels.insert(line.level);
		if (m_level != ALL && line.level != m_level) continue;
		++speakers[line.speaker];
		sectors.insert(line.sectors.begin(), line.sectors.end());
		if (m_speaker == ALL || line.speaker == m_speaker) ++groups[m_groups.of(line)];
	}
	// The ones who speak most come first
	std::vector<std::pair<int, std::string>> choices = { { ALL, "All characters" } };
	std::vector<std::pair<int, int>> sorted;
	for (auto& [speaker, count] : speakers) sorted.push_back({ -count, speaker });
	std::sort(sorted.begin(), sorted.end());
	for (auto& [count, speaker] : sorted) choices.push_back({ speaker, fmt::format("{} ({})", Voices::speakerName(speaker, french), -count) });
	combo("##character", 210.0f, m_speaker, choices);

	choices = { { ALL, "All groups" }, { VoiceGroups::NONE, "No group" } };
	for (auto& group : m_groups.all()) choices.push_back({ group.id, fmt::format("{} ({})", group.name, groups[group.id]) });
	combo("##group", 130.0f, m_group, choices);

	choices = { { ALL, "All levels" } };
	for (int level : levels) choices.push_back({ level, fmt::format("Level {}", level) });
	combo("##level", 110.0f, m_level, choices);

	choices = { { ALL, "All sectors" }, { 0, "Whole level" } };
	for (int sector : sectors) choices.push_back({ sector, fmt::format("Sector {}", sector) });
	combo("##sector", 120.0f, m_sector, choices);
	if (ImGui::IsItemHovered()) ImGui::SetTooltip("Whole level: lines that can be heard anywhere, such as in fights.");

	choices.clear();
	for (auto& language : Voices::languages()) choices.push_back({ language.number, language.name });
	int language = m_voices.language();
	bool other = false;
	std::swap(changed, other);
	combo("##language", 100.0f, language, choices);
	std::swap(changed, other);
	if (other) {
		EditorUI::StopSnd();
		const size_t before = m_voices.lines.size();
		m_voices.setLanguage(ui.kenv, language);
		// The same recordings in another language, so what was selected stays selected
		if (m_voices.lines.size() != before) m_selected.assign(m_voices.lines.size(), 0);
		m_playing = m_lastClicked = -1;
		changed = true;
	}

	ImGui::SetNextItemWidth(std::max(120.0f, ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize("Hide repeats").x - 45.0f));
	changed |= ImGui::InputTextWithHint("##search", "Search in the text", (char*)m_search.c_str(), m_search.capacity() + 1, ImGuiInputTextFlags_CallbackResize, GuiUtils::IGStdStringInputCallback, &m_search);
	ImGui::SameLine();
	changed |= ImGui::Checkbox("Hide repeats", &m_once);
	ImGui::SetItemTooltip("Many lines are in several levels. This shows each of them only once.");
	if (changed) filter();
}

void VoiceWindow::filter()
{
	m_shown.clear();
	m_lastClicked = -1;
	const std::string search = lowerCase(m_search.c_str());
	std::set<std::pair<int, std::string>> seen;
	for (int i = 0; i < (int)m_voices.lines.size(); ++i) {
		auto& line = m_voices.lines[i];
		if (m_level != ALL && line.level != m_level) continue;
		if (m_speaker != ALL && line.speaker != m_speaker) continue;
		if (m_group != ALL && m_groups.of(line) != m_group) continue;
		if (m_sector == 0 && !line.sectors.empty()) continue;
		if (m_sector > 0 && std::find(line.sectors.begin(), line.sectors.end(), m_sector) == line.sectors.end()) continue;
		if (!search.empty() && lowerCase(line.text).find(search) == std::string::npos) continue;
		if (m_once && !seen.insert({ line.speaker, line.text }).second) continue;
		m_shown.push_back(i);
	}
}

void VoiceWindow::play(int number)
{
	EditorUI::StopSnd();
	m_playing = -1;
	m_message.clear();
	WavDocument sound;
	if (!readVoice(m_voices.lines[number], sound)) {
		m_message = "This line could not be read.";
		return;
	}
	EditorUI::PlaySnd(sound);
	if (EditorUI::IsSndPlaying()) m_playing = number;
	else m_message = "Windows has no speakers or headphones to play this.";
}

bool VoiceWindow::groupButton(const VoiceLine& line)
{
	const int now = m_groups.of(line);
	int chosen = now;
	bool listChanged = false;
	if (ImGui::Button("Group", { -1.0f, 0.0f })) {
		m_naming = false;
		m_newGroup.clear();
		ImGui::OpenPopup("groups");
	}
	ImGui::SetItemTooltip("Puts this line into a group, such as \"Angry\".");
	ImGui::SetNextWindowPos({ ImGui::GetItemRectMin().x, ImGui::GetItemRectMax().y }, ImGuiCond_Appearing);
	ImGui::SetNextWindowSizeConstraints({ 190.0f, 0.0f }, { 400.0f, 420.0f });
	if (!ImGui::BeginPopup("groups")) return false;

	if (ImGui::MenuItem("No group", nullptr, now == VoiceGroups::NONE)) chosen = VoiceGroups::NONE;
	int unwanted = VoiceGroups::NONE;
	for (auto& group : m_groups.all()) {
		ImGui::PushID(group.id);
		const bool empty = m_groups.isEmpty(group.id);
		if (empty) {
			if (ImGui::SmallButton("x")) unwanted = group.id;
			ImGui::SetItemTooltip("Removes this group. No line is in it.");
			ImGui::SameLine();
		}
		if (ImGui::MenuItem(group.name.c_str(), nullptr, now == group.id)) chosen = group.id;
		ImGui::PopID();
	}
	if (unwanted != VoiceGroups::NONE) {
		m_groups.removeEmpty(unwanted);
		listChanged = true;
	}
	ImGui::Separator();
	if (!m_naming) {
		if (ImGui::Button("+", { -1.0f, 0.0f })) m_naming = true;
		ImGui::SetItemTooltip("New group");
	}
	else {
		if (m_newGroup.empty() && !ImGui::IsAnyItemActive()) ImGui::SetKeyboardFocusHere();
		ImGui::SetNextItemWidth(140.0f);
		bool add = ImGui::InputTextWithHint("##name", "Name of the group", (char*)m_newGroup.c_str(), m_newGroup.capacity() + 1, ImGuiInputTextFlags_CallbackResize | ImGuiInputTextFlags_EnterReturnsTrue, GuiUtils::IGStdStringInputCallback, &m_newGroup);
		ImGui::SameLine();
		const bool named = !VoiceGroups::tidy(m_newGroup).empty();
		ImGui::BeginDisabled(!named);
		add |= ImGui::Button("Add");
		ImGui::EndDisabled();
		if (add && named) {
			chosen = m_groups.add(m_newGroup);
			listChanged = true;
			ImGui::CloseCurrentPopup();
		}
	}
	ImGui::EndPopup();

	if (chosen != now) m_groups.set(line, chosen, m_voices.lines);
	if ((chosen != now || listChanged) && !m_groups.save()) m_message = "The groups could not be saved in Documents/Arthuritis.";
	return chosen != now;
}

void VoiceWindow::table()
{
	if (m_playing != -1 && !EditorUI::IsSndPlaying()) m_playing = -1;
	if (!ImGui::BeginTable("Lines", 9, ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_Resizable)) return;
	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableSetupColumn("##selected", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoResize, 24.0f);
	ImGui::TableSetupColumn("##group", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoResize, 52.0f);
	ImGui::TableSetupColumn("##play", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoResize, 48.0f);
	ImGui::TableSetupColumn("Character", ImGuiTableColumnFlags_WidthFixed, 140.0f);
	ImGui::TableSetupColumn("Group", ImGuiTableColumnFlags_WidthFixed, 100.0f);
	ImGui::TableSetupColumn("Level", ImGuiTableColumnFlags_WidthFixed, 42.0f);
	ImGui::TableSetupColumn("Sector", ImGuiTableColumnFlags_WidthFixed, 90.0f);
	ImGui::TableSetupColumn("Length", ImGuiTableColumnFlags_WidthFixed, 54.0f);
	ImGui::TableSetupColumn("Text");
	ImGui::TableHeadersRow();
	bool regrouped = false;
	ImGuiListClipper clipper;
	clipper.Begin((int)m_shown.size());
	while (clipper.Step())
		for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
			const int number = m_shown[row];
			auto& line = m_voices.lines[number];
			ImGui::PushID(number);
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			bool selected = m_selected[number] != 0;
			if (ImGui::Checkbox("##selected", &selected)) {
				// With Shift: all lines between this and the last one
				const int from = ImGui::GetIO().KeyShift && m_lastClicked != -1 ? std::min(m_lastClicked, row) : row;
				const int to = ImGui::GetIO().KeyShift && m_lastClicked != -1 ? std::max(m_lastClicked, row) : row;
				for (int i = from; i <= to; ++i) m_selected[m_shown[i]] = selected;
				m_lastClicked = row;
			}
			ImGui::TableNextColumn();
			regrouped |= groupButton(line);
			ImGui::TableNextColumn();
			if (m_playing == number) {
				if (ImGui::Button("Stop", { -1.0f, 0.0f })) {
					EditorUI::StopSnd();
					m_playing = -1;
				}
			}
			else if (ImGui::Button("Play", { -1.0f, 0.0f })) play(number);
			ImGui::TableNextColumn();
			ImGui::AlignTextToFramePadding();
			ImGui::TextUnformatted(Voices::speakerName(line.speaker, names().useFrench).c_str());
			ImGui::TableNextColumn();
			ImGui::TextUnformatted(m_groups.name(m_groups.of(line)).c_str());
			ImGui::TableNextColumn();
			ImGui::Text("%d", line.level);
			ImGui::TableNextColumn();
			ImGui::TextUnformatted(sectorsText(line).c_str());
			ImGui::TableNextColumn();
			ImGui::Text("%.1f s", line.length);
			ImGui::TableNextColumn();
			ImGui::TextUnformatted(line.text.c_str());
			if (ImGui::IsItemHovered() && ImGui::BeginTooltip()) {
				ImGui::PushTextWrapPos(ImGui::GetFontSize() * 32.0f);
				ImGui::TextUnformatted(line.text.c_str());
				ImGui::PopTextWrapPos();
				ImGui::TextDisabled("%s", line.dialogue.c_str());
				ImGui::EndTooltip();
			}
			ImGui::PopID();
		}
	ImGui::EndTable();
	if (regrouped && m_group != ALL) filter();
}

void VoiceWindow::exportLines(EditorInterface& ui, std::vector<VoiceLine> lines)
{
	float length = 0.0f;
	for (auto& line : lines) length += line.length + VoiceExport::PAUSE;
	if (m_together && length > VoiceExport::LONGEST) {
		m_message = fmt::format("These lines are {:.0f} minutes long. One file can have up to {:.0f} minutes.", length / 60.0f, VoiceExport::LONGEST / 60.0f);
		return;
	}
	const std::filesystem::path folder = GuiUtils::SelectFolderDialogBox(ui.g_window, "Where should the voice lines be saved?");
	if (folder.empty()) return;
	m_folder = GuiUtils::wcharToUtf8(folder.wstring());
	m_message.clear();
	m_export.start(std::move(lines), folder, m_mp3, m_together);
	m_exported = true;
}

void VoiceWindow::exportButtons(EditorInterface& ui)
{
	const int selected = (int)std::count(m_selected.begin(), m_selected.end(), 1);
	const int selectedShown = (int)std::count_if(m_shown.begin(), m_shown.end(), [&](int i) { return m_selected[i]; });

	if (ImGui::Button(fmt::format("Select all {}###all", m_shown.size()).c_str()))
		for (int i : m_shown) m_selected[i] = 1;
	ImGui::SetItemTooltip("Selects every line that the filters show.\nWith Shift you can also select from one box to another.");
	ImGui::SameLine();
	ImGui::BeginDisabled(!selected);
	if (ImGui::Button("Select none")) std::fill(m_selected.begin(), m_selected.end(), 0);
	ImGui::EndDisabled();
	ImGui::SameLine(0.0f, 24.0f);
	ImGui::TextUnformatted("Export as");
	ImGui::SameLine();
	if (ImGui::RadioButton("MP3", m_mp3)) m_mp3 = true;
	ImGui::SetItemTooltip("Small files.");
	ImGui::SameLine();
	if (ImGui::RadioButton("WAV", !m_mp3)) m_mp3 = false;
	ImGui::SetItemTooltip("Large files with the best quality.\nThe right choice for cloning a voice.");
	ImGui::SameLine(0.0f, 24.0f);
	ImGui::BeginDisabled(m_export.running());
	ImGui::Checkbox("One file", &m_together);
	ImGui::EndDisabled();
	ImGui::SetItemTooltip("Joins all exported lines into one sound, in the order of the list,\nand their words into one .reference.txt in the same order.");
	ImGui::SameLine(0.0f, 24.0f);

	if (m_export.running()) {
		ImGui::ProgressBar((float)m_export.done / std::max(m_export.count, 1), { 220.0f, 0.0f }, fmt::format("{} of {}", m_export.done.load(), m_export.count).c_str());
		ImGui::SameLine();
		if (ImGui::Button("Cancel")) m_export.stop();
	}
	else {
		ImGui::BeginDisabled(!selected);
		if (ImGui::Button(fmt::format("Export {} selected###selected", selected).c_str())) {
			std::vector<VoiceLine> lines;
			for (size_t i = 0; i < m_selected.size(); ++i)
				if (m_selected[i]) lines.push_back(m_voices.lines[i]);
			exportLines(ui, std::move(lines));
		}
		ImGui::EndDisabled();
		ImGui::SameLine();
		ImGui::BeginDisabled(m_shown.empty());
		if (ImGui::Button(fmt::format("Export all {} results###results", m_shown.size()).c_str())) {
			std::vector<VoiceLine> lines;
			for (int i : m_shown) lines.push_back(m_voices.lines[i]);
			exportLines(ui, std::move(lines));
		}
		ImGui::EndDisabled();
		ImGui::SetItemTooltip("Saves every line that the filters show. You do not have to select them.\nNext to each sound comes a .reference.txt with its words.");
	}
	if (m_exported && !m_export.running()) {
		if (m_export.file().empty()) m_message = m_together ? "Nothing was saved" : fmt::format("{} saved in {}", m_export.done - m_export.failed, m_folder);
		else m_message = fmt::format("{} lines saved as {}", m_export.done - m_export.failed, GuiUtils::wcharToUtf8(m_export.file().wstring()));
		if (m_export.failed) m_message += fmt::format(". {} could not be saved", m_export.failed.load());
		m_exported = false;
	}
	if (m_together && selected) {
		float length = 0.0f;
		std::set<int> speakers;
		for (size_t i = 0; i < m_selected.size(); ++i)
			if (m_selected[i]) {
				length += m_voices.lines[i].length + VoiceExport::PAUSE;
				speakers.insert(m_voices.lines[i].speaker);
			}
		ImGui::TextDisabled("The selected lines are %.0f seconds together.%s", length - VoiceExport::PAUSE, speakers.size() > 1 ? " They are from several characters, so a cloned voice would be a mix." : "");
	}
	if (selected > selectedShown) ImGui::TextDisabled("%d of the selected lines are hidden by the filters.", selected - selectedShown);
	if (!m_message.empty()) ImGui::TextWrapped("%s", m_message.c_str());
}
