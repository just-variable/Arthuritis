#include "LevelSync.h"

#include "AddThings.h"
#include "CKUtils.h"
#include "Events.h"
#include "File.h"
#include "KEnvironment.h"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <memory>
#include <set>

using namespace arthuritis;

namespace {
	struct Writer : File {
		LevelSync::Bytes bytes;
		size_t place = 0;
		void read(void* out, size_t length) override { memset(out, 0, length); }
		void write(const void* in, size_t length) override
		{
			if (place + length > bytes.size()) bytes.resize(place + length);
			if (length) memcpy(bytes.data() + place, in, length);
			place += length;
		}
		void seek(size_t to, int mode) override { place = mode == SEEK_CUR ? place + to : mode == SEEK_END ? bytes.size() + to : to; }
		size_t tell() override { return place; }
	};

	struct Reader : File {
		const LevelSync::Bytes& bytes;
		size_t place = 0;
		bool tooShort = false;
		Reader(const LevelSync::Bytes& bytes) : bytes(bytes) {}
		void read(void* out, size_t length) override
		{
			if (place > bytes.size() || length > bytes.size() - place) {
				tooShort = true;
				memset(out, 0, length);
				return;
			}
			if (length) memcpy(out, bytes.data() + place, length);
			place += length;
		}
		void write(const void*, size_t) override {}
		void seek(size_t to, int mode) override { place = mode == SEEK_CUR ? place + to : mode == SEEK_END ? bytes.size() + to : to; }
		size_t tell() override { return place; }
	};

	// Links are written as uids while this exists
	struct UidLinks {
		KEnvironment& kenv;
		UidLinks(KEnvironment& kenv, const std::map<CKObject*, uint32_t>* out, const std::unordered_map<uint32_t, CKObject*>* in) : kenv(kenv) 
		{
			KAnyPostponedRef::syncing = &kenv;
			EventNodeX2::copyDatas = true;
			kenv.syncUids = out;
			kenv.syncObjects = in;
			// Objects of the whole game have a number of their own
			kenv.saveUuidMap.clear();
			for (auto& [uuid, object] : kenv.globalUuidMap) kenv.saveUuidMap[object] = uuid;
			for (auto& [uuid, object] : kenv.levelUuidMap) kenv.saveUuidMap[object] = uuid;
		}
		~UidLinks()
		{
			KAnyPostponedRef::syncing = nullptr;
			EventNodeX2::copyDatas = false;
			kenv.syncUids = nullptr;
			kenv.syncObjects = nullptr;
			kenv.saveUuidMap.clear();
		}
	};

	// Models, textures, recordings and animations: big, and they only change together with other things
	bool isHeavy(uint32_t type)
	{
		return (type & 63) == 10 || type == (9 | 2 << 6) || type == (9 | 3 << 6) || type == (13 | 55 << 6);
	}

	template <class F> void forAll(KEnvironment& kenv, F f)
	{
		for (int sector = -1; sector < (int)kenv.numSectors; ++sector) {
			auto& list = kenv.getObjectList(sector);
			for (auto& category : list.categories)
				for (auto& type : category.type)
					for (CKObject* object : type.objects) f(object, sector);
		}
	}

	template <class F> void forTypes(KEnvironment& kenv, F f)
	{
		for (uint32_t c = 0; c < kenv.levelObjects.categories.size(); ++c)
			for (uint32_t t = 0; t < kenv.levelObjects.categories[c].type.size(); ++t) f(c | t << 6, kenv.levelObjects.categories[c].type[t]);
	}

	KEnvironment::ObjNameList& namesOf(KEnvironment& kenv, int sector) { return sector >= 0 ? kenv.sectorObjNames[sector] : kenv.levelObjNames; }
}

namespace {
	uint64_t sumOf(uint32_t uid, uint32_t type, int sector, const LevelSync::Bytes& bytes)
	{
		uint64_t sum = 14695981039346656037ull;
		auto add = [&](uint64_t part) { sum = (sum ^ part) * 0x9E3779B97F4A7C15ull; sum ^= sum >> 32; };
		add(uid);
		add((uint64_t)type << 32 | (uint32_t)sector);
		add(bytes.size());
		size_t i = 0;
		for (; i + 8 <= bytes.size(); i += 8) { uint64_t part; memcpy(&part, bytes.data() + i, 8); add(part); }
		uint64_t rest = 0;
		if (i < bytes.size()) memcpy(&rest, bytes.data() + i, bytes.size() - i);
		add(rest);
		return sum;
	}
}

void LevelSync::forget(uint32_t uid)
{
	auto it = m_known.find(uid);
	if (it == m_known.end()) return;
	m_sum ^= sumOf(uid, it->second.type, it->second.sector, it->second.bytes);
	m_known.erase(it);
}

void LevelSync::remember(uint32_t uid, Known&& known)
{
	forget(uid);
	m_sum ^= sumOf(uid, known.type, known.sector, known.bytes);
	m_known[uid] = std::move(known);
}

bool LevelSync::changedHere(KEnvironment& kenv, const Commit& commit) const
{
	std::vector<CKObject*> strangers;
	kenv.missingRefs = &strangers;
	bool changed = false;
	{
		UidLinks links(kenv, &m_uids, nullptr);
		for (auto& change : commit.changes) {
			CKObject* object = this->object(change.uid);
			auto it = m_known.find(change.uid);
			if (!object || it == m_known.end()) continue;
			// It may have been deleted here in the meantime
			auto& list = kenv.getObjectList(it->second.sector).getClassType(it->second.type).objects;
			if (std::find(list.begin(), list.end(), object) == list.end() || bytesOf(kenv, object, it->second.sector) != it->second.bytes) {
				changed = true;
				break;
			}
		}
	}
	kenv.missingRefs = nullptr;
	return changed;
}

bool LevelSync::glance(KEnvironment& kenv, int microseconds)
{
	if (!running()) return false;
	const auto start = std::chrono::steady_clock::now();
	std::vector<CKObject*> strangers;
	kenv.missingRefs = &strangers;
	bool changed = false;
	{
		UidLinks links(kenv, &m_uids, nullptr);
		int looked = 0;
		while (!changed) {
			if (m_glanceSector >= (int)kenv.numSectors) {	// once through the level
				changed = m_glanceCount != m_uids.size();
				forTypes(kenv, [&](uint32_t id, KObjectList::ClassType& type) { changed |= m_types[id] != (uint8_t)type.instantiation; });
				m_glanceSector = -1;
				m_glanceCount = 0;
				++m_glancePass;
				break;
			}
			auto& categories = kenv.getObjectList(m_glanceSector).categories;
			if (m_glanceCategory >= (int)categories.size()) { m_glanceCategory = 0; ++m_glanceSector; continue; }
			auto& types = categories[m_glanceCategory].type;
			if (m_glanceType >= (int)types.size()) { m_glanceType = 0; ++m_glanceCategory; continue; }
			auto& objects = types[m_glanceType].objects;
			if (m_glanceIndex >= (int)objects.size()) { m_glanceIndex = 0; ++m_glanceType; continue; }
			CKObject* object = objects[m_glanceIndex++];
			++m_glanceCount;
			auto uid = m_uids.find(object);
			if (uid == m_uids.end()) changed = true;
			else if (m_glancePass % 8 == 0 || !isHeavy(m_glanceCategory | m_glanceType << 6)) {
				changed = bytesOf(kenv, object, m_glanceSector) != m_known.at(uid->second).bytes;
				if (++looked % 16 == 0 && std::chrono::steady_clock::now() - start > std::chrono::microseconds(microseconds)) break;
			}
		}
	}
	kenv.missingRefs = nullptr;
	if (changed) {
		m_glanceSector = -1;
		m_glanceCategory = m_glanceType = m_glanceIndex = 0;
		m_glanceCount = 0;
	}
	return changed;
}

void LevelSync::rememberOrder(KEnvironment& kenv)
{
	m_order.clear();
	forAll(kenv, [&](CKObject* object, int sector) {
		auto it = m_uids.find(object);	// new ones that were not collected yet have none
		if (it != m_uids.end()) m_order[{ sector, (uint32_t)object->getClassFullID() }].push_back(it->second);
	});
}

LevelSync::Bytes LevelSync::bytesOf(KEnvironment& kenv, CKObject* object, int sector) const
{
	Writer file;
	auto& names = namesOf(kenv, sector);
	auto info = names.dict.find(object);
	file.writeUint8(info != names.dict.end());
	if (info != names.dict.end()) {
		file.writeUint32((uint32_t)info->second.name.size());
		file.write(info->second.name.data(), info->second.name.size());
		file.writeUint32(info->second.anotherId);
		kenv.writeObjID(&file, info->second.user.get());
		kenv.writeObjID(&file, info->second.user2.get());
	}
	if (CKUnknown* raw = dynamic_cast<CKUnknown*>(object)) file.write(raw->mem.data(), raw->mem.size());
	else object->serialize(&kenv, &file);
	return std::move(file.bytes);
}

bool LevelSync::begin(KEnvironment& kenv, uint8_t player, const std::vector<uint32_t>* uids)
{
	end();
	uint32_t number = 0;
	forAll(kenv, [&](CKObject* object, int) {
		const uint32_t uid = !uids ? number : number < uids->size() ? (*uids)[number] : 0xFFFFFFFF;
		m_uids[object] = uid;
		m_objects[uid] = object;
		++number;
	});
	if (uids && uids->size() != number || m_objects.size() != number) {	// another level, or a number twice
		end();
		return false;
	}
	m_next = (uint32_t)(player + 1) << 24;	// a level has far fewer than 16 million objects
	std::vector<CKObject*> strangers;
	kenv.missingRefs = &strangers;
	{
		UidLinks links(kenv, &m_uids, nullptr);
		forAll(kenv, [&](CKObject* object, int sector) { remember(m_uids.at(object), { (uint32_t)object->getClassFullID(), sector, bytesOf(kenv, object, sector) }); });
	}
	kenv.missingRefs = nullptr;
	lostLinks = (int)strangers.size();
	rememberOrder(kenv);
	forTypes(kenv, [&](uint32_t id, KObjectList::ClassType& type) { m_types[id] = (uint8_t)type.instantiation; });
	return true;
}

std::vector<uint32_t> LevelSync::uidsInOrder(KEnvironment& kenv) const
{
	std::vector<uint32_t> uids;
	forAll(kenv, [&](CKObject* object, int) { uids.push_back(uidOf(object)); });
	return uids;
}

void LevelSync::end()
{
	m_uids.clear();
	m_objects.clear();
	m_known.clear();
	m_types.clear();
	m_order.clear();
	m_sum = 0;
	m_glanceSector = -1;
	m_glanceCategory = m_glanceType = m_glanceIndex = 0;
	m_glanceCount = 0;
}

uint32_t LevelSync::uidOf(CKObject* object) const
{
	auto it = m_uids.find(object);
	return it != m_uids.end() ? it->second : 0xFFFFFFFF;
}

CKObject* LevelSync::object(uint32_t uid) const
{
	auto it = m_objects.find(uid);
	return it != m_objects.end() ? it->second : nullptr;
}

LevelSync::Commit LevelSync::collect(KEnvironment& kenv, Commit* undo)
{
	Commit commit;
	if (undo) *undo = Commit();
	if (!running()) return commit;
	// An object can be deleted and a new one can get the same address: the type and sector tell, and then its bytes
	std::set<CKObject*> alive;
	std::vector<std::pair<CKObject*, int>> list;
	forAll(kenv, [&](CKObject* object, int sector) {
		alive.insert(object);
		list.push_back({ object, sector });
	});
	auto gone = [&](CKObject* object, uint32_t uid) {
		Change change;
		change.kind = Change::GONE;
		change.uid = uid;
		change.type = m_known.at(uid).type;
		change.sector = m_known.at(uid).sector;
		commit.changes.push_back(change);
		if (undo) {
			change.kind = Change::NEW;
			const auto& order = m_order[{ change.sector, change.type }];
			change.place = (uint32_t)(std::find(order.begin(), order.end(), uid) - order.begin());
			change.middle = m_known.at(uid).bytes;
			undo->changes.push_back(std::move(change));
		}
		forget(uid);
		m_objects.erase(uid);
	};
	for (auto it = m_uids.begin(); it != m_uids.end();) {
		if (alive.count(it->first)) ++it;
		else {
			gone(it->first, it->second);
			it = m_uids.erase(it);
		}
	}
	std::set<uint32_t> fresh;
	for (auto& [object, sector] : list) {
		auto it = m_uids.find(object);
		if (it != m_uids.end()) {
			const Known& known = m_known.at(it->second);
			if (known.type == (uint32_t)object->getClassFullID() && known.sector == sector) continue;
			gone(object, it->second);
			m_uids.erase(it);
		}
		const uint32_t uid = m_next++;
		m_uids[object] = uid;
		m_objects[uid] = object;
		fresh.insert(uid);
	}
	rememberOrder(kenv);
	forTypes(kenv, [&](uint32_t id, KObjectList::ClassType& type) {
		if (m_types[id] == (uint8_t)type.instantiation) return;
		if (undo) undo->types.push_back({ id, m_types[id] });
		commit.types.push_back({ id, m_types[id] = (uint8_t)type.instantiation });
	});

	std::vector<CKObject*> strangers;
	kenv.missingRefs = &strangers;
	{
		UidLinks links(kenv, &m_uids, nullptr);
		auto look = [&](bool heavy) {
			for (auto& [object, sector] : list) {
				const uint32_t uid = m_uids.at(object), type = (uint32_t)object->getClassFullID();
				if (isHeavy(type) != heavy) continue;
				Change change;
				change.uid = uid;
				change.type = type;
				change.sector = sector;
				Bytes now = bytesOf(kenv, object, sector);
				if (fresh.count(uid)) {
					if (undo) {
						change.kind = Change::GONE;
						undo->changes.push_back(change);
					}
					change.kind = Change::NEW;
					change.middle = now;
					remember(uid, { type, sector, std::move(now) });
				}
				else {
					Bytes& before = m_known.at(uid).bytes;
					if (now == before) continue;
					const size_t shorter = std::min(now.size(), before.size());
					while (change.start < shorter && now[change.start] == before[change.start]) ++change.start;
					while (change.end < shorter - change.start && now[now.size() - 1 - change.end] == before[before.size() - 1 - change.end]) ++change.end;
					if (undo) {
						change.middle.assign(before.begin() + change.start, before.end() - change.end);
						undo->changes.push_back(change);
					}
					change.middle.assign(now.begin() + change.start, now.end() - change.end);
					remember(uid, { type, sector, std::move(now) });
				}
				commit.changes.push_back(std::move(change));
			}
		};
		look(false);
		if (!commit.empty()) look(true);
	}
	kenv.missingRefs = nullptr;
	lostLinks = (int)strangers.size();
	return commit;
}

bool LevelSync::apply(KEnvironment& kenv, const Commit& commit)
{
	// First look if everything fits
	std::map<uint32_t, Bytes> full;
	for (auto& change : commit.changes) {
		const bool known = m_known.count(change.uid) != 0;
		if (known != (change.kind != Change::NEW) || change.sector < -1 || change.sector >= (int)kenv.numSectors) return false;
		if (change.kind == Change::NEW) {
			const uint32_t c = change.type & 63, t = change.type >> 6;
			if (c >= kenv.levelObjects.categories.size() || t >= kenv.levelObjects.categories[c].type.size() || change.uid >= 0xFF000000) return false;
			full[change.uid] = change.middle;
		}
		else {
			const Known& now = m_known.at(change.uid);
			if (now.type != change.type || now.sector != change.sector) return false;
			if (change.kind == Change::GONE) continue;
			if ((size_t)change.start + change.end > now.bytes.size()) return false;
			Bytes bytes(now.bytes.begin(), now.bytes.begin() + change.start);
			bytes.insert(bytes.end(), change.middle.begin(), change.middle.end());
			bytes.insert(bytes.end(), now.bytes.end() - change.end, now.bytes.end());
			full[change.uid] = std::move(bytes);
		}
	}
	for (auto& [id, value] : commit.types) {
		if (!m_types.count(id)) return false;
	}
	std::vector<const Change*> fresh;
	for (auto& change : commit.changes)
		if (change.kind == Change::NEW) fresh.push_back(&change);
	std::stable_sort(fresh.begin(), fresh.end(), [](const Change* a, const Change* b) { return a->place < b->place; });
	for (const Change* change : fresh) {
		CKObject* object = kenv.createObject(change->type, change->sector);
		auto& objects = kenv.getObjectList(change->sector).getClassType(change->type).objects;
		if (change->place < objects.size()) std::rotate(objects.begin() + change->place, objects.end() - 1, objects.end());
		m_uids[object] = change->uid;
		m_objects[change->uid] = object;
	}

	// Then read everything into empty objects: reading twice into the same one would double its lists
	struct Newer {
		const Change* change;
		CKObject* object;
		std::unique_ptr<CKObject> blank;
		bool named = false;
		KEnvironment::ObjNameList::ObjInfo info;
		size_t start = 0;
	};
	std::vector<Newer> newer;
	const unsigned int sectorBefore = kenv.loadingSector;
	UidLinks links(kenv, &m_uids, &m_objects);
	kenv.syncMissing = 0;
	for (auto& change : commit.changes) {
		if (change.kind == Change::GONE) continue;
		const Bytes& bytes = full.at(change.uid);
		Newer next{ &change, m_objects.at(change.uid) };
		kenv.loadingSector = change.sector;
		Reader file(bytes);
		if (file.readUint8()) {
			next.named = true;
			const uint32_t length = std::min<uint32_t>(file.readUint32(), (uint32_t)bytes.size());
			next.info.name.resize(length);
			file.read(next.info.name.data(), length);
			next.info.anotherId = file.readUint32();
			next.info.user = kobjref<CKObject>(kenv.readObjPnt(&file, change.sector));
			next.info.user2 = kobjref<CKObject>(kenv.readObjPnt(&file, change.sector));
		}
		next.start = std::min(file.place, bytes.size());
		if (!dynamic_cast<CKUnknown*>(next.object)) {
			next.blank.reset(kenv.constructObject(change.type));
			next.blank->deserialize(&kenv, &file, bytes.size() - next.start);
		}
		newer.push_back(std::move(next));
	}
	kenv.loadingSector = sectorBefore;
	if (kenv.syncMissing) {
		// It uses something that is gone here
		newer.clear();
		for (const Change* change : fresh) {
			CKObject* object = m_objects.at(change->uid);
			m_uids.erase(object);
			m_objects.erase(change->uid);
			kenv.removeObject(object);
		}
		return false;
	}
	for (auto& [id, value] : commit.types) {
		kenv.levelObjects.getClassType(id).instantiation = (KInstantiation)value;
		m_types[id] = value;
	}

	for (auto& [change, object, blank, named, info, start] : newer) {
		Bytes& bytes = full.at(change->uid);
		auto& names = namesOf(kenv, change->sector);
		if (named) {
			const bool had = names.dict.count(object) != 0;
			names.dict[object] = std::move(info);
			if (!had) {	// names have the order of the objects: after the one before it
				auto& objects = kenv.getObjectList(change->sector).getClassType(change->type).objects;
				auto at = names.order.end();
				for (auto it = std::find(objects.begin(), objects.end(), object); it != objects.begin() && at == names.order.end();) {
					CKObject* before = *--it;
					if (names.dict.count(before)) at = std::find(names.order.begin(), names.order.end(), before);
				}
				names.order.insert(at == names.order.end() ? at : at + 1, object);
			}
		}
		else if (names.dict.erase(object))
			std::erase(names.order, object);
		if (CKUnknown* raw = dynamic_cast<CKUnknown*>(object)) raw->mem.assign(bytes.begin() + start, bytes.end());
		else kenv.factories.at(change->type).copy(blank.get(), object);
		remember(change->uid, { change->type, change->sector, std::move(bytes) });
	}
	for (auto& next : newer)
		if (next.blank) {
			next.blank.reset();
			kenv.loadingSector = next.change->sector;
			next.object->onLevelLoaded(&kenv);
		}
	newer.clear();
	kenv.loadingSector = sectorBefore;

	std::vector<CKObject*> gone;
	for (auto& change : commit.changes)
		if (change.kind == Change::GONE) {
			CKObject* object = m_objects.at(change.uid);
			gone.push_back(object);
			m_uids.erase(object);
			m_objects.erase(change.uid);
			forget(change.uid);
		}
	const std::vector<CKObject*> wanted = gone;
	if (!gone.empty())
		if (const int left = destroyObjects(kenv, gone)) {
			printf("Together: %d removed objects are still used\n", left);
			for (CKObject* object : wanted)
				forAll(kenv, [&](CKObject* other, int sector) { if (other == object) printf("  (%d,%d) in sector %d, %d links\n", object->getClassCategory(), object->getClassID(), sector, object->getRefCount()); });
			return false;
		}
	rememberOrder(kenv);
	return true;
}

LevelSync::Commit LevelSync::everything() const
{
	Commit commit;
	for (auto& [uid, known] : m_known) {
		Change change;
		change.uid = uid;
		change.type = known.type;
		change.sector = known.sector;
		change.middle = known.bytes;
		commit.changes.push_back(std::move(change));
	}
	return commit;
}

LevelSync::Bytes LevelSync::Commit::write() const
{
	Writer file;
	file.writeUint32((uint32_t)types.size());
	for (auto& [id, value] : types) {
		file.writeUint32(id);
		file.writeUint8(value);
	}
	file.writeUint32((uint32_t)changes.size());
	for (auto& change : changes) {
		file.writeUint8(change.kind);
		for (uint32_t number : { change.uid, change.type, (uint32_t)change.sector, change.place, change.start, change.end, (uint32_t)change.middle.size() }) file.writeUint32(number);
		file.write(change.middle.data(), change.middle.size());
	}
	return std::move(file.bytes);
}

bool LevelSync::Commit::read(const Bytes& bytes)
{
	Reader file(bytes);
	changes.clear();
	types.clear();
	const uint32_t typeCount = file.readUint32();
	if (typeCount > bytes.size() / 5) return false;
	for (uint32_t i = 0; i < typeCount; ++i) {
		const uint32_t id = file.readUint32();
		types.push_back({ id, file.readUint8() });
	}
	const uint32_t count = file.readUint32();
	if (count > bytes.size() / 29) return false;
	for (uint32_t i = 0; i < count; ++i) {
		Change change;
		change.kind = (Change::Kind)file.readUint8();
		change.uid = file.readUint32();
		change.type = file.readUint32();
		change.sector = (int32_t)file.readUint32();
		change.place = file.readUint32();
		change.start = file.readUint32();
		change.end = file.readUint32();
		const uint32_t length = file.readUint32();
		if (file.tooShort || change.kind > Change::GONE || length > bytes.size() - file.place) return false;
		change.middle.resize(length);
		file.read(change.middle.data(), length);
		changes.push_back(std::move(change));
	}
	return !file.tooShort && file.place == bytes.size();
}
