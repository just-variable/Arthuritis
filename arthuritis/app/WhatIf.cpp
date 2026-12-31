#define NOMINMAX
#include "WhatIf.h"
#include "MapWindow.h"
#include "Describe.h"
#include "Names.h"

#include "EditorInterface.h"
#include "KEnvironment.h"
#include "CoreClasses/CKCinematicNode.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKService.h"
#include "rwext.h"

#include <imgui/imgui.h>
#include <fmt/format.h>

#include <algorithm>
#include <set>
#include <string_view>

using namespace arthuritis;
using EditorUI::EditorInterface;

namespace {
	using ClassId = std::pair<int, int>;
	ClassId classIdOf(CKObject* object) { return { object->getClassCategory(), object->getClassID() }; }

	struct Effect { std::string slot, when; };
	struct Change { std::string state, value; };
	struct Table {
		std::map<std::pair<ClassId, int>, std::vector<Effect>> events;
		std::map<std::pair<ClassId, int>, std::vector<Change>> states;
		std::map<std::pair<ClassId, std::string>, std::vector<Change>> after;
		std::map<std::pair<ClassId, std::string>, std::string> start;
		std::set<std::pair<ClassId, int>> cancels;
		std::map<std::pair<ClassId, int>, int> normal;	// what the original levels use: bits of the value types
		std::set<ClassId> normalTargets;
	};

	const Table& table()
	{
		static const Table all = [] {
			Table t;
			for (const char* file : { "Effects_Arthur.tsv", "Commands_Arthur.tsv" }) {
				auto [ptr, size] = GetResourceContent(file);
				std::string_view rest = ptr ? std::string_view((const char*)ptr, size) : std::string_view();
				while (!rest.empty()) {
					const size_t end = rest.find('\n');
					std::string_view line = rest.substr(0, end);
					rest = end == rest.npos ? std::string_view() : rest.substr(end + 1);
					if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
					if (line.empty() || line[0] == '#') continue;
					std::vector<std::string> c(1);
					for (char ch : line)
						if (ch == '\t') c.emplace_back();
						else c.back() += ch;
					c.resize(5);
					const size_t comma = c[1].find(',');
					if (comma == c[1].npos) continue;
					const ClassId type = { atoi(c[1].c_str()), atoi(c[1].c_str() + comma + 1) };
					const int command = (int)strtol(c[2].c_str(), nullptr, 16);
					if (c[0] == "event") t.events[{ type, command }].push_back({ c[3], c[4] });
					else if (c[0] == "state") t.states[{ type, command }].push_back({ c[3], c[4] });
					else if (c[0] == "after") t.after[{ type, c[2] }].push_back({ c[3], c[4] });
					else if (c[0] == "cancel") t.cancels.insert({ type, command });
					else if (c[0] == "start") t.start[{ type, c[2] }] = c[3];
					else if (c[0] == "normal") {
						t.normal[{ type, command }] = atoi(c[3].c_str());
						t.normalTargets.insert(type);
					}
				}
			}
			return t;
		}();
		return all;
	}

	enum Tri { NO, MAYBE, YES };
	Tri fromBool(bool b) { return b ? YES : NO; }
	Tri opposite(Tri t) { return t == YES ? NO : t == NO ? YES : MAYBE; }

	struct Value {
		bool known = false;
		double number = 0.0;
		bool assumed = false;	// because that is how a level starts
	};
	using StateKey = std::pair<CKObject*, std::string>;

	struct Answer {
		Tri now = MAYBE;		// if everything is as at the start of the level
		Tri ever = MAYBE;		// if only this chain is known
		std::vector<std::string> needs;	// what is not certain
	};

	std::string propertyKey(const CKComparedData::CmpDataObjectProperty& p) { return fmt::format("{}/{}", p.cmpdatT0Unk1, p.cmpdatT0Unk2); }

	template <class F> void forEachComparison(CKConditionNode* node, F&& f)
	{
		if (!node)
			return;
		if (CKCombiner* comb = node->dyncast<CKCombiner>()) {
			for (auto& child : comb->condNodeChildren)
				forEachComparison(child.get(), f);
		}
		else if (CKComparator* cmp = node->dyncast<CKComparator>())
			f(cmp);
	}

	// Follows the chain. A part of it that is not certain has its own branch: what changes there is only known there
	struct Simulation {
		EditorInterface& ui;
		MapWindow& map;
		WhatIf& w;
		std::map<WhatIf::EventKey, WhatIf::Event>& events;
		std::map<WhatIf::EventKey, std::vector<CKTrigger*>>& waiting;
		std::map<WhatIf::EventKey, std::vector<CKTrigger*>>& watching;
		std::map<CKTrigger*, std::vector<CKObject*>>& groups;

		struct Branch { int parent; std::map<StateKey, Value> states; };
		std::vector<Branch> branches = { { -1, {} } };
		struct Item {
			double time; int order;
			WhatIf::EventKey event; CKTrigger* rule;	// one of both
			int node, branch;
			bool exact;		// the time is known
			bool operator<(const Item& o) const { return std::tie(time, order) < std::tie(o.time, o.order); }
		};
		std::set<Item> queue;
		std::map<CKTrigger*, int> shown;	// rule -> its node
		std::vector<int> parents;
		int order = 0;
		static constexpr size_t MOST_NODES = 500;
		static constexpr double LATER = 1.0e6;	// what needs another change first comes after everything else

		int add(int parent, WhatIf::Node node)
		{
			w.nodes.push_back(std::move(node));
			parents.push_back(parent);
			const int index = (int)w.nodes.size() - 1;
			if (parent != -1) w.nodes[parent].children.push_back(index);
			return index;
		}

		bool isSectorGroup(CKTriggerDomain* group)
		{
			CKSrvTrigger* service = ui.kenv.levelObjects.getFirst<CKSrvTrigger>();
			CKTriggerDomain* root = service ? service->rootDomain.get() : nullptr;
			return root && (group == root || std::any_of(root->subdomains.begin(), root->subdomains.end(), [&](auto& sub) { return sub.get() == group; }));
		}

		Value startValue(const StateKey& key)
		{
			CKObject* object = key.first;
			if (key.second == "on")
				if (CKTriggerDomain* group = object->dyncast<CKTriggerDomain>())
					// The group of a sector is switched on when the hero gets there. If something happens in it, the hero is there
					return isSectorGroup(group) ? Value{ true, 1.0, true } : Value{ true, (double)(group->flags & 1), true };
			if (CKIntegerCounter* counter = object->dyncast<CKIntegerCounter>(); counter && key.second == "0/1")
				return { true, (double)counter->startValue, true };
			if (auto it = table().start.find({ classIdOf(object), key.second }); it != table().start.end())
				return { true, it->second == "yes" ? 1.0 : it->second == "no" ? 0.0 : atof(it->second.c_str()), true };
			return {};
		}
		Value read(int branch, const StateKey& key)
		{
			for (; branch != -1; branch = branches[branch].parent)
				if (auto it = branches[branch].states.find(key); it != branches[branch].states.end())
					return it->second;
			return startValue(key);
		}
		void write(int branch, const StateKey& key, Value value)
		{
			branches[branch].states[key] = value;
			for (int b = branches[branch].parent; b != -1; b = branches[b].parent)
				branches[b].states[key] = Value{};	// may have changed
		}

		static bool compare(unsigned int op, double a, double b)
		{
			switch (op) {
			case 0: return a <= b; case 1: return a < b; case 2: return a >= b; case 3: return a > b; case 4: return a == b; default: return a != b;
			}
		}

		std::string needText(CKComparator* cmp)
		{
			CKObject* subject = map.logic.subjectOf(cmp);
			return (subject ? nameOfAny(ui, subject) + ": " : "") + map.logic.compareText(ui, cmp);
		}

		Answer ask(CKConditionNode* node, int branch, const WhatIf::EventKey* event)
		{
			Answer result;
			if (!node)
				return { YES, YES, {} };
			if (CKCombiner* comb = node->dyncast<CKCombiner>()) {
				std::vector<Answer> children;
				for (auto& child : comb->condNodeChildren)
					children.push_back(ask(child.get(), branch, event));
				const unsigned int type = comb->condNodeType >> 1;
				auto combine = [&](Tri Answer::* which) {
					int yes = 0, no = 0, maybe = 0;
					for (auto& c : children) (c.*which == YES ? yes : c.*which == NO ? no : maybe)++;
					const Tri all = no ? NO : maybe ? MAYBE : YES, any = yes ? YES : maybe ? MAYBE : NO;
					switch (type) {
					case 0: return all;
					case 1: return opposite(all);
					case 2: return any;
					case 3: return opposite(any);
					default: return yes > 1 ? NO : maybe ? MAYBE : fromBool(yes == 1);
					}
				};
				result.now = combine(&Answer::now);
				result.ever = combine(&Answer::ever);
				if (result.now != YES) {
					std::vector<std::string> needs;
					for (auto& c : children)
						if (c.now != YES || type != 0) needs.insert(needs.end(), c.needs.begin(), c.needs.end());
					if (type == 0 || needs.size() < 2)
						result.needs = needs;
					else {
						static const char* words[] = { "", "not all: ", "one of these: ", "none of these: ", "only one of these: " };
						std::string s = words[std::min(type, 4u)];
						for (size_t i = 0; i < needs.size(); ++i) s += (i ? ", " : "") + needs[i];
						result.needs = { s };
					}
				}
				return result;
			}
			CKComparator* cmp = node->dyncast<CKComparator>();
			CKComparedData *left = cmp ? cmp->leftCmpData.get() : nullptr, *right = cmp ? cmp->rightCmpData.get() : nullptr;
			if (!left || !right)
				return { NO, NO, {} };
			Value a, b;
			if (left->getDataType() == 2) {
				auto* source = map.logic.sourceOf(left);
				a = { true, event && source && source->owner == event->first && source->slot == event->second ? 1.0 : 0.0, false };
			}
			else if (auto* p = std::get_if<CKComparedData::CmpDataObjectProperty>(&left->cmpdatValue); p && p->cmpdatT0Ref.get())
				a = read(branch, { p->cmpdatT0Ref.get(), propertyKey(*p) });
			if (auto* c = std::get_if<CKComparedData::CmpDataConstant>(&right->cmpdatValue); c && right->getDataType() == 1) {
				if (auto* v = std::get_if<uint8_t>(&c->value)) b = { true, *v ? 1.0 : 0.0 };
				else if (auto* v = std::get_if<uint32_t>(&c->value)) b = { true, (double)(int32_t)*v };
				else if (auto* v = std::get_if<float>(&c->value)) b = { true, *v };
			}
			if (a.known && b.known) {
				result.now = fromBool(compare(cmp->condNodeType >> 1, a.number, b.number));
				result.ever = a.assumed ? MAYBE : result.now;
			}
			if (result.now != YES)
				result.needs.push_back(needText(cmp));
			return result;
		}

		Answer askRule(CKTrigger* rule, int branch, const WhatIf::EventKey* event)
		{
			Answer result = ask(rule->condition.get(), branch, event);
			if (result.ever == NO)
				return result;
			for (CKObject* group : groups[rule]) {
				const Value on = read(branch, { group, "on" });
				if (on.known && on.number != 0.0)
					continue;
				const Tri now = on.known ? NO : MAYBE;
				result.now = std::min(result.now, now);
				result.ever = std::min(result.ever, on.known && !on.assumed ? NO : MAYBE);
				result.needs.push_back("the trigger group \"" + nameOfAny(ui, group) + "\" is on");
			}
			return result;
		}

		void fireRules(const std::vector<CKTrigger*>& rules, int parent, int branch, double time, bool exact, const WhatIf::EventKey* event)
		{
			for (CKTrigger* rule : rules) {
				if (w.nodes.size() > MOST_NODES) { w.cut = true; return; }
				Answer answer = askRule(rule, branch, event);
				if (answer.ever == NO)
					continue;
				WhatIf::Node node{ WhatIf::Node::RULE, rule };
				node.text = nameOfAny(ui, rule);
				node.later = answer.now == NO;
				if (answer.now != YES) node.onlyIf = std::move(answer.needs);
				const bool certain = answer.now == YES;
				const int index = add(parent, std::move(node));
				if (auto it = shown.find(rule); it != shown.end()) {
					w.nodes[index].again = true;
					for (int p = parent; p != -1; p = parents[p])
						if (p == it->second) w.nodes[index].circle = certain;
					continue;
				}
				int inBranch = branch;
				if (!certain) {
					branches.push_back({ branch, {} });
					inBranch = (int)branches.size() - 1;
				}
				if (answer.now == NO)
					queue.insert({ time + LATER, order++, {}, rule, index, inBranch, false });
				else
					run(rule, index, inBranch, time, exact);
			}
		}

		bool isInside(int branch, int outer) const
		{
			for (; branch != -1; branch = branches[branch].parent)
				if (branch == outer) return true;
			return false;
		}

		void expect(const WhatIf::EventKey& key, const std::string& when, int parent, int branch, double time, bool exact)
		{
			auto it = events.find(key);
			if (it == events.end())
				return;
			WhatIf::Node node{ WhatIf::Node::EVENT, dynamic_cast<CKCinematicNode*>(key.first) ? static_cast<CKCinematicNode*>(key.first)->cnScene.get() : key.first };
			node.text = it->second.text;
			node.when = when;
			queue.insert({ time, order++, key, nullptr, add(parent, std::move(node)), branch, exact });
		}

		void change(const StateKey& key, double number, int parent, int branch, double time, bool exact)
		{
			const Value before = read(branch, key);
			write(branch, key, { true, number, false });
			if (before.known && !before.assumed && before.number == number)
				return;
			if (auto it = watching.find(key); it != watching.end())
				fireRules(it->second, parent, branch, time, exact, nullptr);
		}

		void stop(CKObject* target, CKTrigger* rule, int branch, bool exact, bool restarted)
		{
			for (auto it = queue.begin(); it != queue.end();) {
				CKObject* owner = it->event.first;
				if (CKCinematicNode* step = owner ? owner->dyncast<CKCinematicNode>() : nullptr) owner = step->cnScene.get();
				if (owner != target) { ++it; continue; }
				const bool sure = isInside(it->branch, branch) && exact && it->exact;
				if (!isInside(it->branch, branch) && !isInside(branch, it->branch)) { ++it; continue; }
				w.nodes[it->node].stopped = fmt::format("{} by \"{}\"", restarted ? sure ? "started again" : "may be started again" : sure ? "stopped before that" : "may be stopped before that", nameOfAny(ui, rule));
				it = sure ? queue.erase(it) : std::next(it);
			}
		}

		void run(CKTrigger* rule, int ruleNode, int branch, double time, bool exact)
		{
			shown.emplace(rule, ruleNode);
			const auto lines = map.logic.doLines(ui, map.logic.find(rule));
			for (size_t i = 0; i < rule->actions.size(); ++i) {
				if (w.nodes.size() > MOST_NODES) { w.cut = true; return; }
				auto& act = rule->actions[i];
				CKObject* target = act.target.bound ? act.target.get() : nullptr;
				WhatIf::Node node{ WhatIf::Node::COMMAND, target };
				node.text = i < lines.size() ? lines[i].before : "";
				node.command = act.event;
				const int index = add(ruleNode, std::move(node));
				if (!target)
					continue;
				double value = 1.0;
				if (auto* v = std::get_if<uint8_t>(&act.value)) value = *v;
				else if (auto* v = std::get_if<uint32_t>(&act.value)) value = (double)(int32_t)*v;
				else if (auto* v = std::get_if<float>(&act.value)) value = *v;
				const std::pair<ClassId, int> command = { classIdOf(target), act.event };
				const Table& t = table();

				if (t.cancels.contains(command))
					stop(target, rule, branch, exact, false);
				if (target->isSubclassOf<CKTriggerDomain>() && (act.event == 0x2200 || act.event == 0x2201))
					write(branch, { target, "on" }, { true, act.event == 0x2200 ? 1.0 : 0.0, false });
				if (CKIntegerCounter* counter = target->dyncast<CKIntegerCounter>()) {
					const StateKey key = { target, "0/1" };
					Value v = read(branch, key);
					switch (act.event) {
					case 0x2100: case 0x2104: v = { true, (double)counter->startValue }; break;
					case 0x2101: v = { true, (double)counter->minValue }; break;
					case 0x210B: v.number += value; break;
					case 0x210C: v.number -= value; break;
					}
					if (v.known) {
						const bool full = act.event == 0x210B && v.number >= counter->maxValue;
						// It is only certain if the value before was
						const bool assumed = v.assumed;
						change(key, v.number, index, branch, time, exact);
						if (assumed) branches[branch].states[key].assumed = true;
						if (full) expect({ target, "event1" }, "", index, branch, time, exact);
					}
				}
				if (auto it = t.states.find(command); it != t.states.end())
					for (auto& c : it->second)
						change({ target, c.state }, c.value == "=" ? value : c.value == "yes" ? 1.0 : 0.0, index, branch, time, exact);
				if (auto it = t.events.find(command); it != t.events.end()) {
					if (it->second.back().when != "now")
						stop(target, rule, branch, exact, true);
					CKTimeCounter* timer = target->dyncast<CKTimeCounter>();
					if (CKCinematicScene* scene = target->dyncast<CKCinematicScene>(); scene && act.event == 0x0500)
						for (auto& step : scene->cineNodes)
							if (step.get())
								for (auto e = events.lower_bound({ step.get(), "" }); e != events.end() && e->first.first == step.get(); ++e)
									expect(e->first, "during the cutscene", index, branch, time + 2.0, false);
					for (auto& e : it->second) {
						if (e.when == "timer" && timer)
							expect({ target, e.slot }, fmt::format("after {:g} s", timer->maxTime), index, branch, time + timer->maxTime, exact);
						else
							expect({ target, e.slot }, e.when == "now" ? "" : e.when, index, branch, time + (e.when == "now" ? 0.0 : 5.0), exact && e.when == "now");
					}
				}
			}
		}

		void go()
		{
			while (!queue.empty()) {
				if (w.nodes.size() > MOST_NODES) { w.cut = true; return; }
				const Item item = *queue.begin();
				queue.erase(queue.begin());
				if (item.rule) {
					if (shown.contains(item.rule)) w.nodes[item.node].again = true;
					else run(item.rule, item.node, item.branch, item.time, item.exact);
					continue;
				}
				if (auto it = table().after.find({ classIdOf(item.event.first), item.event.second }); it != table().after.end())
					for (auto& c : it->second)
						change({ item.event.first, c.state }, c.value == "yes" ? 1.0 : 0.0, item.node, item.branch, item.time, item.exact);
				if (auto it = waiting.find(item.event); it != waiting.end())
					fireRules(it->second, item.node, item.branch, item.time, item.exact, &item.event);
			}
		}
	};
}

void WhatIf::levelChanged()
{
	logicChanged();
	nodes.clear();
	warnings.clear();
	m_events.clear();
	m_waiting.clear();
	m_watching.clear();
	m_groups.clear();
	m_event = {};
	m_rule = nullptr;
}

void WhatIf::prepare(EditorInterface& ui, MapWindow& map)
{
	if (m_ready)
		return;
	m_ready = true;
	m_events.clear();
	m_waiting.clear();
	m_watching.clear();
	m_groups.clear();
	for (CKObject* object : ui.kenv.levelObjects.getClassType<CKTrigger>().objects) {
		CKTrigger* rule = object->cast<CKTrigger>();
		std::set<EventKey> own, states;
		forEachComparison(rule->condition.get(), [&](CKComparator* cmp) {
			CKComparedData* left = cmp->leftCmpData.get();
			if (!left)
				return;
			if (left->getDataType() == 2) {
				if (auto* source = map.logic.sourceOf(left)) {
					const EventKey key = { source->owner, source->slot };
					if (own.insert(key).second) {
						auto& event = m_events[key];
						event.key = key;
						++event.rules;
						if (event.text.empty()) event.text = map.logic.whatText(ui, cmp);
						m_waiting[key].push_back(rule);
					}
				}
			}
			else if (auto* p = std::get_if<CKComparedData::CmpDataObjectProperty>(&left->cmpdatValue); p && p->cmpdatT0Ref.get())
				states.insert({ p->cmpdatT0Ref.get(), propertyKey(*p) });
		});
		if (own.empty())
			for (auto& key : states)
				m_watching[key].push_back(rule);
	}
	auto walk = [&](CKTriggerDomain* group, std::vector<CKObject*>& around, auto& self) -> void {
		around.push_back(group);
		for (auto& rule : group->triggers)
			if (rule.get()) m_groups[rule.get()] = around;
		for (auto& sub : group->subdomains)
			if (sub.get()) self(sub.get(), around, self);
		around.pop_back();
	};
	std::vector<CKObject*> around;
	if (CKSrvTrigger* service = ui.kenv.levelObjects.getFirst<CKSrvTrigger>(); service && service->rootDomain.get())
		walk(service->rootDomain.get(), around, walk);
}

std::vector<WhatIf::Event> WhatIf::eventsOf(EditorInterface& ui, MapWindow& map, CKObject* object)
{
	prepare(ui, map);
	std::vector<Event> result;
	auto take = [&](CKObject* owner) {
		for (auto it = m_events.lower_bound({ owner, "" }); it != m_events.end() && it->first.first == owner; ++it)
			result.push_back(it->second);
	};
	if (object)
		take(object);
	if (CKCinematicScene* scene = object ? object->dyncast<CKCinematicScene>() : nullptr)
		for (auto& step : scene->cineNodes)
			if (step.get()) take(step.get());
	return result;
}

void WhatIf::simulate(EditorInterface& ui, MapWindow& map, const EventKey* event, CKTrigger* rule)
{
	prepare(ui, map);
	nodes.clear();
	cut = false;
	Simulation s{ ui, map, *this, m_events, m_waiting, m_watching, m_groups };
	if (event)
		s.expect(*event, "", -1, 0, 0.0, true);
	else
		s.run(rule, s.add(-1, { Node::RULE, rule, nameOfAny(ui, rule) }), 0, 0.0, true);
	s.go();
}

void WhatIf::follow(EditorInterface& ui, MapWindow& map, const EventKey& event)
{
	m_event = event;
	m_rule = nullptr;
	simulate(ui, map, &m_event, nullptr);
}

void WhatIf::followRule(EditorInterface& ui, MapWindow& map, CKTrigger* rule)
{
	m_event = {};
	m_rule = rule;
	simulate(ui, map, nullptr, rule);
}

void WhatIf::again(EditorInterface& ui, MapWindow& map)
{
	prepare(ui, map);
	if (m_rule && map.logic.find(m_rule) != -1) simulate(ui, map, nullptr, m_rule);
	else if (m_event.first && m_events.contains(m_event)) simulate(ui, map, &m_event, nullptr);
	else nodes.clear();
}

bool WhatIf::ask(EditorInterface& ui, MapWindow& map, CKObject* object, const std::string& text)
{
	for (auto& event : eventsOf(ui, map, object))
		if (event.text == text) {
			follow(ui, map, event.key);
			show = true;
			m_tab = 1;
			return true;
		}
	return false;
}

void WhatIf::check(EditorInterface& ui, MapWindow& map)
{
	m_checked = true;
	warnings.clear();
	const Table& t = table();
	static const char* valueNames[] = { "yes or no", "a whole number", "a number with a comma", "an object" };
	for (CKObject* object : ui.kenv.levelObjects.getClassType<CKTrigger>().objects) {
		CKTrigger* rule = object->cast<CKTrigger>();
		auto warn = [&](int command, std::string text) { warnings.push_back({ rule, command, std::move(text) }); };
		forEachComparison(rule->condition.get(), [&](CKComparator* cmp) {
			if (!cmp->leftCmpData.get() || !cmp->rightCmpData.get())
				warn(-1, "A part of WHEN is not complete, so the trigger may never start.");
		});
		for (int i = 0; i < (int)rule->actions.size(); ++i) {
			auto& act = rule->actions[i];
			CKObject* target = act.target.bound ? act.target.get() : nullptr;
			if (!target) {
				warn(i, "A command has no target.");
				continue;
			}
			const std::string name = nameOfAny(ui, target);
			if (act.event == 0) {
				warn(i, "It is not chosen what \"" + name + "\" should do.");
				continue;
			}
			auto it = t.normal.find({ classIdOf(target), act.event });
			if (it == t.normal.end()) {
				if (!ui.g_encyclo.getEventJson(target->getClassHierarchy(), act.event))
					warn(i, fmt::format("\"{}\" probably does not know the command {:04X}. The original levels never use it for this kind of thing.", name, act.event));
			}
			else if (!(it->second >> act.value.index() & 1)) {
				std::string usual;
				for (int v = 0; v < 4; ++v)
					if (it->second >> v & 1) usual += (usual.empty() ? "" : " or ") + std::string(valueNames[v]);
				warn(i, fmt::format("The value of the command for \"{}\" should be {}, but it is {}.", name, usual, valueNames[act.value.index()]));
			}
		}
	}
}

CKObject* WhatIf::tree(EditorInterface& ui, MapWindow& map, int index, int depth)
{
	const Node& node = nodes[index];
	CKObject* clicked = nullptr;
	const ImVec4 grey = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
	ImGui::PushID(index);
	const int thing = map.logic.find(node.object);
	const uint32_t color = thing != -1 ? kindColor(map.logic.things[thing].kind) : 0xFFFFFFFF;
	const std::string name = node.object ? nameOfAny(ui, node.object) : "(no target)";

	ImGui::SetNextItemOpen(!node.later, ImGuiCond_Appearing);
	const bool leaf = node.children.empty();
	const bool open = ImGui::TreeNodeEx("node", leaf ? ImGuiTreeNodeFlags_Leaf : 0, "%s", "");
	auto part = [&](const std::string& text, const ImVec4& c, bool isLink) {
		ImGui::SameLine(0.0f, ImGui::CalcTextSize(" ").x);
		if (ImGui::GetContentRegionAvail().x < ImGui::CalcTextSize(text.c_str()).x && ImGui::GetCursorPosX() > ImGui::GetCursorStartPos().x + 60.0f + depth * 21.0f) {
			ImGui::NewLine();
			ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 40.0f);
		}
		ImGui::PushStyleColor(ImGuiCol_Text, c);
		ImGui::TextUnformatted(text.c_str());
		ImGui::PopStyleColor();
		if (isLink) {
			if (ImGui::IsItemHovered()) {
				ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
				map.pointed.push_back(node.object);
			}
			if (ImGui::IsItemClicked()) clicked = node.object;
		}
	};
	const ImVec4 white = ImGui::GetStyleColorVec4(ImGuiCol_Text), linkColor = ImGui::ColorConvertU32ToFloat4(color);
	const ImVec4 yellow(1.0f, 0.8f, 0.35f, 1.0f);
	switch (node.type) {
	case Node::EVENT:
		if (!node.when.empty()) part(node.when + ":", grey, false);
		part(name, linkColor, node.object != nullptr);
		part(node.text, white, false);
		break;
	case Node::RULE:
		part("trigger", grey, false);
		part(name, linkColor, true);
		break;
	case Node::COMMAND:
		part(node.text + (node.text.ends_with("?") ? "" : ":"), white, false);
		part(name, linkColor, node.object != nullptr);
		break;
	}
	if (!node.stopped.empty())
		part("(" + node.stopped + ")", yellow, false);
	if (node.circle)
		part("(goes in a circle: this starts again and again)", yellow, false);
	else if (node.again)
		part("(again, see above)", grey, false);
	if (open) {
		if (!node.onlyIf.empty()) {
			ImGui::PushStyleColor(ImGuiCol_Text, yellow);
			std::string s = node.later ? "not at the start of the level, only if " : "only if ";
			for (size_t i = 0; i < node.onlyIf.size(); ++i) s += (i ? " and " : "") + node.onlyIf[i];
			ImGui::TextWrapped("%s", s.c_str());
			ImGui::PopStyleColor();
		}
		for (int child : node.children)
			if (CKObject* object = tree(ui, map, child, depth + 1))
				clicked = object;
		ImGui::TreePop();
	}
	else if (node.later) {
		ImGui::SameLine();
		ImGui::TextColored(grey, "(not at the start of the level)");
	}
	ImGui::PopID();
	return clicked;
}

void WhatIf::window(EditorInterface& ui, MapWindow& map)
{
	if (!show)
		return;
	if (!m_ready)
		again(ui, map);
	if (!m_checked)
		check(ui, map);
	ImGui::SetNextWindowPos({ 60.0f, 130.0f }, ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize({ 620.0f, 480.0f }, ImGuiCond_FirstUseEver);
	CKObject* clicked = nullptr;
	if (ImGui::Begin("What happens if...?", &show) && ImGui::BeginTabBar("tabs")) {
		if (ImGui::BeginTabItem("What happens if...?", nullptr, m_tab == 1 ? ImGuiTabItemFlags_SetSelected : 0)) {
			m_tab = 0;
			CKObject* selected = map.selected();
			if (!selected)
				ImGui::TextDisabled("Select something first, such as a pressure plate.");
			else {
				ImGui::Text("%s:", nameOfAny(ui, selected).c_str());
				const auto events = eventsOf(ui, map, selected);
				if (CKTrigger* rule = selected->dyncast<CKTrigger>()) {
					ImGui::SameLine();
					if (ImGui::Button("this trigger starts")) followRule(ui, map, rule);
				}
				else if (events.empty()) {
					ImGui::SameLine();
					ImGui::TextDisabled("no trigger waits for anything it does");
				}
				for (size_t i = 0; i < events.size(); ++i) {
					ImGui::PushID((int)i);
					ImGui::SameLine();
					if (ImGui::GetContentRegionAvail().x < ImGui::CalcTextSize(events[i].text.c_str()).x + 10.0f) ImGui::NewLine();
					if (ImGui::Button(events[i].text.c_str())) follow(ui, map, events[i].key);
					ImGui::PopID();
				}
			}
			ImGui::Separator();
			if (ImGui::BeginChild("chain")) {
				if (nodes.empty())
					ImGui::TextWrapped("Click on what should happen, and see step by step what follows.");
				else {
					clicked = tree(ui, map, 0, 0);
					if (cut) ImGui::TextDisabled("The chain is too long to show all of it.");
					ImGui::Spacing();
					ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
					ImGui::TextWrapped("This is a prediction for the start of the level, not a test. Effects of commands that nobody understands yet are missing.");
					ImGui::PopStyleColor();
				}
			}
			ImGui::EndChild();
			ImGui::EndTabItem();
		}
		if (ImGui::BeginTabItem(fmt::format("Warnings ({})###warnings", warnings.size()).c_str())) {
			if (warnings.empty())
				ImGui::TextDisabled("No trigger in this level looks broken.");
			for (size_t i = 0; i < warnings.size(); ++i) {
				ImGui::PushID((int)i);
				if (ImGui::Selectable(nameOfAny(ui, warnings[i].rule).c_str(), map.selected() == warnings[i].rule)) clicked = warnings[i].rule;
				ImGui::SetItemTooltip("Shows the trigger in Details.");
				ImGui::Indent();
				ImGui::TextWrapped("%s", warnings[i].text.c_str());
				ImGui::Unindent();
				ImGui::PopID();
			}
			ImGui::EndTabItem();
		}
		ImGui::EndTabBar();
	}
	ImGui::End();
	if (clicked)
		map.selectAny(ui, clicked);
}
