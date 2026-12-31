#include "OtherLevel.h"

#include "ClassRegister.h"
#include "KEnvironment.h"

#include <memory>

using namespace arthuritis;

namespace {
	std::unique_ptr<KEnvironment> g_other;
}

std::vector<int> OtherLevel::choices(const KEnvironment& open)
{
	std::vector<int> list;
	std::error_code ec;
	if (open.version == KEnvironment::KVERSION_ARTHUR)
		for (int number = 1; number < 20; ++number)
			if (number != open.openedLevel && std::filesystem::is_regular_file(open.levelFile(open.gamePath, number), ec)) list.push_back(number);
	return list;
}

KEnvironment* OtherLevel::load(const KEnvironment& open, int number)
{
	if (g_other && g_other->openedLevel == number && g_other->levelLoaded && g_other->gamePath == open.gamePath) return g_other.get();
	unload();
	std::error_code ec;
	if (!std::filesystem::is_regular_file(open.levelFile(open.gamePath, number), ec)) return nullptr;
	g_other = std::make_unique<KEnvironment>();
	ClassRegister::registerClasses(*g_other, open.version, open.platform, open.isRemaster);
	g_other->loadGame(open.gamePath.c_str(), open.version, open.platform, open.isRemaster);
	if (!g_other->openLevel(number, true)) unload();
	return g_other.get();
}

void OtherLevel::unload()
{
	if (g_other && g_other->levelLoaded) g_other->unloadLevel();
	g_other.reset();
}
