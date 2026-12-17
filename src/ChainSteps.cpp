// SPDX-License-Identifier: LGPL-3.0-only
#include "ChainSteps.h"

#include <algorithm>
#include <cstdio>

#include <nlohmann/json.hpp>

namespace ChainSteps
{
    namespace
    {
        bool ParseId(const std::string& s, uint64_t& aOut)
        {
            if (s.size() != 16) return false;
            uint64_t v = 0;
            for (char c : s)
            {
                int d;
                if (c >= '0' && c <= '9') d = c - '0';
                else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
                else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
                else return false;
                v = (v << 4) | static_cast<uint64_t>(d);
            }
            if (v == 0) return false;
            aOut = v;
            return true;
        }

        std::string IdText(uint64_t aId)
        {
            char buf[17];
            std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(aId));
            return buf;
        }

        int IndexOf(const std::vector<uint64_t>& aSteps, uint64_t aId)
        {
            if (aId == 0) return -1;
            for (size_t i = 0; i < aSteps.size(); i++)
                if (aSteps[i] == aId) return static_cast<int>(i);
            return -1;
        }
    }

    int Resolve(const std::vector<uint64_t>& aSteps, const Pos* aSaved)
    {
        if (aSteps.empty()) return -1;
        if (!aSaved) return 0;
        const int found = IndexOf(aSteps, aSaved->Macro);
        if (found >= 0) return found;
        return std::clamp(aSaved->Step, 0, static_cast<int>(aSteps.size()) - 1);
    }

    Pos At(const std::vector<uint64_t>& aSteps, int aIndex)
    {
        if (aSteps.empty()) return Pos{};
        const int i = std::clamp(aIndex, 0, static_cast<int>(aSteps.size()) - 1);
        return Pos{aSteps[static_cast<size_t>(i)], i};
    }

    bool HasPrev(int aIndex, size_t aCount) { return aCount > 0 && aIndex > 0; }
    bool HasNext(int aIndex, size_t aCount) { return aIndex >= 0 && static_cast<size_t>(aIndex) + 1 < aCount; }
    bool AtLast(int aIndex, size_t aCount) { return aCount > 0 && aIndex >= 0 && static_cast<size_t>(aIndex) + 1 == aCount; }

    std::string Counter(int aIndex, size_t aCount)
    {
        if (aCount == 0 || aIndex < 0) return "0/0";
        return std::to_string(aIndex + 1) + "/" + std::to_string(aCount);
    }

    uint64_t KeyTarget(uint64_t aLast, const std::vector<uint64_t>& aShown)
    {
        if (aLast != 0)
            for (uint64_t id : aShown)
                if (id == aLast) return aLast;
        return aShown.size() == 1 ? aShown.front() : 0;
    }

    // --- The saved places --------------------------------------------------------------------------

    void Positions::FromJson(const nlohmann::json& aJson)
    {
        m_Map.clear();
        m_Gen++;
        if (!aJson.is_object()) return;
        for (auto it = aJson.begin(); it != aJson.end(); ++it)
        {
            if (m_Map.size() >= kMaxEntries) break;
            uint64_t chain = 0;
            if (!ParseId(it.key(), chain) || !it.value().is_object()) continue;
            const nlohmann::json& v = it.value();
            const auto macro = v.find("macro");
            const auto step  = v.find("step");
            Pos p;
            if (macro == v.end() || !macro->is_string() || !ParseId(macro->get<std::string>(), p.Macro)) continue;
            if (step == v.end() || !step->is_number_integer()) continue;
            const long long s = step->get<long long>();
            if (s < 0 || s > kMaxStep) continue;
            p.Step = static_cast<int>(s);
            m_Map[chain] = p;
        }
    }

    nlohmann::json Positions::ToJson() const
    {
        nlohmann::json j = nlohmann::json::object();
        for (const auto& kv : m_Map)
            j[IdText(kv.first)] = {{"macro", IdText(kv.second.Macro)}, {"step", kv.second.Step}};
        return j;
    }

    const Pos* Positions::Get(uint64_t aChain) const
    {
        const auto it = m_Map.find(aChain);
        return it == m_Map.end() ? nullptr : &it->second;
    }

    bool Positions::Set(uint64_t aChain, const Pos& aPos)
    {
        if (aChain == 0) return false;
        const auto it = m_Map.find(aChain);
        if (it != m_Map.end() && it->second == aPos) return false;
        if (it == m_Map.end() && m_Map.size() >= kMaxEntries) return false;
        m_Map[aChain] = aPos;
        m_Gen++;
        return true;
    }

    bool Positions::Remove(uint64_t aChain)
    {
        if (m_Map.erase(aChain) == 0) return false;
        m_Gen++;
        return true;
    }

    std::vector<uint64_t> Positions::Chains() const
    {
        std::vector<uint64_t> r;
        r.reserve(m_Map.size());
        for (const auto& kv : m_Map) r.push_back(kv.first);
        return r;
    }

    Fix Check(const std::vector<uint64_t>* aSteps, bool aInTrash, const Pos& aSaved)
    {
        Fix f;
        if (!aSteps)
        {
            f.Act = aInTrash ? EFix::Keep : EFix::Drop;
            return f;
        }
        if (aSteps->empty()) return f; // kept: a macro added later starts where the step was
        const Pos now = At(*aSteps, Resolve(*aSteps, &aSaved));
        if (now != aSaved)
        {
            f.Act = EFix::Update;
            f.To  = now;
        }
        return f;
    }
}
