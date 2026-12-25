// SPDX-License-Identifier: LGPL-3.0-only
#include "PackCheck.h"

#include <functional>

#include <nlohmann/json.hpp>

#include "ChatLine.h"
#include "Exchange.h"
#include "MacroTree.h"
#include "Placeholders.h"
#include "Schedule.h"
#include "SendPlan.h"

using namespace MacroTree;
using nlohmann::json;

namespace
{
    // Windows' number for UTF-8: SendPlan finds no character missing from it, so what it still
    // refuses is wrong on every PC.
    constexpr unsigned kUtf8 = 65001;

    // Errors for the submitter, at most kMaxErrors; the rest is only counted.
    class ErrorList
    {
    public:
        void Add(std::string aText)
        {
            if (m_Items.size() < PackCheck::kMaxErrors) m_Items.push_back(std::move(aText));
            else m_More++;
        }
        bool Empty() const { return m_Items.empty(); }
        std::vector<std::string> Take()
        {
            if (m_More > 0) m_Items.push_back("...and " + std::to_string(m_More) + " more.");
            m_More = 0;
            return std::move(m_Items);
        }

    private:
        std::vector<std::string> m_Items;
        size_t                   m_More = 0;
    };

    constexpr ESection kSections[] = {ESection::Library, ESection::Chains, ESection::Scheduled};

    // Every item below aTop with its path ("Raids > Pull"). Called only for a tree the import read
    // without a warning, so it's at most kMaxFolderDepth folders deep.
    template <typename N, typename Fn>
    void ForEach(N& aTop, const std::string& aPath, const Fn& aFn)
    {
        for (const auto& child : aTop.Children)
        {
            const std::string path = aPath.empty() ? child->Name : aPath + " > " + child->Name;
            aFn(*child, path);
            ForEach(static_cast<N&>(*child), path, aFn);
        }
    }

    template <typename T, typename Fn>
    void ForEachItem(T& aTree, const Fn& aFn)
    {
        for (const ESection s : kSections) ForEach(aTree.Top(s), std::string(), aFn);
    }

    void CheckName(const std::string& aName, ErrorList& aErrors)
    {
        std::string valid = aName;
        if (ChatLine::RepairUtf8(valid)) aErrors.Add("The pack's name isn't valid text.");
        else if (aName.size() > kMaxNameLength)
            aErrors.Add("The pack's name is too long: a folder's name has room for " + std::to_string(kMaxNameLength) +
                        " bytes (fewer characters in some languages).");
        else if (aName.empty() || Tree::CleanName(aName) != aName)
            aErrors.Add("The pack's name is empty or has spaces around it.");
    }

    void CheckMacro(const Node& aMacro, const std::string& aPath, ErrorList& aErrors)
    {
        if (aMacro.Schedule.Kind == Schedule::EKind::Unknown)
            aErrors.Add(aPath + ": its schedule is from a newer version of the addon.");
        bool anyText = false;
        for (size_t i = 0; i < aMacro.Lines.size(); i++)
        {
            Line line = aMacro.Lines[i];
            const std::string where = aPath + ", line " + std::to_string(i + 1) + ": ";
            if (!line.UnknownChannel.empty())
            {
                aErrors.Add(where + "its channel is from a newer version of the addon.");
                continue;
            }
            const bool whisper = line.Channel == EChannel::Whisper;
            if (Placeholders::UsesRemoved(line.Message) || (whisper && Placeholders::UsesRemoved(line.WhisperTo)))
            {
                aErrors.Add(where + "{txt} and {json} aren't available any more.");
                continue;
            }
            if (whisper && !line.WhisperTo.empty() && !Placeholders::HasPlaceholders(line.WhisperTo))
                aErrors.Add(where + "it's a whisper to a name. Leave the name empty, so each player fills in their own.");
            if (line.Message.empty()) continue;
            anyText = true;
            // As a send checks it. A whisper without a name is fine here: the player fills it in.
            if (whisper && line.WhisperTo.empty()) line.WhisperTo = "X";
            const std::string error = SendPlan::Build({line}, true, {}, kUtf8).Error;
            if (!error.empty())
            {
                const std::string own = "Line 1: "; // its number in the one-line macro
                aErrors.Add(where + (error.compare(0, own.size(), own) == 0 ? error.substr(own.size()) : error));
            }
        }
        if (!anyText) aErrors.Add(aPath + ": it has nothing to send.");
    }

    // The top items of every section as an export.
    json ExportAll(const Tree& aTree)
    {
        std::vector<const Node*> all;
        for (const ESection s : kSections)
            for (const auto& c : aTree.Top(s).Children) all.push_back(c.get());
        return Exchange::ExportJson(all);
    }
}

PackCheck::Result PackCheck::Run(const std::string& aJson, const std::string& aName, int aMaxFormat)
{
    Result result;
    ErrorList errors;
    const auto refused = [&]() {
        if (errors.Empty()) return false;
        result.Errors = errors.Take();
        return true;
    };

    CheckName(aName, errors);
    if (aJson.size() > kMaxFileBytes) errors.Add("The file is over 1 MB.");
    if (refused()) return result;

    // The addon's own import. Anything it would warn about isn't published.
    Exchange::Package pack = Exchange::FromJsonText(aJson);
    if (!pack.Ok()) errors.Add(pack.Error);
    for (const std::string& w : pack.Warnings) errors.Add(w);
    if (refused()) return result;
    const json file = json::parse(aJson, nullptr, false);
    if (const auto kind = file.find("kind"); kind != file.end() && *kind == "library")
        errors.Add("This is your whole library. Export only what you want to share (Import and export > Export...) "
                   "and send that file.");
    if (refused()) return result;

    size_t macros = 0;
    ForEachItem(static_cast<const Tree&>(pack.Items), [&](const Node& aItem, const std::string& aPath) {
        if (!aItem.IsMacro()) return;
        macros++;
        CheckMacro(aItem, aPath, errors);
    });
    if (macros == 0) errors.Add("There are no macros in it.");
    if (macros > kMaxMacros)
        errors.Add("It has " + std::to_string(macros) + " macros. A pack can have at most " + std::to_string(kMaxMacros) + " macros.");
    if (refused()) return result;

    const json out = ExportAll(pack.Items);
    if (const int format = out["format"].get<int>(); format > aMaxFormat)
        errors.Add("It needs a newer version of the addon than the released one (scheduled macros, for example).");
    std::string text = out.dump(2, ' ', false, json::error_handler_t::replace) + "\n";
    if (text.size() > kMaxFileBytes) errors.Add("The pack is over 1 MB.");
    if (refused()) return result;
    result.PackJson = std::move(text);
    return result;
}
