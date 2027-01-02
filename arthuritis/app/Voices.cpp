#include "Voices.h"

#include "ClassRegister.h"
#include "CKLocalObjectSubs.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKService.h"
#include "File.h"
#include "GuiUtils.h"
#include "KEnvironment.h"
#include "rwsound.h"
#include "Names.h"

#include <adpcm-xq/adpcm-lib.h>
#include <fmt/format.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string_view>

#define NOMINMAX
#include <Windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <wrl/client.h>
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "ole32.lib")

using namespace arthuritis;
namespace fs = std::filesystem;

// ---- Speakers and sectors, see arthuritis/data/voices.tsv ----

namespace {
	struct Table {
		std::map<int, std::pair<std::string, std::string>> speakers;	// English, French
		std::map<int, std::map<std::string, std::vector<int>>> sectors;	// level, id of the dialogue
	};

	const Table& table()
	{
		static const Table made = [] {
			Table t;
			auto [data, size] = GetResourceContent("VOICES_ARTHUR.TSV");
			std::string_view text((const char*)data, data ? size : 0);
			while (!text.empty()) {
				const size_t end = text.find('\n');
				std::string_view line = text.substr(0, end);
				text = end == text.npos ? std::string_view() : text.substr(end + 1);
				if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
				std::vector<std::string> cells;
				for (size_t tab; ; line.remove_prefix(tab + 1)) {
					tab = line.find('\t');
					cells.emplace_back(line.substr(0, tab));
					if (tab == line.npos) break;
				}
				if (cells.size() < 4) continue;
				if (cells[0] == "speaker") t.speakers[atoi(cells[1].c_str())] = { cells[2], cells[3] };
				if (cells[0] == "sector") {
					auto& list = t.sectors[atoi(cells[1].c_str())][cells[2]];
					for (const char* c = cells[3].c_str(); *c; ) {
						list.push_back(atoi(c));
						while (*c && *c != ',') ++c;
						if (*c) ++c;
					}
				}
			}
			return t;
			}();
		return made;
	}

	std::string idOf(const CKSekens* dialogue)
	{
		std::string id;
		for (int32_t part : dialogue->ogUnk10)
			for (int i = 0; i < 4; ++i) id += fmt::format("{:02x}", (uint32_t)part >> (8 * i) & 255);
		return id;
	}

	// "S05 (step 110) ..." -> 5, "Step 12" -> -1
	int sectorInName(const std::string& name)
	{
		if (name.size() < 3 || (name[0] != 'S' && name[0] != 's') || !isdigit((uint8_t)name[1]) || !isdigit((uint8_t)name[2])) return -1;
		if (name.size() > 3 && isdigit((uint8_t)name[3])) return -1;
		return (name[1] - '0') * 10 + name[2] - '0';
	}

	std::string plainText(const std::wstring& text)
	{
		std::wstring wide;
		for (wchar_t c : text) {
			if (c == 0) break;
			if (c < 0xE000 || c > 0xE0FF) wide += c == L'~' || c == L'\n' || c == L'\r' || c == L'\t' ? L' ' : c;
		}
		// "#$19#" is the picture of a button
		for (size_t from; (from = wide.find(L"#$")) != wide.npos; ) {
			const size_t end = wide.find(L'#', from + 1);
			wide.replace(from, end == wide.npos ? end : end - from + 1, L"[button]");
		}
		std::wstring clean;
		for (wchar_t c : wide)
			if (c != L' ' || (!clean.empty() && clean.back() != L' ')) clean += c;
		if (!clean.empty() && clean.back() == L' ') clean.pop_back();
		return GuiUtils::wcharToUtf8(clean);
	}

	// Without the normal functions for these headers: they remember the version for the next level that is saved
	bool openSpeech(const fs::path& path, IOFile& file, RwStream& speech, size_t& sounds)
	{
		if (_wfopen_s(&file.file, path.c_str(), L"rb") || !file.file) return false;
		auto header = [&](uint32_t type, uint32_t& size) {
			const uint32_t found = file.readUint32();
			size = file.readUint32();
			file.readUint32();
			return found == type;
		};
		uint32_t size;
		if (!header(RwStream::tagID, size) || !header(RwStreamInfo::tagID, size)) return false;
		const size_t start = file.tell();
		speech.info.deserialize(&file);
		file.seek(start + size, SEEK_SET);
		if (!header(0x80F, size)) return false;
		sounds = file.tell();
		auto& info = speech.info;
		return info.waveFormat.sampleRate && info.waveFormat.numChannels == 1 && info.subSectorUsedSize && info.subSectorUsedSize <= info.streamSectorSize;
	}

	const int BLOCK = 36, SAMPLES = 64;	// of the compressed sound

	float lengthOf(const RwStreamInfo& info, int recording)
	{
		return (float)(info.segments[recording].dataSize / BLOCK * SAMPLES) / info.waveFormat.sampleRate;
	}
}

const std::vector<Voices::Language>& Voices::languages()
{
	static const std::vector<Language> list = { { 1, "English" }, { 0, "French" }, { 2, "German" }, { 3, "Spanish" }, { 5, "Italian" } };
	return list;
}

std::string Voices::speakerName(int speaker, bool french)
{
	auto it = table().speakers.find(speaker);
	return it == table().speakers.end() ? speaker == -1 ? "Unknown" : fmt::format("Voice {}", speaker) : french ? it->second.second : it->second.first;
}

// ---- Reading ----

Voices::Voices() = default;
Voices::~Voices() = default;

void Voices::start(const KEnvironment& open)
{
	lines.clear();
	m_levels.clear();
	m_texts.clear();
	m_next = 0;
	std::error_code ec;
	for (int number = 0; number < 100; ++number)
		for (const std::string* folder : { &open.gamePath, &open.outGamePath }) {
			const fs::path file = open.levelFile(*folder, number);
			if (!fs::is_regular_file(file, ec) || !fs::is_directory(file.parent_path() / "SPEECH", ec)) continue;
			m_levels.push_back({ number, file.parent_path() });
			break;
		}
	m_reader = std::make_unique<KEnvironment>();
	ClassRegister::registerClasses(*m_reader, open.version, open.platform, open.isRemaster);
	m_reader->loadGame(open.gamePath.c_str(), open.version, open.platform, open.isRemaster);
	m_reader->outGamePath = open.outGamePath;
}

bool Voices::step(KEnvironment& open)
{
	if (m_next >= (int)m_levels.size()) {
		if (m_reader && m_reader->levelLoaded) m_reader->unloadLevel();
		m_reader.reset();
		return false;
	}
	Level& level = m_levels[m_next++];
	std::error_code ec;
	const bool original = fs::is_regular_file(open.levelFile(open.gamePath, level.number), ec);
	CKSrvSekensor* service = m_reader->openLevel(level.number, original) ? m_reader->levelObjects.getFirst<CKSrvSekensor>() : nullptr;
	if (!service) return true;

	// A copied level has the dialogues of its original
	const std::map<std::string, std::vector<int>>* known = nullptr;
	size_t most = 0;
	if (auto it = table().sectors.find(level.number); it != table().sectors.end()) known = &it->second;
	else
		for (auto& [number, sectors] : table().sectors) {
			const size_t same = std::count_if(service->sekens.begin(), service->sekens.end(), [&, &sectors = sectors](auto& ref) { return sectors.count(idOf(ref.get())); });
			if (same > most) {
				most = same;
				known = &sectors;
			}
		}
	for (auto& ref : service->sekens) {
		auto& dialogue = level.dialogues.emplace_back();
		CKSekens* sekens = ref.get();
		dialogue.name = m_reader->getObjectName(sekens);
		for (auto& line : sekens->sekLines) dialogue.texts.push_back({ (int)line.mUnk0, line.mUnk1 });
		if (const int sector = sectorInName(dialogue.name); sector > 0) dialogue.sectors = { sector };
		else if (known && sector != 0)
			if (auto it = known->find(idOf(sekens)); it != known->end()) dialogue.sectors = it->second;
	}
	addLines(open, level);
	return true;
}

void Voices::setLanguage(KEnvironment& open, int language)
{
	m_language = language;
	m_texts.clear();
	lines.clear();
	for (int i = 0; i < m_next; ++i) addLines(open, m_levels[i]);
}

static std::vector<std::string> textsOf(KEnvironment& open, int language)
{
	std::vector<std::string> list;
	IOFile file;
	if (_wfopen_s(&file.file, (fs::u8path(open.gamePath) / fmt::format("{:02}GLOC.KWN", language)).c_str(), L"rb") || !file.file) return list;
	KLocalPack pack;
	pack.addFactory<Loc_CLocManager>();
	pack.deserialize(&open, &file);
	if (auto* texts = pack.get<Loc_CLocManager>())
		for (auto& text : texts->stdStrings) list.push_back(plainText(text));
	return list;
}

void Voices::readTexts(KEnvironment& open) { m_texts = textsOf(open, m_language); }

std::map<const CKSekens*, Speech> arthuritis::readSpeech(KEnvironment& open, int level, int language)
{
	std::map<const CKSekens*, Speech> result;
	auto* service = open.levelObjects.getFirst<CKSrvSekensor>();
	auto* manager = open.getGlobal<CLocManager>();
	if (!service || !manager) return result;
	const auto texts = textsOf(open, language);

	// The texts are there without the sounds too
	KLocalPack pack;
	Loc_CKSrvSekensor* times = nullptr;
	IOFile file, speechFile;
	RwStream speech;
	size_t sounds = 0;
	fs::path speechPath;
	std::error_code ec;
	for (const std::string* folder : { &open.gamePath, &open.outGamePath }) {
		const fs::path place = open.levelFile(*folder, level).parent_path();
		if (folder->empty() || !fs::is_directory(place / "SPEECH", ec)) continue;
		speechPath = place / "SPEECH" / fmt::format("{}_WIN0.RWS", language);
		if (!openSpeech(speechPath, speechFile, speech, sounds)) break;
		if (_wfopen_s(&file.file, (place / fmt::format("{:02}LLOC{:02}.KWN", language, level)).c_str(), L"rb") || !file.file) break;
		pack.addFactory<Loc_CKSrvSekensor>();
		pack.deserialize(&open, &file);
		times = pack.get<Loc_CKSrvSekensor>();
		break;
	}

	for (size_t d = 0; d < service->sekens.size(); ++d) {
		const CKSekens* dialogue = service->sekens[d].get();
		if (!dialogue) continue;
		Speech& own = result[dialogue];
		const auto* time = times && d < times->locSekens.size() && times->locSekens[d].locLines.size() == dialogue->sekLines.size() ? &times->locSekens[d] : nullptr;
		for (size_t i = 0; i < dialogue->sekLines.size(); ++i) {
			auto& line = own.lines.emplace_back();
			if (const int text = (int)dialogue->sekLines[i].mUnk0; text >= 0) {
				if (text < (int)texts.size()) line.text = texts[text];
				if (text < (int)manager->lmArStdStrInfo.size()) line.speaker = (int)manager->lmArStdStrInfo[text];
			}
			line.length = time ? time->locLines[i].duration : 2.0f;	// a guess
			line.version = time ? time->locLines[i].someByte : 0;
		}
		const int versions = time ? std::max<int>(time->numVoiceLines, 1) : 1;
		for (int version = 0; version < versions; ++version) {
			VoiceLine recording;
			recording.level = level;
			recording.recording = time ? (int)time->arSekensIndex + version : -1;
			const bool known = time && time->numVoiceLines && recording.recording < (int)speech.info.segments.size();
			if (known) recording.file = speechPath, recording.length = lengthOf(speech.info, recording.recording);
			float sum = 0.0f;
			for (size_t i = 0; i < own.lines.size(); ++i) if (own.lines[i].version == version) sum += own.lines[i].length + dialogue->sekLines[i].mUnk1;
			const bool pauses = !known || std::abs(sum - recording.length) < 0.15f;	// they are part of nearly all recordings
			float at = 0.0f;
			for (size_t i = 0; i < own.lines.size(); ++i) {
				if (own.lines[i].version != version) continue;
				own.lines[i].start = at;
				at += own.lines[i].length + (pauses ? dialogue->sekLines[i].mUnk1 : 0.0f);
			}
			if (!known) recording.length = at;
			own.recordings.push_back(std::move(recording));
		}
	}
	return result;
}

void Voices::addLines(KEnvironment& open, const Level& level)
{
	if (m_texts.empty()) readTexts(open);
	CLocManager* manager = open.getGlobal<CLocManager>();
	IOFile file, speechFile;
	RwStream speech;
	size_t sounds;
	const fs::path speechPath = level.folder / "SPEECH" / fmt::format("{}_WIN0.RWS", m_language);
	if (!manager || !openSpeech(speechPath, speechFile, speech, sounds)) return;
	if (_wfopen_s(&file.file, (level.folder / fmt::format("{:02}LLOC{:02}.KWN", m_language, level.number)).c_str(), L"rb") || !file.file) return;
	KLocalPack pack;
	pack.addFactory<Loc_CKSrvSekensor>();
	pack.deserialize(&open, &file);
	auto* times = pack.get<Loc_CKSrvSekensor>();
	if (!times) return;

	for (size_t d = 0; d < level.dialogues.size() && d < times->locSekens.size(); ++d) {
		auto& dialogue = level.dialogues[d];
		auto& time = times->locSekens[d];
		if (!time.numVoiceLines || time.locLines.size() != dialogue.texts.size()) continue;
		for (int voice = 0; voice < time.numVoiceLines; ++voice) {
			const int recording = (int)time.arSekensIndex + voice;
			if (recording >= (int)speech.info.segments.size()) break;
			const float whole = lengthOf(speech.info, recording);
			// Pauses are part of the recording, except in very few
			float sum = 0.0f;
			for (size_t i = 0; i < dialogue.texts.size(); ++i)
				if (time.locLines[i].someByte == voice) sum += time.locLines[i].duration + dialogue.texts[i].pause;
			const bool pauses = std::abs(sum - whole) < 0.15f;
			const size_t first = lines.size();
			float at = 0.0f;
			for (size_t i = 0; i < dialogue.texts.size(); ++i) {
				if (time.locLines[i].someByte != voice) continue;
				const float start = at, spoken = time.locLines[i].duration;
				at += spoken + (pauses ? dialogue.texts[i].pause : 0.0f);
				if (spoken <= 0.0f) continue;
				const int text = dialogue.texts[i].text;
				const bool known = text >= 0 && text < (int)manager->lmArStdStrInfo.size() && text < (int)m_texts.size();
				const int speaker = known ? (int)manager->lmArStdStrInfo[text] : -1;
				if (lines.size() == first || lines.back().speaker != speaker) {
					auto& line = lines.emplace_back();
					line.level = level.number;
					line.sectors = dialogue.sectors;
					line.speaker = speaker;
					line.dialogue = dialogue.name;
					line.recording = recording;
					line.start = start;
					line.file = speechPath;
				}
				auto& line = lines.back();
				if (known && !m_texts[text].empty()) line.text += (line.text.empty() ? "" : " ") + m_texts[text];
				line.end = at;
			}
			const size_t count = lines.size() - first;
			if (count && lines.back().end > whole - 0.15f) lines.back().end = 0.0f;
			for (size_t i = first; i < lines.size(); ++i) {
				if (count > 1) lines[i].part = (int)(i - first) + 1;
				lines[i].length = (lines[i].end > 0.0f ? lines[i].end : whole) - lines[i].start;
			}
		}
	}
}

// ---- Sound ----

// The quietest moment near this one, so that no word is cut
static size_t quietest(const std::vector<int16_t>& sound, float seconds, int rate)
{
	const int window = rate / 100, reach = rate * 12 / 100;
	const int middle = (int)(seconds * rate);
	int best = middle;
	double least = -1.0;
	for (int at = std::max(0, middle - reach); at + window <= std::min((int)sound.size(), middle + reach); at += window / 4) {
		double loud = 0.0;
		for (int i = at; i < at + window; ++i) loud += (double)sound[i] * sound[i];
		if (least < 0.0 || loud < least) {
			least = loud;
			best = at + window / 2;
		}
	}
	return (size_t)std::clamp(best, 0, (int)sound.size());
}

bool arthuritis::readVoice(const VoiceLine& line, WavDocument& wav)
{
	IOFile file;
	RwStream speech;
	size_t sounds;
	if (!openSpeech(line.file, file, speech, sounds) || line.recording >= (int)speech.info.segments.size()) return false;
	auto& info = speech.info;
	auto& segment = info.segments[line.recording];
	const int rate = info.waveFormat.sampleRate;
	std::vector<uint8_t> packed(segment.dataAlignedSize);
	file.seek(sounds + segment.dataOffset, SEEK_SET);
	if (packed.empty() || fread(packed.data(), packed.size(), 1, file.file) != 1) return false;

	std::vector<int16_t> sound, block(SAMPLES + 1);
	sound.reserve(segment.dataSize / BLOCK * SAMPLES);
	uint32_t left = segment.dataSize;
	for (size_t sector = 0; left && sector + info.subSectorUsedSize <= packed.size(); sector += info.streamSectorSize) {
		const uint32_t used = std::min(left, info.subSectorUsedSize);
		for (uint32_t at = 0; at + BLOCK <= used; at += BLOCK) {
			adpcm_decode_block(block.data(), packed.data() + sector + at, BLOCK, 1);
			sound.insert(sound.end(), block.begin(), block.begin() + SAMPLES);
		}
		left -= used;
	}
	const size_t start = line.start > 0.0f ? quietest(sound, line.start, rate) : 0;
	const size_t end = line.end > 0.0f ? quietest(sound, line.end, rate) : sound.size();
	if (end <= start) return false;
	std::vector<int16_t> part(sound.begin() + start, sound.begin() + end);
	// No click where it was cut
	const size_t fade = std::min<size_t>(rate / 300, part.size() / 2);
	for (size_t i = 0; i < fade; ++i) {
		if (start) part[i] = (int16_t)(part[i] * (float)i / fade);
		if (end < sound.size()) part[part.size() - 1 - i] = (int16_t)(part[part.size() - 1 - i] * (float)i / fade);
	}
	wav.formatTag = 1;
	wav.numChannels = 1;
	wav.samplesPerSec = rate;
	wav.avgBytesPerSec = rate * 2;
	wav.blockAlign = 2;
	wav.pcmBitsPerSample = 16;
	wav.data.resize(part.size() * 2);
	memcpy(wav.data.data(), part.data(), part.size() * 2);
	return true;
}

namespace {
	// The MP3 writer of Windows. Loaded when it is needed: some Windows versions do not have it, and the editor must start there too
	struct Mp3 {
		decltype(&MFStartup) startup = nullptr;
		decltype(&MFCreateMediaType) mediaType = nullptr;
		decltype(&MFCreateSample) sample = nullptr;
		decltype(&MFCreateMemoryBuffer) buffer = nullptr;
		decltype(&MFTranscodeGetAudioOutputAvailableTypes) types = nullptr;
		decltype(&MFCreateSinkWriterFromURL) writer = nullptr;
		bool ready = false;

		Mp3()
		{
			auto load = [](const wchar_t* library, const char* name, auto& function) {
				HMODULE module = LoadLibraryExW(library, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
				function = module ? (std::remove_reference_t<decltype(function)>)GetProcAddress(module, name) : nullptr;
				return function != nullptr;
			};
			ready = load(L"mfplat.dll", "MFStartup", startup) && load(L"mfplat.dll", "MFCreateMediaType", mediaType) && load(L"mfplat.dll", "MFCreateSample", sample)
				&& load(L"mfplat.dll", "MFCreateMemoryBuffer", buffer) && load(L"mf.dll", "MFTranscodeGetAudioOutputAvailableTypes", types)
				&& load(L"mfreadwrite.dll", "MFCreateSinkWriterFromURL", writer) && SUCCEEDED(startup(MF_VERSION, MFSTARTUP_LITE));
		}
	};

	bool saveMp3(const WavDocument& wav, const fs::path& path)
	{
		using Microsoft::WRL::ComPtr;
		static const Mp3 mp3;
		if (!mp3.ready) return false;
		const UINT32 rate = wav.samplesPerSec, channels = wav.numChannels;

		// Good quality for a voice: as near to 128 kbit/s as possible
		ComPtr<IMFCollection> list;
		if (FAILED(mp3.types(MFAudioFormat_MP3, MFT_ENUM_FLAG_ALL, nullptr, &list))) return false;
		ComPtr<IMFMediaType> output;
		DWORD count = 0;
		int nearest = INT_MAX;
		list->GetElementCount(&count);
		for (DWORD i = 0; i < count; ++i) {
			ComPtr<IUnknown> element;
			ComPtr<IMFMediaType> type;
			if (FAILED(list->GetElement(i, &element)) || FAILED(element.As(&type))) continue;
			UINT32 r = 0, c = 0, bytes = 0;
			type->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, &r);
			type->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS, &c);
			type->GetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, &bytes);
			if (const int away = std::abs((int)bytes - 16000); r == rate && c == channels && away < nearest) {
				nearest = away;
				output = type;
			}
		}
		ComPtr<IMFMediaType> input;
		if (!output || FAILED(mp3.mediaType(&input))) return false;
		input->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
		input->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
		input->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, rate);
		input->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, channels);
		input->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, wav.pcmBitsPerSample);
		input->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, wav.blockAlign);
		input->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, wav.avgBytesPerSec);

		ComPtr<IMFSinkWriter> writer;
		DWORD stream = 0;
		if (FAILED(mp3.writer(path.c_str(), nullptr, nullptr, &writer)) || FAILED(writer->AddStream(output.Get(), &stream))
			|| FAILED(writer->SetInputMediaType(stream, input.Get(), nullptr)) || FAILED(writer->BeginWriting())) return false;
		// One second at a time
		for (size_t at = 0; at < wav.data.size(); at += wav.avgBytesPerSec) {
			const DWORD size = (DWORD)std::min<size_t>(wav.avgBytesPerSec, wav.data.size() - at);
			ComPtr<IMFMediaBuffer> buffer;
			ComPtr<IMFSample> sample;
			BYTE* data = nullptr;
			if (FAILED(mp3.buffer(size, &buffer)) || FAILED(mp3.sample(&sample)) || FAILED(buffer->Lock(&data, nullptr, nullptr))) return false;
			memcpy(data, wav.data.data() + at, size);
			buffer->Unlock();
			buffer->SetCurrentLength(size);
			sample->AddBuffer(buffer.Get());
			sample->SetSampleTime((LONGLONG)at * 10000000 / wav.avgBytesPerSec);
			sample->SetSampleDuration((LONGLONG)size * 10000000 / wav.avgBytesPerSec);
			if (FAILED(writer->WriteSample(stream, sample.Get()))) return false;
		}
		return SUCCEEDED(writer->Finalize());
	}
}

bool arthuritis::saveSound(const WavDocument& sound, const fs::path& path, bool mp3)
{
	std::error_code ec;
	fs::create_directories(path.parent_path(), ec);
	if (mp3) {
		if (saveMp3(sound, path)) return true;
		fs::remove(path, ec);	// only half of it is there
		return false;
	}
	IOFile file;
	if (_wfopen_s(&file.file, path.c_str(), L"wb") || !file.file) return false;
	WavDocument(sound).write(&file);
	return !ferror(file.file) && fflush(file.file) == 0;
}

bool arthuritis::saveVoiceText(const std::string& text, const fs::path& sound)
{
	// One line of plain text, in UTF-8
	std::string words;
	for (char c : text) {
		if (c == 0) break;
		if ((unsigned char)c > 32) words += c;
		else if (!words.empty() && words.back() != ' ') words += ' ';
	}
	while (!words.empty() && words.back() == ' ') words.pop_back();
	fs::path path = sound;
	path.replace_extension(L".reference.txt");
	IOFile file;
	if (_wfopen_s(&file.file, path.c_str(), L"wb") || !file.file) return false;
	fwrite(words.data(), 1, words.size(), file.file);
	return !ferror(file.file) && fflush(file.file) == 0;
}

fs::path arthuritis::voiceFileName(const VoiceLine& line, bool mp3)
{
	std::wstring words;
	for (wchar_t c : GuiUtils::utf8ToWchar(line.text)) {
		if (c == 0 || words.size() >= 60) break;
		if (c >= 32 && !wcschr(L"<>:\"/\\|?*", c)) words += c;
	}
	while (!words.empty() && (words.back() == L'.' || words.back() == L' ')) words.pop_back();
	const std::string number = line.part ? fmt::format("{:04}-{}", line.recording, line.part) : fmt::format("{:04}", line.recording);
	return fs::path(fmt::format("Level {:02}", line.level)) / Voices::speakerName(line.speaker, false)
		/ (std::wstring(number.begin(), number.end()) + (words.empty() ? L"" : L" ") + words + (mp3 ? L".mp3" : L".wav"));
}

// The recordings of the game often reach full loudness. Some programs, such as TTS Audio Suite for ComfyUI, then take them
// for another format and make them silent. So the loudest place becomes 90%, or 80% for MP3
static void belowFullLoudness(WavDocument& sound, bool mp3)
{
	if (sound.pcmBitsPerSample != 16) return;
	const size_t count = sound.data.size() / 2;
	int16_t* samples = (int16_t*)sound.data.data();
	int loudest = 0;
	for (size_t i = 0; i < count; ++i) loudest = std::max(loudest, std::abs((int)samples[i]));
	const int limit = mp3 ? 26214 : 29491;	// MP3 gets a bit louder again when it is played
	if (loudest <= limit) return;
	for (size_t i = 0; i < count; ++i) samples[i] = (int16_t)std::lround((double)samples[i] * limit / loudest);
}

// All lines behind each other in one file, and their words in the same order
bool VoiceExport::saveTogether(const std::vector<VoiceLine>& lines, const fs::path& folder, bool mp3)
{
	WavDocument all;
	std::vector<int16_t> samples;
	std::string words;
	std::set<int> speakers;
	int joined = 0;
	for (auto& line : lines) {
		if (m_cancel) return false;
		WavDocument sound;
		// A line that cannot be read is left out of both, so that sound and words still fit together
		if (!readVoice(line, sound) || (joined && sound.samplesPerSec != all.samplesPerSec)) ++failed;
		else {
			if (!joined) all = sound;
			else {
				samples.insert(samples.end(), (size_t)(all.samplesPerSec * PAUSE), 0);
				words += ' ';
			}
			const int16_t* from = (const int16_t*)sound.data.data();
			samples.insert(samples.end(), from, from + sound.data.size() / 2);
			words += line.text;
			speakers.insert(line.speaker);
			++joined;
		}
		++done;
	}
	if (!joined) return false;
	all.data.resize(samples.size() * 2);
	memcpy(all.data.data(), samples.data(), samples.size() * 2);
	belowFullLoudness(all, mp3);

	// An earlier file is never replaced
	const std::string name = fmt::format("{} {} lines", speakers.size() == 1 ? Voices::speakerName(*speakers.begin(), false) : "Voices", joined);
	for (int number = 1;; ++number) {
		m_file = folder / GuiUtils::utf8ToWchar(name + (number > 1 ? fmt::format(" ({})", number) : "") + (mp3 ? ".mp3" : ".wav"));
		std::error_code ec;
		fs::path text = m_file;
		if (!fs::exists(m_file, ec) && !fs::exists(text.replace_extension(L".reference.txt"), ec)) break;
	}
	if (saveSound(all, m_file, mp3) && saveVoiceText(words, m_file)) return true;
	failed = (int)lines.size();
	return false;
}

void VoiceExport::start(std::vector<VoiceLine> lines, const fs::path& folder, bool mp3, bool together)
{
	stop();
	m_file.clear();
	count = (int)lines.size();
	done = failed = 0;
	m_cancel = false;
	m_running = true;
	m_thread = std::thread([this, lines = std::move(lines), folder, mp3, together] {
		const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
		if (together && !saveTogether(lines, folder, mp3)) m_file.clear();
		for (auto& line : lines) {
			if (m_cancel || together) break;
			WavDocument sound;
			const fs::path path = folder / voiceFileName(line, mp3);
			bool saved = readVoice(line, sound);
			if (saved) {
				belowFullLoudness(sound, mp3);
				saved = saveSound(sound, path, mp3) && saveVoiceText(line.text, path);
			}
			if (!saved) ++failed;
			++done;
		}
		if (SUCCEEDED(com)) CoUninitialize();
		m_running = false;
		});
}

void VoiceExport::stop()
{
	m_cancel = true;
	if (m_thread.joinable()) m_thread.join();
}
