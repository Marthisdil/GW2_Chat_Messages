// SPDX-License-Identifier: LGPL-3.0-only
#include "PackUpdate.h"

#include <algorithm>
#include <memory>
#include <set>
#include <utility>

#include "Exchange.h"
#include "Schedule.h"

namespace PackUpdate
{
    namespace
    {
        using MacroTree::EChannel;
        using MacroTree::Line;
        using MacroTree::Node;

        bool SameLine(const Line& aA, const Line& aB)
        {
            if (aA.UnknownChannel != aB.UnknownChannel || aA.Message != aB.Message) return false;
            if (!aA.UnknownChannel.empty()) return true;
            return aA.Channel == aB.Channel
                && (aA.Channel != EChannel::Whisper || aA.WhisperTo == aB.WhisperTo)
                && (aA.Channel != EChannel::Squad || aA.SquadBroadcast == aB.SquadBroadcast);
        }

        bool SameFilter(const Node& aA, const Node& aB)
        {
            const auto modes = [](const Node& n) { return n.GameModes == MacroTree::GM_None ? MacroTree::GM_All : n.GameModes; };
            return modes(aA) == modes(aB)
                && std::set<int>(aA.MapIds.begin(), aA.MapIds.end()) == std::set<int>(aB.MapIds.begin(), aB.MapIds.end());
        }
    }

    bool SameNote(const std::string& aMine, const std::string& aPack)
    {
        if (aMine == MacroTree::Tree::CleanNote(aPack)) return true;
        const std::string first = aMine.substr(0, aMine.find('\n'));
        return Exchange::HasSourceTime(first) && aMine == Exchange::NoteWithSource(aPack, first);
    }

    bool SameContent(const Node& aMine, const Node& aPack)
    {
        if (aMine.Type != aPack.Type || aMine.IsChain() != aPack.IsChain() || !SameFilter(aMine, aPack)) return false;
        if (aMine.IsFolder()) return !aMine.IsChain() || SameNote(aMine.Note, aPack.Note);
        return aMine.RandomLine == aPack.RandomLine
            && std::equal(aMine.Lines.begin(), aMine.Lines.end(), aPack.Lines.begin(), aPack.Lines.end(), SameLine)
            && SameNote(aMine.Note, aPack.Note);
    }

    // --- Comparing ---

    namespace
    {
        using MacroTree::ENodeType;
        using MacroTree::ESection;
        using MacroTree::Tree;

        constexpr char     kJoin       = '\x1f';
        constexpr ESection kSections[] = {ESection::Library, ESection::Chains, ESection::Scheduled};

        std::string Lower(std::string aText)
        {
            for (char& c : aText)
                if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
            return aText;
        }

        std::string KeyOf(const std::string& aParent, const Node& aNode)
        {
            return (aParent.empty() ? std::string() : aParent + kJoin) + (aNode.IsMacro() ? 'm' : aNode.IsChain() ? 'c' : 'f') + Lower(aNode.Name);
        }

        std::string ParentKey(const std::string& aKey)
        {
            const size_t at = aKey.rfind(kJoin);
            return at == std::string::npos ? std::string() : aKey.substr(0, at);
        }

        bool IsInside(const std::string& aKey, const std::string& aFolder)
        {
            return aFolder.empty() ? !aKey.empty() : aKey.size() > aFolder.size() && aKey[aFolder.size()] == kJoin && aKey.compare(0, aFolder.size(), aFolder) == 0;
        }

        // A folder of a pack in one of the three versions: what's in it, by place.
        template <typename N>
        struct Contents
        {
            struct Item
            {
                std::string Key;
                N*          Node;
                size_t      Depth = 0; // below the pack's folder
            };
            std::vector<Item>         Items; // from the top, the folder itself first
            std::map<std::string, N*> At;
            std::set<std::string>     Holding; // folders with another marked folder right in them

            explicit Contents(N* aTop)
            {
                if (aTop) Add(*aTop, {}, 0);
            }
            N* Find(const std::string& aKey) const
            {
                const auto it = At.find(aKey);
                return it == At.end() ? nullptr : it->second;
            }

        private:
            void Add(N& aNode, const std::string& aKey, size_t aDepth)
            {
                Items.push_back({aKey, &aNode, aDepth});
                At.emplace(aKey, &aNode);
                for (const auto& c : aNode.Children)
                {
                    if (c->IsFolder() && c->Pack) Holding.insert(aKey);
                    else Add(*c, KeyOf(aKey, *c), aDepth + 1);
                }
            }
        };
        using PackContents = Contents<const Node>;

        std::vector<std::string> PathOf(const Node& aNode, const Node& aTop)
        {
            std::vector<std::string> out;
            for (const Node* n = &aNode; n && n != &aTop; n = n->Parent) out.push_back(n->Name);
            std::reverse(out.begin(), out.end());
            return out;
        }

        std::vector<std::string> ChildKeys(const Node& aFolder)
        {
            std::vector<std::string> out;
            for (const auto& c : aFolder.Children) out.push_back(KeyOf({}, *c));
            return out;
        }

        // Whether what both lists have comes in the same order.
        bool SameOrder(const std::vector<std::string>& aA, const std::vector<std::string>& aB)
        {
            const auto common = [](const std::vector<std::string>& aFrom, const std::vector<std::string>& aIn)
            {
                const std::set<std::string> in(aIn.begin(), aIn.end());
                std::vector<std::string> out;
                for (const std::string& k : aFrom)
                    if (in.count(k) != 0) out.push_back(k);
                return out;
            };
            return common(aA, aB) == common(aB, aA);
        }

        // A folder goes only when everything in it goes: a ticked one with something that stays isn't ticked any more.
        void SettleRemovals(Top& aTop)
        {
            std::set<std::string> staying;
            for (const Row& kept : aTop.Rows)
                if (kept.Removes() && !kept.Ticked)
                    for (std::string folder = ParentKey(kept.Key); !folder.empty() && staying.insert(folder).second;) folder = ParentKey(folder);
            for (Row& r : aTop.Rows)
                if (r.Removes() && r.Type == ENodeType::Folder && staying.count(r.Key) != 0) r.Ticked = false;
        }

        struct Comparer
        {
            const Contents<const Node> Mine, Old, Next;
            const bool HadOld, TrashOn;
            const int  Level; // the player's folder's
            // For a part of the pack the player has no folder for: whether they had one once.
            const bool HadPart = false;

            void AddTo(Top& aTop) const
            {
                std::map<std::string, const Row*> parents; // the added folders; Rows can't move them: reserved
                aTop.Rows.reserve(Next.Items.size() * 2 + Old.Items.size());
                for (const auto& item : Next.Items)
                {
                    if (const Node* mine = Mine.Find(item.Key)) AddBoth(aTop, item.Key, *mine, *item.Node);
                    else if (!item.Key.empty())
                    {
                        const auto parent = parents.find(ParentKey(item.Key));
                        aTop.Rows.push_back(Added(item, parent == parents.end() ? nullptr : parent->second));
                        if (item.Node->IsFolder()) parents[item.Key] = &aTop.Rows.back();
                    }
                }
                if (HadOld) AddTakenOut(aTop);
                SettleRemovals(aTop);
            }

        private:
            static Row RowFor(const std::string& aKey, const Node& aShown, const Node& aTop)
            {
                Row r;
                r.Key   = aKey;
                r.Type  = aShown.Type;
                r.Chain = aShown.IsChain();
                r.Path  = PathOf(aShown, aTop);
                return r;
            }

            Row Added(const PackContents::Item& aItem, const Row* aParent) const
            {
                Row r  = RowFor(aItem.Key, *aItem.Node, *Next.Items[0].Node);
                r.Pack = aItem.Node;
                r.Kind = HadPart || Old.Find(aItem.Key) || (aParent && aParent->Kind == EKind::YouDeleted) ? EKind::YouDeleted : EKind::New;
                r.TooDeep = (aParent && aParent->TooDeep) || (aItem.Node->IsFolder() && Level + static_cast<int>(aItem.Depth) > MacroTree::kMaxFolderDepth);
                r.Ticked  = r.Kind == EKind::New && HadOld && !r.TooDeep;
                return r;
            }

            void AddBoth(Top& aTop, const std::string& aKey, const Node& aMine, const Node& aNext) const
            {
                const Node* old = Old.Find(aKey);
                Row r  = RowFor(aKey, aMine, *Mine.Items[0].Node);
                r.Mine = aMine.Id;
                r.Pack = &aNext;
                r.LinkFile = !aMine.LinkFile.empty();
                if (old && aMine.IsMacro())
                {
                    r.TakeCooldown = old->CooldownSec != aNext.CooldownSec && aMine.CooldownSec == old->CooldownSec;
                    r.TakeSchedule = !Schedule::SameTimes(old->Schedule, aNext.Schedule) && Schedule::SameTimes(aMine.Schedule, old->Schedule);
                    r.TakeSound    = !Sound::Same(old->Schedule.Sound, aNext.Schedule.Sound) && Sound::Same(aMine.Schedule.Sound, old->Schedule.Sound);
                }
                const bool changes  = r.TakesAny() || !SameContent(aMine, aNext);
                const bool packSame = old && !r.TakesAny() && SameContent(*old, aNext);
                if (changes && !packSame)
                {
                    r.Kind   = old && SameContent(aMine, *old) ? EKind::Updated : EKind::YouChanged;
                    r.Ticked = r.Kind == EKind::Updated && !r.LinkFile;
                    aTop.Rows.push_back(r);
                }
                if (!old || !aMine.IsChain()) return;
                const std::vector<std::string> mine = ChildKeys(aMine), next = ChildKeys(aNext);
                if (SameOrder(mine, next) || !SameOrder(mine, ChildKeys(*old))) return;
                r.Kind     = EKind::Order;
                r.Ticked   = true;
                r.LinkFile = r.TakeCooldown = r.TakeSchedule = r.TakeSound = false;
                aTop.Rows.push_back(std::move(r));
            }

            void AddTakenOut(Top& aTop) const
            {
                std::set<std::string> staying; // folders with something of the player's own in them
                const auto stays = [&](std::string aFolder)
                {
                    for (; staying.insert(aFolder).second && !aFolder.empty();) aFolder = ParentKey(aFolder);
                };
                for (const std::string& folder : Mine.Holding) stays(folder);
                for (const auto& item : Mine.Items)
                    if (!item.Key.empty() && !Old.Find(item.Key)) stays(ParentKey(item.Key));
                for (const auto& item : Old.Items)
                {
                    const Node* mine = Mine.Find(item.Key);
                    if (item.Key.empty() || !mine || Next.Find(item.Key) || (mine->IsFolder() && staying.count(item.Key) != 0)) continue;
                    Row r      = RowFor(item.Key, *mine, *Mine.Items[0].Node);
                    r.Mine     = mine->Id;
                    r.LinkFile = !mine->LinkFile.empty();
                    r.Kind     = SameContent(*mine, *item.Node) ? EKind::TakenOut : EKind::TakenOutChanged;
                    r.Ticked   = r.Kind == EKind::TakenOut && TrashOn && !r.LinkFile;
                    aTop.Rows.push_back(std::move(r));
                }
            }
        };

        void FindMarked(const Node& aFolder, const std::string& aId, std::vector<const Node*>& aOut)
        {
            for (const auto& c : aFolder.Children)
            {
                if (!c->IsFolder() || c->IsChain()) continue;
                if (c->Pack && c->Pack->Id == aId) aOut.push_back(c.get());
                FindMarked(*c, aId, aOut);
            }
        }
    }

    std::map<std::string, const Node*> ByKey(const Node& aTop) { return PackContents(&aTop).At; }

    std::set<int> OldVersions(const Tree& aTree, const std::string& aId, int aTo)
    {
        std::vector<const Node*> folders;
        for (const ESection section : kSections) FindMarked(aTree.Top(section), aId, folders);
        std::set<int> out;
        for (const Node* f : folders)
            if (f->Pack->Version < aTo) out.insert(f->Pack->Version);
        while (out.size() > kMaxOldVersions) out.erase(out.begin());
        return out;
    }

    Plan Compare(const Tree& aTree, const std::string& aId, int aTo, const std::map<int, PackLibrary::PackagePtr>& aVersions, bool aTrashOn)
    {
        Plan out;
        out.Id = aId;
        out.To = aTo;
        const auto version = [&](int aVersion) -> const Exchange::Package*
        {
            const auto it = aVersions.find(aVersion);
            return it == aVersions.end() ? nullptr : it->second.get();
        };
        const Exchange::Package* next = version(aTo);
        if (!next) return out;
        out.Next = aVersions.at(aTo);

        std::map<ESection, std::vector<const Node*>> folders;
        std::set<int> versions;
        for (const ESection section : kSections)
        {
            FindMarked(aTree.Top(section), aId, folders[section]);
            for (const Node* f : folders[section]) versions.insert(f->Pack->Version);
        }
        if (versions.empty() || *versions.begin() >= aTo) return out;

        for (const ESection section : kSections)
        {
            const Node* pack = PackLibrary::TopFolder(*next, section);
            for (const Node* f : folders[section])
            {
                if (f->Pack->Version >= aTo) continue;
                const Exchange::Package* old = version(f->Pack->Version);
                Top top;
                top.Folder  = f->Id;
                top.Section = section;
                top.From    = f->Pack->Version;
                top.HadOld  = old != nullptr;
                top.Pack    = pack;
                Comparer{PackContents(f), PackContents(old ? PackLibrary::TopFolder(*old, section) : nullptr), PackContents(pack),
                         top.HadOld, aTrashOn, Tree::FolderLevel(*f)}.AddTo(top);
                out.Tops.push_back(std::move(top));
            }
            if (!folders[section].empty() || !pack) continue;
            // A part of the pack the player has no folder for: new, unless a version they had has it.
            const bool had = std::any_of(versions.begin(), versions.end(),
                                         [&](int v) { const auto* p = version(v); return p && PackLibrary::TopFolder(*p, section); });
            Top top;
            top.Section = section;
            top.HadOld  = had || std::all_of(versions.begin(), versions.end(), [&](int v) { return version(v) != nullptr; });
            top.Pack    = pack;
            Comparer{PackContents(nullptr), PackContents(nullptr), PackContents(pack), top.HadOld, aTrashOn, 1, had}.AddTo(top);
            out.Tops.push_back(std::move(top));
        }
        return out;
    }

    // --- The ticks ---

    void SetTick(Top& aTop, size_t aRow, bool aOn)
    {
        if (aRow >= aTop.Rows.size() || (aOn && aTop.Rows[aRow].TooDeep)) return;
        Row& row = aTop.Rows[aRow];
        row.Ticked = aOn;
        if (!row.Adds() && !row.Removes()) return;
        const bool adds = row.Adds();
        for (Row& r : aTop.Rows)
        {
            if (adds ? !r.Adds() : !r.Removes()) continue;
            if (row.Type == ENodeType::Folder && IsInside(r.Key, row.Key))
            {
                // What the player changed, or linked to a file, is only taken out when it's ticked itself.
                if (!aOn) r.Ticked = false;
                else if (adds ? !r.TooDeep : r.Kind == EKind::TakenOut && !r.LinkFile) r.Ticked = true;
            }
            else if (adds && aOn && IsInside(row.Key, r.Key)) r.Ticked = true;
        }
        if (!adds) SettleRemovals(aTop);
        else if (!aOn)
            // From the inside out: a folder nothing is added to any more isn't added either.
            for (std::string folder = ParentKey(row.Key); !folder.empty(); folder = ParentKey(folder))
            {
                const bool needed = std::any_of(aTop.Rows.begin(), aTop.Rows.end(), [&](const Row& r) { return r.Adds() && r.Ticked && IsInside(r.Key, folder); });
                if (needed) break;
                for (Row& r : aTop.Rows)
                    if (r.Adds() && r.Key == folder) r.Ticked = false;
            }
    }

    void KeepTicks(const Plan& aFrom, Plan& aTo)
    {
        for (Top& top : aTo.Tops)
        {
            const auto from = std::find_if(aFrom.Tops.begin(), aFrom.Tops.end(), [&](const Top& t) { return t.Folder == top.Folder && t.Section == top.Section; });
            if (from == aFrom.Tops.end()) continue;
            std::map<std::pair<std::string, EKind>, const Row*> rows;
            for (const Row& r : from->Rows) rows.emplace(std::pair(r.Key, r.Kind), &r);
            for (Row& r : top.Rows)
            {
                const auto it = rows.find(std::pair(r.Key, r.Kind));
                if (it != rows.end() && it->second->LinkFile == r.LinkFile && !r.TooDeep) r.Ticked = it->second->Ticked;
            }
            SettleRemovals(top);
        }
    }

    bool SameRows(const Plan& aA, const Plan& aB)
    {
        const auto sameRow = [](const Row& a, const Row& b)
        {
            return a.Kind == b.Kind && a.Mine == b.Mine && a.Ticked == b.Ticked && a.LinkFile == b.LinkFile && a.TooDeep == b.TooDeep
                && a.TakeCooldown == b.TakeCooldown && a.TakeSchedule == b.TakeSchedule && a.TakeSound == b.TakeSound && a.Key == b.Key;
        };
        const auto sameTop = [&](const Top& a, const Top& b)
        {
            return a.Folder == b.Folder && a.Section == b.Section && a.From == b.From && a.HadOld == b.HadOld
                && std::equal(a.Rows.begin(), a.Rows.end(), b.Rows.begin(), b.Rows.end(), sameRow);
        };
        return aA.Id == aB.Id && aA.To == aB.To && std::equal(aA.Tops.begin(), aA.Tops.end(), aB.Tops.begin(), aB.Tops.end(), sameTop);
    }

    std::vector<std::string> Lost(const Plan& aPlan)
    {
        std::vector<std::string> out;
        for (const Top& top : aPlan.Tops)
            for (const Row& r : top.Rows)
                if (r.Ticked && (r.Kind == EKind::YouChanged || r.Removes()))
                    out.push_back(!r.Path.empty() ? r.Path.back() : r.Pack ? r.Pack->Name : std::string());
        return out;
    }

    std::vector<std::string> MergeOrder(const std::vector<std::string>& aMine, const std::vector<std::string>& aNext, bool aUseNext)
    {
        const std::vector<std::string>& guest = aUseNext ? aMine : aNext;
        std::vector<std::string> out = aUseNext ? aNext : aMine;
        const std::set<std::string> there(out.begin(), out.end());
        const std::string* before = nullptr;
        for (const std::string& key : guest)
        {
            if (there.count(key) == 0) out.insert(before ? std::find(out.begin(), out.end(), *before) + 1 : out.begin(), key);
            before = &key;
        }
        return out;
    }

    // --- Applying ---

    namespace
    {
        std::string FirstLine(const std::string& aNote) { return aNote.substr(0, aNote.find('\n')); }

        // One of the player's folders of the pack, being updated.
        class Applier
        {
        public:
            Applier(Tree& aTree, const Top& aTop, Node* aFolder, const PackMark::Mark& aNew, const std::string& aSourceNote,
                    const std::string& aWhen, bool aTrashOn, Done& aDone)
                : m_Tree(aTree), m_Top(aTop), m_Mine(aFolder), m_Mark(std::make_shared<const PackMark::Mark>(aNew)),
                  m_SourceNote(aSourceNote), m_When(aWhen), m_TrashOn(aTrashOn), m_Done(aDone)
            {
                bool macros = false, noted = false;
                for (const auto& item : m_Mine.Items)
                {
                    m_ById[item.Node->Id] = item.Node;
                    macros = macros || item.Node->IsMacro();
                    noted  = noted || (item.Node->IsMacro() && Exchange::HasSourceTime(FirstLine(item.Node->Note)));
                }
                m_NoteNew = noted || !macros;
            }

            void Run()
            {
                for (const Row& r : m_Top.Rows)
                    if (r.Ticked && (r.Kind == EKind::Updated || r.Kind == EKind::YouChanged)) Count(Replace(r));
                TakeOut(); // first: a folder that's a chain now needs its name. What goes isn't in the new version, so nothing below asks for it.
                for (const Row& r : m_Top.Rows)
                    if (r.Ticked && r.Adds()) Count(!m_Mine.Find(r.Key) && Added(r.Key, r.Pack) != nullptr);
                Order();
                if (Node* top = m_Mine.Find({})) top->Pack = m_Mark;
            }

        private:
            Tree&                                   m_Tree;
            const Top&                              m_Top;
            Contents<Node>                          m_Mine;
            const std::shared_ptr<const PackMark::Mark> m_Mark;
            const std::string&                      m_SourceNote;
            const std::string&                      m_When;
            const bool                              m_TrashOn;
            Done&                                   m_Done;
            std::map<uint64_t, Node*>               m_ById;
            std::map<std::pair<const Node*, ENodeType>, std::set<std::string>> m_Names; // taken, in lower case
            std::set<const Node*>                   m_AddedTo; // chains with new macros
            bool                                    m_NoteNew = true;

            void Count(bool aDone)
            {
                if (aDone) m_Done.Count++;
                else m_Done.Ok = false;
            }

            Node* ById(uint64_t aId) const
            {
                const auto it = m_ById.find(aId);
                return it == m_ById.end() ? nullptr : it->second;
            }

            bool Replace(const Row& aRow)
            {
                Node* mine = ById(aRow.Mine);
                const Node* pack = aRow.Pack;
                if (!mine || !pack || mine->Type != pack->Type || mine->IsChain() != pack->IsChain()) return false;
                if (aRow.Kind == EKind::YouChanged && m_TrashOn) m_Tree.CopyToTrash(*mine, m_When);
                const bool changed = aRow.TakeCooldown || aRow.TakeSchedule || !SameContent(*mine, *pack); // more than its sound
                mine->GameModes = pack->GameModes;
                mine->MapIds    = pack->MapIds;
                if (mine->IsFolder())
                {
                    if (mine->IsChain()) mine->Note = Tree::CleanNote(pack->Note);
                    return true;
                }
                CopyMacro(*pack, *mine, Exchange::HasSourceTime(FirstLine(mine->Note)));
                if (aRow.TakeCooldown) mine->CooldownSec = pack->CooldownSec;
                if (aRow.TakeSchedule)
                {
                    const Sound::Choice sound = mine->Schedule.Sound;
                    mine->Schedule       = pack->Schedule;
                    mine->Schedule.Sound = sound;
                }
                if (aRow.TakeSound) mine->Schedule.Sound = pack->Schedule.Sound;
                Fit(*mine);
                if (changed) m_Done.Changed.push_back(mine->Id);
                return true;
            }

            void CopyMacro(const Node& aPack, Node& aMine, bool aNoted) const
            {
                aMine.Lines      = aPack.Lines;
                aMine.RandomLine = aPack.RandomLine;
                aMine.Note       = aNoted && !m_SourceNote.empty() ? Exchange::NoteWithSource(aPack.Note, m_SourceNote) : Tree::CleanNote(aPack.Note);
            }

            // What a macro can't have where it is.
            static void Fit(Node& aMacro)
            {
                switch (MacroTree::SectionOf(aMacro))
                {
                case ESection::Library:   aMacro.Schedule = {}; break;
                case ESection::Chains:    MacroTree::StripForChain(aMacro); break;
                case ESection::Scheduled: MacroTree::StripForScheduled(aMacro); break;
                }
            }

            // The player's item at a place in the pack, made with the folders it needs when it isn't there; null when it
            // would be too deep.
            Node* Added(const std::string& aKey, const Node* aPack)
            {
                if (Node* there = m_Mine.Find(aKey)) return there;
                if (!aPack) return nullptr;
                Node* parent = aKey.empty() ? &m_Tree.Top(m_Top.Section) : Added(ParentKey(aKey), aPack->Parent);
                if (!parent || (aPack->IsFolder() && Tree::FolderLevel(*parent) >= MacroTree::kMaxFolderDepth)) return nullptr;
                Node* made = m_Tree.AddKnownFree(parent, aPack->Type, FreeName(*parent, *aPack), MacroTree::GroupOf(*aPack)).Target;
                if (!made) return nullptr;
                made->GameModes = aPack->GameModes;
                made->MapIds    = aPack->MapIds;
                made->Colour    = aPack->Colour;
                made->Extra     = aPack->Extra;
                if (made->IsFolder())
                {
                    made->Expanded = aPack->Expanded;
                    if (made->IsChain()) made->Note = Tree::CleanNote(aPack->Note);
                }
                else
                {
                    CopyMacro(*aPack, *made, m_NoteNew);
                    made->CooldownSec = aPack->CooldownSec;
                    made->Schedule    = aPack->Schedule;
                    Fit(*made);
                    if (parent->IsChain()) m_AddedTo.insert(parent);
                }
                m_Mine.At[aKey] = made;
                return made;
            }

            // The pack's name, or "Name (2)" when aParent has one.
            std::string FreeName(const Node& aParent, const Node& aPack)
            {
                const auto place = m_Names.try_emplace(std::pair(&aParent, aPack.Type));
                std::set<std::string>& names = place.first->second;
                if (place.second)
                    for (const auto& c : aParent.Children)
                        if (c->Type == aPack.Type) names.insert(Lower(c->Name));
                std::string name = Tree::CleanName(aPack.Name);
                for (int n = 2; name.empty() || !names.insert(Lower(name)).second; n++) name = Tree::NumberedName(aPack.Name, n);
                return name;
            }

            void TakeOut()
            {
                std::set<uint64_t> going, gone;
                for (const Row& r : m_Top.Rows)
                    if (r.Ticked && r.Removes()) going.insert(r.Mine);
                for (const Row& r : m_Top.Rows) // a folder comes before what's in it
                {
                    if (!r.Ticked || !r.Removes()) continue;
                    if (gone.count(r.Mine) != 0)
                    {
                        m_Done.Count++; // with its folder
                        continue;
                    }
                    Node* mine = ById(r.Mine);
                    if (!mine || mine->Type != r.Type || !mine->Parent)
                    {
                        m_Done.Ok = false;
                        continue;
                    }
                    if (!AllGoing(*mine, going)) continue; // something in it stays, so it does too
                    AddIds(*mine, gone);
                    if (m_TrashOn) m_Tree.MoveToTrash(*mine, m_When);
                    else m_Tree.Delete(*mine);
                    m_Done.Count++;
                }
            }

            static bool AllGoing(const Node& aNode, const std::set<uint64_t>& aGoing)
            {
                return aGoing.count(aNode.Id) != 0 && std::all_of(aNode.Children.begin(), aNode.Children.end(), [&](const auto& c) { return AllGoing(*c, aGoing); });
            }

            static void AddIds(const Node& aNode, std::set<uint64_t>& aOut)
            {
                aOut.insert(aNode.Id);
                for (const auto& c : aNode.Children) AddIds(*c, aOut);
            }

            void Order()
            {
                std::set<std::string> ordered;
                for (const Row& r : m_Top.Rows)
                    if (r.Kind == EKind::Order && r.Ticked) ordered.insert(r.Key);
                // A chain that's still in the new version can't have been taken out above.
                for (const auto& item : PackContents(m_Top.Pack).Items)
                {
                    if (!item.Node->IsChain()) continue;
                    Node* mine = m_Mine.Find(item.Key);
                    if (!mine || (m_AddedTo.count(mine) == 0 && ordered.count(item.Key) == 0)) continue;
                    Reorder(*mine, *item.Node, ordered.count(item.Key) != 0);
                    if (ordered.erase(item.Key) != 0) m_Done.Count++;
                }
                if (!ordered.empty()) m_Done.Ok = false;
            }

            void Reorder(Node& aMine, const Node& aPack, bool aTicked) const
            {
                std::map<std::string, std::unique_ptr<Node>> children;
                std::vector<std::string> mine, next;
                for (auto& c : aMine.Children)
                {
                    const std::string key = KeyOf({}, *c);
                    if (m_ById.count(c->Id) != 0) mine.push_back(key); // not just added
                    children.emplace(key, std::move(c));
                }
                for (const std::string& key : ChildKeys(aPack))
                    if (children.count(key) != 0) next.push_back(key);
                aMine.Children.clear();
                for (const std::string& key : MergeOrder(mine, next, aTicked || SameOrder(mine, next)))
                    aMine.Children.push_back(std::move(children[key]));
            }
        };
    }

    Done Apply(Tree& aTree, const Plan& aPlan, const PackMark::Mark& aNew, const std::string& aSourceNote, const std::string& aWhen, bool aTrashOn)
    {
        Done done;
        for (const Top& top : aPlan.Tops)
        {
            Node* folder = nullptr;
            if (top.Folder != 0)
            {
                folder = aTree.Find(top.Folder);
                if (!folder || !folder->IsFolder() || !folder->Pack || folder->Pack->Id != aPlan.Id || MacroTree::SectionOf(*folder) != top.Section)
                {
                    done.Ok = false;
                    continue;
                }
            }
            Applier(aTree, top, folder, aNew, aSourceNote, aWhen, aTrashOn, done).Run();
        }
        return done;
    }
}
