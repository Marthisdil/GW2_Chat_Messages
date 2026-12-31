// SPDX-License-Identifier: LGPL-3.0-only
#include "Ui.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cfloat>
#include <cmath>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <optional>
#include <random>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>

#include "imgui.h"
#include "imgui_internal.h" // BringWindowToDisplayFront: keep the error window on top

#include "Languages.h"
#include "LibraryOrder.h"
#include "Localization.h"

#include "Advanced.h"
#include "AlertText.h"
#include "Backups.h"
#include "ButtonPicker.h"
#include "ChainSteps.h"
#include "CharPicker.h"
#include "BuildStamp.h"
#include "HostInfo.h"
#include "ChatLine.h"
#include "ChatLook.h"
#include "ChatShorts.h"
#include "ChatWait.h"
#include "CodePage.h"
#include "Cooldown.h"
#include "EditorLayout.h"
#include "ErrorReport.h"
#include "Examples.h"
#include "Exchange.h"
#include "FolderColours.h"
#include "GameBinds.h"
#include "GameCursor.h"
#include "Globals.h"
#include "Hotkeys.h"
#include "KeyFiles.h"
#include "LabelText.h"
#include "LinkSync.h"
#include "MapNames.h"
#include "MacroTree.h"
#include "Mumble.h"
#include "PasteRules.h"
#include "PieTheme.h"
#include "PieUi.h"
#include "ReportForm.h"
#include "Placeholders.h"
#include "QuickLists.h"
#include "QuickWindow.h"
#include "OnScreenButtons.h"
#include "RandomLine.h"
#include "ScheduleBoxes.h"
#include "Sound.h"
#include "SoundPlayer.h"
#include "ReleaseNotes.h"
#include "resource.h"
#include "Search.h"
#include "SetupCheck.h"
#include "ShareCode.h"
#include "SendLog.h"
#include "SendPlan.h"
#include "Sender.h"
#include "PackConnect.h"
#include "PackFetch.h"
#include "PackLibrary.h"
#include "PackMark.h"
#include "PackShare.h"
#include "PackUpdate.h"
#include "PathText.h"
#include "Perf.h"
#include "PerfRecorder.h"
#include "PerfSample.h"
#include "Checklist.h"
#include "FolderDialog.h"
#include "ScreenshotMode.h"
#ifdef CHATMSG_CHAR_LAB
#include "CharLabUi.h"
#endif
#include "Storage.h"
#include "SymbolFont.h"
#include "UiFont.h"
#include "Welcome.h"

using namespace MacroTree;
using UiFont::Px;
using Localization::Fmt;

namespace
{
    constexpr const char* kDragPayload     = "CHATMSG_NODE";
    // Pop-up titles: translated with T() where drawn; "###" keeps the ID the same in every language.
    constexpr char kNamePopup[]    = TX("Name###chatmsg_name");
    constexpr char kDeletePopup[]  = TX("Delete?###chatmsg_delete");
    constexpr char kRestorePopup[] = TX("Restore?###chatmsg_restore");
    constexpr char kPurgePopup[]   = TX("Delete permanently?###chatmsg_purge");
    constexpr char kCancelBoxesPopup[] = TX("Cancel all?###chatmsg_cancel_boxes");
    // One pop-up, whose title says where the macro goes (DrawSectionMovePopup).
    constexpr char kSectionMovePopup[]   = "###chatmsg_section_move";
    constexpr char kChainMoveTitle[]     = TX("Move it into the chain?###chatmsg_section_move");
    constexpr char kScheduledMoveTitle[] = TX("Move it to Scheduled?###chatmsg_section_move");
    constexpr char kUnscheduleTitle[]    = TX("Move it out of Scheduled?###chatmsg_section_move");
    constexpr char kSeriesMoveTitle[]    = TX("Move it into the schedule chain?###chatmsg_section_move");
    constexpr char kOutOfSeriesTitle[]   = TX("Move it out of the schedule chain?###chatmsg_section_move");
    constexpr char kExamplesReplacePopup[] = TX("Replace the examples?###chatmsg_examples_replace");
    constexpr char kExamplesAgainPopup[]   = TX("Add the examples again?###chatmsg_examples_again");
    constexpr char kKeyClashPopup[]        = TX("This key is already used###chatmsg_key_clash");
    constexpr char kKeyStepsPopup[]        = TX("Your game keys###chatmsg_key_steps");
    constexpr char kWelcomeWindow[]        = TX("Welcome to Chat Messages###chatmsg_welcome");
    constexpr const char* kTrashSetting    = "trash_bin";
    // settings.json "examples_added": the starter library was added (or a library already
    // existed), so a macros.json removed later on purpose doesn't bring the examples back.
    constexpr const char* kExamplesSetting = "examples_added";
    bool s_ExamplesAdded   = false; // that setting
    bool s_ExamplesRequest = false; // "Add the example macros" was clicked: the library window asks
    constexpr double      kSaveDelaySec    = 0.75; // batch quick edits (e.g. several expands) into one write
    constexpr double      kStatusShowSec   = 6.0;

    const ImVec4 kWarnColor  {1.00f, 0.80f, 0.35f, 1.0f};
    const ImVec4 kErrorColor {1.00f, 0.45f, 0.40f, 1.0f};
    const ImVec4 kOkColor    {0.55f, 0.85f, 0.50f, 1.0f}; // "Check my setup": OK
    const ImVec4 kFolderColor{0.88f, 0.86f, 0.70f, 1.0f};
    const ImVec4 kStarColor{1.0f, 0.78f, 0.25f, 1.0f}; // a pack's rating
    const ImVec4 kTrashColor {0.62f, 0.62f, 0.62f, 1.0f};
    const ImVec4 kChainsColor{0.70f, 0.82f, 0.95f, 1.0f}; // the Chains node's name
    const ImVec4 kScheduledColor{0.74f, 0.93f, 0.82f, 1.0f}; // the Scheduled node's name

    // A folder's name colour: its palette colour, or the default folder colour (also for a key a
    // newer version added). Eight string compares at most: cheap enough per drawn row.
    ImVec4 FolderColourVec(const MacroTree::Node& aFolder)
    {
        const FolderColours::Entry* e = FolderColours::Find(aFolder.Colour);
        return e ? ImVec4(e->R, e->G, e->B, 1.0f) : kFolderColor;
    }
    const ImVec4 kCountNearColor {1.00f, 0.92f, 0.15f, 1.0f}; // character counter, 150+: yellow
    // The first-run colour: the tour's outline around the part a step is about, and the border of
    // the tour's box and the welcome window.
    constexpr ImU32 kTourColor = IM_COL32(255, 200, 60, 255);

    // The look of the first-run windows (the tour's box, the welcome), so they stand out from the
    // library under them: the tour's yellow as a thick border, a solid background (Nexus' is
    // see-through) and a little more room inside, in whole pixels (a fraction made ImGui add a
    // scrollbar to a box that fits its text, 2026-11-30). Push right before Begin and pop right
    // after it: Begin has read them by then, and nothing drawn inside should get them.
    void PushStandOut()
    {
        ImVec4 bg = ImGui::GetStyle().Colors[ImGuiCol_WindowBg];
        bg.w = 1.0f;
        ImGui::PushStyleColor(ImGuiCol_WindowBg, bg);
        ImGui::PushStyleColor(ImGuiCol_Border, kTourColor);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, Px(3.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, Px(4.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(std::floor(Px(12.0f)), std::floor(Px(10.0f))));
    }

    void PopStandOut()
    {
        ImGui::PopStyleVar(3);
        ImGui::PopStyleColor(2);
    }
    const ImVec4 kCountCloseColor{1.00f, 0.20f, 0.20f, 1.0f}; // 180+ and over: bright red

    ImVec4 ChannelColorVec(EChannel aChannel); // defined with the macro editor

    Tree s_Tree;
    bool s_ShowMainWindow = false;

    // Saving
    bool   s_Dirty      = false;
    double s_SaveAt     = 0.0;
    uint64_t s_TreeGen  = 0; // counts the library's changes (MarkDirty), for the backups
    bool   s_SaveFailed = false;
    bool   s_Unloading  = false; // in Ui::Shutdown, outside a frame: no ImGui clock (SEC-050)

    // Messages from loading, shown until dismissed.
    std::vector<std::string> s_LoadMessages;
    // Short-lived status line (e.g. why a move was refused).
    std::string s_Status; // good news only; errors open the error window (ShowError)
    double      s_StatusUntil = 0.0;
    bool        s_StatusExport = false; // the status is "Exported to ...": offer the exports folder

    uint64_t s_SelectedId = 0;

    // Search box above the tree (docs/design.md, "Search"). s_Search is worked out every frame
    // before the tree is drawn; while it's active, only matches (and their folders) are shown,
    // and dragging and Move up/down are off.
    char           s_SearchBuf[128] = {};
    bool           s_SearchFocus    = false; // Ctrl+F: put the cursor in the box next frame
    bool           s_ActiveOnly     = false; // settings.json "active_only": only macros active here
    constexpr const char* kActiveOnlySetting = "active_only";
    constexpr const char* kRecentSetting      = "recently_sent"; // the macros sent last (QuickLists.h)
    constexpr const char* kRecentCountSetting = "recent_count";  // how many the quick menu shows
    Search::Result s_Search;
    // The folded texts both searches (the library's and the quick menu's) look in, kept per node
    // so a search, a key typed in the box or the twice-a-second refresh doesn't fold the whole
    // library again; it notices edited texts itself (Search::FoldCache).
    Search::FoldCache s_FoldCache;

    // The fold cache's generation (Search::FoldCache::SetGen): a new one whenever the library
    // changes (s_TreeGen) or the language does (a hotkey is searched by its name as shown).
    uint64_t FoldGen()
    {
        static uint64_t                     s_Gen      = 0;
        static uint64_t                     s_SeenTree = ~0ull;
        static const Localization::Catalog* s_SeenLang = nullptr;
        if (s_SeenTree != s_TreeGen || s_SeenLang != Localization::Active())
        {
            s_SeenTree = s_TreeGen;
            s_SeenLang = Localization::Active();
            s_Gen++;
        }
        return s_Gen;
    }

    // Fills the fold cache a few nodes a frame while the library or the quick menu is open, so
    // the first search finds it ready instead of folding the whole library in one frame (X6 with
    // b01dbfd: 2.6 ms). The nodes are listed once per library change (s_TreeGen; the pointers are
    // only used while it's unchanged), then kWarmPerFrame a frame; nothing once all are done.
    constexpr size_t kWarmPerFrame = 32; // about 0.1 ms a frame; 1,065 macros in about half a second
    std::vector<const MacroTree::Node*> s_WarmList;
    size_t                              s_WarmPos = 0;
    uint64_t                            s_WarmGen = ~0ull;

    void WarmSearch()
    {
        const PerfRec::Scope perf(Perf::Section::Search);
        const uint64_t gen = FoldGen();
        if (gen != s_WarmGen)
        {
            s_WarmGen = gen;
            s_WarmPos = 0;
            s_WarmList.clear();
            std::vector<const MacroTree::Node*> todo{&s_Tree.Root(), &s_Tree.Chains(), &s_Tree.Scheduled(), &s_Tree.ScheduleChains()};
            while (!todo.empty())
            {
                const MacroTree::Node* n = todo.back();
                todo.pop_back();
                for (const auto& c : n->Children)
                {
                    s_WarmList.push_back(c.get());
                    todo.push_back(c.get());
                }
            }
        }
        if (s_WarmPos >= s_WarmList.size()) return;
        s_FoldCache.SetGen(gen);
        const size_t end = std::min(s_WarmList.size(), s_WarmPos + kWarmPerFrame);
        for (; s_WarmPos < end; ++s_WarmPos) s_FoldCache.Warm(*s_WarmList[s_WarmPos]);
    }

    // Runs a search with the fold cache, timed on its own for the frame recorder. aAllTrees: the
    // Chains, Scheduled and Schedule Chains trees too (the library's search; the quick menu's and the
    // button picker's don't).
    void RunSearch(const std::string& aQuery, const Search::Where& aWhere, Search::Result& aOut, bool aAllTrees = false)
    {
        const PerfRec::Scope perf(Perf::Section::Search);
        s_FoldCache.SetGen(FoldGen());
        // Only the library's search, which looks at all four trees, prunes the shared cache: the
        // others would drop every chained and scheduled macro's entry, folded again at the next
        // library search.
        if (aAllTrees)
            Search::Run(s_Tree.Root(), {&s_Tree.Chains(), &s_Tree.Scheduled(), &s_Tree.ScheduleChains()}, aQuery, aWhere, aOut, &s_FoldCache, true);
        else Search::Run(s_Tree.Root(), std::initializer_list<const Node*>{}, aQuery, aWhere, aOut, &s_FoldCache, false);
    }
    const ImU32    kSearchHighlight = IM_COL32(255, 215, 0, 80);

    // What s_Search was worked out for (UpdateSearch).
    struct SearchCache
    {
        bool        Valid = false;
        std::string Query;
        bool        ActiveOnly = false;
        uint8_t     Mode  = 0;
        uint32_t    MapId = 0;
        uint64_t    Gen   = 0;
        const void* Lang  = nullptr; // Localization::Active(): the labels are translated
        double      At    = 0.0;
    };
    SearchCache s_SearchCache;

    // A tree row's text, and where the search matched in its name, built once per search change
    // (UpdateSearch clears them) instead of every frame.
    struct RowLabel
    {
        std::string Text;
        bool        Highlight = false;
        size_t      At = 0, Len = 0; // the match in the name
        size_t      NameAt = 0;       // where the name begins in Text (a stage's number comes first)
        std::string Tag;              // "[Party + Say]": the channels, in grey after the text (setting on)
        float       TextW = 0.0f;     // Text's and Tag's widths at TextFont (for where Tag goes)
        float       TagW = 0.0f;
        float       TextFont = 0.0f;  // the font size they were measured at (0 = not yet)
    };
    std::unordered_map<uint64_t, RowLabel> s_RowLabels;

    // settings.json "channel_tags": a macro's channels in grey after its name in the library tree
    // and the quick menu, not only its colour (off by default).
    bool s_ChannelTags = false;
    // Pie UI's theme on our windows (docs/design.md, "Pie UI theme"): the setting, the last theme
    // copied from PieUi (with its generation), and how many colours this frame pushed.
    bool            s_PieThemeOn  = false;
    PieTheme::Theme s_PieTheme;
    uint32_t        s_PieThemeGen = 0;
    int             s_PiePushed   = 0;
    constexpr const char* kChannelTagsSetting = "channel_tags";

    // Name popup (new folder, new macro, rename).
    enum class ENameMode { NewFolder, NewMacro, Rename, NewChain, NewSeries };
    ENameMode   s_NameMode     = ENameMode::NewFolder;
    uint64_t    s_NameTargetId = 0; // parent folder for New*, the node for Rename (0 = root)
    char        s_NameBuf[256] = {};
    int         s_NameFocus    = 0; // above 0: the name box gets the keyboard (FocusNextBox)
    uint8_t     s_NameModes    = MacroTree::GM_All; // a folder's game modes, ticked in the pop-up
    // A macro made with New macro starts with one empty line (to Current), and its message box
    // gets the keyboard focus once the editor shows it. Only for a few frames, so a pane that
    // isn't drawn now can't take the focus later.
    uint64_t    s_FocusLineMacro = 0;
    int         s_FocusLineFrame = 0;

    uint64_t s_DeleteId = 0;

    // Trash bin (docs/design.md, "Trash bin"). Items are selected by the id of their top node.
    bool     s_TrashOn    = true;  // settings.json "trash_bin"; off = Delete removes for good
    bool     s_TrashOpen  = false; // the bin's tree node
    EditorLayout::Headings s_Headings; // settings.json "library_headings": Chains, Scheduled, Schedule Chains and the bin as last saved

    // Puts the saved state on a library that was just loaded or put in place of the old one: its
    // own Chains, Scheduled and Schedule Chains nodes start open.
    void ApplyHeadings()
    {
        s_Tree.Chains().Expanded         = s_Headings.Chains;
        s_Tree.Scheduled().Expanded      = s_Headings.Scheduled;
        s_Tree.ScheduleChains().Expanded = s_Headings.ScheduleChains;
        s_TrashOpen                      = s_Headings.Trash;
    }

    // Once a frame: saves them when one was opened or closed, by a click or by the addon.
    void KeepHeadings()
    {
        EditorLayout::Headings now;
        now.Chains         = s_Tree.Chains().Expanded;
        now.Scheduled      = s_Tree.Scheduled().Expanded;
        now.ScheduleChains = s_Tree.ScheduleChains().Expanded;
        now.Trash          = s_TrashOpen;
        if (now == s_Headings) return;
        s_Headings = now;
        if (!Storage::SaveSetting(EditorLayout::kHeadingsSetting, EditorLayout::ToJson(s_Headings)))
            LogF(LOGL_WARNING, "The library's open headings couldn't be saved.");
    }
    uint64_t s_TrashSelId = 0;     // selected bin item (shown when nothing in the tree is selected)
    uint64_t s_RestoreId  = 0;     // restore pop-up: its folder is gone
    uint64_t s_PurgeId    = 0;     // delete-permanently pop-up (0 with s_PurgeAll = empty the bin)
    bool     s_PurgeAll   = false;

    // Requests raised while drawing the tree, handled after it (never change the tree mid-draw).
    enum class EAction { None, Move, Shift, Sort, OpenName, OpenDelete, ExpandAll,
                         Trash, OpenRestore, RestoreNow, OpenPurge, OpenEmpty, Favourite, Duplicate,
                         MakeChain, CopyToChain, CopyToScheduled, CopyToSeries, OpenCancelBoxes };
    struct Action
    {
        EAction  Type   = EAction::None;
        uint64_t Id     = 0;
        uint64_t Target = 0;
        EDrop    Drop   = EDrop::Into;
        int      Delta  = 0;
        ENameMode Name  = ENameMode::NewFolder;
        bool     Flag   = false;
        // A move into a chain or Scheduled that takes a macro's hotkey, cooldown, favourite mark or
        // on-screen button away, or out of Scheduled, that takes its schedule, was confirmed (the
        // pop-up's Move, or the Move to window, which says so).
        bool     Confirmed = false;
    };
    Action s_Pending;
    Action s_SectionAsk; // the move between the library, a chain and Scheduled the pop-up asks about

    // The pop-up that asks for a new item's name, at the end of aTarget (0: the top level).
    void AskNewName(ENameMode aMode, uint64_t aTarget) { s_Pending = {EAction::OpenName, 0, aTarget, EDrop::Into, 0, aMode}; }
    // Opens or closes every folder in aId (0: the whole library).
    void AskExpandAll(uint64_t aId, bool aOpen) { s_Pending = {EAction::ExpandAll, aId, 0, EDrop::Into, 0, ENameMode::NewFolder, aOpen}; }

    // The drag tooltip's second line: why the drop target refuses (s_DragError) or what the drop
    // will do (s_DragHint). Targets set the *Next ones while the tree is drawn; DrawTree hands them
    // over at its end, so the tooltip shows them whichever row it's drawn on (one frame later).
    std::string s_DragError, s_DragErrorNext;
    std::string s_DragHint, s_DragHintNext;
    float       s_TreeGripX = 0.0f; // the tree's grab handle column (screen x), set by DrawTree

    // --- Grab handles and drop markers (the library tree and the editor's lines) -----------------
    // One look for both lists (docs/design.md, "Grab handles"): a dotted handle to drag by, a
    // line between rows where the item will land, and a highlight on a folder it goes into.

    float GripWidth() { return std::floor(ImGui::GetFontSize() * 0.75f); }

    // A handle of the given height at the cursor: an invisible button with 2 x 3 dots. Returns
    // whether it was clicked (not dragged). Greyed out (and not draggable) when !aEnabled.
    bool GripHandle(const char* aId, float aHeight, bool aEnabled)
    {
        const ImVec2 pos = ImGui::GetCursorScreenPos();
        const ImVec2 size(GripWidth(), aHeight);
        const bool clicked = ImGui::InvisibleButton(aId, size);
        const bool hot     = aEnabled && (ImGui::IsItemHovered() || ImGui::IsItemActive());
        ImVec4 col = ImGui::GetStyleColorVec4(hot ? ImGuiCol_Text : ImGuiCol_TextDisabled);
        if (!aEnabled) col.w *= 0.45f;
        const float r  = std::max(1.0f, std::floor(ImGui::GetFontSize() * 0.07f));
        const float dx = size.x / 3.0f, dy = std::min(size.y, ImGui::GetFontSize()) / 4.0f;
        const float y0 = pos.y + (size.y - dy * 2.0f) * 0.5f;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        for (int c = 1; c <= 2; c++)
            for (int rr = 0; rr < 3; rr++)
                dl->AddCircleFilled(ImVec2(pos.x + dx * static_cast<float>(c), y0 + dy * static_cast<float>(rr)), r,
                                    ImGui::GetColorU32(col), 6);
        if (hot) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        return clicked;
    }

    // Where a dragged item lands: a line between rows (from aX0 to aX1 at aY), with a dot at its start.
    void DrawDropLine(float aX0, float aX1, float aY)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImU32 col = ImGui::GetColorU32(ImGuiCol_DragDropTarget);
        const float w = std::max(2.0f, std::floor(ImGui::GetFontSize() * 0.12f));
        dl->AddLine(ImVec2(aX0, aY), ImVec2(aX1, aY), col, w);
        dl->AddCircleFilled(ImVec2(aX0, aY), w * 1.8f, col, 8);
    }

    // A folder the dragged item goes into: a light fill and a frame.
    void DrawDropInto(const ImVec2& aMin, const ImVec2& aMax)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec4 fill = ImGui::GetStyleColorVec4(ImGuiCol_DragDropTarget);
        fill.w *= 0.18f;
        dl->AddRectFilled(aMin, aMax, ImGui::GetColorU32(fill), Px(2.0f));
        dl->AddRect(aMin, aMax, ImGui::GetColorU32(ImGuiCol_DragDropTarget), Px(2.0f), ImDrawCornerFlags_All,
                    std::max(2.0f, std::floor(ImGui::GetFontSize() * 0.12f)));
    }

    void MarkDirty()
    {
        s_Dirty  = true;
        s_SaveAt = s_Unloading ? 0.0 : ImGui::GetTime() + kSaveDelaySec; // unloading: saved at once anyway
        ++s_TreeGen;
    }

    // The library's order (docs/design.md, "Library order"): A-Z, kept so after every change,
    // unless "Arrange the library by hand" is ticked. The tree itself is sorted (once a frame
    // at most, before anything is drawn, and only after a change: s_TreeGen), never a chain.
    bool                 s_ManualSort = false;  // settings.json "manual_sorting"
    LibraryOrder::Keeper s_SortKeeper;
    uint64_t             s_SortedGen  = ~0ull;  // s_TreeGen when the library was last kept sorted
    bool                 s_SortNote   = false;  // this start ticked "Arrange the library by hand" (What's new says so)
    enum class ESortAsk { None, SortAll, TurnOff };
    ESortAsk             s_SortAsk    = ESortAsk::None; // the "Sort A-Z?" window's question
    // Unticking waits for the backup made before the sort (BackUpBeforeSorting): set by the
    // writer thread, read once a frame by KeepLibrarySorted.
    enum class ESortBackup : int { None, Waiting, Made, Failed };
    std::atomic<int>     s_SortBackup{static_cast<int>(ESortBackup::None)};
    void FinishSortBackup(); // with the backups, below

    // aParent's children are kept A-Z: their order isn't the player's to change.
    bool SortedHere(const Node& aParent) { return !s_ManualSort && LibraryOrder::Sortable(aParent); }

    const char* SortedHint()
    {
        return T("The library is sorted A-Z. To set your own order, tick \"Arrange the library by hand\"\n"
                 "in the settings (Library tab).");
    }

    // Once a frame, before anything is drawn: puts a changed library back in A-Z order. A newer
    // version's library is read-only and left as it is.
    void KeepLibrarySorted()
    {
        FinishSortBackup(); // the setting is unticked only once its backup is written
        if (s_ManualSort || s_SortedGen == s_TreeGen || s_Tree.FromNewerVersion()) return;
        if (s_SortKeeper.Run(s_Tree)) MarkDirty();
        s_SortedGen = s_TreeGen;
    }

    // Opens the error window: aAction is what the user did, in their words ("Clicked Export all").
    // aFocus brings it to the front; false for errors from hotkeys and the quick menu, which happen
    // while the user is playing. Defined with the error window below.
    void ShowError(const std::string& aAction, const std::string& aMessage, bool aFocus = true, bool aSetupHint = false,
                   bool aAdvancedHint = false);
    void RunSetupCheck();               // "Check my setup", below with the settings
    void ShowSetupCheck();              // opens the Settings window at it, and runs it
    void ForgetOldUndo(const char* aLabel, const std::string& aText); // with InputString, below
    bool InputNumber(const char* aLabel, int* aValue, int aStep, int aStepFast);
    void ShowAdvancedTab();             // opens the Settings window at its Advanced tab
    std::string SetupCheckText();       // the list as text, for the error report
    std::string SetupListText();        // the last check's list as text: complete once its answers are back
    uint32_t    SetupListGen();         // counts up when that list is built again
    void OpenSendLog();                 // the Send log window, below with sending
    std::string SendLogReportText();    // its last entries as text, for a send failure's report
    std::string ReportLanguages();      // "de, addon de": Nexus' language and ours, for the test report

    uint64_t s_SaveSeq = 0; // the newest save handed to the writer thread, until its result is in (0 = none)

    // The library is copied a slice a frame for the writer thread (only the render thread may
    // read the tree), which turns the copy into JSON and writes it: turning 1,000 macros into
    // JSON took 6-8 ms, a whole frame's worth, and copying them all at once over 1 ms
    // (docs/performance.md). A save and a backup take the same finished copy. A change to the
    // library while it's copying (MarkDirty) drops the copy: the slices already made are out of
    // date, and the save is asked for again once the change has settled (s_SaveAt).
    MacroTree::TreeCopier s_Copier;
    uint64_t              s_CopyGen     = 0;     // s_TreeGen when the copy started
    bool                  s_CopyForSave = false; // a save waits for the copy
    struct BackupAsk
    {
        Backups::EKind Kind   = Backups::EKind::Backup;
        int            Keep   = 0;
        bool           Force  = false;
        bool           Manual = false;
    };
    std::optional<BackupAsk> s_CopyForBackup;    // a backup waits for the copy
    constexpr double kCopySliceMs = 0.25;        // copying a frame may take about this long
    constexpr size_t kCopyNodesPerCheck = 32;    // nodes copied between looks at the clock

    void PostBackup(const std::shared_ptr<const Tree>& aCopy, const BackupAsk& aAsk, uint64_t aGen); // with the backups

    // Once a frame (the Saves section): copies the next slice, and hands a finished copy on.
    void StepCopy()
    {
        if (s_Copier.Busy() && s_CopyGen != s_TreeGen)
        {
            s_Copier.Cancel();
            s_CopyForSave = false; // s_Dirty is set again: SaveNow asks once the change has settled
        }
        if (!s_CopyForSave && !s_CopyForBackup)
        {
            s_Copier.Cancel();
            return;
        }
        if (!s_Copier.Busy())
        {
            s_Copier.Start(s_Tree);
            s_CopyGen = s_TreeGen;
        }
        const auto until = std::chrono::steady_clock::now() + std::chrono::duration<double, std::milli>(kCopySliceMs);
        bool done = false;
        do done = s_Copier.Step(kCopyNodesPerCheck);
        while (!done && std::chrono::steady_clock::now() < until);
        if (!done) return;
        const std::shared_ptr<const Tree> copy = s_Copier.Take();
        if (s_CopyForSave)
        {
            s_CopyForSave = false;
            const uint64_t seq = Storage::SaveMacrosLater(copy);
            if (seq != 0)
            {
                PerfRec::Event("save macros"); // the frame recorder (only while recording)
                s_SaveSeq = seq;
            }
        }
        if (s_CopyForBackup)
        {
            const BackupAsk ask = *s_CopyForBackup;
            s_CopyForBackup.reset();
            PostBackup(copy, ask, s_CopyGen);
        }
    }

    // A save is due: the copy starts (StepCopy) and the writer thread gets it when it's done.
    // PollSave picks up how the save went.
    void SaveNow()
    {
        if (!s_Dirty) return;
        // A newer version's library is read-only (DrawMessages says so): never saved over.
        if (s_Tree.FromNewerVersion()) { s_Dirty = false; return; }
        s_CopyForSave = true;
        s_Dirty       = false;
    }

    // Once a frame: the result of the newest save. A failure retries in 5 seconds (without
    // hammering the disk) and says so once.
    void PollSave()
    {
        if (s_SaveSeq == 0) return;
        const Storage::SaveResult r = Storage::LastMacrosSave();
        if (r.Seq != s_SaveSeq) return; // still being written
        s_SaveSeq = 0;
        const bool failedBefore = s_SaveFailed;
        s_SaveFailed = !r.Ok;
        if (r.Ok) return;
        s_Dirty  = true;
        s_SaveAt = ImGui::GetTime() + 5.0;
        if (!failedBefore)
            ShowError(T("Changed the library (it's saved to macros.json automatically)"),
                      T("Your macros couldn't be saved. Check the Nexus log. The addon keeps trying every 5 seconds."), false);
    }

    // Good news ("Exported to ..."), shown for a few seconds under the toolbar.
    void SetInfo(const std::string& aText, bool aExported = false)
    {
        s_Status       = aText;
        s_StatusUntil  = ImGui::GetTime() + kStatusShowSec;
        s_StatusExport = aExported;
    }

    // --- Where the player is (for filters) ------------------------------------------------------

    Mumble::Data* s_Mumble = nullptr;

    struct Here
    {
        uint8_t  Mode  = GM_None; // GM_PvE / GM_WvW / GM_PvP, or GM_None when unknown
        uint32_t MapId = 0;
    };

    Here WhereAmI()
    {
        Here h;
        if (!s_Mumble) return h;
        h.Mode  = GameModeOfMapType(static_cast<uint32_t>(s_Mumble->Context.MapType));
        h.MapId = s_Mumble->Context.MapID;
        return h;
    }

    // Which folders and macros are active where the player is (their filters and the folders'
    // above them), worked out once per map change or library change and reused: the tree and the
    // quick menu ask for every row every frame, and each answer walks the node's folders. Also
    // worked out again twice a second, in case a change ever skips MarkDirty.
    struct ActiveHere
    {
        bool     Valid = false;
        uint8_t  Mode  = GM_None;
        uint32_t MapId = 0;
        uint64_t Gen   = 0;
        double   At    = 0.0;
        bool     RootHasActive = false;
        std::unordered_map<uint64_t, bool> Active;    // every node in the tree
        std::unordered_map<uint64_t, bool> HasActive; // folders: an active macro somewhere inside
    };
    ActiveHere       s_ActiveHere;
    constexpr double kCacheRefreshSec = 0.5; // the caches below are rebuilt at least this often

    // One value worked out from the whole library: aWork runs again only after a library change, and at
    // least every kCacheRefreshSec (never a walk every frame).
    template <typename V>
    struct TreeValue
    {
        uint64_t Gen = ~0ull;
        double   At  = -1.0;
        V        Value{};

        template <typename F>
        V Get(F&& aWork)
        {
            const double now = ImGui::GetTime();
            if (Gen != s_TreeGen || now < At || now - At >= kCacheRefreshSec)
            {
                Gen   = s_TreeGen;
                At    = now;
                Value = aWork();
            }
            return Value;
        }
    };

    // Fills aOut for aFolder's contents; true when an active macro is somewhere inside.
    bool FillActive(const Node& aFolder, const Here& aHere, ActiveHere& aOut)
    {
        bool any = false;
        for (const auto& c : aFolder.Children)
        {
            const bool active = IsActive(*c, aHere.Mode, aHere.MapId);
            aOut.Active[c->Id] = active;
            if (c->IsMacro()) any = any || active;
            else
            {
                const bool inside = FillActive(*c, aHere, aOut);
                aOut.HasActive[c->Id] = inside;
                any = any || inside;
            }
        }
        return any;
    }

    const ActiveHere& ActiveFor(const Here& aHere)
    {
        ActiveHere& a = s_ActiveHere;
        const double now = ImGui::GetTime();
        if (a.Valid && a.Mode == aHere.Mode && a.MapId == aHere.MapId && a.Gen == s_TreeGen && now >= a.At &&
            now - a.At < kCacheRefreshSec)
            return a;
        a.Active.clear();
        a.HasActive.clear();
        a.Valid = true;
        a.Mode  = aHere.Mode;
        a.MapId = aHere.MapId;
        a.Gen   = s_TreeGen;
        a.At    = now;
        a.RootHasActive = FillActive(s_Tree.Root(), aHere, a);
        a.HasActive[kChainsNodeId]    = FillActive(s_Tree.Chains(), aHere, a); // the Chains tree, in the same walk
        a.HasActive[kScheduledNodeId] = FillActive(s_Tree.Scheduled(), aHere, a); // and the Scheduled tree
        a.HasActive[kScheduleChainsNodeId] = FillActive(s_Tree.ScheduleChains(), aHere, a); // and the Schedule Chains tree
        return a;
    }

    // A macro or folder, with the filters of the folders above it.
    bool IsActiveHere(const Node& aNode, const Here& aHere)
    {
        const ActiveHere& a = ActiveFor(aHere);
        const auto it = a.Active.find(aNode.Id);
        if (it != a.Active.end()) return it->second;
        return IsActive(aNode, aHere.Mode, aHere.MapId); // not in the tree (the trash bin, an import)
    }

    // An active macro somewhere inside aFolder.
    bool HasActiveMacros(const Node& aFolder, const Here& aHere)
    {
        const ActiveHere& a = ActiveFor(aHere);
        if (&aFolder == &s_Tree.Root()) return a.RootHasActive;
        const auto it = a.HasActive.find(aFolder.Id);
        if (it != a.HasActive.end()) return it->second;
        for (const auto& c : aFolder.Children) // not in the tree
            if (c->IsMacro() ? IsActive(*c, aHere.Mode, aHere.MapId) : HasActiveMacros(*c, aHere)) return true;
        return false;
    }

    // --- Chained macros: the current step (docs/design.md, "Chained macros") -------------------------
    // Which macro of a chain is current, saved per chain in settings.json ("chain_positions"). Only
    // Prev, Next, Start over and "Make this the current step" move it; a send never does. Rules in
    // ChainSteps.*. Render thread only.

    ChainSteps::Positions s_ChainPos;

    // A chain's macros' ids in order, kept until the library changes (never built per frame).
    std::unordered_map<uint64_t, std::vector<uint64_t>> s_ChainStepIds;
    uint64_t                                            s_ChainStepIdsGen = ~0ull;

    const std::vector<uint64_t>& ChainStepIds(const Node& aChain)
    {
        if (s_ChainStepIdsGen != s_TreeGen)
        {
            s_ChainStepIdsGen = s_TreeGen;
            s_ChainStepIds.clear();
        }
        auto it = s_ChainStepIds.find(aChain.Id);
        if (it == s_ChainStepIds.end())
        {
            std::vector<uint64_t> ids;
            ids.reserve(aChain.Children.size());
            for (const auto& c : aChain.Children) ids.push_back(c->Id);
            it = s_ChainStepIds.emplace(aChain.Id, std::move(ids)).first;
        }
        return it->second;
    }

    // The current step's index (-1: an empty chain).
    int ChainStep(const Node& aChain) { return ChainSteps::Resolve(ChainStepIds(aChain), s_ChainPos.Get(aChain.Id)); }

    // The macro at step aStep (nullptr: there's no such step).
    const Node* ChainMacroAt(const Node& aChain, int aStep)
    {
        return aStep >= 0 && static_cast<size_t>(aStep) < aChain.Children.size() ? aChain.Children[static_cast<size_t>(aStep)].get() : nullptr;
    }

    // The current step's macro (nullptr: an empty chain).
    const Node* ChainCurrent(const Node& aChain) { return ChainMacroAt(aChain, ChainStep(aChain)); }

    void SaveChainPositions()
    {
        if (!Storage::SaveSetting(ChainSteps::kSetting, s_ChainPos.ToJson()))
            LogF(LOGL_WARNING, "The chains' current steps couldn't be saved.");
    }

    // Moves aChain to step aIndex (clamped into the chain) and saves it. Nothing is sent.
    void SetChainStep(const Node& aChain, int aIndex)
    {
        if (!aChain.IsChain() || aChain.Children.empty()) return;
        if (!s_ChainPos.Set(aChain.Id, ChainSteps::At(ChainStepIds(aChain), aIndex))) return;
        SaveChainPositions();
        s_RowLabels.clear(); // the tree marks the current step
    }

    // "Make this the current step" on a chain's macro.
    void MakeCurrentStep(const Node& aMacro)
    {
        const Node* chain = aMacro.IsMacro() ? ChainOf(aMacro) : nullptr;
        if (!chain) return;
        for (size_t i = 0; i < chain->Children.size(); i++)
            if (chain->Children[i].get() == &aMacro) SetChainStep(*chain, static_cast<int>(i));
    }

    // After every library change (once, at the start of the next frame): a chain whose current
    // macro left it moves to the macro now in its place (or the new last); a reorder keeps the
    // macro. A chain in the trash bin keeps its entry as it was, so restoring it brings its step
    // back. An entry is dropped only for a chain that was there at the last check and is now gone
    // for good: a library that couldn't be read never loses the saved steps.
    uint64_t                     s_ChainSyncGen = ~0ull;
    std::unordered_set<uint64_t> s_ChainSyncSeen; // the chains in the library or the bin at the last check

    void CollectChains(const Node& aNode, std::unordered_set<uint64_t>& aOut)
    {
        if (aNode.IsChain()) aOut.insert(aNode.Id);
        if (!aNode.IsFolder()) return;
        for (const auto& c : aNode.Children) CollectChains(*c, aOut);
    }

    void SyncChainPositions()
    {
        if (s_ChainSyncGen == s_TreeGen) return;
        const bool first = s_ChainSyncGen == ~0ull;
        s_ChainSyncGen = s_TreeGen;
        std::unordered_set<uint64_t> inTree, inBin;
        CollectChains(s_Tree.Chains(), inTree);
        for (const MacroTree::TrashItem& t : s_Tree.Trash())
            if (t.Item) CollectChains(*t.Item, inBin);
        bool changed = false;
        for (const uint64_t id : s_ChainPos.Chains())
        {
            const ChainSteps::Pos* saved = s_ChainPos.Get(id);
            if (!saved) continue;
            const Node* chain = inTree.count(id) ? s_Tree.Find(id) : nullptr;
            const bool trashed = inBin.count(id) != 0;
            const ChainSteps::Fix fix = ChainSteps::Check(chain ? &ChainStepIds(*chain) : nullptr, trashed, *saved);
            if (fix.Act == ChainSteps::EFix::Update) changed = s_ChainPos.Set(id, fix.To) || changed;
            else if (fix.Act == ChainSteps::EFix::Drop && !first && s_ChainSyncSeen.count(id))
                changed = s_ChainPos.Remove(id) || changed;
        }
        s_ChainSyncSeen = std::move(inTree);
        s_ChainSyncSeen.insert(inBin.begin(), inBin.end());
        if (!changed) return;
        SaveChainPositions();
        s_RowLabels.clear();
    }

    const char* ModeName(uint8_t aMode)
    {
        switch (aMode)
        {
        case GM_PvE: return T("PvE");
        case GM_WvW: return T("WvW");
        case GM_PvP: return T("PvP");
        default:     return T("no game mode");
        }
    }

    // A node's game modes as a list ("WvW", "PvE, PvP"), or "" when it allows all of them.
    std::string ModesText(const Node& aNode)
    {
        std::string modes;
        const uint8_t m = aNode.GameModes == GM_None ? static_cast<uint8_t>(GM_All) : aNode.GameModes;
        if (m == GM_All) return modes;
        const uint8_t bits[] = {GM_PvE, GM_WvW, GM_PvP};
        for (uint8_t b : bits)
            if (m & b) modes += (modes.empty() ? "" : ", ") + std::string(ModeName(b));
        return modes;
    }

    // "Everywhere", "WvW", "PvE, PvP", "PvE on 2 maps"...
    std::string FilterSummary(const Node& aMacro)
    {
        const std::string modes = ModesText(aMacro);
        if (aMacro.MapIds.empty()) return modes.empty() ? std::string(T("Everywhere")) : modes;
        const std::string maps = aMacro.MapIds.size() == 1 ? std::string(T("1 map")) : Fmt(T("%zu maps"), aMacro.MapIds.size());
        return modes.empty() ? Fmt(T("On %s"), maps.c_str()) : Fmt(T("%s on %s"), modes.c_str(), maps.c_str());
    }

    // The same as a sentence for the editor's header: "Active everywhere.", "Active in WvW.",
    // "Active on 2 maps.", "Active in PvE, PvP on 1 map."
    std::string ActiveSentence(const Node& aNode)
    {
        const std::string modes = ModesText(aNode);
        if (aNode.MapIds.empty()) return modes.empty() ? std::string(T("Active everywhere.")) : Fmt(T("Active in %s."), modes.c_str());
        const std::string maps = aNode.MapIds.size() == 1 ? std::string(T("1 map")) : Fmt(T("%zu maps"), aNode.MapIds.size());
        return modes.empty() ? Fmt(T("Active on %s."), maps.c_str()) : Fmt(T("Active in %s on %s."), modes.c_str(), maps.c_str());
    }

    // A folder's filter as a short tag after its name in the tree ("  [WvW, 2 maps]"), or "".
    std::string FolderTag(const Node& aFolder)
    {
        if (!aFolder.IsFolder() || !HasFilter(aFolder)) return std::string();
        std::string tag = ModesText(aFolder);
        if (!aFolder.MapIds.empty())
            tag += (tag.empty() ? "" : ", ") + (aFolder.MapIds.size() == 1 ? std::string(T("1 map"))
                                                                          : Fmt(T("%zu maps"), aFolder.MapIds.size()));
        return "  [" + tag + "]";
    }

    // The folders above a node that have a filter, "Raids (PvE), Wing (On 2 maps)", or "".
    std::string FolderLimits(const Node& aNode)
    {
        std::vector<const Node*> chain;
        for (const Node* p = aNode.Parent; p && p->Parent; p = p->Parent)
            if (HasFilter(*p)) chain.push_back(p);
        std::string text;
        for (auto it = chain.rbegin(); it != chain.rend(); ++it)
            text += (text.empty() ? "" : ", ") + (*it)->Name + " (" + FilterSummary(**it) + ")";
        return text;
    }

    // --- Errors -----------------------------------------------------------------------------------
    // Every error opens the error window: what went wrong, what the user did, OK, and Copy to
    // clipboard (src/ErrorReport.*). It's a normal window, not an ImGui pop-up: while a pop-up is
    // open ImGui takes every mouse click, which would block the game after a hotkey error. Only an
    // error inside our Name pop-up is shown as a pop-up within it (a pop-up blocks other windows).

    constexpr char kErrorWindow[] = TX("Chat Messages: error###chatmsg_error");
    constexpr char kErrorPopup[]  = TX("Chat Messages: error###chatmsg_errorpopup");

    std::vector<ErrorReport::Report> s_Errors; // oldest first; the window shows the first
    bool   s_ErrorFocus       = false; // bring the window to the front next frame
    bool   s_ErrorInPopup     = false; // show it inside the Name pop-up instead of the window
    double s_ErrorCopiedUntil = 0.0;

    std::string NowText()
    {
        const std::time_t now = std::time(nullptr);
        std::tm local{};
        localtime_s(&local, &now);
        char buf[32];
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &local);
        return buf;
    }

    // When a bin item was deleted, in local time ("2026-11-21 14:03"). Saved in UTC (UtcStamp);
    // anything else in the file is shown as it is.
    std::string DeletedText(const MacroTree::TrashItem& aItem)
    {
        std::time_t when = 0;
        if (!MacroTree::ParseUtcStamp(aItem.DeletedAt, when)) return aItem.DeletedAt;
        std::tm local{};
        if (localtime_s(&local, &when) != 0) return aItem.DeletedAt;
        char buf[32];
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", &local);
        return buf;
    }

    // One line as it's typed, in its channel's colour; a newer version's channel as "? key", in red
    // (that line is never sent).
    void DrawLinePreview(const Line& aLine)
    {
        if (aLine.UnknownChannel.empty())
            ImGui::TextColored(ChannelColorVec(aLine.Channel), "%s", ChatLine::TypedText(aLine).c_str());
        else
            ImGui::TextColored(kErrorColor, "? %s  %s", aLine.UnknownChannel.c_str(), aLine.Message.c_str());
    }

    std::string WhereText()
    {
        const Here h = WhereAmI();
        if (h.Mode == GM_None && h.MapId == 0) return {};
        return std::string(ModeName(h.Mode)) + ", " + (h.MapId ? MapNames::Label(h.MapId) : std::string(T("no map")));
    }

    void ShowError(const std::string& aAction, const std::string& aMessage, bool aFocus, bool aSetupHint, bool aAdvancedHint)
    {
        ErrorReport::Add(s_Errors, {aAction, aMessage, NowText(), WhereText(), aSetupHint, aAdvancedHint});
        if (aFocus) s_ErrorFocus = true;
    }

    // A folder or file opened on a click, or a built-in web page: a failure shows in the error
    // window (SEC-062). aClicked is the button or menu item's label, as drawn.
    void OpenFolderOrError(const std::filesystem::path& aPath, const char* aClicked)
    {
        if (Storage::OpenFolder(aPath)) return;
        ShowError(Fmt(T("Clicked %s"), aClicked),
                  Fmt(T("Windows couldn't open \"%s\". It may have been moved or deleted, or no program is set to open it."),
                      PathText::Utf8(aPath).c_str()));
    }

    void OpenWebPageOrError(const char* aUrl, const char* aClicked)
    {
        if (Storage::OpenWebPage(aUrl)) return;
        ShowError(Fmt(T("Clicked %s"), aClicked),
                  Fmt(T("Windows couldn't open the web page. Copy this address into your browser: %s"), aUrl ? aUrl : ""));
    }

    void OpenReportForm(ReportForm::EKind aKind, bool aFromError); // "Reports from the game" (below)
    void OpenPacks(const std::string& aPackId = {}, bool aCheck = false); // "Get packs" (below)
    void OpenPackShareWindow(const Node& aNode);                   // "Share to the pack library..." (below)
    void OpenImport(uint64_t aTarget);                             // the Import window (below)

    // "Report it on GitHub?" (docs/design.md, "Error window"): asked every time Copy to clipboard is
    // clicked. Its own small window, drawn after the error window and kept in front of it; while the
    // error is a pop-up inside the Name pop-up (a modal, which blocks other windows) it waits until
    // that closes. Its button opens the addon's own report form with the copied error in it.
    // The toolbar's Help (?) menu (docs/design.md, "Help menu"): built-in addresses only.
    constexpr const char* kFaqUrl  = "https://github.com/Marthisdil/GW2_Chat_Messages/wiki/FAQ";
    constexpr const char* kWikiUrl = "https://github.com/Marthisdil/GW2_Chat_Messages/wiki";
    // The addon's post in the Community Addons forum on the Raidcore Discord.
    constexpr const char* kDiscordPostUrl = "https://discord.com/channels/410828272679518241/1580590791758323772";
    bool s_ReportAsk   = false; // the question is up (until answered or closed)
    bool s_ReportFocus = false; // bring it forward once, when Copy was clicked
    // The error that was copied, for the report form: it may be gone from the queue by then.
    ErrorReport::Report s_ReportError;
    std::string         s_ReportErrorSends; // a send failure's last sends, as copied

    // The version line of a copied error, "2026.12.17.1920 (build abc1234, ..., Nexus 2026.12.8)".
    std::string ReportVersion()
    {
        return std::string(kVersionText) + " (build " + BuildStamp::Text() + ", Nexus " + HostInfo::NexusVersion() + ")";
    }
    std::string ReportSystem() { return HostInfo::System() + "; Nexus language " + ReportLanguages(); }

    // The first error and its buttons. Returns true when OK was clicked (that error is gone).
    bool DrawErrorBody()
    {
        if (s_Errors.empty()) return true;
        const ErrorReport::Report& e = s_Errors.front();
        if (s_Errors.size() > 1) ImGui::TextDisabled(T("Error 1 of %zu"), s_Errors.size());
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextColored(kErrorColor, "%s", e.Message.c_str());
        ImGui::Spacing();
        ImGui::TextDisabled(T("What you did: %s"), e.Action.c_str());
        ImGui::PopTextWrapPos();
        ImGui::Spacing();
        const bool ok = ImGui::Button(T("OK"), Px(100.0f, 0.0f));
        ImGui::SameLine();
        if (ImGui::Button(T("Copy to clipboard")))
        {
            // A send failed: "Check my setup"'s list and the last sends go with it (gathered now: no disk work).
            s_ReportError      = e;
            s_ReportErrorSends = e.SetupHint ? SendLogReportText() : std::string();
            ImGui::SetClipboardText(ErrorReport::ToText(e, ReportVersion(), e.SetupHint ? SetupCheckText() : std::string(), s_ReportErrorSends, ReportSystem()).c_str());
            s_ErrorCopiedUntil = ImGui::GetTime() + 3.0;
            s_ReportAsk   = true; // then: report it on GitHub?
            s_ReportFocus = true;
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip(T("Copies the error, what you did, the time and where you were in game,\nready to paste into a bug report."));
        if (ImGui::GetTime() < s_ErrorCopiedUntil)
        {
            ImGui::SameLine();
            ImGui::TextDisabled(T("Copied."));
        }
        if (e.SetupHint) // a send failed: the setup check may say why
        {
            ImGui::Spacing();
            ImGui::PushTextWrapPos(0.0f);
            ImGui::TextDisabled(T("Check my setup lists what the addon needs to send, and what's missing. "
                                  "The send log lists your last sends and what happened to each."));
            ImGui::PopTextWrapPos();
            UiFont::Row row;
            if (ImGui::Button(T("Check my setup"))) ShowSetupCheck();
            row.Next(UiFont::ButtonWidth(T("Send log")));
            if (ImGui::Button(T("Send log"))) OpenSendLog();
        }
        if (e.AdvancedHint) // it needs Advanced options: one click to the box
        {
            ImGui::Spacing();
            if (ImGui::Button(T("Open the Advanced tab"))) ShowAdvancedTab();
        }
        if (ok)
        {
            s_Errors.erase(s_Errors.begin());
            s_ErrorCopiedUntil = 0.0;
        }
        return ok;
    }

    // True when the library, Import or Export window is drawn above the error window and no pop-up
    // is open. Only then is the error window brought forward: never over a pop-up (a combo list,
    // a menu, a modal it couldn't be clicked through) or another addon's window.
    bool OurWindowAboveError(ImGuiWindow* aError)
    {
        if (ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopup)) return false;
        const ImGuiWindow* ours[] = {ImGui::FindWindowByName(Ui::kMainWindowName),
                                     ImGui::FindWindowByName(Ui::kCharPickerWindowName),
                                     ImGui::FindWindowByName("###chatmsg_import"),
                                     ImGui::FindWindowByName("###chatmsg_export"),
                                     ImGui::FindWindowByName("###chatmsg_packupdate"),
                                     ImGui::FindWindowByName("###chatmsg_packshare"),
                                     ImGui::FindWindowByName("###chatmsg_welcome"),
                                     ImGui::FindWindowByName("###chatmsg_settings"),
                                     ImGui::FindWindowByName("###chatmsg_sendlog"),
                                     ImGui::FindWindowByName("###chatmsg_licences"),
                                     ImGui::FindWindowByName("###chatmsg_tests"),
                                     ImGui::FindWindowByName("###chatmsg_shots")};
        bool pastError = false;
        for (const ImGuiWindow* w : GImGui->Windows) // back to front
        {
            if (w == aError) { pastError = true; continue; }
            if (!pastError || !w->Active) continue;
            for (const ImGuiWindow* o : ours)
                if (o && w == o) return true;
        }
        return false;
    }

    void DrawErrorWindow()
    {
        if (s_Errors.empty() || s_ErrorInPopup) return;
        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        ImGui::SetNextWindowPos(ImVec2(screen.x * 0.5f, screen.y * 0.35f), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(Px(460.0f), 0.0f), ImGuiCond_Always);
        if (s_ErrorFocus)
        {
            ImGui::SetNextWindowFocus();
            s_ErrorFocus = false;
        }
        if (ImGui::Begin(T(kErrorWindow), nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings))
        {
            // Stay in front of the library while there's an error, without taking keyboard focus:
            // focusing it once wasn't enough, a click in the library hid it behind (in game, 2026-11-25).
            if (OurWindowAboveError(ImGui::GetCurrentWindow())) ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
            DrawErrorBody();
        }
        ImGui::End();
    }

    void DrawReportWindow()
    {
        if (!s_ReportAsk || s_ErrorInPopup) return; // a modal is open: after it closes
        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        ImGui::SetNextWindowPos(ImVec2(screen.x * 0.5f, screen.y * 0.5f), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        const float width = std::min(Px(420.0f), screen.x);
        ImGui::SetNextWindowSizeConstraints(ImVec2(width, 0.0f), ImVec2(width, FLT_MAX));
        if (s_ReportFocus)
        {
            ImGui::SetNextWindowFocus();
            s_ReportFocus = false;
        }
        bool open = true;
        if (ImGui::Begin(T("Report it on GitHub?###chatmsg_report"), &open,
                         ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings |
                         ImGuiWindowFlags_AlwaysAutoResize))
        {
            // In front of the error window (which keeps itself in front of our other windows), but
            // only when the error window is drawn above it: never over another addon's window.
            ImGuiWindow* self = ImGui::GetCurrentWindow();
            const ImGuiWindow* error = ImGui::FindWindowByName("###chatmsg_error");
            if (error && error->Active && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopup))
            {
                bool errorAbove = false, pastSelf = false;
                for (const ImGuiWindow* w : GImGui->Windows) // back to front
                {
                    if (w == self) pastSelf = true;
                    else if (w == error && pastSelf) errorAbove = true;
                }
                if (errorAbove) ImGui::BringWindowToDisplayFront(self);
            }
            ImGui::PushTextWrapPos(0.0f);
            ImGui::TextUnformatted(T("The error is copied. Report it on GitHub, so it can be fixed?"));
            ImGui::Spacing();
            ImGui::TextDisabled("%s", T("This opens a form here in the game with the error already in it. You see everything "
                                        "that goes along, and nothing is sent until you press Submit on GitHub. You need a "
                                        "(free) GitHub account."));
            ImGui::PopTextWrapPos();
            ImGui::Spacing();
            UiFont::Row row;
            if (ImGui::Button(T("Open the bug report form")))
            {
                OpenReportForm(ReportForm::EKind::Bug, true);
                open = false;
            }
            row.Next(UiFont::ButtonWidth(T("Not now")));
            if (ImGui::Button(T("Not now"))) open = false;
        }
        ImGui::End();
        if (!open) s_ReportAsk = false;
    }

    // Inside one of our pop-ups: the error as a pop-up within it. Returns true when it was closed.
    bool DrawErrorPopupInside()
    {
        if (!s_ErrorInPopup) return false;
        if (s_Errors.empty()) { s_ErrorInPopup = false; return true; }
        if (!ImGui::IsPopupOpen(kErrorPopup)) ImGui::OpenPopup(kErrorPopup);
        ImGui::SetNextWindowSize(ImVec2(Px(420.0f), 0.0f), ImGuiCond_Always);
        bool closed = false;
        if (ImGui::BeginPopupModal(T(kErrorPopup), nullptr, ImGuiWindowFlags_NoResize))
        {
            if (DrawErrorBody() && s_Errors.empty())
            {
                s_ErrorInPopup = false;
                closed = true;
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
        return closed;
    }

    // --- Sending ------------------------------------------------------------------------------
    // The sender runs on its own thread; the UI only starts it and shows its status.

    uint64_t       s_SendSeenSeq = 0; // Sender::Status::Seq of the last ended send we reported
    std::string    s_SendNote;                        // "Sent 2 lines." (failures open the error window)
    double         s_SendNoteUntil = 0.0;
    std::string    s_SendAction;                      // what started the current/last send, for its error

    // "Send one line at random" (RandomLine): the line each macro sent last (memory only: never
    // saved, so after a restart any line can come first), and the pick of the send in progress,
    // for its status line and its log entry ("Sent line 3 of 5").
    std::unordered_map<uint64_t, size_t> s_LastPick;
    struct SendPick { uint64_t Macro = 0; size_t Line = 0, Lines = 0; };
    SendPick s_SendPick;

    // The tag after a random macro's name in the library and the quick menu: "random (5)".
    std::string RandomTag(const Node& aMacro)
    {
        return Fmt(T("random (%zu)"), RandomLine::Choices(MessageOf(aMacro).Lines));
    }

    // The channel a macro's name takes its colour from: its first line's.
    EChannel FirstChannel(const Node& aMacro)
    {
        const std::vector<Line>& lines = MessageOf(aMacro).Lines;
        return lines.empty() ? EChannel::Current : lines.front().Channel;
    }

    // The chain a macro is in, or the schedule chain a stage is in: lists and the send log name it
    // "Chain: macro". nullptr for any other macro, and for a folder.
    const Node* ChainOrSeriesOf(const Node& aNode)
    {
        if (!aNode.IsMacro()) return nullptr;
        const Node* chain = ChainOf(aNode);
        return chain ? chain : SeriesOf(aNode);
    }

    size_t RollBelow(size_t aCount)
    {
        static std::mt19937 rng{std::random_device{}()};
        return std::uniform_int_distribution<size_t>(0, aCount - 1)(rng);
    }

    // Where a send was started. Hotkey and menu sends report failures as on-screen alerts, because
    // the library window (and its status line) may not be visible.
    enum class ESendFrom
    {
        Window,
        Hotkey,
        Menu,
        Button,   // an on-screen button or its folder window
        Box,      // a scheduled macro's box (below, "Scheduled macros' boxes")
        BoxStart, // its Start
    };
    // Something on the screen that's clicked: extra clicks while a macro is sent or waits are ignored.
    bool FromScreen(ESendFrom aFrom)
    {
        return aFrom == ESendFrom::Button || aFrom == ESendFrom::Box || aFrom == ESendFrom::BoxStart;
    }
    SendLog::EFrom LogFrom(ESendFrom aFrom)
    {
        switch (aFrom)
        {
        case ESendFrom::Window:   break;
        case ESendFrom::Hotkey:   return SendLog::EFrom::Hotkey;
        case ESendFrom::Menu:     return SendLog::EFrom::QuickMenu;
        case ESendFrom::Button:   return SendLog::EFrom::Button;
        case ESendFrom::Box:      return SendLog::EFrom::Box;
        case ESendFrom::BoxStart: return SendLog::EFrom::BoxStart;
        }
        return SendLog::EFrom::Library;
    }
    // ChatWait's word for it (a hotkey is never held), and back.
    ChatWait::ESource WaitSource(ESendFrom aFrom)
    {
        switch (aFrom)
        {
        case ESendFrom::Window:
        case ESendFrom::Hotkey:   break;
        case ESendFrom::Menu:     return ChatWait::ESource::QuickMenu;
        case ESendFrom::Button:   return ChatWait::ESource::Button;
        case ESendFrom::Box:      return ChatWait::ESource::Box;
        case ESendFrom::BoxStart: return ChatWait::ESource::BoxStart;
        }
        return ChatWait::ESource::Library;
    }
    ESendFrom WaitedFrom(ChatWait::ESource aSource)
    {
        switch (aSource)
        {
        case ChatWait::ESource::Library:   break;
        case ChatWait::ESource::QuickMenu: return ESendFrom::Menu;
        case ChatWait::ESource::Button:    return ESendFrom::Button;
        case ChatWait::ESource::Box:       return ESendFrom::Box;
        case ChatWait::ESource::BoxStart:  return ESendFrom::BoxStart;
        }
        return ESendFrom::Window;
    }
    bool s_SendAlertOnFail = false; // for the current/last send

    // The last send of each macro, for hotkey cooldowns and the 1 s guard (Cooldown.h). Sends from
    // anywhere count, but only hotkeys wait: Send now and the quick menu always send.
    Cooldown::Tracker s_Cooldowns;

    // The macros sent last, from anywhere, for the quick menu's "Recently sent" (QuickLists.h).
    QuickLists::Recent s_Recent;
    int                s_RecentCount = QuickLists::kDefaultRecent;

    // Advanced options (Advanced.h): settings.json "advanced_options". Off hides the features
    // behind it, and a macro that uses one can't be sent; its settings are kept.
    bool s_AdvancedOn = false;
    // Behind it: a pasted line may clear a clipboard holding a picture or a file (Advanced::ClearClipboard).
    bool s_ClearClipboard = false; // settings.json "clear_clipboard"
    constexpr const char* kAdvancedHelpUrl = "https://github.com/Marthisdil/GW2_Chat_Messages/wiki/Advanced-Options";

    bool IsBlocked(const Node& aMacro) { return Advanced::Blocked(aMacro, s_AdvancedOn); }

    // The last "its hotkey does nothing" alert for a blocked macro (HandleHotkeys).
    uint64_t         s_BlockedAlertId = 0;
    double           s_BlockedAlertAt = 0.0;
    constexpr double kBlockedAlertEverySec = 5.0;

    void SaveRecent()
    {
        if (!Storage::SaveSetting(kRecentSetting, s_Recent.ToJson()))
            LogF(LOGL_WARNING, "The recently sent list couldn't be saved.");
    }

    // A short Nexus on-screen alert: the only feedback a hotkey has when the library is closed. Nexus
    // draws it on one line, so its line breaks are put in here (AlertText.h). aInErrorWindow: ShowError
    // was called with the same text, so a long one can stop early and say where the rest is.
    void Alert(const std::string& aText, bool aInErrorWindow)
    {
        const std::string text = AlertText::Fit(std::string(kAddonName) + ": " + aText, UiFont::AlertMaxWidth(),
                                                UiFont::AlertWidth, aInErrorWindow);
        g_Api->GUI_SendAlert(text.c_str());
    }

    // The send log (SendLog.h; docs/design.md, "Send log"): the last sends, in memory only, built
    // here on the render thread from what SendMacro knows and the sender's status (PollSender).
    SendLog::Log s_SendLog;
    bool         s_ShowSendLog  = false;
    bool         s_SendLogFocus = false; // bring it to the front next frame (it was just opened)
    constexpr size_t kSendLogInReport = 10; // entries added to a send failure's copied error

    void OpenSendLog()
    {
        if (!s_ShowSendLog) s_SendLogFocus = true;
        s_ShowSendLog = true;
    }

    // The local time of day for the log, "14:03:22".
    std::string ClockText()
    {
        const std::time_t now = std::time(nullptr);
        std::tm local{};
        localtime_s(&local, &now);
        char buf[16];
        std::strftime(buf, sizeof(buf), "%H:%M:%S", &local);
        return buf;
    }

    // Adds an entry for aMacro, started from aFrom, with aResult and why.
    void LogSend(const Node& aMacro, ESendFrom aFrom, SendLog::EResult aResult, const std::string& aDetail)
    {
        SendLog::Entry e;
        e.Time     = ClockText();
        e.MacroId  = aMacro.Id;
        const Node* chain = ChainOrSeriesOf(aMacro); // a chain's macro, or a stage: "Chain: macro"
        e.Macro    = chain ? Fmt(T("%s: %s"), chain->Name.c_str(), aMacro.Name.c_str()) : aMacro.Name;
        e.From     = LogFrom(aFrom);
        if (aFrom == ESendFrom::Hotkey) e.Hotkey = Hotkey::Display(aMacro.Hotkey);
        e.Channels = SendLog::ChannelSummary(MessageOf(aMacro).Lines, false); // no whisper names: the log can be copied
        e.Result   = aResult;
        e.Detail   = aDetail;
        s_SendLog.Add(std::move(e));
    }

    std::string SendLogReportText() { return SendLog::ToText(s_SendLog, kSendLogInReport); }

    ImVec4 SendResultColour(SendLog::EResult aResult)
    {
        switch (aResult)
        {
        case SendLog::EResult::Sent:    return kOkColor;
        case SendLog::EResult::Failed:  return kErrorColor;
        case SendLog::EResult::Refused:
        case SendLog::EResult::Missed:
        case SendLog::EResult::NotSent: return kWarnColor;
        default:                        return ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
        }
    }

    UiFont::WindowFit s_SendLogFit;
    double            s_SendLogCopiedUntil = 0.0;

    // The Send log window: at most kMaxEntries rows, drawn only while it's open.
    void DrawSendLogWindow()
    {
        if (!s_ShowSendLog) return;
        UiFont::BeforeBegin(s_SendLogFit, ImVec2(640.0f, 380.0f), ImVec2(380.0f, 200.0f));
        if (s_SendLogFocus)
        {
            ImGui::SetNextWindowFocus();
            s_SendLogFocus = false;
        }
        const bool shown = ImGui::Begin(T("Send log###chatmsg_sendlog"), &s_ShowSendLog, ImGuiWindowFlags_NoCollapse);
        UiFont::AfterBegin(s_SendLogFit);
        if (!shown)
        {
            ImGui::End();
            return;
        }
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextDisabled("%s", T("Your last sends since the game started, newest first: Send now, the quick menu, "
                                    "hotkeys, on-screen buttons and the boxes of scheduled macros and schedule chains (with the "
                                    "turns you skipped, missed or cancelled). It's kept until the game closes, and what your lines say is never kept."));
        const auto& entries = s_SendLog.Entries();
        UiFont::Row row;
        if (ImGui::Button(T("Copy to clipboard##sendlog")))
        {
            ImGui::SetClipboardText(SendLog::ToText(s_SendLog).c_str());
            s_SendLogCopiedUntil = ImGui::GetTime() + 3.0;
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Copies the list, for a bug report."));
        row.Next(UiFont::ButtonWidth(T("Clear##sendlog")));
        if (ImGui::Button(T("Clear##sendlog"))) s_SendLog.Clear();
        if (ImGui::GetTime() < s_SendLogCopiedUntil)
        {
            ImGui::SameLine();
            ImGui::TextDisabled("%s", T("Copied."));
        }
        if (entries.empty())
        {
            ImGui::TextDisabled("%s", T("Nothing sent yet."));
            ImGui::TextDisabled("%s", T("A hotkey pressed while a text box is open (chat, or a box in this addon) goes "
                                        "to that box, so it isn't listed."));
            ImGui::PopTextWrapPos();
            ImGui::End();
            return;
        }
        const ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable |
                                      ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingStretchProp;
        if (ImGui::BeginTable("##sendlog", 5, flags))
        {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn(T("Time"), ImGuiTableColumnFlags_WidthFixed);
            ImGui::TableSetupColumn(T("Macro"), ImGuiTableColumnFlags_WidthStretch, 1.0f);
            ImGui::TableSetupColumn(T("Started by"), ImGuiTableColumnFlags_WidthFixed);
            ImGui::TableSetupColumn(T("Channels"), ImGuiTableColumnFlags_WidthStretch, 1.0f);
            ImGui::TableSetupColumn(T("Result"), ImGuiTableColumnFlags_WidthStretch, 2.0f);
            ImGui::TableHeadersRow();
            for (auto it = entries.rbegin(); it != entries.rend(); ++it)
            {
                const SendLog::Entry& e = *it;
                ImGui::PushID(static_cast<int>(e.Id & 0x7FFFFFFF));
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(e.Time.c_str());
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(e.Macro.c_str());
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(SendLog::FromWord(e.From));
                if (!e.Hotkey.empty()) ImGui::TextDisabled("%s", e.Hotkey.c_str());
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(e.Channels.c_str());
                ImGui::TableNextColumn();
                if (e.Count > 1) ImGui::TextColored(SendResultColour(e.Result), "%s x%u", SendLog::ResultWord(e.Result), e.Count);
                else ImGui::TextColored(SendResultColour(e.Result), "%s", SendLog::ResultWord(e.Result));
                if (!e.Detail.empty()) ImGui::TextUnformatted(e.Detail.c_str());
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        ImGui::PopTextWrapPos();
        ImGui::End();
    }

    void PollSender(); // below

    // --- Scheduled macros' boxes: the state (docs/design.md, "Scheduled macros") -----------------
    // Which boxes are open, their turns and what a click means are ScheduleBoxes.*; drawing them
    // and the clicks are below the on-screen buttons. Nothing here or there sends without a click.

    // Local time minus UTC, in seconds, at a moment (UTC seconds): Windows' own rules, clock changes
    // included, and the zone as it is now (the CRT keeps the one the game started with).
    int64_t ZoneOffset(int64_t aUtc)
    {
        constexpr int64_t kTicks = 10000000, kTo1601 = 11644473600;
        const auto ticks = [](const FILETIME& f) { return (static_cast<int64_t>(f.dwHighDateTime) << 32) | f.dwLowDateTime; };
        if (aUtc < 0 || aUtc > 253402300799) return 0; // the year 9999: nothing gets near it
        const uint64_t t = static_cast<uint64_t>(aUtc + kTo1601) * kTicks;
        const FILETIME utcFile{static_cast<DWORD>(t & 0xFFFFFFFFu), static_cast<DWORD>(t >> 32)};
        FILETIME localFile{};
        SYSTEMTIME utc{}, local{};
        if (!FileTimeToSystemTime(&utcFile, &utc) || !SystemTimeToTzSpecificLocalTime(nullptr, &utc, &local) ||
            !SystemTimeToFileTime(&local, &localFile))
            return 0;
        return (ticks(localFile) - ticks(utcFile)) / kTicks;
    }

    ScheduleBoxes::Now BoxNow()
    {
        ScheduleBoxes::Now n;
        n.Utc    = static_cast<int64_t>(std::time(nullptr));
        n.Steady = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
        return n;
    }

    ScheduleBoxes::List s_Boxes{ZoneOffset};  // settings.json "scheduled_boxes" and "schedule_chain_boxes"
    Sound::General      s_Sound;              // settings.json "scheduled_sound", "..._name" and "..._volume"
    Sound::Spacing      s_SoundSpacing;       // boxes due together make one sound

    // The click in a box that the send under way, or the held macro, came from: only that box's turn is
    // used up when it ends. Set by ApplyBoxAct alone, and gone as soon as anything else is sent, so a
    // Send now of the same macro or stage never counts for a box.
    struct BoxSend
    {
        uint64_t Box   = 0; // the scheduled macro's or the schedule chain's id, 0: none
        uint64_t Macro = 0; // what it sends: that macro, or the chain's stage
    };
    BoxSend s_BoxSend;

    // Opens the box of a scheduled macro or a schedule chain, or points it out when it's open already;
    // never sends. aWhat: what the user did, for the error window. Below, with the boxes.
    void OpenBox(const Node& aItem, const char* aWhat);
    bool IsBoxHidden(const ScheduleBoxes::Box& aBox);

    // --- Waiting for chat (ChatWait.h; docs/design.md, "Waiting for chat") ---------------------
    // With the setting on, a macro started from Send now or the quick menu while the game's chat
    // box is open is held here, on the render thread, and sent later through SendMacro (and so
    // Sender::Start's checks). TickChatWait (below, with the box) runs it once a frame.

    bool             s_WaitForChat    = false;                      // settings.json "wait_for_chat"
    int              s_WaitForChatSec = ChatWait::kDefaultDelaySec; // settings.json "wait_for_chat_sec"
    ChatWait::Waiter s_ChatWait;
    ChatWait::Result s_ChatWaitNow;              // this frame's answer, for the box
    std::string      s_ChatWaitName;             // the held macro's name (for the box and the alerts)
    uint64_t         s_ChatWaitGen    = ~0ull;   // s_TreeGen when we last looked the macro up
    bool             s_ChatWaitExists = true;    // it was still in the library then
    double           s_SendWaitedSec  = -1.0;    // the current send was held this long (-1: it wasn't)

    bool ChatOpen() { return s_Mumble && s_Mumble->Context.IsTextboxFocused; }

    // A held macro moved on: its "Waiting for chat" row takes the result, or a new row does when the
    // log was cleared while it waited.
    void LogHeld(const Node& aMacro, ESendFrom aFrom, SendLog::EResult aResult, const std::string& aDetail)
    {
        if (!s_SendLog.Resolve(aMacro.Id, aResult, aDetail)) LogSend(aMacro, aFrom, aResult, aDetail);
    }

    // A held macro was let go unsent: its log entry says why, and an alert tells the player unless
    // they did it themselves (Cancel, the setting).
    void ChatWaitDropped(const ChatWait::Result& aResult, bool aAlert)
    {
        if (aResult.Action != ChatWait::EAction::Drop) return;
        const std::string detail = ChatWait::DropDetail(aResult.Why);
        if (!s_SendLog.Resolve(aResult.MacroId, SendLog::EResult::NotSent, detail))
        {
            SendLog::Entry e; // the log was cleared meanwhile (the macro may be gone too)
            e.Time    = ClockText();
            e.MacroId = aResult.MacroId;
            e.Macro   = s_ChatWaitName;
            e.From    = LogFrom(WaitedFrom(aResult.Source));
            e.Result  = SendLog::EResult::NotSent;
            e.Detail  = detail;
            s_SendLog.Add(std::move(e));
        }
        if (aAlert) Alert(Fmt(ChatWait::DropAlert(aResult.Why), ("\"" + s_ChatWaitName + "\"").c_str()), false);
    }

    // aWaitedSec >= 0: a macro held by ChatWait, now due (it's never held again).
    // True when the macro started sending or is now held for chat (the quick menu window closes);
    // false when it was ignored or refused. True doesn't mean it was sent: a scheduled macro's box
    // counts its turn only when the sender reports it done (PollSender).
    bool SendMacro(const Node& aMacro, ESendFrom aFrom = ESendFrom::Window, double aWaitedSec = -1.0)
    {
        const bool held = aWaitedSec >= 0.0;
        // What it sends: a stage with "Same message as the stage before" has no lines of its own.
        const std::vector<Line>& lines = MessageOf(aMacro).Lines;
        // A send that ended since this frame's poll is taken in first, so a new start can't
        // overwrite its status unseen (its log entry would stay "Sending", its cooldown unended).
        // Busy is read before that poll (SEC-083): idle here means the last send's result is already
        // out, so the poll takes it in; one that ends after this line still counts as busy.
        const bool busy = Sender::IsBusy();
        PollSender();
        const bool alert = aFrom != ESendFrom::Window || held; // a held macro: the library may be closed by now
        // One macro at a time; extra presses (and clicks on an on-screen button or a box) are ignored.
        // A held macro (from a button) was checked when it was clicked: it isn't ignored now.
        const bool ignoreWhenBusy = !held && (aFrom == ESendFrom::Hotkey || FromScreen(aFrom));
        if (ignoreWhenBusy && busy)
        {
            LogSend(aMacro, aFrom, SendLog::EResult::Ignored, T("Another macro was still sending."));
            return false;
        }
        if (ignoreWhenBusy && s_ChatWait.Waiting()) // one macro at a time, held ones too
        {
            LogSend(aMacro, aFrom, SendLog::EResult::Ignored, T("A macro was waiting for chat."));
            return false;
        }
        if (!held && FromScreen(aFrom) && s_Cooldowns.ForHotkey(aMacro.Id, 0, ImGui::GetTime()).Seconds > 0.0)
        {
            // The 1 s guard only (a macro's own cooldown is for its hotkey): a double click sends once.
            LogSend(aMacro, aFrom, SendLog::EResult::Ignored, T("Clicked again within a second of its last send."));
            return false;
        }
        if (aFrom == ESendFrom::Hotkey)
        {
            // Still cooling down: the 1 s guard alone is silent; a macro's own cooldown shows one
            // alert, on the first ignored press.
            // A macro's own cooldown is an advanced option (ignored while off); the 1 s guard always applies.
            const Cooldown::Wait wait = s_Cooldowns.ForHotkey(aMacro.Id, Advanced::CooldownSec(aMacro, s_AdvancedOn), ImGui::GetTime());
            if (wait.Seconds > 0.0)
            {
                if (wait.ByCooldown && s_Cooldowns.TakeAlert(aMacro.Id))
                    Alert(Fmt(T("%s: cooldown, wait %d s."), aMacro.Name.c_str(), Cooldown::WholeSeconds(wait.Seconds)), false);
                LogSend(aMacro, aFrom, SendLog::EResult::Ignored,
                        wait.ByCooldown ? std::string(T("Its cooldown wasn't over yet."))
                                        : std::string(T("Pressed again within a second of its last send.")));
                return false;
            }
        }
        const std::string name = "\"" + aMacro.Name + "\"";
        const std::string action = aFrom == ESendFrom::Hotkey ? Fmt(T("Pressed the hotkey %s to send %s"), Hotkey::Display(aMacro.Hotkey).c_str(), name.c_str())
                                 : aFrom == ESendFrom::Menu   ? Fmt(T("Sent %s from the quick menu"), name.c_str())
                                 : aFrom == ESendFrom::Button ? Fmt(T("Sent %s with its on-screen button"), name.c_str())
                                 : aFrom == ESendFrom::Box || aFrom == ESendFrom::BoxStart ? Fmt(T("Sent %s from its scheduled box"), name.c_str())
                                                              : Fmt(T("Sent %s from the library (Send now)"), name.c_str());
        std::string error;
        if (!held && s_ChatWait.Waiting()) // one macro waits at a time
        {
            const std::string waiting = "\"" + s_ChatWaitName + "\"";
            error = s_ChatWait.MacroId() == aMacro.Id ? std::string(T("It's already waiting for chat."))
                                                      : Fmt(T("%s is waiting for chat. Cancel it first."), waiting.c_str());
            LogSend(aMacro, aFrom, SendLog::EResult::Refused, error);
            ShowError(action, error, !alert);
            if (alert) Alert(aMacro.Name + ": " + error, true);
            return false;
        }
        if (IsBlocked(aMacro))
        {
            error = T("This macro is linked to a text file, which is an advanced option, and advanced options are off. "
                      "Turn on \"Advanced options\" on the addon's options page to send it.");
            if (held) LogHeld(aMacro, aFrom, SendLog::EResult::Refused, error);
            else LogSend(aMacro, aFrom, SendLog::EResult::Refused, error);
            ShowError(action, error, !alert, false, true);
            if (alert) Alert(aMacro.Name + ": " + error, true);
            return false;
        }
        // Typing in chat: held until the player is done, instead of refused (never a hotkey: its
        // keys are letters being typed, and Hotkeys.cpp ignores them then anyway). Not while a
        // macro is being sent: then the chat box is ours, and Sender::Start refuses as before.
        if (!held && s_WaitForChat && aFrom != ESendFrom::Hotkey && !Sender::IsBusy() && ChatOpen())
        {
            if (s_ChatWait.Hold(aMacro.Id, WaitSource(aFrom), s_Mumble->Context.MapID, ImGui::GetTime()))
            {
                const Node* chain = ChainOrSeriesOf(aMacro); // "Chain: macro", as the send log names it
                s_ChatWaitName   = chain ? Fmt(T("%s: %s"), chain->Name.c_str(), aMacro.Name.c_str()) : aMacro.Name;
                s_BoxSend        = {}; // a box's click: ApplyBoxAct sets it after this
                s_ChatWaitGen    = ~0ull; // looked up again on the next tick
                s_ChatWaitExists = true;
                s_ChatWaitNow    = {};
                LogSend(aMacro, aFrom, SendLog::EResult::Waiting, T("Chat was open: it goes out once you've closed it."));
                return true; // held: it goes out once chat is closed
            }
        }
        // "Send one line at random": every line is checked first, as for any macro, so a broken
        // line stops it every time, not only when it's picked. Then one line with text goes: the
        // others are emptied, so Sender and SendPlan are unchanged and "Line 3" stays line 3.
        std::vector<Line> pickedLines;
        size_t pick = RandomLine::kNone;
        const bool random = SendsRandomLine(aMacro); // never a chain's step: it sends every line
        if (random)
        {
            const SendPlan::Plan check = SendPlan::Build(lines, false, {});
            if (!check.Error.empty()) error = check.Error;
            else
            {
                const auto last = s_LastPick.find(aMacro.Id);
                pick = RandomLine::Pick(lines, last == s_LastPick.end() ? RandomLine::kNone : last->second, RollBelow);
                pickedLines = RandomLine::Only(lines, pick);
            }
        }
        // The key files read again now, whatever the last read's age: a macro with a pasted line
        // checks Ctrl+V in this read on the sender thread (Sender::Start), so a key saved in the
        // game a moment ago counts (in-game check AJ9). Only file dates are looked at unless one
        // changed, and that on the writer thread.
        if (error.empty()) KeyFiles::Refresh(ImGui::GetTime(), 0.0);
        if (error.empty() && Sender::Start(aMacro.Id, random ? pickedLines : lines,
                                          Advanced::ClearClipboard(s_ClearClipboard, s_AdvancedOn), error))
        {
            s_SendPick = {};
            if (random)
            {
                s_LastPick[aMacro.Id] = pick;
                s_SendPick = {aMacro.Id, pick + 1, lines.size()};
            }
            if (held) LogHeld(aMacro, aFrom, SendLog::EResult::Sending, {});
            else LogSend(aMacro, aFrom, SendLog::EResult::Sending, {});
            s_SendWaitedSec = aWaitedSec;
            if (!held) s_BoxSend = {}; // a box's click: ApplyBoxAct sets it after this
            s_Cooldowns.Started(aMacro.Id, ImGui::GetTime());
            s_Recent.Sent(aMacro.Id);
            SaveRecent();
            s_SendAlertOnFail = alert;
            s_SendAction      = action;
            return true;
        }
        s_SendSeenSeq = Sender::GetStatus().Seq; // already reported here
        if (held) LogHeld(aMacro, aFrom, SendLog::EResult::Refused, error);
        else LogSend(aMacro, aFrom, SendLog::EResult::Refused, error);
        ShowError(action, error, !alert, true);
        if (alert) Alert(aMacro.Name + ": " + error, true);
        return false;
    }

    // The send log's words for what a pasted line cleared off the clipboard, or nullptr.
    const char* ClearedText(PasteRules::ELost aLost)
    {
        switch (aLost)
        {
        case PasteRules::ELost::None:    return nullptr;
        case PasteRules::ELost::Picture: return T("Clipboard cleared (a picture).");
        case PasteRules::ELost::File:    return T("Clipboard cleared (a file).");
        case PasteRules::ELost::Else:    return T("Clipboard cleared (something that isn't text).");
        }
        return nullptr;
    }

    void PollSender()
    {
        if (Sender::StatusSeq() == s_SendSeenSeq) return; // nothing ended: skip copying the status
        const Sender::Status st = Sender::GetStatus();
        if (st.Seq == s_SendSeenSeq) return;
        s_SendSeenSeq = st.Seq;
        if (st.State == Sender::EState::Done || st.State == Sender::EState::Failed)
        {
            s_Cooldowns.Ended(st.MacroId, ImGui::GetTime(), st.State == Sender::EState::Done);
            std::string detail = st.Message;
            const bool picked = s_SendPick.Macro != 0 && s_SendPick.Macro == st.MacroId;
            if (picked && st.State == Sender::EState::Done)
                detail = Fmt(T("Sent line %zu of %zu (picked at random)."), s_SendPick.Line, s_SendPick.Lines);
            if (s_SendWaitedSec >= 0.0)
                detail += " " + Fmt(T("(Waited %d s for chat.)"), Cooldown::WholeSeconds(s_SendWaitedSec));
            // Whether or not it was sent, what was on the clipboard is gone: the log says so.
            if (const char* cleared = ClearedText(st.Cleared)) detail += std::string(" ") + cleared;
            s_SendWaitedSec = -1.0;
            s_SendLog.Finish(st.MacroId, st.State == Sender::EState::Done ? SendLog::EResult::Sent : SendLog::EResult::Failed,
                             detail);
        }
        if (st.State == Sender::EState::Done)
        {
            s_SendNote      = s_SendPick.Macro != 0 && s_SendPick.Macro == st.MacroId
                                  ? Fmt(T("Sent line %zu of %zu (picked at random)."), s_SendPick.Line, s_SendPick.Lines)
                                  : st.Message;
            s_SendNoteUntil = ImGui::GetTime() + kStatusShowSec;
        }
        else if (st.State == Sender::EState::Failed)
        {
            s_SendNote.clear();
            ShowError(s_SendAction, st.Message, !s_SendAlertOnFail, true);
            if (s_SendAlertOnFail)
            {
                const Node* m = s_Tree.Find(st.MacroId);
                Alert((m ? m->Name + ": " : std::string()) + st.Message, true);
            }
        }
        if (st.State == Sender::EState::Done || st.State == Sender::EState::Failed)
        {
            s_SendPick = {}; // that send is over
            // A box that started it uses its turn up now, and only when it was really sent.
            if (s_BoxSend.Box != 0 && s_BoxSend.Macro == st.MacroId)
                s_Boxes.SendEnded(s_BoxSend.Box, st.State == Sender::EState::Done, BoxNow());
            s_BoxSend = {};
        }
    }

    // --- Hotkeys ------------------------------------------------------------------------------
    // Presses are read on the window thread (Hotkeys.cpp) and handled here, on the render thread.

    uint64_t s_CaptureFor = 0;       // macro getting a new hotkey (0 = none)
    double   s_CaptureStartedAt = 0; // when Set... was clicked (ImGui time), for the hint

    void CancelCapture()
    {
        Hotkeys::CancelCapture();
        s_CaptureFor = 0;
    }

    void StartCaptureFor(uint64_t aId)
    {
        s_CaptureFor       = aId;
        s_CaptureStartedAt = ImGui::GetTime();
        Hotkeys::StartCapture();
    }

    // --- Game keys (docs/design.md, "Game keys") ----------------------------------------------
    // The player's game and Nexus keys come from their files (KeyFiles reads them on the writer
    // thread, read only); these say what else a hotkey's key does.

    // settings.json "game_keys_asked": the steps pop-up was shown on a first Set... (once).
    constexpr const char* kKeysAskedSetting = "game_keys_asked";
    bool s_KeysAsked = false;

    // A file's date, local time ("2026-02-24").
    std::string KeysDate(int64_t aUnix)
    {
        const std::time_t t = static_cast<std::time_t>(aUnix);
        std::tm local{};
        char buf[16] = "";
        if (aUnix > 0 && localtime_s(&local, &t) == 0) std::strftime(buf, sizeof(buf), "%Y-%m-%d", &local);
        return buf;
    }

    // Where the game keys come from, inside a sentence: "your saved bindings, 2026-12-03".
    std::string KeysSource(const GameBinds::Table& aTable)
    {
        switch (aTable.Source)
        {
        case GameBinds::ESource::Saved: return Fmt(T("your saved bindings, %s"), KeysDate(aTable.SourceTime).c_str());
        case GameBinds::ESource::Nexus: return Fmt(T("Nexus, %s"), KeysDate(aTable.SourceTime).c_str());
        default:                        return T("GW2's defaults");
        }
    }

    // What a game key's action is called, in the active language when it's one of ours.
    std::string ActionName(const std::string& aName, bool aTranslated)
    {
        return aTranslated ? Localization::LookupText(aName) : aName;
    }

    // Every game action on a key, named ("Dodge", "Mount ability 1"), or empty: not a game key.
    std::string GameActions(const GameBinds::Table& aTable, const Hotkey::Combo& aCombo)
    {
        std::string out;
        for (const GameBinds::Use& u : GameBinds::FindGames(aTable, aCombo))
            out += (out.empty() ? "\"" : ", \"") + ActionName(u.Name, u.Translated) + "\"";
        return out;
    }

    // What else uses a key: the editor's lines under the hotkey, and the pop-up before a new
    // hotkey is saved. Nexus keybinds first (one that keeps the key means the hotkey never fires).
    struct KeyUse
    {
        std::string Text;
        bool        Never = false; // the hotkey never fires
        bool        Game  = false; // a game key
    };
    std::vector<KeyUse> OtherUses(const GameBinds::Table& aTable, const Hotkey::Combo& aCombo)
    {
        std::vector<KeyUse> out;
        if (aCombo.Empty()) return out;
        const std::string keys = Hotkey::Display(aCombo);
        if (const GameBinds::AddonBind* a = GameBinds::FindAddon(aTable, aCombo))
        {
            if (a->Passthrough)
                out.push_back({Fmt(T("%s is also the Nexus keybind \"%s\", which lets the key through, so pressing it "
                                     "does both."), keys.c_str(), a->Identifier.c_str())});
            else
                out.push_back({Fmt(T("%s is the Nexus keybind \"%s\", which keeps the key, so this hotkey never fires. "
                                     "Change it in Nexus > Options > Keybinds, or pick another key."),
                                   keys.c_str(), a->Identifier.c_str()),
                               true});
        }
        const std::string what = GameActions(aTable, aCombo); // quoted: "Dodge", "Mount ability 1"
        if (!what.empty())
        {
            if (aTable.Source == GameBinds::ESource::Defaults)
                out.push_back({Fmt(T("In GW2's default keys, %s is %s. If it's still a game key for you, pressing it "
                                     "does both. Your own keys may differ."), keys.c_str(), what.c_str()),
                               false, true});
            else
                out.push_back({Fmt(T("%s is %s in your game keys (from %s), so pressing it does both."), keys.c_str(),
                                   what.c_str(), KeysSource(aTable).c_str()),
                               false, true});
        }
        return out;
    }

    // A new hotkey that's already used waits here for "Use it anyway" (kKeyClashPopup).
    struct PendingKey
    {
        uint64_t             Id = 0;
        Hotkey::Combo        Combo;
        std::vector<KeyUse>  Uses;
    };
    PendingKey s_PendingKey;
    bool       s_PendingKeyOpen = false; // open the pop-up (at the library window's ID level)
    uint64_t   s_StepsFor       = 0;     // the macro whose first Set... opened the steps pop-up
    bool       s_StepsOpen      = false; // open the steps pop-up in the library window

    // Looks up the current map's name in the background whenever the map changes, so {map} and
    // the filter editor rarely have to wait for it.
    uint32_t s_LastMapId = 0;

    void WatchMap()
    {
        const uint32_t id = WhereAmI().MapId;
        if (id == s_LastMapId) return;
        s_LastMapId = id;
        MapNames::NoteVisit(id); // remembered for the map picker, and its name looked up
    }

    void HandleHotkeys()
    {
        Hotkeys::SetUiTyping(ImGui::GetIO().WantTextInput);

        // A capture only lasts while its macro is on screen.
        if (s_CaptureFor && (!s_ShowMainWindow || s_SelectedId != s_CaptureFor)) CancelCapture();

        Hotkey::Combo combo;
        bool cancelled = false;
        if (Hotkeys::PopCapture(combo, cancelled))
        {
            Node* m = s_Tree.Find(s_CaptureFor);
            s_CaptureFor = 0;
            if (!cancelled && m && m->IsMacro() && SectionOf(*m) == ESection::Library) // a chain's or a scheduled macro has no hotkey
            {
                const std::string why = Hotkey::Refusal(combo);
                if (!why.empty()) ShowError(Fmt(T("Set a hotkey for \"%s\" and pressed %s"), m->Name.c_str(), Hotkey::Display(combo).c_str()), why);
                else if (combo != m->Hotkey)
                {
                    // A game key or a Nexus keybind: a warning the player confirms, never a refusal
                    // (the files can be out of date). Saved only after "Use it anyway".
                    std::vector<KeyUse> uses = OtherUses(*KeyFiles::Current(), combo);
                    if (uses.empty())
                    {
                        m->Hotkey = combo;
                        MarkDirty();
                    }
                    else
                    {
                        s_PendingKey     = {m->Id, combo, std::move(uses)};
                        s_PendingKeyOpen = true;
                    }
                }
            }
        }
        // A key Windows saw but our hook never got: something ahead of us took it (in-game check F1).
        if (s_CaptureFor && Hotkeys::PopMissed(ImGui::GetTime(), combo))
        {
            const Node* m = s_Tree.Find(s_CaptureFor);
            s_CaptureFor = 0;
            // A plain Escape cancels, as it does when the hook gets it.
            if (combo.Key != Hotkey::kVkEscape || combo.HasModifier())
            {
                const std::string keys = Hotkey::Display(combo);
                const std::string action = Fmt(T("Set a hotkey for \"%s\" and pressed %s"), m ? m->Name.c_str() : "", keys.c_str());
                const GameBinds::AddonBind* nexus = GameBinds::FindAddon(*KeyFiles::Current(), combo);
                if (nexus && !nexus->Passthrough)
                    ShowError(action, Fmt(T("%s is the Nexus keybind \"%s\", which keeps the key, so it never reached this "
                                            "addon. Change it in Nexus > Options > Keybinds, or pick another key."),
                                          keys.c_str(), nexus->Identifier.c_str()));
                else
                    ShowError(action, Fmt(T("%s never reached this addon: Nexus, another addon or another program's shortcut (an "
                                            "overlay, a voice chat, your graphics card's software) probably uses it. Check their "
                                            "keybinds, or pick another key."), keys.c_str()));
            }
        }

        while (Hotkeys::PopPress(combo))
        {
            if (s_CaptureFor) continue;
            // An old plain Mouse 3/4/5 hotkey never fires (mouse buttons need Ctrl, Alt or Shift).
            if (!Hotkey::Fires(combo)) continue;
            // Only macros active here count: the same hotkey can be used for, say, a WvW macro and a PvE one.
            const Here here = WhereAmI();
            // A macro blocked by Advanced options still counts here, so a shared key sends nothing,
            // as the hotkey editor's "Also set on" warning says.
            std::vector<Node*> macros;
            for (Node* m : s_Tree.MacrosWithHotkey(combo))
                if (IsActiveHere(*m, here)) macros.push_back(m);
            if (macros.empty()) continue;
            if (macros.size() == 1 && IsBlocked(*macros[0]))
            {
                // One alert per macro every few seconds, so mashing the key doesn't stack them.
                const double now = ImGui::GetTime();
                if (s_BlockedAlertId != macros[0]->Id || now - s_BlockedAlertAt >= kBlockedAlertEverySec)
                {
                    s_BlockedAlertId = macros[0]->Id;
                    s_BlockedAlertAt = now;
                    Alert(Fmt(T("%s is linked to a text file, an advanced option that's off, so its hotkey does nothing."),
                              macros[0]->Name.c_str()), false);
                }
                continue;
            }
            if (macros.size() > 1)
            {
                const std::string why = Fmt(T("%s is set on %zu macros, so nothing was sent. Give each macro its own hotkey."),
                                            Hotkey::Display(combo).c_str(), macros.size());
                ShowError(Fmt(T("Pressed the hotkey %s"), Hotkey::Display(combo).c_str()), why, false);
                Alert(why, true);
                continue;
            }
            SendMacro(*macros[0], ESendFrom::Hotkey);
        }
    }

    void DrawHotkeyRow(Node& aMacro)
    {
        UiFont::Row row;
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(T("Hotkey:"));
        if (s_CaptureFor == aMacro.Id && Hotkeys::IsCapturing())
        {
            ImGui::SameLine();
            ImGui::TextColored(kWarnColor, T("Press a key or mouse button (Escape cancels)..."));
            row.Next(UiFont::ButtonWidth(T("Cancel")));
            if (ImGui::SmallButton(T("Cancel"))) CancelCapture();
            // A Windows shortcut of another program never reaches the game, and nothing can
            // tell which key was pressed (in-game check F1): a hint after a while.
            if (ImGui::GetTime() - s_CaptureStartedAt >= Hotkey::kHintAfterSec)
                ImGui::TextColored(kWarnColor, T("Pressed a key and nothing happens? Windows may be giving it to another "
                                               "program as a shortcut (an overlay, a voice chat, your keyboard's or "
                                               "graphics card's software), so it never reaches the game. Pick a "
                                               "different key."));
            return;
        }

        const std::string keys = aMacro.Hotkey.Empty() ? std::string(T("None")) : Hotkey::Display(aMacro.Hotkey);
        row.Next(UiFont::TextWidth(keys.c_str()));
        if (aMacro.Hotkey.Empty()) ImGui::TextDisabled(T("None"));
        else if (Hotkey::NeedsModifier(aMacro.Hotkey)) ImGui::TextColored(kErrorColor, "%s", keys.c_str());
        else ImGui::TextUnformatted(keys.c_str());
        const char* setLabel = aMacro.Hotkey.Empty() ? T("Set...") : T("Change...");
        row.Next(UiFont::ButtonWidth(setLabel));
        if (ImGui::SmallButton(setLabel))
        {
            KeyFiles::Refresh(ImGui::GetTime(), KeyFiles::kMaxAgeSec); // the warnings use the newest keys
            if (s_KeysAsked) StartCaptureFor(aMacro.Id);
            else
            {
                // The first time: how to save the game keys, so the warnings can be right. The
                // capture starts when it's closed.
                s_StepsFor  = aMacro.Id;
                s_StepsOpen = true;
            }
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip(T("Then press the key you want, with Ctrl, Alt or Shift if you like.\n"
                              "Mouse 3 (middle), Mouse 4 and Mouse 5 work too, together with Ctrl, Alt or Shift.\n"
                              "The key still does its normal job in game, so pick one you don't use there.\n"
                              "Hotkeys don't fire while you're typing in chat or in a text box."));
        if (!aMacro.Hotkey.Empty())
        {
            row.Next(UiFont::ButtonWidth(T("Clear##hotkey")));
            if (ImGui::SmallButton(T("Clear##hotkey")))
            {
                aMacro.Hotkey = {};
                MarkDirty();
            }
            if (Hotkey::NeedsModifier(aMacro.Hotkey))
            {
                ImGui::TextColored(kErrorColor, T("This hotkey doesn't work any more: mouse buttons need Ctrl, Alt or "
                                                "Shift. Click Change... to set a new one."));
                return;
            }
            // A shared hotkey is only a conflict where both macros can be active at once. Worked
            // out again when the macro, its hotkey or the library changed (or twice a second).
            static struct { uint64_t Id = 0; Hotkey::Combo Key; uint64_t Gen = 0; double At = -1.0; std::string Names; } shared;
            const double now = ImGui::GetTime();
            if (shared.Id != aMacro.Id || !(shared.Key == aMacro.Hotkey) || shared.Gen != s_TreeGen || now < shared.At ||
                now - shared.At >= kCacheRefreshSec)
            {
                shared.Id  = aMacro.Id;
                shared.Key = aMacro.Hotkey;
                shared.Gen = s_TreeGen;
                shared.At  = now;
                shared.Names.clear();
                for (const Node* n : s_Tree.MacrosWithHotkey(aMacro.Hotkey))
                    if (n != &aMacro && FiltersOverlap(aMacro, *n)) shared.Names += (shared.Names.empty() ? "" : ", ") + n->Name;
            }
            // Another program's Windows shortcut: the key never reaches the game (in-game check F1).
            if (Hotkeys::WindowsShortcut(aMacro.Hotkey, now) == Hotkey::EShortcut::Taken)
            {
                ImGui::TextColored(kErrorColor, T("Another program uses %s as a Windows shortcut, so the key never "
                                                "reaches the game and this hotkey does nothing. Change that program's "
                                                "shortcut (an overlay, a voice chat, your keyboard's or graphics card's "
                                                "software), or pick another key."),
                                   keys.c_str());
            }
            const std::string& names = shared.Names;
            if (!names.empty())
            {
                ImGui::TextColored(kWarnColor, T("Also set on: %s. Where both are active, this hotkey sends nothing."),
                                   names.c_str());
            }
            // A Nexus keybind or a game key on it (the player's files, else GW2's defaults).
            KeyFiles::Refresh(now, KeyFiles::kMaxAgeSec);
            bool gameKey = false;
            for (const KeyUse& u : OtherUses(*KeyFiles::Current(), aMacro.Hotkey))
            {
                ImGui::TextColored(u.Never ? kErrorColor : kWarnColor, "%s", u.Text.c_str());
                gameKey = gameKey || u.Game;
            }
            if (!gameKey && !aMacro.Hotkey.HasModifier() && aMacro.Hotkey.Key < 0x60 && aMacro.Hotkey.Key > Hotkey::kVkXButton2)
            {
                ImGui::TextColored(kWarnColor, T("Plain letters, numbers and keys like Space are usually game keys. "
                                               "Adding Ctrl, Alt or Shift is safer."));
            }
        }
    }

    // Marks or unmarks a folder or macro as a favourite. Marking one more than
    // QuickLists::kMaxFavourites is refused, with the reason (nothing is dropped quietly).
    void SetFavourite(Node& aNode, bool aOn, const char* aAction)
    {
        if (aOn == aNode.Favourite) return;
        if (aOn && SectionOf(aNode) != ESection::Library) return; // chained and scheduled macros never are
        if (aOn && !QuickLists::CanAddFavourite(s_Tree))
        {
            ShowError(aAction, Localization::Fmt(TR("You can have up to %d favourites. Untick one first, then mark \"%s\"."),
                                                 QuickLists::kMaxFavourites, aNode.Name.c_str()));
            return;
        }
        aNode.Favourite = aOn;
        // Pinned means favourite: an unticked one can't stay pinned, and a newly ticked one starts
        // unpinned (an old id left in a hand-edited "pinned" list must not come back to life).
        s_Tree.Unpin(aNode.Id);
        MarkDirty();
    }

    // Pins a folder or macro to the top of the quick menu's Favourites (pinning also ticks Favourite),
    // or unpins it (it stays a favourite). Pinning needs room for one more favourite when it
    // isn't one yet: refused, with the reason, like SetFavourite.
    void SetPinned(Node& aNode, bool aOn, const char* aAction)
    {
        const bool pinned = aNode.Favourite && s_Tree.IsPinned(aNode.Id);
        if (aOn == pinned) return;
        if (aOn && SectionOf(aNode) != ESection::Library) return; // pinning makes a favourite: see SetFavourite
        if (!aOn)
        {
            s_Tree.Unpin(aNode.Id);
            MarkDirty();
            return;
        }
        if (!QuickLists::CanPin(s_Tree, aNode))
        {
            ShowError(aAction, Localization::Fmt(TR("You can have up to %d favourites. Untick one first, then pin \"%s\"."),
                                                 QuickLists::kMaxFavourites, aNode.Name.c_str()));
            return;
        }
        s_Tree.PrunePinned(); // old places of unticked or deleted items must not use up the list
        s_Tree.Unpin(aNode.Id);
        aNode.Favourite = true;
        s_Tree.Pin(aNode.Id);
        MarkDirty();
    }

    // Room for one more favourite: a count of the whole library, so not every frame.
    bool FavouritePlaceFree()
    {
        static TreeValue<bool> place;
        return place.Get([] { return QuickLists::CanAddFavourite(s_Tree); });
    }

    // Below, with the on-screen buttons:
    void DrawScreenButtonBox(const Node& aNode);
    void DrawScreenButtonItem(const Node& aNode);

    // Favourite: listed at the top of the quick menu, wherever you are. Pin to Favourites: at the
    // top of that list, in the order you choose (greyed out while all the places are taken).
    // Show a button on the screen: the on-screen button for it (docs/design.md, "On-screen buttons").
    void DrawFavouriteRow(Node& aNode)
    {
        UiFont::Row row;
        bool fav = aNode.Favourite;
        if (ImGui::Checkbox(T("Favourite"), &fav)) SetFavourite(aNode, fav, T("Ticked Favourite"));
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip(T("Favourites are listed at the top of the quick menu on every map (faded where\n"
                              "they're not active), and marked with * in the library. Up to %d folders and macros."),
                              QuickLists::kMaxFavourites);

        row.Next(UiFont::CheckboxWidth(T("Pin to Favourites")));
        bool pin = aNode.Favourite && s_Tree.IsPinned(aNode.Id);
        const bool canPin = pin || aNode.Favourite || FavouritePlaceFree(); // QuickLists::CanPin, its count kept
        if (!canPin)
        {
            ImGui::PushItemFlag(ImGuiItemFlags_Disabled, true);
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
        }
        const bool clicked = ImGui::Checkbox(T("Pin to Favourites"), &pin);
        if (!canPin)
        {
            ImGui::PopStyleVar();
            ImGui::PopItemFlag();
        }
        if (clicked) SetPinned(aNode, pin, T("Ticked Pin to Favourites"));
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("%s", canPin ? T("Puts it at the top of the quick menu's Favourites, above the others. Pinning\n"
                                              "also ticks Favourite. Change the order with Move up and Move down in the\n"
                                              "quick menu's right-click menu, or in the settings.")
                                           : T("All the favourite places are taken: untick a favourite or unpin one first."));
        row.Next(UiFont::CheckboxWidth(T("Show a button on the screen")));
        DrawScreenButtonBox(aNode);
    }

    // A folder's colour (docs/design.md, "Folder colours"): Default, then the palette's swatches, in
    // a row that wraps. The chosen one has a frame. Only the name's colour; macros keep theirs.
    void DrawFolderColourRow(Node& aFolder)
    {
        const float size = ImGui::GetFrameHeight();
        const ImVec2 swatch(size, size);
        const ImGuiColorEditFlags flags = ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoAlpha | ImGuiColorEditFlags_NoDragDrop;
        const ImU32 frame = ImGui::GetColorU32(ImGuiCol_Text);
        UiFont::Row row;
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(T("Colour:"));
        const auto pick = [&](const char* aId, const ImVec4& aColour, const char* aTip, const std::string& aKey) {
            row.Next(size);
            if (ImGui::ColorButton(aId, aColour, flags, swatch) && aFolder.Colour != aKey)
            {
                aFolder.Colour = aKey;
                MarkDirty();
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", aTip);
            if (aFolder.Colour == aKey)
            {
                const float pad = Px(2.0f);
                const ImVec2 lo = ImGui::GetItemRectMin(), hi = ImGui::GetItemRectMax();
                ImGui::GetWindowDrawList()->AddRect(ImVec2(lo.x - pad, lo.y - pad), ImVec2(hi.x + pad, hi.y + pad), frame, 0.0f, 0, pad);
            }
        };
        pick("##colour_default", kFolderColor, T("Default"), std::string());
        for (size_t i = 0; i < FolderColours::Count(); i++)
        {
            const FolderColours::Entry& e = FolderColours::Palette()[i];
            ImGui::PushID(static_cast<int>(i));
            pick("##colour", ImVec4(e.R, e.G, e.B, 1.0f), Localization::Lookup(e.Label), e.Key);
            ImGui::PopID();
        }
        if (!aFolder.Colour.empty() && !FolderColours::Find(aFolder.Colour))
            ImGui::TextDisabled(T("Its colour is from a newer version of this addon, so it's shown in the default colour here."));
    }

    // Cooldown: how long the hotkey waits before sending this macro again (0 = off).
    void DrawCooldownRow(Node& aMacro)
    {
        if (!s_AdvancedOn) // an advanced option: hidden, and ignored, while they're off
        {
            if (aMacro.CooldownSec > 0)
                ImGui::TextDisabled(T("Cooldown: %d s, ignored while advanced options are off."), aMacro.CooldownSec);
            return;
        }
        UiFont::Row row;
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(T("Cooldown:"));
        row.Next(Px(70.0f));
        ImGui::SetNextItemWidth(Px(70.0f));
        int sec = aMacro.CooldownSec;
        if (InputNumber("##cooldown", &sec, 0, 0))
        {
            sec = std::clamp(sec, 0, Cooldown::kMaxSec);
            if (sec != aMacro.CooldownSec)
            {
                aMacro.CooldownSec = sec;
                MarkDirty();
            }
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip(T("Seconds the hotkey waits before it sends this macro again (0 = off, at most 600).\n"
                              "Presses during the cooldown are ignored; the first one shows an alert.\n"
                              "Send now, the quick menu and on-screen buttons don't wait for it,\n"
                              "but they start the cooldown too.\n"
                              "Even with 0, a hotkey ignores presses for 1 second after its macro was sent."));
        row.Next(UiFont::TextWidth(T("seconds")));
        ImGui::TextDisabled(T("seconds"));
        const Cooldown::Wait wait = s_Cooldowns.ForHotkey(aMacro.Id, aMacro.CooldownSec, ImGui::GetTime());
        if (wait.ByCooldown)
        {
            const std::string left = Fmt(T("(%d s left)"), Cooldown::WholeSeconds(wait.Seconds));
            row.Next(UiFont::TextWidth(left.c_str()));
            ImGui::TextColored(kWarnColor, "%s", left.c_str());
        }
    }

    int s_MapIdInput = 0;

    // The filter editor's map search: names from the GW2 API's full list (MapNames), maps you've
    // been to first. Results are refreshed when the text changes and every 30 frames (names that
    // arrive meanwhile).
    char                         s_MapSearch[64] = "";
    std::string                  s_MapSearchFor;
    int                          s_MapSearchFrame = -1000;
    std::vector<MapNames::Entry> s_MapResults;
    constexpr size_t             kMapResults = 12;

    std::string MapEntryText(const MapNames::Entry& aEntry)
    {
        std::string text = aEntry.Name.empty() ? Fmt(T("Map %u"), static_cast<unsigned>(aEntry.Id)) : aEntry.Name;
        if (!aEntry.Region.empty()) text += " - " + aEntry.Region;
        text += " (" + std::to_string(aEntry.Id) + ")";
        if (aEntry.Visited) text += std::string("  ") + T("(been there)");
        return text;
    }

    template <typename HasMap, typename AddMap>
    void DrawMapPicker(const HasMap& aHasMap, const AddMap& aAddMap)
    {
        auto pick = [&](const MapNames::Entry& aEntry) {
            ImGui::PushID(static_cast<int>(aEntry.Id));
            const bool have = aHasMap(static_cast<int>(aEntry.Id));
            const std::string text = MapEntryText(aEntry);
            if (have) ImGui::TextDisabled(T("%s (in the list)"), text.c_str());
            else if (ImGui::Selectable(text.c_str())) aAddMap(static_cast<int>(aEntry.Id));
            ImGui::PopID();
        };

        UiFont::Row row;
        ImGui::SetNextItemWidth(Px(240.0f));
        ForgetOldUndo("##mapsearch", s_MapSearch);
        ImGui::InputTextWithHint("##mapsearch", T("Find a map by name or id"), s_MapSearch, sizeof(s_MapSearch));
        row.Next(UiFont::ButtonWidth(T("Maps you've been to")) + ImGui::GetFrameHeight());
        ImGui::SetNextItemWidth(UiFont::ButtonWidth(T("Maps you've been to")) + ImGui::GetFrameHeight());
        if (ImGui::BeginCombo("##visited", T("Maps you've been to")))
        {
            const std::vector<MapNames::Entry> visited = MapNames::Visited(30); // a copy: only while the list is open
            if (visited.empty()) ImGui::TextDisabled(T("None yet: maps are remembered as you visit them."));
            for (const MapNames::Entry& e : visited) pick(e);
            ImGui::EndCombo();
        }

        const std::string query = Search::Trim(s_MapSearch);
        if (query.empty()) return;
        const int frame = ImGui::GetFrameCount();
        if (query != s_MapSearchFor || frame - s_MapSearchFrame >= 30 || frame < s_MapSearchFrame)
        {
            s_MapResults = MapNames::Find(query, kMapResults);
            s_MapSearchFor = query;
            s_MapSearchFrame = frame;
        }
        if (s_MapResults.empty())
        {
            const MapNames::State st = MapNames::GetState();
            if (st.Listed == 0 && st.Refreshing) ImGui::TextDisabled(T("The map list is still loading from the GW2 API..."));
            else if (st.Listed == 0 && s_AdvancedOn)
                ImGui::TextDisabled(T("The map list isn't loaded yet (it comes from the GW2 API). Try Refresh map list "
                                    "on the addon's options page, or add the map by its id."));
            else if (st.Listed == 0)
                ImGui::TextDisabled(T("The map list isn't loaded yet (it comes from the GW2 API). Try again later, or add "
                                    "the map by its id."));
            else ImGui::TextDisabled(T("No map matches."));
            return;
        }
        ImGui::BeginChild("##mapresults", ImVec2(0.0f, ImGui::GetTextLineHeightWithSpacing() *
                          (static_cast<float>(std::min<size_t>(s_MapResults.size(), 6)) + 0.5f)), true);
        for (const MapNames::Entry& e : s_MapResults) pick(e);
        ImGui::EndChild();
        if (s_MapResults.size() >= kMapResults) ImGui::TextDisabled(T("Only the first %zu matches are shown."), kMapResults);
    }

    // --- The tour (docs/design.md, "First-run welcome and tour") -------------------------------
    // While it runs, the parts of the library window a step can point at note where they were drawn
    // this frame (TourMark); DrawTour then outlines the current step's part and puts its box beside it.

    constexpr size_t kTourTargets = static_cast<size_t>(Welcome::ETarget::Count);
    bool   s_TourOn           = false;
    size_t s_TourStep         = 0;
    bool   s_TourEntered      = false; // the step's setup (selecting a macro) is still to do
    bool   s_TourStartRequest = false; // "Take the tour" on the options page or in the welcome
    ImVec2 s_TourMin[kTourTargets];
    ImVec2 s_TourMax[kTourTargets];
    bool   s_TourSeen[kTourTargets] = {};
    ImVec2 s_TourBoxSize; // the box's size last frame, to place it
    Welcome::ETarget s_TourScrollTo = Welcome::ETarget::None; // scroll this part into view once

    // After the item (or group, or child window) that a step points at. Only the part its pane
    // shows counts; when a step starts, a part scrolled out of its pane is scrolled into view.
    void TourMark(Welcome::ETarget aTarget)
    {
        const size_t i = static_cast<size_t>(aTarget);
        if (!s_TourOn || i == 0 || i >= kTourTargets) return;
        const ImRect clip = ImGui::GetCurrentWindow()->ClipRect;
        const ImVec2 min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
        if (s_TourScrollTo == aTarget)
        {
            s_TourScrollTo = Welcome::ETarget::None;
            if (min.y < clip.Min.y || min.y > clip.Max.y) ImGui::SetScrollHereY(0.0f);
        }
        s_TourMin[i]  = ImVec2(std::clamp(min.x, clip.Min.x, clip.Max.x), std::clamp(min.y, clip.Min.y, clip.Max.y));
        s_TourMax[i]  = ImVec2(std::clamp(max.x, clip.Min.x, clip.Max.x), std::clamp(max.y, clip.Min.y, clip.Max.y));
        s_TourSeen[i] = true;
    }

    void StartTour()
    {
        s_TourOn      = true;
        s_TourStep    = 0;
        s_TourEntered = true;
    }

    // --- Folding sections of the details pane (docs/design.md, "Macro editor layout") --------------

    EditorLayout::Sections s_Sections; // settings.json "editor_sections": which sections are open

    // A folding section: its header shows a summary, and a warning (in yellow) even while it's
    // closed, so folding never hides a problem. Open or closed is the same for every macro.
    bool Section(const std::string& aHeader, const char* aWarning, bool& aOpen, const char* aId)
    {
        const std::string label = aWarning ? aHeader + "  " + aWarning : aHeader;
        ImGui::SetNextItemOpen(aOpen, ImGuiCond_Always);
        if (aWarning) ImGui::PushStyleColor(ImGuiCol_Text, kWarnColor);
        // Drawn with "%s": a "##" in a name or a note is just text, not part of the id.
        const bool open = ImGui::TreeNodeEx(aId, ImGuiTreeNodeFlags_CollapsingHeader, "%s", label.c_str());
        if (aWarning) ImGui::PopStyleColor();
        if (open != aOpen)
        {
            aOpen = open;
            if (!Storage::SaveSetting(EditorLayout::kSetting, EditorLayout::ToJson(s_Sections)))
                LogF(LOGL_WARNING, "The editor's open sections couldn't be saved.");
        }
        return open;
    }

    void DrawFilterModes(Node& aNode); // the section's parts, below
    void DrawFilterMaps(Node& aNode, const Here& aHere);
    void DrawFilterHere(bool aActive, const Here& aHere);

    // "Where it's active" for a macro or a folder (a folder's filter limits everything inside it).
    void DrawFilters(Node& aNode)
    {
        const bool folder = aNode.IsFolder();
        const Here here = WhereAmI();
        const bool active = IsActiveHere(aNode, here);
        const std::string header = Fmt(T("Where it's active: %s"), FilterSummary(aNode).c_str());
        const bool never = NeverActive(aNode);
        const char* warning = never ? T("(can't be active anywhere)") : active ? nullptr : T("(not here)");
        if (!Section(header, warning, s_Sections.Where, "##sec_where")) return;
        ImGui::Indent();
        if (folder)
            ImGui::TextWrapped(T("A folder's filter limits everything inside it, sub-folders too: a macro is active "
                               "only where its own filter and every folder above it allow."));
        else
            ImGui::TextWrapped(T("Hotkeys, on-screen buttons and the quick menu only use a macro where it's active (a "
                               "favourite is faded elsewhere, but still sends). Send now here in the library always works."));
        const std::string limits = FolderLimits(aNode);
        if (!limits.empty()) ImGui::TextWrapped(T("Also limited by the folders above it: %s"), limits.c_str());
        if (never)
            ImGui::TextColored(kWarnColor, "%s", folder ? T("Nothing in this folder can be active anywhere: its filter and the folders above it have no game mode or map in common.")
                                                        : T("This macro can't be active anywhere: its filter and its folders' have no game mode or map in common."));

        DrawFilterModes(aNode);
        DrawFilterMaps(aNode, here);
        DrawFilterHere(active, here);
        ImGui::Unindent();
    }

    // Game modes. At least one stays ticked: "none" would mean the macro can never be used.
    void DrawFilterModes(Node& aNode)
    {
        const bool folder = aNode.IsFolder();
        if (aNode.GameModes == GM_None) aNode.GameModes = GM_All;
        UiFont::Row modesRow;
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(T("Game modes:"));
        const uint8_t bits[] = {GM_PvE, GM_WvW, GM_PvP};
        for (uint8_t b : bits)
        {
            modesRow.Next(UiFont::CheckboxWidth(ModeName(b)));
            bool on = (aNode.GameModes & b) != 0;
            if (ImGui::Checkbox(ModeName(b), &on))
            {
                const uint8_t next = on ? static_cast<uint8_t>(aNode.GameModes | b)
                                        : static_cast<uint8_t>(aNode.GameModes & ~b);
                if (next == GM_None)
                    ShowError(Fmt(T("Unticked %s under \"Where it's active\" for \"%s\""), ModeName(b), aNode.Name.c_str()),
                              folder ? T("A folder needs at least one game mode.") : T("A macro needs at least one game mode."));
                else
                {
                    aNode.GameModes = next;
                    MarkDirty();
                }
            }
            if (ImGui::IsItemHovered())
            {
                if (b == GM_WvW) ImGui::SetTooltip(T("Includes Armistice Bastion and Edge of the Mists."));
                else if (b == GM_PvE) ImGui::SetTooltip(T("Open world, story, fractals, raids and strikes."));
                else ImGui::SetTooltip(T("PvP maps, including the Heart of the Mists lobby."));
            }
        }
    }

    // Maps: one button per map, flowing onto more rows when there are many, then the ways to add one.
    void DrawFilterMaps(Node& aNode, const Here& aHere)
    {
        UiFont::Row mapsRow;
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(T("Maps:"));
        if (aNode.MapIds.empty())
        {
            ImGui::SameLine();
            ImGui::TextDisabled(T("Any map"));
        }
        int removeAt = -1;
        for (size_t i = 0; i < aNode.MapIds.size(); i++)
        {
            ImGui::PushID(static_cast<int>(i));
            const uint32_t mapId = static_cast<uint32_t>(aNode.MapIds[i]);
            const std::string name = MapNames::Label(mapId);
            // The API's full list doesn't have it: removed or replaced in a game update, maybe.
            const bool unlisted = MapNames::Unlisted(mapId);
            const std::string label = name + (unlisted ? " (!)" : "") + " x";
            mapsRow.Next(UiFont::ButtonWidth(label.c_str()));
            if (unlisted) ImGui::PushStyleColor(ImGuiCol_Text, kWarnColor);
            if (ImGui::SmallButton(label.c_str())) removeAt = static_cast<int>(i);
            if (unlisted) ImGui::PopStyleColor();
            if (ImGui::IsItemHovered())
            {
                if (unlisted)
                    ImGui::SetTooltip(T("Remove %s\nThe GW2 API's map list doesn't have this id: the map may have been "
                                      "removed or replaced in a game update (then this filter never matches), or "
                                      "it's an instance the API doesn't list."), name.c_str());
                else ImGui::SetTooltip(T("Remove %s"), name.c_str());
            }
            ImGui::PopID();
        }
        if (removeAt >= 0)
        {
            aNode.MapIds.erase(aNode.MapIds.begin() + removeAt);
            MarkDirty();
        }

        auto hasMap = [&](int aId) {
            for (int m : aNode.MapIds)
                if (m == aId) return true;
            return false;
        };
        auto addMap = [&](int aId) {
            const std::string action = Fmt(T("Added map id %d to \"%s\""), aId, aNode.Name.c_str());
            if (aId <= 0) ShowError(action, T("Map ids are positive numbers."));
            else if (hasMap(aId)) ShowError(action, T("That map is already in the list."));
            else if (aNode.MapIds.size() >= kMaxMapIds)
                ShowError(action, aNode.IsFolder() ? Fmt(T("A folder can list at most %zu maps."), kMaxMapIds)
                                                   : Fmt(T("A macro can list at most %zu maps."), kMaxMapIds));
            else
            {
                aNode.MapIds.push_back(aId);
                MarkDirty();
            }
        };

        const int current = static_cast<int>(aHere.MapId);
        const bool canAddCurrent = current > 0 && !hasMap(current);
        if (!canAddCurrent) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
        const std::string addCurrent = current > 0 ? Fmt(T("Add this map: %s"), MapNames::Label(aHere.MapId).c_str()) : std::string(T("Add this map"));
        UiFont::Row addRow;
        if (ImGui::SmallButton(addCurrent.c_str()) && canAddCurrent) addMap(current);
        if (!canAddCurrent) ImGui::PopStyleVar();
        addRow.Next(Px(90.0f));
        ImGui::SetNextItemWidth(Px(90.0f));
        InputNumber("##mapid", &s_MapIdInput, 0, 0);
        addRow.Next(UiFont::ButtonWidth(T("Add id")));
        if (ImGui::SmallButton(T("Add id"))) addMap(s_MapIdInput);
        DrawMapPicker(hasMap, addMap);
        ImGui::TextDisabled(T("Map names come from the GW2 API. Ids are also listed on the GW2 wiki."));
    }

    // Whether it's active on the map the player is on.
    void DrawFilterHere(bool aActive, const Here& aHere)
    {
        const std::string where = aHere.MapId ? MapNames::Label(aHere.MapId) : std::string(T("no map"));
        if (aActive) ImGui::TextDisabled(T("Active here (%s, %s)."), ModeName(aHere.Mode), where.c_str());
        else ImGui::TextColored(kWarnColor, T("Not active here (%s, %s)."), ModeName(aHere.Mode), where.c_str());
    }

    // --- Preview: how the lines read in chat, without sending (drawn below, after the text layout) -

    // A text laid out by LayOutText.
    using ColourRun = ChatLook::Look::Run; // covers the bytes up to End; Colour is what the caller makes of it
    struct TextLayout
    {
        struct Piece { size_t At, Len; float X; int Row; bool Symbol; uint32_t Colour; };
        std::vector<Piece> Pieces;
        float Width = 0.0f;
        int   Rows  = 1;
    };

    struct PreviewLine
    {
        SendPlan::Typed Typed;
        ChatLook::Look  Look;
        TextLayout      Chat, Under; // Look.Text, and Look.Typed smaller under it
    };
    struct PreviewState
    {
        uint64_t                 MacroId = 0; // 0: no preview shown
        std::vector<Line>        Lines;       // the lines it was made from: an edit hides it
        std::vector<PreviewLine> Shown;
        bool                     HasPlaceholders = false;
        // What the texts and layouts were made for; made again when one changes.
        std::string    You;             // "You" in the language shown
        const void*    Font    = nullptr; // compared only, never read through
        unsigned       FontGen = 0;
        float          Size = 0.0f, Room = 0.0f;
    };
    PreviewState s_Preview;

    void MakePreview(const Node& aMacro);
    void DrawPreview(const Node& aMacro);

    void DrawSendStatus()
    {
        const Sender::Status st = Sender::GetStatus();
        if (st.State == Sender::EState::Sending)
        {
            // Normal text: sending is progress, not a warning.
            if (st.Line == 0) ImGui::TextUnformatted(T("Preparing...")); // filling in placeholders
            else ImGui::Text(T("Sending line %zu of %zu..."), st.Line, st.Lines);
        }
        else if (!s_SendNote.empty() && ImGui::GetTime() < s_SendNoteUntil)
        {
            ImGui::TextDisabled("%s", s_SendNote.c_str());
        }
    }

    Node* NodeOrRoot(uint64_t aId)
    {
        if (aId == 0) return &s_Tree.Root();
        return s_Tree.Find(aId);
    }

    // The library folder new items go into: the selected folder, the selected macro's folder, or
    // the top level (also when the selection is in the Chains or Scheduled tree: an import's
    // target, say).
    Node& InsertFolder()
    {
        Node* sel = s_Tree.Find(s_SelectedId);
        if (!sel || SectionOf(*sel) != ESection::Library) return s_Tree.Root();
        return sel->IsFolder() ? *sel : *sel->Parent;
    }

    // Where New > Macro (aMacro) or New > Folder puts it. In the library, InsertFolder. In the
    // Chains tree (docs/design.md, "Chained macros"): a macro goes into the selected chain (or the
    // selected macro's chain), else the library's top level; a folder into the selected folder of
    // chains (or the folder a selected chain or chain's macro is in), else the top of Chains.
    // In the Scheduled tree both go into the selected folder (the Scheduled node itself: its top),
    // or the selected macro's folder. The Schedule Chains tree does as the Chains tree.
    Node& InsertParent(bool aMacro)
    {
        Node* sel = s_Tree.Find(s_SelectedId);
        if (!sel) return InsertFolder();
        const ESection section = SectionOf(*sel);
        if (section == ESection::Library) return InsertFolder();
        if (section == ESection::Scheduled) return sel->IsFolder() ? *sel : *sel->Parent;
        Node* chain = sel->IsMacro() ? sel->Parent : sel->IsPlainFolder() ? nullptr : sel;
        if (aMacro) return chain ? *chain : s_Tree.Root();
        Node* at = chain ? chain->Parent : sel;
        return at ? *at : s_Tree.Top(section);
    }

    // The name of the Chains, Scheduled or Schedule Chains tree's top node, which has none of its own;
    // nullptr for the library's.
    const char* SectionName(ESection aSection)
    {
        switch (aSection)
        {
        case ESection::Chains:    return T("Chains");
        case ESection::Scheduled: return T("Scheduled");
        case ESection::ScheduleChains: return T("Schedule Chains");
        case ESection::Library:   break;
        }
        return nullptr;
    }

    // A folder's name, with the four top nodes' ("Top level", "Chains", "Scheduled", "Schedule Chains").
    std::string FolderName(const Node& aFolder)
    {
        if (aFolder.Parent) return aFolder.Name;
        const char* section = SectionName(SectionOf(aFolder));
        return section ? section : T("Top level");
    }

    // The folders a node is in, top first, joined by " > " ("Examples > Basics"), or "" at the top level.
    // In the Chains tree it starts with "Chains" ("Chains > Metas > Formups"), in the Scheduled
    // tree with "Scheduled".
    std::string FoldersAbove(const Node& aNode)
    {
        std::vector<const Node*> chain;
        for (const Node* n = aNode.Parent; n && n->Parent; n = n->Parent) chain.push_back(n);
        const char* section = aNode.Parent ? SectionName(SectionOf(aNode)) : nullptr;
        std::string path = section ? section : "";
        for (auto it = chain.rbegin(); it != chain.rend(); ++it) path += (path.empty() ? "" : " > ") + (*it)->Name;
        return path;
    }

    std::string PathOf(const Node& aNode)
    {
        const std::string folders = FoldersAbove(aNode);
        if (const char* section = SectionName(SectionOf(aNode))) return folders.empty() ? std::string(section) : folders;
        return folders.empty() ? std::string(T("Top level")) : std::string(T("Top level")) + " > " + folders;
    }

    // Where a node is, as a sentence for the editor's header: "At the top level." or
    // "In Examples > Basics."
    std::string HeaderWhere(const Node& aNode)
    {
        const std::string folders = FoldersAbove(aNode);
        return folders.empty() ? std::string(T("At the top level.")) : Fmt(T("In %s."), folders.c_str());
    }

    // --- Scheduled macros: the times' form --------------------------------------------------------
    // Times are shown as Windows shows them, 12 or 24 hours (docs/design.md, "Scheduled macros").
    // Read once, in Ui::Init.
    bool s_12Hours = false;

    void ReadClockForm()
    {
        wchar_t format[80] = {};
        s_12Hours = GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_SSHORTTIME, format, 80) > 0 && Schedule::Uses12Hours(format);
    }

    // --- Moving a macro into a chain or Scheduled, or out of Scheduled (docs/design.md, "Chained
    // macros", "Scheduled macros") ---------
    bool HasScreenButton(uint64_t aId); // with the on-screen buttons, below
    void HideScreenButton(uint64_t aId);
    size_t ChainCount(); // with the Chains node, below
    size_t SeriesCount(); // with the Schedule Chains node, below

    // Whether moving this macro to aDest (a folder or a chain) takes something away: into a chain or
    // Scheduled its hotkey, cooldown, favourite mark (and pin) and on-screen button, into a chain
    // also "Send one line at random", out of Scheduled its schedule, and out of a schedule chain its
    // timer. A schedule of only minutes and a count, with General's sound, goes into a schedule chain
    // whole (FitSection). Only when something is lost the move asks first.
    bool LosesOnMove(const Node& aNode, const Node& aDest)
    {
        const ESection from = SectionOf(aNode), to = SectionOf(aDest);
        if (!aNode.IsMacro() || from == to) return false;
        const Schedule::Setting& s = aNode.Schedule;
        if (from == ESection::Scheduled && to == ESection::ScheduleChains && s.Kind == Schedule::EKind::Every && !s.Hours && s.Times > 0)
            return s.Sound.Use != Sound::EUse::AsGeneral;
        if (from == ESection::Scheduled && s.Kind != Schedule::EKind::NotSet) return true;
        if (from == ESection::ScheduleChains && aNode.Stage.Set) return true;
        if (to == ESection::Chains && MessageOf(aNode).RandomLine) return true;
        return to != ESection::Library && (!aNode.Hotkey.Empty() || aNode.CooldownSec > 0 || aNode.Favourite ||
                                           s_Tree.IsPinned(aNode.Id) || HasScreenButton(aNode.Id));
    }

    // What it loses, one sentence each, for the pop-up and the Move to window (only when
    // LosesOnMove).
    std::vector<std::string> MoveLossLines(const Node& aNode, const Node& aDest)
    {
        std::vector<std::string> out;
        const ESection from = SectionOf(aNode), to = SectionOf(aDest);
        const bool allLines = to == ESection::Chains && MessageOf(aNode).RandomLine;
        const char* const allLinesText = T("It no longer sends one line at random: in a chain, all its lines are sent.");
        if (from == ESection::Scheduled && to == ESection::ScheduleChains)
        {
            const Schedule::Setting& s = aNode.Schedule;
            if (s.Kind == Schedule::EKind::Every)
            {
                const int times = s.Times > 0 ? s.Times : ScheduleChain::kDefaultTimes;
                out.push_back(Fmt(T("Its schedule becomes a stage's timer: %s."),
                                  ScheduleChain::StageWords({true, s.EveryMin, times, nullptr}).c_str()));
                if (s.Hours) out.push_back(T("Its hours and days are removed: a stage follows the one before it."));
            }
            else out.push_back(Fmt(T("Its schedule is removed: %s."), Schedule::Title(s, s_12Hours).c_str()));
            if (s.Sound.Use != Sound::EUse::AsGeneral)
                out.push_back(T("Its own sound is removed: a schedule chain has one sound for all its stages."));
            return out;
        }
        if (from == ESection::Scheduled)
        {
            out.push_back(Fmt(T("Its schedule is removed: %s."), Schedule::Title(aNode.Schedule, s_12Hours).c_str()));
            if (allLines) out.push_back(allLinesText);
            out.push_back(T("Moving it back to Scheduled later starts a new schedule."));
            return out;
        }
        if (from == ESection::ScheduleChains)
        {
            if (aNode.Stage.Set) out.push_back(Fmt(T("Its timer is removed: %s."), ScheduleChain::StageWords(aNode.Stage).c_str()));
            if (allLines) out.push_back(allLinesText);
            return out;
        }
        if (!aNode.Hotkey.Empty())
            out.push_back(Fmt(to == ESection::Scheduled
                                  ? T("Its hotkey, %s, is removed: scheduled macros have no hotkeys.")
                              : to == ESection::ScheduleChains
                                  ? T("Its hotkey, %s, is removed: the stages of a schedule chain have no hotkeys.")
                                  : T("Its hotkey, %s, is removed: macros in a chain have no hotkeys, so they're never sent out of order."),
                              Hotkey::Display(aNode.Hotkey).c_str()));
        if (aNode.CooldownSec > 0) out.push_back(Fmt(T("Its cooldown of %d s is removed."), aNode.CooldownSec));
        if (aNode.Favourite || s_Tree.IsPinned(aNode.Id)) out.push_back(T("It's no longer a favourite."));
        if (HasScreenButton(aNode.Id)) out.push_back(T("Its on-screen button is hidden."));
        if (allLines) out.push_back(allLinesText);
        out.push_back(to == ESection::Scheduled ? T("Moving it out of Scheduled later doesn't bring these back.")
                                                : T("Moving it out of the chain later doesn't bring these back."));
        return out;
    }

    // --- Export -----------------------------------------------------------------------------------
    // Writes to <addon>\exports\ (never overwriting a file) or copies to the clipboard. Doesn't
    // change the tree, so it's safe from the tree's context menu.

    std::string TrashNotExportedText(); // with the trash bin below

    // " Items in the trash bin ... aren't exported." when the bin holds anything.
    std::string WithTrashNote(const std::string& aText)
    {
        const std::string note = TrashNotExportedText();
        return note.empty() ? aText : aText + " " + note;
    }

    // The export's text. False (logged) if it couldn't be made: an exception must never leave
    // the render callback.
    bool MakeExportText(const std::vector<const Node*>& aNodes, bool aAsText, std::string& aText, std::string& aError)
    {
        aError = T("The export couldn't be written. Check the Nexus log.");
        // As text, a newer version's channel would become the current channel.
        if (aAsText && MacroTree::HasUnknownChannel(*aNodes.front()))
        {
            aError = T("A line's channel is from a newer version of the addon, which a .txt file can't hold. Export it as .json.");
            return false;
        }
        try
        {
            aText = aAsText ? Exchange::ExportText(*aNodes.front()) : Exchange::ExportJsonText(aNodes, s_Tree.Format());
            return true;
        }
        catch (const std::exception& e)
        {
            LogF(LOGL_WARNING, "Could not make the export: %s", e.what());
            return false;
        }
    }

    // A random macro saved as text: the text keeps only its lines (" It sends one line at random...").
    const char* RandomTextWarning()
    {
        return T("This macro sends one line at random, which a .txt file doesn't keep: the lines come back as a "
                 "macro that sends every line. Save it as a .json file to keep it.");
    }

    std::string RandomTextNote(const std::vector<const Node*>& aNodes, bool aAsText)
    {
        if (!aAsText || aNodes.empty() || !aNodes.front() || !MessageOf(*aNodes.front()).RandomLine) return {};
        return std::string(" ") + RandomTextWarning();
    }

    void ExportToFile(const std::vector<const Node*>& aNodes, const std::string& aName, bool aAsText)
    {
        const std::filesystem::path dir = Storage::ExportsDir();
        if (dir.empty() || aNodes.empty() || !aNodes.front())
        {
            ShowError(Fmt(T("Exported \"%s\""), aName.c_str()), T("The exports folder isn't available."));
            return;
        }
        std::string text, error;
        const bool made = MakeExportText(aNodes, aAsText, text, error);
        if (!made)
        {
            ShowError(Fmt(T("Exported \"%s\" as a %s file"), aName.c_str(), aAsText ? ".txt" : ".json"), error);
            return;
        }
        const std::filesystem::path file = Storage::FreeFile(dir, Exchange::FileNameFor(aName, aAsText ? ".txt" : ".json"));
        if (Storage::WriteText(file, text))
            SetInfo(WithTrashNote(Fmt(T("Exported to %s."), ("<GW2>\\addons\\GW2_Chat_Messages\\exports\\" + PathText::Utf8(file.filename())).c_str()))
                        + RandomTextNote(aNodes, aAsText), true);
        else ShowError(Fmt(T("Exported \"%s\" as a %s file"), aName.c_str(), aAsText ? ".txt" : ".json"),
                       T("The export couldn't be written. Check the Nexus log."));
    }

    void ExportToClipboard(const std::vector<const Node*>& aNodes, bool aAsText)
    {
        if (aNodes.empty() || !aNodes.front()) return;
        std::string text, error;
        if (!MakeExportText(aNodes, aAsText, text, error))
        {
            ShowError(Fmt(T("Exported \"%s\""), aNodes.front()->Name.c_str()), error);
            return;
        }
        ImGui::SetClipboardText(text.c_str());
        SetInfo(aAsText ? std::string(T("Copied the macro's lines to the clipboard.")) + RandomTextNote(aNodes, aAsText)
                        : WithTrashNote(T("Copied to the clipboard. Paste it into the Import window to import it.")));
    }

    // Whether it (or anything inside a folder or chain) has a note, which a share code leaves out.
    bool AnyNote(const Node& aNode)
    {
        if (!aNode.Note.empty()) return true;
        for (const auto& c : aNode.Children)
            if (AnyNote(*c)) return true;
        return false;
    }

    // "Copy share code" (docs/design.md, "Share codes"): one line of text for Discord.
    void CopyShareCode(const Node& aNode)
    {
        const std::string action = Fmt(T("Copied a share code for \"%s\""), aNode.Name.c_str());
        std::string code;
        try { code = Exchange::ShareCodeText(aNode, s_Tree.Format()); }
        catch (const std::exception& e) // an exception must never leave the render callback
        {
            LogF(LOGL_WARNING, "Could not make the share code: %s", e.what());
            ShowError(action, T("The share code couldn't be made. Check the Nexus log."));
            return;
        }
        if (code.empty())
        {
            ShowError(action, T("It's too big for a share code. Send it as a file instead: right-click it > Export > Save as a .json file."));
            return;
        }
        ImGui::SetClipboardText(code.c_str());
        std::string text = code.size() > ShareCode::kDiscordLimit
            ? Fmt(T("Copied a share code for \"%s\", but at %zu characters it's too long for one Discord message (%zu). "
                    "Send a file instead: right-click it > Export > Save as a .json file."),
                  aNode.Name.c_str(), code.size(), ShareCode::kDiscordLimit)
            : Fmt(T("Copied a share code for \"%s\" (%zu characters). Your friend copies it and clicks Paste from clipboard "
                    "in the Import window."), aNode.Name.c_str(), code.size());
        if (AnyNote(aNode)) text += std::string(" ") + T("Notes aren't in it.");
        SetInfo(text);
        s_StatusUntil = ImGui::GetTime() + 2.0 * kStatusShowSec; // two or three sentences to read
    }

    // Nothing in the library, Chains, Scheduled or Schedule Chains (the trash bin aside).
    bool LibraryEmpty()
    {
        return s_Tree.Root().Children.empty() && s_Tree.Chains().Children.empty() && s_Tree.Scheduled().Children.empty() &&
               s_Tree.ScheduleChains().Children.empty();
    }

    // Export all: the library's top level, every chain, scheduled macro and schedule chain (their
    // sections' nodes stand for all of theirs).
    std::vector<const Node*> TopLevelNodes()
    {
        std::vector<const Node*> nodes;
        for (const auto& c : s_Tree.Root().Children) nodes.push_back(c.get());
        if (!s_Tree.Chains().Children.empty()) nodes.push_back(&s_Tree.Chains());
        if (!s_Tree.Scheduled().Children.empty()) nodes.push_back(&s_Tree.Scheduled());
        if (!s_Tree.ScheduleChains().Children.empty()) nodes.push_back(&s_Tree.ScheduleChains());
        return nodes;
    }

    // The Import window (defined further down).
    bool     s_ShowImport   = false;
    bool     s_ImportFocus  = false; // bring it forward once: a pack was fetched

    // --- "Move to..." (docs/design.md, "Move to...") ---
    // A window with the library's folders: pick one and the item goes to the end of it. The list
    // is cached (s_TreeGen, the item, the search text), so a big library isn't walked every frame.
    bool        s_ShowMoveTo   = false;
    // What the window does: Move to... (a folder; for a chain's macro also a chain), Move to
    // chain... or Copy to chain... (a chain: docs/design.md, "Chained macros"), Move to Scheduled...
    // or Copy to Scheduled... (its top or a folder in it: "Scheduled macros"), Move to schedule chain...
    // or Copy to schedule chain... ("Schedule chains").
    enum class EMoveTo : uint8_t { Move, ToChain, CopyToChain, ToScheduled, CopyToScheduled, ToSeries, CopyToSeries };
    EMoveTo     s_MoveToMode   = EMoveTo::Move;
    uint64_t    s_MoveToId     = 0;     // the folder or macro being moved
    uint64_t    s_MoveToPick   = 0;     // the folder picked (0: the top level)
    bool        s_MoveToPicked = false; // something is picked
    std::string s_MoveToQuery;          // the window's search box
    struct MoveToRow
    {
        uint64_t    Id    = 0; // 0: the top level
        int         Level = 0; // indent: the top level 0, its folders 1...
        std::string Label;     // the folder's name, or its whole path while searching
        ImVec4      Colour{};  // the folder's name colour (FolderColourVec); the top level's text colour
        bool        Ok    = false;
        std::string Why;       // why it can't go there
    };
    struct MoveToCache
    {
        bool        Valid = false;
        uint64_t    Gen   = 0;
        uint64_t    Id    = 0;
        EMoveTo     Mode  = EMoveTo::Move;
        std::string Query;
        double      At    = 0.0;
        std::vector<MoveToRow> Rows;
    };
    MoveToCache s_MoveToCache;

    float s_MoveToLeastH = 0.0f; // the height its window needs for this item, for the default font
    void OpenMoveTo(const MacroTree::Node& aNode, EMoveTo aMode = EMoveTo::Move)
    {
        s_MoveToLeastH = 0.0f; // another item's
        s_ShowMoveTo   = true;
        s_MoveToMode   = aMode;
        s_MoveToId     = aNode.Id;
        // The top of Scheduled is picked to start with: most have no folders there.
        s_MoveToPicked = aMode == EMoveTo::ToScheduled || aMode == EMoveTo::CopyToScheduled;
        s_MoveToPick   = s_MoveToPicked ? kScheduledNodeId : 0;
        s_MoveToQuery.clear();
        s_MoveToCache.Valid = false;
        ImGui::SetWindowFocus("###chatmsg_moveto"); // in front, if it was already open for another item
    }
    uint64_t s_ImportTarget = 0; // folder to import into (0 = top level)

    // The Export window (defined further down): the folders and macros ticked to export.
    bool            s_ShowExport = false;
    Exchange::Pick  s_ExportPick;
    std::string     s_ExportName;
    std::string     s_ExportDone; // the last "Exported to ..." line, shown in the window

    // Opens the Export window with aTick (a folder or macro, or nothing) ticked.
    void OpenExport(const Node* aTick)
    {
        s_ExportPick = {};
        if (aTick && aTick->Parent) Exchange::SetPicked(s_ExportPick, *aTick, true);
        s_ExportName = "Chat Messages selection";
        s_ExportDone.clear();
        s_ShowExport = true;
    }

    // Window sizes that follow the text size (UiFont).
    UiFont::WindowFit s_MainFit;
    UiFont::WindowFit s_ImportFit;
    UiFont::WindowFit s_MoveToFit;
    UiFont::WindowFit s_ExportFit;
    UiFont::WindowFit s_SettingsFit;
    // Our own Settings window (docs/design.md, "Settings window"): the gear in the library's
    // toolbar, "Settings" in the Quick Access right-click menu, or its keybind.
    bool s_ShowSettings = false;
    bool s_SettingsFocus = false; // bring it to the front on the next frame (it was just opened)

    void OpenSettingsWindow(bool aOpen)
    {
        if (aOpen && !s_ShowSettings) s_SettingsFocus = true;
        s_ShowSettings = aOpen;
    }

    // Gives the text box drawn next (aLabel, in this window) the keyboard while aTries is above 0. A
    // pop-up's first frame is only measured: its box is cut off, and ImGui 1.80 drops the request
    // (UpdateTabFocus). So it's asked again until the box has the keyboard, but only for a few
    // frames, so it's never taken back from the player later.
    constexpr int kFocusTries = 5;
    void FocusNextBox(const char* aLabel, int& aTries)
    {
        if (aTries <= 0) return;
        if (GImGui->ActiveId == ImGui::GetID(aLabel)) { aTries = 0; return; }
        --aTries;
        ImGui::SetKeyboardFocusHere(); // it has it in the next frame
    }

    // What a new last stage is called at first: its number, "Stage 3", or the next one that isn't taken
    // (a stage before it was deleted or moved away).
    std::string StageName(const Node& aSeries)
    {
        const auto taken = [&aSeries](const std::string& aName)
        {
            return std::any_of(aSeries.Children.begin(), aSeries.Children.end(),
                               [&](const auto& c) { return Search::Fold(c->Name) == Search::Fold(aName); });
        };
        size_t n = aSeries.Children.size() + 1;
        while (taken(Fmt(T("Stage %zu"), n)) && n <= 2 * ScheduleChain::kMaxStages) n++; // at most kMaxStages names are taken
        return Fmt(T("Stage %zu"), n);
    }

    void OpenNamePopup(ENameMode aMode, uint64_t aTargetId)
    {
        s_NameMode     = aMode;
        s_NameTargetId = aTargetId;
        s_NameFocus    = kFocusTries;
        const Node* target = NodeOrRoot(aTargetId);
        const bool  stage  = aMode == ENameMode::NewMacro && target && target->IsSeries();
        const std::string stageName = stage ? StageName(*target) : std::string();
        const char* initial = stage ? stageName.c_str()
                            : aMode == ENameMode::Rename && target ? target->Name.c_str()
                            : aMode == ENameMode::NewFolder        ? T("New folder")
                            : aMode == ENameMode::NewChain         ? T("New chain")
                            : aMode == ENameMode::NewSeries        ? T("New schedule chain")
                                                                   : T("New macro");
        std::snprintf(s_NameBuf, sizeof(s_NameBuf), "%s", initial);
        // A folder's game modes can be ticked here too (its maps are in its details).
        s_NameModes = aMode == ENameMode::Rename && target && target->IsFolder() && target->GameModes != GM_None
                          ? target->GameModes : static_cast<uint8_t>(GM_All);
        ImGui::OpenPopup(kNamePopup);
    }

    // Opens aNode and every folder it's in, so what's in it shows. Schedule Chains is drawn in Scheduled.
    void OpenDownTo(Node* aNode)
    {
        for (Node* f = aNode; f; f = f->Parent)
        {
            f->Expanded = true;
            if (f == &s_Tree.ScheduleChains()) s_Tree.Scheduled().Expanded = true;
        }
    }

    void SetAllExpanded(Node& aNode, bool aOpen)
    {
        for (auto& c : aNode.Children)
            if (c->IsFolder()) { c->Expanded = aOpen; SetAllExpanded(*c, aOpen); }
    }

    // --- Tree ---------------------------------------------------------------------------------

    // Drop zones on a row: folders take the middle half as "into", macros split top/bottom.
    EDrop DropZone(const Node& aNode)
    {
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();
        const float  t   = (ImGui::GetMousePos().y - min.y) / (max.y - min.y > 0 ? max.y - min.y : 1.0f);
        if (aNode.IsFolder())
        {
            if (t < 0.25f) return EDrop::Before;
            if (t > 0.75f && !aNode.Expanded) return EDrop::After;
            return EDrop::Into;
        }
        return t < 0.5f ? EDrop::Before : EDrop::After;
    }

    void DrawDropIndicator(EDrop aDrop)
    {
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();
        if (aDrop == EDrop::Into) DrawDropInto(min, max);
        else
        {
            const float half = ImGui::GetStyle().ItemSpacing.y * 0.5f; // between the rows
            DrawDropLine(min.x, max.x, aDrop == EDrop::Before ? min.y - half : max.y + half);
        }
    }

    void HandleDropTarget(Node& aNode, bool aIntoOnly = false)
    {
        // The whole row, from the grab handle column to its right edge: a drag down the handles
        // is let go over the column (or the indent before a deeper row's name), not the name.
        // (In-game A2: dropping there moved nothing.) The row is still the last item, so the
        // zone and the marker below go by its own rect.
        if (!ImGui::GetDragDropPayload()) return;
        const ImRect row(ImVec2(s_TreeGripX, ImGui::GetItemRectMin().y), ImGui::GetItemRectMax());
        if (!ImGui::BeginDragDropTargetCustom(row, ImGui::GetItemID())) return;
        const ImGuiPayload* peek = ImGui::GetDragDropPayload();
        if (peek && peek->IsDataType(kDragPayload) && peek->DataSize == sizeof(uint64_t))
        {
            uint64_t draggedId;
            std::memcpy(&draggedId, peek->Data, sizeof(draggedId));
            Node* dragged = s_Tree.Find(draggedId);
            EDrop drop = aIntoOnly ? EDrop::Into : DropZone(aNode);
            // Sorted A-Z: a row's place is its name's, so only "into" a folder or a chain counts.
            if (drop != EDrop::Into && aNode.Parent && SortedHere(*aNode.Parent))
            {
                if (aNode.IsFolder()) drop = EDrop::Into;
                else
                {
                    if (dragged != &aNode)
                        s_DragErrorNext = std::string(T("Drop it onto a folder: the library is sorted A-Z.")) + "\n" + SortedHint();
                    ImGui::EndDragDropTarget();
                    return;
                }
            }
            Result can = dragged ? s_Tree.CanMove(*dragged, aNode, drop) : Result::Fail("");
            if (can.Ok && dragged != &aNode)
            {
                const ImGuiDragDropFlags flags = ImGuiDragDropFlags_AcceptBeforeDelivery | ImGuiDragDropFlags_AcceptNoDrawDefaultRect;
                if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload(kDragPayload, flags))
                {
                    DrawDropIndicator(drop);
                    const std::string name = aNode.Parent ? aNode.Name : FolderName(aNode); // the Chains or Scheduled node
                    s_DragHintNext = Fmt(drop == EDrop::Into ? T("Into %s") : drop == EDrop::Before ? T("Above %s") : T("Below %s"),
                                         name.c_str());
                    if (p->IsDelivery())
                    {
                        s_Pending.Type   = EAction::Move;
                        s_Pending.Id     = draggedId;
                        s_Pending.Target = aNode.Id;
                        s_Pending.Drop   = drop;
                    }
                }
            }
            else if (dragged != &aNode)
            {
                s_DragErrorNext = can.Error;
            }
        }
        ImGui::EndDragDropTarget();
    }

    // Whether its box can be opened: a scheduled macro's once it has a schedule, a schedule chain's once
    // it can be run (ScheduleChain::Check, kept until the library changes: the quick menu asks every frame).
    bool CanOpenBox(const Node& aItem)
    {
        if (!aItem.IsSeries()) return aItem.Schedule.IsSet();
        static std::unordered_map<uint64_t, bool> known;
        static uint64_t gen = ~0ull;
        if (gen != s_TreeGen)
        {
            known.clear();
            gen = s_TreeGen;
        }
        const auto hit = known.find(aItem.Id);
        if (hit != known.end()) return hit->second;
        const bool can = ScheduleChain::Check(MacroTree::PlanOf(aItem)) == ScheduleChain::EProblem::None;
        known.emplace(aItem.Id, can);
        return can;
    }

    // What Open box does, or why it can't.
    const char* OpenBoxHint(const Node& aItem)
    {
        if (!CanOpenBox(aItem))
            return aItem.IsSeries() ? T("Its box can't be opened yet: the schedule chain's page in the library says why.")
                                    : T("It has no schedule yet: pick one in its Schedule section first.");
        if (s_Boxes.Find(aItem.Id)) return T("Its box is open: this points it out on the screen. Nothing is sent.");
        return T("Puts its box on the screen, which turns its schedule on. Nothing is sent:\n"
                 "the box waits for your click on Start or Send.");
    }

    // A stage's place in its schedule chain, from 0.
    size_t StageIndex(const Node& aSeries, const Node& aStage)
    {
        size_t at = 0;
        while (at + 1 < aSeries.Children.size() && aSeries.Children[at].get() != &aStage) at++;
        return at;
    }

    bool SeriesFull(const Node& aSeries) { return aSeries.Children.size() >= ScheduleChain::kMaxStages; }
    std::string SeriesFullText()
    {
        return Fmt(T("A schedule chain can have at most %d stages."), static_cast<int>(ScheduleChain::kMaxStages));
    }

    void DrawContextMenu(Node& aNode)
    {
        if (!ImGui::BeginPopupContextItem("##ctx")) return;
        s_SelectedId = aNode.Id;
        const ESection section = SectionOf(aNode);
        const bool inChains    = section == ESection::Chains;
        const bool scheduled   = section == ESection::Scheduled;
        const bool inSeries    = section == ESection::ScheduleChains;
        const bool stage       = inSeries && aNode.IsMacro();
        if (aNode.IsFolder())
        {
            const bool canNest = Tree::FolderLevel(aNode) < kMaxFolderDepth;
            if (aNode.IsPlainFolder() && ImGui::MenuItem(T("New folder inside"), nullptr, false, canNest))
                AskNewName(ENameMode::NewFolder, aNode.Id);
            if (inChains && !aNode.IsChain())
            {
                if (ImGui::MenuItem(T("New chain inside"), nullptr, false, canNest)) AskNewName(ENameMode::NewChain, aNode.Id);
            }
            else if (aNode.IsSeries())
            {
                const bool full = SeriesFull(aNode);
                if (ImGui::MenuItem(T("Open box"), nullptr, false, CanOpenBox(aNode))) OpenBox(aNode, T("Clicked Open box"));
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s", OpenBoxHint(aNode));
                if (ImGui::MenuItem(T("Add a stage"), nullptr, false, !full)) AskNewName(ENameMode::NewMacro, aNode.Id);
                if (full && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s", SeriesFullText().c_str());
            }
            else if (inSeries)
            {
                if (ImGui::MenuItem(T("New schedule chain inside"), nullptr, false, canNest)) AskNewName(ENameMode::NewSeries, aNode.Id);
            }
            else if (ImGui::MenuItem(T("New macro inside")))
                s_Pending = {EAction::OpenName, 0, aNode.Id, EDrop::Into, 0, ENameMode::NewMacro};
        }
        else
        {
            if (ImGui::MenuItem(T("Send now"), nullptr, false, !Sender::IsBusy())) SendMacro(aNode); // doesn't change the tree
            if (const Node* chain = inChains ? ChainOf(aNode) : nullptr)
            {
                // Moves the chain's step here; nothing is sent (docs/design.md, "Chained macros").
                const bool current = ChainCurrent(*chain) == &aNode;
                if (ImGui::MenuItem(T("Make this the current step"), nullptr, current, !current)) MakeCurrentStep(aNode);
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                    ImGui::SetTooltip("%s", current ? T("It's the chain's current step: its on-screen button and the quick menu send it.")
                                                    : T("The chain's on-screen button and the quick menu send this macro next.\n"
                                                        "Nothing is sent now."));
            }
            const bool full = stage && SeriesFull(*aNode.Parent);
            if (ImGui::MenuItem(T("Duplicate"), nullptr, false, !full)) s_Pending = {EAction::Duplicate, aNode.Id};
            if (full && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s", SeriesFullText().c_str());
            else if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", stage     ? T("Makes a copy right below it, with the same timer, lines, filters and note.\n"
                                                      "The copy isn't linked to a file.")
                                      : scheduled ? T("Makes a copy right below it, with the same schedule, lines, filters and note.\n"
                                                      "The copy isn't linked to a file.")
                                                  : T("Makes a copy right below it, with the same lines, filters and note.\n"
                                                      "The copy has no hotkey, isn't a favourite and isn't linked to a file."));
        }
        // Chains, their macros and scheduled macros are never favourites (docs/design.md, "Chained
        // macros", "Scheduled macros").
        if (section == ESection::Library)
        {
            if (ImGui::MenuItem(T("Favourite"), nullptr, aNode.Favourite)) s_Pending = {EAction::Favourite, aNode.Id};
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(T("Favourites are listed at the top of the quick menu, on every map."));
        }
        DrawScreenButtonItem(aNode);
        ImGui::Separator();
        if (ImGui::MenuItem(T("Rename")))
            s_Pending = {EAction::OpenName, 0, aNode.Id, EDrop::Into, 0, ENameMode::Rename};
        // Off while searching: the neighbours it would move past may be hidden. First (last) in a
        // folder, it moves out of it, just above (below) the folder; first (last) at the top
        // level, there's nowhere to go.
        {
            const auto& sib   = aNode.Parent->Children;
            // A chain's macro (or a stage) never steps out of its chain (Tree::Step): its ends are like the top level's.
            const bool  top   = aNode.Parent->Parent == nullptr || !aNode.Parent->IsPlainFolder();
            const bool  first = sib.front().get() == &aNode;
            const bool  last  = sib.back().get() == &aNode;
            const bool  sorted = SortedHere(*aNode.Parent); // greyed: its place is its name's
            if (ImGui::MenuItem(T("Move up"), nullptr, false, !sorted && !s_Search.Active && !(top && first)))
                s_Pending = {EAction::Shift, aNode.Id, 0, EDrop::Into, -1};
            if (sorted && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s", SortedHint());
            else if (first && !top && ImGui::IsItemHovered()) ImGui::SetTooltip(T("It's first in its folder: it moves out of it, just above the folder."));
            if (ImGui::MenuItem(T("Move down"), nullptr, false, !sorted && !s_Search.Active && !(top && last)))
                s_Pending = {EAction::Shift, aNode.Id, 0, EDrop::Into, +1};
            if (sorted && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s", SortedHint());
            else if (last && !top && ImGui::IsItemHovered()) ImGui::SetTooltip(T("It's last in its folder: it moves out of it, just below the folder."));
        }
        if (ImGui::MenuItem(T("Move to..."))) OpenMoveTo(aNode); // opens a window; the tree is untouched
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(T("Pick a folder (or the top level) from a list to move it there."));
        // Chained macros (docs/design.md, "Chained macros"): a macro into a chain, a copy of it, or a
        // whole folder's macros copied as a new chain. Each opens a window or queues an action.
        const bool anyChain = ChainCount() > 0;
        if (aNode.IsMacro() && !inChains)
        {
            if (ImGui::MenuItem(T("Move to chain..."), nullptr, false, anyChain)) OpenMoveTo(aNode, EMoveTo::ToChain);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                ImGui::SetTooltip("%s", anyChain && scheduled
                                                 ? T("Moves it to the end of a chain. Its schedule is removed: a chain's macros have none.")
                                        : anyChain && stage ? T("Moves it to the end of a chain. Its timer is removed: a chain's macros have none.")
                                        : anyChain ? T("Moves it to the end of a chain. Its hotkey and cooldown are removed: a chain's macros have none.")
                                                 : T("There are no chains yet: right-click Chains, at the bottom of the tree, to make one."));
        }
        if (aNode.IsMacro())
        {
            if (ImGui::MenuItem(T("Copy to chain..."), nullptr, false, anyChain)) OpenMoveTo(aNode, EMoveTo::CopyToChain);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                ImGui::SetTooltip("%s", anyChain ? T("Puts a copy at the end of a chain (without a hotkey or cooldown). This macro stays where it is.")
                                                 : T("There are no chains yet: right-click Chains, at the bottom of the tree, to make one."));
        }
        // Scheduled macros (docs/design.md, "Scheduled macros"): a macro, or a copy of it, into Scheduled.
        if (aNode.IsMacro())
        {
            if (!scheduled)
            {
                if (ImGui::MenuItem(T("Move to Scheduled..."))) OpenMoveTo(aNode, EMoveTo::ToScheduled);
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s", T("Moves it to Scheduled, where it gets times to send it at (every 15 minutes to start with).\n"
                                              "Its hotkey and cooldown are removed: scheduled macros have none."));
            }
            if (ImGui::MenuItem(T("Copy to Scheduled..."))) OpenMoveTo(aNode, EMoveTo::CopyToScheduled);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", scheduled ? T("Puts a copy, with its schedule, at the top of Scheduled or in a folder there.")
                                                  : T("Puts a copy in Scheduled, where it gets times to send it at (every 15 minutes to start with).\n"
                                                      "This macro stays where it is."));
        }
        // Schedule chains (docs/design.md, "Schedule chains"): a macro, or a copy of it, as the last stage of one.
        if (aNode.IsMacro())
        {
            const bool  anySeries = SeriesCount() > 0;
            const char* none      = T("There are no schedule chains yet: right-click Schedule Chains, in Scheduled, to make one.");
            if (!stage)
            {
                if (ImGui::MenuItem(T("Move to schedule chain..."), nullptr, false, anySeries)) OpenMoveTo(aNode, EMoveTo::ToSeries);
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                    ImGui::SetTooltip("%s", !anySeries ? none
                                            : scheduled && aNode.Schedule.Kind == Schedule::EKind::Every
                                                ? T("Makes it the last stage of a schedule chain. Its minutes and count become the stage's.")
                                            : scheduled ? T("Makes it the last stage of a schedule chain, with a timer to send it by. Its schedule is removed.")
                                                        : T("Makes it the last stage of a schedule chain, with a timer to send it by.\n"
                                                            "Its hotkey and cooldown are removed: stages have none."));
            }
            if (ImGui::MenuItem(T("Copy to schedule chain..."), nullptr, false, anySeries)) OpenMoveTo(aNode, EMoveTo::CopyToSeries);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                ImGui::SetTooltip("%s", anySeries ? T("Puts a copy at the end of a schedule chain, as its last stage. This macro stays where it is.") : none);
        }
        if (aNode.IsFolder() && section == ESection::Library)
        {
            if (ImGui::MenuItem(T("Make a chain from this folder"))) s_Pending = {EAction::MakeChain, aNode.Id};
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", T("Makes a new chain under Chains with a copy of every macro in this folder (and its folders), in order.\n"
                                          "The folder isn't changed. The copies have no hotkeys or cooldowns, and always send all their lines."));
        }
        if (ImGui::BeginMenu(T("Export")))
        {
            const std::vector<const Node*> one{&aNode};
            const bool random = aNode.IsMacro() && MessageOf(aNode).RandomLine;
            if (ImGui::MenuItem(T("Copy share code"))) CopyShareCode(aNode);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", T("Copies it as one line of text to paste into Discord. Whoever gets it copies the line and clicks\n"
                                          "Paste from clipboard in the Import window. Hotkeys and notes aren't in it.\n"
                                          "It's too long for the game's chat, and a big folder or chain for a Discord message: use a file then."));
            if (section != ESection::ScheduleChains) // the library doesn't take those yet
            {
                if (ImGui::MenuItem(T("Share to the pack library..."))) OpenPackShareWindow(aNode); // the tree is untouched
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s", T("For everyone who plays with Chat Messages: opens a window where you say what it's for,\n"
                                              "then the pack library's form on GitHub. Nothing is shared until you submit that form."));
            }
            if (ImGui::MenuItem(T("Save as a .json file"))) ExportToFile(one, aNode.Name, false);
            if (aNode.IsMacro() && ImGui::MenuItem(T("Save as a .txt file"))) ExportToFile(one, aNode.Name, true);
            if (random && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", RandomTextWarning());
            if (ImGui::MenuItem(T("Copy to the clipboard"))) ExportToClipboard(one, false);
            if (aNode.IsMacro() && ImGui::MenuItem(T("Copy the lines as text"))) ExportToClipboard(one, true);
            if (random && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", RandomTextWarning());
            ImGui::Separator();
            if (ImGui::MenuItem(T("Choose more to export..."))) OpenExport(&aNode); // opens a window; the tree is untouched
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(T("Opens the Export window with this ticked, to add other folders and macros to the same file."));
            const std::string note = TrashNotExportedText();
            if (!note.empty())
            {
                ImGui::Separator();
                ImGui::TextColored(kWarnColor, "%s", note.c_str());
            }
            ImGui::EndMenu();
        }
        if (aNode.IsFolder() && section == ESection::Library && ImGui::MenuItem(T("Import into this folder..."))) OpenImport(aNode.Id);
        if (aNode.IsFolder() && aNode.Pack)
        {
            if (ImGui::MenuItem(T("Check for updates"))) OpenPacks(aNode.Pack->Id, true);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", T("This folder is from the macro pack library. Loads the library's list again and shows the pack\n"
                                          "in the Get packs window, where you can update it. Nothing changes by itself."));
        }
        if (aNode.IsPlainFolder()) // a chain's order is the order it's sent in
        {
            if (s_ManualSort && ImGui::MenuItem(T("Sort contents A-Z"))) s_Pending = {EAction::Sort, aNode.Id}; // sorted already otherwise
            if (ImGui::MenuItem(T("Expand all inside"))) s_Pending = {EAction::ExpandAll, aNode.Id, 0, EDrop::Into, 0, ENameMode::NewFolder, true};
            if (ImGui::MenuItem(T("Collapse all inside"))) s_Pending = {EAction::ExpandAll, aNode.Id, 0, EDrop::Into, 0, ENameMode::NewFolder, false};
        }
        ImGui::Separator();
        if (ImGui::MenuItem(s_TrashOn ? T("Delete (to trash bin)") : T("Delete..."))) s_Pending = {EAction::OpenDelete, aNode.Id};
        ImGui::EndPopup();
    }

    // While searching: marks where the search text is in a matching node's name, or, for a
    // macro found by its lines or hotkey, says so after the name.
    std::string SearchSuffix(const Node& aNode)
    {
        if (!s_Search.Active || !s_Search.Matches.count(aNode.Id)) return {};
        size_t at = 0, len = 0;
        if (Search::FindRange(aNode.Name, s_SearchBuf, at, len)) return {};
        if (!aNode.Hotkey.Empty() && Search::FindRange(Hotkey::Display(aNode.Hotkey), s_SearchBuf, at, len))
            return std::string("  ") + T("(found in its hotkey)");
        bool inLines = false;
        for (const Line& l : MessageOf(aNode).Lines)
            if (Search::FindRange(l.Message, s_SearchBuf, at, len) || Search::FindRange(l.WhisperTo, s_SearchBuf, at, len))
            {
                inLines = true;
                break;
            }
        if (!inLines && Search::FindRange(aNode.Note, s_SearchBuf, at, len))
            return std::string("  ") + T("(found in its note)");
        return std::string("  ") + T("(found in its lines)");
    }

    void HighlightSearch(const Node& aNode, const RowLabel& aLabel)
    {
        if (!aLabel.Highlight || !ImGui::IsItemVisible()) return;
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();
        const char* name = aNode.Name.c_str();
        const size_t at  = std::min(aLabel.At, aNode.Name.size());
        const size_t end = std::min(aLabel.At + aLabel.Len, aNode.Name.size());
        const char* text = aLabel.Text.c_str(); // the name comes after a stage's number
        const float x0 = min.x + ImGui::GetTreeNodeToLabelSpacing() + ImGui::CalcTextSize(text, text + std::min(aLabel.NameAt + at, aLabel.Text.size())).x;
        const float x1 = x0 + ImGui::CalcTextSize(name + at, name + end).x;
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(x0, min.y), ImVec2(x1, max.y), kSearchHighlight, 2.0f);
    }

    void MacroPreviewTooltip(const Node& aMacro, bool aInactive); // the quick menu's preview, below

    // Starts dragging a tree item from the last item drawn (its row or its grab handle). The
    // tooltip names it and says what the drop will do, or why it can't go there.
    void DragSourceFor(const Node& aNode)
    {
        if (!ImGui::BeginDragDropSource()) return;
        ImGui::SetDragDropPayload(kDragPayload, &aNode.Id, sizeof(aNode.Id));
        UiFont::PushTooltipWrap();
        ImGui::Text("%s %s", aNode.IsChain() ? T("Chain:") : aNode.IsSeries() ? T("Schedule chain:") : aNode.IsFolder() ? T("Folder:") : T("Macro:"), aNode.Name.c_str());
        if (!s_DragError.empty()) ImGui::TextColored(kErrorColor, "%s", s_DragError.c_str());
        else if (!s_DragHint.empty()) ImGui::TextDisabled("%s", s_DragHint.c_str());
        ImGui::PopTextWrapPos();
        ImGui::EndDragDropSource();
    }

    // The row's text: its name, the hotkey (macros), what the search found, the folder's own
    // filter and the favourite mark.
    const RowLabel& LabelOf(const Node& aNode)
    {
        const auto hit = s_RowLabels.find(aNode.Id);
        if (hit != s_RowLabels.end()) return hit->second;
        RowLabel l;
        std::string suffix = SearchSuffix(aNode);
        suffix += FolderTag(aNode); // "[WvW, 2 maps]": the folder's own filter
        if (aNode.Favourite) suffix += "  *"; // a favourite (the quick menu's top)
        if (aNode.IsMacro())
            if (const Node* chain = ChainOf(aNode); chain && ChainCurrent(*chain) == &aNode)
                suffix += std::string("  ") + T("(current step)"); // the chain's main button sends this one
        const Node* series = SeriesOf(aNode); // of a stage
        if (aNode.IsChain()) l.Text = aNode.Name + "  " + Fmt(T("(chain, %zu)"), aNode.Children.size()) + suffix;
        else if (aNode.IsSeries())
            l.Text = aNode.Name + "  " + (aNode.Children.size() == 1 ? std::string(T("(1 stage)")) : Fmt(T("(%zu stages)"), aNode.Children.size())) + suffix;
        else if (series)
        {
            const std::string number = std::to_string(StageIndex(*series, aNode) + 1) + "  ";
            l.NameAt = number.size();
            l.Text   = number + aNode.Name + suffix;
        }
        else if (aNode.IsFolder() || aNode.Hotkey.Empty()) l.Text = aNode.Name + suffix;
        else if (Hotkey::NeedsModifier(aNode.Hotkey))
            l.Text = Fmt(T("%s  [%s: off, needs Ctrl/Alt/Shift]%s"), aNode.Name.c_str(), Hotkey::Display(aNode.Hotkey).c_str(), suffix.c_str());
        else l.Text = aNode.Name + "  [" + Hotkey::Display(aNode.Hotkey) + "]" + suffix;
        if (s_Search.Active && s_Search.Matches.count(aNode.Id))
            l.Highlight = Search::FindRange(aNode.Name, s_SearchBuf, l.At, l.Len);
        // "random (5)": shown with the channel tags off too, since it changes what a send does.
        const Node& message = MessageOf(aNode);
        const std::string random = aNode.IsMacro() && message.RandomLine ? RandomTag(aNode) : std::string();
        if (s_ChannelTags && aNode.IsMacro() && !message.Lines.empty())
            l.Tag = "[" + (random.empty() ? std::string() : random + ", ") + SendLog::ChannelSummary(message.Lines, true) + "]";
        else if (!random.empty()) l.Tag = "[" + random + "]";
        // A scheduled macro's row ends with its schedule: "7:30 pm to 10:00 pm, every 15 min".
        if (aNode.IsMacro() && InScheduled(aNode)) l.Tag += (l.Tag.empty() ? "" : "  ") + Schedule::Title(aNode.Schedule, s_12Hours, true);
        // A stage's with its timer, "every 10 min, 6 times", a schedule chain's with its start time.
        if (series) l.Tag += (l.Tag.empty() ? "" : "  ") + ScheduleChain::StageWords(aNode.Stage, true) +
                             (aNode.SameMessage ? std::string("  ") + T("(same message)") : std::string());
        if (aNode.IsSeries()) l.Tag = ScheduleChain::StartWords(aNode.Start, s_12Hours);
        return s_RowLabels.emplace(aNode.Id, std::move(l)).first->second;
    }

    // A row scrolled out of the tree's view only reserves its height (and, for an open folder,
    // still walks its children, which may be in view), so a big library costs little per frame.
    // s_TreeRowH is a drawn row's height, measured; 0 until one is drawn.
    float s_TreeRowH   = 0.0f;
    float s_TreeWidest = 0.0f; // the widest drawn row, from the handle column, for the sideways scrollbar
    float s_TreeWidestFont = 0.0f;
    uint64_t s_TreeWidestGen = ~0ull;

    char     s_TreeWidestSearch[sizeof(s_SearchBuf)] = {}; // the search the widest row was measured with
    bool     s_TreeWidestActive  = false;
    size_t   s_TreeWidestMatches = 0;

    bool RowOutOfView(const Node& aNode)
    {
        if (s_TreeRowH <= 0.0f) return false;
        // The row being dragged is always drawn: its drag source draws the drag's tooltip.
        if (const ImGuiPayload* p = ImGui::GetDragDropPayload())
            if (p->IsDataType(kDragPayload) && p->DataSize == sizeof(uint64_t))
            {
                uint64_t id = 0;
                std::memcpy(&id, p->Data, sizeof(id));
                if (id == aNode.Id) return false;
            }
        const ImGuiWindow* w = ImGui::GetCurrentWindow();
        const float y = ImGui::GetCursorScreenPos().y;
        return y + s_TreeRowH < w->ClipRect.Min.y || y > w->ClipRect.Max.y;
    }

    // In grey after the name of the row just drawn: its tag (the channels, a schedule) and, for a blocked
    // macro, why it's dimmed. Drawn, not items, so the row stays the last item for the click, drag and
    // menu below. Only these rows measure text, and the label's width is kept with it (RowLabel).
    void DrawRowTag(const Node& aNode, bool aBlocked)
    {
        RowLabel& l = s_RowLabels[aNode.Id];
        if (!aBlocked && l.Tag.empty()) return;
        if (l.TextFont != ImGui::GetFontSize())
        {
            l.TextW    = ImGui::CalcTextSize(l.Text.c_str()).x;
            l.TagW     = l.Tag.empty() ? 0.0f : ImGui::CalcTextSize(l.Tag.c_str()).x;
            l.TextFont = ImGui::GetFontSize();
        }
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();
        float x = min.x + ImGui::GetTreeNodeToLabelSpacing() + l.TextW + ImGui::GetStyle().ItemSpacing.x;
        const ImU32 grey = ImGui::GetColorU32(ImGuiCol_TextDisabled);
        const float y = (min.y + max.y - ImGui::GetFontSize()) * 0.5f;
        if (!l.Tag.empty())
        {
            ImGui::GetWindowDrawList()->AddText(ImVec2(x, y), grey, l.Tag.c_str());
            x += l.TagW + ImGui::GetStyle().ItemSpacing.x;
        }
        if (aBlocked)
        {
            const char* note = T("(advanced option)");
            ImGui::GetWindowDrawList()->AddText(ImVec2(x, y), grey, note);
            x += ImGui::CalcTextSize(note).x;
        }
        ImGuiWindow* tree = ImGui::GetCurrentWindow(); // the sideways scrollbar reaches it
        tree->DC.CursorMaxPos.x = std::max(tree->DC.CursorMaxPos.x, x);
    }

    void DrawNode(Node& aNode)
    {
        if (!s_Search.Shows(aNode.Id)) return;
        ImGui::PushID(static_cast<int>(aNode.Id ^ (aNode.Id >> 32)));
        ImGui::PushID(static_cast<int>(aNode.Id & 0xFFFFFFFF));

        if (RowOutOfView(aNode))
        {
            // The same ID stack and indent as a drawn row, so rows in view keep their IDs.
            ImGui::Dummy(ImVec2(1.0f, s_TreeRowH - ImGui::GetStyle().ItemSpacing.y));
            const bool open = aNode.IsFolder() && !aNode.Children.empty() && (s_Search.ForcedOpen(aNode.Id) || aNode.Expanded);
            if (open)
            {
                ImGui::TreePush("##node");
                for (auto& child : aNode.Children) DrawNode(*child);
                ImGui::TreePop();
            }
            ImGui::PopID();
            ImGui::PopID();
            return;
        }
        const float rowTop = ImGui::GetCursorScreenPos().y;

        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanAvailWidth;
        if (aNode.Id == s_SelectedId) flags |= ImGuiTreeNodeFlags_Selected;
        const RowLabel& label = LabelOf(aNode);

        // The grab handle, in its own column at the tree's left edge (always in view, whatever the
        // depth). Dragging the row itself works too; both start the same drag.
        {
            const ImVec2 rowPos = ImGui::GetCursorScreenPos();
            ImGui::SetCursorScreenPos(ImVec2(s_TreeGripX, rowPos.y));
            const bool canDrag = !s_Search.Active;
            const bool sorted  = canDrag && aNode.Parent && SortedHere(*aNode.Parent); // its place is its name's
            if (GripHandle("##grip", ImGui::GetTextLineHeight(), canDrag && !sorted)) s_SelectedId = aNode.Id;
            if (ImGui::IsItemHovered() && !ImGui::GetDragDropPayload())
            {
                if (sorted) ImGui::SetTooltip("%s\n%s", T("Drag the row onto a folder to move it there."), SortedHint());
                else if (canDrag) ImGui::SetTooltip("%s", T("Drag to move it"));
                else ImGui::SetTooltip("%s", Search::Trim(s_SearchBuf).empty()
                                                 ? T("Untick \"Only active...\" above the tree to drag and drop.")
                                                 : T("Clear the search to drag and drop."));
            }
            if (canDrag && !sorted) DragSourceFor(aNode);
            ImGui::SameLine();
            ImGui::SetCursorScreenPos(rowPos);
        }

        bool open = false;
        if (aNode.IsFolder())
        {
            flags |= ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick;
            if (aNode.Children.empty()) flags |= ImGuiTreeNodeFlags_Leaf;
            // A folder with a match inside is held open while searching; its own open state isn't
            // changed, so clearing the search brings the tree back as it was.
            const bool forced = s_Search.ForcedOpen(aNode.Id);
            ImGui::SetNextItemOpen(forced || aNode.Expanded, ImGuiCond_Always);
            ImVec4 folderColor = FolderColourVec(aNode);
            if (!IsActiveHere(aNode, WhereAmI())) folderColor.w *= 0.45f; // its filter (or a folder above) is off here: dimmed
            ImGui::PushStyleColor(ImGuiCol_Text, folderColor);
            open = ImGui::TreeNodeEx("##node", flags, "%s", label.Text.c_str());
            ImGui::PopStyleColor();
            DrawRowTag(aNode, false);
            if (!forced && open != aNode.Expanded && !aNode.Children.empty())
            {
                aNode.Expanded = open;
                MarkDirty();
            }
        }
        else
        {
            flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen | ImGuiTreeNodeFlags_Bullet;
            // Macros take their first line's channel colour, like in bhm-chat-macros.
            ImVec4 color = ChannelColorVec(FirstChannel(aNode));
            // Filtered out here, or uses an advanced option that's off: dimmed.
            if (!IsActiveHere(aNode, WhereAmI()) || IsBlocked(aNode)) color.w *= 0.45f;
            ImGui::PushStyleColor(ImGuiCol_Text, color);
            ImGui::TreeNodeEx("##node", flags, "%s", label.Text.c_str());
            ImGui::PopStyleColor();
            DrawRowTag(aNode, IsBlocked(aNode));
        }
        s_TreeRowH = ImGui::GetCursorScreenPos().y - rowTop; // the row's step, for rows out of view
        HighlightSearch(aNode, label);

        if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) s_SelectedId = aNode.Id;

        // A macro's lines on hover (after a short wait), so its channels aren't shown by colour
        // alone. Only the hovered row builds it; not while dragging.
        if (aNode.IsMacro() && !ImGui::GetDragDropPayload() && !ImGui::IsMouseDragging(ImGuiMouseButton_Left) &&
            ImGui::IsItemHovered() && GImGui->HoveredIdTimer > 0.4f)
        {
            if (IsBlocked(aNode))
                ImGui::SetTooltip("%s", T("Linked to a text file, an advanced option that's off:\n"
                                        "turn on \"Advanced options\" on the addon's options page to send it."));
            else MacroPreviewTooltip(aNode, false); // the tree's dimming already shows it isn't active here
        }

        // While searching the tree isn't complete, so nothing can be dragged or dropped.
        if (!s_Search.Active) DragSourceFor(aNode);
        if (!s_Search.Active) HandleDropTarget(aNode);
        DrawContextMenu(aNode);

        if (aNode.IsFolder() && open)
        {
            for (auto& child : aNode.Children) DrawNode(*child);
            ImGui::TreePop();
        }
        ImGui::PopID();
        ImGui::PopID();
    }

    // --- Trash bin -------------------------------------------------------------------------------
    // Shown under the tree while it's turned on, or while it still holds items. Drawing it never
    // changes the tree: restore and delete go through s_Pending.

    std::string TrashItemLabel(const TrashItem& aItem)
    {
        if (!aItem.Item->IsFolder())
            return aItem.From == ESection::Chains      ? aItem.Item->Name + "  " + T("(from a chain)")
                 : aItem.From == ESection::Scheduled ? aItem.Item->Name + "  " + T("(scheduled)")
                 : aItem.From == ESection::ScheduleChains ? aItem.Item->Name + "  " + T("(from a schedule chain)")
                                                     : aItem.Item->Name;
        const size_t inside = Tree::CountDescendants(*aItem.Item);
        if (aItem.Item->IsChain()) return aItem.Item->Name + " (" + Fmt(T("chain, %zu inside"), inside) + ")";
        if (aItem.Item->IsSeries()) return aItem.Item->Name + " (" + Fmt(T("schedule chain, %zu inside"), inside) + ")";
        return aItem.Item->Name + " (" + (inside ? Fmt(T("folder, %zu inside"), inside) : std::string(T("folder"))) + ")";
    }

    // Folders and macros in the bin, counting what's inside deleted folders.
    void TrashCounts(size_t& aFolders, size_t& aMacros)
    {
        aFolders = aMacros = 0;
        for (const TrashItem& t : s_Tree.Trash())
        {
            if (t.Item->IsFolder()) aFolders++;
            else aMacros++;
            Tree::CountDescendants(*t.Item, &aFolders, &aMacros);
        }
    }

    // Added to export messages and menus while the bin holds anything.
    std::string TrashNotExportedText()
    {
        if (s_Tree.Trash().empty()) return {};
        size_t f = 0, m = 0;
        TrashCounts(f, m);
        return Fmt(T("Items in the trash bin (%zu/%zu) aren't exported."), f, m);
    }

    void DrawTrashBin()
    {
        const auto& trash = s_Tree.Trash();
        if (!s_TrashOn && trash.empty()) return;
        ImGui::Spacing();
        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick;
        if (trash.empty()) flags |= ImGuiTreeNodeFlags_Leaf;
        ImGui::SetNextItemOpen(s_TrashOpen && !trash.empty(), ImGuiCond_Always);
        ImGui::PushStyleColor(ImGuiCol_Text, kTrashColor);
        size_t binFolders = 0, binMacros = 0;
        TrashCounts(binFolders, binMacros);
        const bool open = ImGui::TreeNodeEx("##trashbin", flags, T("Trash bin (%zu/%zu)"), binFolders, binMacros);
        ImGui::PopStyleColor();
        if (!trash.empty()) s_TrashOpen = open;
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip(T("%zu folder(s) / %zu macro(s) in the bin, counting everything inside deleted folders.\n"
                              "Right-click an item to restore it, or right-click the bin to empty it."), binFolders, binMacros);
        // Like the rows (HandleDropTarget): from the grab handle column, so a drag down the handles lands.
        if (s_TrashOn && ImGui::GetDragDropPayload() &&
            ImGui::BeginDragDropTargetCustom(ImRect(ImVec2(s_TreeGripX, ImGui::GetItemRectMin().y), ImGui::GetItemRectMax()),
                                             ImGui::GetItemID()))
        {
            if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload(kDragPayload, ImGuiDragDropFlags_AcceptBeforeDelivery |
                                                                                   ImGuiDragDropFlags_AcceptNoDrawDefaultRect))
                if (p->DataSize == sizeof(uint64_t))
                {
                    DrawDropInto(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
                    s_DragHintNext = T("Into the trash bin");
                    if (p->IsDelivery())
                    {
                        uint64_t id;
                        std::memcpy(&id, p->Data, sizeof(id));
                        s_Pending = {EAction::Trash, id};
                    }
                }
            ImGui::EndDragDropTarget();
        }
        if (ImGui::BeginPopupContextItem("##trashctx"))
        {
            if (ImGui::MenuItem(T("Empty trash bin..."), nullptr, false, !trash.empty())) s_Pending = {EAction::OpenEmpty};
            ImGui::EndPopup();
        }
        if (!open) return;

        const bool showSel = !s_Tree.Find(s_SelectedId);
        for (const TrashItem& t : trash)
        {
            const uint64_t id = t.Item->Id;
            ImGui::PushID(static_cast<int>(id ^ (id >> 32)));
            ImGui::PushID(static_cast<int>(id & 0xFFFFFFFF));
            ImGuiTreeNodeFlags f = ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_Leaf |
                                   ImGuiTreeNodeFlags_NoTreePushOnOpen | ImGuiTreeNodeFlags_Bullet;
            if (showSel && id == s_TrashSelId) f |= ImGuiTreeNodeFlags_Selected;
            ImGui::PushStyleColor(ImGuiCol_Text, kTrashColor);
            ImGui::TreeNodeEx("##trashitem", f, "%s", TrashItemLabel(t).c_str());
            ImGui::PopStyleColor();
            if (ImGui::IsItemClicked()) { s_TrashSelId = id; s_SelectedId = 0; }
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip(T("Deleted %s from %s"), DeletedText(t).c_str(), Tree::FromPathText(t).c_str());
            if (ImGui::BeginPopupContextItem("##trashitemctx"))
            {
                s_TrashSelId = id;
                s_SelectedId = 0;
                if (ImGui::MenuItem(T("Restore"))) s_Pending = {EAction::OpenRestore, id};
                if (ImGui::MenuItem(T("Delete permanently..."))) s_Pending = {EAction::OpenPurge, id};
                ImGui::EndPopup();
            }
            ImGui::PopID();
            ImGui::PopID();
        }
        ImGui::TreePop();
    }

    // Moves a tree item to the bin, or opens the old "can't be undone" pop-up when the bin is off.
    void DeleteItem(Node& aNode)
    {
        if (!s_TrashOn)
        {
            s_DeleteId = aNode.Id;
            ImGui::OpenPopup(kDeletePopup);
            return;
        }
        if (Node* sel = s_Tree.Find(s_SelectedId))
            if (sel == &aNode || Tree::IsAncestorOf(aNode, *sel)) s_SelectedId = 0;
        const std::string name = aNode.Name;
        const uint64_t id = aNode.Id;
        if (s_Tree.MoveToTrash(aNode, MacroTree::UtcStamp(std::time(nullptr))).Ok)
        {
            if (s_SelectedId == 0) s_TrashSelId = id;
            MarkDirty();
            SetInfo(Fmt(T("Moved \"%s\" to the trash bin. Right-click it there to restore it."), name.c_str()));
        }
    }

    void RestoreItem(uint64_t aId, ERestoreTo aTo)
    {
        const int idx = s_Tree.TrashIndexOf(aId);
        if (idx < 0) return;
        const std::string name = s_Tree.Trash()[static_cast<size_t>(idx)].Item->Name;
        Result r = s_Tree.Restore(static_cast<size_t>(idx), aTo);
        if (!r.Ok)
        {
            const std::string action = aTo == ERestoreTo::TopLevel ? Fmt(T("Restored \"%s\" from the trash bin to the top level"), name.c_str())
                                     : aTo == ERestoreTo::RecreateFolders ? Fmt(T("Restored \"%s\" from the trash bin (recreating its folders)"), name.c_str())
                                                                          : Fmt(T("Restored \"%s\" from the trash bin"), name.c_str());
            ShowError(action, r.Error);
            return;
        }
        s_SelectedId = r.Target ? r.Target->Id : 0;
        s_TrashSelId = 0;
        if (r.Target) OpenDownTo(r.Target->Parent);
        MarkDirty();
        SetInfo(r.Note.empty() ? Fmt(T("Restored \"%s\" to %s."), name.c_str(), (r.Target ? PathOf(*r.Target) : std::string(T("the library"))).c_str()) : r.Note);
    }

    void DrawTrashDetails(const TrashItem& aItem)
    {
        const Node& n = *aItem.Item;
        ImGui::TextDisabled("%s", n.IsChain() ? T("Chain in the trash bin")
                                  : n.IsSeries() ? T("Schedule chain in the trash bin")
                                  : n.IsFolder() ? T("Folder in the trash bin")
                                  : aItem.From == ESection::Chains    ? T("Macro from a chain, in the trash bin")
                                  : aItem.From == ESection::Scheduled ? T("Scheduled macro in the trash bin")
                                  : aItem.From == ESection::ScheduleChains ? T("Stage of a schedule chain, in the trash bin")
                                                                      : T("Macro in the trash bin"));
        ImGui::TextWrapped("%s", n.Name.c_str());
        ImGui::TextDisabled(T("Deleted %s from %s"), DeletedText(aItem).c_str(), Tree::FromPathText(aItem).c_str());
        const int idx = s_Tree.TrashIndexOf(n.Id);
        if (idx >= 0 && !s_Tree.OriginalFolderExists(static_cast<size_t>(idx)))
            ImGui::TextColored(kWarnColor, "%s", aItem.From == ESection::Chains && !n.IsFolder()
                                                     ? T("That chain no longer exists. Restoring asks where to put it.")
                                               : aItem.From == ESection::ScheduleChains && !n.IsFolder()
                                                     ? T("That schedule chain no longer exists. Restoring asks where to put it.")
                                                     : T("That folder no longer exists. Restoring asks where to put it."));
        UiFont::Row row;
        if (ImGui::SmallButton(T("Restore"))) s_Pending = {EAction::OpenRestore, n.Id};
        row.Next(UiFont::ButtonWidth(T("Delete permanently...")));
        if (ImGui::SmallButton(T("Delete permanently..."))) s_Pending = {EAction::OpenPurge, n.Id};
        ImGui::Separator();
        ImGui::TextWrapped(T("Items in the trash bin can't be sent, edited or used by a hotkey. Restore it first."));
        ImGui::Spacing();
        if (n.IsFolder())
        {
            size_t folders = 0, macros = 0;
            Tree::CountDescendants(n, &folders, &macros);
            ImGui::Text(T("Contains %zu folder(s) and %zu macro(s)"), folders, macros);
        }
        else
        {
            if (n.Lines.empty()) ImGui::TextDisabled(T("No lines."));
            for (const Line& l : n.Lines) DrawLinePreview(l);
            if (aItem.From == ESection::Scheduled) ImGui::TextDisabled(T("Schedule: %s"), Schedule::Title(n.Schedule, s_12Hours).c_str());
            if (aItem.From == ESection::ScheduleChains) ImGui::TextDisabled(T("Timer: %s"), ScheduleChain::StageWords(n.Stage).c_str());
            if (!n.Hotkey.Empty()) ImGui::TextDisabled(T("Hotkey (not active in the bin): %s"), Hotkey::Display(n.Hotkey).c_str());
        }
    }

    void DrawRestorePopup()
    {
        ImGui::SetNextWindowSize(ImVec2(Px(420.0f), 0.0f), ImGuiCond_Always);
        if (!ImGui::BeginPopupModal(T(kRestorePopup), nullptr, ImGuiWindowFlags_NoResize)) return;
        const int idx = s_Tree.TrashIndexOf(s_RestoreId);
        if (idx < 0)
        {
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            return;
        }
        const TrashItem& t = s_Tree.Trash()[static_cast<size_t>(idx)];
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextWrapped(T("\"%s\" came from \"%s\", which no longer exists."), t.Item->Name.c_str(), Tree::FromPathText(t).c_str());
        ImGui::TextWrapped(T("Where should it go?"));
        ImGui::Spacing();
        // Restoring happens after the pop-up closes, so an error can be shown in the error window.
        UiFont::Row row;
        // From the Chains tree: a chain's macro goes back into its chain (made again by name), or
        // out to the library's top level; a chain or a folder of chains to the top of Chains. From
        // the Scheduled tree: to the top of Scheduled.
        const bool chainMacro = t.From == ESection::Chains && !t.Item->IsFolder();
        // From the Schedule Chains tree: as from Chains.
        const bool stage = t.From == ESection::ScheduleChains && !t.Item->IsFolder();
        const char* recreate = chainMacro ? T("Recreate the chain") : stage ? T("Recreate the schedule chain") : T("Recreate the folders");
        const char* toTop = chainMacro || stage ? T("Put it at the library's top level")
                          : t.From == ESection::ScheduleChains ? T("Put it at the top of Schedule Chains")
                          : t.From == ESection::Chains    ? T("Put it at the top of Chains")
                          : t.From == ESection::Scheduled ? T("Put it at the top of Scheduled") : T("Put it at the top level");
        if (ImGui::Button(recreate))
        {
            s_Pending = {EAction::RestoreNow, s_RestoreId, 0, EDrop::Into, static_cast<int>(ERestoreTo::RecreateFolders)};
            ImGui::CloseCurrentPopup();
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", chainMacro ? T("Makes the chain again (by name, with the folders it was in) and puts the macro back inside.")
                                    : stage    ? T("Makes the schedule chain again (by name, without its start time) and puts the stage back inside.")
                                               : T("Makes the missing folders again (by name) and puts it back inside."));
        row.Next(UiFont::ButtonWidth(toTop));
        if (ImGui::Button(toTop))
        {
            s_Pending = {EAction::RestoreNow, s_RestoreId, 0, EDrop::Into, static_cast<int>(ERestoreTo::TopLevel)};
            ImGui::CloseCurrentPopup();
        }
        row.Next(UiFont::ButtonWidth(T("Cancel")));
        if (ImGui::Button(T("Cancel"))) ImGui::CloseCurrentPopup();
        ImGui::PopTextWrapPos();
        ImGui::EndPopup();
    }

    void DrawPurgePopup()
    {
        ImGui::SetNextWindowSize(ImVec2(Px(400.0f), 0.0f), ImGuiCond_Always);
        if (!ImGui::BeginPopupModal(T(kPurgePopup), nullptr, ImGuiWindowFlags_NoResize)) return;
        const int idx = s_PurgeAll ? -1 : s_Tree.TrashIndexOf(s_PurgeId);
        if ((s_PurgeAll && s_Tree.Trash().empty()) || (!s_PurgeAll && idx < 0))
        {
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            return;
        }
        ImGui::PushTextWrapPos(0.0f);
        if (s_PurgeAll)
            ImGui::TextWrapped(T("Empty the trash bin? Its %zu item(s) are deleted for good."), s_Tree.Trash().size());
        else
        {
            const TrashItem& t = s_Tree.Trash()[static_cast<size_t>(idx)];
            ImGui::TextWrapped(T("Delete \"%s\" permanently?"), t.Item->Name.c_str());
            if (t.Item->IsFolder() && !t.Item->Children.empty())
                ImGui::TextColored(kWarnColor, T("Everything inside it is deleted too: %zu item(s)."), Tree::CountDescendants(*t.Item));
        }
        ImGui::TextDisabled(T("This can't be undone."));
        if (ImGui::Button(s_PurgeAll ? T("Empty") : T("Delete"), Px(100.0f, 0.0f)))
        {
            if (s_PurgeAll) s_Tree.EmptyTrash();
            else s_Tree.DeleteFromTrash(static_cast<size_t>(idx));
            if (s_Tree.TrashIndexOf(s_TrashSelId) < 0) s_TrashSelId = 0;
            MarkDirty();
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button(T("Cancel"), Px(100.0f, 0.0f))) ImGui::CloseCurrentPopup();
        ImGui::PopTextWrapPos();
        ImGui::EndPopup();
    }

    // --- Chains node (docs/design.md, "Chained macros") ------------------------------------------
    // Drawn like a folder below the library's own, above Scheduled, always (its right-click menu makes the first
    // chain). It isn't a library folder: it can't be renamed, moved or deleted, and its open
    // state isn't saved. Drawing it never changes the tree.

    void CountChains(const Node& aFolder, size_t& aCount)
    {
        for (const auto& c : aFolder.Children)
            if (c->IsChain()) aCount++;
            else if (c->IsFolder()) CountChains(*c, aCount);
    }

    // How many chains there are.
    size_t ChainCount()
    {
        static TreeValue<size_t> count;
        return count.Get([] {
            size_t n = 0;
            CountChains(s_Tree.Chains(), n);
            return n;
        });
    }

    // What the Chains and the Scheduled node don't share: their names, colour and count.
    struct SectionNode
    {
        const char* Id     = nullptr; // ImGui IDs: the row's, the tree node's and the right-click menu's
        const char* NodeId = nullptr;
        const char* MenuId = nullptr;
        ImVec4      Colour;
        const char* Label  = nullptr; // with a %zu for Count
        size_t      Count  = 0;
        const char* Hint   = nullptr; // the tooltip
        const Node* Inner  = nullptr; // the section drawn inside this one, first (Schedule Chains in Scheduled)
        bool        Nested = false;   // this is such a section
    };

    // Draws aTop, the top of Chains, Scheduled or Schedule Chains, with what's in it. aMenu draws its
    // right-click menu's items, aInner the section inside it.
    template <typename F, typename G>
    void DrawSectionNode(Node& aTop, const SectionNode& aLook, F&& aMenu, G&& aInner)
    {
        const bool inner = aLook.Inner && s_Search.Shows(aLook.Inner->Id);
        if (s_Search.Active && !inner && !s_Search.Shows(aTop.Id)) return;
        const bool leaf = aTop.Children.empty() && !aLook.Inner;
        if (!aLook.Nested) ImGui::Spacing();
        ImGui::PushID(aLook.Id);
        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick;
        if (aTop.Id == s_SelectedId) flags |= ImGuiTreeNodeFlags_Selected;
        if (leaf) flags |= ImGuiTreeNodeFlags_Leaf;
        const bool forced = s_Search.ForcedOpen(aTop.Id) || (s_Search.Active && inner);
        ImGui::SetNextItemOpen(forced || (aTop.Expanded && !leaf), ImGuiCond_Always);
        ImGui::PushStyleColor(ImGuiCol_Text, aLook.Colour);
        const bool open = ImGui::TreeNodeEx(aLook.NodeId, flags, aLook.Label, aLook.Count);
        ImGui::PopStyleColor();
        if (!forced && !leaf) aTop.Expanded = open; // saved by KeepHeadings
        if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) { s_SelectedId = aTop.Id; s_TrashSelId = 0; }
        if (ImGui::IsItemHovered() && !ImGui::GetDragDropPayload()) ImGui::SetTooltip("%s", aLook.Hint);
        if (!s_Search.Active) HandleDropTarget(aTop, true);
        if (ImGui::BeginPopupContextItem(aLook.MenuId))
        {
            s_SelectedId = aTop.Id;
            s_TrashSelId = 0;
            aMenu();
            ImGui::EndPopup();
        }
        if (open)
        {
            aInner();
            for (auto& child : aTop.Children) DrawNode(*child);
            ImGui::TreePop();
        }
        ImGui::PopID();
    }

    // The section menus' items for everything in the section.
    void DrawSectionSortItems(const Node& aTop)
    {
        if (s_ManualSort && ImGui::MenuItem(T("Sort contents A-Z"))) s_Pending = {EAction::Sort, aTop.Id}; // sorted already otherwise
        if (ImGui::MenuItem(T("Expand all inside"))) AskExpandAll(aTop.Id, true);
        if (ImGui::MenuItem(T("Collapse all inside"))) AskExpandAll(aTop.Id, false);
    }

    void DrawChainsNode()
    {
        Node& chains = s_Tree.Chains();
        const SectionNode look{"##chains", "##chainsnode", "##chainsctx", kChainsColor, T("Chains (%zu)"), ChainCount(),
                               T("Chains: lists of macros sent one after another, in order.\n"
                                 "Right-click to make a chain; drag macros into a chain to add them.")};
        DrawSectionNode(chains, look, [&] {
            if (ImGui::MenuItem(T("New chain"))) AskNewName(ENameMode::NewChain, chains.Id);
            if (ImGui::MenuItem(T("New folder for chains"))) AskNewName(ENameMode::NewFolder, chains.Id);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("A folder under Chains, to keep chains together. It can hold chains and other folders."));
            if (ImGui::MenuItem(T("Get packs..."))) OpenPacks();
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Find ready-made macros and chains in the macro pack library.\n"
                                                                  "Opening it downloads the library's list."));
            ImGui::Separator();
            DrawSectionSortItems(chains);
        }, [] {});
    }

    // --- Scheduled node (docs/design.md, "Scheduled macros") ---------------------------------------
    // As the Chains node: drawn like a folder between Chains and the trash bin, always; it can't be
    // renamed, moved or deleted. KeepHeadings saves its open state.

    // How many scheduled macros there are, without the schedule chains.
    size_t ScheduledCount()
    {
        static TreeValue<size_t> count;
        return count.Get([] {
            size_t n = 0;
            Tree::CountDescendants(s_Tree.Scheduled(), nullptr, &n);
            return n;
        });
    }

    // --- Schedule Chains node (docs/design.md, "Schedule chains") ------------------------------------
    // The first thing in Scheduled, always: only schedule chains and folders of them go in it. As the
    // Chains node: it can't be renamed, moved, dragged or deleted.

    void CountSeries(const Node& aFolder, size_t& aCount)
    {
        for (const auto& c : aFolder.Children)
            if (c->IsSeries()) aCount++;
            else if (c->IsFolder()) CountSeries(*c, aCount);
    }

    // How many schedule chains there are.
    size_t SeriesCount()
    {
        static TreeValue<size_t> count;
        return count.Get([] {
            size_t n = 0;
            CountSeries(s_Tree.ScheduleChains(), n);
            return n;
        });
    }

    void DrawScheduleChainsNode()
    {
        Node& top = s_Tree.ScheduleChains();
        SectionNode look{"##schedulechains", "##schedulechainsnode", "##schedulechainsctx", kScheduledColor, T("Schedule Chains (%zu)"), SeriesCount(),
                         T("Schedule chains: one event made of stages, each with a message, a timer and a count.\n"
                           "Right-click to make one; drag macros into it to add stages.")};
        look.Nested = true;
        DrawSectionNode(top, look, [&] {
            if (ImGui::MenuItem(T("New schedule chain"))) AskNewName(ENameMode::NewSeries, top.Id);
            if (ImGui::MenuItem(T("New folder"))) AskNewName(ENameMode::NewFolder, top.Id);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("A folder under Schedule Chains. It can hold schedule chains and other folders."));
            ImGui::Separator();
            DrawSectionSortItems(top);
        }, [] {});
    }

    // "Cancel all" on the Scheduled node.
    void DrawCancelBoxesPopup()
    {
        ImGui::SetNextWindowSize(ImVec2(Px(400.0f), 0.0f), ImGuiCond_Always);
        if (!ImGui::BeginPopupModal(T(kCancelBoxesPopup), nullptr, ImGuiWindowFlags_NoResize)) return;
        if (s_Boxes.Empty()) // the last one closed by itself meanwhile
        {
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            return;
        }
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextWrapped(T("Close every box of your scheduled macros and schedule chains (%zu open)? That turns their "
                             "schedules off until you open their boxes again."), s_Boxes.Boxes().size());
        ImGui::TextDisabled(T("The macros, the chains and their schedules stay as they are. Nothing is sent."));
        UiFont::Row row;
        if (ImGui::Button(T("Cancel all")))
        {
            s_Boxes.CancelAll(BoxNow());
            ImGui::CloseCurrentPopup();
        }
        row.Next(UiFont::ButtonWidth(T("Keep them open")));
        if (ImGui::Button(T("Keep them open"))) ImGui::CloseCurrentPopup();
        ImGui::PopTextWrapPos();
        ImGui::EndPopup();
    }

    void DrawScheduledNode()
    {
        Node& top = s_Tree.Scheduled();
        SectionNode look{"##scheduled", "##schedulednode", "##scheduledctx", kScheduledColor, T("Scheduled (%zu)"), ScheduledCount() + SeriesCount(),
                         T("Scheduled: macros with times. A box on the screen reminds you; your click sends them.\n"
                           "Right-click to make one, or drag a macro here.")};
        look.Inner = &s_Tree.ScheduleChains();
        DrawSectionNode(top, look, [&] {
            if (ImGui::MenuItem(T("New scheduled macro"))) AskNewName(ENameMode::NewMacro, top.Id);
            if (ImGui::MenuItem(T("New folder"))) AskNewName(ENameMode::NewFolder, top.Id);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("A folder under Scheduled. It can hold scheduled macros and other folders."));
            ImGui::Separator();
            DrawSectionSortItems(top);
            ImGui::Separator();
            if (ImGui::MenuItem(T("Cancel all..."), nullptr, false, !s_Boxes.Empty())) s_Pending = {EAction::OpenCancelBoxes};
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                ImGui::SetTooltip("%s", s_Boxes.Empty() ? T("No box of a scheduled macro or a schedule chain is open.")
                                                        : T("Closes every open box, which turns their schedules off. It asks first."));
        }, DrawScheduleChainsNode);
    }

    void DrawTree()
    {
        // The grab handle column, then the rows indented past it.
        s_TreeGripX = ImGui::GetCursorScreenPos().x;
        const float gripIndent = GripWidth() + ImGui::GetStyle().ItemSpacing.x * 0.5f;
        ImGui::Indent(gripIndent);
        // Rows out of view aren't drawn, so the sideways scrollbar keeps the widest row seen
        // (forgotten when the library, the text size or the search changes).
        if (s_TreeWidestGen != s_TreeGen || s_TreeWidestFont != ImGui::GetFontSize() ||
            s_TreeWidestActive != s_Search.Active || s_TreeWidestMatches != s_Search.Matches.size() ||
            std::strcmp(s_TreeWidestSearch, s_SearchBuf) != 0)
        {
            s_TreeWidest        = 0.0f;
            s_TreeWidestGen     = s_TreeGen;
            s_TreeWidestFont    = ImGui::GetFontSize();
            s_TreeWidestActive  = s_Search.Active;
            s_TreeWidestMatches = s_Search.Matches.size();
            std::memcpy(s_TreeWidestSearch, s_SearchBuf, sizeof(s_SearchBuf));
            s_TreeRowH          = 0.0f; // measured again
        }
        for (auto& child : s_Tree.Root().Children) DrawNode(*child);
        {
            ImGuiWindow* tree = ImGui::GetCurrentWindow();
            s_TreeWidest = std::max(s_TreeWidest, tree->DC.CursorMaxPos.x - s_TreeGripX);
            tree->DC.CursorMaxPos.x = std::max(tree->DC.CursorMaxPos.x, s_TreeGripX + s_TreeWidest);
        }
        DrawChainsNode();
        DrawScheduledNode();
        if (!s_Search.Active) DrawTrashBin(); // the bin isn't searched: its items can't be used
        ImGui::Unindent(gripIndent);

        // The empty space below the tree: drop here to move to the end of the top level,
        // click here to clear the selection.
        ImVec2 avail = ImGui::GetContentRegionAvail();
        if (avail.y < Px(24.0f)) avail.y = Px(24.0f);
        ImGui::InvisibleButton("##tree_end", ImVec2(avail.x > 1.0f ? avail.x : 1.0f, avail.y));
        if (ImGui::IsItemClicked()) { s_SelectedId = 0; s_TrashSelId = 0; }
        // Right-click: the library-wide actions. New items go to the top level, whatever is selected.
        if (ImGui::BeginPopupContextItem("##tree_end_ctx"))
        {
            if (ImGui::MenuItem(T("New folder at the top level")))
                AskNewName(ENameMode::NewFolder, 0);
            if (ImGui::MenuItem(T("New macro at the top level")))
                AskNewName(ENameMode::NewMacro, 0);
            if (ImGui::MenuItem(T("New chain")))
                AskNewName(ENameMode::NewChain, kChainsNodeId);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("A new chain at the top of Chains, at the bottom of the tree."));
            if (ImGui::MenuItem(T("New scheduled macro")))
                AskNewName(ENameMode::NewMacro, kScheduledNodeId);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("A new macro with times at the top of Scheduled, at the bottom of the tree."));
            if (ImGui::MenuItem(T("New schedule chain")))
                AskNewName(ENameMode::NewSeries, kScheduleChainsNodeId);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("A new schedule chain at the top of Schedule Chains, in Scheduled."));
            ImGui::Separator();
            if (ImGui::MenuItem(T("Expand all")))   AskExpandAll(0, true);
            if (ImGui::MenuItem(T("Collapse all"))) AskExpandAll(0, false);
            if (s_ManualSort) // sorted already otherwise
            {
                if (ImGui::MenuItem(T("Sort A-Z"))) s_SortAsk = ESortAsk::SortAll; // asks first
                if (ImGui::IsItemHovered()) ImGui::SetTooltip(T("Sorts every folder: folders first, then macros, each A-Z."));
            }
            ImGui::EndPopup();
        }
        if (!s_Search.Active && ImGui::BeginDragDropTarget())
        {
            const ImGuiPayload* peek = ImGui::GetDragDropPayload();
            if (peek && peek->IsDataType(kDragPayload) && peek->DataSize == sizeof(uint64_t))
            {
                uint64_t draggedId;
                std::memcpy(&draggedId, peek->Data, sizeof(draggedId));
                Node* dragged = s_Tree.Find(draggedId);
                Result can = dragged ? s_Tree.CanMove(*dragged, s_Tree.Root(), EDrop::Into) : Result::Fail("");
                if (can.Ok)
                {
                    if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload(kDragPayload, ImGuiDragDropFlags_AcceptBeforeDelivery |
                                                                                           ImGuiDragDropFlags_AcceptNoDrawDefaultRect))
                    {
                        // The marker goes where it will land: under the last row of the tree.
                        const ImVec2 min = ImGui::GetItemRectMin();
                        DrawDropLine(min.x + gripIndent, ImGui::GetItemRectMax().x, min.y - ImGui::GetStyle().ItemSpacing.y * 0.5f);
                        s_DragHintNext = s_ManualSort ? T("At the end of the top level") : T("To the top level");
                        if (p->IsDelivery()) s_Pending = {EAction::Move, draggedId, 0, EDrop::Into};
                    }
                }
                else s_DragErrorNext = can.Error;
            }
            ImGui::EndDragDropTarget();
        }
        // This frame's targets speak in the tooltip from the next frame on.
        s_DragError = std::move(s_DragErrorNext);
        s_DragHint  = std::move(s_DragHintNext);
        s_DragErrorNext.clear();
        s_DragHintNext.clear();
    }

    // --- Pending actions and popups -----------------------------------------------------------

    void ApplyPending()
    {
        const Action a = s_Pending;
        s_Pending = {};
        switch (a.Type)
        {
        case EAction::None:
            break;
        case EAction::Move:
        {
            Node* node   = s_Tree.Find(a.Id);
            Node* target = NodeOrRoot(a.Target);
            if (!node || !target) break;
            // Between the library, a chain and Scheduled: when it takes something away (its hotkey,
            // favourite mark, schedule...), the pop-up says so first (docs/design.md, "Chained
            // macros", "Scheduled macros").
            Node* dest = a.Drop == EDrop::Into ? target : target->Parent;
            const bool crosses = dest && SectionOf(*dest) != SectionOf(*node);
            if (crosses && !a.Confirmed && LosesOnMove(*node, *dest) && s_Tree.CanMove(*node, *target, a.Drop).Ok)
            {
                s_SectionAsk = a;
                ImGui::OpenPopup(kSectionMovePopup);
                break;
            }
            // In a chain, Scheduled or a schedule chain a macro has no on-screen button and no hotkey.
            const bool hadButton = crosses && SectionOf(*dest) != ESection::Library && HasScreenButton(node->Id);
            if (crosses && s_CaptureFor == node->Id) CancelCapture();
            Result r = s_Tree.Move(*node, *target, a.Drop);
            if (r.Ok)
            {
                s_SelectedId = a.Id;
                if (hadButton) HideScreenButton(node->Id);
                if (a.Flag || crosses) // open the folders down to it, so it shows where it went
                    OpenDownTo(node->Parent);
                MarkDirty();
            }
            else if (a.Flag) ShowError(Fmt(T("Moved \"%s\" with Move to..."), node->Name.c_str()), r.Error);
            else ShowError(Fmt(T("Moved \"%s\" by dragging it"), node->Name.c_str()), r.Error);
            break;
        }
        case EAction::Shift: // Move up / Move down: past a neighbour, or out of the folder at its end
            if (Node* node = s_Tree.Find(a.Id))
            {
                const Result r = s_Tree.Step(*node, a.Delta);
                if (!r.Ok)
                    ShowError(Fmt(a.Delta < 0 ? T("Clicked Move up on \"%s\"") : T("Clicked Move down on \"%s\""), node->Name.c_str()),
                              r.Error);
                else if (r.Target)
                {
                    for (Node* f = node->Parent; f && f->Parent; f = f->Parent) f->Expanded = true;
                    MarkDirty();
                }
            }
            break;
        case EAction::Sort: // a folder's (or the Chains or Scheduled node's) "Sort contents A-Z"; the whole library is DrawSortAskWindow's
            if (Node* node = s_Tree.Find(a.Id))
                if (LibraryOrder::Sort(*node, false)) MarkDirty();
            break;
        case EAction::ExpandAll:
            if (Node* node = NodeOrRoot(a.Id))
            {
                if (a.Id != 0) node->Expanded = a.Flag;
                SetAllExpanded(*node, a.Flag);
                if (a.Id == 0) // the toolbar's and the empty space's Expand all: the other sections too
                    for (Node* top : {&s_Tree.Chains(), &s_Tree.Scheduled(), &s_Tree.ScheduleChains()})
                    {
                        top->Expanded = a.Flag;
                        SetAllExpanded(*top, a.Flag);
                    }
                MarkDirty();
            }
            break;
        case EAction::OpenName:
            OpenNamePopup(a.Name, a.Target);
            break;
        case EAction::OpenDelete:
        case EAction::Trash:
            if (Node* node = s_Tree.Find(a.Id))
            {
                if (a.Type == EAction::Trash && !s_TrashOn) break;
                DeleteItem(*node);
            }
            break;
        case EAction::OpenRestore:
        {
            const int idx = s_Tree.TrashIndexOf(a.Id);
            if (idx < 0) break;
            if (s_Tree.OriginalFolderExists(static_cast<size_t>(idx))) RestoreItem(a.Id, ERestoreTo::Original);
            else
            {
                s_RestoreId = a.Id;
                ImGui::OpenPopup(kRestorePopup);
            }
            break;
        }
        case EAction::RestoreNow:
            RestoreItem(a.Id, static_cast<ERestoreTo>(a.Delta));
            break;
        case EAction::OpenPurge:
        case EAction::OpenEmpty:
            s_PurgeAll = a.Type == EAction::OpenEmpty;
            s_PurgeId  = a.Id;
            ImGui::OpenPopup(kPurgePopup);
            break;
        case EAction::OpenCancelBoxes: ImGui::OpenPopup(kCancelBoxesPopup); break;
        case EAction::Favourite:
            if (Node* node = s_Tree.Find(a.Id))
                SetFavourite(*node, !node->Favourite, T("Clicked Favourite (right-click menu)"));
            break;
        case EAction::Duplicate:
            if (Node* node = s_Tree.Find(a.Id))
            {
                Result r = s_Tree.Duplicate(*node);
                if (r.Ok && r.Target) { s_SelectedId = r.Target->Id; MarkDirty(); }
                else ShowError(Fmt(T("Clicked Duplicate on \"%s\""), node->Name.c_str()), r.Error);
            }
            break;
        case EAction::MakeChain: // a copy of the folder's macros as a new chain; the folder is untouched
            if (Node* folder = s_Tree.Find(a.Id))
            {
                Result r = s_Tree.MakeChainFromFolder(*folder, nullptr);
                if (r.Ok && r.Target)
                {
                    s_SelectedId = r.Target->Id;
                    for (Node* f = r.Target; f; f = f->Parent) f->Expanded = true;
                    MarkDirty();
                    SetInfo(r.Note.empty() ? Fmt(T("Made the chain \"%s\" under Chains from a copy of the folder's macros. The folder is unchanged."),
                                                 r.Target->Name.c_str())
                                           : r.Note);
                }
                else ShowError(Fmt(T("Clicked Make a chain from this folder on \"%s\""), folder->Name.c_str()), r.Error);
            }
            break;
        case EAction::CopyToChain:
        {
            Node* node  = s_Tree.Find(a.Id);
            Node* chain = s_Tree.Find(a.Target);
            if (!node || !chain || !chain->IsChain()) break;
            Result r = s_Tree.CopyToChain(*node, *chain);
            if (r.Ok && r.Target)
            {
                s_SelectedId = r.Target->Id;
                for (Node* f = chain; f; f = f->Parent) f->Expanded = true;
                MarkDirty();
                SetInfo(r.Note.empty() ? Fmt(T("Copied \"%s\" to the end of the chain \"%s\"."), node->Name.c_str(), chain->Name.c_str())
                                       : r.Note);
            }
            else ShowError(Fmt(T("Copied \"%s\" with Copy to chain..."), node->Name.c_str()), r.Error);
            break;
        }
        case EAction::CopyToScheduled: // aTarget: the Scheduled node or a folder in it
        {
            Node* node   = s_Tree.Find(a.Id);
            Node* folder = s_Tree.Find(a.Target);
            if (!node || !folder) break;
            Result r = s_Tree.CopyToScheduled(*node, folder);
            if (r.Ok && r.Target)
            {
                s_SelectedId = r.Target->Id;
                MarkDirty();
                SetInfo(r.Note.empty() ? Fmt(T("Copied \"%s\" to Scheduled."), node->Name.c_str()) : r.Note);
            }
            else ShowError(Fmt(T("Copied \"%s\" with Copy to Scheduled..."), node->Name.c_str()), r.Error);
            break;
        }
        case EAction::CopyToSeries:
        {
            Node* node   = s_Tree.Find(a.Id);
            Node* series = s_Tree.Find(a.Target);
            if (!node || !series || !series->IsSeries()) break;
            Result r = s_Tree.CopyToSeries(*node, *series);
            if (r.Ok && r.Target)
            {
                s_SelectedId = r.Target->Id;
                OpenDownTo(series);
                MarkDirty();
                SetInfo(r.Note.empty() ? Fmt(T("Copied \"%s\" to the end of the schedule chain \"%s\"."), node->Name.c_str(), series->Name.c_str())
                                       : r.Note);
            }
            else ShowError(Fmt(T("Copied \"%s\" with Copy to schedule chain..."), node->Name.c_str()), r.Error);
            break;
        }
        }
    }

    // "Move it into the chain?", "Move it to Scheduled?", "Move it out of Scheduled?", and the same for a
    // schedule chain: a macro dragged (or moved) there loses its hotkey, cooldown, favourite mark and
    // on-screen button, or its schedule or timer. Move applies it; nothing comes back if it's moved back again.
    void DrawSectionMovePopup()
    {
        Node* node   = s_Tree.Find(s_SectionAsk.Id);
        Node* target = NodeOrRoot(s_SectionAsk.Target);
        Node* dest   = target ? (s_SectionAsk.Drop == EDrop::Into ? target : target->Parent) : nullptr;
        const ESection to = dest ? SectionOf(*dest) : ESection::Library;
        ImGui::SetNextWindowSize(ImVec2(Px(440.0f), 0.0f), ImGuiCond_Always);
        // The title follows the move; the id after "###" is the same for all.
        const bool fromSeries = node && InScheduleChains(*node);
        const char* title = to == ESection::Chains         ? T(kChainMoveTitle)
                          : to == ESection::Scheduled      ? T(kScheduledMoveTitle)
                          : to == ESection::ScheduleChains ? T(kSeriesMoveTitle)
                          : fromSeries                     ? T(kOutOfSeriesTitle) : T(kUnscheduleTitle);
        if (!ImGui::BeginPopupModal(title, nullptr, ImGuiWindowFlags_NoResize))
            return;
        if (!node || !dest || !LosesOnMove(*node, *dest)) // changed meanwhile: nothing left to ask
        {
            s_SectionAsk = {};
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            return;
        }
        ImGui::PushTextWrapPos(0.0f);
        if (to == ESection::Chains) ImGui::TextWrapped(T("Move \"%s\" into the chain \"%s\"?"), node->Name.c_str(), dest->Name.c_str());
        else if (to == ESection::Scheduled) ImGui::TextWrapped(T("Move \"%s\" to Scheduled?"), node->Name.c_str());
        else if (to == ESection::ScheduleChains)
            ImGui::TextWrapped(T("Move \"%s\" into the schedule chain \"%s\"?"), node->Name.c_str(), dest->Name.c_str());
        else if (fromSeries) ImGui::TextWrapped(T("Move \"%s\" out of the schedule chain, into the library?"), node->Name.c_str());
        else ImGui::TextWrapped(T("Move \"%s\" out of Scheduled, into the library?"), node->Name.c_str());
        for (const std::string& line : MoveLossLines(*node, *dest)) ImGui::TextColored(kWarnColor, "%s", line.c_str());
        if (to == ESection::Chains)
            ImGui::TextDisabled("%s", T("Copy to chain... in its right-click menu puts a copy in the chain instead, and keeps this one as it is."));
        else if (to == ESection::Scheduled)
            ImGui::TextDisabled("%s", T("Copy to Scheduled... in its right-click menu puts a copy there instead, and keeps this one as it is."));
        else if (to == ESection::ScheduleChains)
            ImGui::TextDisabled("%s", T("Copy to schedule chain... in its right-click menu adds a copy instead, and keeps this one as it is."));
        UiFont::Row row;
        if (ImGui::Button(T("Move")))
        {
            s_Pending = s_SectionAsk;
            s_Pending.Confirmed = true;
            s_SectionAsk = {};
            ImGui::CloseCurrentPopup();
        }
        row.Next(UiFont::ButtonWidth(T("Cancel")));
        if (ImGui::Button(T("Cancel")))
        {
            s_SectionAsk = {};
            ImGui::CloseCurrentPopup();
        }
        ImGui::PopTextWrapPos();
        ImGui::EndPopup();
    }

    void DrawNamePopup()
    {
        ImGui::SetNextWindowSize(ImVec2(Px(360.0f), 0.0f), ImGuiCond_Always);
        if (!ImGui::BeginPopupModal(T(kNamePopup), nullptr, ImGuiWindowFlags_NoResize))
        {
            s_ErrorInPopup = false; // the pop-up is gone: any error left shows in the error window
            return;
        }
        ImGui::PushTextWrapPos(0.0f);

        const Node* named = NodeOrRoot(s_NameTargetId);
        const char* title = s_NameMode == ENameMode::NewFolder ? T("New folder name:")
                          : s_NameMode == ENameMode::NewMacro && named && InScheduled(*named) ? T("New scheduled macro title:")
                          : s_NameMode == ENameMode::NewMacro && named && named->IsSeries() ? T("New stage name:")
                          : s_NameMode == ENameMode::NewSeries ? T("New schedule chain name:")
                          : s_NameMode == ENameMode::NewMacro  ? T("New macro title:")
                          : s_NameMode == ENameMode::NewChain  ? T("New chain name:")
                                                               : T("New name:");
        ImGui::TextUnformatted(title);
        FocusNextBox("##name", s_NameFocus);
        ImGui::SetNextItemWidth(-1.0f);
        ForgetOldUndo("##name", s_NameBuf);
        const bool enter = ImGui::InputText("##name", s_NameBuf, kMaxNameLength + 1,
                                            ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);

        // A folder: where it's active (game modes). At least one stays ticked.
        const bool forFolder = s_NameMode == ENameMode::NewFolder || s_NameMode == ENameMode::NewChain || s_NameMode == ENameMode::NewSeries ||
                               (s_NameMode == ENameMode::Rename && named && named->IsFolder());
        if (forFolder)
        {
            UiFont::Row modesRow;
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(T("Active in:"));
            const uint8_t bits[] = {GM_PvE, GM_WvW, GM_PvP};
            for (uint8_t b : bits)
            {
                modesRow.Next(UiFont::CheckboxWidth(ModeName(b)));
                bool on = (s_NameModes & b) != 0;
                if (ImGui::Checkbox(ModeName(b), &on))
                {
                    const uint8_t next = on ? static_cast<uint8_t>(s_NameModes | b) : static_cast<uint8_t>(s_NameModes & ~b);
                    if (next != GM_None) s_NameModes = next; // the last one can't be unticked
                }
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Everything in the folder is only active in the ticked game modes."));
            }
            ImGui::TextDisabled("%s", T("Maps: in the folder's details, under \"Where it's active\"."));
        }

        const bool ok = ImGui::Button(s_NameMode == ENameMode::Rename ? T("Rename") : T("Create"), Px(100.0f, 0.0f)) || enter;
        ImGui::SameLine();
        if (ImGui::Button(T("Cancel"), Px(100.0f, 0.0f))) ImGui::CloseCurrentPopup();

        if (ok)
        {
            Node* target = NodeOrRoot(s_NameTargetId);
            Result r = !target ? Result::Fail(T("That item no longer exists."))
                     : s_NameMode == ENameMode::NewFolder ? s_Tree.AddFolder(target, s_NameBuf)
                     : s_NameMode == ENameMode::NewMacro  ? s_Tree.AddMacro(target, s_NameBuf)
                     : s_NameMode == ENameMode::NewChain  ? s_Tree.AddChain(target == &s_Tree.Chains() ? nullptr : target, s_NameBuf)
                     : s_NameMode == ENameMode::NewSeries ? s_Tree.AddSeries(target == &s_Tree.ScheduleChains() ? nullptr : target, s_NameBuf)
                                                          : s_Tree.Rename(*target, s_NameBuf);
            if (r.Ok)
            {
                if (r.Target) s_SelectedId = r.Target->Id;
                if (r.Target && s_NameMode != ENameMode::Rename && SectionOf(*r.Target) != ESection::Library) // show where it went
                    OpenDownTo(r.Target->Parent);
                if (s_NameMode == ENameMode::NewMacro && r.Target && r.Target->Lines.empty())
                {
                    r.Target->Lines.emplace_back(); // Current, empty: an empty line is never sent
                    s_FocusLineMacro = r.Target->Id;
                    s_FocusLineFrame = ImGui::GetFrameCount();
                }
                if (s_NameMode == ENameMode::NewSeries && r.Target) // it starts with one stage, ready to type in
                {
                    r.Target->Expanded = true;
                    if (const Result first = s_Tree.AddMacro(r.Target, StageName(*r.Target)); first.Ok && first.Target) first.Target->Lines.emplace_back();
                }
                if (forFolder)
                {
                    Node* folderNode = s_NameMode == ENameMode::Rename ? target : r.Target;
                    if (folderNode && folderNode->IsFolder()) folderNode->GameModes = s_NameModes;
                }
                MarkDirty();
                ImGui::CloseCurrentPopup();
            }
            else
            {
                const std::string where = target && target->Parent ? "\"" + target->Name + "\""
                                        : target && SectionName(SectionOf(*target)) ? std::string(SectionName(SectionOf(*target)))
                                                                                    : std::string(T("the top level"));
                const std::string action = s_NameMode == ENameMode::NewFolder ? Fmt(T("Created a folder named \"%s\" in %s"), s_NameBuf, where.c_str())
                                         : s_NameMode == ENameMode::NewChain  ? Fmt(T("Created a chain named \"%s\" in %s"), s_NameBuf, where.c_str())
                                         : s_NameMode == ENameMode::NewSeries ? Fmt(T("Created a schedule chain named \"%s\" in %s"), s_NameBuf, where.c_str())
                                         : s_NameMode == ENameMode::NewMacro  ? Fmt(T("Created a macro named \"%s\" in %s"), s_NameBuf, where.c_str())
                                         : Fmt(T("Renamed %s to \"%s\""), (target ? "\"" + target->Name + "\"" : std::string(T("an item"))).c_str(), s_NameBuf);
                ShowError(action, r.Error);
                s_ErrorInPopup = true; // shown inside this pop-up, which blocks other windows
            }
        }
        if (DrawErrorPopupInside()) s_NameFocus = kFocusTries; // back to the name box to fix it
        ImGui::PopTextWrapPos();
        ImGui::EndPopup();
    }

    // A new hotkey that's a game key or a Nexus keybind: saved only after "Use it anyway".
    void DrawKeyClashPopup()
    {
        if (s_PendingKeyOpen)
        {
            s_PendingKeyOpen = false;
            ImGui::OpenPopup(kKeyClashPopup);
        }
        ImGui::SetNextWindowSize(ImVec2(Px(460.0f), 0.0f), ImGuiCond_Always);
        if (!ImGui::BeginPopupModal(T(kKeyClashPopup), nullptr, ImGuiWindowFlags_NoResize)) return;
        Node* m = s_Tree.Find(s_PendingKey.Id);
        if (!m || !m->IsMacro())
        {
            s_PendingKey = {};
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            return;
        }
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextWrapped(T("You pressed %s for \"%s\", but something else uses that key:"),
                           Hotkey::Display(s_PendingKey.Combo).c_str(), m->Name.c_str());
        for (const KeyUse& u : s_PendingKey.Uses) ImGui::TextColored(u.Never ? kErrorColor : kWarnColor, "%s", u.Text.c_str());
        ImGui::TextDisabled(T("This is only a warning: your key files may be out of date, and you may know better. The "
                            "hotkey is saved only if you choose Use it anyway."));
        UiFont::Row row;
        if (ImGui::Button(T("Use it anyway")))
        {
            m->Hotkey = s_PendingKey.Combo;
            MarkDirty();
            s_PendingKey = {};
            ImGui::CloseCurrentPopup();
        }
        row.Next(UiFont::ButtonWidth(T("Pick another key")));
        if (ImGui::Button(T("Pick another key")))
        {
            const uint64_t id = s_PendingKey.Id;
            s_PendingKey = {};
            ImGui::CloseCurrentPopup();
            StartCaptureFor(id);
        }
        ImGui::PopTextWrapPos();
        ImGui::EndPopup();
    }

    // How to save the game keys (the first Set..., and the settings' "How to save them...").
    // aOpen: open it now. Closing it after a first Set... starts that capture.
    void DrawKeyStepsPopup(bool& aOpen)
    {
        if (aOpen)
        {
            aOpen = false;
            ImGui::OpenPopup(kKeyStepsPopup);
        }
        ImGui::SetNextWindowSize(ImVec2(Px(460.0f), 0.0f), ImGuiCond_Always);
        if (!ImGui::BeginPopupModal(T(kKeyStepsPopup), nullptr, ImGuiWindowFlags_NoResize)) return;
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextWrapped(T("To warn you about keys the game already uses, the addon reads your game keys from their "
                           "files (it never changes them). To give it your current keys:"));
        ImGui::TextWrapped(T("1. In the game, open Options (F11) > Control Options."));
        ImGui::TextWrapped(T("2. At the bottom, click Save Bindings and save them under any name."));
        ImGui::TextWrapped(T("3. Come back here and click Done, read them now."));
        ImGui::TextDisabled(T("Do it again after you change your keys. Until then the addon uses Nexus' copy of your "
                            "game keys, or GW2's defaults. Settings > General > Game keys shows which."));
        bool close = false;
        UiFont::Row row;
        if (ImGui::Button(T("Done, read them now")))
        {
            KeyFiles::Refresh(ImGui::GetTime(), 0.0);
            close = true;
        }
        row.Next(UiFont::ButtonWidth(T("Not now")));
        if (ImGui::Button(T("Not now"))) close = true;
        if (close)
        {
            ImGui::CloseCurrentPopup();
            if (!s_KeysAsked)
            {
                s_KeysAsked = true;
                if (!Storage::SaveSetting(kKeysAskedSetting, true)) LogF(LOGL_WARNING, "The game keys setting couldn't be saved.");
            }
            // A first Set...: its capture starts now, if that macro is still the one on screen.
            if (s_StepsFor && s_StepsFor == s_SelectedId && s_ShowMainWindow) StartCaptureFor(s_StepsFor);
            s_StepsFor = 0;
        }
        ImGui::PopTextWrapPos();
        ImGui::EndPopup();
    }

    void DrawDeletePopup()
    {
        ImGui::SetNextWindowSize(ImVec2(Px(380.0f), 0.0f), ImGuiCond_Always);
        if (!ImGui::BeginPopupModal(T(kDeletePopup), nullptr, ImGuiWindowFlags_NoResize)) return;

        Node* node = s_Tree.Find(s_DeleteId);
        if (!node)
        {
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            return;
        }
        ImGui::PushTextWrapPos(0.0f);
        if (node->IsChain())
        {
            ImGui::TextWrapped(T("Delete the chain \"%s\"?"), node->Name.c_str());
            if (!node->Children.empty())
                ImGui::TextColored(kWarnColor, T("Its %zu macro(s) are deleted too."), node->Children.size());
        }
        else if (node->IsSeries())
        {
            ImGui::TextWrapped(T("Delete the schedule chain \"%s\"?"), node->Name.c_str());
            if (!node->Children.empty())
                ImGui::TextColored(kWarnColor, T("Its %zu stage(s) are deleted too."), node->Children.size());
        }
        else if (node->IsFolder())
        {
            size_t folders = 0, macros = 0;
            Tree::CountDescendants(*node, &folders, &macros);
            ImGui::TextWrapped(T("Delete the folder \"%s\"?"), node->Name.c_str());
            if (folders + macros > 0)
                ImGui::TextColored(kWarnColor, T("Everything inside it is deleted too: %zu folder(s) and %zu macro(s)."), folders, macros);
        }
        else
        {
            ImGui::TextWrapped(T("Delete the macro \"%s\"?"), node->Name.c_str());
        }
        ImGui::TextDisabled(T("This can't be undone. (Turn on the trash bin in the addon's Nexus options to make deleting undoable.)"));

        if (ImGui::Button(T("Delete"), Px(100.0f, 0.0f)))
        {
            if (s_SelectedId == node->Id || (s_Tree.Find(s_SelectedId) && Tree::IsAncestorOf(*node, *s_Tree.Find(s_SelectedId))))
                s_SelectedId = 0;
            s_Tree.Delete(*node);
            MarkDirty();
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button(T("Cancel"), Px(100.0f, 0.0f))) ImGui::CloseCurrentPopup();
        ImGui::PopTextWrapPos();
        ImGui::EndPopup();
    }

    // --- Example macros (the options page's button; docs/design.md, "Starter library") ---------
    // The button only opens the library and sets s_ExamplesRequest; the library window asks here,
    // at its own ID level: replace the Examples folder if there is one (never a merge, never a
    // copy beside it), add them again if they were added before, or just add them.

    void NoteExamplesAdded()
    {
        if (s_ExamplesAdded) return;
        s_ExamplesAdded = true;
        if (!Storage::SaveSetting(kExamplesSetting, true)) LogF(LOGL_WARNING, "The \"examples added\" setting couldn't be saved.");
    }

    void ShowNewExamples(Node& aFolder, const std::string& aInfo)
    {
        s_SelectedId = aFolder.Id;
        for (Node* p = aFolder.Parent; p; p = p->Parent) p->Expanded = true;
        MarkDirty();
        NoteExamplesAdded();
        SetInfo(aInfo);
    }

    void AddExamplesNow()
    {
        if (Node* ex = Examples::AddAgain(s_Tree)) ShowNewExamples(*ex, T("Added the example macros in a new Examples folder."));
        else ShowError(T("Clicked \"Add the example macros\""), T("The examples couldn't be added: there are too many folders named \"Examples\"."));
    }

    void HandleExamplesRequest()
    {
        if (!s_ExamplesRequest) return;
        s_ExamplesRequest = false;
        if (Examples::Find(s_Tree)) ImGui::OpenPopup(kExamplesReplacePopup);
        else if (s_ExamplesAdded) ImGui::OpenPopup(kExamplesAgainPopup);
        else AddExamplesNow();
    }

    void DrawExamplesReplacePopup()
    {
        ImGui::SetNextWindowSize(ImVec2(Px(420.0f), 0.0f), ImGuiCond_Always);
        if (!ImGui::BeginPopupModal(T(kExamplesReplacePopup), nullptr, ImGuiWindowFlags_NoResize)) return;
        Node* old = Examples::Find(s_Tree);
        if (!old)
        {
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            return;
        }
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextWrapped(T("You already have the Examples folder (now called \"%s\"). Replace it with a fresh copy "
                           "of the example macros?"), old->Name.c_str());
        size_t folders = 0, macros = 0;
        Tree::CountDescendants(*old, &folders, &macros);
        if (s_TrashOn)
            ImGui::TextColored(kWarnColor, T("The old folder goes to the trash bin with everything in it (%zu folder(s) and "
                                           "%zu macro(s)), also any macros you added or changed there. You can restore it "
                                           "from the bin."), folders, macros);
        else
            ImGui::TextColored(kWarnColor, T("The old folder is deleted for good with everything in it (%zu folder(s) and "
                                           "%zu macro(s)), also any macros you added or changed there. This can't be "
                                           "undone."), folders, macros);
        ImGui::TextDisabled(T("The old and the new folder can't be merged."));

        if (ImGui::Button(T("Replace"), Px(100.0f, 0.0f)))
        {
            if (Node* sel = s_Tree.Find(s_SelectedId))
                if (sel == old || Tree::IsAncestorOf(*old, *sel)) s_SelectedId = 0;
            const bool toTrash = s_TrashOn;
            if (Node* fresh = Examples::Replace(s_Tree, *old, toTrash, MacroTree::UtcStamp(std::time(nullptr))))
                ShowNewExamples(*fresh, toTrash ? T("Replaced the Examples folder with a fresh copy. The old one is in the trash bin.")
                                                : T("Replaced the Examples folder with a fresh copy."));
            else
                ShowError(T("Clicked Replace for the example macros"), T("The Examples folder couldn't be replaced. Nothing was changed."));
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button(T("Cancel"), Px(100.0f, 0.0f))) ImGui::CloseCurrentPopup();
        ImGui::PopTextWrapPos();
        ImGui::EndPopup();
    }

    void DrawExamplesAgainPopup()
    {
        ImGui::SetNextWindowSize(ImVec2(Px(420.0f), 0.0f), ImGuiCond_Always);
        if (!ImGui::BeginPopupModal(T(kExamplesAgainPopup), nullptr, ImGuiWindowFlags_NoResize)) return;
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextWrapped(T("The example macros were added before (when the addon first started, or with this button), "
                           "and there's no Examples folder now. Add a new one?"));
        ImGui::TextDisabled(T("Your own macros aren't changed."));
        if (ImGui::Button(T("Add"), Px(100.0f, 0.0f)))
        {
            AddExamplesNow();
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button(T("Cancel"), Px(100.0f, 0.0f))) ImGui::CloseCurrentPopup();
        ImGui::PopTextWrapPos();
        ImGui::EndPopup();
    }

    // --- Macro editor -------------------------------------------------------------------------

    constexpr size_t kMaxLinesPerMacro = kMaxLines; // MacroTree.h

    ImVec4 ChannelColorVec(EChannel aChannel)
    {
        const uint32_t c = ChatLine::ChannelColor(aChannel);
        return ImVec4(static_cast<float>((c >> 16) & 0xFF) / 255.0f, static_cast<float>((c >> 8) & 0xFF) / 255.0f,
                      static_cast<float>(c & 0xFF) / 255.0f, 1.0f);
    }

    // ImGui 1.80 has no std::string overload; grow the string as ImGui asks.
    int StringResizeCallback(ImGuiInputTextCallbackData* aData)
    {
        if (aData->EventFlag == ImGuiInputTextFlags_CallbackResize)
        {
            auto* str = static_cast<std::string*>(aData->UserData);
            str->resize(static_cast<size_t>(aData->BufTextLen));
            aData->Buf = str->data();
        }
        return 0;
    }

    // Whether the text box ImGui remembers (the last one used) still has this text.
    bool BoxMemoryIs(const std::string& aText)
    {
        const ImGuiInputTextState& st = GImGui->InputTextState;
        std::vector<ImWchar> w(aText.size() + 1);
        const int n = ImTextStrFromUtf8(w.data(), static_cast<int>(w.size()), aText.c_str(), nullptr);
        return n == st.CurLenW && st.TextW.Size > n && std::equal(w.begin(), w.begin() + n, st.TextW.Data);
    }

    // Whether every undo and redo step ImGui has kept stays inside the text it's used on, and its characters
    // are where ImGui's store of them says: one after the other, undo from the start, redo up to the end.
    bool UndoStepsFit(const ImGuiInputTextState& aState)
    {
        const auto& steps = aState.Stb.undostate;
        if (steps.undo_point < 0 || steps.redo_point > STB_TEXTEDIT_UNDOSTATECOUNT || steps.undo_point > steps.redo_point ||
            steps.undo_char_point < 0 || steps.redo_char_point > STB_TEXTEDIT_UNDOCHARCOUNT || steps.undo_char_point > steps.redo_char_point)
            return false;
        int len = aState.CurLenW;
        const auto fits = [&len](const auto& aStep) // both kinds take delete_length out, then put insert_length in
        {
            if (aStep.where < 0 || aStep.delete_length < 0 || aStep.insert_length < 0 || aStep.where > len - aStep.delete_length) return false;
            len += aStep.insert_length - aStep.delete_length;
            return true;
        };
        int at = steps.undo_char_point;
        for (int i = steps.undo_point - 1; i >= 0; i--)
        {
            const auto& step = steps.undo_rec[i];
            if (!fits(step)) return false;
            at -= step.insert_length;
            if (step.insert_length > 0 && step.char_storage != at) return false;
        }
        if (at != 0) return false;
        len = aState.CurLenW;
        at  = steps.redo_char_point;
        for (int i = steps.redo_point; i < STB_TEXTEDIT_UNDOSTATECOUNT; i++)
        {
            const auto& step = steps.undo_rec[i];
            if (!fits(step) || (step.insert_length > 0 && step.char_storage != at)) return false;
            at += step.insert_length;
        }
        return at == STB_TEXTEDIT_UNDOCHARCOUNT;
    }

    // Right before every text box, also while it's being typed in: ImGui 1.80 itself gets its steps wrong after a paste over a
    // selection that's too long for a box of a fixed size, and after undoing long pastes. Using such a step writes outside
    // the text or the store, so all steps go (SEC-094). One frame uses one step at most.
    void DropBrokenUndo(ImGuiID aBoxId)
    {
        ImGuiInputTextState& st = GImGui->InputTextState;
        if (st.ID != aBoxId || UndoStepsFit(st)) return;
        auto& steps = st.Stb.undostate;
        steps.undo_point      = 0;
        steps.undo_char_point = 0;
        steps.redo_point      = STB_TEXTEDIT_UNDOSTATECOUNT;
        steps.redo_char_point = STB_TEXTEDIT_UNDOCHARCOUNT;
    }

    // Right before a text box whose text can be set from outside: ImGui keeps the box's undo steps by
    // its id and never checks them, and an old step on a shorter text writes outside it (SEC-093).
    void ForgetOldUndo(const char* aLabel, const std::string& aText)
    {
        ImGuiInputTextState& st = GImGui->InputTextState;
        const ImGuiID        id = ImGui::GetID(aLabel);
        if (st.ID == id && GImGui->ActiveId != id && !BoxMemoryIs(aText)) st.ID = 0;
        DropBrokenUndo(id);
    }

    // ImGui::InputInt, whose text is the number: it changes with the - and + buttons, and when it's put into its limits.
    bool InputNumber(const char* aLabel, int* aValue, int aStep, int aStepFast)
    {
        ForgetOldUndo(aLabel, std::to_string(*aValue)); // with buttons too, the text box's id is the label's
        return ImGui::InputInt(aLabel, aValue, aStep, aStepFast);
    }

    bool InputString(const char* aLabel, const char* aHint, std::string& aStr, ImGuiInputTextFlags aFlags = 0)
    {
        ForgetOldUndo(aLabel, aStr);
        aFlags |= ImGuiInputTextFlags_CallbackResize;
        const bool changed = ImGui::InputTextWithHint(aLabel, aHint, aStr.data(), aStr.capacity() + 1, aFlags,
                                                      StringResizeCallback, &aStr);
        // A pasted newline would split the message (chat messages are one line), and ImGui lets
        // other control characters through, C1 ones like U+0085 too: all become spaces (SEC-026).
        if (changed) aStr = ChatLine::ControlsToSpaces(aStr);
        return changed;
    }

    bool InputStringMultiline(const char* aLabel, std::string& aStr, const ImVec2& aSize)
    {
        ForgetOldUndo(aLabel, aStr);
        return ImGui::InputTextMultiline(aLabel, aStr.data(), aStr.capacity() + 1, aSize,
                                         ImGuiInputTextFlags_CallbackResize, StringResizeCallback, &aStr);
    }

    // --- Reports from the game (ReportForm.h; docs/design.md, "Reports from the game") ----------
    // The form behind "Report a problem", "Suggest a feature" and a copied error's question. It
    // gathers what the addon knows, shows all of it, and opens GitHub's form with it filled in.
    // Nothing leaves the PC before that click, and only the player submits it, on GitHub.

    struct ReportDraft
    {
        ReportForm::Form Form;
        ReportForm::Page Page;           // the address, made again only after a change (Dirty)
        bool   Dirty      = true;
        bool   Opened     = false;       // the page was opened: closing the window ends this report
        bool   EditError  = false, EditSettings = false, EditSetup = false, EditSends = false;
        double CopiedUntil = 0.0;
        bool   Touched    = false;       // the player changed something: opened again, it goes on
        uint32_t SetupGen = 0;           // SetupListGen of the setup check in it
        std::string AutoSettings, AutoSetup, AutoSends; // the gathered texts as the addon put them (ReportForm::Renew)
        std::string AutoTitle, AutoWhen; // what the addon filled in: replaced by the next report's, the player's own isn't
    };
    ReportDraft s_BugForm, s_IdeaForm; // what was typed is kept (in memory) until the page was opened
    ReportForm::EKind s_ReportKind = ReportForm::EKind::Bug;
    bool  s_ShowReportForm  = false;
    bool  s_ReportFormFocus = false;
    bool  s_ReportFormTop   = false; // a new report: scrolled to its start
    float s_ReportFooterH   = 0.0f; // the buttons' height, as drawn last frame
    UiFont::WindowFit s_ReportFormFit;

    // This PC's offset from UTC, "(UTC+0100)": the owner reads the report somewhere else.
    std::string UtcOffsetText()
    {
        const std::time_t now = std::time(nullptr);
        std::tm local{};
        localtime_s(&local, &now);
        char buf[16];
        std::strftime(buf, sizeof(buf), "%z", &local);
        return std::string("(UTC") + buf + ")";
    }

    void OpenReportForm(ReportForm::EKind aKind, bool aFromError)
    {
        using namespace ReportForm;
        ReportDraft& d = aKind == EKind::Idea ? s_IdeaForm : s_BugForm;
        const bool upAlready = s_ShowReportForm && s_ReportKind == aKind;
        s_ReportFormFocus = true;
        if (upAlready && !aFromError) return; // open already, maybe with an error in it: only brought forward
        if (d.Opened) d = ReportDraft{}; // that one was sent: a new report
        Form& f = d.Form;
        // Closed while it was being written: the player's words, edits and ticks stay, and the error
        // too. Only a new error, or a report nobody touched, is gathered from scratch.
        const bool goOn = d.Touched && !aFromError;
        f.Kind    = aKind;
        f.Version = kVersionText;
        if (aKind == EKind::Bug)
        {
            const std::string nexus = HostInfo::NexusVersion();
            f.Build = BuildStamp::Text();
            f.Nexus = nexus == "unknown" ? std::string() : nexus;
            const auto gather = [goOn](ReportForm::Extra& aExtra, std::string& aAuto, const std::string& aText, bool aTick)
            {
                const std::string text = Gathered(aText);
                if (goOn) { Renew(aExtra, aAuto, text); return; }
                aExtra = {text, aTick};
                aAuto  = text;
            };
            gather(f.Settings, d.AutoSettings, std::string("Text size: ") + UiFont::ChoiceKey() + "\nLanguage: Nexus " + ReportLanguages() +
                                   "\nAdvanced options: " + (s_AdvancedOn ? "on" : "off") + "\nSystem: " + HostInfo::System(), true);
            std::string title, when = NowText();
            if (aFromError)
            {
                const ErrorReport::Report& e = s_ReportError;
                when    = e.When;
                f.Error = {Gathered(ErrorReport::ToText(e, ReportVersion(), {}, {}, ReportSystem())), true};
                title   = Gathered(e.Message);
                std::replace(title.begin(), title.end(), '\n', ' ');
                title = ChatLine::CutToUtf16(title, kMaxTitle);
            }
            else if (!goOn) f.Error = {};
            when += " " + UtcOffsetText();
            if (!goOn || f.Error.Text.empty()) // going on with an error's report: its title and time stay
            {
                if (f.Title.empty() || f.Title == d.AutoTitle) f.Title = title;
                if (f.When.empty() || f.When == d.AutoWhen)    f.When  = when;
                d.AutoTitle = title;
                d.AutoWhen  = when;
            }
            // The setup and the last sends say why a send failed. For another error they're offered,
            // not ticked; without an error the addon can't tell, so they're ticked.
            const bool sendFailed = aFromError && s_ReportError.SetupHint;
            RunSetupCheck(); // its answers come back in a moment: DrawReportForm takes them over
            d.SetupGen = SetupListGen();
            gather(f.Setup, d.AutoSetup, SetupListText(), sendFailed || !aFromError);
            gather(f.Sends, d.AutoSends, sendFailed ? s_ReportErrorSends : SendLogReportText(), sendFailed || !aFromError);
            d.EditError = d.EditSettings = d.EditSetup = d.EditSends = false;
        }
        d.Dirty          = true;
        s_ReportKind     = aKind;
        s_ShowReportForm = true;
        s_ReportFormTop  = true;
    }

    // One text the addon gathered: a tick, and the text as it goes along (or a box to edit it in).
    void DrawReportExtra(const char* aLabel, ReportForm::Extra& aExtra, bool& aEdit, bool& aChanged, const char* aHint = nullptr)
    {
        if (aExtra.Text.empty() && !aEdit) return;
        ImGui::PushID(aLabel);
        UiFont::Row row;
        if (ImGui::Checkbox(aLabel, &aExtra.Include)) aChanged = true;
        if (aHint && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", aHint);
        if (aExtra.Include)
        {
            row.Next(UiFont::ButtonWidth(aEdit ? T("Done##report") : T("Edit##report")));
            if (ImGui::SmallButton(aEdit ? T("Done##report") : T("Edit##report"))) aEdit = !aEdit;
            if (aEdit)
            {
                if (InputStringMultiline("##text", aExtra.Text, ImVec2(-1.0f, ImGui::GetTextLineHeight() * 7.0f))) aChanged = true;
            }
            else
            {
                ImGui::Indent();
                ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                ImGui::TextUnformatted(aExtra.Text.c_str());
                ImGui::PopStyleColor();
                ImGui::Unindent();
            }
        }
        ImGui::PopID();
        ImGui::Spacing();
    }

    // A box of a few lines for the player's own words, under its question.
    void DrawReportBox(const char* aId, const char* aQuestion, std::string& aText, bool& aChanged)
    {
        ImGui::TextUnformatted(aQuestion);
        if (InputStringMultiline(aId, aText, ImVec2(-1.0f, ImGui::GetTextLineHeight() * 5.0f + ImGui::GetStyle().FramePadding.y * 2.0f)))
            aChanged = true;
    }

    void DrawReportFields(ReportDraft& aDraft)
    {
        using namespace ReportForm;
        Form& f = aDraft.Form;
        bool changed = false;
        ImGui::TextUnformatted(T("Title"));
        ImGui::SetNextItemWidth(-1.0f);
        if (InputString("##title", f.Kind == EKind::Bug ? T("The problem in a few words") : T("Your idea in a few words"), f.Title))
        {
            f.Title = ChatLine::CutToUtf16(f.Title, kMaxTitle);
            changed = true;
        }
        if (f.Kind == EKind::Idea)
        {
            DrawReportBox("##idea", T("What would you like?"), f.Idea, changed);
            DrawReportBox("##why", T("Why would it help? What do you do today instead?"), f.Why, changed);
            ImGui::TextDisabled(T("Also filled in: Chat Messages %s."), f.Version.c_str());
        }
        else
        {
            DrawReportBox("##what", T("What happened, and what did you expect?"), f.What, changed);
            DrawReportBox("##steps", T("Steps to make it happen again, one per line"), f.Steps, changed);
            ImGui::TextUnformatted(T("How often does it happen?"));
            ImGui::SetNextItemWidth(Px(220.0f));
            if (ImGui::BeginCombo("##often", f.Often.empty() ? T("Choose...") : Localization::Lookup(f.Often.c_str())))
            {
                for (const char* choice : OftenChoices())
                    if (ImGui::Selectable(Localization::Lookup(choice), f.Often == choice)) { f.Often = choice; changed = true; }
                ImGui::EndCombo();
            }
            ImGui::TextUnformatted(T("When it happened"));
            ImGui::SetNextItemWidth(Px(300.0f));
            if (InputString("##when", "", f.When))
            {
                f.When  = ChatLine::CutToUtf16(f.When, kMaxShort);
                changed = true;
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::TextUnformatted(T("The addon adds this. Untick what you don't want to share, or edit it:"));
            ImGui::TextDisabled(T("Always: Chat Messages %s, build %s, Nexus %s"), f.Version.c_str(), f.Build.c_str(),
                                f.Nexus.empty() ? "?" : f.Nexus.c_str());
            DrawReportExtra(T("The error###error"), f.Error, aDraft.EditError, changed);
            DrawReportExtra(T("Your settings###settings"), f.Settings, aDraft.EditSettings, changed);
            DrawReportExtra(T("Setup check###setup"), f.Setup, aDraft.EditSetup, changed);
            DrawReportExtra(T("Your last sends###sends"), f.Sends, aDraft.EditSends, changed,
                            T("From the send log: the names of macros and their channels, never what the lines say."));
        }
        if (changed) aDraft.Dirty = aDraft.Touched = true;
    }

    void OpenReportPage(ReportDraft& aDraft)
    {
        // What didn't fit has to be pasted. Otherwise the clipboard is left alone.
        if (!aDraft.Page.LeftOut.empty()) ImGui::SetClipboardText(ReportForm::FullText(aDraft.Form).c_str());
        if (Storage::OpenReportForm(aDraft.Page.Url))
        {
            aDraft.Opened = true;
            return;
        }
        ImGui::SetClipboardText(ReportForm::FullText(aDraft.Form).c_str());
        ShowError(Fmt(T("Clicked %s"), T("Open it on GitHub")),
                  Fmt(T("Windows couldn't open the web page. Your report is on the clipboard: open this address in your browser "
                        "and paste it there: %s"), ReportForm::BaseUrl(aDraft.Form.Kind)));
    }

    void DrawReportFooter(ReportDraft& aDraft, bool& aOpen)
    {
        ImGui::Separator();
        if (!aDraft.Page.LeftOut.empty())
        {
            std::string names;
            for (const ReportForm::EPart p : aDraft.Page.LeftOut) names += (names.empty() ? "" : ", ") + std::string(ReportForm::PartName(p));
            ImGui::TextColored(kWarnColor, T("Too long to fill in: %s. The button copies the whole report: paste it into the page with Ctrl+V."),
                               names.c_str());
        }
        if (aDraft.Opened)
            ImGui::TextColored(kOkColor, "%s", T("Opened in your web browser: check it there and press the button at the end of the page. "
                                                 "In full screen, the browser is behind the game (Alt+Tab)."));
        UiFont::Row row;
        if (ImGui::Button(T("Open it on GitHub"))) OpenReportPage(aDraft);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", T("Opens GitHub's form in your web browser with this filled in.\nNothing is sent until you submit it there."));
        row.Next(UiFont::ButtonWidth(T("Copy it all")));
        if (ImGui::Button(T("Copy it all")))
        {
            ImGui::SetClipboardText(ReportForm::FullText(aDraft.Form).c_str());
            aDraft.CopiedUntil = ImGui::GetTime() + 3.0;
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", T("Copies the whole report, in case the page comes up empty\n(for example after signing in)."));
        row.Next(UiFont::ButtonWidth(T("Close")));
        if (ImGui::Button(T("Close"))) aOpen = false;
        if (ImGui::GetTime() < aDraft.CopiedUntil)
        {
            row.Next(UiFont::TextWidth(T("Copied.")));
            ImGui::TextDisabled("%s", T("Copied."));
        }
    }

    void DrawReportForm()
    {
        if (!s_ShowReportForm) return;
        const bool bug = s_ReportKind == ReportForm::EKind::Bug;
        ReportDraft& draft = bug ? s_BugForm : s_IdeaForm;
        UiFont::BeforeBegin(s_ReportFormFit, ImVec2(560.0f, 640.0f), ImVec2(380.0f, 320.0f));
        if (s_ReportFormFocus)
        {
            ImGui::SetNextWindowFocus();
            s_ReportFormFocus = false;
        }
        bool open = true;
        const bool shown = ImGui::Begin(bug ? T("Report a problem###chatmsg_reportform") : T("Suggest a feature###chatmsg_reportform"),
                                        &open, ImGuiWindowFlags_NoCollapse);
        UiFont::AfterBegin(s_ReportFormFit);
        if (shown)
        {
            ImGui::PushTextWrapPos(0.0f);
            // At least a few lines of the form, however small the window: the buttons then scroll.
            const float height = std::max(ImGui::GetContentRegionAvail().y - s_ReportFooterH, ImGui::GetTextLineHeightWithSpacing() * 6.0f);
            ImGui::BeginChild(bug ? "##bug" : "##idea", ImVec2(0.0f, height));
            if (s_ReportFormTop) ImGui::SetScrollY(0.0f);
            s_ReportFormTop = false;
            ImGui::PushTextWrapPos(0.0f);
            ImGui::TextDisabled("%s", T("Nothing is sent from here. The button opens GitHub's form in your web browser with what you see "
                                        "below filled in; you check it there and submit it. You need a (free) GitHub account. What you "
                                        "leave empty you can fill in there, and you can add pictures."));
            ImGui::TextColored(kWarnColor, "%s", T("Everyone can read it: take out anything private."));
            ImGui::Spacing();
            // The setup check's answers came back: the new list, unless the player changed that text,
            // has it open for editing, or opened the page already.
            if (bug && !draft.Opened && !draft.EditSetup && draft.SetupGen != SetupListGen())
            {
                draft.SetupGen = SetupListGen();
                if (ReportForm::Renew(draft.Form.Setup, draft.AutoSetup, ReportForm::Gathered(SetupListText()))) draft.Dirty = true;
            }
            DrawReportFields(draft);
            ImGui::PopTextWrapPos();
            ImGui::EndChild();
            if (draft.Dirty) // only after a change
            {
                draft.Page  = ReportForm::Build(draft.Form);
                draft.Dirty = false;
            }
            const float top = ImGui::GetCursorPosY();
            DrawReportFooter(draft, open);
            s_ReportFooterH = ImGui::GetCursorPosY() - top + ImGui::GetStyle().ItemSpacing.y;
            ImGui::PopTextWrapPos();
        }
        ImGui::End();
        if (open) return;
        s_ShowReportForm = false;
        if (draft.Opened) draft = ReportDraft{}; // done; a report that wasn't opened keeps what was typed
    }

    // --- "Share to the pack library..." (docs/design.md, "Sharing a pack") ----------------------
    // One folder, chain or macro: what the player says about it, what's in it, and one button that puts
    // the pack on the clipboard as a share code and opens the library's form with those words filled in.
    // Nothing is sent from here: the player pastes the code there and submits it.

    struct PackShareWindow
    {
        enum class EDone : uint8_t { Nothing, Copied, Saved };

        uint64_t           Id = 0;          // what's shared; 0: the window is closed
        bool               Focus = false, Top = false;
        PackShare::Form    Form;
        PackShare::Page    Page;            // the address, made again only after a change (Dirty)
        std::string        Problems[std::size(PackShare::kFields)]; // by EField: why the library would refuse it (Dirty)
        bool               Dirty      = true;
        bool               NewVersion = false; // ticked: a new version of the pack its folder is marked with
        bool               Notes = false, ShowNotes = false;
        EDone              Done = EDone::Nothing; // what the button did: the steps left are shown
        bool               Opened = false;  // and the form's page opened
        std::string        File;            // the file it saved (its name)
        std::string        Copied;          // the button last copied from, for "Copied."
        double             CopiedUntil = 0.0;
        float              FooterH = 0.0f;

        // Worked out from the library: when the window opens, and after a change to the tick or the library.
        uint64_t           Gen = ~0ull;     // the library as it was then
        uint64_t           SeenGen = ~0ull; // and as it was last seen, since SeenAt
        double             SeenAt = 0.0;
        bool               SizedNotes = false;
        Exchange::ShareFacts Facts;
        size_t             Size = 0;        // of the code in characters, 0: too big for any code
        bool               Fits = false, FitsWithout = false; // for pasting; without the notes
        bool               TooBigFile = false; // not even as a file
        bool               Failed = false;  // it couldn't be made (in the Nexus log)

        // The notes' heights as drawn, so only the visible ones are laid out.
        std::vector<float> NoteHeights;
        float              NotesWidth = 0.0f, NotesLine = 0.0f;
    };
    PackShareWindow   s_PackShare;
    UiFont::WindowFit s_PackShareFit;
    std::string       s_PackCredit; // the name to credit used last (settings.json "pack_credit")

    // The pack as a share code, or as a file's text. An exception must never leave the render callback.
    std::string PackText(const Node& aNode, bool aNotes, bool aFile, bool& aFailed)
    {
        try { return aFile ? Exchange::LibraryFileText(aNode, aNotes, s_Tree.Format()) : Exchange::LibraryCode(aNode, aNotes, s_Tree.Format()); }
        catch (const std::exception& e)
        {
            LogF(LOGL_WARNING, "Could not make the pack: %s", e.what());
            aFailed = true;
            return {};
        }
    }

    void OpenPackShareWindow(const Node& aNode)
    {
        PackShareWindow& w = s_PackShare;
        if (w.Id != aNode.Id) // the same one again goes on with what was typed
        {
            w = PackShareWindow{};
            w.Id          = aNode.Id;
            w.Form.Name   = PackShare::CutTo(PackShare::Clean(aNode.Name), PackShare::kMaxName);
            w.Form.Author = s_PackCredit;
        }
        w.Focus = w.Top = true;
    }

    void UpdatePackShare(const Node& aNode)
    {
        PackShareWindow& w = s_PackShare;
        const double now = ImGui::GetTime();
        if (w.SeenGen != s_TreeGen)
        {
            w.SeenGen = s_TreeGen;
            w.SeenAt  = now;
        }
        // Only once the edits have stopped: making a big pack takes a while.
        const bool changed = w.Gen != s_TreeGen && (w.Gen == ~0ull || now - w.SeenAt >= kCacheRefreshSec);
        if (changed || w.SizedNotes != w.Notes)
        {
            w.Gen        = s_TreeGen;
            w.Facts      = Exchange::FactsFor(aNode);
            w.NoteHeights.clear();
            if (w.Facts.Notes.empty()) w.Notes = false;
            w.SizedNotes = w.Notes;
            w.Failed     = false;
            const auto fits = [](size_t aSize) { return aSize > 0 && aSize <= PackShare::kMaxPasteCode; };
            w.Size        = PackText(aNode, w.Notes, false, w.Failed).size();
            w.Fits        = fits(w.Size);
            w.FitsWithout = !w.Fits && w.Notes && fits(PackText(aNode, false, false, w.Failed).size());
            w.TooBigFile  = !w.Fits && PackText(aNode, w.Notes, true, w.Failed).size() > PackShare::kMaxFile;
        }
        // The mark can go while the window is open (a folder has it, nothing else).
        const std::string updateOf = w.NewVersion && aNode.Pack ? aNode.Pack->Id : std::string();
        if (updateOf != w.Form.UpdateOf)
        {
            w.Form.UpdateOf = updateOf;
            w.Dirty = true;
        }
        if (w.Dirty)
        {
            w.Page  = PackShare::Build(w.Form);
            for (const PackShare::EField f : PackShare::kFields) w.Problems[static_cast<size_t>(f)] = PackShare::ProblemWith(w.Form, f);
            w.Dirty = false;
        }
    }

    // A field's name, its box, and below it why the library would refuse it.
    void DrawPackShareField(PackShare::EField aField, std::string& aText, const char* aHint, bool aLines = false)
    {
        ImGui::PushID(static_cast<int>(aField));
        ImGui::TextUnformatted(PackShare::FieldName(aField));
        bool changed = false;
        if (aLines)
            changed = InputStringMultiline("##field", aText, ImVec2(-1.0f, ImGui::GetTextLineHeight() * 3.0f + ImGui::GetStyle().FramePadding.y * 2.0f));
        else
        {
            ImGui::SetNextItemWidth(-1.0f);
            changed = InputString("##field", aHint, aText);
        }
        if (changed) s_PackShare.Dirty = true;
        const std::string& problem = s_PackShare.Problems[static_cast<size_t>(aField)];
        if (!problem.empty()) ImGui::TextColored(kErrorColor, "%s", problem.c_str());
        ImGui::PopID();
    }

    void DrawPackShareNotes()
    {
        PackShareWindow& w = s_PackShare;
        if (w.Facts.Notes.empty()) return;
        UiFont::Row row;
        const std::string tick = Fmt(T("Include the notes (%d). Everyone can read them."), static_cast<int>(w.Facts.Notes.size())) + "###notes";
        // What was copied or saved isn't this any more: the steps go, so the button has to be pressed again.
        if (ImGui::Checkbox(tick.c_str(), &w.Notes)) w.Done = PackShareWindow::EDone::Nothing;
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", T("The notes on your macros and chains. Whoever gets the pack sees them in the game.\n"
                                      "The line about where you imported a macro from is left out."));
        const char* show = w.ShowNotes ? T("Hide the notes###shownotes") : T("Show the notes###shownotes");
        row.Next(UiFont::ButtonWidth(show));
        if (ImGui::SmallButton(show)) w.ShowNotes = !w.ShowNotes;
        if (!w.ShowNotes) return;

        ImGui::BeginChild("##notes", ImVec2(0.0f, ImGui::GetTextLineHeightWithSpacing() * 9.0f), true);
        ImGui::PushTextWrapPos(0.0f);
        const float width = ImGui::GetContentRegionAvail().x, line = ImGui::GetTextLineHeight();
        if (w.NoteHeights.size() != w.Facts.Notes.size() || width != w.NotesWidth || line != w.NotesLine)
        {
            w.NoteHeights.assign(w.Facts.Notes.size(), 0.0f);
            w.NotesWidth = width;
            w.NotesLine  = line;
        }
        for (size_t i = 0; i < w.Facts.Notes.size(); i++)
        {
            float& height = w.NoteHeights[i];
            if (height > 0.0f && !ImGui::IsRectVisible(ImVec2(1.0f, height)))
            {
                ImGui::Dummy(ImVec2(0.0f, height));
                continue;
            }
            ImGui::BeginGroup();
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
            ImGui::TextUnformatted(w.Facts.Notes[i].Path.c_str());
            ImGui::PopStyleColor();
            ImGui::TextUnformatted(w.Facts.Notes[i].Text.c_str());
            ImGui::EndGroup();
            height = ImGui::GetItemRectSize().y;
        }
        ImGui::PopTextWrapPos();
        ImGui::EndChild();
    }

    void DrawPackShareFields(const Node& aNode)
    {
        PackShareWindow& w = s_PackShare;
        using PackShare::EField;
        DrawPackShareField(EField::Name, w.Form.Name, "");
        DrawPackShareField(EField::Description, w.Form.Description, "", true);
        DrawPackShareField(EField::Tags, w.Form.Tags, T("Words people may search for, with commas between them"));
        DrawPackShareField(EField::Author, w.Form.Author, T("Shown with the pack. It doesn't have to be your account name."));
        ImGui::Spacing();
        if (aNode.Pack)
        {
            const std::string& name = aNode.Pack->Name.empty() ? aNode.Pack->Id : aNode.Pack->Name;
            const std::string  tick = LabelText::Label(Fmt(T("This is a new version of \"%s\""), name.c_str())) + "###newversion";
            if (ImGui::Checkbox(tick.c_str(), &w.NewVersion)) w.Done = PackShareWindow::EDone::Nothing; // as for the notes
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", T("Only for a pack you shared yourself: the library takes a new version\n"
                                          "only from the GitHub account that shared the pack."));
            if (!w.NewVersion)
                ImGui::TextDisabled("%s", T("This folder is from the pack library. If the pack is somebody else's, name its author above, "
                                            "under what it's for."));
        }
        DrawPackShareNotes();
        std::string left;
        if (w.Facts.Hotkeys > 0) left = Fmt(T("Hotkeys left out: %d."), static_cast<int>(w.Facts.Hotkeys));
        if (w.Facts.Links > 0) left += (left.empty() ? "" : " ") + Fmt(T("Link files left out: %d."), static_cast<int>(w.Facts.Links));
        if (!left.empty()) ImGui::TextDisabled("%s", left.c_str());
        if (w.Facts.NamedWhispers > 0)
            ImGui::TextColored(kWarnColor, T("Whispers to a name you typed: %d. The library doesn't take those: nobody's name may be in a pack."),
                               static_cast<int>(w.Facts.NamedWhispers));
        if (w.Facts.OwnSounds > 0)
            ImGui::TextColored(kWarnColor, T("Sounds that are your own files: %d. The library doesn't take those: nobody else has the file."),
                               static_cast<int>(w.Facts.OwnSounds));
    }

    bool PackShareCopy(const Node& aNode)
    {
        PackShareWindow&  w = s_PackShare;
        bool              failed = false;
        const std::string code = PackText(aNode, w.Notes, false, failed);
        if (failed || code.empty() || code.size() > PackShare::kMaxPasteCode) return false; // it changed just now: sized again next
        ImGui::SetClipboardText(code.c_str());
        return true;
    }

    // The button: the pack on the clipboard, or in a file with its folder open, then the form.
    void SharePack(const Node& aNode, const char* aClicked)
    {
        PackShareWindow& w = s_PackShare;
        const std::string action = Fmt(T("Clicked %s"), aClicked);
        if (w.Fits)
        {
            if (!PackShareCopy(aNode))
            {
                w.Gen = ~0ull;
                ShowError(action, T("The pack couldn't be made. Check the Nexus log."));
                return;
            }
            w.Done = PackShareWindow::EDone::Copied;
        }
        else
        {
            bool failed = false;
            const std::string           text = PackText(aNode, w.Notes, true, failed);
            const std::filesystem::path dir  = Storage::ExportsDir();
            if (failed || dir.empty())
            {
                ShowError(action, failed ? T("The pack couldn't be made. Check the Nexus log.") : T("The exports folder isn't available."));
                return;
            }
            const std::filesystem::path file = Storage::FreeFile(dir, Exchange::FileNameFor(aNode.Name, ".json"));
            if (!Storage::WriteText(file, text))
            {
                ShowError(action, T("The export couldn't be written. Check the Nexus log."));
                return;
            }
            w.File = PathText::Utf8(file.filename());
            w.Done = PackShareWindow::EDone::Saved;
            OpenFolderOrError(dir, aClicked);
        }
        const std::string credit = PackShare::Clean(w.Form.Author);
        if (credit != s_PackCredit)
        {
            s_PackCredit = credit;
            Storage::SaveSetting(PackShare::kCreditSetting, credit);
        }
        w.Opened = Storage::OpenPackShare(w.Page.Url);
        if (!w.Opened)
            ShowError(action, Fmt(T("Windows couldn't open the web page. Copy this address into your browser: %s"), PackShare::kFormUrl));
    }

    // What's left to do on the form's page, which the addon can't do from here. GitHub's page is in English.
    void DrawPackShareSteps(const Node& aNode)
    {
        PackShareWindow& w = s_PackShare;
        const double now = ImGui::GetTime();
        const auto copied = [&](const char* aId) { w.Copied = aId; w.CopiedUntil = now + 3.0; };
        if (w.Opened)
            ImGui::TextColored(kOkColor, "%s", T("The form is open in your web browser. In full screen, the browser is behind the game (Alt+Tab)."));
        const bool saved = w.Done == PackShareWindow::EDone::Saved;
        if (saved) ImGui::TextWrapped(T("1. Drag the file %s from the folder that opened into \"%s\"."), w.File.c_str(), "The pack's file");
        else ImGui::TextWrapped(T("1. Click into \"%s\" and paste the pack with Ctrl+V."), "Share code");
        ImGui::TextWrapped(T("2. Choose \"%s\" and \"%s\", and tick the boxes at the end."), "Type", "Language");
        ImGui::TextWrapped("%s", T("3. Check everything, then press the button at the end of the page."));

        UiFont::Row row;
        bool first = true;
        const auto next = [&](const char* aLabel) { if (!first) row.Next(UiFont::ButtonWidth(aLabel)); first = false; };
        if (saved)
        {
            next(T("Open exports folder"));
            if (ImGui::Button(T("Open exports folder"))) OpenFolderOrError(Storage::ExportsDir(), T("Open exports folder"));
        }
        else
        {
            next(T("Copy the pack again"));
            if (ImGui::Button(T("Copy the pack again")))
            {
                if (PackShareCopy(aNode)) copied("pack");
                else
                {
                    w.Gen = ~0ull; // it has grown: the button changes to the file's
                    ShowError(Fmt(T("Clicked %s"), T("Copy the pack again")), T("The pack is too big to copy now. Share it as a file instead."));
                }
            }
        }
        if (now < w.CopiedUntil)
        {
            row.Next(UiFont::TextWidth(T("Copied.")));
            ImGui::TextDisabled("%s", T("Copied."));
        }
        if (w.Page.LeftOut.empty()) return;
        ImGui::TextColored(kWarnColor, "%s", T("These were too long to fill in. Copy each one and paste it into its field:"));
        UiFont::Row fields;
        first = true;
        for (const PackShare::EField f : w.Page.LeftOut)
        {
            const std::string label = Fmt(T("Copy: %s"), PackShare::FieldName(f)) + "##field" + std::to_string(static_cast<int>(f));
            if (!first) fields.Next(UiFont::ButtonWidth(label.c_str()));
            first = false;
            if (ImGui::Button(label.c_str()))
            {
                ImGui::SetClipboardText(PackShare::Clean(PackShare::TextOf(w.Form, f)).c_str());
                copied("field");
            }
        }
    }

    void DrawPackShareFooter(const Node& aNode, bool& aOpen)
    {
        PackShareWindow& w = s_PackShare;
        ImGui::Separator();
        if (w.Failed) ImGui::TextColored(kErrorColor, "%s", T("The pack couldn't be made. Check the Nexus log."));
        else if (w.TooBigFile)
            ImGui::TextColored(kErrorColor, "%s", T("This is too big for the library, which takes files of at most 1 MB. Share a part of it."));
        else if (!w.Fits)
            ImGui::TextColored(kWarnColor, "%s",
                               w.FitsWithout ? T("With the notes this is too long to paste, so it's saved as a file that you drag into the form. "
                                                 "Without the notes it can be pasted.")
                                             : T("This is too long to paste, so it's saved as a file that you drag into the form."));
        bool can = !w.Failed && !w.TooBigFile;
        for (const PackShare::EField f : PackShare::kFields) can = can && w.Problems[static_cast<size_t>(f)].empty();

        const char* label = w.Fits || w.Failed ? T("Copy the pack and open GitHub's form") : T("Save the file and open GitHub's form");
        UiFont::Row row;
        if (!can)
        {
            ImGui::PushItemFlag(ImGuiItemFlags_Disabled, true);
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
        }
        const bool clicked = ImGui::Button(label);
        if (!can)
        {
            ImGui::PopStyleVar();
            ImGui::PopItemFlag();
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("%s", can ? T("Opens the pack library's form in your web browser with these texts filled in.\n"
                                            "Nothing is sent until you submit it there. You need a (free) GitHub account.")
                                        : T("First correct what's marked in red."));
        if (clicked && can) SharePack(aNode, label);
        row.Next(UiFont::ButtonWidth(T("Close")));
        if (ImGui::Button(T("Close"))) aOpen = false;
        if (w.Done != PackShareWindow::EDone::Nothing) DrawPackShareSteps(aNode);
    }

    void DrawPackShare()
    {
        PackShareWindow& w = s_PackShare;
        if (w.Id == 0) return;
        const Node* node = s_Tree.Find(w.Id);
        if (!node) // deleted
        {
            w = PackShareWindow{};
            return;
        }
        UpdatePackShare(*node);
        UiFont::BeforeBegin(s_PackShareFit, ImVec2(540.0f, 560.0f), ImVec2(360.0f, 300.0f));
        if (w.Focus) ImGui::SetNextWindowFocus();
        w.Focus = false;
        bool open = true;
        const bool shown = ImGui::Begin(T("Share to the pack library###chatmsg_packshare"), &open, ImGuiWindowFlags_NoCollapse);
        UiFont::AfterBegin(s_PackShareFit);
        if (shown)
        {
            ImGui::PushTextWrapPos(0.0f);
            // At least a few lines of the fields, however small the window: the buttons then scroll.
            const float height = std::max(ImGui::GetContentRegionAvail().y - w.FooterH, ImGui::GetTextLineHeightWithSpacing() * 6.0f);
            ImGui::BeginChild("##fields", ImVec2(0.0f, height));
            if (w.Top) ImGui::SetScrollY(0.0f);
            w.Top = false;
            ImGui::PushTextWrapPos(0.0f);
            ImGui::TextWrapped(T("Shares \"%s\" with everyone who plays with Chat Messages."), node->Name.c_str());
            ImGui::TextDisabled("%s", T("What you type here is filled in on GitHub's form, where you check and submit it. What you leave "
                                        "empty you can fill in there. Everyone can read it: take out anything private first."));
            ImGui::Spacing();
            DrawPackShareFields(*node);
            ImGui::PopTextWrapPos();
            ImGui::EndChild();
            const float top = ImGui::GetCursorPosY();
            DrawPackShareFooter(*node, open);
            w.FooterH = ImGui::GetCursorPosY() - top + ImGui::GetStyle().ItemSpacing.y;
            ImGui::PopTextWrapPos();
        }
        ImGui::End();
        if (!open) w = PackShareWindow{};
    }

    // aUnknown: a newer version's channel the line has (Line::UnknownChannel), shown as "? name".
    bool ChannelCombo(const char* aLabel, EChannel& aChannel, const std::string& aUnknown = {})
    {
        bool changed = false;
        ImGui::PushStyleColor(ImGuiCol_Text, aUnknown.empty() ? ChannelColorVec(aChannel) : kErrorColor);
        const std::string unknown = "? " + aUnknown;
        const bool open = ImGui::BeginCombo(aLabel, aUnknown.empty() ? Localization::Lookup(ChannelLabel(aChannel)) : unknown.c_str());
        ImGui::PopStyleColor();
        if (!open) return false;
        for (int i = 0; i < static_cast<int>(EChannel::Count); i++)
        {
            const EChannel c = static_cast<EChannel>(i);
            ImGui::PushStyleColor(ImGuiCol_Text, ChannelColorVec(c));
            if (ImGui::Selectable(Localization::Lookup(ChannelLabel(c)), c == aChannel)) { aChannel = c; changed = true; }
            ImGui::PopStyleColor();
            if (c == aChannel) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
        return changed;
    }

    // Room to leave on the right of a message box for its LengthLabel.
    // The character counter: "23/199", grey, then yellow from 150, bright red from 180
    // (ChatLine::LengthLevel). Placeholders make it "~".
    void LengthLabel(const Line& aLine)
    {
        const std::string typed = ChatLine::TypedText(aLine);
        const size_t len = ChatLine::Utf16Length(typed);
        const bool placeholders = Placeholders::HasPlaceholders(typed);
        const ChatLine::ELengthLevel level = ChatLine::LengthLevel(len);
        // With placeholders the final length is only known when sending: show it as approximate.
        const char* approx = placeholders ? "~" : "";
        if (level == ChatLine::ELengthLevel::Normal)
            ImGui::TextDisabled("%s%zu/%zu", approx, len, ChatLine::kMaxChatLength);
        else
            ImGui::TextColored(level == ChatLine::ELengthLevel::Near ? kCountNearColor : kCountCloseColor,
                               "%s%zu/%zu", approx, len, ChatLine::kMaxChatLength);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip(T("Characters typed into chat, including the channel command.\n"
                              "Chat allows at most %zu. Longer lines won't be sent.%s"), ChatLine::kMaxChatLength,
                              placeholders ? (std::string("\n") + T("This line has placeholders: they're filled in when it's sent,\n"
                                                                    "and the real length is checked then.")).c_str() : "");
    }

    void DrawLink(const char* aLabel, const char* aUrl);
    constexpr const char* kPasteHelpUrl = "https://github.com/Marthisdil/GW2_Chat_Messages/wiki/Editing-Macros#pasted-lines";

    // Lines whose "Replace characters that can't be sent with a space?" got No: macro id and message
    // hashed together, so the question comes back once the text changes. Memory only.
    std::unordered_set<size_t> s_KeepRefused;
    size_t KeepRefusedKey(uint64_t aMacroId, const std::string& aMessage)
    {
        return std::hash<std::string>{}(aMessage) ^ (std::hash<uint64_t>{}(aMacroId) * 0x9E3779B97F4A7C15ull);
    }

    // Returns true when the player clicked Yes on "Replace characters that can't be sent with a
    // space?": the caller applies PasteRules::SpacesForRefused after its loop (never while drawing).
    bool LineWarnings(const Line& aLine, uint64_t aMacroId)
    {
        bool replace = false;
        if (!aLine.UnknownChannel.empty())
            ImGui::TextColored(kErrorColor, T("Its channel \"%s\" is from a newer version of the addon: this line won't be sent. "
                                              "Pick a channel to change it."), aLine.UnknownChannel.c_str());
        if (aLine.Channel == EChannel::Whisper && aLine.WhisperTo.empty())
            ImGui::TextColored(kWarnColor, T("Whisper needs a recipient."));
        if (aLine.Channel == EChannel::Whisper && ChatLine::Utf16Length(aLine.WhisperTo) > ChatLine::kMaxRecipientLength)
            ImGui::TextColored(kErrorColor, T("The recipient is longer than %zu characters: this line won't be sent."),
                               ChatLine::kMaxRecipientLength);
        if (aLine.Message.empty())
            ImGui::TextColored(kWarnColor, T("Empty message."));
        if (Placeholders::UsesRemoved(aLine.Message) || Placeholders::UsesRemoved(aLine.WhisperTo))
            ImGui::TextColored(kErrorColor, T("{txt} and {json} aren't available any more: remove them, or this macro won't be sent."));
        // SEC-045: characters this PC's code page doesn't have can't be typed (CodePage; SendPlan
        // refuses the line). Every frame, but each character's answer is remembered, and a line too
        // long to send (already marked) isn't scanned.
        constexpr size_t kMaxScanBytes = ChatLine::kMaxChatLength * 4;
        const bool whisper = aLine.Channel == EChannel::Whisper;
        if (aLine.Message.size() <= kMaxScanBytes && (!whisper || aLine.WhisperTo.size() <= kMaxScanBytes))
        {
            constexpr size_t kListed = 8;
            // A recipient is always typed; the message's missing characters are pasted when every
            // one of them is on the allow-list (PasteRules, as SendPlan decides).
            const std::vector<uint32_t> to = whisper ? CodePage::Missing(aLine.WhisperTo, CodePage::kThisPc, kListed + 1)
                                                     : std::vector<uint32_t>{};
            const PasteRules::Sorted message = PasteRules::Sort(CodePage::Missing(aLine.Message, CodePage::kThisPc));
            if (!to.empty())
            {
                ImGui::TextColored(kErrorColor, T("The recipient has characters that can't be typed into chat on this PC: %s. This line won't be sent."),
                                   CodePage::Describe(to, kListed).c_str());
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip(T("The game only takes typed characters from your Windows code page (like a keyboard),\n"
                                      "and a whisper's recipient is always typed."));
            }
            // "Why?" goes under the red text when that leaves no room beside it.
            UiFont::Row why;
            if (!message.Refused.empty())
            {
                ImGui::TextColored(kErrorColor, T("Characters the game can't show in chat, not even pasted: %s. This line won't be sent."),
                                   CodePage::Describe(message.Refused, kListed).c_str());
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip(T("The game only takes typed characters from your Windows code page (like a keyboard).\n"
                                      "Others can only be pasted, and only those the game's chat font draws are pasted: not these."));
                why.Next(UiFont::TextWidth(T("Why?")));
                DrawLink(T("Why?"), kPasteHelpUrl);
                // The one-click fix (owner, 2026-12-13; not behind Advanced options: it only edits
                // the player's own text when they ask). No hides it for this text.
                const size_t key = KeepRefusedKey(aMacroId, aLine.Message);
                if (s_KeepRefused.count(key) == 0)
                {
                    // A Row: when the question wraps (narrow pane, a longer translation), the
                    // buttons go under it instead of past the edge.
                    UiFont::Row row;
                    ImGui::TextUnformatted(T("Replace characters that can't be sent with a space?"));
                    row.Next(UiFont::ButtonWidth(T("Yes")));
                    if (ImGui::SmallButton(T("Yes"))) replace = true;
                    if (ImGui::IsItemHovered())
                        ImGui::SetTooltip(T("Each character listed above becomes a space, and spaces at the start and end are removed.\n"
                                          "Characters that can be typed or pasted are kept."));
                    row.Next(UiFont::ButtonWidth(T("No")));
                    if (ImGui::SmallButton(T("No"))) s_KeepRefused.insert(key);
                    if (ImGui::IsItemHovered())
                        ImGui::SetTooltip(T("Leaves the line as it is: it still won't be sent."));
                }
            }
            else if (!message.Pasted.empty())
            {
                if (PasteRules::StartsCommand(aLine.Message))
                    ImGui::TextColored(kErrorColor, T("This line would be pasted, and pasted text can't start with \"/\": pick the channel "
                                                      "in the list instead of writing a chat command. This line won't be sent."));
                else
                    ImGui::TextColored(kErrorColor, T("This line will be pasted into chat, not typed: it has %s, which can't be typed on this PC. "
                                                      "Your clipboard is used for a moment and then put back."),
                                       CodePage::Describe(message.Pasted, kListed).c_str());
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip(T("The game only takes typed characters from your Windows code page (like a keyboard).\n"
                                      "This line is pasted with Ctrl+V instead, and your clipboard is put back right after.\n"
                                      "The chat box may show a pasted symbol as blank: it still shows once sent."));
                why.Next(UiFont::TextWidth(T("Why?")));
                DrawLink(T("Why?"), kPasteHelpUrl);
            }
        }
        return replace;
    }

    // Yes on that question: the line's characters that can't be sent become spaces, unless that
    // would bring a chat command to its start (SEC-046).
    bool ReplaceRefused(Line& aLine)
    {
        size_t n = 0;
        bool command = false;
        std::string fixed = PasteRules::SpacesForRefused(aLine.Message, CodePage::kThisPc, &n, &command);
        if (command)
            SetInfo(T("Not replaced: the message would then start with \"/\", a chat command. Take those characters out yourself."));
        if (n == 0) return false;
        aLine.Message = std::move(fixed);
        return true;
    }

    enum class EEditMode { Lines, Raw };
    EEditMode   s_EditMode   = EEditMode::Lines;
    std::string s_RawText;
    uint64_t    s_RawForId   = 0; // which macro s_RawText was built from (0 = rebuild)

    // "Lines (n)" with "Placeholders (?)" on the right (it wraps under it when narrow).
    void DrawLinesHeader(const Node& aMacro)
    {
        ImGui::Spacing();
        const float edge = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
        const std::string title = Fmt(T("Lines (%zu)"), aMacro.Lines.size());
        ImGui::TextUnformatted(title.c_str());
        // The gap to it, not SameLine's position from the left: in a group (DrawMacroEditor's) that
        // counts from the group, and it ended a window padding past the pane's edge.
        const float gap = edge - UiFont::OneLineWidth(T("Placeholders (?)")) - ImGui::GetItemRectMax().x;
        const bool  sameLine = gap > ImGui::GetStyle().ItemSpacing.x;
        if (sameLine) ImGui::SameLine(0.0f, gap);
        // On the same line it ends exactly at the wrap edge, and rounding could wrap its last
        // ")": one line taller, so the pane's scrollbar came and went every frame (in game,
        // 2026-11-30). It never wraps there; on its own line it still may.
        if (sameLine) ImGui::PushTextWrapPos(-1.0f);
        ImGui::TextDisabled(T("Placeholders (?)"));
        if (sameLine) ImGui::PopTextWrapPos();
        if (ImGui::IsItemHovered())
        {
            ImGui::BeginTooltip();
            UiFont::PushTooltipWrap();
            ImGui::TextUnformatted(T("Type these in a message; they're filled in when it's sent:"));
            ImGui::Separator();
            float syntaxWidth = 0.0f;
            for (const Placeholders::Info& p : Placeholders::List())
                syntaxWidth = std::max(syntaxWidth, UiFont::TextWidth(p.Syntax));
            for (const Placeholders::Info& p : Placeholders::List())
            {
                ImGui::TextUnformatted(p.Syntax);
                ImGui::SameLine(syntaxWidth + ImGui::GetStyle().ItemSpacing.x * 3.0f);
                ImGui::TextDisabled("%s", Localization::Lookup(p.Description));
            }
            ImGui::Separator();
            ImGui::TextDisabled(T("Anything else in { } is sent as typed. Chat links like [&BDAEAAA=] work as is."));
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }
        ImGui::Separator();
    }

    // --- Special character picker (docs/design.md, "Special character picker") -------------------
    // A small window of characters beside a line's message box: a click puts one where the text
    // cursor is. Rules and table: CharPicker.*; its font: SymbolFont.*. It has no text field and
    // stops no message: Nexus closes it on Escape (GUI_RegisterCloseOnEscape), and a click
    // elsewhere closes it here. A click takes the keyboard from the message box, so it's given
    // back right after, with the text cursor behind the new character.

    bool s_CharPickOpen = false; // Nexus clears it on Escape
    struct CharPickState
    {
        uint64_t       Macro = 0; // whose message box it's for
        int            Line  = 0;
        ImGuiID        BoxId = 0;
        ImRect         Box;            // the message box and its icon, this frame
        int            DrawnFrame = -1; // the frame that line was last drawn in
        bool           Refocus = false; // give the box the keyboard, the text cursor at Caret
        int            RefocusTries = 0;
        bool           Place = false;   // just opened: work out where it goes
        ImVec2         Size;            // the window's, measured in its first frame (which ImGui hides)
        float          GridH = 0.0f;    // the character grid's height, less where there's little room
        Hotkeys::Seen  Seen;
        std::vector<uint32_t> Recent;   // the row as shown: a pick from it doesn't move the others
    };
    CharPickState      s_CharPick;
    CharPicker::Caret  s_Caret;     // the text cursor of the message box used last
    CharPicker::Recent s_CharRecent; // settings.json "recent_characters"
    int                s_CharTab = 0; // which tab, by its place in the table

    // The characters as this PC and our font have them, worked out once (never per frame).
    CharPicker::View s_CharView;
    unsigned         s_CharViewGen  = ~0u;
    unsigned         s_CharViewPage = 0;
    bool             s_CharViewPasted = false, s_CharViewNo = false; // some are pasted, some can't be sent

    const CharPicker::View& CharView()
    {
        const unsigned page = GetACP();
        if (s_CharViewGen == SymbolFont::Gen() && s_CharViewPage == page) return s_CharView;
        if (!SymbolFont::Get()) return s_CharView; // Nexus is rebuilding its fonts: the next frame
        s_CharViewGen  = SymbolFont::Gen();
        s_CharViewPage = page;
        s_CharView     = CharPicker::Build(page, SymbolFont::Has);
        s_CharViewPasted = s_CharViewNo = false;
        for (const CharPicker::ViewTab& tab : s_CharView.Tabs)
            for (const CharPicker::ViewGroup& g : tab.Groups)
                for (const CharPicker::Cell& c : g.Cells)
                {
                    s_CharViewPasted = s_CharViewPasted || c.How == CharPicker::EHow::Pasted;
                    s_CharViewNo     = s_CharViewNo || c.How == CharPicker::EHow::No;
                }
        if (!s_CharView.Lacking.empty())
            LogF(LOGL_WARNING, "Character picker: %zu characters aren't in its font and are hidden (%s).", s_CharView.Lacking.size(),
                 CodePage::Describe(s_CharView.Lacking, 20).c_str());
        return s_CharView;
    }

    void OpenCharPicker(uint64_t aMacro, int aLine, ImGuiID aBoxId, const ImRect& aBox)
    {
        s_CharPick       = CharPickState{};
        s_CharPick.Macro = aMacro;
        s_CharPick.Line  = aLine;
        s_CharPick.BoxId = aBoxId;
        s_CharPick.Box   = aBox;
        s_CharPick.DrawnFrame = ImGui::GetFrameCount();
        s_CharPick.Refocus = true; // so the player sees where a character goes
        s_CharPick.Place   = true;
        s_CharPick.Seen    = Hotkeys::SeenPresses(); // presses from before it opened never count
        s_CharPick.Recent  = s_CharRecent.Chars();
        s_CharPickOpen     = true;
    }

    // The message box's text, its text cursor, and a place to put that at.
    struct MessageInputData
    {
        std::string*      Text = nullptr;
        bool              Active = false; // it has the keyboard this frame
        CharPicker::Range At;
        bool              Put = false;    // move the text cursor to PutAt
        CharPicker::Range PutAt;
    };
    int MessageInputCallback(ImGuiInputTextCallbackData* aData)
    {
        auto& box = *static_cast<MessageInputData*>(aData->UserData);
        if (aData->EventFlag == ImGuiInputTextFlags_CallbackResize)
        {
            box.Text->resize(static_cast<size_t>(aData->BufTextLen));
            aData->Buf = box.Text->data();
            return 0;
        }
        if (box.Put)
        {
            aData->SelectionStart = std::min(static_cast<int>(box.PutAt.Start), aData->BufTextLen);
            aData->SelectionEnd   = std::min(static_cast<int>(box.PutAt.End), aData->BufTextLen);
            aData->CursorPos      = aData->SelectionEnd;
        }
        box.Active = true;
        const bool selected = aData->SelectionStart != aData->SelectionEnd; // else both can be old
        box.At.Start = static_cast<size_t>(selected ? aData->SelectionStart : aData->CursorPos);
        box.At.End   = static_cast<size_t>(selected ? aData->SelectionEnd : aData->CursorPos);
        return 0;
    }

    // A line's message box (its width set by the caller), which remembers its text cursor for the picker.
    void MessageInput(Line& aLine, uint64_t aMacro, int aIndex)
    {
        const ImGuiID id   = ImGui::GetID("##msg");
        const bool    here = s_CharPickOpen && s_CharPick.Macro == aMacro && s_CharPick.Line == aIndex;
        MessageInputData box{&aLine.Message};
        // ImGui keeps one text box's undo steps, by an id that every macro's line 1 shares: they
        // go when it isn't this message any more, or Ctrl+Z here would bring in another macro's text.
        if (GImGui->InputTextState.ID == id && GImGui->ActiveId != id && !s_Caret.IsFor(aMacro, aIndex, aLine.Message))
            GImGui->InputTextState.ID = 0;
        DropBrokenUndo(id);
        if (here)
        {
            s_CharPick.BoxId = id;
            if (s_CharPick.Refocus && ++s_CharPick.RefocusTries > 5) s_CharPick.Refocus = false;
            if (s_CharPick.Refocus)
            {
                if (GImGui->ActiveId != id) ImGui::SetKeyboardFocusHere(); // it has it in the next frame
                box.Put   = true;
                box.PutAt = s_Caret.In(aMacro, aIndex, aLine.Message);
            }
            // Escape in the box closes the picker (Nexus gives the key to ImGui while a text box is
            // used) and leaves the box. ImGui would also put back the text from when the box was
            // entered, which was after the last pick: what was typed since is kept instead.
            else if (GImGui->ActiveId == id && ImGui::IsKeyPressed(ImGui::GetKeyIndex(ImGuiKey_Escape), false))
            {
                ImVector<char>& initial = GImGui->InputTextState.InitialTextA;
                initial.resize(static_cast<int>(aLine.Message.size()) + 1);
                std::memcpy(initial.Data, aLine.Message.c_str(), aLine.Message.size() + 1);
                s_CharPickOpen = false;
            }
        }
        const bool changed = ImGui::InputTextWithHint("##msg", T("Message"), aLine.Message.data(), aLine.Message.capacity() + 1,
                                                      ImGuiInputTextFlags_CallbackResize | ImGuiInputTextFlags_CallbackAlways,
                                                      MessageInputCallback, &box);
        if (changed)
        {
            aLine.Message = ChatLine::ControlsToSpaces(aLine.Message); // as InputString (SEC-026)
            MarkDirty();
        }
        if (box.Active)
        {
            s_Caret.Note(aMacro, aIndex, aLine.Message, box.At.Start, box.At.End);
            if (here) s_CharPick.Refocus = false;
        }
        else if (ImGui::IsItemDeactivated()) // Escape: ImGui put the text back, and that can be undone
            s_Caret.Note(aMacro, aIndex, aLine.Message, aLine.Message.size(), aLine.Message.size());
    }

    // The picker's icon, right of the message box: an ohm sign, the usual one for special characters.
    void CharPickerButton(uint64_t aMacro, int aIndex, const ImRect& aBox)
    {
        const float  h = ImGui::GetFrameHeight();
        const bool   clicked = ImGui::InvisibleButton("##chars", ImVec2(h, h));
        const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
        const ImRect both(aBox.Min, ImVec2(std::max(aBox.Max.x, r.Max.x), std::max(aBox.Max.y, r.Max.y)));
        const bool   here = s_CharPickOpen && s_CharPick.Macro == aMacro && s_CharPick.Line == aIndex;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(r.Min, r.Max, ImGui::GetColorU32(ImGui::IsItemActive() || here ? ImGuiCol_ButtonActive
                                                           : ImGui::IsItemHovered() ? ImGuiCol_ButtonHovered : ImGuiCol_Button),
                          ImGui::GetStyle().FrameRounding);
        const ImU32 fg = ImGui::GetColorU32(ImGuiCol_Text);
        const std::string ohm = CharPicker::Utf8(0x2126);
        if (SymbolFont::Has(0x2126))
        {
            const float  size = ImGui::GetFontSize();
            const ImVec2 s    = SymbolFont::Measure(size, ohm.c_str());
            SymbolFont::Draw(dl, ImVec2(r.Min.x + (h - s.x) * 0.5f, r.Min.y + (h - s.y) * 0.5f), size, fg, ohm.c_str());
        }
        else
        {
            const ImVec2 s = ImGui::CalcTextSize("...");
            dl->AddText(ImVec2(r.Min.x + (h - s.x) * 0.5f, r.Min.y + (h - s.y) * 0.5f), fg, "...");
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", T("Special characters: opens a small window. Click a character in it to put it\n"
                                      "in this message, where the text cursor is."));
        if (here)
        {
            s_CharPick.Box        = both;
            s_CharPick.DrawnFrame = ImGui::GetFrameCount();
        }
        if (!clicked) return;
        if (here) s_CharPickOpen = false;
        else OpenCharPicker(aMacro, aIndex, ImGui::GetID("##msg"), both);
    }

    // The message box's own undo list gets the pick too, as if the character had been typed, so
    // Ctrl+Z takes it out again. When the box's memory isn't of this text, it's dropped: an old
    // undo step would garble the new text.
    void PickInUndo(ImGuiID aBoxId, const std::string& aBefore, const CharPicker::Range& aAt, uint32_t aCp, const std::string& aAfter)
    {
        ImGuiInputTextState& st = GImGui->InputTextState;
        if (aBoxId == 0 || st.ID != aBoxId) return;
        if (BoxMemoryIs(aBefore))
        {
            const char* s = aBefore.c_str();
            st.Stb.select_start = ImTextCountCharsFromUtf8(s, s + aAt.Start);
            st.Stb.select_end   = ImTextCountCharsFromUtf8(s, s + aAt.End);
            st.Stb.cursor       = st.Stb.select_end;
            const ImGuiInputTextFlags flags = st.UserFlags;
            st.UserFlags = flags | ImGuiInputTextFlags_CallbackResize; // its text may grow
            st.OnKeyPressed(static_cast<int>(aCp));
            st.UserFlags = flags;
        }
        if (!BoxMemoryIs(aAfter)) st.ID = 0;
    }

    void PickCharacter(const CharPicker::Cell& aCell, bool aFromRecent)
    {
        if (aCell.How == CharPicker::EHow::No) return;
        Node* macro = s_Tree.Find(s_CharPick.Macro);
        if (!macro || !macro->IsMacro() || s_CharPick.Line < 0 || static_cast<size_t>(s_CharPick.Line) >= macro->Lines.size()) return;
        std::string& message = macro->Lines[static_cast<size_t>(s_CharPick.Line)].Message;
        const std::string       before = message;
        const CharPicker::Range at     = s_Caret.In(macro->Id, s_CharPick.Line, message);
        const CharPicker::Range after  = CharPicker::Insert(message, at, aCell.What->Cp);
        PickInUndo(s_CharPick.BoxId, before, at, aCell.What->Cp, message);
        s_Caret.Note(macro->Id, s_CharPick.Line, message, after.Start, after.End);
        s_CharPick.Refocus      = true;
        s_CharPick.RefocusTries = 0;
        MarkDirty();

        s_CharRecent.Picked(aCell.What->Cp);
        if (!aFromRecent) s_CharPick.Recent = s_CharRecent.Chars();
        if (!Storage::SaveSetting(CharPicker::kRecentSetting, s_CharRecent.ToJson()))
            LogF(LOGL_WARNING, "The recent characters couldn't be saved.");
    }

    // The mark of a pasted character: a small dot in its cell's corner, and in the note below them.
    void PastedDot(ImDrawList* aList, const ImVec2& aCentre)
    {
        aList->AddCircleFilled(aCentre, std::max(1.5f, ImGui::GetFontSize() * 0.11f), ImGui::GetColorU32(kWarnColor), 8);
    }

    void CharTooltip(const CharPicker::Cell& aCell)
    {
        ImGui::BeginTooltip();
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, Px(8.0f, 4.0f)); // the grid around it has none
        UiFont::PushTooltipWrap();
        const float  big  = ImGui::GetFontSize() * 3.0f;
        const ImVec2 size = SymbolFont::Measure(big, aCell.Text.c_str());
        const ImVec2 pos  = ImGui::GetCursorScreenPos();
        SymbolFont::Draw(ImGui::GetWindowDrawList(), pos, big, ImGui::GetColorU32(ImGuiCol_Text), aCell.Text.c_str());
        ImGui::Dummy(ImVec2(size.x, size.y));
        ImGui::SameLine(0.0f, ImGui::GetStyle().ItemSpacing.x * 2.0f);
        ImGui::BeginGroup();
        ImGui::TextUnformatted(aCell.What->Name);
        ImGui::TextDisabled("U+%04X", static_cast<unsigned>(aCell.What->Cp));
        switch (aCell.How)
        {
        case CharPicker::EHow::Typed:
            if (aCell.Alt.empty()) ImGui::TextUnformatted(T("Typed into chat (no Alt code)"));
            else
            {
                std::string keys; // "0 1 6 9": the keys, one after another
                for (char c : aCell.Alt)
                {
                    if (!keys.empty()) keys += ' ';
                    keys += c;
                }
                ImGui::TextUnformatted(Fmt(T("Typed into chat: Alt + %s on the number pad"), keys.c_str()).c_str());
            }
            break;
        case CharPicker::EHow::Pasted: ImGui::TextUnformatted(T("Pasted into chat (no Alt code)")); break;
        case CharPicker::EHow::No:     ImGui::TextColored(kErrorColor, "%s", T("Can't be sent from this PC")); break;
        }
        ImGui::TextDisabled(T("1 of the %zu characters"), ChatLine::kMaxChatLength);
        ImGui::EndGroup();
        ImGui::PopTextWrapPos();
        ImGui::PopStyleVar();
        ImGui::EndTooltip();
    }

    // One character; true when it was clicked (the press has to start on it too).
    bool CharCell(const CharPicker::Cell& aCell, float aSide)
    {
        ImGui::PushID(static_cast<int>(aCell.What->Cp));
        const bool clicked = ImGui::InvisibleButton("##c", ImVec2(aSide, aSide));
        const bool can     = aCell.How != CharPicker::EHow::No;
        if (ImGui::IsItemVisible())
        {
            const ImVec2 min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
            const bool   hovered = ImGui::IsItemHovered();
            ImDrawList*  dl = ImGui::GetWindowDrawList();
            const ImU32  back = !can || !(hovered || ImGui::IsItemActive()) ? ImGui::GetColorU32(ImGuiCol_FrameBg, 0.35f)
                                : ImGui::GetColorU32(ImGui::IsItemActive() ? ImGuiCol_ButtonActive : ImGuiCol_ButtonHovered);
            dl->AddRectFilled(ImVec2(min.x + 1.0f, min.y + 1.0f), ImVec2(max.x - 1.0f, max.y - 1.0f), back, ImGui::GetStyle().FrameRounding);
            const float  size = aSide * 0.72f;
            const ImVec2 s    = SymbolFont::Measure(size, aCell.Text.c_str());
            SymbolFont::Draw(dl, ImVec2(min.x + (aSide - s.x) * 0.5f, min.y + (aSide - s.y) * 0.5f), size,
                             ImGui::GetColorU32(ImGuiCol_Text, can ? 1.0f : 0.30f), aCell.Text.c_str());
            if (aCell.How == CharPicker::EHow::Pasted)
                PastedDot(dl, ImVec2(max.x - aSide * 0.17f, min.y + aSide * 0.17f));
            if (hovered) CharTooltip(aCell);
        }
        ImGui::PopID();
        return clicked && can;
    }

    void DrawCharPickerBody()
    {
        const CharPicker::View& view = CharView();
        const float side   = std::floor(ImGui::GetFontSize() * 1.75f);
        const float bar    = ImGui::GetStyle().ScrollbarSize;
        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        const float pad    = ImGui::GetStyle().WindowPadding.x * 2.0f;
        // As wide as the Recent row, less on a screen too small for that.
        const int   columns = std::max(6, std::min(static_cast<int>(CharPicker::kMaxRecent),
                                                   static_cast<int>((screen.x * 0.9f - pad - bar) / side)));
        const float width   = side * static_cast<float>(columns) + bar;
        const float left    = ImGui::GetCursorPosX();
        ImGui::PushTextWrapPos(left + width);

        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(T("Special characters"));
        const float x = ImGui::GetFrameHeight();
        ImGui::SameLine(left + width - x);
        const bool close = ImGui::Button("X##close", ImVec2(x, x));
        ImGui::Separator();

        const CharPicker::Cell* picked = nullptr;
        bool fromRecent = false;
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
        ImGui::PushID("recent");
        ImGui::TextDisabled("%s", T("Recent"));
        const float rowY = ImGui::GetCursorPosY();
        int n = 0;
        for (uint32_t cp : s_CharPick.Recent)
        {
            const CharPicker::Cell* c = CharPicker::FindCell(view, cp);
            if (!c) continue;
            if (n > 0 && n < columns) ImGui::SameLine();
            if (++n > columns) break;
            if (CharCell(*c, side)) { picked = c; fromRecent = true; }
        }
        if (n == 0)
        {
            ImGui::AlignTextToFramePadding();
            ImGui::TextDisabled("%s", T("The characters you pick show here."));
        }
        ImGui::SetCursorPosY(rowY + side); // the same height with and without
        ImGui::PopID();
        ImGui::PopStyleVar();
        ImGui::Separator();

        const CharPicker::ViewTab* shown = nullptr;
        for (const CharPicker::ViewTab& tab : view.Tabs)
            if (tab.Label == CharPicker::Tabs()[s_CharTab].Label) shown = &tab;
        if (!shown && !view.Tabs.empty()) shown = &view.Tabs.front();
        UiFont::Row row; // the tabs: buttons that wrap, so every one shows at every text size
        for (const CharPicker::ViewTab& tab : view.Tabs)
        {
            const char* label = Localization::Lookup(tab.Label);
            if (&tab != &view.Tabs.front())
            {
                if (ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x + UiFont::ButtonWidth(label) <=
                    ImGui::GetWindowPos().x + left + width) ImGui::SameLine();
            }
            const bool on = &tab == shown;
            if (on) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
            ImGui::PushID(tab.Label);
            if (ImGui::Button(label))
                for (size_t i = 0; i < CharPicker::TabCount(); i++)
                    if (CharPicker::Tabs()[i].Label == tab.Label) s_CharTab = static_cast<int>(i);
            ImGui::PopID();
            if (on) ImGui::PopStyleColor();
        }

        if (s_CharPick.GridH <= 0.0f) s_CharPick.GridH = side * 8.0f;
        const float height = s_CharPick.GridH;
        ImGui::PushID(shown ? shown->Label : "none"); // each tab keeps its own scroll place
        ImGui::BeginChild("##grid", ImVec2(width, height), false, ImGuiWindowFlags_NoNav);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
        if (!shown) ImGui::TextWrapped("%s", T("The characters can't be shown: their font didn't load."));
        else
            for (const CharPicker::ViewGroup& g : shown->Groups)
            {
                if (&g != &shown->Groups.front()) ImGui::Dummy(ImVec2(0.0f, side * 0.2f));
                ImGui::TextDisabled("%s", Localization::Lookup(g.Label));
                int at = 0;
                for (const CharPicker::Cell& c : g.Cells)
                {
                    if (at++ % columns != 0) ImGui::SameLine();
                    if (CharCell(c, side)) picked = &c;
                }
            }
        ImGui::PopStyleVar();
        ImGui::EndChild();
        ImGui::PopID();

        if (s_CharViewPasted)
        {
            const float  h = ImGui::GetTextLineHeight();
            const ImVec2 p = ImGui::GetCursorScreenPos();
            PastedDot(ImGui::GetWindowDrawList(), ImVec2(p.x + h * 0.4f, p.y + h * 0.5f));
            ImGui::Dummy(ImVec2(h * 0.8f, h));
            ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
            ImGui::TextDisabled("%s", T("Pasted into chat, not typed."));
            ImGui::SameLine();
            DrawLink(T("Why?"), kPasteHelpUrl);
        }
        if (s_CharViewNo) ImGui::TextDisabled("%s", T("Greyed: can't be sent from this PC."));
        ImGui::PopTextWrapPos();

        if (picked) PickCharacter(*picked, fromRecent);
        if (close) s_CharPickOpen = false;
    }

    void DrawCharPicker()
    {
        if (!s_CharPickOpen) return;
        CharPickState& w = s_CharPick;
        // Its line isn't on the screen any more: another macro, the Raw text, the library closed.
        if (w.DrawnFrame != ImGui::GetFrameCount())
        {
            s_CharPickOpen = false;
            return;
        }
        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        if (w.Place) // under the message box and its "In chat" line, or above when there's no room; it can be dragged after
        {
            const float gap = ImGui::GetStyle().ItemSpacing.y;
            ImVec2 pos(w.Box.Min.x, w.Box.Max.y + gap * 2.0f + ImGui::GetTextLineHeight());
            const float below = screen.y - pos.y, above = w.Box.Min.y - gap;
            if (w.Size.y > below && w.Size.y > above) // no room: a lower grid (it scrolls), so the box stays in view
            {
                const float less = std::max(ImGui::GetFontSize() * 4.4f, w.GridH - (w.Size.y - std::max(below, above)));
                w.Size.y -= w.GridH - less;
                w.GridH   = less;
            }
            if (w.Size.y > below && above > below) pos.y = above - w.Size.y;
            pos.x = std::max(0.0f, std::min(pos.x, screen.x - w.Size.x));
            pos.y = std::max(0.0f, std::min(pos.y, screen.y - w.Size.y));
            ImGui::SetNextWindowPos(pos, ImGuiCond_Always);
            if (w.Size.x > 0.0f) w.Place = false; // the first frame only measures (ImGui hides it)
        }
        ImGui::SetNextWindowBgAlpha(1.0f); // it covers the editor's text, which would show through
        const bool drawn = ImGui::Begin(Ui::kCharPickerWindowName, nullptr,
                                        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar |
                                        ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_AlwaysAutoResize |
                                        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav);
        ImGuiWindow* self = ImGui::GetCurrentWindow();
        // The library comes to the front each time its message box gets the keyboard back.
        const ImGuiWindow* library = ImGui::FindWindowByName(Ui::kMainWindowName);
        for (int i = GImGui->Windows.Size - 1; i >= 0 && GImGui->Windows[i] != self; i--)
            if (GImGui->Windows[i] == library)
            {
                ImGui::BringWindowToDisplayFront(self);
                break;
            }
        if (drawn) DrawCharPickerBody();
        const bool hovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_RootAndChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByPopup |
                                                    ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
        ImGui::End();
        if (w.Place) w.Size = ImGui::CalcWindowNextAutoFitSize(self); // what it needs, before it's first seen

        // A click anywhere but here and on its own message box closes it, one on the game world too
        // (only our hook sees that). So does an Escape that only the hook saw.
        const Hotkeys::Seen seen = Hotkeys::SeenPresses();
        const bool clicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left) || ImGui::IsMouseClicked(ImGuiMouseButton_Right) ||
                             ImGui::IsMouseClicked(ImGuiMouseButton_Middle) || seen.Clicks != w.Seen.Clicks;
        const bool escape  = seen.Escapes != w.Seen.Escapes;
        w.Seen = seen;
        if (escape || (clicked && !hovered && !w.Box.Contains(ImGui::GetIO().MousePos))) s_CharPickOpen = false;
    }

    // --- A message with its real symbols ---------------------------------------------------------
    // The text sizes' fonts have few of the characters above and show a "?" for the rest, also in
    // the message box (ImGui draws a text box in one font). Under such a line the message is shown
    // again, with the picker's font for what the other lacks.

    bool NeedsSymbols(const std::string& aText)
    {
        if (aText.size() > ChatLine::kMaxChatLength * 4) return false; // too long to send: already marked
        const ImFont* font = ImGui::GetFont();
        for (size_t i = 0; i < aText.size();)
        {
            if (static_cast<unsigned char>(aText[i]) < 0x80) { i++; continue; }
            uint32_t cp = 0;
            i += ChatLine::CodePointAt(aText, i, cp);
            if (cp <= 0xFFFF && !font->FindGlyphNoFallback(static_cast<ImWchar>(cp)) && SymbolFont::Has(cp)) return true;
        }
        return false;
    }

    // Text in one or more colours, each character in the font that has it, wrapped at a width (at a
    // space where there is one). Worked out by LayOutText, drawn by DrawTextLayout.
    TextLayout LayOutText(const std::string& aText, const std::vector<ColourRun>& aRuns, float aSize, float aRoom)
    {
        const ImFont* font = ImGui::GetFont();
        struct Glyph { size_t At, Len; float X, W; int Row; bool Symbol; uint32_t Colour; };
        std::vector<Glyph> glyphs;
        TextLayout out;
        float  x    = 0.0f;
        int    rowN = 0;
        size_t word = 0; // the first character of the word being laid out
        size_t run  = 0;
        for (size_t i = 0; i < aText.size();)
        {
            uint32_t cp = 0;
            const size_t len = std::max<size_t>(1, ChatLine::CodePointAt(aText, i, cp));
            const bool symbol = cp >= 0x80 && cp <= 0xFFFF && !font->FindGlyphNoFallback(static_cast<ImWchar>(cp)) && SymbolFont::Has(cp);
            const char* s = aText.data() + i;
            const float w = symbol ? SymbolFont::Measure(aSize, s, s + len).x : font->CalcTextSizeA(aSize, FLT_MAX, 0.0f, s, s + len).x;
            if (cp != ' ' && x + w > aRoom && x > 0.0f)
            {
                rowN++;
                x = 0.0f;
                if (word < glyphs.size() && glyphs[word].X > 0.0f) // the whole word moves down
                    for (size_t g = word; g < glyphs.size(); g++)
                    {
                        glyphs[g].Row = rowN;
                        glyphs[g].X   = x;
                        x += glyphs[g].W;
                    }
            }
            while (run < aRuns.size() && i >= aRuns[run].End) run++;
            glyphs.push_back({i, len, x, w, rowN, symbol, run < aRuns.size() ? aRuns[run].Colour : 0});
            x += w;
            out.Width = std::max(out.Width, x);
            if (cp == ' ') word = glyphs.size();
            i += len;
        }
        for (const Glyph& g : glyphs) // characters next to each other that look the same are drawn together
        {
            if (!out.Pieces.empty())
            {
                TextLayout::Piece& p = out.Pieces.back();
                if (p.Row == g.Row && p.Symbol == g.Symbol && p.Colour == g.Colour)
                {
                    p.Len += g.Len;
                    continue;
                }
            }
            out.Pieces.push_back({g.At, g.Len, g.X, g.Row, g.Symbol, g.Colour});
        }
        out.Rows = rowN + 1;
        return out;
    }

    // aColour: for every run when aRunColours is false; else each run's 0xRRGGBB.
    void DrawTextLayout(const TextLayout& aLayout, const std::string& aText, const ImVec2& aPos, float aSize, ImU32 aColour, bool aRunColours)
    {
        ImFont*       font    = ImGui::GetFont();
        ImDrawList*   dl      = ImGui::GetWindowDrawList();
        const ImFont* symbols = SymbolFont::Get();
        // The same baseline for both fonts.
        const float drop = symbols ? font->Ascent * aSize / font->FontSize - symbols->Ascent * aSize / symbols->FontSize : 0.0f;
        for (const TextLayout::Piece& p : aLayout.Pieces)
        {
            const ImU32  c = aRunColours ? ImGui::GetColorU32(ImVec4(static_cast<float>((p.Colour >> 16) & 0xFF) / 255.0f,
                                                                     static_cast<float>((p.Colour >> 8) & 0xFF) / 255.0f,
                                                                     static_cast<float>(p.Colour & 0xFF) / 255.0f, 1.0f))
                                         : aColour;
            const char*  s = aText.data() + p.At;
            const ImVec2 at(aPos.x + p.X, aPos.y + aSize * static_cast<float>(p.Row));
            if (p.Symbol) SymbolFont::Draw(dl, ImVec2(at.x, at.y + drop), aSize, c, s, s + p.Len);
            else dl->AddText(font, aSize, at, c, s, s + p.Len);
        }
    }

    // Wraps at the content's right edge.
    void SymbolText(const std::string& aText, ImU32 aColour)
    {
        const float      size   = ImGui::GetFontSize();
        const float      room   = std::max(size * 4.0f, ImGui::GetContentRegionAvail().x);
        const TextLayout layout = LayOutText(aText, {}, size, room);
        DrawTextLayout(layout, aText, ImGui::GetCursorScreenPos(), size, aColour, false);
        ImGui::Dummy(ImVec2(std::min(layout.Width, room), size * static_cast<float>(layout.Rows)));
    }

    // Under a line's message box, when that box can't show all of it.
    void SymbolLine(const std::string& aMessage)
    {
        if (!NeedsSymbols(aMessage)) return;
        ImGui::TextDisabled("%s", T("In chat:"));
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", T("The box above shows a \"?\" for characters its font doesn't have.\n"
                                      "They're sent as they are here."));
        ImGui::SameLine();
        SymbolText(aMessage, ImGui::GetColorU32(ImGuiCol_Text));
    }

    // --- Preview -------------------------------------------------------------------------------

    bool SameLines(const std::vector<Line>& a, const std::vector<Line>& b)
    {
        if (a.size() != b.size()) return false;
        for (size_t i = 0; i < a.size(); i++)
            if (a[i].Channel != b[i].Channel || a[i].Message != b[i].Message || a[i].WhisperTo != b[i].WhisperTo ||
                a[i].SquadBroadcast != b[i].SquadBroadcast || a[i].UnknownChannel != b[i].UnknownChannel) return false;
        return true;
    }

    void MakePreview(const Node& aMacro)
    {
        s_Preview = {};
        const std::vector<Line>& lines = MessageOf(aMacro).Lines;
        const SendPlan::Plan plan = Sender::Preview(lines);
        if (!plan.Error.empty())
        {
            ShowError(Fmt(T("Clicked Preview for \"%s\" (nothing was sent)"), aMacro.Name.c_str()), plan.Error);
            return;
        }
        s_Preview.MacroId = aMacro.Id;
        s_Preview.Lines   = lines;
        for (SendPlan::Typed& t : SendPlan::Describe(plan, lines)) s_Preview.Shown.push_back({std::move(t), {}, {}, {}});
        for (const Line& l : lines)
            if (Placeholders::HasPlaceholders(l.Message) || Placeholders::HasPlaceholders(l.WhisperTo))
                s_Preview.HasPlaceholders = true;
    }

    // Under Send now while it matches the macro's current lines; gone after an edit or Close. Each
    // line as chat shows it, with what's typed for it small and grey under it, on a dark panel (the
    // chat's colours are made for the game's dark chat box, and a theme's window can be light).
    void DrawPreview(const Node& aMacro)
    {
        PreviewState& p = s_Preview;
        if (p.MacroId != aMacro.Id) return;
        const Node& message = MessageOf(aMacro);
        if (!SameLines(p.Lines, message.Lines))
        {
            p = {};
            return;
        }
        ImGui::BeginGroup();
        ImGui::TextDisabled("%s", T("Preview: how it reads in chat, with what's typed in grey under it (nothing was sent)"));
        if (message.RandomLine) ImGui::TextDisabled("%s", T("One of these lines is sent, picked at random."));

        const float size  = ImGui::GetFontSize();
        const float small = std::max(std::floor(size * 0.85f), std::min(size, 13.0f)); // never too small to read
        const float pad   = std::floor(size * 0.5f), indent = std::floor(size), gap = std::floor(size * 0.4f);
        const float width = std::max(size * 8.0f, ImGui::GetContentRegionAvail().x);
        const float room  = width - pad * 2.0f;
        const void* font  = ImGui::GetFont();
        if (p.You != T("You")) // new, or the language changed
        {
            p.You = T("You");
            for (PreviewLine& l : p.Shown) l.Look = ChatLook::Build(l.Typed);
            p.Font = nullptr;
        }
        if (p.Font != font || p.FontGen != SymbolFont::Gen() || p.Size != size || p.Room != room)
        {
            p.Font = font;
            p.FontGen = SymbolFont::Gen();
            p.Size = size;
            p.Room = room;
            for (PreviewLine& l : p.Shown)
            {
                l.Chat  = LayOutText(l.Look.Text, l.Look.Runs, size, room);
                l.Under = LayOutText(l.Look.Typed, {}, small, room - indent);
            }
        }
        if (!p.Shown.empty())
        {
            float height = pad * 2.0f - gap;
            for (const PreviewLine& l : p.Shown)
                height += size * static_cast<float>(l.Chat.Rows) + small * static_cast<float>(l.Under.Rows) + gap;
            const ImVec2 start = ImGui::GetCursorScreenPos();
            ImGui::GetWindowDrawList()->AddRectFilled(start, ImVec2(start.x + width, start.y + height),
                                                      ImGui::GetColorU32(ImVec4(0.06f, 0.07f, 0.08f, 0.85f)), Px(3.0f));
            ImGui::Dummy(ImVec2(width, height));
            const bool hovered = ImGui::IsItemHovered();
            const ImU32 grey = ImGui::GetColorU32(ImVec4(0.62f, 0.62f, 0.62f, 1.0f));
            float y = start.y + pad;
            for (const PreviewLine& l : p.Shown)
            {
                const float top = y;
                DrawTextLayout(l.Chat, l.Look.Text, ImVec2(start.x + pad, y), size, 0, true);
                y += size * static_cast<float>(l.Chat.Rows);
                DrawTextLayout(l.Under, l.Look.Typed, ImVec2(start.x + pad + indent, y), small, grey, false);
                y += small * static_cast<float>(l.Under.Rows);
                const float mouse = ImGui::GetIO().MousePos.y;
                if (hovered && mouse >= top && mouse < y)
                {
                    const char* channel = l.Typed.Broadcast ? T("Squad broadcast") : Localization::Lookup(ChannelLabel(l.Look.Channel));
                    if (l.Look.Kind == ChatLook::EKind::Unknown)
                        ImGui::SetTooltip(T("Line %zu: a chat command"), l.Typed.Line + 1);
                    else
                        ImGui::SetTooltip(T("Line %zu: %s"), l.Typed.Line + 1, channel);
                }
                y += gap;
            }
        }
        if (p.HasPlaceholders)
            ImGui::TextDisabled("%s", T("Placeholders are filled in again when it's sent ({random} and the time can differ)."));
        if (ImGui::SmallButton(T("Close preview"))) p = {};
        ImGui::EndGroup();
    }

    // Dragging a line by its handle: which macro and which line (only dropped in the same macro).
    constexpr const char* kLinePayload = "CHATMSG_LINE";
    struct LineDrag { uint64_t Macro; int Index; };
    std::string s_LineHint, s_LineHintNext; // "Above line 3", as s_DragHint for the tree

    // One row per line: grab handle, number, channel (a Whisper's recipient or a Squad line's
    // Broadcast box next to it), message, special characters, character count, up/down and remove. The message box
    // takes what's left of the row; on a narrow pane (or with big text) it gets a row of its own.
    void DrawLinesEditor(Node& aMacro)
    {
        auto& lines = aMacro.Lines;
        int moveFrom = -1, moveTo = -1, removeAt = -1, splitAt = -1, replaceAt = -1;
        int dragFrom = -1, dragTo = -1; // a line dropped by its handle: taken out at dragFrom, put in before dragTo
        const float sp     = ImGui::GetStyle().ItemSpacing.x;
        const float frame  = ImGui::GetFrameHeight();
        const float countW = UiFont::TextWidth("~000/000");
        const float tailW  = frame + sp + countW + sp + frame + 2.0f + frame + sp + frame; // characters, count, up, down, remove
        const int count = static_cast<int>(lines.size());

        for (int i = 0; i < count; i++)
        {
            Line& l = lines[static_cast<size_t>(i)];
            ImGui::PushID(i);
            const float left   = ImGui::GetCursorScreenPos().x;
            const float right  = left + ImGui::GetContentRegionAvail().x;
            const float rowTop = ImGui::GetCursorScreenPos().y;

            UiFont::Row row;
            ImGui::AlignTextToFramePadding();
            // The grab handle: drag the line to another place (the arrows at the end still work).
            GripHandle("##grip", frame, count > 1);
            if (ImGui::IsItemHovered() && !ImGui::GetDragDropPayload() && count > 1) ImGui::SetTooltip("%s", T("Drag to move this line"));
            if (count > 1 && ImGui::BeginDragDropSource())
            {
                const LineDrag d{aMacro.Id, i};
                ImGui::SetDragDropPayload(kLinePayload, &d, sizeof(d));
                UiFont::PushTooltipWrap();
                ImGui::Text(T("Line %d:"), i + 1);
                DrawLinePreview(l);
                if (!s_LineHint.empty()) ImGui::TextDisabled("%s", s_LineHint.c_str());
                ImGui::PopTextWrapPos();
                ImGui::EndDragDropSource();
            }
            ImGui::SameLine();
            ImGui::TextDisabled("%d", i + 1);
            row.Next(Px(100.0f));
            ImGui::SetNextItemWidth(Px(100.0f));
            if (ChannelCombo("##channel", l.Channel, l.UnknownChannel)) { l.UnknownChannel.clear(); MarkDirty(); }
            if (l.Channel == EChannel::Whisper)
            {
                row.Next(Px(110.0f));
                ImGui::SetNextItemWidth(Px(110.0f));
                if (InputString("##to", T("Recipient"), l.WhisperTo)) MarkDirty();
                if (ImGui::IsItemHovered()) ImGui::SetTooltip(T("Character or account name to whisper."));
            }
            else if (l.Channel == EChannel::Squad)
            {
                row.Next(UiFont::CheckboxWidth(T("Broadcast")));
                if (ImGui::Checkbox(T("Broadcast"), &l.SquadBroadcast)) MarkDirty();
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip(T("Send as a squad broadcast. Only works while you're the commander;\n"
                                      "otherwise it's sent as a normal squad message."));
            }

            float msgW = right - (ImGui::GetItemRectMax().x + sp) - sp - tailW;
            if (msgW >= Px(120.0f)) ImGui::SameLine();
            else msgW = std::max(Px(60.0f), right - left - sp - tailW);
            ImGui::SetNextItemWidth(msgW);
            if (i == 0 && s_FocusLineMacro == aMacro.Id)
            {
                if (ImGui::GetFrameCount() - s_FocusLineFrame <= 5) ImGui::SetKeyboardFocusHere();
                s_FocusLineMacro = 0;
            }
            MessageInput(l, aMacro.Id, i);
            const ImRect msgBox(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
            ImGui::SameLine();
            CharPickerButton(aMacro.Id, i, msgBox);
            ImGui::SameLine();
            LengthLabel(l);
            // The arrows line up whatever the count's width.
            ImGui::SameLine(0.0f, sp + std::max(0.0f, countW - ImGui::GetItemRectSize().x));
            if (ImGui::ArrowButton("##up", ImGuiDir_Up) && i > 0) { moveFrom = i; moveTo = i - 1; }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(T("Move this line up"));
            ImGui::SameLine(0.0f, 2.0f);
            if (ImGui::ArrowButton("##down", ImGuiDir_Down) && i + 1 < count) { moveFrom = i; moveTo = i + 1; }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(T("Move this line down"));
            ImGui::SameLine();
            if (ImGui::Button("X##remove", ImVec2(frame, frame))) removeAt = i;
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(T("Remove this line"));

            SymbolLine(l.Message);
            const size_t len = ChatLine::Utf16Length(ChatLine::TypedText(l));
            if (ChatLine::LengthLevel(len) == ChatLine::ELengthLevel::Over)
            {
                ImGui::TextColored(kErrorColor, T("Over %zu characters: this line won't be sent."), ChatLine::kMaxChatLength);
                // Offer to split it at a word break (ChatLine::SplitLong; applied after the loop).
                Line first, second;
                // One line at random: the two halves would be two choices, so half a message could
                // go. Shorten it instead.
                if (aMacro.RandomLine)
                    ImGui::TextDisabled(T("Shorten it: this macro sends one line at random, so it can't be split into two."));
                else if (ChatLine::SplitLong(l, first, second))
                {
                    if (lines.size() < kMaxLinesPerMacro)
                    {
                        if (ImGui::Button(T("Split into two lines"))) splitAt = i;
                        if (ImGui::IsItemHovered())
                            ImGui::SetTooltip(T("Moves the end of the message to a new line under this one, on the same channel.\n"
                                              "It breaks at a space, never inside { } or [ ]."));
                    }
                    else
                    {
                        ImGui::TextDisabled(T("To split it, make room: a macro can have at most %zu lines."), kMaxLinesPerMacro);
                    }
                }
            }
            if (LineWarnings(l, aMacro.Id)) replaceAt = i;

            // The whole row is a drop target: the top half puts the dragged line above it, the
            // bottom half below it. No marker where it wouldn't move.
            const float rowBottom = ImGui::GetCursorScreenPos().y;
            if (const ImGuiPayload* peek = ImGui::GetDragDropPayload();
                peek && peek->IsDataType(kLinePayload) && peek->DataSize == sizeof(LineDrag) &&
                ImGui::BeginDragDropTargetCustom(ImRect(left, rowTop, right, rowBottom), ImGui::GetID("##linedrop")))
            {
                LineDrag d{};
                std::memcpy(&d, peek->Data, sizeof(d));
                const bool above = ImGui::GetMousePos().y < (rowTop + rowBottom) * 0.5f;
                const int  to    = above ? i : i + 1;
                if (d.Macro == aMacro.Id && d.Index >= 0 && d.Index < count && to != d.Index && to != d.Index + 1)
                {
                    if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload(kLinePayload, ImGuiDragDropFlags_AcceptBeforeDelivery |
                                                                                           ImGuiDragDropFlags_AcceptNoDrawDefaultRect))
                    {
                        const float half = ImGui::GetStyle().ItemSpacing.y * 0.5f;
                        DrawDropLine(left, right, above ? rowTop - half : rowBottom - half);
                        s_LineHintNext = Fmt(above ? T("Above line %d") : T("Below line %d"), i + 1);
                        if (p->IsDelivery()) { dragFrom = d.Index; dragTo = to; }
                    }
                }
                ImGui::EndDragDropTarget();
            }
            ImGui::PopID();
        }
        s_LineHint = std::move(s_LineHintNext);
        s_LineHintNext.clear();

        // Apply after the loop so the vector isn't changed while it's being drawn.
        if (removeAt >= 0) { lines.erase(lines.begin() + removeAt); MarkDirty(); }
        else if (dragFrom >= 0 && dragFrom < static_cast<int>(lines.size()) && dragTo >= 0 && dragTo <= static_cast<int>(lines.size()))
        {
            Line moved = std::move(lines[static_cast<size_t>(dragFrom)]);
            lines.erase(lines.begin() + dragFrom);
            lines.insert(lines.begin() + (dragTo > dragFrom ? dragTo - 1 : dragTo), std::move(moved));
            MarkDirty();
        }
        else if (moveFrom >= 0) { std::swap(lines[static_cast<size_t>(moveFrom)], lines[static_cast<size_t>(moveTo)]); MarkDirty(); }
        else if (replaceAt >= 0 && replaceAt < static_cast<int>(lines.size()))
        {
            if (ReplaceRefused(lines[static_cast<size_t>(replaceAt)])) MarkDirty();
        }
        else if (splitAt >= 0 && lines.size() < kMaxLinesPerMacro)
        {
            Line first, second;
            if (ChatLine::SplitLong(lines[static_cast<size_t>(splitAt)], first, second))
            {
                lines[static_cast<size_t>(splitAt)] = std::move(first);
                lines.insert(lines.begin() + splitAt + 1, std::move(second));
                MarkDirty();
            }
        }

        if (lines.size() < kMaxLinesPerMacro)
        {
            if (ImGui::Button(T("Add line"), ImVec2(-1.0f, 0.0f)))
            {
                Line l;
                if (!lines.empty()) { l.Channel = lines.back().Channel; l.WhisperTo = lines.back().WhisperTo; }
                lines.push_back(std::move(l));
                MarkDirty();
            }
        }
        else
        {
            ImGui::TextDisabled(T("A macro can have at most %zu lines."), kMaxLinesPerMacro);
        }
    }

    void DrawRawEditor(Node& aMacro)
    {
        // Raw text has no way to write a newer version's channel: editing it here would turn that
        // line into a current-channel line.
        if (MacroTree::HasUnknownChannel(aMacro))
        {
            ImGui::TextColored(kErrorColor, T("A line's channel is from a newer version of the addon, which raw text can't show. "
                                              "To edit this macro, pick Lines under Edit the lines as, in the Advanced section."));
            return;
        }
        if (s_RawForId != aMacro.Id)
        {
            s_RawText  = ChatLine::SerializeRaw(aMacro.Lines);
            s_RawForId = aMacro.Id;
        }

        ImGui::TextDisabled(T("One message per row, typed as in game:"));
        ImGui::TextDisabled(T("/s hello   /w [Name] hi   /d ! broadcast   /g3 guild 3"));
        const float height = ImGui::GetTextLineHeightWithSpacing() * 8.0f;
        if (InputStringMultiline("##raw", s_RawText, ImVec2(-1.0f, height)))
        {
            // Lines follow the text as you type; the text itself is left exactly as typed.
            aMacro.Lines = ChatLine::ParseRaw(s_RawText);
            if (aMacro.Lines.size() > kMaxLinesPerMacro) aMacro.Lines.resize(kMaxLinesPerMacro);
            MarkDirty();
        }

        ImGui::Spacing();
        ImGui::TextDisabled(T("Will send:"));
        if (aMacro.Lines.empty()) ImGui::TextDisabled(T("(nothing)"));
        int replaceAt = -1;
        for (size_t i = 0; i < aMacro.Lines.size(); i++)
        {
            const Line& l = aMacro.Lines[i];
            ImGui::PushID(static_cast<int>(i));
            ImGui::TextColored(ChannelColorVec(l.Channel), "[%s]", Localization::Lookup(ChannelLabel(l.Channel)));
            ImGui::SameLine();
            if (l.Channel == EChannel::Whisper && !l.WhisperTo.empty())
            {
                ImGui::TextColored(ChannelColorVec(l.Channel), T("to %s:"), l.WhisperTo.c_str());
                ImGui::SameLine();
            }
            if (l.Channel == EChannel::Squad && l.SquadBroadcast)
            {
                ImGui::TextColored(ChannelColorVec(l.Channel), "%s", T("(broadcast)"));
                ImGui::SameLine();
            }
            LengthLabel(l);
            ImGui::SameLine();
            if (NeedsSymbols(l.Message)) SymbolText(l.Message, ImGui::GetColorU32(ImGuiCol_Text));
            else ImGui::TextWrapped("%s", l.Message.c_str());
            if (LineWarnings(l, aMacro.Id)) replaceAt = static_cast<int>(i);
            ImGui::PopID();
        }
        // Applied after the loop; the raw text is rebuilt from the lines.
        if (replaceAt >= 0 && replaceAt < static_cast<int>(aMacro.Lines.size()) &&
            ReplaceRefused(aMacro.Lines[static_cast<size_t>(replaceAt)]))
        {
            s_RawForId = 0;
            MarkDirty();
        }
        if (aMacro.Lines.size() >= kMaxLinesPerMacro)
            ImGui::TextColored(kWarnColor, T("Only the first %zu lines are kept."), kMaxLinesPerMacro);
    }

    // --- Link files ---------------------------------------------------------------------------
    // A macro can be kept in step with a .txt file (src/LinkSync.*). The files are checked every
    // second on the render thread, a couple per frame, outside the tree drawing; only a changed
    // file is read.

    constexpr double kLinkSyncEverySec = 1.0;
    constexpr char   kLinkMissing[]    = TX("The file isn't there. Changes aren't saved to it until it's back or recreated.");

    std::unordered_map<uint64_t, LinkSync::State> s_LinkStates;
    std::unordered_map<uint64_t, std::string>     s_LinkProblems; // what's wrong with a link, for the editor
    double      s_NextLinkSync = 0.0;
    constexpr size_t kLinksPerFrame = 2; // linked macros checked per frame (SyncLinks)
    std::vector<Node*> s_LinkRound;        // this round's linked macros
    size_t             s_LinkRoundAt  = 0; // the next one to check
    uint64_t           s_LinkRoundGen = 0; // s_TreeGen when the round was listed
    std::string s_LinkPath;          // the path being typed in the editor
    uint64_t    s_LinkPathFor = 0;   // which macro s_LinkPath belongs to

    int64_t FileMtime(const std::filesystem::path& aFile, bool& aExists)
    {
        std::error_code ec;
        aExists = std::filesystem::is_regular_file(aFile, ec);
        if (!aExists) return 0;
        const auto t = std::filesystem::last_write_time(aFile, ec);
        return ec ? 0 : static_cast<int64_t>(t.time_since_epoch().count());
    }

    bool ReadLinkFile(const std::filesystem::path& aFile, std::string& aText, std::string& aError)
    {
        std::error_code ec;
        const auto size = std::filesystem::file_size(aFile, ec);
        if (ec) { aError = T("the file couldn't be read."); return false; }
        if (size > LinkSync::kMaxFileBytes) { aError = T("the file is too big (over 256 KB)."); return false; }
        std::ifstream in(aFile, std::ios::binary);
        if (!in) { aError = T("the file couldn't be opened (is another program locking it?)."); return false; }
        aText.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        if (aText.size() >= 3 && aText.compare(0, 3, "\xEF\xBB\xBF") == 0) aText.erase(0, 3); // UTF-8 BOM
        return true;
    }

    // Writes the macro's lines to its file and records the result as the agreed state.
    bool WriteLinkFile(const Node& aMacro, const std::filesystem::path& aFile, LinkSync::State& aState)
    {
        std::error_code ec;
        std::filesystem::create_directories(aFile.parent_path(), ec);
        if (!Storage::WriteText(aFile, LinkSync::FileText(aMacro.Lines))) return false;
        bool exists = false;
        aState.Known = true;
        aState.Mtime = FileMtime(aFile, exists);
        aState.Text  = ChatLine::SerializeRaw(aMacro.Lines);
        return true;
    }

    void CollectLinked(Node& aFolder, std::vector<Node*>& aOut)
    {
        for (auto& c : aFolder.Children)
        {
            if (c->IsFolder()) CollectLinked(*c, aOut);
            else if (!c->LinkFile.empty()) aOut.push_back(c.get());
        }
    }

    // Every linked macro, in tree order: the library, Chains, Scheduled, Schedule Chains.
    void ListLinked(std::vector<Node*>& aOut)
    {
        aOut.clear();
        CollectLinked(s_Tree.Root(), aOut);
        CollectLinked(s_Tree.Chains(), aOut);
        CollectLinked(s_Tree.Scheduled(), aOut);
        CollectLinked(s_Tree.ScheduleChains(), aOut);
    }

    // A link path that CheckPath refuses (only one loaded from macros.json or a backup: typed
    // paths are checked when linked): why, for the editor. "" if it's fine (SEC-048).
    std::string RefusedLinkProblem(const std::string& aPath)
    {
        const std::string bad = LinkSync::CheckPath(aPath);
        if (bad.empty()) return {};
        return Fmt(T("This link can't be used, so it isn't kept in step and can't be opened: %s Unlink it, then link a file again."), bad.c_str());
    }

    // Checks one linked macro against its file (and writes or loads it when one side changed).
    void SyncOne(Node* m, const std::filesystem::path& aDir)
    {
        if (m->LinkFile.empty()) return; // unlinked since the round began
        // A loaded path the addon refuses (a network share, not a .txt) is kept but never
        // touched: no stat, read or write (SEC-048).
        const std::string refused = RefusedLinkProblem(m->LinkFile);
        if (!refused.empty())
        {
            s_LinkStates.erase(m->Id);
            s_LinkProblems[m->Id] = refused;
            return;
        }
        // Its file is raw text, which can't hold a newer version's channel: syncing would turn
        // that line into a current-channel line. Paused until the line gets another channel.
        const std::filesystem::path file = LinkSync::Resolve(aDir, m->LinkFile);
        LinkSync::State& st = s_LinkStates[m->Id];
        if (MacroTree::HasUnknownChannel(*m))
        {
            // The file as it is now counts as agreed: when the line gets a channel again, the
            // macro's edits go to the file instead of the file replacing them (a first sync
            // would load the file). A later change to the file still wins, as always.
            if (!st.Known)
            {
                bool exists = false;
                st.Mtime = FileMtime(file, exists);
                st.Text  = ChatLine::SerializeRaw(m->Lines);
                st.Known = exists;
            }
            s_LinkProblems[m->Id] = T("Not kept in step with its file: a line's channel is from a newer version of the addon.");
            return;
        }
        const LinkSync::State before = st;
        LinkSync::File view;
        view.Mtime = FileMtime(file, view.Exists);
        view.Read  = [&file](std::string& aText, std::string& aError) { return ReadLinkFile(file, aText, aError); };

        const LinkSync::Outcome o = LinkSync::Sync(st, m->Lines, view);
        std::string problem;
        if (o.Missing) problem = T(kLinkMissing);
        else if (!o.Error.empty()) problem = Fmt(T("The file can't be read: %s"), o.Error.c_str());
        else if (o.LoadMacro)
        {
            m->Lines = o.Lines;
            if (s_RawForId == m->Id) s_RawForId = 0;
            MarkDirty();
        }
        else if (o.WriteFile)
        {
            if (WriteLinkFile(*m, file, st)) {}
            else
            {
                st = before; // try again next time
                problem = T("The file couldn't be written. Check the Nexus log.");
            }
        }
        if (problem.empty() && !o.Warning.empty()) problem = o.Warning;
        if (problem.empty()) s_LinkProblems.erase(m->Id);
        else s_LinkProblems[m->Id] = problem;
    }

    // A round starts every second: it lists the linked macros, then checks a few of them each
    // frame (kLinksPerFrame), so many links never stall one frame on file checks. aNow checks
    // them all at once (unload, linking a macro, turning Advanced options on).
    void SyncLinks(bool aNow)
    {
        if (!s_AdvancedOn) return; // paused; the agreed states are kept for when it's back on
        // The listed pointers are only good while the library is unchanged: list them again if it
        // changed, and go on from the same place (typing in a macro changes it every few frames).
        if (s_LinkRoundGen != s_TreeGen)
        {
            ListLinked(s_LinkRound);
            s_LinkRoundGen = s_TreeGen;
            s_LinkRoundAt  = std::min(s_LinkRoundAt, s_LinkRound.size());
        }
        // The clock only schedules the next regular round, a second after this one. Unloading
        // never reads it: Ui::Shutdown calls this outside a frame (SEC-050).
        bool newRound = aNow;
        if (aNow && !s_Unloading) s_NextLinkSync = ImGui::GetTime() + kLinkSyncEverySec;
        if (!aNow && s_LinkRoundAt >= s_LinkRound.size())
        {
            const double now = ImGui::GetTime();
            if (now >= s_NextLinkSync)
            {
                s_NextLinkSync = now + kLinkSyncEverySec;
                newRound = true;
            }
        }
        if (newRound)
        {
            ListLinked(s_LinkRound);
            s_LinkRoundGen = s_TreeGen;
            s_LinkRoundAt  = 0;
            // Forget macros that were unlinked or deleted.
            std::unordered_set<uint64_t> ids;
            for (const Node* n : s_LinkRound) ids.insert(n->Id);
            for (auto it = s_LinkStates.begin(); it != s_LinkStates.end();)
                it = ids.count(it->first) ? std::next(it) : s_LinkStates.erase(it);
        }
        if (s_LinkRoundAt >= s_LinkRound.size()) return;
        const std::filesystem::path dir = Storage::AddonDir();
        if (dir.empty()) { s_LinkRoundAt = s_LinkRound.size(); return; }
        const size_t until = aNow ? s_LinkRound.size() : std::min(s_LinkRound.size(), s_LinkRoundAt + kLinksPerFrame);
        while (s_LinkRoundAt < until)
        {
            Node* m = s_LinkRound[s_LinkRoundAt++];
            SyncOne(m, dir);
            // A file loaded into its macro (MarkDirty) only changed that macro's lines: the list holds.
            s_LinkRoundGen = s_TreeGen;
        }
    }

    void LinkMacro(Node& aMacro, const std::string& aPath)
    {
        const std::string action = Fmt(T("Linked \"%s\" to the file \"%s\""), aMacro.Name.c_str(), aPath.c_str());
        const std::string bad = LinkSync::CheckPath(aPath);
        if (!bad.empty()) { ShowError(action, bad); return; }
        // A text file can't hold a newer version's channel: it would become a current-channel line.
        if (MacroTree::HasUnknownChannel(aMacro))
        {
            ShowError(action, T("A line's channel is from a newer version of the addon, which a text file can't hold. Pick a channel for it first."));
            return;
        }
        const std::filesystem::path dir = Storage::AddonDir();
        if (dir.empty()) { ShowError(action, T("The addon folder isn't available.")); return; }
        const std::filesystem::path file = LinkSync::Resolve(dir, aPath);
        std::vector<Node*> linked;
        ListLinked(linked);
        for (const Node* other : linked) // two macros writing one file would fight
            if (other != &aMacro && LinkSync::SamePath(LinkSync::Resolve(dir, other->LinkFile), file))
            {
                ShowError(action, Fmt(T("\"%s\" is already linked to that file."), other->Name.c_str()));
                return;
            }

        LinkSync::State st;
        bool exists = false;
        FileMtime(file, exists);
        std::string text, error;
        if (exists && !ReadLinkFile(file, text, error))
        {
            ShowError(action, Fmt(T("That file can't be used: %s"), error.c_str())); // never overwrite a file we couldn't read
            return;
        }
        const bool hasLines = exists && !ChatLine::ParseRaw(text).empty();
        if (!hasLines)
        {
            // No file yet (or an empty one): it's made from the macro.
            if (!WriteLinkFile(aMacro, file, st))
            {
                ShowError(action, T("The file couldn't be created. Check the path and the Nexus log."));
                return;
            }
            SetInfo(T("Linked. The file was created from the macro's lines."));
        }
        else SetInfo(T("Linked. The macro now has the file's lines."));
        // An existing file with lines wins: the first sync (State not known yet) loads it.

        const size_t first = aPath.find_first_not_of(" \t");
        aMacro.LinkFile = aPath.substr(first, aPath.find_last_not_of(" \t") - first + 1);
        s_LinkStates[aMacro.Id] = st;
        s_LinkProblems.erase(aMacro.Id);
        s_LinkPath.clear();
        MarkDirty();
        SyncLinks(true);
    }

    // Open file: the path is checked again right before Windows gets it, and only a .txt is
    // opened (ShellExecute "open" runs a program if it's given one: SEC-048).
    void OpenLinkFile(const Node& aMacro)
    {
        const std::string action = Fmt(T("Clicked Open file for \"%s\""), aMacro.Name.c_str());
        const std::string refused = RefusedLinkProblem(aMacro.LinkFile);
        if (!refused.empty()) { ShowError(action, refused); return; }
        const std::filesystem::path dir = Storage::AddonDir();
        if (dir.empty()) { ShowError(action, T("The addon folder isn't available.")); return; }
        const std::filesystem::path file = LinkSync::Resolve(dir, aMacro.LinkFile);
        std::wstring ext = file.extension().wstring();
        for (wchar_t& c : ext)
            if (c >= L'A' && c <= L'Z') c = static_cast<wchar_t>(c - L'A' + L'a');
        if (ext != L".txt") { ShowError(action, T("The file name must end in \".txt\".")); return; }
        if (!Storage::OpenFolder(file))
            ShowError(action, Fmt(T("Windows couldn't open \"%s\". It may have been moved or deleted, or no program is set to open it."),
                                  PathText::Utf8(file).c_str()));
    }

    void DrawLinkFile(Node& aMacro)
    {
        if (!s_AdvancedOn) return; // an advanced option: hidden while they're off
        if (s_LinkPathFor != aMacro.Id)
        {
            s_LinkPathFor = aMacro.Id;
            s_LinkPath.clear();
        }
        const auto problem = s_LinkProblems.find(aMacro.Id);
        // Checked here too, so the buttons are gone before the next sync round notices (SEC-048).
        const std::string refused = aMacro.LinkFile.empty() ? std::string() : RefusedLinkProblem(aMacro.LinkFile);
        const bool attention = problem != s_LinkProblems.end() || !refused.empty();
        const std::string header = aMacro.LinkFile.empty()
            ? std::string(T("Text file link: none"))
            : Fmt(T("Text file link: %s"), aMacro.LinkFile.c_str()) +
                  (attention ? std::string(" ") + T("(needs attention)") : std::string());
        if (attention) ImGui::TextColored(kWarnColor, "%s", header.c_str());
        else ImGui::TextUnformatted(header.c_str());
        ImGui::Indent();

        if (aMacro.LinkFile.empty())
        {
            ImGui::TextWrapped(T("Keep this macro in step with a .txt file, one chat line per row (as Raw text shows "
                               "them). Edit the file in Notepad and the macro follows; edit the macro here and the "
                               "file follows."));
            ImGui::TextDisabled(T("A name alone goes in <GW2>\\addons\\GW2_Chat_Messages\\links\\. A file that already "
                                "has lines replaces the macro's lines; otherwise it's created from them."));
            ImGui::SetNextItemWidth(-(UiFont::ButtonWidth(T("Link")) + ImGui::GetStyle().ItemSpacing.x));
            const bool enter = InputString("##linkpath", T("callouts.txt, or a full path"), s_LinkPath, ImGuiInputTextFlags_EnterReturnsTrue);
            ImGui::SameLine();
            if (ImGui::Button(T("Link")) || enter)
            {
                std::string path = s_LinkPath;
                if (path.size() >= 2 && path.front() == '"' && path.back() == '"') path = path.substr(1, path.size() - 2);
                LinkMacro(aMacro, path);
            }
        }
        else
        {
            const std::filesystem::path dir  = Storage::AddonDir();
            const std::filesystem::path file = LinkSync::Resolve(dir, aMacro.LinkFile);
            ImGui::TextWrapped(T("File: %s"), PathText::Utf8(file).c_str());
            const bool missing = refused.empty() && problem != s_LinkProblems.end() && problem->second == T(kLinkMissing);
            if (!refused.empty()) ImGui::TextColored(kWarnColor, "%s", refused.c_str());
            else if (problem != s_LinkProblems.end()) ImGui::TextColored(kWarnColor, "%s", problem->second.c_str());
            else ImGui::TextDisabled(T("In step. Changes on either side show up within a second."));
            UiFont::Row row;
            // A refused path (SEC-048): only Unlink. Open file and Open folder would contact a
            // network share, or hand Windows something that isn't a .txt.
            if (refused.empty())
            {
                if (ImGui::SmallButton(T("Open file"))) OpenLinkFile(aMacro);
                if (ImGui::IsItemHovered()) ImGui::SetTooltip(T("Opens it in your text editor (Notepad, unless you chose another)."));
                row.Next(UiFont::ButtonWidth(T("Open folder")));
                if (ImGui::SmallButton(T("Open folder"))) OpenFolderOrError(file.parent_path(), T("Open folder"));
            }
            if (missing)
            {
                row.Next(UiFont::ButtonWidth(T("Recreate the file")));
                if (ImGui::SmallButton(T("Recreate the file")))
                {
                    if (WriteLinkFile(aMacro, file, s_LinkStates[aMacro.Id])) s_LinkProblems.erase(aMacro.Id);
                    else ShowError(Fmt(T("Clicked Recreate the file for \"%s\""), aMacro.Name.c_str()), T("The file couldn't be created. Check the Nexus log."));
                }
            }
            if (refused.empty()) row.Next(UiFont::ButtonWidth(T("Unlink"))); // else it's alone, under the warning
            if (ImGui::SmallButton(T("Unlink")))
            {
                aMacro.LinkFile.clear();
                s_LinkStates.erase(aMacro.Id);
                s_LinkProblems.erase(aMacro.Id);
                MarkDirty();
                SetInfo(T("Unlinked. The file was left as it is."));
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(T("Stops keeping the macro and the file in step. Neither is deleted."));
        }
        ImGui::Unindent();
    }

    // The note: what the macro (or chain) is for, never sent. The box keeps what's typed (spaces at
    // the end too) while it's being edited; the item gets the cleaned text (Tree::CleanNote).
    std::string s_NoteBuf;
    uint64_t    s_NoteForId   = 0;
    bool        s_NoteEditing = false;

    void DrawNote(Node& aItem)
    {
        // Once it isn't being edited, the box shows what was kept (cut, merged lines, no end spaces).
        if (s_NoteForId != aItem.Id || (!s_NoteEditing && s_NoteBuf != aItem.Note))
        {
            s_NoteBuf     = aItem.Note;
            s_NoteForId   = aItem.Id;
            s_NoteEditing = false;
        }
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        ImGui::TextWrapped(aItem.IsSeries()
                               ? T("What the schedule chain is for, or when to use it. Never typed into chat: it's found by the "
                                   "library's search. At most %zu lines and %zu bytes.")
                           : aItem.IsChain()
                               ? T("What the chain is for, or when to use it. Never typed into chat: it's shown when you hover "
                                   "the chain in its on-screen window or the quick menu, and found by the library's search. "
                                   "At most %zu lines and %zu bytes.")
                               : T("What it's for, or when to use it. Never typed into chat: it's shown in the quick "
                                   "menu's preview and found by the search. At most %zu lines and %zu bytes."),
                           kMaxNoteLines, kMaxNoteLength);
        ImGui::PopStyleColor();
        const ImGuiStyle& style = ImGui::GetStyle();
        const float height = ImGui::GetTextLineHeight() * 3.0f + style.FramePadding.y * 2.0f;
        if (InputStringMultiline("##note", s_NoteBuf, ImVec2(-1.0f, height)))
        {
            const std::string clean = Tree::CleanNote(s_NoteBuf);
            if (clean != aItem.Note)
            {
                aItem.Note = clean;
                MarkDirty();
            }
        }
        s_NoteEditing = ImGui::IsItemActive();
        if (s_NoteBuf.size() > kMaxNoteLength)
            ImGui::TextColored(kWarnColor, T("A note can be at most %zu bytes long: the rest isn't kept."), kMaxNoteLength);
    }

    // The folding Note section, in a macro's editor and a chain's details (open or closed together).
    void DrawNoteSection(Node& aItem)
    {
        const std::string note = aItem.Note.empty() ? std::string(T("Note: none"))
                                                    : Fmt(T("Note: %s"), EditorLayout::ShortNote(aItem.Note).c_str());
        if (!Section(note, nullptr, s_Sections.Note, "##sec_note")) return;
        ImGui::Indent();
        DrawNote(aItem);
        ImGui::Unindent();
    }

    // "Hotkey and favourite: Ctrl+F1, favourite" and its warning (a hotkey that can't work, or
    // one shared with a macro that can be active at the same time).
    std::string HotkeySummary(const Node& aMacro)
    {
        const std::string keys = aMacro.Hotkey.Empty() ? std::string(T("no hotkey")) : Hotkey::Display(aMacro.Hotkey);
        return aMacro.Favourite ? Fmt(T("%s, favourite"), keys.c_str()) : keys;
    }

    const char* HotkeyWarning(const Node& aMacro)
    {
        if (aMacro.Hotkey.Empty()) return nullptr;
        if (Hotkey::NeedsModifier(aMacro.Hotkey)) return T("(the hotkey doesn't work)");
        if (Hotkeys::WindowsShortcut(aMacro.Hotkey, ImGui::GetTime()) == Hotkey::EShortcut::Taken)
            return T("(another program uses the key)");
        const auto keys = KeyFiles::Current();
        const GameBinds::AddonBind* nexus = GameBinds::FindAddon(*keys, aMacro.Hotkey);
        if (nexus && !nexus->Passthrough) return T("(a Nexus keybind keeps the key)");
        for (const Node* n : s_Tree.MacrosWithHotkey(aMacro.Hotkey))
            if (n != &aMacro && FiltersOverlap(aMacro, *n)) return T("(the hotkey is shared)");
        // The same hints as DrawHotkeyRow: a game key, a Nexus keybind, or a plain letter or number.
        std::string name;
        bool translated = false;
        if (GameBinds::FindGame(*keys, aMacro.Hotkey, name, translated))
            return keys->Source == GameBinds::ESource::Defaults ? T("(it may be a game key)") : T("(it's a game key)");
        if (nexus) return T("(it's a Nexus keybind too)");
        if (!aMacro.Hotkey.HasModifier() && aMacro.Hotkey.Key < 0x60 && aMacro.Hotkey.Key > Hotkey::kVkXButton2)
            return T("(it may be a game key)");
        return nullptr;
    }

    // Advanced options, all in one section at the bottom (only while they're on).
    void DrawAdvanced(Node& aMacro)
    {
        const bool attention = !aMacro.LinkFile.empty() && s_LinkProblems.count(aMacro.Id) > 0;
        if (!Section(T("Advanced"), attention ? T("(needs attention)") : nullptr, s_Sections.Advanced, "##sec_advanced"))
            return;
        ImGui::Indent();
        UiFont::Row modeRow;
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(T("Edit the lines as:"));
        int mode = static_cast<int>(s_EditMode);
        modeRow.Next(UiFont::CheckboxWidth(T("Lines")));
        if (ImGui::RadioButton(T("Lines"), &mode, static_cast<int>(EEditMode::Lines))) s_RawForId = 0;
        modeRow.Next(UiFont::CheckboxWidth(T("Raw text")));
        if (ImGui::RadioButton(T("Raw text"), &mode, static_cast<int>(EEditMode::Raw))) s_RawForId = 0;
        s_EditMode = static_cast<EEditMode>(mode);
        if (SectionOf(aMacro) == ESection::Library) DrawCooldownRow(aMacro); // a chain's or scheduled macros have none
        ImGui::Spacing();
        DrawLinkFile(aMacro);
        ImGui::Unindent();
    }

    // "Send one line at random", directly above the lines, with what it does.
    void DrawRandomLine(Node& aMacro)
    {
        if (ImGui::Checkbox(T("Send one line at random"), &aMacro.RandomLine)) MarkDirty();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip(T("Each send picks one of the lines below, never the same one twice in a row.\n"
                                "Empty lines are never picked. Good for greetings and thank-yous with some variety."));
        if (!aMacro.RandomLine) return;
        if (RandomLine::Choices(aMacro.Lines) < 2) ImGui::TextDisabled(T("Add more lines: each send picks one."));
        else ImGui::TextDisabled(T("Each send picks one of these lines."));
    }

    // --- The Schedule section (docs/design.md, "Scheduled macros"): first in a scheduled macro's editor

    // A time box: what's typed stays while it's being typed, and until it's a time this can use.
    struct TimeBox
    {
        uint64_t    For    = 0;  // the macro or schedule chain it's for (0: none yet)
        int         Value  = -1; // the time it was filled in from
        std::string Text;
        bool        Active = false;
        const char* Problem = nullptr; // why the text isn't used (a TX text)
    };
    TimeBox s_TimeAt, s_TimeFrom, s_TimeTo;
    // "Every" in minutes or hours: how it's typed only (minutes are saved), kept per macro shown.
    uint64_t s_EveryFor   = 0;
    bool     s_EveryHours = false;

    float TimeBoxWidth() { return UiFont::TextWidth("00:00 pm") + ImGui::GetStyle().FramePadding.x * 2.0f; }

    // aOther: the other end of the hours, which may not be the same time (-1: none).
    void DrawTimeBox(const char* aId, uint64_t aFor, TimeBox& aBox, int& aValue, int aOther)
    {
        // Another macro, or the time changed elsewhere: what was typed is forgotten. Once it isn't
        // being edited, a good time is shown in Windows' form.
        if (aBox.For != aFor || aBox.Value != aValue || (!aBox.Active && !aBox.Problem))
        {
            aBox.For     = aFor;
            aBox.Value   = aValue;
            aBox.Text    = Schedule::Clock(aValue, s_12Hours);
            aBox.Problem = nullptr;
        }
        const bool bad = aBox.Problem != nullptr;
        ImGui::SetNextItemWidth(TimeBoxWidth());
        if (bad) ImGui::PushStyleColor(ImGuiCol_Text, kErrorColor);
        // A text that couldn't be used is tried again every frame: the other end may have changed.
        if (InputString(aId, "", aBox.Text) || bad)
        {
            int minutes = 0;
            if (!Schedule::ParseTyped(aBox.Text, minutes))
                aBox.Problem = TX("That isn't a time. Type it like 7:15 pm or 19:15. Until then it stays %s.");
            else if (minutes == aOther) aBox.Problem = TX("The two times can't be the same. Until then it stays %s.");
            else
            {
                aBox.Problem = nullptr;
                if (minutes != aValue)
                {
                    aValue = aBox.Value = minutes;
                    MarkDirty();
                }
            }
        }
        if (bad) ImGui::PopStyleColor();
        aBox.Active = ImGui::IsItemActive();
        if (ImGui::IsItemHovered() && !aBox.Active) ImGui::SetTooltip("%s", T("Your local time, like 7:15 pm or 19:15."));
    }

    void DrawTimeProblem(const TimeBox& aBox)
    {
        if (aBox.Problem)
            ImGui::TextColored(kErrorColor, "%s", Fmt(Localization::Lookup(aBox.Problem), Schedule::Clock(aBox.Value, s_12Hours).c_str()).c_str());
    }

    // "Days: [Every day]" and, for chosen days, a tick box each (at least one stays ticked).
    // aRow: the row it goes on with; nullptr: it starts a line.
    void DrawScheduleDays(Schedule::EDays& aDays, uint8_t& aMask, UiFont::Row* aRow)
    {
        using Schedule::EDays;
        const auto name = [](EDays d)
        { return d == EDays::Once ? T("Once") : d == EDays::Daily ? T("Every day") : T("Chosen days"); };
        const float arrow = ImGui::GetFrameHeight();
        const float comboW = std::max({UiFont::TextWidth(T("Once")), UiFont::TextWidth(T("Every day")), UiFont::TextWidth(T("Chosen days"))}) +
                             ImGui::GetStyle().FramePadding.x * 2.0f + arrow;
        if (aRow) aRow->Next(UiFont::TextWidth(T("Days:")) + ImGui::GetStyle().ItemSpacing.x + comboW);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(T("Days:"));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(comboW);
        if (ImGui::BeginCombo("##schedule_days", name(aDays)))
        {
            for (const EDays d : {EDays::Once, EDays::Daily, EDays::Chosen})
                if (ImGui::Selectable(name(d), d == aDays) && d != aDays)
                {
                    aDays = d;
                    MarkDirty();
                }
            ImGui::EndCombo();
        }
        if (aDays != EDays::Chosen) return;
        UiFont::Row dayRow;
        for (int i = 0; i < Schedule::kDayCount; ++i)
        {
            const char* day = Localization::Lookup(Schedule::DayName(i));
            dayRow.Next(UiFont::CheckboxWidth(day));
            const uint8_t bit = static_cast<uint8_t>(1u << i);
            bool on = (aMask & bit) != 0;
            ImGui::PushID(i);
            if (ImGui::Checkbox(day, &on))
            {
                const uint8_t next = on ? static_cast<uint8_t>(aMask | bit) : static_cast<uint8_t>(aMask & ~bit);
                if (next != Schedule::D_None) // the last one can't be unticked
                {
                    aMask = next;
                    MarkDirty();
                }
            }
            ImGui::PopID();
        }
    }

    // "Every 15 minutes" of the macro or stage aFor: the number, and whether it's typed in minutes or
    // hours. True when it was changed.
    bool DrawEvery(uint64_t aFor, int& aMinutes, UiFont::Row& row)
    {
        if (s_EveryFor != aFor)
        {
            s_EveryFor   = aFor;
            s_EveryHours = aMinutes % 60 == 0;
        }
        if (aMinutes % 60 != 0) s_EveryHours = false; // changed elsewhere (an undone import)
        bool changed = false;
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(T("Every"));
        const float w = Px(60.0f);
        row.Next(w);
        ImGui::SetNextItemWidth(w);
        const int unit = s_EveryHours ? 60 : 1;
        int every = aMinutes / unit;
        const auto set = [&](int aNew)
        {
            const int next = std::clamp(aNew, Schedule::kMinEvery, Schedule::kMaxEvery);
            if (next == aMinutes) return;
            aMinutes = next;
            changed  = true;
            MarkDirty();
        };
        if (InputNumber("##schedule_every", &every, 0, 0)) set(std::clamp(every, 1, Schedule::kMaxEvery / unit) * unit);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("From 1 minute to 24 hours."));
        const float comboW = std::max(UiFont::TextWidth(T("minutes")), UiFont::TextWidth(T("hours"))) +
                             ImGui::GetStyle().FramePadding.x * 2.0f + ImGui::GetFrameHeight();
        row.Next(comboW);
        ImGui::SetNextItemWidth(comboW);
        if (ImGui::BeginCombo("##schedule_unit", s_EveryHours ? T("hours") : T("minutes")))
        {
            if (ImGui::Selectable(T("minutes"), !s_EveryHours)) s_EveryHours = false;
            if (ImGui::Selectable(T("hours"), s_EveryHours) && !s_EveryHours)
            {
                s_EveryHours = true;
                set((aMinutes + 59) / 60 * 60); // whole hours, rounded up
            }
            ImGui::EndCombo();
        }
        return changed;
    }

    // "Only between 7:00 pm and 11:00 pm", with the days.
    void DrawHours(Node& aMacro)
    {
        Schedule::Setting& s = aMacro.Schedule;
        // The label changes with the tick; the id after "###" doesn't.
        const std::string label = std::string(s.Hours ? T("Only between") : T("Only between two times")) + "###schedule_hours";
        UiFont::Row row;
        if (ImGui::Checkbox(label.c_str(), &s.Hours)) MarkDirty();
        if (s.Hours)
        {
            row.Next(TimeBoxWidth());
            DrawTimeBox("##schedule_from", aMacro.Id, s_TimeFrom, s.From, s.To);
            row.Next(UiFont::TextWidth(T("and")));
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(T("and"));
            row.Next(TimeBoxWidth());
            DrawTimeBox("##schedule_to", aMacro.Id, s_TimeTo, s.To, s.From);
            DrawTimeProblem(s_TimeFrom);
            DrawTimeProblem(s_TimeTo);
            ImGui::Indent();
            DrawScheduleDays(s.Days, s.DayMask, nullptr);
            ImGui::Unindent();
        }
    }

    // "Stop after 5 times".
    void DrawTimes(Node& aMacro)
    {
        Schedule::Setting& s = aMacro.Schedule;
        bool limited = s.Times > 0;
        const std::string label = std::string(limited ? T("Stop after") : T("Stop after a number of times")) + "###schedule_count";
        UiFont::Row row;
        if (ImGui::Checkbox(label.c_str(), &limited))
        {
            s.Times = limited ? Schedule::kDefaultTimes : 0;
            MarkDirty();
        }
        if (s.Times > 0)
        {
            const float w = Px(50.0f);
            row.Next(w);
            ImGui::SetNextItemWidth(w);
            int times = s.Times;
            if (InputNumber("##schedule_times", &times, 0, 0))
            {
                times = std::clamp(times, Schedule::kMinTimes, Schedule::kMaxTimes);
                if (times != s.Times)
                {
                    s.Times = times;
                    MarkDirty();
                }
            }
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", T("From 1 to 99. The first one is Start's; skipped and missed ones count too."));
            row.Next(UiFont::TextWidth(T("times")));
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(T("times"));
        }
    }

    // --- The sounds of scheduled macros (Sound.h; docs/design.md, "Sounds for scheduled macros") ---------

    uint64_t s_TestSound     = 0;     // what a Play button began; it reads Stop while that plays
    uint64_t s_TestSoundFor  = 0;     // whose button: a macro's id, or 0 for General's
    bool     s_SoundsLooked  = false; // asked which sounds are there, once in a session; a list asks again when it opens

    // The sounds on this PC; null until they've been looked at (a moment, on the player's thread).
    std::shared_ptr<const Sound::List> SoundList()
    {
        if (!s_SoundsLooked) SoundPlayer::Refresh();
        s_SoundsLooked = true;
        return SoundPlayer::Listed();
    }

    // aName: a name to show above the reason, when its row was too narrow for it.
    void SoundProblemTooltip(const Sound::Check& aState, bool aInstead, const std::string& aName = {})
    {
        std::string text = Sound::Why(aState);
        if (!aName.empty()) text = text.empty() ? aName : aName + "\n" + text;
        if (aInstead) text += std::string("\n") + T("Windows' default sound plays instead.");
        ImGui::BeginTooltip();
        UiFont::PushTooltipWrap();
        ImGui::TextUnformatted(text.c_str());
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }

    // The rows of the open list, made when another list arrives (or the language or text size changes): with 200 files,
    // not every frame.
    struct SoundRows
    {
        std::shared_ptr<const Sound::List> List;
        const Localization::Catalog*       Lang = nullptr;
        float                              Size = 0.0f;
        std::vector<std::string>           Texts;
        float                              Width = 0.0f; // of the widest, the lines around them too
        size_t                             Files = 0;    // where the player's own begin
    };
    SoundRows s_SoundRows;

    const SoundRows& RowsOf(const std::shared_ptr<const Sound::List>& aList)
    {
        SoundRows& r = s_SoundRows;
        if (r.List == aList && r.Lang == Localization::Active() && r.Size == ImGui::GetFontSize()) return r;
        r = {aList, Localization::Active(), ImGui::GetFontSize(), {}, 0.0f, 0};
        if (!aList) return r;
        for (const char* text : {T("No WAV files in the sounds folder yet"), T("Open sounds folder")}) r.Width = std::max(r.Width, UiFont::TextWidth(text));
        r.Files = aList->Items.size();
        for (size_t i = 0; i < aList->Items.size(); i++)
        {
            const Sound::Entry& e = aList->Items[i];
            if (Sound::IsFile(e.Name)) r.Files = std::min(r.Files, i);
            r.Texts.push_back(LabelText::Label(Sound::Title(e.Name, aList.get())));
            r.Width = std::max(r.Width, UiFont::TextWidth(r.Texts.back().c_str()));
        }
        return r;
    }

    // Inside the open list: Windows' sounds, the player's own, and their folder. aItem draws one row.
    template <typename F>
    void DrawSoundList(const std::shared_ptr<const Sound::List>& aList, const std::string& aName, bool aAppearing, const F& aItem)
    {
        if (!aList) aItem(Sound::kWindows, Sound::Label(Sound::kWindows), Sound::Check{}, aName == Sound::kWindows); // not looked at yet
        else
        {
            const SoundRows&    rows  = RowsOf(aList);
            const Sound::Entry* now   = aList->Find(aName); // a file's name may be written another way
            const auto          index = [&] { return now ? static_cast<size_t>(now - aList->Items.data()) : aList->Items.size(); }();
            const auto          row   = [&](size_t i) { aItem(aList->Items[i].Name, rows.Texts[i], aList->Items[i].State, i == index); };
            for (size_t i = 0; i < rows.Files; i++) row(i);
            ImGui::Separator();
            ImGui::TextDisabled("%s", T("Your sounds"));
            const float height = ImGui::GetTextLineHeightWithSpacing();
            // A picked one further down isn't drawn at first, so it can't be scrolled to by itself.
            if (aAppearing && now && index >= rows.Files)
                ImGui::SetScrollFromPosY(ImGui::GetCursorPosY() - ImGui::GetScrollY() + (static_cast<float>(index - rows.Files) + 0.5f) * height);
            ImGuiListClipper clip;
            clip.Begin(static_cast<int>(rows.Texts.size() - rows.Files), height);
            while (clip.Step())
                for (int i = clip.DisplayStart; i < clip.DisplayEnd; ++i) row(rows.Files + static_cast<size_t>(i));
            if (rows.Files == rows.Texts.size()) ImGui::TextDisabled("%s", T("No WAV files in the sounds folder yet"));
            if (aList->More) ImGui::TextDisabled("%s", T("Only the first 200 files are listed."));
        }
        ImGui::Separator();
        if (ImGui::Selectable(T("Open sounds folder"))) Storage::MakeSoundsFolderLater(); // SoundsStep opens it
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", T("Put your own sounds here: WAV files, uncompressed (PCM), 16 or 24 bit,\nup to 10 seconds and 6 MB. Then open this list again."));
    }

    // Once a frame: the sounds folder is opened once the writer thread has made it.
    void SoundsStep()
    {
        if (Storage::SoundsFolderReady()) OpenFolderOrError(Storage::SoundsDir(), T("Open sounds folder"));
    }

    // The list of sounds with its Play button, in aRow. aFor: a macro's id, or 0 for General's. aDefault: "Default (Chimes)"
    // comes first (a macro's). aOn: whether it can be used. True when one was picked, also the same one again.
    bool DrawSoundPicker(uint64_t aFor, std::string& aName, bool aDefault, bool aOn, UiFont::Row& aRow)
    {
        const std::shared_ptr<const Sound::List> list = SoundList();
        const auto title = [&list](const std::string& aSound) {
            return LabelText::Label(aSound == Sound::kDefault ? Fmt(T("Default (%s)"), Sound::Title(s_Sound.Name, list.get()).c_str())
                                                              : Sound::Title(aSound, list.get()));
        };
        const auto played = [](const std::string& aSound) { return aSound == Sound::kDefault ? s_Sound.Name : aSound; };
        const Sound::Check state = Sound::StateOf(played(aName), list.get());

        bool        picked = false;
        const float width  = Px(200.0f);
        aRow.Next(width);
        ImGui::SetNextItemWidth(width);
        if (!aOn)
        {
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
            ImGui::PushItemFlag(ImGuiItemFlags_Disabled, true);
        }
        if (!state.Ok()) ImGui::PushStyleColor(ImGuiCol_Text, kWarnColor);
        // As wide as its longest name, up to a limit, and high enough to show the player's own below Windows'.
        const ImGuiStyle& style = ImGui::GetStyle();
        const float       rows  = std::max(RowsOf(list).Width, aDefault ? UiFont::TextWidth(title(Sound::kDefault).c_str()) : 0.0f);
        const float       wide  = rows + style.WindowPadding.x * 2.0f + style.ScrollbarSize;
        const float       popup = std::clamp(wide, width, std::max(width, Px(420.0f)));
        ImGui::SetNextWindowSizeConstraints(ImVec2(popup, 0.0f), ImVec2(popup, ImGui::GetTextLineHeightWithSpacing() * 20.0f + style.WindowPadding.y * 2.0f));
        const bool open = ImGui::BeginCombo("##sound", title(aName).c_str());
        if (!state.Ok()) ImGui::PopStyleColor();
        if (open)
        {
            const bool appearing = ImGui::IsWindowAppearing();
            if (appearing) SoundPlayer::Refresh(); // a file may have come or gone
            const auto item = [&](const std::string& aSound, const std::string& aText, const Sound::Check& aState, bool aNow) {
                ImGui::PushID(aSound.c_str());
                const bool clipped = UiFont::TextWidth(aText.c_str()) > ImGui::GetContentRegionAvail().x;
                if (ImGui::Selectable(aText.c_str(), aNow, aState.Ok() ? 0 : ImGuiSelectableFlags_Disabled))
                {
                    aName  = aSound;
                    picked = true;
                }
                if ((!aState.Ok() || clipped) && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                    SoundProblemTooltip(aState, false, clipped ? Sound::Label(aSound) : std::string());
                if (aNow && appearing) ImGui::SetScrollHereY();
                ImGui::PopID();
            };
            if (aDefault)
            {
                item(Sound::kDefault, title(Sound::kDefault), {}, aName == Sound::kDefault);
                ImGui::Separator();
            }
            DrawSoundList(list, aName, appearing, item);
            ImGui::EndCombo();
        }
        const bool why = !open && !state.Ok() && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);

        bool playing = s_TestSound != 0 && s_TestSoundFor == aFor && SoundPlayer::Playing() == s_TestSound;
        if (playing && !aOn) // just turned off: its Stop is greyed now
        {
            SoundPlayer::Stop();
            playing = false;
        }
        const bool  can     = playing || (aOn && s_Sound.Volume > 0);
        const float buttonW = std::max(UiFont::ButtonWidth(T("Play")), UiFont::ButtonWidth(T("Stop")));
        aRow.Next(buttonW);
        if (!can && aOn) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
        const bool clicked = ImGui::Button((std::string(playing ? T("Stop") : T("Play")) + "###play").c_str(), ImVec2(buttonW, 0.0f));
        if (!can && aOn) ImGui::PopStyleVar();
        if (!can && aOn && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("The volume is 0."));
        if (!aOn)
        {
            ImGui::PopItemFlag();
            ImGui::PopStyleVar();
        }
        if (why) SoundProblemTooltip(state, true); // here: a greyed row would make it see-through
        if (clicked && playing) SoundPlayer::Stop();
        else if (clicked && can)
        {
            s_TestSound    = SoundPlayer::Play(played(aName), s_Sound.Volume);
            s_TestSoundFor = aFor;
            if (!state.Ok()) SoundPlayer::Refresh(); // the file may be there by now
        }
        return picked;
    }

    // A scheduled macro's or a schedule chain's own choice, or as in General. A changed sound never ends a run of its box.
    void DrawScheduleSound(uint64_t aFor, Sound::Choice& choice)
    {
        using Sound::EUse;
        const bool own = choice.Use != EUse::AsGeneral; // as it's drawn: a click below counts from the next frame
        bool on = own ? choice.Use == EUse::On : s_Sound.On;
        ImGui::PushID("schedule_sound");
        UiFont::Row row;
        if (ImGui::Checkbox(T("Play a sound when it's due"), &on))
        {
            choice.Use = on ? EUse::On : EUse::Off;
            MarkDirty();
        }
        std::string name = own ? choice.Name : std::string(Sound::kDefault);
        if (DrawSoundPicker(aFor, name, true, on, row))
        {
            choice = {EUse::On, name};
            MarkDirty();
        }
        if (own)
        {
            row.Next(UiFont::ButtonWidth(T("Use General's")));
            if (ImGui::Button(T("Use General's")))
            {
                choice = {};
                MarkDirty();
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Follows Settings > General > Scheduled macros again."));
        }
        else
        {
            row.Next(UiFont::TextWidth(T("as in General")));
            ImGui::AlignTextToFramePadding();
            ImGui::TextDisabled("%s", T("as in General"));
        }
        ImGui::PopID();
    }

    void DrawScheduleSection(Node& aMacro)
    {
        using Schedule::EKind;
        Schedule::Setting& s = aMacro.Schedule;
        const std::string header = Fmt(T("Schedule: %s"), Schedule::Title(s, s_12Hours).c_str());
        if (!Section(header, s.IsSet() ? nullptr : "", s_Sections.Schedule, "##sec_schedule")) return;
        ImGui::Indent();
        if (s.Kind == EKind::NotSet)
            ImGui::TextColored(kWarnColor, "%s", T("This macro has no schedule, so its box can't be opened. Pick one:"));
        else if (s.Kind == EKind::Unknown)
            ImGui::TextColored(kWarnColor, "%s",
                               Fmt(T("This version doesn't know this kind of schedule (\"%s\"). It's kept as it is, and its box can't "
                                     "be opened. Update the addon to use it, or pick one here to replace it:"), s.UnknownKind.c_str()).c_str());
        const auto pick = [&s](EKind aKind)
        {
            if (s.Kind == aKind) return;
            if (!s.IsSet()) s = Schedule::Default(); // none, or a newer version's: a fresh one
            s.Kind = aKind;
            MarkDirty();
        };
        UiFont::Row kinds;
        if (ImGui::RadioButton(T("Repeating"), s.Kind == EKind::Every)) pick(EKind::Every);
        kinds.Next(UiFont::CheckboxWidth(T("At a set time")));
        if (ImGui::RadioButton(T("At a set time"), s.Kind == EKind::At)) pick(EKind::At);
        if (s.IsSet())
        {
            if (s.Kind == EKind::Every)
            {
                UiFont::Row every;
                DrawEvery(aMacro.Id, s.EveryMin, every);
                DrawHours(aMacro);
                DrawTimes(aMacro);
            }
            else
            {
                UiFont::Row row;
                ImGui::AlignTextToFramePadding();
                ImGui::TextUnformatted(T("At"));
                row.Next(TimeBoxWidth());
                DrawTimeBox("##schedule_at", aMacro.Id, s_TimeAt, s.At, -1);
                DrawScheduleDays(s.Days, s.DayMask, &row);
                DrawTimeProblem(s_TimeAt);
            }
            ImGui::TextWrapped("%s", Schedule::Words(s, s_12Hours).c_str());
            DrawScheduleSound(aMacro.Id, s.Sound);
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
            ImGui::TextWrapped("%s", s.Kind == EKind::Every
                                         ? T("Start sends the first message, then each turn waits for your click. Nothing is sent by itself.")
                                         : T("When it's time, the box waits for your click on Send. Nothing is sent by itself."));
            ImGui::PopStyleColor();
        }
        ImGui::Unindent();
        ImGui::Spacing();
    }

    // --- A schedule chain's page and a stage's (docs/design.md, "Schedule chains") -----------------

    // What the page of a schedule chain shows about its stages, worked out again only when the library,
    // the times' form or the language changes (and at least every kCacheRefreshSec: a linked file can
    // change a stage's text). The stages' own pages use their row's times.
    struct SeriesPage
    {
        struct Row
        {
            std::string Name;  // "1. Form Up"
            std::string Timer; // "every 3 min, 6 times"
            std::string When;  // "7:45 pm to 8:00 pm", "0:15 to 1:15 after Start"; empty while it can't be known
            ImVec4      Color;
        };
        uint64_t         For = 0;
        const Localization::Catalog* Lang = nullptr;
        std::vector<Row> Rows;
        std::string      End;     // how many messages, and when the last one comes
        std::string      Problem; // why its box can't be opened
        std::string      NoText;  // the stages without a text
    };

    // "8:10 pm" or "0:25 after Start", for a turn so many minutes after the first.
    std::string TurnWords(const ScheduleChain::Start& aStart, int aMinutes)
    {
        if (aStart.Kind == ScheduleChain::EStart::At) return Schedule::Clock((aStart.At + aMinutes) % (24 * 60), s_12Hours);
        return Fmt(T("%d:%02d after Start"), aMinutes / 60, aMinutes % 60);
    }

    std::string SpanWords(const ScheduleChain::Start& aStart, const ScheduleChain::Between& aTimes)
    {
        if (aTimes.From == aTimes.To) return TurnWords(aStart, aTimes.From);
        if (aStart.Kind == ScheduleChain::EStart::At)
            return Fmt(T("%s to %s"), TurnWords(aStart, aTimes.From).c_str(), TurnWords(aStart, aTimes.To).c_str());
        return Fmt(T("%d:%02d to %d:%02d after Start"), aTimes.From / 60, aTimes.From % 60, aTimes.To / 60, aTimes.To % 60);
    }

    bool HasText(const Node& aMacro)
    {
        for (const Line& l : MessageOf(aMacro).Lines)
            if (!l.Message.empty()) return true;
        return false;
    }

    std::shared_ptr<const SeriesPage> SeriesPageOf(const Node& aSeries)
    {
        using ScheduleChain::EProblem;
        static TreeValue<std::shared_ptr<const SeriesPage>> cache;
        if (!cache.Value || cache.Value->For != aSeries.Id || cache.Value->Lang != Localization::Active()) cache.Gen = ~0ull;
        return cache.Get([&] {
            auto page = std::make_shared<SeriesPage>();
            page->For  = aSeries.Id;
            page->Lang = Localization::Active();
            const ScheduleChain::Plan plan = MacroTree::PlanOf(aSeries);
            size_t stage = 0;
            const EProblem problem = ScheduleChain::Check(plan, &stage);
            if (problem != EProblem::None) page->Problem = ScheduleChain::Why(problem, stage);
            const std::vector<ScheduleChain::Between> times = ScheduleChain::Times(plan);
            const bool timed = problem == EProblem::None || problem == EProblem::TooLong; // else the times aren't known
            for (size_t i = 0; i < aSeries.Children.size(); i++)
            {
                const Node& n = *aSeries.Children[i];
                SeriesPage::Row row;
                row.Name  = std::to_string(i + 1) + ". " + n.Name;
                row.Timer = ScheduleChain::StageWords(n.Stage, true);
                if (timed && i < times.size()) row.When = SpanWords(plan.Begin, times[i]);
                row.Color = ChannelColorVec(FirstChannel(n));
                page->Rows.push_back(std::move(row));
                if (!HasText(n)) page->NoText += (page->NoText.empty() ? "" : ", ") + n.Name;
            }
            if (timed)
                page->End = Fmt(T("%d message(s) in all. The last one: %s."), ScheduleChain::Total(plan),
                                TurnWords(plan.Begin, ScheduleChain::SpanMinutes(plan)).c_str());
            return std::shared_ptr<const SeriesPage>(std::move(page));
        });
    }

    // When it begins: at a set time with its days, or with the click on Start.
    void DrawSeriesStart(Node& aSeries)
    {
        using ScheduleChain::EStart;
        ScheduleChain::Start& s = aSeries.Start;
        if (s.Kind == EStart::NotSet)
            ImGui::TextColored(kWarnColor, "%s", T("The start time of this schedule chain isn't set, so its box can't be opened. Pick one:"));
        else if (s.Kind == EStart::Unknown)
            ImGui::TextColored(kWarnColor, "%s",
                               Fmt(T("This version doesn't know this kind of start time (\"%s\"). It's kept as it is, and the box can't "
                                     "be opened. Update the addon to use it, or pick one here to replace it:"), s.UnknownKind.c_str()).c_str());
        const auto pick = [&s](EStart aKind)
        {
            if (s.Kind == aKind) return;
            if (s.Kind == EStart::NotSet || s.Kind == EStart::Unknown) s = {}; // a fresh one
            s.Kind = aKind;
            MarkDirty();
        };
        UiFont::Row kinds;
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(T("It begins:"));
        kinds.Next(UiFont::CheckboxWidth(T("At a set time")));
        if (ImGui::RadioButton(T("At a set time"), s.Kind == EStart::At)) pick(EStart::At);
        kinds.Next(UiFont::CheckboxWidth(T("When I click Start")));
        if (ImGui::RadioButton(T("When I click Start"), s.Kind == EStart::None)) pick(EStart::None);
        if (s.Kind == EStart::At)
        {
            UiFont::Row row;
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(T("At"));
            row.Next(TimeBoxWidth());
            DrawTimeBox("##series_at", aSeries.Id, s_TimeAt, s.At, -1);
            DrawScheduleDays(s.Days, s.DayMask, &row);
            DrawTimeProblem(s_TimeAt);
            ImGui::TextDisabled("%s", T("Your local time. A late click on Start keeps the times below."));
        }
        else if (s.Kind == EStart::None) ImGui::TextDisabled("%s", T("The times below count from that click."));
    }

    // A schedule chain's page: when it begins, its sound, its stages with their times, then what a chain's has.
    void DrawSeriesDetails(Node& aSeries)
    {
        const std::shared_ptr<const SeriesPage> page = SeriesPageOf(aSeries);
        DrawSeriesStart(aSeries);
        DrawScheduleSound(aSeries.Id, aSeries.SeriesSound);
        ImGui::Separator();
        ImGui::TextDisabled(T("Schedule chain with %zu stage(s), one after another:"), aSeries.Children.size());
        for (size_t i = 0; i < page->Rows.size() && i < aSeries.Children.size(); i++)
        {
            const SeriesPage::Row& r = page->Rows[i];
            UiFont::Row row;
            ImGui::TextColored(r.Color, "%s", r.Name.c_str());
            const auto grey = [&row](const std::string& aText)
            {
                if (aText.empty()) return;
                row.Next(UiFont::TextWidth(aText.c_str()));
                ImGui::TextDisabled("%s", aText.c_str());
            };
            grey(r.Timer);
            if (!r.When.empty())
            {
                row.Next(UiFont::TextWidth(r.When.c_str()));
                ImGui::TextUnformatted(r.When.c_str());
            }
            if (aSeries.Children[i]->SameMessage) grey(T("(same message)"));
        }
        if (!page->End.empty()) ImGui::TextWrapped("%s", page->End.c_str());
        if (!page->Problem.empty())
            ImGui::TextColored(kErrorColor, "%s", Fmt(T("The box can't be opened: %s"), page->Problem.c_str()).c_str());
        if (!page->NoText.empty()) ImGui::TextColored(kWarnColor, "%s", Fmt(T("No text yet in: %s"), page->NoText.c_str()).c_str());

        UiFont::Row buttons;
        const bool can = CanOpenBox(aSeries);
        if (!can) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
        if (ImGui::Button(T("Open box")) && can) OpenBox(aSeries, T("Clicked Open box"));
        if (!can) ImGui::PopStyleVar();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", OpenBoxHint(aSeries));
        buttons.Next(UiFont::ButtonWidth(T("Add a stage")));
        const bool full = SeriesFull(aSeries);
        if (full) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
        if (ImGui::Button(T("Add a stage")) && !full) AskNewName(ENameMode::NewMacro, aSeries.Id);
        if (full) ImGui::PopStyleVar();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", full ? SeriesFullText().c_str() : T("A new last stage, with the timer of the one before it."));
        ImGui::TextDisabled("%s", T("Click a stage in the tree to change its text and timer. Drag stages, or use Move up and Move "
                                    "down, to change the order."));
        DrawFolderColourRow(aSeries);
        DrawFilters(aSeries);
        DrawNoteSection(aSeries);
    }

    // The question before a stage's own text is replaced. Opened at the window's level.
    constexpr const char* kSameMessageTitle = TX("Replace this stage's text?###chatmsg_same_message");
    uint64_t s_SameAskId   = 0;     // the stage
    bool     s_SameAskOpen = false; // open it at the end of this frame

    void SetSameMessage(Node& aStage, bool aOn)
    {
        const Result r = s_Tree.SetSameMessage(aStage, aOn);
        s_RawForId = 0;
        if (r.Ok) MarkDirty();
        else ShowError(Fmt(T("Clicked \"Same message as the stage before\" for \"%s\""), aStage.Name.c_str()), r.Error);
    }

    void DrawSameMessagePopup()
    {
        if (s_SameAskOpen) ImGui::OpenPopup(Localization::Lookup(kSameMessageTitle));
        s_SameAskOpen = false;
        ImGui::SetNextWindowSize(ImVec2(Px(440.0f), 0.0f), ImGuiCond_Always);
        if (!ImGui::BeginPopupModal(Localization::Lookup(kSameMessageTitle), nullptr, ImGuiWindowFlags_NoResize)) return;
        Node* stage = s_Tree.Find(s_SameAskId);
        const Node* series = stage ? SeriesOf(*stage) : nullptr;
        const size_t at = series ? StageIndex(*series, *stage) : 0;
        if (!series || at == 0 || stage->SameMessage) // changed meanwhile: nothing left to ask
        {
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            return;
        }
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextWrapped(T("\"%s\" gets the message of \"%s\". Its own text is deleted."), stage->Name.c_str(),
                           MessageOf(*series->Children[at - 1]).Name.c_str());
        if (!stage->LinkFile.empty()) ImGui::TextWrapped("%s", T("Its link to a text file is removed too. The file stays."));
        UiFont::Row row;
        if (ImGui::Button(T("Replace")))
        {
            SetSameMessage(*stage, true);
            ImGui::CloseCurrentPopup();
        }
        row.Next(UiFont::ButtonWidth(T("Cancel")));
        if (ImGui::Button(T("Cancel"))) ImGui::CloseCurrentPopup();
        ImGui::PopTextWrapPos();
        ImGui::EndPopup();
    }

    // First on a stage's page: its timer and count.
    void DrawStageSection(Node& aStage, const Node& aSeries, size_t aAt)
    {
        ScheduleChain::Stage& s = aStage.Stage;
        const std::string words = ScheduleChain::StageWords(s);
        // Folds together with a scheduled macro's Schedule section.
        if (!Section(Fmt(T("Stage: %s"), words.c_str()), s.Set ? nullptr : "", s_Sections.Schedule, "##sec_schedule")) return;
        ImGui::Indent();
        if (!s.Set) ImGui::TextColored(kWarnColor, "%s", T("This stage's timer isn't set, so the schedule chain's box can't be opened."));
        UiFont::Row row;
        if (DrawEvery(aStage.Id, s.EveryMin, row)) s.Set = true;
        const float w = Px(50.0f);
        row.Next(w);
        ImGui::SetNextItemWidth(w);
        int times = s.Times;
        if (InputNumber("##stage_times", &times, 0, 0))
        {
            times = std::clamp(times, Schedule::kMinTimes, Schedule::kMaxTimes);
            if (times != s.Times)
            {
                s.Times = times;
                s.Set   = true;
                MarkDirty();
            }
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("From 1 to 99. Skipped and missed ones count too."));
        row.Next(UiFont::TextWidth(T("times")));
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(T("times"));
        if (!s.Set)
        {
            row.Next(UiFont::ButtonWidth(T("Use this timer")));
            if (ImGui::Button(T("Use this timer")))
            {
                s.Set = true;
                MarkDirty();
            }
        }
        else
        {
            ImGui::TextWrapped("%s", Fmt(aAt == 0 ? T("Its message comes %s. The first time is at the start.")
                                                  : T("Its message comes %s. The timer starts at the last message of the stage before."),
                                         words.c_str()).c_str());
            const std::shared_ptr<const SeriesPage> page = SeriesPageOf(aSeries);
            if (aAt < page->Rows.size() && !page->Rows[aAt].When.empty())
                ImGui::TextWrapped("%s", Fmt(T("When: %s."), page->Rows[aAt].When.c_str()).c_str());
        }
        ImGui::Unindent();
        ImGui::Spacing();
    }

    // "Same message as the stage before", above the lines of every stage but the first.
    void DrawSameMessageRow(Node& aStage)
    {
        bool same = aStage.SameMessage;
        if (ImGui::Checkbox(T("Same message as the stage before"), &same))
        {
            if (same && HasText(aStage)) // text of its own: ask first
            {
                s_SameAskId   = aStage.Id;
                s_SameAskOpen = true;
            }
            else SetSameMessage(aStage, same);
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", T("This stage sends what the stage before it sends, also after you change it there.\n"
                                      "Untick it to keep that text here and change it."));
    }

    // The lines of a stage with that tick: greyed, to be changed only where they come from.
    void DrawSameMessageLines(const Node& aStage)
    {
        const Node& from = MessageOf(aStage);
        ImGui::TextWrapped("%s", Fmt(T("These lines come from the stage \"%s\". Change them there."), from.Name.c_str()).c_str());
        if (ImGui::SmallButton(T("Go to that stage")))
        {
            if (!s_Search.Shows(from.Id)) // a search or the filter that hides it would drop the selection
            {
                s_SearchBuf[0] = '\0';
                if (s_ActiveOnly && !Storage::SaveSetting(kActiveOnlySetting, false)) LogF(LOGL_WARNING, "The \"only active here\" setting couldn't be saved.");
                s_ActiveOnly = false;
            }
            s_SelectedId = from.Id;
        }
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.7f);
        if (from.RandomLine) ImGui::TextUnformatted(T("Each send picks one of these lines."));
        if (from.Lines.empty()) ImGui::TextUnformatted(T("No lines yet."));
        for (size_t i = 0; i < from.Lines.size(); i++)
        {
            ImGui::Text("%zu", i + 1);
            ImGui::SameLine();
            DrawLinePreview(from.Lines[i]);
        }
        ImGui::PopStyleVar();
    }

    void DrawMacroEditor(Node& aMacro)
    {
        const ESection section = SectionOf(aMacro);
        const Node* series = SeriesOf(aMacro); // of a stage
        const size_t at    = series ? StageIndex(*series, aMacro) : 0;
        // The Raw text choice is an advanced option: while they're off, the editor is always Lines.
        if (!s_AdvancedOn && s_EditMode == EEditMode::Raw)
        {
            s_EditMode = EEditMode::Lines;
            s_RawForId = 0;
        }
        if (section == ESection::Scheduled) DrawScheduleSection(aMacro);
        if (series)
        {
            DrawStageSection(aMacro, *series, at);
            if (at > 0) DrawSameMessageRow(aMacro);
        }
        const bool same = aMacro.SameMessage; // its lines are another stage's: nothing here changes them
        ImGui::BeginGroup();
        DrawLinesHeader(MessageOf(aMacro));
        if (same) DrawSameMessageLines(aMacro);
        else
        {
            if (!InChains(aMacro)) DrawRandomLine(aMacro); // a chain's step always sends every line
            if (s_EditMode == EEditMode::Lines) DrawLinesEditor(aMacro);
            else DrawRawEditor(aMacro);
        }
        ImGui::EndGroup();
        TourMark(Welcome::ETarget::Lines);
        ImGui::Spacing();

        ImGui::BeginGroup();
        DrawFilters(aMacro);

        const bool library = section == ESection::Library; // only there a hotkey, a favourite and a button
        if (section == ESection::Scheduled)
            ImGui::TextDisabled("%s", T("In Scheduled: no hotkey, cooldown, favourite or on-screen button."));
        else if (section == ESection::Chains)
            ImGui::TextDisabled("%s", T("In a chain: no hotkey, cooldown, favourite or on-screen button. A chain's macros are "
                                        "sent from the chain, one after another."));
        else if (series)
            ImGui::TextDisabled("%s", T("In a schedule chain: no hotkey, cooldown, favourite or on-screen button."));
        else if (s_CaptureFor == aMacro.Id && Hotkeys::IsCapturing() && !s_Sections.Hotkey) // keep the prompt in view
        {
            s_Sections.Hotkey = true;
            if (!Storage::SaveSetting(EditorLayout::kSetting, EditorLayout::ToJson(s_Sections)))
                LogF(LOGL_WARNING, "The editor's open sections couldn't be saved.");
        }
        if (library && Section(Fmt(T("Hotkey and favourite: %s"), HotkeySummary(aMacro).c_str()), HotkeyWarning(aMacro),
                                s_Sections.Hotkey, "##sec_hotkey"))
        {
            ImGui::Indent();
            DrawHotkeyRow(aMacro);
            DrawFavouriteRow(aMacro);
            ImGui::Unindent();
        }

        DrawNoteSection(aMacro);
        ImGui::EndGroup();
        TourMark(Welcome::ETarget::Sections);

        if (s_AdvancedOn && !same) DrawAdvanced(aMacro); // raw text and the link are the lines' own
    }

    // --- Details pane -------------------------------------------------------------------------

    // The header: the name, with Send now / Preview (macros) and "..." on its row (they wrap under
    // a long name or on a narrow pane), then the path and a summary in grey.
    void DrawDetailsHeader(Node& aNode)
    {
        const bool macro = aNode.IsMacro();
        ImGui::BeginGroup(); // the tour points at the name, its buttons and the grey line
        UiFont::Row head;
        ImGui::TextWrapped("%s", aNode.Name.c_str());
        if (macro)
        {
            const bool busy = Sender::IsBusy();
            const bool blocked = IsBlocked(aNode);
            head.Next(UiFont::ButtonWidth(T("Send now")));
            if (busy || blocked) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
            if (ImGui::Button(T("Send now")) && !busy) SendMacro(aNode); // a blocked macro says why
            if (busy || blocked) ImGui::PopStyleVar();
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip(T("Types each line into its chat channel and sends it.\n"
                                  "Needs your Chat key set in Nexus > Options > Game Keybinds."));
            head.Next(UiFont::ButtonWidth(T("Preview")));
            if (ImGui::Button(T("Preview"))) MakePreview(aNode);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip(T("Shows how each line will read in chat, with placeholders filled in\n"
                                  "and what's typed for it, and runs the same checks. Nothing is sent."));
            if (InScheduled(aNode))
            {
                const bool set = aNode.Schedule.IsSet();
                head.Next(UiFont::ButtonWidth(T("Open box")));
                if (!set) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
                if (ImGui::Button(T("Open box")) && set) OpenBox(aNode, T("Clicked Open box"));
                if (!set) ImGui::PopStyleVar();
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", OpenBoxHint(aNode));
            }
            // A chain's macro: Send now and Preview never move the chain; this does (and sends nothing).
            if (const Node* chain = ChainOf(aNode))
            {
                const bool current = ChainCurrent(*chain) == &aNode;
                head.Next(UiFont::ButtonWidth(T("Make this the current step")));
                if (current) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
                if (ImGui::Button(T("Make this the current step")) && !current) MakeCurrentStep(aNode);
                if (current) ImGui::PopStyleVar();
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s", current ? T("It's the chain's current step: its on-screen button and the quick menu send it.")
                                                    : T("The chain's on-screen button and the quick menu send this macro next.\n"
                                                        "Nothing is sent now."));
            }
        }
        head.Next(UiFont::ButtonWidth("..."));
        if (ImGui::Button("...##more")) ImGui::OpenPopup("##more");
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", macro ? T("Rename, duplicate or delete it") : T("Rename or delete it"));
        // A menu, not a modal: its items queue an action, and the pop-ups open at the window's level.
        if (ImGui::BeginPopup("##more"))
        {
            if (ImGui::MenuItem(T("Rename"))) s_Pending = {EAction::OpenName, 0, aNode.Id, EDrop::Into, 0, ENameMode::Rename};
            const Node* series = macro ? SeriesOf(aNode) : nullptr;
            const bool  full   = series && SeriesFull(*series);
            if (macro && ImGui::MenuItem(T("Duplicate"), nullptr, false, !full)) s_Pending = {EAction::Duplicate, aNode.Id};
            if (full && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s", SeriesFullText().c_str());
            if (ImGui::MenuItem(s_TrashOn ? T("Delete") : T("Delete..."))) s_Pending = {EAction::OpenDelete, aNode.Id};
            if (s_TrashOn && ImGui::IsItemHovered()) ImGui::SetTooltip(T("Moves it to the trash bin, where it can be restored."));
            ImGui::EndPopup();
        }

        // Whole sentences: "In Examples > Basics. Hotkey Ctrl+F1. Active everywhere."
        std::string summary = HeaderWhere(aNode);
        if (const Node* series = macro ? SeriesOf(aNode) : nullptr)
            summary += " " + Fmt(T("Stage %zu of %zu."), StageIndex(*series, aNode) + 1, series->Children.size());
        if (macro && !aNode.Hotkey.Empty()) summary += " " + Fmt(T("Hotkey %s."), Hotkey::Display(aNode.Hotkey).c_str());
        summary += " " + ActiveSentence(aNode);
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        ImGui::TextWrapped("%s", summary.c_str());
        ImGui::PopStyleColor();
        ImGui::EndGroup();
        if (macro) TourMark(Welcome::ETarget::Header);

        if (macro)
        {
            if (IsBlocked(aNode))
            {
                ImGui::TextColored(kWarnColor, "%s", T("This macro is linked to a text file, which is an advanced option. Advanced "
                                                       "options are off, so it can't be sent (its hotkey does nothing) and it isn't "
                                                       "kept in step with its file. Turn on \"Advanced options\" on the addon's "
                                                       "options page to use it again."));
                if (ImGui::SmallButton(T("Open the Advanced tab"))) ShowAdvancedTab();
            }
            if (!s_AdvancedOn && SectionOf(aNode) == ESection::Library) DrawCooldownRow(aNode); // only says so when one is kept but ignored
            DrawSendStatus();
            DrawPreview(aNode);
        }
        ImGui::Separator();
    }

    // The Chains node's details (docs/design.md, "Chained macros"): what chains are, and buttons
    // to make one. The node itself can't be renamed, moved or deleted.
    void DrawChainsDetails()
    {
        Node& chains = s_Tree.Chains();
        ImGui::TextUnformatted(T("Chains"));
        ImGui::TextWrapped("%s", T("A chain is a list of macros sent one after another, in order: the first, then the next, "
                                   "and so on. Its macros have no hotkeys or cooldowns, so they're never sent out of order."));
        ImGui::TextWrapped("%s", T("Make a chain, then drag macros into it (or use Move to chain... or Copy to chain... in a "
                                   "macro's right-click menu). Right-click a folder and pick \"Make a chain from this folder\" "
                                   "to copy its macros into a new chain."));
        ImGui::Separator();
        ImGui::TextDisabled(T("Contains %zu chain(s)"), ChainCount());
        ImGui::Spacing();
        UiFont::Row row;
        if (ImGui::Button(T("New chain"))) AskNewName(ENameMode::NewChain, chains.Id);
        row.Next(UiFont::ButtonWidth(T("New folder for chains")));
        if (ImGui::Button(T("New folder for chains"))) AskNewName(ENameMode::NewFolder, chains.Id);
    }

    // A chain's details: its macros in order, its colour, filter and note, and New macro inside.
    void DrawChainDetails(Node& aChain)
    {
        ImGui::TextDisabled(T("Chain with %zu macro(s), sent in this order:"), aChain.Children.size());
        if (aChain.Children.empty())
            ImGui::TextDisabled("%s", T("No macros yet: drag macros here, or click New macro inside."));
        int i = 0;
        const Node* current = ChainCurrent(aChain);
        for (const auto& c : aChain.Children)
        {
            ImGui::TextColored(ChannelColorVec(FirstChannel(*c)), "%d. %s", ++i, c->Name.c_str());
            if (c.get() == current)
            {
                ImGui::SameLine();
                ImGui::TextDisabled("%s", T("(current step)"));
            }
        }
        ImGui::TextDisabled("%s", T("Drag them in the tree, or use Move up and Move down, to change the order."));
        if (!aChain.Children.empty())
        {
            // Only Prev, Next, Start over and "Make this the current step" move the step; a send never does.
            const int step = ChainStep(aChain);
            UiFont::Row stepRow;
            const bool first = step <= 0;
            if (first) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
            if (ImGui::Button(T("Start over")) && !first) SetChainStep(aChain, 0);
            if (first) ImGui::PopStyleVar();
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", T("Goes back to the chain's first macro. Nothing is sent."));
            const std::string stepText = Fmt(T("Step %s"), ChainSteps::Counter(step, aChain.Children.size()).c_str());
            stepRow.Next(UiFont::TextWidth(stepText.c_str()));
            ImGui::AlignTextToFramePadding();
            ImGui::TextDisabled("%s", stepText.c_str());
        }
        DrawScreenButtonBox(aChain);
        DrawFolderColourRow(aChain);
        DrawFilters(aChain);
        DrawNoteSection(aChain);
        ImGui::Spacing();
        if (ImGui::Button(T("New macro inside")))
            AskNewName(ENameMode::NewMacro, aChain.Id);
    }

    // The Scheduled node's details (docs/design.md, "Scheduled macros"): what scheduled macros are,
    // and buttons to make one. The node itself can't be renamed, moved or deleted.
    void DrawScheduledDetails()
    {
        ImGui::TextUnformatted(T("Scheduled"));
        ImGui::TextWrapped("%s", T("A scheduled macro has times: every 15 minutes, say, or 7:15 pm on Thursdays. When one comes, a small "
                                   "box on the screen reminds you with a Send button. Nothing is sent without your click."));
        ImGui::TextWrapped("%s", T("Make a new one here, or drag a macro in from the library (or use Move to Scheduled... or Copy to "
                                   "Scheduled... in its right-click menu). Scheduled macros have no hotkeys and aren't favourites."));
        ImGui::Separator();
        ImGui::TextDisabled(T("Contains %zu scheduled macro(s) and %zu schedule chain(s)"), ScheduledCount(), SeriesCount());
        ImGui::Spacing();
        UiFont::Row row;
        if (ImGui::Button(T("New scheduled macro")))
            AskNewName(ENameMode::NewMacro, kScheduledNodeId);
        row.Next(UiFont::ButtonWidth(T("New schedule chain")));
        if (ImGui::Button(T("New schedule chain"))) AskNewName(ENameMode::NewSeries, kScheduleChainsNodeId);
        row.Next(UiFont::ButtonWidth(T("New folder")));
        if (ImGui::Button(T("New folder"))) AskNewName(ENameMode::NewFolder, kScheduledNodeId);
    }

    // The Schedule Chains node's details (docs/design.md, "Schedule chains"), as those above.
    void DrawScheduleChainsDetails()
    {
        ImGui::TextUnformatted(T("Schedule Chains"));
        ImGui::TextWrapped("%s", T("A schedule chain is one event made of stages, one after another. Each stage has a message, a timer and "
                                   "a count: every 3 minutes, 6 times, say, and then the next stage takes over. One box on the screen "
                                   "follows the whole event. Nothing is sent without your click."));
        ImGui::TextWrapped("%s", T("Make one here, then add its stages, or drag macros into it (or use Move to schedule chain... or Copy "
                                   "to schedule chain... in a macro's right-click menu)."));
        ImGui::Separator();
        ImGui::TextDisabled(T("Contains %zu schedule chain(s)"), SeriesCount());
        ImGui::Spacing();
        UiFont::Row row;
        if (ImGui::Button(T("New schedule chain"))) AskNewName(ENameMode::NewSeries, kScheduleChainsNodeId);
        row.Next(UiFont::ButtonWidth(T("New folder")));
        if (ImGui::Button(T("New folder"))) AskNewName(ENameMode::NewFolder, kScheduleChainsNodeId);
    }

    // Whose a marked folder is, as CC BY asks. The names come from a file: drawn as a "%s" argument only.
    std::string PackCredit(const PackMark::Mark& aMark)
    {
        return Fmt(T("From the macro pack library: %s by %s, version %d (CC BY 4.0)"), aMark.Name.empty() ? aMark.Id.c_str() : aMark.Name.c_str(),
                   aMark.Author.empty() ? T("unknown") : aMark.Author.c_str(), aMark.Version);
    }

    // The credit in a marked folder's details, with the way to its pack.
    void DrawPackCredit(const PackMark::Mark& aMark)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        ImGui::TextWrapped("%s", PackCredit(aMark).c_str());
        ImGui::PopStyleColor();
        if (ImGui::SmallButton(T("Show in Get packs"))) OpenPacks(aMark.Id);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", T("Opens the Get packs window on this pack: what's in it, and how to report a problem with it."));
    }

    void DrawDetails()
    {
        Node* node = s_Tree.Find(s_SelectedId);
        if (!node)
        {
            const int ti = s_Tree.TrashIndexOf(s_TrashSelId);
            if (ti >= 0)
            {
                DrawTrashDetails(s_Tree.Trash()[static_cast<size_t>(ti)]);
                return;
            }
            ImGui::TextDisabled(T("Select a folder or macro, or make one with the New button."));
            ImGui::Spacing();
            ImGui::TextWrapped(T("Right-click an item for more options. Drag items to move them: drop on the middle "
                               "of a folder to put them inside it, or above or below an item to place them next to it."));
            return;
        }

        if (node == &s_Tree.Chains())
        {
            DrawChainsDetails();
            return;
        }
        if (node == &s_Tree.Scheduled())
        {
            DrawScheduledDetails();
            return;
        }
        if (node == &s_Tree.ScheduleChains())
        {
            DrawScheduleChainsDetails();
            return;
        }
        DrawDetailsHeader(*node);
        if (node->IsChain())
        {
            DrawChainDetails(*node);
            return;
        }
        if (node->IsSeries())
        {
            DrawSeriesDetails(*node);
            return;
        }
        if (node->IsFolder())
        {
            const int level = Tree::FolderLevel(*node);
            const bool inChains = InChains(*node);
            const bool inSeries = InScheduleChains(*node);
            ImGui::TextDisabled(T("Folder level %d of %d"), level, kMaxFolderDepth);
            if (inChains)
            {
                size_t chains = 0;
                CountChains(*node, chains);
                ImGui::TextDisabled(T("Contains %zu chain(s)"), chains);
            }
            else if (inSeries)
            {
                size_t series = 0;
                CountSeries(*node, series);
                ImGui::TextDisabled(T("Contains %zu schedule chain(s)"), series);
            }
            else
            {
                size_t folders = 0, macros = 0;
                Tree::CountDescendants(*node, &folders, &macros);
                ImGui::TextDisabled(T("Contains %zu folder(s) and %zu macro(s)"), folders, macros);
                // Only the library's folders can be favourites or on-screen buttons.
                if (SectionOf(*node) == ESection::Library) DrawFavouriteRow(*node);
            }
            DrawFolderColourRow(*node);
            if (node->Pack) DrawPackCredit(*node->Pack);
            DrawFilters(*node);
            ImGui::Spacing();
            UiFont::Row newRow;
            if (level < kMaxFolderDepth)
            {
                if (ImGui::Button(T("New folder inside")))
                    AskNewName(ENameMode::NewFolder, node->Id);
                newRow.Next(UiFont::ButtonWidth(T("New macro inside")));
            }
            if (inChains)
            {
                if (level < kMaxFolderDepth && ImGui::Button(T("New chain inside")))
                    AskNewName(ENameMode::NewChain, node->Id);
            }
            else if (inSeries)
            {
                if (level < kMaxFolderDepth && ImGui::Button(T("New schedule chain inside")))
                    AskNewName(ENameMode::NewSeries, node->Id);
            }
            else if (ImGui::Button(T("New macro inside")))
                AskNewName(ENameMode::NewMacro, node->Id);
        }
        else
        {
            DrawMacroEditor(*node);
        }
    }

    // --- Quick menu ---------------------------------------------------------------------------
    // The library as nested menus in the Quick Access right-click menu, and as a window of ours
    // opened by its own keybind (docs/design.md, "Quick menu window"), where folders open in place.
    // Clicking a macro sends it. Drawing it never changes the tree.

    constexpr size_t kPreviewLines = 8;
    bool s_QuickMenuToggleRequest = false; // its key was pressed (Nexus' keybind thread sets it via entry.cpp)
    bool s_MenuSent               = false; // a macro clicked (or Enter) in a menu this frame started or is held
    bool s_MenuInWindow           = false; // the quick menu window is being drawn (not the Quick Access menu)
    // Where a macro row's click says it was sent from: the quick menu, or an on-screen folder
    // button's window (set while that's drawn).
    ESendFrom s_MenuFrom = ESendFrom::Menu;

    // A MenuItem fires when the left button is released over it, wherever it was pressed. In the
    // quick menu window, which stays open over the game, a drag on the game (turning the camera)
    // that ends over a row must not send it: only a press that started on the item counts.
    bool PressStartedOnItem()
    {
        if (!s_MenuInWindow) return true; // the Quick Access menu closes on a press elsewhere
        return ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax()).Contains(ImGui::GetIO().MouseClickedPos[ImGuiMouseButton_Left]);
    }

    // Which folders are open in a folder-in-place list (the quick menu window; later the on-screen
    // folder buttons' windows). Keyed by the folder row's ImGui ID, so the same folder listed under
    // Favourites and in the tree opens on its own. Kept while the window is open, emptied when it
    // opens again.
    struct FolderList
    {
        std::unordered_set<ImGuiID> Open;
        void Reset() { Open.clear(); }
    };

    // The hotkey quick menu window's state.
    struct MenuWindow
    {
        bool       Open      = false;
        int        Appearing = 0;     // frames left at alpha 0 while its size settles (it opens at the right place, unseen)
        QuickWindow::Vec Anchor;      // the pointer it opened at (the spot is used instead with "Keep it here")
        QuickWindow::Vec Pos;         // its top-left, ours: set every frame, moved by the drag strip
        QuickWindow::Vec Size{0.0f, 0.0f}; // as drawn last
        float      ListW     = 0.0f;  // the scrolling list's content size, as drawn last
        float      ListH     = 0.0f;
        float      ListShownH = 0.0f; // the list's height this frame (0: no list drawn)
        float      OtherH    = 0.0f;  // the window's height outside the list, as drawn last
        double     LastUse   = 0.0;   // the idle timer: the last click, scroll or typing in it
        uint32_t   MapId     = 0;     // the map it opened on
        bool       Dragging  = false; // the drag strip is held
        bool       Moved     = false; // and the window moved during this drag
        QuickWindow::Vec DragFrom;    // where the window and the pointer were when the drag started
        QuickWindow::Vec DragMouse;
        std::string LastQuery;        // the search text last frame (typing counts as use)
        FolderList Folders;
        bool       HasFocus  = false; // ours (QuickWindow::FocusAfter): a click in it, until a click elsewhere
        Hotkeys::Seen Seen;           // the hook's counts as of the last frame
    };
    MenuWindow s_MenuWin;
    bool                  s_MenuKeepOpen = true;  // "Keep the quick menu open until I send a macro"
    int                   s_MenuIdleSec  = 0;     // "Close it after N idle seconds", 0 = never
    bool                  s_MenuLock     = false; // "Keep it here"
    QuickWindow::Spot     s_MenuSpot;             // the remembered spot

    // A macro's note (grey), then up to kPreviewLines lines with their channels.
    void MacroPreviewBody(const Node& aMacro)
    {
        if (!aMacro.Note.empty())
        {
            ImGui::TextDisabled("%s", aMacro.Note.c_str()); // never sent: grey, above the lines
            ImGui::Separator();
        }
        const Node& message = MessageOf(aMacro);
        if (message.Lines.empty()) ImGui::TextDisabled(T("No lines yet."));
        else if (message.RandomLine) ImGui::TextDisabled("%s", T("Sends one of these lines, picked at random."));
        for (size_t i = 0; i < message.Lines.size() && i < kPreviewLines; i++)
        {
            const Line& l = message.Lines[i];
            DrawLinePreview(l);
        }
        if (message.Lines.size() > kPreviewLines)
            ImGui::TextDisabled(T("...and %zu more line(s)"), message.Lines.size() - kPreviewLines);
    }

    // A macro's hover preview. aInactive adds the line saying it isn't set for this map (the quick menu; clicking
    // sends it).
    void MacroPreviewTooltip(const Node& aMacro, bool aInactive)
    {
        ImGui::BeginTooltip();
        UiFont::PushTooltipWrap(); // a chat line can be 199 characters long
        if (aInactive) ImGui::TextDisabled("%s", T("Not set for this map or game mode. Clicking still sends it."));
        MacroPreviewBody(aMacro);
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }

    constexpr float kDimAlpha = 0.45f; // a favourite that isn't active here (like the library's dimmed macros)

    // The quick menu's channel tags ("[Party + Say]", setting on), kept per macro until the library
    // or the language changes, so the menu doesn't rebuild them every frame.
    std::unordered_map<uint64_t, std::string> s_MenuTags;
    uint64_t                                  s_MenuTagsGen  = ~0ull;
    const Localization::Catalog*              s_MenuTagsLang = nullptr;

    const std::string& MenuTagOf(const Node& aMacro)
    {
        if (s_MenuTagsGen != s_TreeGen || s_MenuTagsLang != Localization::Active())
        {
            s_MenuTags.clear();
            s_MenuTagsGen  = s_TreeGen;
            s_MenuTagsLang = Localization::Active();
        }
        const auto hit = s_MenuTags.find(aMacro.Id);
        if (hit != s_MenuTags.end()) return hit->second;
        // "random (5)" shows with the channel tags off too, since it changes what a send does.
        const Node& message = MessageOf(aMacro);
        std::string tag = message.RandomLine ? RandomTag(aMacro) : std::string();
        if (s_ChannelTags) tag += (tag.empty() ? "" : ", ") + SendLog::ChannelSummary(message.Lines, true);
        return s_MenuTags.emplace(aMacro.Id, "  [" + tag + "]").first->second;
    }

    // --- Pinning from the quick menu (docs/design.md, "Favourites and recently sent") ---------------
    // Right-clicking an entry offers Pin to Favourites / Unpin / Move up / Move down. The click only
    // records a request (s_PinRequest); ApplyPinRequest runs it once the menu is drawn, so the tree
    // isn't changed while its entries are being drawn.
    enum class EPin { None, Pin, Unpin, Up, Down };
    struct PinRequest
    {
        EPin     Type   = EPin::None;
        uint64_t Id     = 0;
        uint64_t Target = 0; // Up / Down: the pinned entry it swaps places with
    };
    PinRequest            s_PinRequest;
    std::vector<uint64_t> s_ShownPinned; // the pinned entries as the menu lists them this frame, in order

    void ApplyPinRequest()
    {
        const PinRequest r = s_PinRequest;
        s_PinRequest = {};
        if (r.Type == EPin::None) return;
        Node* node = s_Tree.Find(r.Id);
        if (!node) return;
        switch (r.Type)
        {
        case EPin::Pin:   SetPinned(*node, true, Fmt(T("Clicked Pin to Favourites on \"%s\" (quick menu)"), node->Name.c_str()).c_str()); break;
        case EPin::Unpin: SetPinned(*node, false, ""); break;
        case EPin::Up:
        case EPin::Down:
            if (s_Tree.MovePinnedTo(r.Id, r.Target)) MarkDirty();
            break;
        case EPin::None: break;
        }
    }

    // The right-click menu on the last item drawn. Not drawn at all (no cost) until it's opened.
    // BeginPopupContextItem, but it also opens on a greyed-out entry (sending, or a blocked macro):
    // pinning sends nothing.
    void DrawPinContext(const Node& n)
    {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return;
        if (SectionOf(n) != ESection::Library) return; // a chained or scheduled macro (recently sent) is never a favourite
        const ImGuiID id = window->GetID("##pinctx");
        // In our windows over the game (the quick menu window, a folder button's window), a right-drag
        // on the game (turning the camera) that ends over a row doesn't open it: the press must begin
        // on the row too (SEC-071's rule, for the right button).
        const bool pressedHere = !s_MenuInWindow ||
                                 ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax()).Contains(ImGui::GetIO().MouseClickedPos[ImGuiMouseButton_Right]);
        if (ImGui::IsMouseReleased(ImGuiMouseButton_Right) && pressedHere &&
            ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByPopup | ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::OpenPopupEx(id, ImGuiPopupFlags_MouseButtonRight);
        if (!ImGui::BeginPopupEx(id, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings))
            return;
        const auto at = std::find(s_ShownPinned.begin(), s_ShownPinned.end(), n.Id);
        if (at == s_ShownPinned.end() && !(n.Favourite && s_Tree.IsPinned(n.Id)))
        {
            const bool can = QuickLists::CanPin(s_Tree, n);
            if (ImGui::MenuItem(T("Pin to Favourites"), nullptr, false, can)) s_PinRequest = {EPin::Pin, n.Id, 0};
            if (!can && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                ImGui::SetTooltip("%s", T("All the favourite places are taken: untick a favourite or unpin one first."));
        }
        else
        {
            if (ImGui::MenuItem(T("Unpin"))) s_PinRequest = {EPin::Unpin, n.Id, 0};
            if (at != s_ShownPinned.end()) // listed this frame (not while a search is shown)
            {
                const bool first = at == s_ShownPinned.begin();
                const bool last  = at + 1 == s_ShownPinned.end();
                if (ImGui::MenuItem(T("Move up"), nullptr, false, !first)) s_PinRequest = {EPin::Up, n.Id, *(at - 1)};
                if (ImGui::MenuItem(T("Move down"), nullptr, false, !last)) s_PinRequest = {EPin::Down, n.Id, *(at + 1)};
            }
        }
        ImGui::EndPopup();
    }

    // One macro entry: coloured by its first line's channel, its hotkey on the right, the preview
    // on hover. Clicking sends it (sending doesn't change the tree). aDim fades a favourite that
    // isn't active here; it still sends. True when the click started a send (or it's held for
    // chat); s_MenuSent says so too.
    bool DrawMenuMacro(const Node& n, const char* aName, bool aBusy, bool aDim = false)
    {
        const Node& message = MessageOf(n);
        const std::string keys = Hotkey::Fires(n.Hotkey) ? Hotkey::Display(n.Hotkey) : std::string(); // an off hotkey isn't shown
        const bool blocked = IsBlocked(n);
        ImVec4 color = ChannelColorVec(FirstChannel(n));
        if (aDim || blocked) color.w *= kDimAlpha;
        ImGui::PushStyleColor(ImGuiCol_Text, color);
        // The channels after the name (setting on), and a blocked one says why it's greyed out
        // ("Name (advanced option)"); only those entries build a string.
        std::string text;
        if ((s_ChannelTags || message.RandomLine) && !message.Lines.empty()) text = aName + MenuTagOf(n);
        if (blocked) text = Fmt(T("%s (advanced option)"), text.empty() ? aName : text.c_str());
        // A "##" in the name, or in a whisper recipient in its tag, would cut the rest off as an
        // ImGui label (SEC-052): the whole label goes through LabelText. The saved texts are unchanged.
        const char* label = text.empty() ? aName : text.c_str();
        std::string fixed;
        if (LabelText::NeedsFix(label))
        {
            fixed = LabelText::Label(label);
            label = fixed.c_str();
        }
        const bool clicked = ImGui::MenuItem(label, keys.empty() ? nullptr : keys.c_str(), false, !aBusy && !blocked) &&
                             PressStartedOnItem();
        ImGui::PopStyleColor();
        if (blocked && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("%s", T("Linked to a text file, an advanced option that's off:\n"
                                    "turn on \"Advanced options\" on the addon's options page to send it."));
        else if (ImGui::IsItemHovered()) MacroPreviewTooltip(n, aDim);
        DrawPinContext(n);
        if (!clicked || !SendMacro(n, s_MenuFrom)) return false;
        s_MenuSent = true;
        return true;
    }

    // A favourite folder as a sub-menu: everything in it, whatever the filters (what isn't active
    // here is faded). Folders without any macro are left out.
    bool BeginFolderMenu(const Node& aFolder, const char* aName, bool aDim)
    {
        const std::string fixedName = LabelText::NeedsFix(aName) ? LabelText::Label(aName) : std::string(); // SEC-052
        const char* aLabel = fixedName.empty() ? aName : fixedName.c_str();
        ImVec4 color = FolderColourVec(aFolder);
        if (aDim) color.w *= kDimAlpha;
        ImGui::PushStyleColor(ImGuiCol_Text, color);
        const bool open = ImGui::BeginMenu(aLabel);
        ImGui::PopStyleColor();
        return open; // the caller draws DrawPinContext after EndMenu (see there)
    }

    void DrawFavouriteFolderItems(const Node& aFolder, const Here& aHere)
    {
        const bool busy = Sender::IsBusy();
        const auto active = [&](const Node& m) { return IsActiveHere(m, aHere); };
        for (const auto& child : aFolder.Children)
        {
            const Node& n = *child;
            ImGui::PushID(static_cast<int>(n.Id ^ (n.Id >> 32)));
            if (n.IsFolder())
            {
                if (QuickLists::HasActive(n, nullptr)) // has a macro at all
                {
                    if (BeginFolderMenu(n, n.Name.c_str(), !QuickLists::HasActive(n, active)))
                    {
                        DrawFavouriteFolderItems(n, aHere);
                        ImGui::EndMenu();
                    }
                    DrawPinContext(n);
                }
            }
            else
            {
                DrawMenuMacro(n, n.Name.c_str(), busy, !active(n));
            }
            ImGui::PopID();
        }
    }

    void DrawQuickMenuItems(const Node& aFolder, const Here& aHere)
    {
        const bool busy = Sender::IsBusy();
        for (const auto& child : aFolder.Children)
        {
            const Node& n = *child;
            // Folder and macro siblings may share a name: give every entry its own ID.
            ImGui::PushID(static_cast<int>(n.Id ^ (n.Id >> 32)));
            if (n.IsFolder())
            {
                if (HasActiveMacros(n, aHere))
                {
                    ImGui::PushStyleColor(ImGuiCol_Text, FolderColourVec(n));
                    // SEC-052: only a name with "##" is copied, not every folder every frame.
                    const bool open = ImGui::BeginMenu(LabelText::NeedsFix(n.Name) ? LabelText::Label(n.Name).c_str() : n.Name.c_str());
                    ImGui::PopStyleColor();
                    if (open)
                    {
                        DrawQuickMenuItems(n, aHere);
                        ImGui::EndMenu();
                    }
                    DrawPinContext(n);
                }
            }
            else if (IsActiveHere(n, aHere))
            {
                DrawMenuMacro(n, n.Name.c_str(), busy);
            }
            ImGui::PopID();
        }
    }

    // --- The folder-in-place list (docs/design.md, "Quick menu window") -----------------------------
    // A folder's contents as rows in a window of ours: a folder row opens and closes in place (an
    // indented list under it, like the library tree) and stays as it is while you click elsewhere;
    // a macro row sends. Used by the quick menu window (for the tree under Favourites and Recently
    // sent, and for a favourite folder's contents) and meant for the on-screen folder buttons'
    // windows too: it needs no search and no recent list, only the folder, where you are and the
    // open folders. Drawing it never changes the tree (a right-click's pin is applied after).

    // One folder row. True when it's open (draw its contents, then ImGui::TreePop).
    bool FolderRow(const Node& aFolder, const char* aLabel, bool aDim, FolderList& aState)
    {
        const ImGuiID id = ImGui::GetID("##folder");
        const bool open = aState.Open.count(id) != 0;
        ImGui::SetNextItemOpen(open, ImGuiCond_Always);
        ImVec4 color = FolderColourVec(aFolder);
        if (aDim) color.w *= kDimAlpha;
        ImGui::PushStyleColor(ImGuiCol_Text, color);
        // A formatted label is drawn whole, "##" and all (SEC-052: nothing in a name is cut off).
        const bool nowOpen = ImGui::TreeNodeEx("##folder", ImGuiTreeNodeFlags_SpanAvailWidth, "%s", aLabel);
        ImGui::PopStyleColor();
        if (ImGui::IsItemToggledOpen())
        {
            if (nowOpen) aState.Open.insert(id);
            else aState.Open.erase(id);
        }
        DrawPinContext(aFolder);
        return nowOpen;
    }

    // aFolder's contents. aAll (a favourite folder): everything inside, whatever the filters, with
    // what isn't active here faded and sub-folders without any macro left out; otherwise only what's
    // active here, and folders without an active macro left out (as in the quick menu's sub-menus).
    // True when a macro in it started sending (or is held for chat).
    bool DrawFolderList(const Node& aFolder, const Here& aHere, FolderList& aState, bool aAll)
    {
        const bool busy = Sender::IsBusy();
        bool sent = false;
        for (const auto& child : aFolder.Children)
        {
            const Node& n = *child;
            ImGui::PushID(static_cast<int>(n.Id ^ (n.Id >> 32))); // folder and macro siblings may share a name
            if (n.IsFolder())
            {
                const bool show = aAll ? QuickLists::HasActive(n, nullptr) : HasActiveMacros(n, aHere);
                if (show && FolderRow(n, n.Name.c_str(), aAll && !HasActiveMacros(n, aHere), aState))
                {
                    sent = DrawFolderList(n, aHere, aState, aAll) || sent;
                    ImGui::TreePop();
                }
            }
            else
            {
                const bool active = IsActiveHere(n, aHere);
                if (aAll || active)
                {
                    // SEC-052: the name goes through LabelText in DrawMenuMacro.
                    sent = DrawMenuMacro(n, n.Name.c_str(), busy, !active) || sent;
                }
            }
            ImGui::PopID();
        }
        return sent;
    }


    // --- Chains in the quick menu (docs/design.md, "Chained macros") -----------------------------------
    // After the library's folders: a Chains row (opening in place in the window, a sub-menu in the
    // Quick Access menu) with the folders of chains and every chain that has a macro active here.
    // A chain's row reads "Meta formups: 2/4 Formup: Tangled Depths"; a click sends the current
    // step (never moving the chain). Its step can't be sent here (not set for this map, or
    // blocked): the row is faded and does nothing. Chains are never favourites, so no pin menu.

    void ChainTooltip(const Node& aChain, int aShow, int aCurrent, OnScreenButtons::EState aState, const char* aClick, const char* aMore);

    OnScreenButtons::EState ChainStateHere(const Node& aChain, const Here& aHere)
    {
        OnScreenButtons::Facts f;
        f.Exists  = true;
        f.IsChain = true;
        f.IsFolder = true;
        if (const Node* cur = ChainCurrent(aChain))
        {
            f.HasSteps   = true;
            f.Blocked    = IsBlocked(*cur);
            f.ActiveHere = IsActiveHere(*cur, aHere);
        }
        return OnScreenButtons::StateOf(f);
    }

    // One chain's row. True when the click started a send (or it's held for chat).
    bool DrawMenuChain(const Node& aChain, const Here& aHere, bool aBusy)
    {
        const Node* cur = ChainCurrent(aChain);
        if (!cur) return false;
        const int step = ChainStep(aChain);
        const OnScreenButtons::EState state = ChainStateHere(aChain, aHere);
        const bool can = OnScreenButtons::Acts(state);
        const std::string label = LabelText::Label(Fmt(T("%s: %s %s"), aChain.Name.c_str(),
                                                       ChainSteps::Counter(step, aChain.Children.size()).c_str(), cur->Name.c_str()));
        ImVec4 color = ChannelColorVec(FirstChannel(*cur));
        if (!can) color.w *= kDimAlpha;
        ImGui::PushStyleColor(ImGuiCol_Text, color);
        const bool clicked = ImGui::MenuItem(label.c_str(), nullptr, false, can && !aBusy) && PressStartedOnItem();
        ImGui::PopStyleColor();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ChainTooltip(aChain, step, step, state, can ? T("Click to send this step. It doesn't move the chain: use its on-screen window's Next.")
                                                         : nullptr, nullptr);
        if (!clicked || !SendMacro(*cur, s_MenuFrom)) return false;
        s_MenuSent = true;
        return true;
    }

    // A row that opens in place, without the pin menu (the Chains and Scheduled rows and the folders in them).
    bool ChainsFolderRow(const char* aLabel, const ImVec4& aColour, FolderList& aState)
    {
        const ImGuiID id = ImGui::GetID("##folder");
        ImGui::SetNextItemOpen(aState.Open.count(id) != 0, ImGuiCond_Always);
        ImGui::PushStyleColor(ImGuiCol_Text, aColour);
        const bool nowOpen = ImGui::TreeNodeEx("##folder", ImGuiTreeNodeFlags_SpanAvailWidth, "%s", aLabel); // SEC-052: drawn whole
        ImGui::PopStyleColor();
        if (ImGui::IsItemToggledOpen())
        {
            if (nowOpen) aState.Open.insert(id);
            else aState.Open.erase(id);
        }
        return nowOpen;
    }

    // The Chains or Scheduled row, or a folder in them: it opens in place in the quick menu window
    // (aInPlace), or is a sub-menu in the Quick Access menu (nullptr). aDraw draws what's in it.
    template <typename F>
    void DrawMenuSection(const char* aName, const ImVec4& aColour, FolderList* aInPlace, F&& aDraw)
    {
        if (aInPlace)
        {
            if (!ChainsFolderRow(aName, aColour, *aInPlace)) return;
            aDraw();
            ImGui::TreePop();
            return;
        }
        ImGui::PushStyleColor(ImGuiCol_Text, aColour);
        // SEC-052: only a name with "##" is copied, not every folder every frame.
        const bool open = ImGui::BeginMenu(LabelText::NeedsFix(aName) ? LabelText::Label(aName).c_str() : aName);
        ImGui::PopStyleColor();
        if (!open) return;
        aDraw();
        ImGui::EndMenu();
    }

    // The chains and folders of chains in aFolder that have a macro active here. aInPlace: the
    // quick menu window (rows open in place); nullptr: the Quick Access menu (sub-menus).
    void DrawMenuChainsIn(const Node& aFolder, const Here& aHere, FolderList* aInPlace)
    {
        const bool busy = Sender::IsBusy();
        for (const auto& child : aFolder.Children)
        {
            const Node& n = *child;
            if (!n.IsFolder() || !HasActiveMacros(n, aHere)) continue;
            ImGui::PushID(static_cast<int>(n.Id ^ (n.Id >> 32)));
            if (n.IsChain()) DrawMenuChain(n, aHere, busy);
            else DrawMenuSection(n.Name.c_str(), FolderColourVec(n), aInPlace, [&] { DrawMenuChainsIn(n, aHere, aInPlace); });
            ImGui::PopID();
        }
    }

    // The Chains row, after the library's folders: only when a chain has a macro active here.
    void DrawMenuChains(const Here& aHere, FolderList* aInPlace)
    {
        const Node& chains = s_Tree.Chains();
        if (!HasActiveMacros(chains, aHere)) return;
        ImGui::PushID("##menuchains");
        DrawMenuSection(T("Chains"), kChainsColor, aInPlace, [&] { DrawMenuChainsIn(chains, aHere, aInPlace); });
        ImGui::PopID();
    }

    // The quick menu's search finds chains by their name only (case and accents ignored), active
    // here. Worked out again only when the text, where you are or the library changes. The rows
    // never send on Enter (owner, 2026-12-16: only a click), and the arrow keys skip them.
    struct ChainSearch
    {
        bool        Valid = false;
        std::string Query;
        uint8_t     Mode  = 0;
        uint32_t    MapId = 0;
        uint64_t    Gen   = ~0ull;
        double      At    = 0.0;
        std::vector<const Node*> Found; // valid while s_TreeGen is unchanged
    };
    ChainSearch s_MenuChainSearch;

    void CollectChainMatches(const Node& aFolder, const std::string& aFolded, const Here& aHere, std::vector<const Node*>& aOut)
    {
        for (const auto& c : aFolder.Children)
        {
            if (!c->IsFolder()) continue;
            if (!c->IsChain()) CollectChainMatches(*c, aFolded, aHere, aOut);
            else if (HasActiveMacros(*c, aHere) && Search::Fold(c->Name).find(aFolded) != std::string::npos) aOut.push_back(c.get());
        }
    }

    const std::vector<const Node*>& MenuChainMatches(const std::string& aQuery, const Here& aHere)
    {
        ChainSearch& c = s_MenuChainSearch;
        const double now = ImGui::GetTime();
        if (!(c.Valid && c.Query == aQuery && c.Mode == aHere.Mode && c.MapId == aHere.MapId && c.Gen == s_TreeGen &&
              now >= c.At && now - c.At < kCacheRefreshSec))
        {
            c.Valid = true;
            c.Query = aQuery;
            c.Mode  = aHere.Mode;
            c.MapId = aHere.MapId;
            c.Gen   = s_TreeGen;
            c.At    = now;
            c.Found.clear();
            const std::string folded = Search::Fold(Search::Trim(aQuery));
            if (!folded.empty()) CollectChainMatches(s_Tree.Chains(), folded, aHere, c.Found);
        }
        return c.Found;
    }

    // --- Scheduled macros in the quick menu (docs/design.md, "Scheduled macros") ---------------------------
    // Below Chains: every scheduled macro and, in a Schedule Chains folder, every schedule chain (its stages
    // aren't listed), also those not set for this map (faded), with its schedule or start time at the
    // right, or its state while its box is open. A click only opens the box (or points an open one out)
    // and closes the menu: nothing is sent from here.

    const std::string& BoxWhen(const ScheduleBoxes::Box& aBox); // below, with the boxes
    void ButtonTipLines(const Node& aMacro);                    // below, with the on-screen buttons

    // The rows' schedules in words, kept until the library or the language changes, and at most
    // kCacheRefreshSec.
    struct ScheduleTitles
    {
        std::unordered_map<uint64_t, std::string> Texts; // by the macro's or schedule chain's id
        uint64_t                                  Gen  = ~0ull;
        double                                    At   = -1.0;
        const Localization::Catalog*              Lang = nullptr;
    };
    ScheduleTitles s_MenuScheduleTitles;

    const std::string& MenuScheduleOf(const Node& aItem)
    {
        ScheduleTitles& t = s_MenuScheduleTitles;
        const double now = ImGui::GetTime();
        if (t.Gen != s_TreeGen || t.Lang != Localization::Active() || now < t.At || now - t.At >= kCacheRefreshSec)
        {
            t.Texts.clear();
            t.Gen  = s_TreeGen;
            t.At   = now;
            t.Lang = Localization::Active();
        }
        const auto hit = t.Texts.find(aItem.Id);
        if (hit != t.Texts.end()) return hit->second;
        return t.Texts.emplace(aItem.Id, aItem.IsSeries() ? ScheduleChain::StartWords(aItem.Start, s_12Hours)
                                                          : Schedule::Title(aItem.Schedule, s_12Hours, true)).first->second;
    }

    // A schedule chain's stages for its tooltip: "2. 1st Hour  every 10 min, 6 times".
    void SeriesTipLines(const Node& aSeries)
    {
        if (!aSeries.Note.empty()) ImGui::TextDisabled("%s", aSeries.Note.c_str());
        ImGui::Separator();
        if (aSeries.Children.empty()) ImGui::TextDisabled("%s", T("No stages yet."));
        for (size_t i = 0; i < aSeries.Children.size(); i++)
        {
            const Node& stage = *aSeries.Children[i];
            ImGui::TextUnformatted((std::to_string(i + 1) + ". " + stage.Name).c_str());
            ImGui::SameLine();
            ImGui::TextDisabled("%s", ScheduleChain::StageWords(stage.Stage, true).c_str());
        }
    }

    // A scheduled macro's or a schedule chain's row.
    void DrawMenuScheduledItem(const Node& n, const Here& aHere)
    {
        const bool series = n.IsSeries();
        const ScheduleBoxes::Box* box = s_Boxes.Find(n.Id);
        const bool active = series ? HasActiveMacros(n, aHere) : IsActiveHere(n, aHere);
        const bool can    = CanOpenBox(n);
        ImVec4 color = series ? FolderColourVec(n) : ChannelColorVec(FirstChannel(n));
        if (!active) color.w *= kDimAlpha;
        const std::string& when = box ? BoxWhen(*box) : MenuScheduleOf(n);
        ImGui::PushStyleColor(ImGuiCol_Text, color);
        const bool clicked = ImGui::MenuItem(LabelText::NeedsFix(n.Name) ? LabelText::Label(n.Name).c_str() : n.Name.c_str(), when.c_str(),
                                             box != nullptr, can) &&
                             PressStartedOnItem();
        ImGui::PopStyleColor();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        {
            ImGui::BeginTooltip();
            UiFont::PushTooltipWrap();
            ImGui::TextUnformatted(n.Name.c_str());
            if (!active) ImGui::TextDisabled("%s", T("Not set for this map or game mode."));
            if (series) SeriesTipLines(n);
            else ButtonTipLines(n);
            ImGui::Separator();
            ImGui::TextUnformatted(OpenBoxHint(n));
            if (can) ImGui::TextDisabled("%s", (series ? ScheduleChain::StartWords(n.Start, s_12Hours) : Schedule::Words(n.Schedule, s_12Hours)).c_str());
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }
        if (!clicked) return;
        OpenBox(n, series ? T("Clicked a schedule chain in the quick menu") : T("Clicked a scheduled macro in the quick menu"));
        s_MenuSent = true; // done with the menu: its window closes
    }

    // The scheduled macros (or schedule chains) and folders in aFolder. aInPlace as in DrawMenuChainsIn.
    // Folders without any macro, and schedule chains without a stage, are left out.
    void DrawMenuScheduledIn(const Node& aFolder, const Here& aHere, FolderList* aInPlace)
    {
        for (const auto& child : aFolder.Children)
        {
            const Node& n = *child;
            if (n.IsFolder() && !QuickLists::HasActive(n, nullptr)) continue;
            ImGui::PushID(static_cast<int>(n.Id ^ (n.Id >> 32)));
            if (n.IsMacro() || n.IsSeries()) DrawMenuScheduledItem(n, aHere);
            else DrawMenuSection(n.Name.c_str(), FolderColourVec(n), aInPlace, [&] { DrawMenuScheduledIn(n, aHere, aInPlace); });
            ImGui::PopID();
        }
    }

    // The Scheduled row, after Chains: only when there's a scheduled macro or a schedule chain. The chains are
    // in their own folder, first inside it, as in the library.
    void DrawMenuScheduled(const Here& aHere, FolderList* aInPlace)
    {
        const Node& top = s_Tree.Scheduled();
        if (ScheduledCount() == 0 && SeriesCount() == 0) return;
        ImGui::PushID("##menuscheduled");
        DrawMenuSection(T("Scheduled"), kScheduledColor, aInPlace, [&] {
            if (SeriesCount() > 0)
            {
                ImGui::PushID("##menuschedulechains");
                DrawMenuSection(T("Schedule Chains"), kScheduledColor, aInPlace, [&] { DrawMenuScheduledIn(s_Tree.ScheduleChains(), aHere, aInPlace); });
                ImGui::PopID();
            }
            DrawMenuScheduledIn(top, aHere, aInPlace);
        });
        ImGui::PopID();
    }

    // The quick menu's search finds scheduled macros and schedule chains by their name only, like chains, on every map.
    // Worked out again only when the text or the library changes.
    struct ScheduledSearch
    {
        std::string Query;
        uint64_t    Gen = ~0ull;
        std::vector<const Node*> Found; // valid while s_TreeGen is unchanged
    };
    ScheduledSearch s_MenuScheduledSearch;

    void CollectScheduledMatches(const Node& aFolder, const std::string& aFolded, std::vector<const Node*>& aOut)
    {
        for (const auto& c : aFolder.Children)
            if (c->IsPlainFolder()) CollectScheduledMatches(*c, aFolded, aOut);
            else if (Search::Fold(c->Name).find(aFolded) != std::string::npos) aOut.push_back(c.get());
    }

    const std::vector<const Node*>& MenuScheduledMatches(const std::string& aQuery)
    {
        ScheduledSearch& c = s_MenuScheduledSearch;
        if (c.Gen != s_TreeGen || c.Query != aQuery)
        {
            c.Query = aQuery;
            c.Gen   = s_TreeGen;
            c.Found.clear();
            const std::string folded = Search::Fold(Search::Trim(aQuery));
            if (!folded.empty())
            {
                CollectScheduledMatches(s_Tree.Scheduled(), folded, c.Found);
                CollectScheduledMatches(s_Tree.ScheduleChains(), folded, c.Found);
            }
        }
        return c.Found;
    }

    // The quick menu's search box. The quick menu window and the Quick Access menu each have their own; the
    // text is cleared whenever the menu wasn't drawn the frame before (it was closed).
    struct MenuSearch
    {
        char Buf[128]  = {};
        int  LastFrame = -2;
        ImGuiID Id     = 0;     // the box's ImGui ID (the window lets go of it when it closes)
        // The highlighted search result (up/down move it, Enter sends it), and the text it was
        // picked for: a new text starts again at the first one that can be sent.
        int         Pick = -1;
        uint64_t    PickId = 0; // the macro at Pick, so a change in the results doesn't move the pick
        std::string PickQuery;
    };
    MenuSearch     s_MenuWinSearch; // the quick menu window's
    MenuSearch     s_QaSearch;
    Search::Result s_MenuResult;
    SearchCache    s_MenuCache; // what s_MenuResult was worked out for (ActiveOnly is always true)
    constexpr size_t kMenuResultsMax = 30;

    // The folders a search result sits in, "A > B" ("" at the top level).
    std::string MenuPath(const Node& aNode)
    {
        std::vector<const Node*> chain;
        for (const Node* n = aNode.Parent; n && n->Parent; n = n->Parent) chain.push_back(n);
        std::string path;
        for (auto it = chain.rbegin(); it != chain.rend(); ++it) path += (path.empty() ? "" : " > ") + (*it)->Name;
        return path;
    }

    void CollectShownMacros(const Node& aFolder, const Search::Result& aResult, std::vector<const Node*>& aOut)
    {
        for (const auto& c : aFolder.Children)
        {
            if (!aResult.Shows(c->Id)) continue;
            if (c->IsMacro()) aOut.push_back(c.get());
            else CollectShownMacros(*c, aResult, aOut);
        }
    }

    // The search results: a flat list of the macros active here that match, with their folders.
    // While the search box has the keyboard, up and down move the highlight (skipping macros that
    // can't be sent) and Enter sends the highlighted one; it starts on the first that can be sent.
    // The keys never reach the game: the box holds the keyboard (ImGui wants text input).
    void DrawMenuResults(const Here& aHere, MenuSearch& aSearch, const std::string& aQuery, bool aEnter, bool aBoxActive)
    {
        // Worked out again only when the text, where you are or the library changed (or twice a
        // second anyway), not every frame.
        const double now = ImGui::GetTime();
        SearchCache& c = s_MenuCache;
        const bool same = c.Valid && c.Query == aQuery && c.Mode == aHere.Mode && c.MapId == aHere.MapId &&
                          c.Gen == s_TreeGen && c.Lang == Localization::Active() && now >= c.At &&
                          now - c.At < kCacheRefreshSec;
        if (!same)
        {
            Search::Where where;
            where.ActiveOnly = true;
            where.Mode       = aHere.Mode;
            where.MapId      = aHere.MapId;
            RunSearch(aQuery, where, s_MenuResult);
            c.Valid = true;
            c.Query = aQuery;
            c.Mode  = aHere.Mode;
            c.MapId = aHere.MapId;
            c.Gen   = s_TreeGen;
            c.Lang  = Localization::Active();
            c.At    = now;
        }
        std::vector<const Node*> found;
        CollectShownMacros(s_Tree.Root(), s_MenuResult, found);
        const bool busy = Sender::IsBusy();
        const std::vector<const Node*>& chains = MenuChainMatches(aQuery, aHere); // chains by name
        const auto drawChains = [&]()
        {
            if (chains.empty()) return;
            ImGui::TextColored(kChainsColor, "%s", T("Chains"));
            ImGui::PushID("##chainresults");
            for (size_t i = 0; i < chains.size() && i < kMenuResultsMax; i++)
            {
                ImGui::PushID(static_cast<int>(i));
                DrawMenuChain(*chains[i], aHere, busy); // a click only: Enter never sends a chain
                ImGui::PopID();
            }
            ImGui::PopID();
        };
        const std::vector<const Node*>& scheduled = MenuScheduledMatches(aQuery); // and scheduled macros and schedule chains
        const auto drawScheduled = [&]()
        {
            if (scheduled.empty()) return;
            ImGui::TextColored(kScheduledColor, "%s", T("Scheduled"));
            ImGui::PushID("##scheduledresults");
            for (size_t i = 0; i < scheduled.size() && i < kMenuResultsMax; i++)
            {
                ImGui::PushID(static_cast<int>(i));
                DrawMenuScheduledItem(*scheduled[i], aHere); // a click only, and it opens the box
                ImGui::PopID();
            }
            ImGui::PopID();
        };
        if (found.empty())
        {
            if (chains.empty() && scheduled.empty())
            {
                ImGui::TextDisabled(T("No macro active here matches \"%s\"."), Search::Trim(aQuery).c_str());
                return;
            }
            if (busy) ImGui::TextColored(kWarnColor, T("Sending..."));
            drawChains();
            drawScheduled();
            return;
        }
        if (busy) ImGui::TextColored(kWarnColor, T("Sending..."));

        const int shown = static_cast<int>(std::min(found.size(), kMenuResultsMax));
        const auto sendable = [&](int i) { return i >= 0 && i < shown && !IsBlocked(*found[static_cast<size_t>(i)]); };
        const auto idAt     = [&](int i) { return found[static_cast<size_t>(i)]->Id; };
        if (aSearch.PickQuery == aQuery && aSearch.Pick >= 0 && (!sendable(aSearch.Pick) || idAt(aSearch.Pick) != aSearch.PickId))
        {
            // The results moved (the library or the map changed): follow the picked macro, not its place.
            aSearch.Pick = -1;
            for (int i = 0; i < shown && aSearch.Pick < 0; i++)
                if (idAt(i) == aSearch.PickId && sendable(i)) aSearch.Pick = i;
        }
        if (aSearch.PickQuery != aQuery || !sendable(aSearch.Pick))
        {
            // A new text (or the highlighted one went): the first that can be sent; none if all are blocked.
            aSearch.PickQuery = aQuery;
            aSearch.Pick      = -1;
            for (int i = 0; i < shown && aSearch.Pick < 0; i++)
                if (sendable(i)) aSearch.Pick = i;
        }
        bool moved = false;
        if (aBoxActive && aSearch.Pick >= 0)
        {
            const int step = ImGui::IsKeyPressed(ImGui::GetKeyIndex(ImGuiKey_DownArrow)) ? 1
                           : ImGui::IsKeyPressed(ImGui::GetKeyIndex(ImGuiKey_UpArrow))   ? -1
                                                                                          : 0;
            for (int k = 1; step != 0 && k <= shown; k++) // round the list, skipping what can't be sent
            {
                const int i = ((aSearch.Pick + step * k) % shown + shown) % shown;
                if (!sendable(i)) continue;
                moved        = i != aSearch.Pick;
                aSearch.Pick = i;
                break;
            }
        }
        aSearch.PickId = aSearch.Pick >= 0 ? idAt(aSearch.Pick) : 0;

        for (int i = 0; i < shown; i++)
        {
            const Node& n = *found[static_cast<size_t>(i)];
            const std::string path = MenuPath(n);
            const std::string label = path.empty() ? n.Name : n.Name + "  (" + path + ")";
            ImGui::PushID(static_cast<int>(n.Id ^ (n.Id >> 32)));
            const bool picked = i == aSearch.Pick;
            ImDrawList* dl = ImGui::GetWindowDrawList();
            if (picked) // the highlight goes behind the entry's text
            {
                dl->ChannelsSplit(2);
                dl->ChannelsSetCurrent(1);
            }
            DrawMenuMacro(n, label.c_str(), busy);
            if (picked)
            {
                dl->ChannelsSetCurrent(0);
                dl->AddRectFilled(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), ImGui::GetColorU32(ImGuiCol_Header),
                                  ImGui::GetStyle().FrameRounding);
                dl->ChannelsMerge();
                if (moved) ImGui::SetScrollHereY(0.5f); // keep it in view
            }
            ImGui::PopID();
        }
        if (found.size() > kMenuResultsMax)
            ImGui::TextDisabled(T("...and %zu more: type more to narrow it down."), found.size() - kMenuResultsMax);
        drawChains();
        drawScheduled();
        // Enter sends the highlighted one; if none can be sent (all blocked), the menu stays open, faded.
        if (aEnter && !busy && sendable(aSearch.Pick))
        {
            if (SendMacro(*found[static_cast<size_t>(aSearch.Pick)], ESendFrom::Menu)) s_MenuSent = true;
            ImGui::CloseCurrentPopup(); // the Quick Access menu (nothing in the quick menu window: it closes on s_MenuSent)
        }
    }

    // A small pin in a box aW wide and aH high at aPos: a round head over a needle, tilted. Faded
    // like the entry when it isn't active here.
    void DrawPinIcon(const ImVec2& aPos, float aW, float aH, bool aActive)
    {
        ImVec4 c = ImGui::GetStyleColorVec4(ImGuiCol_Text);
        if (!aActive) c.w *= kDimAlpha;
        const ImU32 col = ImGui::GetColorU32(c);
        const float u  = std::min(aW, aH) * 0.5f;
        const ImVec2 mid(aPos.x + aW * 0.5f, aPos.y + aH * 0.5f);
        const ImVec2 head(mid.x + u * 0.28f, mid.y - u * 0.34f);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddLine(ImVec2(mid.x - u * 0.55f, mid.y + u * 0.6f), head, col, std::max(1.0f, std::floor(u * 0.18f)));
        dl->AddCircleFilled(head, u * 0.42f, col, 10);
    }

    // Above the folders: the favourites (on every map; faded where they're not active) and the
    // recently sent macros that are active here. aInPlace (the quick menu window): a favourite
    // folder opens in place instead of as a sub-menu.
    void DrawQuickLists(const Here& aHere, FolderList* aInPlace)
    {
        const QuickLists::Lists ls = QuickLists::Build(s_Tree, s_Recent, s_RecentCount,
                                                       [&](const Node& n) { return IsActiveHere(n, aHere); });
        if (ls.Favourites.empty() && ls.Recent.empty()) return;
        const bool busy = Sender::IsBusy();
        const auto label = [](const Node& n)
        {
            // Recently sent: a chain's macro as "Chain: macro" (docs/design.md, "Chained macros"), a stage too.
            if (const Node* chain = ChainOrSeriesOf(n)) return Fmt(T("%s: %s"), chain->Name.c_str(), n.Name.c_str());
            const std::string path = InScheduled(n) ? FoldersAbove(n) : MenuPath(n); // a scheduled one's starts with "Scheduled"
            return path.empty() ? n.Name : n.Name + "  (" + path + ")";
        };
        if (!ls.Favourites.empty())
        {
            ImGui::TextDisabled("%s", T("Favourites"));
            // Pinned rows are marked with a pin at their left; with any pinned, every row of the
            // list leaves room for it so the names line up.
            s_ShownPinned.clear();
            for (const QuickLists::Favourite& f : ls.Favourites)
                if (f.Pinned) s_ShownPinned.push_back(f.Item->Id);
            const float pinW = s_ShownPinned.empty() ? 0.0f : std::floor(ImGui::GetFontSize() * 1.0f);
            ImGui::PushID(1); // the same macro can be in the tree below too
            for (const QuickLists::Favourite& f : ls.Favourites)
            {
                const Node& n = *f.Item;
                ImGui::PushID(static_cast<int>(n.Id ^ (n.Id >> 32)));
                if (pinW > 0.0f)
                {
                    if (f.Pinned) DrawPinIcon(ImGui::GetCursorScreenPos(), pinW, ImGui::GetTextLineHeight(), f.Active);
                    ImGui::Indent(pinW);
                }
                if (n.IsMacro()) DrawMenuMacro(n, label(n).c_str(), busy, !f.Active);
                else if (aInPlace)
                {
                    if (FolderRow(n, label(n).c_str(), !f.Active, *aInPlace)) // with its own pin menu
                    {
                        if (!QuickLists::HasActive(n, nullptr)) ImGui::TextDisabled("%s", T("No macros in this folder yet."));
                        DrawFolderList(n, aHere, *aInPlace, true);
                        ImGui::TreePop();
                    }
                }
                else
                {
                    if (BeginFolderMenu(n, label(n).c_str(), !f.Active))
                    {
                        if (!QuickLists::HasActive(n, nullptr)) ImGui::TextDisabled("%s", T("No macros in this folder yet."));
                        DrawFavouriteFolderItems(n, aHere);
                        ImGui::EndMenu();
                    }
                    DrawPinContext(n);
                }
                if (pinW > 0.0f) ImGui::Unindent(pinW);
                ImGui::PopID();
            }
            ImGui::PopID();
        }
        if (!ls.Recent.empty())
        {
            ImGui::TextDisabled("%s", T("Recently sent"));
            ImGui::PushID(2);
            for (const Node* n : ls.Recent)
            {
                ImGui::PushID(static_cast<int>(n->Id ^ (n->Id >> 32)));
                DrawMenuMacro(*n, label(*n).c_str(), busy);
                ImGui::PopID();
            }
            ImGui::PopID();
        }
        ImGui::Separator();
    }

    // The scrolling list under the quick menu window's search box: as wide as what it held last
    // frame (at least the search box) and as tall, up to what the screen allows (the whole window at
    // most QuickWindow::kMaxHeightShare of the screen), then it scrolls inside. Its own NoNav: a
    // click in it never gives the keyboard to the menu.
    bool BeginMenuList(MenuWindow& w, float aMinW)
    {
        const float screenH = ImGui::GetIO().DisplaySize.y;
        const float maxH    = QuickWindow::MaxListHeight(screenH, w.OtherH, ImGui::GetFrameHeightWithSpacing() * 3.0f);
        const bool scrolls  = w.ListH > maxH;
        const float width   = std::max(w.ListW + (scrolls ? ImGui::GetStyle().ScrollbarSize : 0.0f), aMinW);
        const float height  = std::max(1.0f, std::min(w.ListH, maxH));
        w.ListShownH = height;
        // NoInputs while the window is still unseen: a child doesn't take it from its parent.
        return ImGui::BeginChild("##menulist", ImVec2(width, height), false,
                                 ImGuiWindowFlags_NoNav | (w.Appearing > 0 ? ImGuiWindowFlags_NoInputs : 0));
    }

    void EndMenuList(MenuWindow& w, bool aDrawn)
    {
        if (aDrawn) // what it held, for next frame's size
        {
            const ImGuiWindow* cw = ImGui::GetCurrentWindow();
            w.ListW = std::max(0.0f, cw->DC.CursorMaxPos.x - cw->DC.CursorStartPos.x);
            w.ListH = std::max(0.0f, cw->DC.CursorMaxPos.y - cw->DC.CursorStartPos.y);
        }
        ImGui::EndChild();
    }

    // The quick menu's contents. aWin (the hotkey window): the list under the search box scrolls
    // inside it, and folders open in place; without it (the Quick Access right-click menu) folders
    // are sub-menus as before.
    void DrawQuickMenu(MenuSearch& aSearch, MenuWindow* aWin = nullptr)
    {
        const int frame = ImGui::GetFrameCount();
        if (aSearch.LastFrame != frame - 1 && aSearch.LastFrame != frame) aSearch.Buf[0] = '\0';
        aSearch.LastFrame = frame;
        s_ShownPinned.clear(); // filled by DrawQuickLists; empty while a search is shown
        if (aWin) aWin->ListShownH = 0.0f;

        const Here here = WhereAmI();
        // Favourites show on every map, so the menu has something to list whenever one is marked.
        if (!HasActiveMacros(s_Tree.Root(), here) && !HasActiveMacros(s_Tree.Chains(), here) && ScheduledCount() == 0 &&
            SeriesCount() == 0 && QuickLists::CountFavourites(s_Tree) == 0)
            ImGui::TextDisabled("%s", s_Tree.Root().Children.empty() ? T("No macros yet: open the library to make one.")
                                                                      : T("No macros for this map."));
        else
        {
            // As wide as its hint (it was cut off at a fixed width), and at least 220 px at the base size.
            const char* hint = T("Search (arrows pick, Enter sends)");
            ImGui::SetNextItemWidth(std::max(UiFont::Px(220.0f), ImGui::CalcTextSize(hint).x + ImGui::GetStyle().FramePadding.x * 2.0f));
            aSearch.Id = ImGui::GetID("##menusearch");
            ForgetOldUndo("##menusearch", aSearch.Buf);
            const bool enter = ImGui::InputTextWithHint("##menusearch", hint, aSearch.Buf, sizeof(aSearch.Buf),
                                                        ImGuiInputTextFlags_EnterReturnsTrue);
            const bool boxActive = ImGui::IsItemActive();
            const float boxW = ImGui::GetItemRectSize().x;
            // Up and down pick a result below, so keyboard navigation (where Nexus turns it on)
            // mustn't take them and move out of the box.
            if (boxActive) GImGui->ActiveIdUsingNavDirMask |= (1u << ImGuiDir_Up) | (1u << ImGuiDir_Down);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip(T("Finds the macros active here by name, line text, recipient, hotkey or note.\n"
                                  "Up and down pick one, Enter sends it.\n"
                                  "Chains are found by name: click one to send its current step (Enter never sends a chain).\n"
                                  "So are scheduled macros and schedule chains: click one to open its box."));
            const std::string query = aSearch.Buf;
            const bool listDrawn = aWin ? BeginMenuList(*aWin, boxW) : true;
            if (listDrawn)
            {
                if (!Search::Trim(query).empty()) DrawMenuResults(here, aSearch, query, enter, boxActive);
                else
                {
                    if (Sender::IsBusy()) ImGui::TextColored(kWarnColor, T("Sending..."));
                    DrawQuickLists(here, aWin ? &aWin->Folders : nullptr);
                    if (aWin) DrawFolderList(s_Tree.Root(), here, aWin->Folders, false);
                    else DrawQuickMenuItems(s_Tree.Root(), here);
                    DrawMenuChains(here, aWin ? &aWin->Folders : nullptr); // after the folders, as in the library
                    DrawMenuScheduled(here, aWin ? &aWin->Folders : nullptr);
                }
            }
            if (aWin) EndMenuList(*aWin, listDrawn);
        }
        ApplyPinRequest(); // after every entry is drawn: a right-click's pin, unpin or move
        ImGui::Separator();
        if (ImGui::MenuItem(s_ShowMainWindow ? T("Hide macro library") : T("Open macro library")) && PressStartedOnItem())
            s_ShowMainWindow = !s_ShowMainWindow;
    }

    // --- The quick menu window (docs/design.md, "Quick menu window") -----------------------------------
    // Opened and closed by the quick menu's Nexus keybind. It opens at the mouse pointer (or at the
    // remembered spot with "Keep it here" ticked), fully on the screen; a thin strip at the top drags
    // it. With "Keep the quick menu open until I send a macro" on it stays open through clicks,
    // folders and searches, and closes after one send; off, a click outside it closes it too. The
    // key again, the idle timer, Escape while it has focus, a map change and the game losing focus
    // always close it. It never takes the keyboard except in its search box when clicked (through
    // TextInput, like every text field of ours), and no key or mouse message is stopped for it.

    constexpr int kMenuAppearFrames = 3; // unseen while its list's and its own auto size settle
    bool MumbleMoving(double aWithinSec); // below: MumbleLink's tick moved this recently

    QuickWindow::Vec ScreenSize()
    {
        const ImVec2 d = ImGui::GetIO().DisplaySize;
        return {d.x, d.y};
    }

    void PlaceQuickMenu(MenuWindow& w)
    {
        const QuickWindow::Vec screen = ScreenSize();
        // The first opening has no size yet: a guess, corrected while it's still unseen.
        const QuickWindow::Vec size = w.Size.X > 0.0f ? w.Size : QuickWindow::Vec{Px(260.0f), Px(320.0f)};
        w.Pos = s_MenuLock ? QuickWindow::AtSpot(s_MenuSpot, size, screen, w.Anchor)
                           : QuickWindow::AtPointer(w.Anchor, size, screen);
    }

    void SaveMenuSpot(const MenuWindow& w)
    {
        s_MenuSpot = QuickWindow::SpotFor(w.Pos, ScreenSize());
        if (s_MenuSpot.Valid && !Storage::SaveSetting(QuickWindow::kPosSetting, QuickWindow::SpotToJson(s_MenuSpot)))
            LogF(LOGL_WARNING, "The quick menu's place couldn't be saved.");
    }

    void OpenQuickMenuWindow()
    {
        MenuWindow& w = s_MenuWin;
        const ImVec2 mouse = ImGui::GetIO().MousePos; // with the camera turning, where the game left the pointer
        w.Open      = true;
        w.Appearing = kMenuAppearFrames;
        w.Anchor    = {mouse.x, mouse.y};
        w.LastUse   = ImGui::GetTime();
        w.MapId     = WhereAmI().MapId;
        w.Dragging  = false;
        w.LastQuery.clear();
        w.Folders.Reset(); // every folder starts closed
        w.HasFocus  = false;                  // it opens without focus
        w.Seen      = Hotkeys::SeenPresses(); // presses from before it opened never count
        PlaceQuickMenu(w);
    }

    void CloseQuickMenuWindow()
    {
        s_MenuWin.Open     = false;
        s_MenuWin.Dragging = false;
        // The search box lets go of the keyboard at once (a send is starting, or the menu is gone).
        if (s_MenuWinSearch.Id != 0 && ImGui::GetActiveID() == s_MenuWinSearch.Id) ImGui::ClearActiveID();
    }

    // The thin strip at the top that moves the window. It adds no width of its own (the window
    // can still shrink), and the window can't leave the screen.
    void DrawMenuDragStrip(MenuWindow& w)
    {
        ImGuiWindow* win = ImGui::GetCurrentWindow();
        const float h = std::max(Px(6.0f), std::floor(ImGui::GetFontSize() * 0.4f));
        const ImVec2 pos = ImGui::GetCursorScreenPos();
        const ImRect bb(pos, ImVec2(pos.x + std::max(ImGui::GetContentRegionAvail().x, Px(40.0f)), pos.y + h));
        const ImGuiID id = win->GetID("##drag");
        ImGui::ItemSize(ImVec2(0.0f, h));
        if (!ImGui::ItemAdd(bb, id)) return;
        bool hovered = false;
        bool held    = false;
        ImGui::ButtonBehavior(bb, id, &hovered, &held);
        const ImU32 col = ImGui::GetColorU32(held ? ImGuiCol_SeparatorActive : hovered ? ImGuiCol_SeparatorHovered : ImGuiCol_Separator);
        win->DrawList->AddRectFilled(bb.Min, bb.Max, col, h * 0.5f);
        if (hovered || held) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
        if (hovered && !held) ImGui::SetTooltip("%s", T("Drag to move the menu."));
        const ImVec2 mouse = ImGui::GetIO().MousePos;
        if (held)
        {
            if (!w.Dragging) // the drag starts: moved from here, so the window follows the pointer back from an edge
            {
                w.Dragging   = true;
                w.Moved      = false;
                w.DragFrom   = w.Pos;
                w.DragMouse  = {mouse.x, mouse.y};
            }
            const QuickWindow::Vec to{w.DragFrom.X + mouse.x - w.DragMouse.X, w.DragFrom.Y + mouse.y - w.DragMouse.Y};
            const QuickWindow::Vec clamped = QuickWindow::Clamp(to, w.Size, ScreenSize());
            if (clamped.X != w.Pos.X || clamped.Y != w.Pos.Y) w.Moved = true;
            w.Pos     = clamped;
            w.LastUse = ImGui::GetTime();
        }
        else if (w.Dragging)
        {
            w.Dragging = false;
            if (w.Moved && s_MenuLock) SaveMenuSpot(w); // ticked: dragging moves the remembered spot
        }
    }

    void DrawQuickMenuWindow()
    {
        MenuWindow& w = s_MenuWin;
        const bool toggled = s_QuickMenuToggleRequest;
        s_QuickMenuToggleRequest = false;
        if (!w.Open)
        {
            if (!toggled) return;
            OpenQuickMenuWindow();
        }
        else if (toggled)
        {
            CloseQuickMenuWindow();
            return;
        }
        const double now = ImGui::GetTime();
        QuickWindow::Facts before;
        before.KeepOpen    = s_MenuKeepOpen;
        before.MapChanged  = WhereAmI().MapId != w.MapId;
        // MumbleLink's focus flag, only while it's being written (its tick moved in the last second):
        // stale data (character select, no MumbleLink) never closes the window.
        before.GameFocused = !s_Mumble || !MumbleMoving(1.0) || s_Mumble->Context.IsGameFocused;
        before.IdleOver    = QuickWindow::IdleOver(now, w.LastUse, s_MenuIdleSec);
        if (QuickWindow::Decide(before) != QuickWindow::EClose::None)
        {
            CloseQuickMenuWindow();
            return;
        }

        const bool hidden = w.Appearing > 0;
        if (hidden) PlaceQuickMenu(w); // with the size it has now
        else w.Pos = QuickWindow::Clamp(w.Pos, w.Size, ScreenSize()); // a smaller screen, or it grew
        ImGui::SetNextWindowPos(ImVec2(w.Pos.X, w.Pos.Y), ImGuiCond_Always);
        if (hidden) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0.0f);
        // While unseen it takes no clicks: nothing can be clicked that the player can't see.
        const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                                       ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                                       ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_AlwaysAutoResize |
                                       ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
                                       ImGuiWindowFlags_NoNav | (hidden ? ImGuiWindowFlags_NoInputs : 0);
        s_MenuSent = false;
        const bool drawn = ImGui::Begin("###chatmsg_quickmenu", nullptr, flags);
        ImGuiWindow* win = ImGui::GetCurrentWindow();
        if (w.Appearing == kMenuAppearFrames) ImGui::BringWindowToDisplayFront(win); // in front, without taking focus
        if (drawn)
        {
            DrawMenuDragStrip(w);
            if (ImGui::Checkbox(T("Keep it here"), &s_MenuLock))
            {
                if (s_MenuLock) SaveMenuSpot(w); // remembers where it is now
                if (!Storage::SaveSetting(QuickWindow::kLockSetting, s_MenuLock))
                    LogF(LOGL_WARNING, "The quick menu's \"Keep it here\" setting couldn't be saved.");
            }
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", T("Ticked: the menu opens here every time, and dragging it by the strip above moves the spot.\n"
                                          "Unticked: it opens at the mouse pointer."));
            ImGui::SameLine();
            ImGui::TextDisabled("%s", kAddonName);
            ImGui::Separator();
            s_MenuInWindow = true;
            DrawQuickMenu(s_MenuWinSearch, &w);
            s_MenuInWindow = false;
        }
        const bool hovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_RootAndChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByPopup |
                                                    ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
        const bool focused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
        const bool boxActive = s_MenuWinSearch.Id != 0 && ImGui::GetActiveID() == s_MenuWinSearch.Id;
        w.Size = {win->Size.x, win->Size.y};
        // What's outside the list, from this frame's content (the size above is from the last one).
        const float contentH = win->DC.CursorMaxPos.y - win->Pos.y + win->WindowPadding.y;
        w.OtherH = std::max(0.0f, contentH - w.ListShownH);
        ImGui::End();
        if (hidden)
        {
            ImGui::PopStyleVar();
            w.Appearing--;
        }

        // Any click, scroll or typing in it restarts the idle timer.
        const ImGuiIO& io = ImGui::GetIO();
        const bool clicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left) || ImGui::IsMouseClicked(ImGuiMouseButton_Right) ||
                             ImGui::IsMouseClicked(ImGuiMouseButton_Middle);
        if (hovered && (clicked || io.MouseWheel != 0.0f)) w.LastUse = now;
        if (boxActive) w.LastUse = now; // picking a result with the arrows is use too
        if (w.LastQuery != s_MenuWinSearch.Buf)
        {
            w.LastQuery = s_MenuWinSearch.Buf;
            w.LastUse   = now;
        }
        // What only our hook saw (QuickWindow::Facts): a click on the game world, an Escape with no
        // text box of ours active. Nothing is stopped: the game gets them as always.
        const Hotkeys::Seen seen = Hotkeys::SeenPresses();
        const bool hookClick  = seen.Clicks != w.Seen.Clicks;
        const bool hookEscape = seen.Escapes != w.Seen.Escapes;
        w.Seen = seen;
        QuickWindow::Facts after;
        after.KeepOpen = s_MenuKeepOpen;
        after.Sent     = s_MenuSent;
        // Outside: not on the menu nor on a pop-up of it (a right-click's pin menu); a click that
        // closed every pop-up counts, and so does one while someone else's pop-up is open.
        bool ourPopup = false;
        for (const ImGuiPopupData& p : GImGui->OpenPopupStack)
            if (!p.Window || (p.Window->ParentWindow && p.Window->ParentWindow->RootWindow == win)) ourPopup = true; // not begun yet: ours to be safe
        after.ClickedOutside = !hidden && (clicked || hookClick) && !hovered && !ourPopup;
        const bool clickedIn = !hidden && clicked && hovered;
        w.HasFocus     = QuickWindow::FocusAfter(w.HasFocus, clickedIn, after.ClickedOutside);
        after.HasFocus = w.HasFocus;
        after.Escape   = !hidden && (hookEscape || (focused && ImGui::IsKeyPressed(ImGui::GetKeyIndex(ImGuiKey_Escape), false)));
        s_MenuSent = false;
        if (QuickWindow::Decide(after) != QuickWindow::EClose::None) CloseQuickMenuWindow();
    }

    // --- On-screen buttons (docs/design.md, "On-screen buttons") -------------------------------------
    // A small window of ours for each macro or folder with "Show a button on the screen" ticked. A
    // macro's button sends it through SendMacro (every check unchanged); a folder's opens a window
    // beside it with the folder's contents, drawn by DrawFolderList like the quick menu window's.
    // While unlocked, a grip at the button's left drags it; a click on the button always sends (or
    // opens). Right-click: Lock/Unlock, Hide this button, Open in the library. Hidden while not in
    // gameplay, and all of them by the "Show/hide on-screen buttons" keybind or the Quick Access
    // menu. SEC-071: a button or row only acts when the press also started on it. No text field and
    // no keyboard focus; no message is stopped. Rules in OnScreenButtons.*.
    //
    // A chain's window (docs/design.md, "Chained macros") is DrawScreenButtonWindow too, with DrawChainFace
    // inside: its main button is DrawScreenButtonFace, with a step counter and a Prev/Next row around it.

    bool InGameplay(); // below: not a loading screen, character select or cutscene

    OnScreenButtons::List s_Buttons;
    bool                  s_ButtonsAllShown      = true;  // "Show/hide on-screen buttons" (settings.json "screen_buttons_shown")
    bool                  s_ButtonsToggleRequest = false; // its keybind was pressed (entry.cpp)
    // The "Chained macros: previous/next step" keybinds (entry.cpp): they move the chain window last
    // used (ChainSteps::KeyTarget), this session only.
    int                   s_ChainKeyRequest = 0;  // -1 Prev, +1 Next, applied in DrawScreenButtons
    uint64_t              s_ChainKeyLast    = 0;  // the chain window last clicked, dragged or turned on
    uint64_t              s_ChainKeyTarget  = 0;  // what the keybinds move, from the last frame's windows
    std::vector<uint64_t> s_ChainWinsShown;       // the chain windows drawn in the last frame (kept: no allocation per frame)
    uint64_t              s_OpenInLibraryId      = 0;     // a button's "Open in the library": applied before the library draws
    bool                  s_OpenInLibraryFront   = false; // with it, or alone (RestoreBackup): the library comes in front of our other windows

    // A button's or a box's "Open in the library", and Get packs' "Show in library": the next
    // ApplyOpenInLibrary also brings the library to the front, once.
    void OpenInLibraryInFront(uint64_t aId)
    {
        s_OpenInLibraryId    = aId;
        s_OpenInLibraryFront = true;
    }

    // What each button points at, found once per library change or list change (never a walk of
    // the library per frame). The pointers are only used while s_TreeGen is unchanged.
    struct ButtonRef
    {
        const Node* Item    = nullptr; // in the library
        bool        InTrash = false;
        std::string TrashName;         // its name while in the trash bin
    };
    std::unordered_map<uint64_t, ButtonRef> s_ButtonRefs;
    uint64_t                                s_ButtonRefsTree = ~0ull;
    uint64_t                                s_ButtonRefsList = 0;

    const ButtonRef& ButtonRefOf(uint64_t aId)
    {
        if (s_ButtonRefsTree != s_TreeGen || s_ButtonRefsList != s_Buttons.Gen())
        {
            s_ButtonRefsTree = s_TreeGen;
            s_ButtonRefsList = s_Buttons.Gen();
            s_ButtonRefs.clear();
            for (const OnScreenButtons::Entry& e : s_Buttons.Entries()) s_ButtonRefs[e.Id] = {};
            if (!s_ButtonRefs.empty())
            {
                std::vector<const Node*> todo{&s_Tree.Root(), &s_Tree.Chains()}; // a chain's window is found under Chains
                while (!todo.empty())
                {
                    const Node* n = todo.back();
                    todo.pop_back();
                    for (const auto& c : n->Children)
                    {
                        const auto it = s_ButtonRefs.find(c->Id);
                        // A chain's macro never has a button of its own: it's sent from its chain.
                        if (it != s_ButtonRefs.end() && !(n != &s_Tree.Root() && c->IsMacro() && InChains(*c))) it->second.Item = c.get();
                        if (c->IsFolder()) todo.push_back(c.get());
                    }
                }
                for (const MacroTree::TrashItem& t : s_Tree.Trash()) // what's in the bin, at any depth
                {
                    std::vector<const Node*> bin{t.Item.get()};
                    while (!bin.empty())
                    {
                        const Node* n = bin.back();
                        bin.pop_back();
                        if (!n) continue;
                        const auto it = s_ButtonRefs.find(n->Id);
                        if (it != s_ButtonRefs.end() && !it->second.Item)
                        {
                            it->second.InTrash   = true;
                            it->second.TrashName = n->Name;
                        }
                        for (const auto& c : n->Children) bin.push_back(c.get());
                    }
                }
            }
        }
        static const ButtonRef kNone;
        const auto it = s_ButtonRefs.find(aId);
        return it == s_ButtonRefs.end() ? kNone : it->second;
    }

    OnScreenButtons::EState ButtonStateOf(const ButtonRef& aRef, const Here& aHere)
    {
        // A chain: its current step's macro decides (dimmed where it isn't set, greyed when blocked).
        if (aRef.Item && aRef.Item->IsChain()) return ChainStateHere(*aRef.Item, aHere);
        OnScreenButtons::Facts f;
        f.InTrash = aRef.InTrash;
        f.Exists  = aRef.Item != nullptr;
        if (aRef.Item)
        {
            f.IsFolder = aRef.Item->IsFolder();
            if (f.IsFolder) f.HasActive = HasActiveMacros(*aRef.Item, aHere);
            else
            {
                f.Blocked    = IsBlocked(*aRef.Item);
                f.ActiveHere = IsActiveHere(*aRef.Item, aHere);
            }
        }
        return OnScreenButtons::StateOf(f);
    }

    void SaveScreenButtons()
    {
        if (!Storage::SaveSetting(OnScreenButtons::kSetting, s_Buttons.ToJson()))
            LogF(LOGL_WARNING, "The on-screen buttons couldn't be saved.");
    }

    // A macro moved into a chain or Scheduled loses its on-screen button (it's only sent from its
    // chain or its box): the entry is hidden, never removed, like unticking the box.
    bool HasScreenButton(uint64_t aId) { return s_Buttons.IsShown(aId); }
    void HideScreenButton(uint64_t aId)
    {
        if (s_Buttons.SetShown(aId, false) == OnScreenButtons::ESet::Changed) SaveScreenButtons();
    }

    void SetScreenButtonsShown(bool aOn)
    {
        if (s_ButtonsAllShown == aOn) return;
        s_ButtonsAllShown = aOn;
        if (!Storage::SaveSetting(OnScreenButtons::kShownSetting, aOn))
            LogF(LOGL_WARNING, "The \"show on-screen buttons\" setting couldn't be saved.");
    }

    // Ticks or unticks an item's "Show a button on the screen" box: the box's and the New > Button
    // picker's one way to do it (a new button starts at OnScreenButtons::DefaultPos; an entry kept
    // from before keeps its place). aWhat: what the user did, for the error window. False when
    // every place is taken.
    bool SetScreenButton(const Node& aNode, bool aOn, const char* aWhat)
    {
        const OnScreenButtons::ESet r = s_Buttons.SetShown(aNode.Id, aOn, s_Boxes.Boxes().size()); // the open boxes take places too
        if (r == OnScreenButtons::ESet::Full)
        {
            ShowError(aWhat, Localization::Fmt(s_Boxes.Empty()
                                                   ? TR("You can have up to %d on-screen buttons. Untick one first, then tick \"%s\".")
                                                   : TR("You can have up to %d on-screen buttons, scheduled macros' open boxes included. "
                                                        "Untick one or cancel a box first, then tick \"%s\"."),
                                               static_cast<int>(OnScreenButtons::kMaxButtons), aNode.Name.c_str()));
            return false;
        }
        if (r == OnScreenButtons::ESet::Changed)
        {
            if (aOn && aNode.IsChain()) s_ChainKeyLast = aNode.Id; // the chain keybinds move the window just turned on
            if (aOn) SetScreenButtonsShown(true); // hidden with the keybind: ticking one shows them again
            SaveScreenButtons();
        }
        return true;
    }

    // What the box and the right-click menu's item do for this macro, folder or chain.
    const char* ScreenButtonHint(const Node& aNode)
    {
        if (aNode.IsChain())
            return T("Puts this chain's window on the screen: its main button sends the current step,\n"
                     "Prev and Next move along the chain. Drag it by the grip on its left;\n"
                     "right-click it to lock it, start over, hide it or find it here.");
        if (aNode.IsFolder())
            return T("Puts a button for this folder on the screen: a click opens a list of what's in it.\n"
                     "Drag it by the grip on its left; right-click it to lock it, hide it or find it here.");
        return T("Puts a button for this macro on the screen: a click sends it.\n"
                 "Drag it by the grip on its left; right-click it to lock it, hide it or find it here.");
    }

    // The editor's "Show a button on the screen" box (a macro's first section, a folder's details).
    void DrawScreenButtonBox(const Node& aNode)
    {
        bool on = s_Buttons.IsShown(aNode.Id);
        if (ImGui::Checkbox(T("Show a button on the screen"), &on))
            SetScreenButton(aNode, on, T("Ticked Show a button on the screen"));
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", ScreenButtonHint(aNode));
    }

    // "Show a button on the screen" in the right-click menu, ticked while it's on: the box in the
    // details, for what has one (docs/design.md, "On-screen buttons"). A scheduled macro's button is its
    // box: ticking opens it, or shows it again while it's hidden (its time goes on, so that's never a
    // Cancel); unticking closes it as the box's own Cancel does. Nothing is ever sent.
    void DrawScreenButtonItem(const Node& aNode)
    {
        const char* const label = T("Show a button on the screen");
        const char* const what  = T("Clicked Show a button on the screen (right-click menu)");
        const ESection section = SectionOf(aNode);
        if (section == ESection::Scheduled)
        {
            if (!aNode.IsMacro()) return;
            const ScheduleBoxes::Box* box = s_Boxes.Find(aNode.Id);
            const bool seen    = box && !IsBoxHidden(*box);
            const bool sending = seen && box->Busy; // the box's Cancel is greyed then too
            if (ImGui::MenuItem(label, nullptr, seen, seen ? !sending : aNode.Schedule.IsSet()))
            {
                if (seen) s_Boxes.Cancel(aNode.Id, ScheduleBoxes::EWhy::ByUser, BoxNow());
                else OpenBox(aNode, what);
            }
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                ImGui::SetTooltip("%s", sending ? T("This macro is being sent, or waits to be sent. Its box can be closed after that.")
                                        : seen  ? T("Its box is on the screen. Click to close it, as its Cancel does: that turns its\n"
                                                    "schedule off. Nothing is sent.")
                                                : OpenBoxHint(aNode));
            return;
        }
        if (section == ESection::Chains && !aNode.IsChain()) return; // a chain's macros and the folders of chains have none
        if (section == ESection::ScheduleChains) return; // nor have schedule chains, their stages and folders
        const bool on = s_Buttons.IsShown(aNode.Id);
        if (ImGui::MenuItem(label, nullptr, on)) SetScreenButton(aNode, !on, what); // doesn't change the tree
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", ScreenButtonHint(aNode));
    }

    // One button window's state (keyed by the entry's id), as drawn last.
    struct ButtonWin
    {
        int              LastFrame = -2;
        int              Appearing = 0;
        QuickWindow::Vec Pos;
        QuickWindow::Vec Size{0.0f, 0.0f};
        bool             Dragging  = false;
        QuickWindow::Vec DragFrom;
        QuickWindow::Vec DragMouse;
        ImVec2           FaceMin, FaceMax; // the button itself, for its folder window's place
        bool             Hovered   = false;
        bool             TitleHeld = false; // a chain's window or a box: its title row is being dragged
        // The label, cut to fit, kept until the name or the text size changes.
        std::string      LabelFor;
        float            LabelFont = 0.0f;
        std::string      Label;
        // A chain's window or a box: its title (the name), cut to fit, kept the same way (FitTitle).
        std::string      TitleFor;
        float            TitleFont = 0.0f;
        std::string      Title;
        // A chain's window: the widest of its steps' labels (cut to fit), for the window's width.
        // Kept until the library or the text size changes, and at least every kCacheRefreshSec.
        uint64_t         StepsGen  = ~0ull;
        float            StepsFont = 0.0f;
        double           StepsAt   = -1.0;
        float            StepsTextW = 0.0f;
        float            CounterW   = 0.0f; // the step counter at its widest ("88/88")
    };
    std::unordered_map<uint64_t, ButtonWin> s_ButtonWins;

    // aName cut to an on-screen button's longest label, at the text size in use.
    std::string FitName(const std::string& aName)
    {
        return OnScreenButtons::FitLabel(aName, Px(OnScreenButtons::kMaxLabelBasePx),
                                         [](const std::string& s) { return ImGui::CalcTextSize(s.c_str()).x; });
    }

    // The title of a chain's window or a scheduled macro's box (its name), cut to fit in w.Title. Cut
    // again only when the name or the text size changes.
    void FitTitle(ButtonWin& w, const std::string& aName)
    {
        const float font = ImGui::GetFontSize();
        if (w.TitleFor == aName && w.TitleFont == font && !w.Title.empty()) return;
        w.TitleFor  = aName;
        w.TitleFont = font;
        w.Title     = FitName(aName.empty() ? std::string(" ") : aName);
    }

    // The folder window of a folder button (one at a time).
    struct FolderWin
    {
        bool             Open      = false;
        uint64_t         ButtonId  = 0;
        int              Appearing = 0;
        QuickWindow::Vec Size{0.0f, 0.0f};
        uint32_t         MapId     = 0;
        FolderList       Folders;
        uint32_t         SeenClicks = 0; // the hook's click count as of the last frame (a click on the game world)
    };
    FolderWin s_FolderWin;

    void CloseFolderWindow()
    {
        s_FolderWin.Open     = false;
        s_FolderWin.ButtonId = 0;
    }

    void OpenFolderWindow(uint64_t aId)
    {
        FolderWin& w = s_FolderWin;
        w.Open      = true;
        w.ButtonId  = aId;
        w.Appearing = OnScreenButtons::kAppearFrames;
        w.Size      = {0.0f, 0.0f};
        w.MapId     = WhereAmI().MapId;
        w.Folders.Reset(); // every folder starts closed
        w.SeenClicks = Hotkeys::SeenPresses().Clicks; // clicks from before it opened never count
    }

    constexpr size_t kButtonTipLines = 30; // a macro's lines listed in a tooltip

    // A macro's note (grey) and every line it could send, with their channels, as Preview shows them.
    void ButtonTipLines(const Node& aMacro)
    {
        if (!aMacro.Note.empty())
        {
            ImGui::TextDisabled("%s", aMacro.Note.c_str()); // never sent: grey, above the lines
        }
        ImGui::Separator();
        size_t shown = 0, withText = 0;
        const Node& message = MessageOf(aMacro);
        if (message.Lines.empty()) ImGui::TextDisabled("%s", T("No lines yet."));
        else if (message.RandomLine) ImGui::TextDisabled("%s", T("One of these, at random:"));
        for (const Line& l : message.Lines)
        {
            if (message.RandomLine && l.Message.empty()) continue; // never picked (RandomLine::Choices)
            withText++;
            if (shown >= kButtonTipLines) continue;
            DrawLinePreview(l);
            shown++;
        }
        if (withText > shown) ImGui::TextDisabled(T("...and %zu more line(s)"), withText - shown);
    }

    // Why a button does nothing here: a line for its tooltip (none when it can be used).
    void ButtonStateLine(OnScreenButtons::EState aState)
    {
        using OnScreenButtons::EState;
        switch (aState)
        {
        case EState::Missing:  ImGui::TextColored(kWarnColor, "%s", T("The macro or folder for this button is gone. Right-click to hide the button.")); break;
        case EState::Trashed:  ImGui::TextColored(kWarnColor, "%s", T("It's in the trash bin: restore it to use this button.")); break;
        case EState::Blocked:
            ImGui::TextColored(kWarnColor, "%s", T("Linked to a text file, an advanced option that's off:\n"
                                                   "turn on \"Advanced options\" on the addon's options page to send it."));
            break;
        case EState::Inactive: ImGui::TextDisabled("%s", T("Not set for this map or game mode: the button doesn't send here.")); break;
        case EState::Empty:    ImGui::TextDisabled("%s", T("Nothing in this folder is set for this map or game mode.")); break;
        case EState::Ready:    break;
        }
    }

    // The hover text: why it can't be used (when it can't), the macro's note and every line it
    // could send (a random-line macro: every line with text, "one of these, at random"), or what a
    // folder button does. Built only while hovered.
    void ScreenButtonTooltip(const ButtonRef& aRef, OnScreenButtons::EState aState, bool aLocked)
    {
        using OnScreenButtons::EState;
        ImGui::BeginTooltip();
        UiFont::PushTooltipWrap();
        const Node* n = aRef.Item;
        if (n) ImGui::TextUnformatted(n->Name.c_str());
        else if (aRef.InTrash) ImGui::TextUnformatted(aRef.TrashName.c_str());
        ButtonStateLine(aState);
        if (n && n->IsFolder())
        {
            if (aState == EState::Ready) ImGui::TextDisabled("%s", T("Click to see what's in it."));
        }
        else if (n) ButtonTipLines(*n);
        if (!aLocked) ImGui::TextDisabled("%s", T("Drag the grip on its left to move it. Right-click for more."));
        else ImGui::TextDisabled("%s", T("Right-click for more."));
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }

    // The width of a button face whose label is aTextW wide: the channel bar (or a folder's icon),
    // the label and the frame's padding.
    float ScreenFaceWidth(float aTextW, bool aFolder)
    {
        const ImGuiStyle& style = ImGui::GetStyle();
        const float font = ImGui::GetFontSize();
        const float barW = std::max(Px(3.0f), std::floor(font * 0.2f));
        const float iconW = aFolder ? std::floor(font * 1.1f) : 0.0f;
        const float gap = style.ItemInnerSpacing.x;
        return barW + gap + (aFolder ? iconW + gap : 0.0f) + aTextW + style.FramePadding.x;
    }

    // The button itself: a thin bar in its first line's channel colour (a macro) or a folder symbol
    // in the folder's colour, then the name, cut to fit. Dimmed when it does nothing here, greyed
    // when it can't be used. True when it was clicked by a press that also began on it (SEC-071).
    // aWidth > 0 (a chain's step button): that wide, its label centred.
    bool DrawScreenButtonFace(ButtonWin& aWin, const ButtonRef& aRef, OnScreenButtons::EState aState, bool aBusy, float aWidth = 0.0f)
    {
        const ImGuiStyle& style = ImGui::GetStyle();
        const Node* n = aRef.Item;
        const bool folder = n && n->IsFolder();
        static const std::string kNoName;
        const std::string& name = n ? n->Name : aRef.InTrash ? aRef.TrashName : kNoName; // no copy per frame
        const float font = ImGui::GetFontSize();
        if (aWin.LabelFor != name || aWin.LabelFont != font || aWin.Label.empty())
        {
            aWin.LabelFor  = name;
            aWin.LabelFont = font;
            aWin.Label = FitName(name.empty() ? std::string(T("Missing macro")) : name);
        }
        const float barW  = std::max(Px(3.0f), std::floor(font * 0.2f));
        const float iconW = folder ? std::floor(font * 1.1f) : 0.0f;
        const float gap   = style.ItemInnerSpacing.x;
        const ImVec2 text = ImGui::CalcTextSize(aWin.Label.c_str());
        const ImVec2 size(std::max(ScreenFaceWidth(text.x, folder), aWidth), ImGui::GetFrameHeight());
        const ImVec2 pos = ImGui::GetCursorScreenPos();
        const bool clicked = ImGui::InvisibleButton("##face", size);
        const bool hovered = ImGui::IsItemHovered();
        const bool held    = ImGui::IsItemActive();
        aWin.FaceMin = ImGui::GetItemRectMin();
        aWin.FaceMax = ImGui::GetItemRectMax();

        const bool greyed = OnScreenButtons::Greyed(aState);
        const bool dimmed = OnScreenButtons::Dimmed(aState) || (aBusy && !folder);
        const float alpha = greyed || dimmed ? kDimAlpha : 1.0f;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec4 bg = style.Colors[held && !greyed ? ImGuiCol_ButtonActive : hovered && !greyed ? ImGuiCol_ButtonHovered : ImGuiCol_Button];
        bg.w *= alpha;
        dl->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y), ImGui::GetColorU32(bg), style.FrameRounding);
        float x = pos.x;
        if (!folder)
        {
            const EChannel first = n ? FirstChannel(*n) : EChannel::Current;
            ImVec4 bar = n ? ChannelColorVec(first) : style.Colors[ImGuiCol_TextDisabled];
            bar.w *= alpha;
            dl->AddRectFilled(pos, ImVec2(pos.x + barW, pos.y + size.y), ImGui::GetColorU32(bar), style.FrameRounding,
                              ImDrawCornerFlags_Left);
            x += barW + gap;
        }
        else
        {
            // A folder: a tab and a body, drawn (no icon image), in the folder's colour.
            x += barW + gap;
            ImVec4 col = FolderColourVec(*n);
            col.w *= alpha;
            const ImU32 c = ImGui::GetColorU32(col);
            const float h = std::floor(font * 0.7f), top = pos.y + std::floor((size.y - h) * 0.5f);
            const float tabW = std::floor(iconW * 0.45f), tabH = std::max(Px(1.0f), std::floor(h * 0.2f));
            const float round = Px(1.0f);
            dl->AddRectFilled(ImVec2(x, top), ImVec2(x + tabW, top + tabH + round), c, round);
            dl->AddRectFilled(ImVec2(x, top + tabH), ImVec2(x + iconW, top + h), c, round);
            x += iconW + gap;
        }
        ImVec4 tc = style.Colors[greyed ? ImGuiCol_TextDisabled : ImGuiCol_Text];
        if (dimmed) tc.w *= kDimAlpha;
        if (aWidth > 0.0f) x = std::max(x, std::floor(pos.x + (size.x - text.x) * 0.5f)); // centred, clear of the bar
        dl->AddText(ImVec2(x, pos.y + style.FramePadding.y), ImGui::GetColorU32(tc), aWin.Label.c_str());

        const ImVec2 press = ImGui::GetIO().MouseClickedPos[ImGuiMouseButton_Left];
        return clicked && OnScreenButtons::PressStartedIn({press.x, press.y}, {aWin.FaceMin.x, aWin.FaceMin.y},
                                                          {aWin.FaceMax.x, aWin.FaceMax.y});
    }

    // Right-click on the button (or its grip): Lock/Unlock, Hide this button, Open in the library, and
    // Start over for a chain's window.
    // Only records what to do; the list changes after the window is drawn.
    enum class EButtonAct { None, Lock, Unlock, Hide, OpenInLibrary, StartOver };

    EButtonAct DrawScreenButtonContext(const OnScreenButtons::Entry& aEntry, const ButtonRef& aRef)
    {
        EButtonAct act = EButtonAct::None;
        if (!ImGui::BeginPopup("##btnctx")) return act;
        if (aRef.Item && aRef.Item->IsChain())
        {
            // A chain's window: back to its first macro (greyed on the first step). Nothing is sent.
            if (ImGui::MenuItem(T("Start over"), nullptr, false, ChainStep(*aRef.Item) > 0)) act = EButtonAct::StartOver;
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                ImGui::SetTooltip("%s", T("Goes back to the chain's first macro. Nothing is sent."));
        }
        if (ImGui::MenuItem(aEntry.Locked ? T("Unlock") : T("Lock"))) act = aEntry.Locked ? EButtonAct::Unlock : EButtonAct::Lock;
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", aEntry.Locked ? T("Shows the grip again, to move the button.") : T("Hides the grip, so the button can't be moved by mistake."));
        if (ImGui::MenuItem(T("Hide this button"))) act = EButtonAct::Hide;
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", T("Unticks \"Show a button on the screen\". Tick it again in the library to bring it back."));
        if (ImGui::MenuItem(T("Open in the library"), nullptr, false, aRef.Item != nullptr)) act = EButtonAct::OpenInLibrary;
        ImGui::EndPopup();
        return act;
    }

    // A right-click on the last item that also began on it: a right-drag on the game (turning the
    // camera) that ends over a button doesn't open its menu (SEC-071's rule, for the right button).
    bool RightClickedHere()
    {
        if (!ImGui::IsMouseReleased(ImGuiMouseButton_Right) || !ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) return false;
        const ImVec2 press = ImGui::GetIO().MouseClickedPos[ImGuiMouseButton_Right];
        const ImVec2 mn = ImGui::GetItemRectMin(), mx = ImGui::GetItemRectMax();
        return OnScreenButtons::PressStartedIn({press.x, press.y}, {mn.x, mn.y}, {mx.x, mx.y});
    }

    // An on-screen button's window, or a scheduled macro's box: it sizes itself, never comes in front of
    // our other windows and never takes the keyboard.
    constexpr ImGuiWindowFlags kButtonWinFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                                       ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                                       ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_AlwaysAutoResize |
                                       ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
                                       ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNav;

    // Moves the window while aHeld (its grip or its title). True when it was just let go of: save
    // its place (w.Pos).
    bool DragButtonWindow(ButtonWin& w, bool aHeld, QuickWindow::Vec aScreen)
    {
        if (!aHeld)
        {
            const bool letGo = w.Dragging;
            w.Dragging = false;
            return letGo;
        }
        if (!w.Dragging) // the drag starts: the window follows the pointer from where it was grabbed
        {
            w.Dragging = true;
            w.DragFrom = w.Pos;
            // From where the press began: the title only starts dragging past ImGui's drag
            // threshold, and the window still follows the point that was grabbed.
            const ImVec2 press = ImGui::GetIO().MouseClickedPos[ImGuiMouseButton_Left];
            w.DragMouse = {press.x, press.y};
        }
        const ImVec2 mouse = ImGui::GetIO().MousePos;
        w.Pos = QuickWindow::Clamp({w.DragFrom.X + mouse.x - w.DragMouse.X, w.DragFrom.Y + mouse.y - w.DragMouse.Y}, w.Size, aScreen);
        return false;
    }

    // The window around a button: placed (its place scaled to this screen, always fully on it),
    // unseen for its first frames while its size settles (taking no clicks), the grip while
    // unlocked, and the right-click menu. aFace draws what's inside after the grip and returns
    // whether it was clicked (a chain draws its rows there: DrawChainFace). True when it was clicked.
    template <typename F>
    bool DrawScreenButtonWindow(const OnScreenButtons::Entry& aEntry, size_t aIndex, ButtonWin& w, const ButtonRef& aRef, F&& aFace,
                                EButtonAct& aAct)
    {
        const int frame = ImGui::GetFrameCount();
        if (w.LastFrame != frame - 1) w.Appearing = OnScreenButtons::kAppearFrames; // shown again: settle unseen first
        w.LastFrame = frame;
        const QuickWindow::Vec screen = ScreenSize();
        const QuickWindow::Vec guess{Px(120.0f), ImGui::GetFrameHeight() + Px(6.0f)};
        const QuickWindow::Vec size = w.Size.X > 0.0f ? w.Size : guess;
        if (!w.Dragging) w.Pos = OnScreenButtons::ButtonPos(aEntry, aIndex, size, screen, Px(30.0f));
        const bool hidden = w.Appearing > 0;

        char name[48];
        std::snprintf(name, sizeof(name), "###chatmsg_btn_%016llx", static_cast<unsigned long long>(aEntry.Id));
        ImGui::SetNextWindowPos(ImVec2(w.Pos.X, w.Pos.Y), ImGuiCond_Always);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Px(3.0f), Px(3.0f)));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(Px(3.0f), Px(3.0f)));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(Px(1.0f), Px(1.0f)));
        if (hidden) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0.0f);
        // While unseen it takes no clicks: nothing can be clicked that the player can't see.
        const ImGuiWindowFlags flags = kButtonWinFlags | (hidden ? ImGuiWindowFlags_NoInputs : 0);
        bool clicked = false;
        if (ImGui::Begin(name, nullptr, flags))
        {
            const ImGuiWindow* win = ImGui::GetCurrentWindow();
            bool gripHeld = false;
            if (!aEntry.Locked)
            {
                GripHandle("##grip", ImGui::GetFrameHeight(), true);
                gripHeld = ImGui::IsItemActive();
                if (ImGui::IsItemHovered() && !gripHeld) ImGui::SetTooltip("%s", T("Drag to move the button."));
                if (RightClickedHere()) ImGui::OpenPopup("##btnctx");
                ImGui::SameLine();
            }
            w.TitleHeld = false;
            clicked = aFace();
            if (RightClickedHere()) ImGui::OpenPopup("##btnctx");
            // A chain's title row drags it too (owner, 2026-12-17), only while unlocked and only by a
            // press that began on it (an ImGui item is only active then: SEC-071).
            if (DragButtonWindow(w, gripHeld || (!aEntry.Locked && w.TitleHeld), screen) &&
                s_Buttons.SetPlace(aEntry.Id, QuickWindow::SpotFor(w.Pos, screen)))
                SaveScreenButtons();
            aAct = DrawScreenButtonContext(aEntry, aRef);
            w.Hovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByPopup | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
            w.Size    = {win->Size.x, win->Size.y};
        }
        ImGui::End();
        if (hidden)
        {
            ImGui::PopStyleVar();
            w.Appearing--;
            clicked = false;
        }
        ImGui::PopStyleVar(3);
        return clicked;
    }


    // --- The chain window (docs/design.md, "Chained macros") ------------------------------------------
    // A chain's on-screen window is DrawScreenButtonWindow with this inside: the chain's name and the
    // step counter ("2/4") in the normal text colour, the main button across the window's width
    // with its label centred (DrawScreenButtonFace, for the current step's macro: a click sends it
    // and never moves the chain), then Prev at the left and Next at the right (greyed where there's
    // no step that way; they only move the step) and, on the last step, Start over between them
    // (OnScreenButtons::ChainLayout). The width fits the longest step, so it stays the same while
    // the chain steps. Every button acts only when the press began on it (SEC-071). The tooltips
    // are built only while hovered.

    enum class EChainAct { None, Send, Prev, Next, StartOver };

    constexpr size_t kChainTipTitles = 20; // the chain's titles listed in a tooltip, around the current step

    // The hover text of a chain's button: the chain's own note (for the current step only: Prev,
    // Next and Start over show another step, and stay short), which step it is, why it can't be sent
    // (the main button), that macro's note and lines, the chain's titles with "you are here", and
    // what a click does.
    void ChainTooltip(const Node& aChain, int aShow, int aCurrent, OnScreenButtons::EState aState, const char* aClick, const char* aMore)
    {
        ImGui::BeginTooltip();
        UiFont::PushTooltipWrap();
        ImGui::TextDisabled(T("Chain: %s"), aChain.Name.c_str());
        if (aShow == aCurrent && !aChain.Note.empty())
        {
            ImGui::TextDisabled("%s", aChain.Note.c_str()); // never sent: grey
            ImGui::Separator();
        }
        const size_t count = aChain.Children.size();
        const Node* m = ChainMacroAt(aChain, aShow);
        if (!m) ImGui::TextDisabled("%s", T("No macros in this chain yet: add some in the library."));
        else
        {
            ImGui::Text(T("Step %d of %zu: %s"), aShow + 1, count, m->Name.c_str());
            if (aShow == aCurrent) ButtonStateLine(aState);
            else if (IsBlocked(*m)) ImGui::TextColored(kWarnColor, "%s", T("Linked to a text file, an advanced option that's off."));
            else if (!IsActiveHere(*m, WhereAmI())) ImGui::TextDisabled("%s", T("Not set for this map or game mode."));
            ButtonTipLines(*m);
        }
        if (count > 0)
        {
            ImGui::Separator();
            const size_t cur = aCurrent >= 0 ? static_cast<size_t>(aCurrent) : 0;
            const size_t from = count <= kChainTipTitles ? 0 : std::min(cur > kChainTipTitles / 2 ? cur - kChainTipTitles / 2 : 0, count - kChainTipTitles);
            const size_t to = std::min(count, from + kChainTipTitles);
            if (from > 0) ImGui::TextDisabled("...");
            for (size_t i = from; i < to; i++)
            {
                const Node& c = *aChain.Children[i];
                if (static_cast<int>(i) == aCurrent)
                    ImGui::Text("%zu. %s  %s", i + 1, c.Name.c_str(), T("(you are here)"));
                else if (static_cast<int>(i) == aShow) ImGui::Text("%zu. %s", i + 1, c.Name.c_str());
                else ImGui::TextDisabled("%zu. %s", i + 1, c.Name.c_str());
            }
            if (to < count) ImGui::TextDisabled("...");
        }
        if (aClick) ImGui::TextDisabled("%s", aClick);
        if (aMore) ImGui::TextDisabled("%s", aMore);
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }

    // A small step button (Prev, Next, Start over): greyed and doing nothing when aOn is false.
    // True when it was clicked by a press that also began on it (SEC-071). aId keeps the buttons
    // apart even when a language file gives two labels the same text.
    bool ChainStepButton(const char* aLabel, bool aOn, int aId)
    {
        if (!aOn) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * kDimAlpha);
        ImGui::PushID(aId);
        const bool clicked = ImGui::Button(aLabel);
        ImGui::PopID();
        if (!aOn) ImGui::PopStyleVar();
        const ImVec2 press = ImGui::GetIO().MouseClickedPos[ImGuiMouseButton_Left];
        const ImVec2 mn = ImGui::GetItemRectMin(), mx = ImGui::GetItemRectMax();
        return aOn && clicked && OnScreenButtons::PressStartedIn({press.x, press.y}, {mn.x, mn.y}, {mx.x, mx.y});
    }

    // The widest step label and counter (StepsTextW, CounterW), for a width that stays the same while the
    // chain steps.
    void MeasureChainSteps(ButtonWin& aWin, const Node& aChain)
    {
        const float  font = ImGui::GetFontSize();
        const double now  = ImGui::GetTime();
        if (aWin.StepsGen == s_TreeGen && aWin.StepsFont == font && now >= aWin.StepsAt && now - aWin.StepsAt < kCacheRefreshSec) return;
        aWin.StepsGen  = s_TreeGen;
        aWin.StepsFont = font;
        aWin.StepsAt   = now;
        float widest = 0.0f;
        for (const auto& c : aChain.Children)
            widest = std::max(widest, ImGui::CalcTextSize(FitName(c->Name.empty() ? std::string(T("Missing macro")) : c->Name).c_str()).x);
        aWin.StepsTextW = widest;
        float digit = 0.0f;
        for (char d = '0'; d <= '9'; d++)
        {
            const char s[2] = {d, '\0'};
            digit = std::max(digit, ImGui::CalcTextSize(s).x);
        }
        const size_t digits = std::to_string(std::max<size_t>(aChain.Children.size(), 1)).size();
        aWin.CounterW = digit * static_cast<float>(digits * 2) + ImGui::CalcTextSize("/").x;
    }

    // aKeyTarget: the chain keybinds move this chain and another chain window is shown (its name is
    // underlined then, so the player can see which one the keys move).
    EChainAct DrawChainFace(ButtonWin& aWin, const Node& aChain, OnScreenButtons::EState aState, bool aBusy, bool aLocked, bool aKeyTarget)
    {
        EChainAct act = EChainAct::None;
        const char* more = aLocked ? T("Right-click for more.") : T("Drag the grip on its left or its title to move it. Right-click for more.");
        const size_t count = aChain.Children.size();
        const int step = ChainStep(aChain);
        FitTitle(aWin, aChain.Name);
        MeasureChainSteps(aWin, aChain);
        const ImGuiStyle& style = ImGui::GetStyle();
        const char* prevLabel = T("< Prev");
        const char* nextLabel = T("Next >");
        const char* overLabel = T("Start over");
        const bool canStartOver = count > 1;
        // A little room between the name and the step counter (owner, 2026-12-17): it follows the text size.
        const float titleGap = std::floor(ImGui::GetFontSize() * 0.75f);
        const float nameW    = ImGui::CalcTextSize(aWin.Title.c_str()).x;
        const float titleX   = ImGui::GetCursorPosX() - ImGui::GetCursorStartPos().x; // after the grip, on the same line
        OnScreenButtons::ChainWidths widths;
        widths.Title     = titleX + nameW + titleGap + aWin.CounterW;
        widths.Step      = count ? ScreenFaceWidth(aWin.StepsTextW, false) : ImGui::CalcTextSize(T("No macros yet")).x;
        widths.Prev      = UiFont::ButtonWidth(prevLabel);
        widths.Next      = UiFont::ButtonWidth(nextLabel);
        widths.StartOver = canStartOver ? UiFont::ButtonWidth(overLabel) : 0.0f;
        widths.Spacing   = style.ItemSpacing.x;
        const OnScreenButtons::ChainRows rows = OnScreenButtons::ChainLayout(widths);

        // The title row: the chain's name and the step counter, in the normal text colour (readable
        // on every theme, Pie UI's included). An invisible button over the row, up to the window's
        // right edge, takes the press: it drags the window while unlocked (DrawScreenButtonWindow).
        ImGui::BeginGroup();
        ImGui::TextUnformatted(aWin.Title.c_str());
        ImGui::SameLine(0.0f, titleGap);
        ImGui::TextUnformatted(ChainSteps::Counter(step, count).c_str());
        ImGui::EndGroup();
        const ImVec2 titleMin = ImGui::GetItemRectMin(), titleMax = ImGui::GetItemRectMax();
        // The row's bottom (the grip is a frame tall, the text less): the invisible button keeps it,
        // so the main button stays below the grip.
        const float rowBottom = ImGui::GetCursorScreenPos().y - style.ItemSpacing.y;
        if (aKeyTarget)
        {
            const float thick = std::max(1.0f, std::floor(Px(1.0f)));
            ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(titleMin.x, titleMax.y - thick), ImVec2(titleMin.x + nameW, titleMax.y),
                                                      ImGui::GetColorU32(kChainsColor));
        }
        ImGui::SetCursorScreenPos(titleMin);
        ImGui::InvisibleButton("##title", ImVec2(std::max(titleMax.x - titleMin.x, rows.Width - titleX), std::max(rowBottom - titleMin.y, 1.0f)));
        // It drags only once the pointer moves (a plain click keeps the window's place as it is).
        aWin.TitleHeld = !aLocked && ImGui::IsItemActive() && (aWin.Dragging || ImGui::IsMouseDragging(ImGuiMouseButton_Left));
        if (!aWin.TitleHeld && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByPopup))
            ChainTooltip(aChain, step, step, aState,
                         aKeyTarget ? T("The chain's name and its step. The Prev and Next keybinds move this chain. Right-click for Start over.")
                                    : T("The chain's name and its step. Right-click for Start over."),
                         more);
        if (RightClickedHere()) ImGui::OpenPopup("##btnctx"); // every part of the window has the menu

        // The main button: the current step's macro.
        const Node* cur = ChainMacroAt(aChain, step);
        ButtonRef curRef;
        curRef.Item = cur;
        if (cur)
        {
            if (DrawScreenButtonFace(aWin, curRef, aState, aBusy, rows.Width)) act = EChainAct::Send;
        }
        else
        {
            ImGui::TextDisabled("%s", T("No macros yet"));
            aWin.FaceMin = ImGui::GetItemRectMin();
            aWin.FaceMax = ImGui::GetItemRectMax();
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByPopup))
            ChainTooltip(aChain, step, step, aState, T("Click to send this step. It stays on this step: Next moves on."), more);
        if (RightClickedHere()) ImGui::OpenPopup("##btnctx");

        // Prev at the left, Start over in the middle (on the last step) and Next at the right.
        const bool prev = ChainSteps::HasPrev(step, count);
        const bool next = ChainSteps::HasNext(step, count);
        const ImVec2 row = ImGui::GetCursorScreenPos();
        if (ChainStepButton(prevLabel, prev, 1)) act = EChainAct::Prev;
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByPopup))
        {
            if (prev) ChainTooltip(aChain, step - 1, step, aState, T("Click to go back to this step. Nothing is sent."), more);
            else ImGui::SetTooltip("%s", T("This is the chain's first step."));
        }
        if (RightClickedHere()) ImGui::OpenPopup("##btnctx");
        if (ChainSteps::AtLast(step, count) && canStartOver)
        {
            ImGui::SameLine();
            ImGui::SetCursorScreenPos(ImVec2(std::floor(row.x + rows.StartOverX), row.y)); // whole pixels: sharp text
            if (ChainStepButton(overLabel, true, 2)) act = EChainAct::StartOver;
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByPopup))
                ChainTooltip(aChain, 0, step, aState, T("Click to go back to the first step. Nothing is sent."), more);
            if (RightClickedHere()) ImGui::OpenPopup("##btnctx");
        }
        ImGui::SameLine();
        ImGui::SetCursorScreenPos(ImVec2(std::floor(row.x + rows.NextX), row.y));
        if (ChainStepButton(nextLabel, next, 3)) act = EChainAct::Next;
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByPopup))
        {
            if (next) ChainTooltip(aChain, step + 1, step, aState, T("Click to move on to this step. Nothing is sent."), more);
            else ImGui::SetTooltip("%s", count ? T("This is the chain's last step: Start over goes back to the first.")
                                               : T("No macros in this chain yet: add some in the library."));
        }
        if (RightClickedHere()) ImGui::OpenPopup("##btnctx");
        return act;
    }

    // No on-screen button is drawn this frame: the folder window closes, a chain key is dropped, and a
    // drag ends where the window was.
    void ButtonsNotDrawn()
    {
        if (s_FolderWin.Open) CloseFolderWindow();
        s_ChainKeyRequest = 0; // the chain keybinds move only a chain whose window is on the screen
        s_ChainKeyTarget  = 0;
        s_ChainWinsShown.clear();
        const QuickWindow::Vec screen = ScreenSize();
        bool moved = false;
        for (auto& kv : s_ButtonWins)
        {
            if (!kv.second.Dragging) continue;
            kv.second.Dragging = false; // hidden mid-drag: it stays where it was let go of
            moved = s_Buttons.SetPlace(kv.first, QuickWindow::SpotFor(kv.second.Pos, screen)) || moved;
        }
        if (moved) SaveScreenButtons();
    }

    // The chain keybinds: Prev or Next of the chain window last used, or of the only one shown
    // (ChainSteps::KeyTarget). They only move the step, as the window's buttons do; never a send.
    void ApplyChainKey()
    {
        s_ChainKeyTarget = ChainSteps::KeyTarget(s_ChainKeyLast, s_ChainWinsShown);
        if (s_ChainKeyRequest != 0)
        {
            const int dir = s_ChainKeyRequest;
            s_ChainKeyRequest = 0;
            // Not while the game's chat box is open: a key typed into a message never moves a chain.
            if (const Node* chain = s_ChainKeyTarget && !ChatOpen() ? ButtonRefOf(s_ChainKeyTarget).Item : nullptr; chain && chain->IsChain())
            {
                s_ChainKeyLast = s_ChainKeyTarget;
                const int step = ChainStep(*chain);
                const size_t count = chain->Children.size();
                if (dir < 0 ? ChainSteps::HasPrev(step, count) : ChainSteps::HasNext(step, count)) SetChainStep(*chain, step + dir);
            }
        }
    }

    // The right-click menu's choice for aId's button, once no button is being drawn.
    void ApplyButtonAct(uint64_t aId, EButtonAct aAct)
    {
        switch (aAct)
        {
        case EButtonAct::None: break;
        case EButtonAct::Lock:
        case EButtonAct::Unlock:
            if (s_Buttons.SetLocked(aId, aAct == EButtonAct::Lock)) SaveScreenButtons();
            break;
        case EButtonAct::Hide:
            // A button for something that's gone is removed; any other keeps its place for later.
            if (ButtonRefOf(aId).Item || ButtonRefOf(aId).InTrash ? s_Buttons.SetShown(aId, false) == OnScreenButtons::ESet::Changed
                                                                  : s_Buttons.Remove(aId))
                SaveScreenButtons();
            break;
        case EButtonAct::OpenInLibrary: OpenInLibraryInFront(aId); break;
        case EButtonAct::StartOver:
            if (const Node* chain = ButtonRefOf(aId).Item; chain && chain->IsChain()) SetChainStep(*chain, 0);
            break;
        }
    }

    void DrawFolderWindow(const Here& aHere); // below

    // Every shown button, then the open folder window. Nothing when every button is hidden or the
    // game isn't in gameplay.
    void DrawScreenButtons()
    {
        if (s_ButtonsToggleRequest)
        {
            s_ButtonsToggleRequest = false;
            SetScreenButtonsShown(!s_ButtonsAllShown);
        }
        const bool gameplay = InGameplay();
        if (!s_ButtonsAllShown || !gameplay || s_Buttons.CountShown() == 0)
        {
            ButtonsNotDrawn();
            return;
        }
        const Here here = WhereAmI();
        const bool busy = Sender::IsBusy();
        uint64_t act = 0;
        EButtonAct what = EButtonAct::None;
        const std::vector<OnScreenButtons::Entry>& entries = s_Buttons.Entries();
        const bool markTarget = s_ChainWinsShown.size() > 1; // last frame's: underline the keybinds' chain
        s_ChainWinsShown.clear();
        for (size_t i = 0; i < entries.size(); i++)
        {
            const OnScreenButtons::Entry& e = entries[i];
            if (!OnScreenButtons::Visible(s_ButtonsAllShown, e.Shown, gameplay)) continue;
            const ButtonRef& ref = ButtonRefOf(e.Id);
            const OnScreenButtons::EState state = ButtonStateOf(ref, here);
            ButtonWin& w = s_ButtonWins[e.Id];
            EButtonAct a = EButtonAct::None;
            const bool chain = ref.Item && ref.Item->IsChain();
            EChainAct chainAct = EChainAct::None;
            const bool clicked = DrawScreenButtonWindow(e, i, w, ref, [&]() {
                if (chain)
                {
                    chainAct = DrawChainFace(w, *ref.Item, state, busy, e.Locked, markTarget && e.Id == s_ChainKeyTarget);
                    return chainAct != EChainAct::None;
                }
                const bool c = DrawScreenButtonFace(w, ref, state, busy);
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByPopup)) ScreenButtonTooltip(ref, state, e.Locked);
                return c;
            }, a);
            if (a != EButtonAct::None)
            {
                act  = e.Id;
                what = a;
            }
            if (chain)
            {
                if (w.Appearing == 0) s_ChainWinsShown.push_back(e.Id); // seen: a window still settling isn't moved by the keys
                if (clicked || w.Dragging || a == EButtonAct::StartOver) s_ChainKeyLast = e.Id; // the chain keybinds move it now
                // Prev, Next and Start over only move the step (they work while the step can't be
                // sent here); the main button sends the current step and never moves it.
                if (!clicked) continue;
                const int step = ChainStep(*ref.Item);
                switch (chainAct)
                {
                case EChainAct::None: break;
                case EChainAct::Prev: SetChainStep(*ref.Item, step - 1); break;
                case EChainAct::Next: SetChainStep(*ref.Item, step + 1); break;
                case EChainAct::StartOver: SetChainStep(*ref.Item, 0); break;
                case EChainAct::Send:
                    if (const Node* cur = ChainCurrent(*ref.Item); cur && OnScreenButtons::Acts(state))
                    {
                        CloseFolderWindow();
                        SendMacro(*cur, ESendFrom::Button); // every check and refusal as for Send now
                    }
                    break;
                }
                continue;
            }
            if (!clicked || !OnScreenButtons::Acts(state) || !ref.Item) continue;
            if (ref.Item->IsFolder())
            {
                const bool wasOpen = s_FolderWin.Open && s_FolderWin.ButtonId == e.Id;
                CloseFolderWindow(); // a second click closes it; another folder button opens its own
                if (!wasOpen) OpenFolderWindow(e.Id);
            }
            else
            {
                CloseFolderWindow();
                SendMacro(*ref.Item, ESendFrom::Button); // every check and refusal as for Send now
            }
        }
        ApplyChainKey();
        DrawFolderWindow(here);
        ApplyButtonAct(act, what); // now that no button is being drawn
    }

    // A folder button's window: right beside its button, never dragged, at most 60% of the
    // screen's height (then it scrolls), fully on the screen. It lists the folder's contents as the
    // quick menu window does (DrawFolderList: only what's active here, blocked macros greyed with
    // the reason; folders open in place), and closes after a send, on a click outside it (not on
    // its own button), a map change, the game losing focus or leaving gameplay, or its button going.
    void DrawFolderWindow(const Here& aHere)
    {
        FolderWin& w = s_FolderWin;
        if (!w.Open) return;
        const OnScreenButtons::Entry* entry = s_Buttons.Find(w.ButtonId);
        const auto bw = s_ButtonWins.find(w.ButtonId);
        const ButtonRef& ref = ButtonRefOf(w.ButtonId);
        OnScreenButtons::CloseFacts before;
        before.ButtonGone = !entry || !entry->Shown || bw == s_ButtonWins.end() || bw->second.LastFrame != ImGui::GetFrameCount() ||
                            !ref.Item || !ref.Item->IsFolder() || ButtonStateOf(ref, aHere) != OnScreenButtons::EState::Ready;
        before.InGameplay  = InGameplay();
        before.MapChanged  = aHere.MapId != w.MapId;
        // MumbleLink's focus flag, only while it's being written (as the quick menu window does).
        before.GameFocused = !s_Mumble || !MumbleMoving(1.0) || s_Mumble->Context.IsGameFocused;
        if (OnScreenButtons::Decide(before) != OnScreenButtons::EClose::None)
        {
            CloseFolderWindow();
            return;
        }
        const ButtonWin& button = bw->second;
        const QuickWindow::Vec screen = ScreenSize();
        const QuickWindow::Vec size = w.Size.X > 0.0f ? w.Size : QuickWindow::Vec{Px(220.0f), Px(200.0f)};
        const QuickWindow::Vec pos = OnScreenButtons::FolderWindowPos({button.FaceMin.x, button.FaceMin.y}, {button.FaceMax.x, button.FaceMax.y},
                                                                      size, screen, Px(6.0f));
        const bool hidden = w.Appearing > 0;
        ImGui::SetNextWindowPos(ImVec2(pos.X, pos.Y), ImGuiCond_Always);
        ImGui::SetNextWindowSizeConstraints(ImVec2(0.0f, 0.0f), ImVec2(FLT_MAX, OnScreenButtons::FolderMaxHeight(screen.Y)));
        if (hidden) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0.0f);
        const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                                       ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_AlwaysAutoResize |
                                       ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
                                       ImGuiWindowFlags_NoNav | (hidden ? ImGuiWindowFlags_NoInputs : 0);
        bool sent = false;
        const bool drawn = ImGui::Begin("###chatmsg_btnfolder", nullptr, flags);
        ImGuiWindow* win = ImGui::GetCurrentWindow();
        if (w.Appearing == OnScreenButtons::kAppearFrames) ImGui::BringWindowToDisplayFront(win); // in front, without taking focus
        if (drawn)
        {
            ImGui::PushStyleColor(ImGuiCol_Text, FolderColourVec(*ref.Item));
            ImGui::TextUnformatted(ref.Item->Name.c_str());
            ImGui::PopStyleColor();
            ImGui::Separator();
            if (Sender::IsBusy()) ImGui::TextColored(kWarnColor, "%s", T("Sending..."));
            s_ShownPinned.clear(); // no Favourites list here: the pin menu offers Pin and Unpin only
            s_MenuInWindow = true; // rows only act on a press that began on them (SEC-071)
            s_MenuFrom     = ESendFrom::Button;
            sent = DrawFolderList(*ref.Item, aHere, w.Folders, false);
            s_MenuFrom     = ESendFrom::Menu;
            s_MenuInWindow = false;
            s_MenuSent     = false;
            ApplyPinRequest(); // after every row is drawn
        }
        const bool hovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_RootAndChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByPopup |
                                                    ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
        w.Size = {win->Size.x, win->Size.y};
        ImGui::End();
        if (hidden)
        {
            ImGui::PopStyleVar();
            w.Appearing--;
        }
        OnScreenButtons::CloseFacts after;
        after.Sent = sent;
        // A click on the game world reaches only our hook (Nexus gives ImGui a click only while ImGui
        // wants it); it's never stopped.
        const uint32_t seenClicks = Hotkeys::SeenPresses().Clicks;
        const bool     hookClick  = seenClicks != w.SeenClicks;
        w.SeenClicks = seenClicks;
        const bool clicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left) || ImGui::IsMouseClicked(ImGuiMouseButton_Right) ||
                             ImGui::IsMouseClicked(ImGuiMouseButton_Middle) || hookClick;
        // Outside: not on the window, a pop-up of it (a right-click's pin menu) or its own button (a
        // click there toggles it when released).
        bool ourPopup = false;
        for (const ImGuiPopupData& p : GImGui->OpenPopupStack)
            if (!p.Window || (p.Window->ParentWindow && p.Window->ParentWindow->RootWindow == win)) ourPopup = true;
        after.ClickedOutside = !hidden && clicked && !hovered && !ourPopup && !button.Hovered;
        if (OnScreenButtons::Decide(after) != OnScreenButtons::EClose::None) CloseFolderWindow();
    }

    // --- Scheduled macros' and schedule chains' boxes (docs/design.md, "Scheduled macros", "Schedule chains") ---
    // One small window per open box: the macro's name and turn, when it's due, the Start or Send
    // button (not while it only waits), Skip and Cancel. A schedule chain's has one more line, its current
    // stage, and sends that stage's message. What's open, the turns and the states are
    // ScheduleBoxes::List's (s_Boxes, above SendMacro); here they're drawn, a click is turned into a
    // send, and the send log and settings.json are kept up.
    //
    // NOTHING IS SENT WITHOUT A CLICK: ESendFrom::Box and BoxStart are only used in ApplyBoxAct, for
    // a click that began on the button (SEC-071) and on a box whose buttons hadn't changed, moved or
    // appeared in the half second before it (ScheduleBoxes::PressGuard). A turn is used up only when
    // the sender reports the macro sent (PollSender, for the box in s_BoxSend). Go to stage only makes a
    // stage's first turn due: it never sends. A box never takes the keyboard and stops no
    // message.

    struct BoxWin
    {
        ButtonWin   Win;                 // where it is, dragging, its name cut to fit
        const Node* Item = nullptr;      // the scheduled macro or schedule chain; only while s_BoxItemsGen == s_TreeGen
        // What the main button sends: Item itself, or a schedule chain's current stage. As Item; a chain's is worked
        // out again when the box or the library changes, and each second (before Start the stage follows the clock).
        const Node* Sends    = nullptr;
        uint64_t    StageId  = 0;       // a schedule chain's current stage, 0 for a scheduled macro
        uint64_t    StageGen = ~0ull, StageTree = ~0ull;
        int64_t     StageAt  = -1;
        const void* StageLang = nullptr;
        std::string StageLine;          // "Stage 2 of 3: 1st Hour"
        uint64_t    GoTo     = 0;       // the stage picked under Go to stage
        std::string Name;                // the macro's, for the send log when it's gone
        ScheduleBoxes::PressGuard Guard;
        double      PulseUntil = 0.0;    // the border pulses until then
        bool        Revealed   = false;  // hidden until due, but shown because the player asked for it
        size_t      Slot       = 0;      // a first place no other box has
        // Its texts, built again when the box changes, and each second while it counts down.
        uint64_t    TextGen  = 0;
        int64_t     TextAt   = -1;
        const void* TextLang = nullptr;
        std::string When, Count;
        // Its width: that of its longest text so far, so it stays the same from state to state.
        uint64_t    WidthGen  = ~0ull;
        float       WidthFont = 0.0f;
        const void* WidthLang = nullptr;
        float       Width     = 0.0f;
        float       CountW    = 0.0f; // the turn in the title at its widest ("10/10"), with its gap
    };
    std::unordered_map<uint64_t, BoxWin> s_BoxWins;
    uint64_t s_BoxItemsGen = ~0ull; // s_TreeGen the items were looked up for
    uint64_t s_BoxListGen  = 0;     // s_Boxes.Gen() the windows were looked over for
    int64_t  s_BoxTickAt   = -1;    // the second the states were last checked in

    void ResetBoxes()
    {
        s_Boxes = ScheduleBoxes::List{ZoneOffset};
        s_BoxSend = {};
        s_BoxWins.clear();
        s_BoxItemsGen = ~0ull;
        s_BoxListGen  = 0;
        s_BoxTickAt   = -1;
    }

    // What a box can be open for, by id: the scheduled macros and the schedule chains (not their stages).
    using BoxItems = std::unordered_map<uint64_t, const Node*>;
    void CollectScheduled(const Node& aFolder, BoxItems& aOut)
    {
        for (const auto& c : aFolder.Children)
            if (!c->IsPlainFolder()) aOut[c->Id] = c.get();
            else CollectScheduled(*c, aOut);
    }
    BoxItems CollectBoxItems()
    {
        BoxItems items;
        CollectScheduled(s_Tree.Scheduled(), items);
        CollectScheduled(s_Tree.ScheduleChains(), items);
        return items;
    }

    // A scheduled macro's schedule and a schedule chain's plan from aItems, as ScheduleBoxes asks for them.
    ScheduleBoxes::List::LookupFn SchedulesOf(const BoxItems& aItems)
    {
        return [&aItems](uint64_t aId) -> const Schedule::Setting* {
            const auto n = aItems.find(aId);
            return n == aItems.end() || !n->second->IsMacro() ? nullptr : &n->second->Schedule;
        };
    }
    ScheduleBoxes::PlanFn PlansOf(const BoxItems& aItems, std::unordered_map<uint64_t, ScheduleChain::Plan>& aPlans)
    {
        return [&aItems, &aPlans](uint64_t aId) -> const ScheduleChain::Plan* {
            const auto n = aItems.find(aId);
            if (n == aItems.end() || !n->second->IsSeries()) return nullptr;
            const auto known = aPlans.find(aId);
            return known != aPlans.end() ? &known->second : &aPlans.emplace(aId, MacroTree::PlanOf(*n->second)).first->second;
        };
    }

    // The boxes that were open when the game closed. After the library is loaded.
    void LoadBoxes(const nlohmann::json& aSettings)
    {
        ResetBoxes();
        if (const auto p = aSettings.find(ScheduleBoxes::kPlacesSetting); p != aSettings.end()) s_Boxes.PlacesFromJson(*p);
        const auto macros = aSettings.find(ScheduleBoxes::kSetting);
        const auto chains = aSettings.find(ScheduleBoxes::kSeriesSetting);
        if (macros == aSettings.end() && chains == aSettings.end()) return;
        const BoxItems items = CollectBoxItems();
        std::unordered_map<uint64_t, ScheduleChain::Plan> plans;
        const ScheduleBoxes::Now now = BoxNow();
        if (macros != aSettings.end()) s_Boxes.FromJson(*macros, SchedulesOf(items), now);
        if (chains != aSettings.end()) s_Boxes.SeriesFromJson(*chains, PlansOf(items, plans), now);
    }

    // What happened to the boxes goes into the send log, and what's saved about them is saved.
    void FlushBoxes()
    {
        for (const ScheduleBoxes::Event& ev : s_Boxes.TakeEvents())
        {
            const Node* item = s_Tree.Find(ev.Id); // gone from Scheduled, but maybe not from the library
            const auto  w = s_BoxWins.find(ev.Id);
            const std::string name = item ? item->Name : w != s_BoxWins.end() ? w->second.Name : std::string();
            // A schedule chain's turn is its stage's: "Chain: stage", counted up per stage.
            const Node* stage = ev.Stage != 0 ? s_Tree.Find(ev.Stage) : nullptr;
            const Node* n = ev.Series ? stage : item;
            SendLog::Entry e;
            e.Time    = ClockText();
            e.MacroId = ev.Stage != 0 ? ev.Stage : ev.Id;
            e.Macro   = stage ? Fmt(T("%s: %s"), name.c_str(), stage->Name.c_str()) : name;
            e.From    = SendLog::EFrom::Box;
            if (n) e.Channels = SendLog::ChannelSummary(MessageOf(*n).Lines, false); // no whisper names: the log can be copied
            e.Result  = ev.Kind == ScheduleBoxes::EEvent::Skipped  ? SendLog::EResult::Skipped
                      : ev.Kind == ScheduleBoxes::EEvent::Missed   ? SendLog::EResult::Missed
                                                                   : SendLog::EResult::Cancelled;
            e.Detail  = ScheduleBoxes::Detail(ev, s_12Hours);
            e.Count   = ev.Count;
            s_SendLog.Add(std::move(e));
        }
        if (s_Boxes.TakeUnsaved())
        {
            const bool macros = Storage::SaveSetting(ScheduleBoxes::kSetting, s_Boxes.ToJson());
            const bool chains = Storage::SaveSetting(ScheduleBoxes::kSeriesSetting, s_Boxes.SeriesToJson());
            if (!macros || !chains) LogF(LOGL_WARNING, "The open boxes of scheduled macros and schedule chains couldn't be saved.");
        }
        if (s_Boxes.TakePlacesUnsaved() && !Storage::SaveSetting(ScheduleBoxes::kPlacesSetting, s_Boxes.PlacesToJson()))
            LogF(LOGL_WARNING, "The places of scheduled macros' boxes couldn't be saved.");
    }

    // Its box closed by itself (its last turn is over, say) while it was dragged: the next one opens there.
    void KeepDragged(uint64_t aId, const BoxWin& aWin)
    {
        if (aWin.Win.Dragging) s_Boxes.RememberPlace(aId, QuickWindow::SpotFor(aWin.Win.Pos, ScreenSize()));
    }

    // Once a frame, after the sender's result and the held macro were looked at: a few compares while no
    // box is open. The states are checked once a second, and the scheduled macros and schedule chains (with
    // their stages) looked up only after the library or a box changed.
    void StepBoxes()
    {
        if (!s_Boxes.Empty())
        {
            const ScheduleBoxes::Now now = BoxNow();
            // A send that ended any other way than through PollSender's report (refused when its wait for
            // chat was over, or dropped): the turn stays. IsBusy is read first: idle means the last
            // result is out, so StatusSeq has it.
            for (size_t i = 0; i < s_Boxes.Boxes().size(); i++)
            {
                const ScheduleBoxes::Box& b = s_Boxes.Boxes()[i];
                if (!b.Busy) continue;
                if (s_BoxSend.Box == b.Id)
                {
                    if (Sender::IsBusy() || Sender::StatusSeq() != s_SendSeenSeq || s_ChatWait.Waiting()) continue;
                    s_BoxSend = {};
                }
                s_Boxes.SendEnded(b.Id, false, now);
                break; // the list may have changed; one is sent at a time anyway
            }
            if (s_BoxItemsGen != s_TreeGen || s_BoxListGen != s_Boxes.Gen())
            {
                const BoxItems items = CollectBoxItems();
                if (s_BoxItemsGen != s_TreeGen)
                {
                    std::unordered_map<uint64_t, ScheduleChain::Plan> plans;
                    s_Boxes.Sync(SchedulesOf(items), now);
                    s_Boxes.SyncSeries(PlansOf(items, plans), now);
                }
                FlushBoxes(); // while a closed box's name is still known
                for (auto it = s_BoxWins.begin(); it != s_BoxWins.end();)
                {
                    if (s_Boxes.Find(it->first)) { ++it; continue; }
                    KeepDragged(it->first, it->second);
                    it = s_BoxWins.erase(it);
                }
                for (const ScheduleBoxes::Box& b : s_Boxes.Boxes())
                {
                    BoxWin& w = s_BoxWins[b.Id];
                    const auto n = items.find(b.Id);
                    w.Item  = n == items.end() ? nullptr : n->second;
                    w.Sends = nullptr; // looked up again (BoxStage)
                    w.StageGen = ~0ull;
                    if (w.Item) w.Name = w.Item->Name;
                }
                s_BoxItemsGen = s_TreeGen;
                s_BoxListGen  = s_Boxes.Gen();
            }
            if (now.Utc != s_BoxTickAt)
            {
                s_BoxTickAt = now.Utc;
                s_Boxes.Tick(now);
            }
        }
        else if (!s_BoxWins.empty())
        {
            FlushBoxes();
            for (const auto& kv : s_BoxWins) KeepDragged(kv.first, kv.second);
            s_BoxWins.clear();
            s_BoxItemsGen = ~0ull;
        }
        FlushBoxes();
    }

    // Open, but not to be seen: hidden until due, or with all the on-screen buttons. OpenBox shows it again.
    bool IsBoxHidden(const ScheduleBoxes::Box& aBox)
    {
        const auto w = s_BoxWins.find(aBox.Id);
        const bool revealed = w != s_BoxWins.end() && w->second.Revealed;
        return !s_ButtonsAllShown || (!revealed && !ScheduleBoxes::ShowsNow(aBox));
    }

    void OpenBox(const Node& aItem, const char* aWhat)
    {
        ScheduleChain::Plan plan;
        ScheduleBoxes::EOpen opened;
        if (aItem.IsSeries())
        {
            plan   = MacroTree::PlanOf(aItem);
            opened = s_Boxes.OpenSeries(aItem.Id, plan, BoxNow(), s_Buttons.CountShown());
        }
        else opened = s_Boxes.Open(aItem.Id, aItem.Schedule, BoxNow(), s_Buttons.CountShown());
        switch (opened)
        {
        case ScheduleBoxes::EOpen::Opened: break;
        case ScheduleBoxes::EOpen::Already:
        {
            BoxWin& w = s_BoxWins[aItem.Id];
            w.PulseUntil = ImGui::GetTime() + ScheduleBoxes::kPulseSec;
            w.Revealed   = true;
            break;
        }
        case ScheduleBoxes::EOpen::NotSet:
            if (aItem.IsSeries())
            {
                size_t stage = 0;
                const ScheduleChain::EProblem problem = ScheduleChain::Check(plan, &stage);
                ShowError(aWhat, Fmt(T("The box of \"%s\" can't be opened: %s"), aItem.Name.c_str(), ScheduleChain::Why(problem, stage).c_str()));
            }
            else
                ShowError(aWhat, Fmt(T("\"%s\" has no schedule, so its box can't be opened. Pick one in its Schedule section first."),
                                     aItem.Name.c_str()));
            return;
        case ScheduleBoxes::EOpen::Full:
            ShowError(aWhat, Fmt(T("You can have up to %d on-screen buttons and boxes together. Untick a button or cancel a box "
                                   "first, then open \"%s\"."), static_cast<int>(ScheduleBoxes::kMaxBoxes), aItem.Name.c_str()));
            return;
        }
        SetScreenButtonsShown(true); // hidden with the keybind: opening one shows them all again
    }

    // The box's line that says when, for the box and the quick menu.
    const std::string& BoxWhen(const ScheduleBoxes::Box& aBox)
    {
        BoxWin& w = s_BoxWins[aBox.Id];
        const ScheduleBoxes::Now now = BoxNow();
        // The countdown each second; the others only name a day or a time ("tomorrow"): each minute.
        const int64_t at = aBox.State == ScheduleBoxes::EState::Waiting ? now.Utc : now.Utc / 60;
        if (w.TextGen != s_Boxes.Gen() || w.TextAt != at || w.TextLang != Localization::Active())
        {
            w.TextGen  = s_Boxes.Gen();
            w.TextAt   = at;
            w.TextLang = Localization::Active();
            w.When     = ScheduleBoxes::When(s_Boxes, aBox, now, s_12Hours);
            const int turn = ScheduleBoxes::TurnShown(aBox);
            w.Count = turn > 0 ? ChainSteps::Counter(turn - 1, static_cast<size_t>(ScheduleBoxes::TurnsOf(aBox))) : std::string();
        }
        return w.When;
    }

    // "Stage 2 of 3: 1st Hour".
    std::string StageLineOf(size_t aAt, size_t aCount, const std::string& aName)
    {
        return Fmt(T("Stage %zu of %zu: %s"), aAt + 1, aCount, aName.c_str());
    }

    // What the box's main button sends, in w.Sends: null while that can't be said (it isn't drawn then).
    void BoxStage(BoxWin& w, const ScheduleBoxes::Box& aBox)
    {
        if (!aBox.Series || !w.Item)
        {
            w.Sends = w.Item;
            return;
        }
        const ScheduleBoxes::Now now = BoxNow();
        if (w.StageGen == s_Boxes.Gen() && w.StageTree == s_TreeGen && w.StageAt == now.Utc && w.StageLang == Localization::Active()) return;
        w.StageGen  = s_Boxes.Gen();
        w.StageTree = s_TreeGen;
        w.StageAt   = now.Utc;
        w.StageLang = Localization::Active();
        w.StageId   = ScheduleBoxes::StageNow(aBox, now);
        w.Sends     = nullptr;
        const auto& stages = w.Item->Children;
        for (size_t i = 0; i < stages.size(); i++)
        {
            if (stages[i]->Id != w.StageId) continue;
            w.Sends     = stages[i].get();
            w.StageLine = StageLineOf(i, stages.size(), w.Sends->Name);
        }
    }

    constexpr float kBoxTextBasePx = 240.0f; // its line of text wraps when it's longer than this

    // The box's width: its longest text so far (a longer line wraps), the names of every button it can
    // have included, so it doesn't change with its state or the map.
    float BoxWidth(BoxWin& w, const ScheduleBoxes::Box& aBox, float aTitleX)
    {
        const ImGuiStyle& style = ImGui::GetStyle();
        const float font = ImGui::GetFontSize();
        const auto textW = [](const std::string& s) { return UiFont::OneLineWidth(s.c_str()); };
        const auto lineW = [&](const std::string& s) { return std::min(textW(s), Px(kBoxTextBasePx)); };
        if (w.WidthGen != s_TreeGen || w.WidthFont != font || w.WidthLang != Localization::Active())
        {
            w.WidthGen  = s_TreeGen;
            w.WidthFont = font;
            w.WidthLang = Localization::Active();
            float widest = lineW(T("Not set for this map"));
            for (const char* word : {T("Start"), T("Send"), T("Force Start"), T("Force Send")})
                widest = std::max(widest, ScreenFaceWidth(textW(word), false) + style.FramePadding.x);
            widest = std::max(widest, textW(T("Skip")) + textW(T("Cancel")) + style.FramePadding.x * 4.0f + Px(12.0f));
            int every = aBox.Times.EveryMin, turns = aBox.Times.Times;
            if (aBox.Series) // the longest of every stage, so the box stays as wide from stage to stage
            {
                every = turns = 1;
                for (const ScheduleChain::Step& s : aBox.Plan.Stages)
                {
                    every = std::max(every, s.Time.EveryMin);
                    turns = std::max(turns, s.Time.Times);
                }
                const auto& stages = w.Item->Children;
                for (size_t i = 0; i < stages.size(); i++)
                    widest = std::max(widest, lineW(StageLineOf(i, stages.size(), stages[i]->Name)));
            }
            widest = std::max(widest, lineW(Fmt(TR("next in %s"), every >= 60 ? "00:00:00" : "00:00")));
            w.Width  = widest;
            w.CountW = std::floor(font * 0.75f) + textW(ChainSteps::Counter(turns - 1, static_cast<size_t>(turns)));
        }
        const float count = w.Count.empty() ? 0.0f : w.CountW;
        w.Width = std::max({w.Width, std::ceil(aTitleX + textW(w.Win.Title) + count), lineW(w.When)});
        return w.Width;
    }

    // When a stage is in this run: "8:02 pm to 8:03 pm", "0:02 to 0:03 after Start", or "over".
    std::string StageWhen(const ScheduleBoxes::StageTime& aTime)
    {
        switch (aTime.Kind)
        {
        case ScheduleBoxes::EStageTime::Clock:
            return aTime.From == aTime.To ? Schedule::Clock(aTime.From, s_12Hours)
                                          : Fmt(T("%s to %s"), Schedule::Clock(aTime.From, s_12Hours).c_str(), Schedule::Clock(aTime.To, s_12Hours).c_str());
        case ScheduleBoxes::EStageTime::AfterStart: return SpanWords(ScheduleChain::Start{}, {aTime.From, aTime.To});
        case ScheduleBoxes::EStageTime::Over:       return T("over");
        }
        return {};
    }

    // What the box's parts say on hover (BoxTooltip): the macro's note and lines as an on-screen button's,
    // why it can't be sent, what a click does and the schedule in words. Built only while hovered.
    // A schedule chain's says it for its current stage, and lists its stages with their times in this run.
    void BoxStageLines(const ScheduleBoxes::Box& aBox, const Node& aSeries)
    {
        const std::vector<ScheduleBoxes::StageTime> times = ScheduleBoxes::StageTimes(s_Boxes, aBox, BoxNow());
        for (size_t i = 0; i < times.size() && i < aSeries.Children.size(); i++)
        {
            const ScheduleBoxes::StageTime& t = times[i];
            std::string line = std::to_string(i + 1) + ". " + aSeries.Children[i]->Name + "  " + StageWhen(t);
            if (t.Here) line += std::string("  ") + T("(you are here)");
            if (t.Here) ImGui::TextUnformatted(line.c_str());
            else ImGui::TextDisabled("%s", line.c_str());
        }
    }

    void BoxTooltip(const ScheduleBoxes::Box& aBox, const BoxWin& aWin, bool aActive, bool aBlocked, bool aButton)
    {
        using ScheduleBoxes::EState;
        const Node& aMacro = *aWin.Sends;
        ImGui::BeginTooltip();
        UiFont::PushTooltipWrap();
        ImGui::TextUnformatted(aWin.Item->Name.c_str());
        if (aBox.Series) ImGui::TextUnformatted(aWin.StageLine.c_str());
        if (aBlocked)
            ImGui::TextColored(kWarnColor, "%s", T("Linked to a text file, an advanced option that's off:\n"
                                                   "turn on \"Advanced options\" on the addon's options page to send it."));
        else if (!aActive)
            ImGui::TextColored(kWarnColor, "%s", T("Not set for this map or game mode: Force sends it here anyway."));
        ButtonTipLines(aMacro);
        ImGui::Separator();
        if (aButton && !aBlocked)
        {
            const bool at = aBox.Series || aBox.Times.Kind == Schedule::EKind::At;
            ImGui::TextUnformatted(aBox.Busy                   ? T("It's being sent, or waits until you've closed chat.")
                                   : aBox.State == EState::Due   ? T("Click to send it now.")
                                   : aBox.State == EState::Ready ? (aBox.Series && ScheduleBoxes::Dated(aBox)
                                                                        ? T("Click to start: this sends this stage's message. The times below stay as they are.")
                                                                        : T("Click to start: this sends the first message."))
                                   : at                          ? T("It isn't time yet: the button can be clicked when it is.")
                                                                 : T("Its hours haven't begun: Start can be clicked when they do."));
        }
        if (aBox.Series)
        {
            BoxStageLines(aBox, *aWin.Item);
            ImGui::TextDisabled("%s", ScheduleChain::StartWords(aBox.Plan.Begin, s_12Hours).c_str());
        }
        else ImGui::TextDisabled("%s", Schedule::Words(aBox.Times, s_12Hours).c_str());
        if (aBox.Series)
            ImGui::TextDisabled("%s", aBox.Locked ? T("Right-click for more, and to see each stage's message.")
                                                  : T("Drag the grip or the title to move the box. Right-click for more, and to see each stage's message."));
        else
            ImGui::TextDisabled("%s", aBox.Locked ? T("Right-click for more.") : T("Drag the grip or the title to move the box. Right-click for more."));
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }

    // Start or Send, across the box: the first line's channel colour as a thin bar at its left, as on
    // an on-screen button. aGold (it's due): taller and gold with dark text. True for a click that
    // began on it.
    bool BoxMainButton(const char* aWord, const Node& aMacro, float aWidth, bool aGold, bool aOn)
    {
        const ImGuiStyle& style = ImGui::GetStyle();
        const float font = ImGui::GetFontSize();
        const ImVec2 size(aWidth, aGold ? std::floor(ImGui::GetFrameHeight() * 1.6f) : ImGui::GetFrameHeight());
        const ImVec2 pos = ImGui::GetCursorScreenPos();
        const bool clicked = ImGui::InvisibleButton("##boxsend", size);
        const bool hovered = aOn && ImGui::IsItemHovered();
        const bool held    = hovered && ImGui::IsItemActive();
        const float alpha  = aOn ? 1.0f : kDimAlpha;
        ImVec4 bg   = style.Colors[held ? ImGuiCol_ButtonActive : hovered ? ImGuiCol_ButtonHovered : ImGuiCol_Button];
        ImVec4 text = style.Colors[ImGuiCol_Text];
        if (aGold)
        {
            bg = ImGui::ColorConvertU32ToFloat4(kTourColor);
            const float shade = held ? 0.8f : hovered ? 1.0f : 0.9f;
            bg.x *= shade;
            bg.y *= shade;
            bg.z *= shade;
            text = ImVec4(0.10f, 0.08f, 0.02f, 1.0f);
        }
        bg.w   *= alpha;
        text.w *= alpha;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y), ImGui::GetColorU32(bg), style.FrameRounding);
        const float barW = std::max(Px(3.0f), std::floor(font * 0.2f));
        ImVec4 bar = ChannelColorVec(FirstChannel(aMacro));
        bar.w *= alpha;
        dl->AddRectFilled(pos, ImVec2(pos.x + barW, pos.y + size.y), ImGui::GetColorU32(bar), style.FrameRounding, ImDrawCornerFlags_Left);
        const ImVec2 t = ImGui::CalcTextSize(aWord);
        dl->AddText(ImVec2(std::max(pos.x + barW, std::floor(pos.x + (size.x - t.x) * 0.5f)), std::floor(pos.y + (size.y - t.y) * 0.5f)),
                    ImGui::GetColorU32(text), aWord);
        const ImVec2 press = ImGui::GetIO().MouseClickedPos[ImGuiMouseButton_Left];
        return aOn && clicked && OnScreenButtons::PressStartedIn({press.x, press.y}, {pos.x, pos.y}, {pos.x + size.x, pos.y + size.y});
    }

    enum class EBoxAct { None, Send, Skip, Cancel, GoToStage, HideUntilDue, ShowAlways, Lock, Unlock, OpenInLibrary };

    // What a stage sends, while Go to stage's item for it is hovered: its name, times, note and lines. It only shows.
    // Beside the menu (right, or left when there's no room), so it never covers the stages below.
    void StagePreview(const ScheduleBoxes::Box& aBox, const Node& aStage)
    {
        static ImVec2 s_Size; // as last drawn: this one's isn't known before it's drawn
        const ImVec2 menu = ImGui::GetWindowPos(), screen = ImGui::GetIO().DisplaySize;
        const float menuW = ImGui::GetWindowSize().x, gap = Px(4.0f);
        const QuickWindow::Vec pos = OnScreenButtons::FolderWindowPos(
            {menu.x, ImGui::GetItemRectMin().y}, {menu.x + menuW, ImGui::GetItemRectMax().y},
            {s_Size.x, s_Size.y}, {screen.x, screen.y}, gap);
        ImGui::SetNextWindowPos(ImVec2(std::floor(pos.X), std::floor(pos.Y)), ImGuiCond_Always);
        ImGui::BeginTooltip();
        // As wide as other tooltips (UiFont::PushTooltipWrap), but never wider than the room at the wider side:
        // long lines at a big text size fitted on neither, and covered the stages.
        const float room = std::max(menu.x, screen.x - menu.x - menuW) - gap - ImGui::GetStyle().WindowPadding.x - 1.0f;
        ImGui::PushTextWrapPos(std::min(ImGui::GetFontSize() * 35.0f, std::max(room, ImGui::GetFontSize() * 8.0f)));
        ImGui::TextUnformatted(aStage.Name.c_str());
        for (const ScheduleBoxes::StageTime& t : ScheduleBoxes::StageTimes(s_Boxes, aBox, BoxNow()))
            if (t.Id == aStage.Id) ImGui::TextDisabled("%s", StageWhen(t).c_str());
        if (IsBlocked(aStage))
            ImGui::TextColored(kWarnColor, "%s", T("Linked to a text file, an advanced option that's off:\n"
                                                   "turn on \"Advanced options\" on the addon's options page to send it."));
        ButtonTipLines(aStage);
        ImGui::PopTextWrapPos();
        s_Size = ImGui::GetWindowSize();
        ImGui::EndTooltip();
    }

    // A schedule chain's Go to stage: every stage, "(now)" after the current one. A pick only counts when its press
    // began on it (SEC-071). It never sends: the stage's first turn becomes due.
    EBoxAct DrawGoToStage(const ScheduleBoxes::Box& aBox, BoxWin& aWin)
    {
        EBoxAct act = EBoxAct::None;
        const bool open = ImGui::BeginMenu(T("Go to stage"), !aBox.Busy);
        if (!open && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("%s", aBox.Busy ? T("This stage is being sent, or waits until you've closed chat.")
                                              : T("For an event that starts early or late: the stage's first message is due at\n"
                                                  "once, and the later times count from there. Nothing is sent."));
        if (!open) return act;
        const auto& stages = aWin.Item->Children;
        for (size_t i = 0; i < stages.size(); i++)
        {
            const Node& s = *stages[i];
            const std::string label = std::to_string(i + 1) + ". " + LabelText::Label(s.Name);
            ImGui::PushID(static_cast<int>(i));
            const bool clicked = ImGui::MenuItem((s.Id == aWin.StageId ? Fmt(T("%s (now)"), label.c_str()) : label).c_str());
            const ImVec2 press = ImGui::GetIO().MouseClickedPos[ImGuiMouseButton_Left];
            const ImVec2 min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
            if (clicked && OnScreenButtons::PressStartedIn({press.x, press.y}, {min.x, min.y}, {max.x, max.y}))
            {
                aWin.GoTo = s.Id;
                act = EBoxAct::GoToStage;
            }
            if (ImGui::IsItemHovered()) StagePreview(aBox, s);
            ImGui::PopID();
        }
        ImGui::EndMenu();
        return act;
    }

    EBoxAct DrawBoxContext(const ScheduleBoxes::Box& aBox, BoxWin& aWin)
    {
        EBoxAct act = EBoxAct::None;
        if (!ImGui::BeginPopup("##boxctx")) return act;
        if (aBox.Series)
        {
            act = DrawGoToStage(aBox, aWin);
            ImGui::Separator();
        }
        if (ImGui::MenuItem(T("Hide until due"), nullptr, aBox.HideUntilDue)) act = aBox.HideUntilDue ? EBoxAct::ShowAlways : EBoxAct::HideUntilDue;
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", T("Ticked: the box is hidden while it waits, and shows again when it's ready or due.\n"
                                      "To see it sooner, open it from the library or the quick menu."));
        if (ImGui::MenuItem(aBox.Locked ? T("Unlock") : T("Lock"))) act = aBox.Locked ? EBoxAct::Unlock : EBoxAct::Lock;
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", aBox.Locked ? T("Shows the grip again, to move the box.") : T("Hides the grip, so the box can't be moved by mistake."));
        if (ImGui::MenuItem(T("Open in the library"))) act = EBoxAct::OpenInLibrary;
        ImGui::EndPopup();
        return act;
    }

    // Tells the box's buttons apart for the press guard: anything that changes what a click would do.
    // aStage: a schedule chain's stage as it's shown (BoxWin::StageId).
    uint64_t BoxLook(const ScheduleBoxes::Box& aBox, uint64_t aStage, bool aForce, bool aBlocked)
    {
        uint64_t look = static_cast<uint64_t>(aBox.State) | (aBox.Busy ? 8u : 0u) | (aForce ? 16u : 0u) | (aBlocked ? 32u : 0u) |
                        (ScheduleBoxes::CanSkip(aBox) ? 64u : 0u);
        look ^= std::hash<double>{}(aBox.Turn) * 0x9E3779B97F4A7C15ull; // another turn: another click
        look ^= std::hash<int64_t>{}(aBox.Day) * 0xC2B2AE3D27D4EB4Full;
        look ^= std::hash<uint64_t>{}(aStage) * 0x165667B19E3779F9ull; // another stage: another message
        return look;
    }

    // The first place near the middle that no other box is at.
    size_t FreeBoxSlot(uint64_t aId, QuickWindow::Vec aSize, QuickWindow::Vec aScreen, float aStep)
    {
        size_t slot = 0;
        for (; slot < 9; slot++)
        {
            const QuickWindow::Vec at = OnScreenButtons::DefaultPos(slot, aSize, aScreen, aStep);
            const bool taken = std::any_of(s_BoxWins.begin(), s_BoxWins.end(), [&](const auto& kv) {
                return kv.first != aId && std::fabs(kv.second.Win.Pos.X - at.X) < aStep * 0.5f &&
                       std::fabs(kv.second.Win.Pos.Y - at.Y) < aStep * 0.5f;
            });
            if (!taken) break;
        }
        return slot;
    }

    // The title row: the grip, the macro's name and the turn. The grip (aDragged) and the row
    // (TitleHeld) drag the box. aLeft: where the box's contents start. Returns how wide they are.
    float BoxTitleRow(const ScheduleBoxes::Box& aBox, BoxWin& aWin, bool aActive, bool aBlocked, float aLeft, bool& aDragged)
    {
        ButtonWin& w = aWin.Win;
        if (!aBox.Locked)
        {
            GripHandle("##grip", ImGui::GetFrameHeight(), true);
            aDragged = ImGui::IsItemActive();
            if (ImGui::IsItemHovered() && !aDragged) ImGui::SetTooltip("%s", T("Drag to move the box."));
            ImGui::SameLine();
        }
        FitTitle(w, aWin.Item->Name);
        const ImVec2 title = ImGui::GetCursorScreenPos();
        const float  width = BoxWidth(aWin, aBox, title.x - aLeft);
        const float  textY = title.y + std::floor((ImGui::GetFrameHeight() - ImGui::GetTextLineHeight()) * 0.5f);
        ImGui::InvisibleButton("##title", ImVec2(std::max(1.0f, aLeft + width - title.x), ImGui::GetFrameHeight()));
        w.TitleHeld = !aBox.Locked && ImGui::IsItemActive() && (w.Dragging || ImGui::IsMouseDragging(ImGuiMouseButton_Left));
        if (!w.TitleHeld && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByPopup)) BoxTooltip(aBox, aWin, aActive, aBlocked, false);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddText(ImVec2(title.x, textY), ImGui::GetColorU32(ImGuiCol_Text), w.Title.c_str());
        if (!aWin.Count.empty())
            dl->AddText(ImVec2(std::floor(aLeft + width - ImGui::CalcTextSize(aWin.Count.c_str()).x), textY),
                        ImGui::GetColorU32(ImGuiCol_Text), aWin.Count.c_str());
        return width;
    }

    // One box's window: placed, moved and settled unseen like an on-screen button's. Returns what was
    // clicked; nothing is changed or sent while it's drawn (ApplyBoxAct does it after).
    EBoxAct DrawBox(const ScheduleBoxes::Box& aBox, BoxWin& bw, const Here& aHere)
    {
        using ScheduleBoxes::EState;
        ButtonWin&  w = bw.Win;
        const Node& n = *bw.Sends; // a schedule chain's: its current stage
        const double now = ImGui::GetTime();
        const QuickWindow::Vec screen = ScreenSize();
        const float step = Px(30.0f);
        if (w.LastFrame != ImGui::GetFrameCount() - 1) // shown again: settle unseen first
        {
            w.Appearing = OnScreenButtons::kAppearFrames;
            bw.Guard.NotDrawn();
            if (!aBox.Place.Valid) bw.Slot = FreeBoxSlot(aBox.Id, w.Size, screen, step);
        }
        w.LastFrame = ImGui::GetFrameCount();
        const bool hidden = w.Appearing > 0;
        const QuickWindow::Vec size = w.Size.X > 0.0f ? w.Size : QuickWindow::Vec{Px(180.0f), Px(110.0f)};
        const QuickWindow::Vec first = OnScreenButtons::DefaultPos(bw.Slot, size, screen, step);
        if (!w.Dragging) w.Pos = aBox.Place.Valid ? QuickWindow::AtSpot(aBox.Place, size, screen, first) : first;

        const std::string& when = BoxWhen(aBox);
        const bool active  = IsActiveHere(n, aHere);
        const bool blocked = IsBlocked(n);
        const bool due     = aBox.State == EState::Due;
        const bool pulse   = now < bw.PulseUntil;

        char name[48];
        std::snprintf(name, sizeof(name), "###chatmsg_box_%016llx", static_cast<unsigned long long>(aBox.Id));
        ImGui::SetNextWindowPos(ImVec2(w.Pos.X, w.Pos.Y), ImGuiCond_Always);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(std::floor(Px(6.0f)), std::floor(Px(5.0f))));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(Px(4.0f), Px(4.0f)));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(Px(1.0f), Px(1.0f)));
        if (hidden) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,
                            due || pulse ? std::max(2.0f, std::floor(Px(3.0f))) : ImGui::GetStyle().WindowBorderSize);
        ImVec4 border = ImGui::GetStyleColorVec4(ImGuiCol_Border);
        if (due || pulse)
        {
            border = ImGui::ColorConvertU32ToFloat4(kTourColor);
            if (pulse) border.w = 0.6f + 0.4f * static_cast<float>(std::cos(now * 7.0)); // about once a second
        }
        ImGui::PushStyleColor(ImGuiCol_Border, border);
        const bool open = ImGui::Begin(name, nullptr, kButtonWinFlags | (hidden ? ImGuiWindowFlags_NoInputs : 0));
        ImGui::PopStyleColor(); // Begin drew the border: its tooltips and menu keep their own
        ImGui::PopStyleVar();
        EBoxAct act = EBoxAct::None;
        if (open)
        {
            const ImGuiWindow* win = ImGui::GetCurrentWindow();
            const ImGuiStyle& style = ImGui::GetStyle();
            const float left = ImGui::GetCursorScreenPos().x;
            bw.Guard.Drawn(BoxLook(aBox, bw.StageId, !active, blocked), w.Pos, {win->Size.x, win->Size.y}, now);
            if (hidden) bw.Guard.NotDrawn(); // the half second counts from when it can be seen
            const bool counts = bw.Guard.Counts(ImGui::GetIO().MouseClickedTime[ImGuiMouseButton_Left]);

            bool        dragged = false; // by its grip
            const float width   = BoxTitleRow(aBox, bw, active, blocked, left, dragged);

            // A schedule chain's stage, when, and that it isn't set for this map.
            ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width + 1.0f);
            if (aBox.Series) ImGui::TextUnformatted(bw.StageLine.c_str());
            ImGui::TextUnformatted(when.c_str());
            if (!active && aBox.State != EState::Waiting) ImGui::TextColored(kWarnColor, "%s", T("Not set for this map"));
            ImGui::PopTextWrapPos();

            if (aBox.State != EState::Waiting)
            {
                const bool can = ScheduleBoxes::CanSend(aBox) && !blocked;
                if (BoxMainButton(Localization::Lookup(ScheduleBoxes::ButtonWord(aBox, !active)), n, width, due, can) && counts) act = EBoxAct::Send;
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByPopup)) BoxTooltip(aBox, bw, active, blocked, true);
            }

            // Skip at the left and Cancel at the right.
            const float  cancelW = ImGui::CalcTextSize(T("Cancel")).x + style.FramePadding.x * 2.0f;
            const ImVec2 row     = ImGui::GetCursorScreenPos();
            if (ScheduleBoxes::HasSkip(aBox))
            {
                if (ChainStepButton(T("Skip"), ScheduleBoxes::CanSkip(aBox), 1) && counts) act = EBoxAct::Skip;
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByPopup))
                    ImGui::SetTooltip("%s", due                               ? T("Skips this turn: it isn't sent.")
                                            : aBox.State == EState::Waiting ? T("Skips the next turn: it isn't sent.")
                                                                             : T("Skips this day: the box waits for the next one."));
                ImGui::SameLine();
            }
            ImGui::SetCursorScreenPos(ImVec2(std::floor(left + width - cancelW), row.y));
            if (ChainStepButton(T("Cancel"), !aBox.Busy, 2) && counts) act = EBoxAct::Cancel;
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByPopup))
                ImGui::SetTooltip("%s", T("Closes the box and turns its schedule off, for every day.\n"
                                          "Open it again from the library or the quick menu."));

            // The menu, anywhere on the box, for a right-click that also began on it.
            const ImVec2 press = ImGui::GetIO().MouseClickedPos[ImGuiMouseButton_Right];
            if (ImGui::IsMouseReleased(ImGuiMouseButton_Right) && ImGui::IsWindowHovered() &&
                OnScreenButtons::PressStartedIn({press.x, press.y}, {win->Pos.x, win->Pos.y}, {win->Pos.x + win->Size.x, win->Pos.y + win->Size.y}))
                ImGui::OpenPopup("##boxctx");
            if (const EBoxAct menu = DrawBoxContext(aBox, bw); menu != EBoxAct::None) act = menu;
            if (DragButtonWindow(w, dragged || (!aBox.Locked && w.TitleHeld), screen))
                s_Boxes.SetPlace(aBox.Id, QuickWindow::SpotFor(w.Pos, screen));
            else if (!hidden && !aBox.Place.Valid && !w.Dragging) // kept while it's open, so it stays put when another box closes
                s_Boxes.SetFirstPlace(aBox.Id, QuickWindow::SpotFor(w.Pos, screen));
            w.Size = {win->Size.x, win->Size.y};
        }
        ImGui::End();
        if (hidden)
        {
            ImGui::PopStyleVar();
            w.Appearing--;
            act = EBoxAct::None;
        }
        ImGui::PopStyleVar(3);

        // It became ready or due and can be seen now: the pulse, and the sound its macro has now.
        if (!hidden && aBox.Alert)
        {
            bw.PulseUntil = now + ScheduleBoxes::kPulseSec;
            s_Boxes.ClearAlert(aBox.Id);
            const std::string sound = Sound::Resolve(aBox.Series ? bw.Item->SeriesSound : n.Schedule.Sound, s_Sound);
            if (!sound.empty() && s_SoundSpacing.Allow(now)) SoundPlayer::Play(sound, s_Sound.Volume);
        }
        return act;
    }

    // What was clicked, once no box is being drawn. aLook: the box as it was drawn; if its time moved on
    // between the last look at the clock and the click, the click was for what's gone and does nothing.
    void ApplyBoxAct(uint64_t aId, EBoxAct aAct, uint64_t aLook)
    {
        const ScheduleBoxes::Now now = BoxNow();
        if (aAct == EBoxAct::Send || aAct == EBoxAct::Skip) s_Boxes.Tick(now);
        const ScheduleBoxes::Box* b = s_Boxes.Find(aId);
        const auto w = s_BoxWins.find(aId);
        if (!b || w == s_BoxWins.end() || !w->second.Item) return;
        // For a schedule chain, the stage now: a click on another one's button does nothing.
        const uint64_t stage = ScheduleBoxes::StageNow(*b, now);
        if ((aAct == EBoxAct::Send || aAct == EBoxAct::Skip) && BoxLook(*b, stage, false, false) != aLook) return;
        const Node* sends = w->second.Item;
        if (b->Series)
        {
            sends = nullptr;
            for (const auto& c : w->second.Item->Children)
                if (c->Id == stage) sends = c.get();
        }
        switch (aAct)
        {
        case EBoxAct::None: break;
        case EBoxAct::Send:
            if (sends && ScheduleBoxes::CanSend(*b) && !IsBlocked(*sends))
            {
                const ESendFrom from = b->State == ScheduleBoxes::EState::Ready ? ESendFrom::BoxStart : ESendFrom::Box;
                if (SendMacro(*sends, from)) // started or held: PollSender says when it was sent
                {
                    s_BoxSend = {aId, sends->Id};
                    s_Boxes.SendStarted(aId, now);
                }
            }
            break;
        case EBoxAct::GoToStage:     s_Boxes.GoToStage(aId, w->second.GoTo, now); break; // never sends; nothing while it's being sent or held
        case EBoxAct::Skip:          s_Boxes.Skip(aId, now); break;
        case EBoxAct::Cancel:        s_Boxes.Cancel(aId, ScheduleBoxes::EWhy::ByUser, now); break;
        case EBoxAct::HideUntilDue:
            s_Boxes.SetHideUntilDue(aId, true);
            w->second.Revealed = false;
            break;
        case EBoxAct::ShowAlways:    s_Boxes.SetHideUntilDue(aId, false); break;
        case EBoxAct::Lock:          s_Boxes.SetLocked(aId, true); break;
        case EBoxAct::Unlock:        s_Boxes.SetLocked(aId, false); break;
        case EBoxAct::OpenInLibrary: OpenInLibraryInFront(aId); break;
        }
    }

    // Every open box. Not in gameplay, or hidden with the on-screen buttons: nothing is drawn, and
    // their time goes on (StepBoxes).
    void DrawBoxes()
    {
        if (s_Boxes.Empty()) return;
        const bool shown = s_ButtonsAllShown && InGameplay();
        const Here here = WhereAmI();
        uint64_t id   = 0;
        EBoxAct  act  = EBoxAct::None;
        uint64_t look = 0;
        for (const ScheduleBoxes::Box& b : s_Boxes.Boxes())
        {
            BoxWin& w = s_BoxWins[b.Id];
            if (s_BoxItemsGen == s_TreeGen) BoxStage(w, b);
            if (ScheduleBoxes::ShowsNow(b)) w.Revealed = false; // it shows by itself now, and hides again after
            if (!shown || s_BoxItemsGen != s_TreeGen || !w.Item || !w.Sends || (!w.Revealed && !ScheduleBoxes::ShowsNow(b)))
            {
                if (w.Win.Dragging) // hidden mid-drag: it stays where it was let go of
                {
                    w.Win.Dragging = false;
                    s_Boxes.SetPlace(b.Id, QuickWindow::SpotFor(w.Win.Pos, ScreenSize()));
                }
                continue;
            }
            const EBoxAct a = DrawBox(b, w, here);
            if (a == EBoxAct::None) continue;
            id   = b.Id;
            act  = a;
            look = BoxLook(b, w.StageId, false, false);
        }
        if (act != EBoxAct::None) ApplyBoxAct(id, act, look);
    }

    // Selects what was asked for and opens the folders down to it. Run before the library is drawn,
    // never while the tree is.
    void ApplyOpenInLibrary()
    {
        const uint64_t id = s_OpenInLibraryId;
        s_OpenInLibraryId = 0;
        const bool front = s_OpenInLibraryFront;
        s_OpenInLibraryFront = false;
        Node* n = id ? s_Tree.Find(id) : nullptr;
        if (id && !n) return;
        // A library that wasn't open comes up in front by itself; one that was stays behind without this.
        if (front) ImGui::SetWindowFocus(Ui::kMainWindowName);
        if (!n) return;
        s_SelectedId     = id;
        s_TrashSelId     = 0;
        s_ShowMainWindow = true;
        s_SearchBuf[0]   = '\0'; // a search that doesn't match it would drop the selection
        bool expanded = false;
        for (Node* p = n->Parent; p && p->Parent; p = p->Parent)
            if (!p->Expanded) { p->Expanded = true; expanded = true; }
        OpenDownTo(n->Parent); // the section too (KeepHeadings saves its state)
        if (expanded) MarkDirty(); // folders' open state is saved
    }

    // --- Import ----------------------------------------------------------------------------------
    // A source is read into a package, the preview shows what would happen, and only the Import
    // button changes the library. The library as it was before is kept so the import can be undone.

    std::unique_ptr<Exchange::Package> s_ImportPkg;
    Exchange::Options                  s_ImportOpt;
    // "Note where it came from": ticked again for every import (Exchange::SourceNoteLine).
    bool                               s_ImportNoteSource = true;
    std::string                        s_ImportPath;
    std::vector<std::filesystem::path> s_ImportList;
    bool                               s_ImportListStale = true;
    // What step 1 reads (docs/design.md, "Import / export"): macros, "A whole library" (someone's
    // macros.json) or "From Blish HUD" (Chat Shorts' macros.db). The last two go into one new
    // top-level folder (the package's only top-level node), named s_LibraryName. Pack: opened by
    // Get this pack in the Get packs window, with nothing to choose but what's ticked.
    enum class EImportMode : uint8_t { Macros, Library, Blish, Pack };
    EImportMode                        s_ImportMode = EImportMode::Macros;
    std::string                        s_LibraryName;

    // The new folder's name when the user empties the name box.
    const char* WrapFallback()
    {
        return s_ImportMode == EImportMode::Blish ? Exchange::ChatShortsFolderName() : Exchange::LibraryFolderFallback();
    }

    std::optional<nlohmann::json> s_UndoImport; // the library before the last import
    std::string                   s_UndoText;
    bool                          s_UndoIsRestore = false; // from a backup (Restore tab), not an import

    void LoadImport(Exchange::Package aPkg, bool aPasted = false)
    {
        s_ImportOpt.PerItem.clear(); // keyed by the old package's nodes
        s_ImportOpt.Unselected.clear();
        s_ImportOpt.KeepHotkeys = false; // every import starts with hotkeys off, even after one that kept them
        s_ImportNoteSource = true;       // and with where it came from noted
        if (!aPkg.Ok())
        {
            if (aPkg.Source.empty()) ShowError(T("Opened it in the Import window"), std::string(T("It can't be imported.")) + " " + aPkg.Error);
            else ShowError(Fmt(T("Opened \"%s\" in the Import window"), aPkg.Source.c_str()),
                           Fmt(T("\"%s\" can't be imported."), aPkg.Source.c_str()) + " " + aPkg.Error);
            s_ImportPkg.reset();
            return;
        }
        if (s_ImportMode == EImportMode::Library)
        {
            s_LibraryName = aPasted ? std::string(Exchange::LibraryFolderFallback()) : Exchange::LibraryFolderName(aPkg.Source);
            Exchange::WrapInFolder(aPkg, s_LibraryName);
        }
        else if (s_ImportMode == EImportMode::Blish)
        {
            s_LibraryName = Exchange::ChatShortsFolderName();
            Exchange::WrapInFolder(aPkg, s_LibraryName);
        }
        s_ImportPkg = std::make_unique<Exchange::Package>(std::move(aPkg));
    }

    // Switches what step 1 reads. Each starts with its own defaults: hotkeys are off (see
    // LoadImport), and where everything goes into a new folder, a taken folder name is renamed,
    // never merged.
    void SetImportMode(EImportMode aMode)
    {
        if (aMode == s_ImportMode) return;
        s_ImportMode = aMode;
        s_ImportPkg.reset();
        s_ImportOpt = Exchange::Options{};
        if (aMode != EImportMode::Macros)
        {
            s_ImportOpt.FolderConflict = Exchange::EChoice::Rename;
        }
        s_ImportListStale = true;
    }

    // The new folder a library or Blish HUD's macros go into (the package's only top-level node).
    // A library with chains, scheduled macros or schedule chains also gets a folder of the same name in
    // that section (Exchange::WrapInFolder): that one, or nullptr.
    Node* LibrarySectionFolder(ESection aSection)
    {
        if ((s_ImportMode != EImportMode::Library && s_ImportMode != EImportMode::Blish) || !s_ImportPkg) return nullptr;
        auto& top = s_ImportPkg->Items.Top(aSection).Children;
        return top.size() == 1 && top[0]->IsPlainFolder() ? top[0].get() : nullptr;
    }

    Node* LibraryFolder()
    {
        if ((s_ImportMode != EImportMode::Library && s_ImportMode != EImportMode::Blish) || !s_ImportPkg) return nullptr;
        auto& top = s_ImportPkg->Items.Root().Children;
        if (top.empty()) // a library with only chains, scheduled macros or schedule chains
        {
            for (const ESection section : {ESection::Chains, ESection::Scheduled, ESection::ScheduleChains})
                if (Node* folder = LibrarySectionFolder(section)) return folder;
            return nullptr;
        }
        return top.size() == 1 && top[0]->IsFolder() ? top[0].get() : nullptr;
    }

    void RefreshImportList()
    {
        s_ImportList.clear();
        s_ImportListStale = false;
        const std::filesystem::path dir = Storage::ImportsDir();
        if (dir.empty()) return;
        std::error_code ec;
        for (std::filesystem::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
        {
            std::error_code ec2;
            std::string ext = PathText::Utf8(it->path().extension());
            for (char& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            const bool dir = it->is_directory(ec2);
            bool fits = false;
            switch (s_ImportMode)
            {
            case EImportMode::Macros:  fits = dir || ext == ".json" || ext == ".txt"; break;
            case EImportMode::Library: fits = !dir && Exchange::IsLibraryFileName(it->path()); break;
            case EImportMode::Blish:   fits = !dir && ChatShorts::IsDbFileName(it->path()); break;
            case EImportMode::Pack:    break; // it has no list of files
            }
            if (fits) s_ImportList.push_back(it->path());
            if (s_ImportList.size() >= 200) break;
        }
        std::sort(s_ImportList.begin(), s_ImportList.end());
    }

    void FolderTargets(const Node& aFolder, std::vector<const Node*>& aOut)
    {
        for (const auto& c : aFolder.Children)
            if (c->IsFolder())
            {
                aOut.push_back(c.get());
                FolderTargets(*c, aOut);
            }
    }

    std::string FolderPath(const Node& aFolder)
    {
        return aFolder.Parent ? PathOf(aFolder) + " > " + aFolder.Name : FolderName(aFolder);
    }

    // One row of the Move to... list: can aNode go into aFolder (at its end)?
    MoveToRow MoveToRowFor(const Node& aNode, const Node& aFolder, int aLevel, std::string aLabel)
    {
        MoveToRow row;
        row.Id    = &aFolder == &s_Tree.Root() ? 0 : aFolder.Id; // the other sections' nodes keep their ids
        row.Level = aLevel;
        row.Label = std::move(aLabel);
        if (aFolder.IsChain()) row.Label += "  " + std::string(T("(chain)"));
        if (aFolder.IsSeries()) row.Label += "  " + std::string(T("(schedule chain)"));
        row.Colour = &aFolder == &s_Tree.Chains() ? kChainsColor
                   : &aFolder == &s_Tree.Scheduled() || &aFolder == &s_Tree.ScheduleChains() ? kScheduledColor
                   : aFolder.Parent ? FolderColourVec(aFolder) : ImGui::GetStyleColorVec4(ImGuiCol_Text);
        if (s_MoveToMode == EMoveTo::CopyToChain)
        {
            // A copy can go into any chain, its own too (it gets " (2)").
            row.Ok  = aFolder.IsChain();
            row.Why = row.Ok ? std::string() : std::string(T("Pick a chain: a copy goes at the end of it."));
        }
        else if (s_MoveToMode == EMoveTo::CopyToSeries)
        {
            const bool full = aFolder.IsSeries() && SeriesFull(aFolder);
            row.Ok  = aFolder.IsSeries() && !full;
            row.Why = row.Ok ? std::string() : full ? SeriesFullText() : std::string(T("Pick a schedule chain: a copy goes at the end of it."));
        }
        else if (s_MoveToMode == EMoveTo::CopyToScheduled) row.Ok = true; // the list is Scheduled's; a taken name gets " (2)"
        else if (aNode.Parent == &aFolder)
            row.Why = aFolder.IsChain() ? T("It's in this chain now.") : aFolder.IsSeries() ? T("It's in this schedule chain now.")
                    : aFolder.Parent ? T("It's in this folder now.")
                    : &aFolder == &s_Tree.ScheduleChains() ? T("It's at the top of Schedule Chains now.")
                    : &aFolder == &s_Tree.Scheduled() ? T("It's at the top of Scheduled now.") : T("It's at the top level now.");
        else
        {
            const Result can = s_Tree.CanMove(aNode, aFolder, EDrop::Into);
            row.Ok  = can.Ok;
            row.Why = can.Error;
        }
        return row;
    }

    void FillMoveTo(const Node& aNode, const Node& aFolder, int aLevel, const std::string& aFolded, std::vector<MoveToRow>& aOut)
    {
        for (const auto& c : aFolder.Children)
        {
            if (!c->IsFolder()) continue;
            if (aFolded.empty()) aOut.push_back(MoveToRowFor(aNode, *c, aLevel, c->Name));
            else if (Search::Fold(c->Name).find(aFolded) != std::string::npos)
                aOut.push_back(MoveToRowFor(aNode, *c, 0, FolderPath(*c))); // searching: a flat list of paths
            FillMoveTo(aNode, *c, aLevel + 1, aFolded, aOut);
        }
    }

    const std::vector<MoveToRow>& MoveToRows(const Node& aNode)
    {
        MoveToCache& c = s_MoveToCache;
        const double now = ImGui::GetTime();
        if (c.Valid && c.Gen == s_TreeGen && c.Id == aNode.Id && c.Mode == s_MoveToMode && c.Query == s_MoveToQuery &&
            now >= c.At && now - c.At < kCacheRefreshSec)
            return c.Rows;
        c.Valid = true;
        c.Gen   = s_TreeGen;
        c.Id    = aNode.Id;
        c.Mode  = s_MoveToMode;
        c.Query = s_MoveToQuery;
        c.At    = now;
        c.Rows.clear();
        const std::string folded = Search::Fold(Search::Trim(s_MoveToQuery));
        // The library's folders: for a library item, and for a chain's or a scheduled macro on Move
        // to... (it may leave). The Chains tree: for anything from it, and for Move / Copy to chain.
        // The Scheduled and Schedule Chains trees: the same.
        const ESection from = SectionOf(aNode);
        const bool move      = s_MoveToMode == EMoveTo::Move;
        const bool library   = move && (from == ESection::Library || aNode.IsMacro());
        const bool chains    = move ? from == ESection::Chains : s_MoveToMode == EMoveTo::ToChain || s_MoveToMode == EMoveTo::CopyToChain;
        const bool scheduled = move ? from == ESection::Scheduled : s_MoveToMode == EMoveTo::ToScheduled || s_MoveToMode == EMoveTo::CopyToScheduled;
        const bool series    = move ? from == ESection::ScheduleChains : s_MoveToMode == EMoveTo::ToSeries || s_MoveToMode == EMoveTo::CopyToSeries;
        if (library)
        {
            c.Rows.push_back(MoveToRowFor(aNode, s_Tree.Root(), 0, T("Top level"))); // always there
            FillMoveTo(aNode, s_Tree.Root(), 1, folded, c.Rows);
        }
        if (chains)
        {
            c.Rows.push_back(MoveToRowFor(aNode, s_Tree.Chains(), 0, T("Chains")));
            FillMoveTo(aNode, s_Tree.Chains(), 1, folded, c.Rows);
        }
        if (scheduled)
        {
            c.Rows.push_back(MoveToRowFor(aNode, s_Tree.Scheduled(), 0, T("Scheduled")));
            FillMoveTo(aNode, s_Tree.Scheduled(), 1, folded, c.Rows);
        }
        if (series)
        {
            c.Rows.push_back(MoveToRowFor(aNode, s_Tree.ScheduleChains(), 0, T("Schedule Chains")));
            FillMoveTo(aNode, s_Tree.ScheduleChains(), 1, folded, c.Rows);
        }
        return c.Rows;
    }

    // What the window says between the list and the buttons, for a macro going to aDest (null: nothing
    // picked yet). It depends on the tree aDest is in, never on the folder.
    struct MoveToNote
    {
        std::string Text;
        bool        Warn;
    };

    // Whether the window copies the macro, and leaves it where it is.
    bool MoveToCopies()
    {
        return s_MoveToMode == EMoveTo::CopyToChain || s_MoveToMode == EMoveTo::CopyToScheduled || s_MoveToMode == EMoveTo::CopyToSeries;
    }

    std::vector<MoveToNote> MoveToNotes(const Node& aNode, const Node* aDest)
    {
        std::vector<MoveToNote> out;
        const bool toChain     = s_MoveToMode == EMoveTo::ToChain || s_MoveToMode == EMoveTo::CopyToChain;
        const bool toScheduled = s_MoveToMode == EMoveTo::ToScheduled || s_MoveToMode == EMoveTo::CopyToScheduled;
        const bool copies      = MoveToCopies();
        // Into another section: what the macro loses, said before the button that does it (the
        // confirmation).
        if (!copies && aDest && LosesOnMove(aNode, *aDest))
            for (std::string& line : MoveLossLines(aNode, *aDest)) out.push_back({std::move(line), true});
        if (InScheduled(aNode) && copies && toChain)
            out.push_back({T("The copy has no schedule: a chain's macros have none."), true});
        if (s_MoveToMode == EMoveTo::CopyToSeries && InScheduled(aNode) && aNode.Schedule.Kind == Schedule::EKind::Every)
            out.push_back({T("The copy takes its minutes and count from the schedule. Change them in its Stage section."), false});
        else if (s_MoveToMode == EMoveTo::ToSeries || (s_MoveToMode == EMoveTo::CopyToSeries && !InScheduleChains(aNode)))
            out.push_back({T("Change when it comes in its Stage section."), false});
        if (!InScheduled(aNode) && toScheduled)
            out.push_back({T("It starts as every 15 minutes. Change its times in its Schedule section."), false});
        // A copy leaves the macro as it is, but the copy sends more than it does: say so.
        if (copies && toChain && aDest && MessageOf(aNode).RandomLine)
            out.push_back({T("The copy doesn't send one line at random: in a chain, all its lines are sent."), true});
        return out;
    }

    // "Move to...": a list of the folders; the picked one gets the item at its end (sorted A-Z, it
    // then goes to its place: the text at the top says which). The move is an
    // EAction::Move (Flag: from this window) applied right after this window's End: the library
    // window, whose ApplyPending runs the queue, may be closed meanwhile, and the tree isn't being
    // drawn here.
    void DrawMoveToWindow()
    {
        if (!s_ShowMoveTo) return;
        const Node* node = s_Tree.Find(s_MoveToId);
        if (!node) // deleted or in the trash bin meanwhile
        {
            s_ShowMoveTo = false;
            s_MoveToCache = {};
            return;
        }
        // Never lower than what it has to show, so Move and Cancel are always in view.
        UiFont::BeforeBegin(s_MoveToFit, ImVec2(420.0f, 460.0f), ImVec2(300.0f, std::max(260.0f, s_MoveToLeastH)));
        // The item's name is in the text below, not the title: ImGui would cut a title at a "##".
        const bool copies = MoveToCopies();
        const char* title = s_MoveToMode == EMoveTo::ToChain         ? T("Move to chain...###chatmsg_moveto")
                          : s_MoveToMode == EMoveTo::CopyToChain     ? T("Copy to chain...###chatmsg_moveto")
                          : s_MoveToMode == EMoveTo::ToScheduled     ? T("Move to Scheduled...###chatmsg_moveto")
                          : s_MoveToMode == EMoveTo::CopyToScheduled ? T("Copy to Scheduled...###chatmsg_moveto")
                          : s_MoveToMode == EMoveTo::ToSeries        ? T("Move to schedule chain...###chatmsg_moveto")
                          : s_MoveToMode == EMoveTo::CopyToSeries    ? T("Copy to schedule chain...###chatmsg_moveto")
                                                                   : T("Move to...###chatmsg_moveto");
        const bool shown = ImGui::Begin(title, &s_ShowMoveTo, ImGuiWindowFlags_NoCollapse);
        UiFont::AfterBegin(s_MoveToFit);
        if (!shown)
        {
            ImGui::End();
            return;
        }
        ImGui::PushTextWrapPos(0.0f);
        const bool sorted = !s_ManualSort; // KeepLibrarySorted puts it in its place right after the move
        const char* intro = s_MoveToMode == EMoveTo::ToChain     ? T("Pick the chain the macro \"%s\" goes into. It's added at the end of the chain.")
                          : s_MoveToMode == EMoveTo::CopyToChain ? T("Pick the chain a copy of the macro \"%s\" goes into. It's added at the end of the chain; the macro stays where it is.")
                          : s_MoveToMode == EMoveTo::ToScheduled ? T("Pick where the macro \"%s\" goes: the top of Scheduled, or a folder there.")
                          : s_MoveToMode == EMoveTo::CopyToScheduled ? T("Pick where a copy of the macro \"%s\" goes: the top of Scheduled, or a folder there. The macro stays where it is.")
                          : s_MoveToMode == EMoveTo::ToSeries ? T("Pick the schedule chain the macro \"%s\" goes into. It becomes its last stage.")
                          : s_MoveToMode == EMoveTo::CopyToSeries ? T("Pick the schedule chain a copy of the macro \"%s\" goes into. It becomes its last stage; the macro stays where it is.")
                          : node->IsSeries() ? (sorted ? T("Pick where the schedule chain \"%s\" goes. It's put in its A-Z place in that folder, with its stages.")
                                                       : T("Pick where the schedule chain \"%s\" goes. It's added at the end of that folder, with its stages."))
                          : SectionOf(*node) == ESection::ScheduleChains && node->IsMacro() // its list has schedule chains too
                              ? T("Pick where the stage \"%s\" goes: another schedule chain, where it becomes the last stage, or a folder of the library.")
                          : sorted && node->IsChain()  ? T("Pick where the chain \"%s\" goes. It's put in its A-Z place in that folder, with its macros.")
                          : sorted && node->IsFolder() ? T("Pick where the folder \"%s\" goes. It's put in its A-Z place in that folder, with everything in it.")
                          : sorted && SectionOf(*node) == ESection::Chains // its list has chains too, and those are never sorted
                              ? T("Pick where the macro \"%s\" goes. In a folder it's put in its A-Z place; in a chain it's added at the end.")
                          : sorted                               ? T("Pick where the macro \"%s\" goes. It's put in its A-Z place in that folder.")
                          : node->IsChain()                      ? T("Pick where the chain \"%s\" goes. It's added at the end of that folder, with its macros.")
                          : node->IsFolder() ? T("Pick where the folder \"%s\" goes. It's added at the end of that folder, with everything in it.")
                                             : T("Pick where the macro \"%s\" goes. It's added at the end of that folder.");
        ImGui::TextUnformatted(Fmt(intro, node->Name.c_str()).c_str());
        ImGui::SetNextItemWidth(-1.0f);
        InputString("##moveto_search", T("Search the folders"), s_MoveToQuery);

        const std::vector<MoveToRow>& rows = MoveToRows(*node);
        bool pickedOk = false;
        bool moveNow  = false;
        bool doMove   = false;
        const ImGuiStyle& st = ImGui::GetStyle();
        // The notes under the list keep their place from the start, also while nothing is picked: if the
        // list shrank at the first click, the second one of a double-click could land on something else.
        // The most there can be is for the tree the item isn't in yet.
        const Node& elsewhere = s_MoveToMode == EMoveTo::Move                                                    ? s_Tree.Root()
                              : s_MoveToMode == EMoveTo::ToChain || s_MoveToMode == EMoveTo::CopyToChain ? s_Tree.Chains()
                              : s_MoveToMode == EMoveTo::ToSeries || s_MoveToMode == EMoveTo::CopyToSeries ? s_Tree.ScheduleChains()
                                                                                                         : s_Tree.Scheduled();
        const ImVec2 room = ImGui::GetContentRegionAvail();
        float notesH = 0.0f;
        for (const MoveToNote& n : MoveToNotes(*node, &elsewhere))
            notesH += ImGui::CalcTextSize(n.Text.c_str(), nullptr, false, room.x).y + st.ItemSpacing.y;
        // The list keeps four rows at least; the window is made high enough for that (from the next frame).
        const float leastH = ImGui::GetTextLineHeightWithSpacing() * 4.0f + st.WindowPadding.y * 2.0f;
        const float underH = st.ItemSpacing.y + notesH + ImGui::GetFrameHeight();
        const float listH  = std::max(leastH, std::floor(room.y - underH));
        s_MoveToLeastH = (std::ceil(ImGui::GetCursorPosY() + leastH + underH + st.WindowPadding.y) + 1.0f) / UiFont::Px(1.0f); // ImGui rounds sizes down
        ImGui::BeginChild("##moveto_list", ImVec2(0.0f, listH), true, ImGuiWindowFlags_HorizontalScrollbar);
        ImGui::PushTextWrapPos(-1.0f); // one line per row: the clipper needs rows of one height
        if (rows.size() == 1 && !Search::Trim(s_MoveToQuery).empty())
            ImGui::TextDisabled("%s", T("No folder has that in its name."));
        ImGuiListClipper clip;
        clip.Begin(static_cast<int>(rows.size()));
        while (clip.Step())
            for (int i = clip.DisplayStart; i < clip.DisplayEnd; ++i)
            {
                const MoveToRow& r = rows[static_cast<size_t>(i)];
                const bool picked = s_MoveToPicked && s_MoveToPick == r.Id;
                ImGui::PushID(i);
                const float indent = Px(16.0f) * static_cast<float>(r.Level > 0 ? r.Level - 1 : 0);
                if (indent > 0.0f) ImGui::Indent(indent);
                ImGuiSelectableFlags flags = ImGuiSelectableFlags_AllowDoubleClick;
                if (!r.Ok) flags |= ImGuiSelectableFlags_Disabled;
                // The name is drawn as text, so a "##" in it shows as typed.
                const ImVec2 at = ImGui::GetCursorPos();
                if (ImGui::Selectable("##row", picked, flags))
                {
                    s_MoveToPick   = r.Id;
                    s_MoveToPicked = true;
                    if (ImGui::IsMouseDoubleClicked(0)) moveNow = true;
                }
                if (!r.Ok && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled) && !r.Why.empty())
                    ImGui::SetTooltip("%s", r.Why.c_str());
                ImGui::SetCursorPos(at);
                ImVec4 colour = r.Colour;
                if (!r.Ok) colour.w *= kDimAlpha; // can't go there: faded, in its own colour
                ImGui::TextColored(colour, "%s", r.Label.c_str());
                if (indent > 0.0f) ImGui::Unindent(indent);
                ImGui::PopID();
            }
        ImGui::PopTextWrapPos();
        ImGui::EndChild();
        for (const MoveToRow& r : rows)
            if (s_MoveToPicked && r.Id == s_MoveToPick) { pickedOk = r.Ok; break; }
        const float notesY = ImGui::GetCursorPosY();
        for (const MoveToNote& n : MoveToNotes(*node, s_MoveToPicked && pickedOk ? NodeOrRoot(s_MoveToPick) : nullptr))
            ImGui::TextColored(n.Warn ? kWarnColor : st.Colors[ImGuiCol_TextDisabled], "%s", n.Text.c_str());
        ImGui::SetCursorPosY(notesY + notesH);

        const bool canMove = s_MoveToPicked && pickedOk;
        if (!canMove) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, st.Alpha * 0.5f);
        if ((ImGui::Button(copies ? T("Copy") : T("Move")) || moveNow) && canMove)
        {
            doMove       = true;
            s_ShowMoveTo = false;
        }
        if (!canMove) ImGui::PopStyleVar();
        if (!canMove && ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", s_MoveToMode == EMoveTo::ToChain || s_MoveToMode == EMoveTo::CopyToChain
                                        ? T("Pick a chain in the list first.")
                                    : s_MoveToMode == EMoveTo::ToSeries || s_MoveToMode == EMoveTo::CopyToSeries
                                        ? T("Pick a schedule chain in the list first.") : T("Pick a folder in the list first."));
        ImGui::SameLine();
        if (ImGui::Button(T("Cancel"))) s_ShowMoveTo = false;
        ImGui::PopTextWrapPos();
        ImGui::End();
        if (!s_ShowMoveTo) s_MoveToCache = {}; // closed: let the list go
        if (doMove)
        {
            // The window said what the move takes away: that's the confirmation.
            if (copies) s_Pending = {s_MoveToMode == EMoveTo::CopyToChain    ? EAction::CopyToChain
                                     : s_MoveToMode == EMoveTo::CopyToSeries ? EAction::CopyToSeries : EAction::CopyToScheduled, s_MoveToId, s_MoveToPick};
            else s_Pending = {EAction::Move, s_MoveToId, s_MoveToPick, EDrop::Into, 0, ENameMode::NewFolder, true, true};
            ApplyPending();
        }
    }

    // aMerge: offer Merge (a folder of the library; chains and Scheduled's folders are never merged).
    bool ChoiceCombo(const char* aLabel, Exchange::EChoice& aChoice, bool aMerge)
    {
        using Exchange::EChoice;
        bool changed = false;
        if (ImGui::BeginCombo(aLabel, Localization::Lookup(Exchange::ChoiceLabel(aChoice))))
        {
            const EChoice folderChoices[] = {EChoice::Merge, EChoice::Rename, EChoice::Skip, EChoice::Replace};
            const EChoice macroChoices[]  = {EChoice::Rename, EChoice::Skip, EChoice::Replace};
            const EChoice* list = aMerge ? folderChoices : macroChoices;
            const size_t count  = aMerge ? 4 : 3;
            for (size_t i = 0; i < count; i++)
                if (ImGui::Selectable(Localization::Lookup(Exchange::ChoiceLabel(list[i])), list[i] == aChoice))
                {
                    aChoice = list[i];
                    changed = true;
                }
            ImGui::EndCombo();
        }
        return changed;
    }

    // One flag after a preview row, with its reason on hover.
    void PlanFlag(const char* aText, const char* aWhy)
    {
        ImGui::SameLine();
        ImGui::TextColored(kWarnColor, "%s", aText);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", aWhy);
    }

    // What to look at before importing a macro: placeholders that were removed, and hotkeys that
    // could fire by accident or clash with the user's own.
    void DrawPlanFlags(const Exchange::PlanItem& aItem)
    {
        using Exchange::EHotkeyRisk;
        if (aItem.UsesRemoved)
            PlanFlag(T("[REMOVED PLACEHOLDER]"), T("It uses {txt} or {json}, which this addon no longer has.\nIt won't be sent until you edit those out."));
        if (aItem.FromNewer)
            PlanFlag(T("[NEWER VERSION]"), T("It has settings from a newer version of the addon. They're kept, but this version can't use them.\n"
                                             "A line for a channel this version doesn't know isn't sent."));
        if (s_ImportOpt.KeepHotkeys && !aItem.HotkeyCleared)
        {
            if (aItem.HotkeyRisk == EHotkeyRisk::NoModifier)
                PlanFlag(T("[KEY WITHOUT CTRL/ALT/SHIFT]"), T("Its hotkey has no Ctrl, Alt or Shift, so it sends the macro whenever you press that key while playing."));
            else if (aItem.HotkeyRisk == EHotkeyRisk::Clash)
                PlanFlag(T("[YOUR HOTKEY]"), T("One of your macros already has this hotkey, and both can be active at once: there, the key would send nothing."));
        }
        if (aItem.HotkeyCleared)
            PlanFlag(T("[COMES WITHOUT ITS HOTKEY]"), T("It replaces one of yours, and its hotkey has no Ctrl, Alt or Shift or is already yours, so it isn't imported."));
        if (aItem.LosesOwnHotkey)
            PlanFlag(T("[YOUR HOTKEY GOES]"), T("The macro it replaces has a hotkey, which is removed. Set one again in the editor if you want it."));
        if (aItem.NoteCut)
            PlanFlag(T("[NOTE SHORTENED]"), T("Its note is full, so with the line saying where it came from, the end of the note is cut.\n"
                                              "Untick Note where it came from to keep the whole note."));
    }

    // A sound of its own, which an import brings along.
    void DrawPlanSound(const Sound::Choice& aSound)
    {
        if (aSound.Use == Sound::EUse::AsGeneral) return;
        const std::shared_ptr<const Sound::List> sounds = SoundList();
        const bool here = aSound.Use == Sound::EUse::Off || aSound.Name == Sound::kDefault || Sound::StateOf(aSound.Name, sounds.get()).Ok();
        ImGui::SameLine();
        if (here) ImGui::TextDisabled("%s", Sound::PreviewText(aSound, sounds.get()).c_str());
        else ImGui::TextColored(kWarnColor, "%s", Sound::PreviewText(aSound, sounds.get()).c_str());
    }

    void DrawPlanItems(const std::vector<Exchange::PlanItem>& aItems)
    {
        using Exchange::EOutcome;
        const ImVec4 newColor{0.55f, 0.90f, 0.55f, 1.0f};
        for (const Exchange::PlanItem& item : aItems)
        {
            const Node& src = *item.Src;
            ImGui::PushID(&src);
            std::string tag;
            ImVec4 color = ImGui::GetStyleColorVec4(ImGuiCol_Text);
            switch (item.Outcome)
            {
            case EOutcome::New:       tag = T("new"); color = newColor; break;
            case EOutcome::Renamed:   tag = Fmt(T("new, as \"%s\""), item.Name.c_str()); color = newColor; break;
            case EOutcome::Merged:    tag = T("goes into the existing folder"); break;
            case EOutcome::Replaced:  tag = T("replaces the existing one"); color = kWarnColor; break;
            case EOutcome::Skipped:   tag = T("skipped"); color = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled); break;
            case EOutcome::TooDeep:   tag = T("left out: folders would be nested more than 6 deep"); color = kErrorColor; break;
            case EOutcome::Flattened: tag = T("folder left out (too deep); its contents move up a level"); color = kWarnColor; break;
            case EOutcome::NotSelected: tag = T("not selected"); color = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled); break;
            }
            // Tick to import. A folder brings everything ticked inside it.
            bool on = Exchange::IsSelected(s_ImportOpt, src);
            if (ImGui::Checkbox("##sel", &on)) Exchange::SetSelected(s_ImportOpt, src, on);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", src.IsFolder() ? T("Import this folder with everything ticked inside it.\nUntick to leave the whole folder out.")
                                                       : T("Import this macro."));
            ImGui::SameLine();
            const bool showChildren = src.IsFolder() && !item.Children.empty();
            ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_SpanAvailWidth;
            if (!showChildren) flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen | (src.IsMacro() ? ImGuiTreeNodeFlags_Bullet : 0);
            ImGui::PushStyleColor(ImGuiCol_Text, src.IsFolder() ? FolderColourVec(src) : ImGui::GetStyleColorVec4(ImGuiCol_Text));
            // A hotkey that comes along is shown as in the library tree, so it can be checked first.
            const bool showKey = s_ImportOpt.KeepHotkeys && src.IsMacro() && !src.Hotkey.Empty();
            const bool open = showKey ? ImGui::TreeNodeEx("##item", flags, "%s  [%s]", src.Name.c_str(), Hotkey::Display(src.Hotkey).c_str())
                                      : ImGui::TreeNodeEx("##item", flags, "%s", src.Name.c_str());
            ImGui::PopStyleColor();
            // What it would send, so a stranger's messages can be read before they're imported.
            if (src.IsMacro() && ImGui::IsItemHovered()) MacroPreviewTooltip(src, false);
            if (Exchange::IsPartlySelected(s_ImportOpt, src))
            {
                ImGui::SameLine();
                ImGui::TextDisabled(T("[some]"));
            }
            if (item.Conflict && item.Outcome != EOutcome::NotSelected)
            {
                ImGui::SameLine();
                ImGui::TextColored(kCountNearColor, T("NAME TAKEN:"));
            }
            ImGui::SameLine();
            ImGui::TextColored(color, "(%s)", tag.c_str());
            if (src.IsMacro() && InScheduled(src)) // its schedule, so it can be checked first
            {
                const std::string when = Schedule::Title(src.Schedule, s_12Hours);
                ImGui::SameLine();
                if (src.Schedule.UsesDays()) ImGui::TextDisabled(T("%s, your local time"), when.c_str());
                else if (src.Schedule.IsSet()) ImGui::TextDisabled("%s", when.c_str());
                else ImGui::TextColored(kWarnColor, T("Schedule: %s"), when.c_str());
                if (src.Schedule.IsSet()) DrawPlanSound(src.Schedule.Sound);
            }
            else if (src.IsSeries()) // when it begins; its stages below have their timers
            {
                using ScheduleChain::EStart;
                const std::string when = ScheduleChain::StartWords(src.Start, s_12Hours);
                ImGui::SameLine();
                if (src.Start.Kind == EStart::At) ImGui::TextDisabled(T("%s, your local time"), when.c_str());
                else if (src.Start.Kind == EStart::None) ImGui::TextDisabled("%s", when.c_str());
                else ImGui::TextColored(kWarnColor, T("Start time: %s"), when.c_str());
                DrawPlanSound(src.SeriesSound);
            }
            else if (SeriesOf(src))
            {
                const std::string timer = ScheduleChain::StageWords(src.Stage);
                ImGui::SameLine();
                if (src.Stage.Set) ImGui::TextDisabled("%s", timer.c_str());
                else ImGui::TextColored(kWarnColor, T("Timer: %s"), timer.c_str());
                if (src.SameMessage)
                {
                    ImGui::SameLine();
                    ImGui::TextDisabled("%s", T("(same message)"));
                }
            }
            DrawPlanFlags(item);
            // A pack always goes into new folders: there's nothing to choose.
            if (item.Conflict && item.Outcome != EOutcome::NotSelected && s_ImportMode != EImportMode::Pack)
            {
                ImGui::SameLine();
                ImGui::SetNextItemWidth(Px(170.0f));
                Exchange::EChoice choice = item.Choice;
                if (ChoiceCombo("##choice", choice, Exchange::CanMerge(src))) s_ImportOpt.PerItem[&src] = choice;
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip(src.IsFolder() ? T("There's already a folder called \"%s\" there.") : T("There's already a macro called \"%s\" there."),
                                      src.Name.c_str());
            }
            if (showChildren && open)
            {
                DrawPlanItems(item.Children);
                ImGui::TreePop();
            }
            ImGui::PopID();
        }
    }

    // Reads a package for the current mode: a file or folder from the list or the path box.
    Exchange::Package ReadImport(const std::filesystem::path& aPath)
    {
        switch (s_ImportMode)
        {
        case EImportMode::Library: return Exchange::FromLibraryFile(aPath);
        case EImportMode::Blish:   return Exchange::FromChatShorts(aPath);
        case EImportMode::Macros:
        case EImportMode::Pack:    break;
        }
        return Exchange::FromPath(aPath);
    }

    // "Load from Blish HUD": Chat Shorts' macros.db where Blish HUD keeps it (a click, so the
    // file is read on the render thread like every other import source).
    void LoadFromBlishHud()
    {
        const std::filesystem::path file = ChatShorts::DefaultFile(Storage::DocumentsDir());
        std::error_code ec;
        if (file.empty() || !std::filesystem::is_regular_file(file, ec))
        {
            ShowError(T("Clicked Load from Blish HUD in the Import window"),
                      Fmt(T("There's no Chat Shorts file at \"%s\". If Blish HUD keeps its settings somewhere else, copy "
                            "chat_shorts\\macros.db from there into the imports folder, or type its full path below."),
                          PathText::Utf8(file).c_str()));
            return;
        }
        LoadImport(Exchange::FromChatShorts(file));
    }

    void DrawImportSource()
    {
        ImGui::TextUnformatted(T("1. Choose what to import"));
        // Importing a whole library is an advanced option: while they're off, it isn't offered.
        if (!s_AdvancedOn && s_ImportMode == EImportMode::Library) SetImportMode(EImportMode::Macros);
        if (ImGui::RadioButton(T("Macros"), s_ImportMode == EImportMode::Macros)) SetImportMode(EImportMode::Macros);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(T("A .json export, a .txt file (one macro), or a folder of .txt files."));
        ImGui::SameLine();
        if (ImGui::RadioButton(T("From Blish HUD"), s_ImportMode == EImportMode::Blish)) SetImportMode(EImportMode::Blish);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip(T("The macros you made in Blish HUD's Chat Shorts module.\n"
                              "They go into a new folder of their own, so they never mix with your folders."));
        if (s_AdvancedOn)
        {
            ImGui::SameLine();
            if (ImGui::RadioButton(T("A whole library"), s_ImportMode == EImportMode::Library)) SetImportMode(EImportMode::Library);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip(T("Someone else's macros.json (or macros.json.bak), as they sent it to you.\n"
                                  "It goes into a new folder of its own, so it never mixes with your folders."));
        }
        switch (s_ImportMode)
        {
        case EImportMode::Library:
            ImGui::TextDisabled(T("Someone's macros.json or macros.json.bak. Rename it (e.g. Alex.json) so it's easy to tell apart. "
                                "It goes into a new folder at the top level. Their trash bin and text file links aren't taken."));
            break;
        case EImportMode::Blish:
            ImGui::TextDisabled(T("Chat Shorts keeps your macros in macros.db, in Blish HUD's chat_shorts folder. Close Blish HUD "
                                "first, so it has saved everything. They go into a new folder at the top level, A to Z; voice "
                                "commands and text file links aren't taken."));
            if (ImGui::Button(T("Load from Blish HUD"))) LoadFromBlishHud();
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", T("Reads Documents\\Guild Wars 2\\addons\\blishhud\\chat_shorts\\macros.db.\n"
                                          "Nothing changes until you click Import selected."));
            ImGui::TextDisabled(T("Or pick a copy of macros.db in the imports folder:"));
            break;
        case EImportMode::Macros:
            ImGui::TextDisabled(T("A .json export, a .txt file (one macro), or a folder of .txt files."));
            break;
        case EImportMode::Pack: // drawn by DrawPackSource instead
            break;
        }
        if (s_ImportListStale) RefreshImportList();

        ImGui::BeginChild("##imports", ImVec2(0.0f, ImGui::GetTextLineHeightWithSpacing() * 5.0f), true,
                          ImGuiWindowFlags_HorizontalScrollbar);
        ImGui::PushTextWrapPos(0.0f);
        if (s_ImportList.empty())
            ImGui::TextDisabled(T("Put files in <GW2>\\addons\\GW2_Chat_Messages\\imports\\ to see them here."));
        for (const std::filesystem::path& p : s_ImportList)
        {
            std::error_code ec;
            const bool dir = std::filesystem::is_directory(p, ec);
            const std::string label = PathText::Utf8(p.filename()) + (dir ? "\\" : "");
            if (ImGui::Selectable(LabelText::Label(label).c_str())) LoadImport(ReadImport(p)); // SEC-052
        }
        ImGui::PopTextWrapPos();
        ImGui::EndChild();
        UiFont::Row row;
        if (ImGui::SmallButton(T("Open imports folder"))) OpenFolderOrError(Storage::ImportsDir(), T("Open imports folder"));
        row.Next(UiFont::ButtonWidth(T("Refresh")));
        if (ImGui::SmallButton(T("Refresh"))) s_ImportListStale = true;
        // A database isn't text: nothing to paste in Blish HUD mode.
        if (s_ImportMode != EImportMode::Blish)
        {
            row.Next(UiFont::ButtonWidth(T("Paste from clipboard")));
            const bool paste = ImGui::SmallButton(T("Paste from clipboard"));
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", T("A share code, an export someone copied for you, or lines of text (one macro)."));
            if (paste)
            {
                const char* text = ImGui::GetClipboardText();
                if (!text || !*text) ShowError(T("Clicked Paste from clipboard in the Import window"), T("The clipboard has no text."));
                else
                {
                    // A share code is never a whole library: it's read under Macros, wherever it was pasted.
                    if (ShareCode::IsCode(text)) SetImportMode(EImportMode::Macros);
                    Exchange::Package pkg = s_ImportMode == EImportMode::Library ? Exchange::FromJsonText(text)
                                                                                 : Exchange::FromText(T("Pasted macro"), text);
                    if (pkg.Kind != Exchange::ESource::ShareCode)
                    {
                        pkg.Source = T("Pasted text");
                        // A pasted library is still someone's library; anything else came from the clipboard.
                        pkg.Kind = s_ImportMode == EImportMode::Library ? Exchange::ESource::Library : Exchange::ESource::Clipboard;
                    }
                    LoadImport(std::move(pkg), true);
                }
            }
        }

        const char* pathHint = T("Or a full path to a file or folder");
        if (s_ImportMode == EImportMode::Library) pathHint = T("Or a full path to the file");
        else if (s_ImportMode == EImportMode::Blish) pathHint = T("Or a full path to macros.db or its chat_shorts folder");
        ImGui::SetNextItemWidth(-(UiFont::ButtonWidth(T("Load")) + ImGui::GetStyle().ItemSpacing.x));
        const bool enter = InputString("##path", pathHint, s_ImportPath, ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::SameLine();
        if ((ImGui::Button(T("Load")) || enter) && !s_ImportPath.empty())
        {
            std::string path = s_ImportPath;
            if (path.size() >= 2 && path.front() == '"' && path.back() == '"') path = path.substr(1, path.size() - 2); // "Copy as path"
            const std::filesystem::path p = PathText::FromUtf8(path);
            LoadImport(ReadImport(p));
        }
    }

    void CloseImport()
    {
        s_ShowImport = false;
        s_ImportPkg.reset();
        s_ImportOpt.PerItem.clear();
        s_ImportOpt.Unselected.clear();
        SetImportMode(EImportMode::Macros); // the window opens on "Macros" next time
        s_ImportListStale = true;
    }

    // --- The Export window -------------------------------------------------------------------------
    // Tick folders and macros, then save them in one .json file or copy them to the clipboard.
    // Ticking never changes the library (the ticks are ids, kept apart from the tree).

    void DrawExportItems(const Node& aFolder)
    {
        for (const auto& child : aFolder.Children)
        {
            const Node& n = *child;
            ImGui::PushID(static_cast<int>(n.Id ^ (n.Id >> 32)));
            ImGui::PushID(static_cast<int>(n.Id & 0xFFFFFFFF));
            bool on = Exchange::IsPicked(s_ExportPick, n);
            if (ImGui::Checkbox("##pick", &on)) Exchange::SetPicked(s_ExportPick, n, on);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", n.IsChain() ? T("Export this chain with the macros ticked in it.")
                                      : n.IsSeries() ? T("Export this schedule chain with the stages ticked in it.")
                                      : n.IsFolder() ? T("Export this folder with everything ticked inside it.")
                                                     : T("Export this macro."));
            ImGui::SameLine();
            const bool hasChildren = n.IsFolder() && !n.Children.empty();
            ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanAvailWidth;
            if (hasChildren) flags |= ImGuiTreeNodeFlags_DefaultOpen;
            else flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen | (n.IsMacro() ? ImGuiTreeNodeFlags_Bullet : 0);
            ImGui::PushStyleColor(ImGuiCol_Text, n.IsFolder() ? FolderColourVec(n) : ChannelColorVec(FirstChannel(n)));
            const bool open = ImGui::TreeNodeEx("##item", flags, "%s", n.Name.c_str());
            ImGui::PopStyleColor();
            if (Exchange::IsPartlyPicked(s_ExportPick, n))
            {
                ImGui::SameLine();
                ImGui::TextDisabled(T("[some]"));
            }
            if (hasChildren && open)
            {
                DrawExportItems(n);
                ImGui::TreePop();
            }
            ImGui::PopID();
            ImGui::PopID();
        }
    }

    // Saves the ticked items to <addon>\exports\ (never overwriting a file) or copies them.
    void ExportPicked(bool aClipboard)
    {
        const char* action = aClipboard ? T("Clicked Copy to the clipboard in the Export window")
                                        : T("Clicked Save as a .json file in the Export window");
        std::string text;
        try
        {
            text = Exchange::ExportPickedText(s_Tree, s_ExportPick);
        }
        catch (const std::exception& e) // an exception must never leave the render callback
        {
            LogF(LOGL_WARNING, "Could not make the export: %s", e.what());
            ShowError(action, T("The export couldn't be written. Check the Nexus log."));
            return;
        }
        if (aClipboard)
        {
            ImGui::SetClipboardText(text.c_str());
            s_ExportDone = WithTrashNote(T("Copied to the clipboard. Paste it into the Import window to import it."));
            SetInfo(s_ExportDone);
            return;
        }
        const std::filesystem::path dir = Storage::ExportsDir();
        if (dir.empty())
        {
            ShowError(action, T("The exports folder isn't available."));
            return;
        }
        const std::string name = Tree::CleanName(s_ExportName).empty() ? std::string("Chat Messages selection") : s_ExportName;
        const std::filesystem::path file = Storage::FreeFile(dir, Exchange::FileNameFor(name, ".json"));
        if (!Storage::WriteText(file, text))
        {
            ShowError(action, T("The export couldn't be written. Check the Nexus log."));
            return;
        }
        s_ExportDone = WithTrashNote(Fmt(T("Exported to %s."), ("<GW2>\\addons\\GW2_Chat_Messages\\exports\\" + PathText::Utf8(file.filename())).c_str()));
        SetInfo(s_ExportDone, true);
    }

    void DrawExportWindow()
    {
        if (!s_ShowExport) return;
        UiFont::BeforeBegin(s_ExportFit, ImVec2(520.0f, 560.0f), ImVec2(380.0f, 320.0f));
        const bool shown = ImGui::Begin(T("Export macros###chatmsg_export"), &s_ShowExport,
                                        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_HorizontalScrollbar);
        UiFont::AfterBegin(s_ExportFit);
        if (!shown)
        {
            ImGui::End();
            return;
        }
        ImGui::PushTextWrapPos(0.0f); // long text wraps at the window's edge (popped before End)

        ImGui::TextDisabled(T("Tick what to export. A folder's tick brings everything ticked inside it."));
        UiFont::Row selRow;
        if (ImGui::SmallButton(T("Select all"))) Exchange::PickAll(s_ExportPick, s_Tree, true);
        selRow.Next(UiFont::ButtonWidth(T("Deselect all")));
        if (ImGui::SmallButton(T("Deselect all"))) Exchange::PickAll(s_ExportPick, s_Tree, false);
        size_t folders = 0, macros = 0;
        Exchange::CountPicked(s_ExportPick, s_Tree, folders, macros);
        ImGui::Text(T("%zu folder(s) and %zu macro(s) ticked."), folders, macros);
        const std::string note = TrashNotExportedText();
        if (!note.empty()) ImGui::TextColored(kWarnColor, "%s", note.c_str());

        const ImGuiStyle& st = ImGui::GetStyle();
        const float footer = ImGui::GetFrameHeightWithSpacing() * 2.0f + st.ItemSpacing.y +
                             (s_ExportDone.empty() ? 0.0f : ImGui::GetTextLineHeightWithSpacing() * 2.0f);
        // Never less than a few rows, as the import preview (J12): the window scrolls instead.
        const float listH = std::max(ImGui::GetContentRegionAvail().y - footer, ImGui::GetFrameHeightWithSpacing() * 8.0f);
        ImGui::BeginChild("##exportpick", ImVec2(0.0f, listH), true, ImGuiWindowFlags_HorizontalScrollbar);
        if (LibraryEmpty()) ImGui::TextDisabled("%s", T("There's nothing to export yet."));
        DrawExportItems(s_Tree.Root());
        if (!s_Tree.Chains().Children.empty())
        {
            ImGui::TextColored(kChainsColor, "%s", T("Chains"));
            DrawExportItems(s_Tree.Chains());
        }
        if (!s_Tree.Scheduled().Children.empty())
        {
            ImGui::TextColored(kScheduledColor, "%s", T("Scheduled"));
            DrawExportItems(s_Tree.Scheduled());
        }
        if (!s_Tree.ScheduleChains().Children.empty())
        {
            ImGui::TextColored(kScheduledColor, "%s", T("Schedule Chains"));
            DrawExportItems(s_Tree.ScheduleChains());
        }
        ImGui::EndChild();

        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(T("File name:"));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(-1.0f);
        InputString("##exportname", "Chat Messages selection", s_ExportName);

        const bool any = folders + macros > 0;
        if (!any) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, st.Alpha * 0.5f);
        UiFont::Row row;
        if (ImGui::Button(T("Save as a .json file")) && any) ExportPicked(false);
        row.Next(UiFont::ButtonWidth(T("Copy to the clipboard")));
        if (ImGui::Button(T("Copy to the clipboard")) && any) ExportPicked(true);
        if (!any) ImGui::PopStyleVar();
        row.Next(UiFont::ButtonWidth(T("Exports folder")));
        if (ImGui::Button(T("Exports folder"))) OpenFolderOrError(Storage::ExportsDir(), T("Exports folder"));
        row.Next(UiFont::ButtonWidth(T("Close")));
        if (ImGui::Button(T("Close"))) s_ShowExport = false;
        if (!s_ExportDone.empty()) ImGui::TextWrapped("%s", s_ExportDone.c_str());

        ImGui::PopTextWrapPos();
        ImGui::End();
    }

    // The Import window on its sources, for the library folder aTarget (0: the top level). A pack's
    // preview still open makes way.
    void OpenImport(uint64_t aTarget)
    {
        s_SoundsLooked = false; // the preview says which sounds aren't on this PC: look again
        if (s_ImportMode == EImportMode::Pack) CloseImport();
        s_ImportTarget = aTarget;
        s_ShowImport   = true;
    }

    // A pack that was fetched: its preview, in place of whatever the Import window had. Nothing is
    // added before Import selected.
    void OpenPackImport(Exchange::Package aPkg)
    {
        s_SoundsLooked = false;
        CloseImport();
        SetImportMode(EImportMode::Pack);
        LoadImport(std::move(aPkg));
        if (s_ImportPkg) s_ShowImport = s_ImportFocus = true;
        else CloseImport(); // LoadImport showed why
    }

    // A pack's part of the Import window: whose it is and where it goes, instead of the sources and choices.
    void DrawPackSource()
    {
        for (const ESection section : {ESection::Library, ESection::Chains, ESection::Scheduled}) // a pack has no schedule chains
        {
            const Node* top = PackLibrary::TopFolder(*s_ImportPkg, section);
            if (!top || !top->Pack) continue;
            ImGui::TextUnformatted(PackCredit(*top->Pack).c_str());
            break;
        }
        ImGui::TextUnformatted(T("It goes into new folders at the top level, never into a folder you have. Point at a macro to "
                                 "read its lines. Nothing is added before you click Import selected."));
    }

    // A pack's folders whose names are taken: they're imported under another name.
    void DrawPackRenames(const Exchange::Plan& aPlan)
    {
        const Exchange::PlanItem* last = nullptr; // a pack's folders in the library and in Chains often have the same name
        for (const auto* items : {&aPlan.Items, &aPlan.ChainItems, &aPlan.ScheduledItems, &aPlan.ScheduleChainItems})
            for (const Exchange::PlanItem& item : *items)
            {
                if (!item.Conflict || item.Outcome != Exchange::EOutcome::Renamed) continue;
                if (last && last->Src->Name == item.Src->Name && last->Name == item.Name) continue;
                last = &item;
                ImGui::TextColored(kCountNearColor, T("You already have a folder called \"%s\": this one becomes \"%s\"."),
                                   item.Src->Name.c_str(), item.Name.c_str());
            }
    }

    void DrawImportWindow()
    {
        if (!s_ShowImport)
        {
            if (s_ImportPkg) CloseImport();
            return;
        }
        UiFont::BeforeBegin(s_ImportFit, ImVec2(640.0f, 600.0f), ImVec2(460.0f, 360.0f));
        if (s_ImportFocus)
        {
            ImGui::SetNextWindowFocus();
            s_ImportFocus = false;
        }
        const bool shown = ImGui::Begin(T("Import macros###chatmsg_import"), &s_ShowImport,
                                        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_HorizontalScrollbar);
        UiFont::AfterBegin(s_ImportFit);
        if (!shown)
        {
            ImGui::End();
            return;
        }
        ImGui::PushTextWrapPos(0.0f); // long text wraps at the window's edge (popped before End)

        if (s_ImportMode != EImportMode::Pack) DrawImportSource();
        if (!s_ImportPkg)
        {
            ImGui::PopTextWrapPos();
            ImGui::End();
            return;
        }
        const bool pack = s_ImportMode == EImportMode::Pack; // after the sources, which can change it

        if (!pack) ImGui::Separator();
        Node* target = nullptr;
        if (pack)
        {
            DrawPackSource();
            target = &s_Tree.Root();
        }
        else if (Node* folder = LibraryFolder())
        {
            // A library always goes into its own new folder at the top level.
            ImGui::Text(T("2. Name the new folder it goes into (from %s)"), s_ImportPkg->Source.c_str());
            ImGui::SetNextItemWidth(-1.0f);
            if (InputString("##libname", WrapFallback(), s_LibraryName))
            {
                const std::string clean = Tree::CleanName(s_LibraryName);
                folder->Name = clean.empty() ? std::string(WrapFallback()) : clean;
                for (const ESection section : {ESection::Chains, ESection::Scheduled, ESection::ScheduleChains}) // the same name there
                    if (Node* same = LibrarySectionFolder(section)) same->Name = folder->Name;
            }
            ImGui::TextDisabled(T("It's added at the top level of your library. If that name is taken, it gets \" (2)\"."));
            target = &s_Tree.Root();
        }
        else
        {
            ImGui::Text(T("2. Choose where it goes (from %s)"), s_ImportPkg->Source.c_str());
            target = NodeOrRoot(s_ImportTarget);
            // Only a library folder: chains in the package go under Chains, scheduled macros to
            // Scheduled and schedule chains to Schedule Chains, whatever is picked here.
            if (!target || !target->IsFolder() || SectionOf(*target) != ESection::Library) { s_ImportTarget = 0; target = &s_Tree.Root(); }
            ImGui::SetNextItemWidth(-(UiFont::TextWidth(T("Import into")) + ImGui::GetStyle().ItemInnerSpacing.x * 2.0f));
            if (ImGui::BeginCombo(T("Import into"), LabelText::Label(FolderPath(*target)).c_str()))
            {
                if (ImGui::Selectable(T("Top level"), target == &s_Tree.Root())) s_ImportTarget = 0;
                std::vector<const Node*> folders;
                FolderTargets(s_Tree.Root(), folders);
                for (const Node* f : folders)
                {
                    ImGui::PushID(f);
                    if (ImGui::Selectable(LabelText::Label(FolderPath(*f)).c_str(), f == target)) s_ImportTarget = f->Id;
                    ImGui::PopID();
                }
                ImGui::EndCombo();
            }
            target = NodeOrRoot(s_ImportTarget);
            if (!target) target = &s_Tree.Root();

            ImGui::SetNextItemWidth(Px(170.0f));
            ChoiceCombo(T("When a macro's name is taken"), s_ImportOpt.MacroConflict, false);
            ImGui::SetNextItemWidth(Px(170.0f));
            ChoiceCombo(T("When a folder's name is taken"), s_ImportOpt.FolderConflict, true);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip(T("Merge: the folder's contents go into the existing folder.\nReplace: the existing folder's contents are deleted first."));
        }
        if (!pack) // at the top level nothing in a pack is too deep
        {
            ImGui::Checkbox(T("Move the contents of too-deep folders up a level"), &s_ImportOpt.Flatten);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip(T("Folders can be nested at most %d deep. Unticked, folders that would go deeper are left out."), kMaxFolderDepth);
        }
        // Keep hotkeys is an advanced option: while they're off, imports never bring hotkeys. A pack never does.
        if (!s_AdvancedOn || pack) s_ImportOpt.KeepHotkeys = false;
        else
        {
            ImGui::Checkbox(T("Keep hotkeys"), &s_ImportOpt.KeepHotkeys);
            if (ImGui::IsItemHovered())
            {
                const char* tip = T("Off at first, so macros from someone else come without their hotkeys. Tick it for your own exports; the preview then shows each macro's hotkey.");
                if (s_ImportMode == EImportMode::Library) tip = T("Off by default for someone else's library, so their keys don't clash with yours.");
                else if (s_ImportMode == EImportMode::Blish)
                    tip = T("Off at first. Tick it to bring the hotkeys you set in Chat Shorts; the preview then shows each one.");
                ImGui::SetTooltip("%s", tip);
            }
        }
        ImGui::Checkbox(T("Note where it came from"), &s_ImportNoteSource);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip(T("Adds a line at the top of each imported macro's note: when it was imported (in UTC) and from what.\n"
                                "A line from an earlier import is replaced. Untick it to import notes as they are."));
        // The line, with the time now: it's the time of the import when Import selected is clicked.
        s_ImportOpt.SourceNote = s_ImportNoteSource ? Exchange::SourceNoteLine(s_ImportPkg->Kind, std::time(nullptr)) : std::string();
        for (const std::string& w : s_ImportPkg->Warnings) ImGui::TextColored(kWarnColor, "%s", w.c_str());

        // Built every frame against the live library, so the preview is always what Import does.
        const Exchange::Plan plan = Exchange::BuildPlan(s_Tree, *target, s_ImportPkg->Items, s_ImportOpt);

        ImGui::Separator();
        ImGui::TextUnformatted(pack ? T("Check the preview") : T("3. Check the preview"));
        std::string summary = Fmt(T("%zu new macro(s), %zu new folder(s)"), plan.NewMacros, plan.NewFolders);
        if (plan.Merged)   summary += ", " + Fmt(T("%zu merged"), plan.Merged);
        if (plan.Replaced) summary += ", " + Fmt(T("%zu replaced"), plan.Replaced);
        if (plan.Skipped)  summary += ", " + Fmt(T("%zu skipped"), plan.Skipped);
        if (plan.TooDeep)  summary += ", " + Fmt(T("%zu left out (too deep)"), plan.TooDeep);
        if (plan.NotSelected) summary += ", " + Fmt(T("%zu not selected"), plan.NotSelected);
        ImGui::TextWrapped("%s.", summary.c_str());
        if (pack) DrawPackRenames(plan);
        else if (plan.Conflicts)
            ImGui::TextColored(kCountNearColor, T("%zu name(s) are already taken (marked NAME TAKEN): choose what happens to each one below."), plan.Conflicts);
        if (plan.UsesRemoved)
            ImGui::TextColored(kWarnColor, T("%zu macro(s) use {txt} or {json}, which were removed (marked REMOVED PLACEHOLDER): they won't be sent until you edit those out."), plan.UsesRemoved);
        if (plan.FromNewer)
            ImGui::TextColored(kWarnColor, T("%zu item(s) have settings from a newer version of the addon (marked NEWER VERSION): they're kept, but not used here."),
                               plan.FromNewer);
        if (s_ImportOpt.KeepHotkeys && plan.HotkeysNoModifier)
            ImGui::TextColored(kWarnColor, T("%zu hotkey(s) have no Ctrl, Alt or Shift (marked KEY WITHOUT CTRL/ALT/SHIFT): they send their macro whenever you press that key while playing."),
                               plan.HotkeysNoModifier);
        if (s_ImportOpt.KeepHotkeys && plan.HotkeysClash)
            ImGui::TextColored(kWarnColor, T("%zu hotkey(s) are already yours (marked YOUR HOTKEY): where both macros can be active, that key would send nothing."),
                               plan.HotkeysClash);
        if (plan.HotkeysCleared)
            ImGui::TextColored(kWarnColor, T("%zu replacing macro(s) come without their hotkey (marked COMES WITHOUT ITS HOTKEY): it has no Ctrl, Alt or Shift, or is already yours."), plan.HotkeysCleared);
        if (plan.OwnHotkeysLost)
            ImGui::TextColored(kWarnColor, T("%zu of your macros lose their hotkey when replaced (marked YOUR HOTKEY GOES)."), plan.OwnHotkeysLost);
        if (plan.NotesCut)
            ImGui::TextColored(kWarnColor, T("%zu note(s) are too long for the line saying where they came from (marked NOTE SHORTENED): their end is cut."),
                               plan.NotesCut);
        ImGui::TextDisabled(T("Tick what to import. A folder's tick brings everything inside it."));
        UiFont::Row selRow;
        if (ImGui::SmallButton(T("Select all"))) Exchange::SelectAll(s_ImportOpt, s_ImportPkg->Items, true);
        selRow.Next(UiFont::ButtonWidth(T("Deselect all")));
        if (ImGui::SmallButton(T("Deselect all"))) Exchange::SelectAll(s_ImportOpt, s_ImportPkg->Items, false);

        // The list fills what's left above the button row, but never less than a few rows: with
        // more above it (a library's or Blish HUD's folder name, warnings), "what's left" can be
        // nothing, and the list would be drawn a few pixels tall (J12). The window scrolls then.
        const float footer  = ImGui::GetFrameHeightWithSpacing() + ImGui::GetStyle().ItemSpacing.y;
        const float minList = ImGui::GetFrameHeightWithSpacing() * 8.0f;
        const float listH   = std::max(ImGui::GetContentRegionAvail().y - footer, minList);
        ImGui::BeginChild("##preview", ImVec2(0.0f, listH), true, ImGuiWindowFlags_HorizontalScrollbar);
        DrawPlanItems(plan.Items); // one row per item; long rows scroll sideways
        if (!plan.ChainItems.empty()) // always under Chains, whatever folder is picked above
        {
            ImGui::TextColored(kChainsColor, "%s", T("Chains"));
            DrawPlanItems(plan.ChainItems);
        }
        if (!plan.ScheduledItems.empty()) // always in Scheduled
        {
            ImGui::TextColored(kScheduledColor, "%s", T("Scheduled"));
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Importing them never opens a box or starts anything."));
            DrawPlanItems(plan.ScheduledItems);
        }
        if (!plan.ScheduleChainItems.empty()) // always in Schedule Chains
        {
            ImGui::TextColored(kScheduledColor, "%s", T("Schedule Chains"));
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Importing them never opens a box or starts anything."));
            DrawPlanItems(plan.ScheduleChainItems);
        }
        ImGui::EndChild();

        const bool canImport = plan.Changes() > 0;
        if (!canImport) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
        if (ImGui::Button(T("Import selected")) && canImport)
        {
            s_UndoImport = s_Tree.ToJson();
            s_UndoIsRestore = false;
            size_t n = 0;
            bool applied = true;
            try { n = Exchange::Apply(s_Tree, *target, plan, s_ImportOpt); }
            catch (const std::exception&) { applied = false; } // out of memory, say (SEC-025)
            if (!applied)
            {
                // All or nothing: the library goes back to how it was, as Undo import does.
                std::vector<std::string> ignored;
                s_Tree.FromJson(*s_UndoImport, &ignored);
                ApplyHeadings();
                s_UndoImport.reset();
                s_SelectedId = 0;
                s_TrashSelId = 0;
                ShowError(T("Clicked Import selected in the Import window"),
                          T("There wasn't enough memory to import it. Nothing was imported."));
            }
            else
            {
                s_UndoText = Fmt(T("Imported %zu item(s) from %s into %s."), n, s_ImportPkg->Source.c_str(), FolderPath(*target).c_str());
                if (plan.HotkeysChanged)
                    s_UndoText += " " + Fmt(T("%zu replaced macro(s) have no hotkey now, or a different one: check them in the editor."), plan.HotkeysChanged);
            }
            s_RawForId = 0; // a replaced macro's raw text is stale
            CancelCapture();
            MarkDirty();
            s_ShowMainWindow = true;
            CloseImport();
        }
        if (!canImport) ImGui::PopStyleVar();
        if (!canImport && ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", plan.NotSelected ? T("Nothing ticked would be added or replaced.") : T("Nothing would be added or replaced."));
        ImGui::SameLine();
        if (ImGui::Button(T("Cancel"))) CloseImport();

        ImGui::PopTextWrapPos();
        ImGui::End();
    }

    // Shown in the library window after an import, until dismissed.
    void DrawUndoImport()
    {
        if (!s_UndoImport) return;
        ImGui::TextWrapped("%s", s_UndoText.c_str());
        UiFont::Row row;
        if (ImGui::SmallButton(s_UndoIsRestore ? T("Undo restore") : T("Undo import")))
        {
            std::vector<std::string> ignored;
            s_Tree.FromJson(*s_UndoImport, &ignored);
            ApplyHeadings();
            s_UndoImport.reset();
            s_SelectedId = 0;
            s_TrashSelId = 0; // the bin goes back to how it was before the import too
            s_RawForId   = 0;
            CancelCapture();
            MarkDirty();
            SetInfo(s_UndoIsRestore ? T("The restore was undone.") : T("The import was undone."));
            return;
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", s_UndoIsRestore ? T("Puts your library back as it was before the restore.\nChanges you made since then are undone too.")
                                                    : T("Puts your library back as it was before the import.\nChanges you made since then are undone too."));
        row.Next(UiFont::ButtonWidth(T("Dismiss##undo")));
        if (ImGui::SmallButton(T("Dismiss##undo"))) s_UndoImport.reset();
        ImGui::Separator();
    }

    // --- Get packs (docs/design.md, "The Get packs window") --------------------------------------
    // The macro pack library's list, searched and filtered by PackLibrary::Find. PackFetch downloads
    // and reads on its own thread; here answers are only taken and drawn. Every text of the list is a
    // stranger's: drawn as a "%s" argument only.

    // "2026-12-25 14:10" in local time, or "" when the time isn't known.
    std::string LocalTimeText(std::time_t aWhen, const char* aFormat)
    {
        std::tm local{};
        if (aWhen == 0 || localtime_s(&local, &aWhen) != 0) return {};
        char buf[32];
        std::strftime(buf, sizeof(buf), aFormat, &local);
        return buf;
    }

    struct PacksWindow // NOLINT(clang-analyzer-optin.performance.Padding): there is one, kept in the order of what belongs together
    {
        bool Open = false, Focus = false;
        bool Asked = false; // the list was asked for in this session

        std::shared_ptr<const PackLibrary::List> List;
        std::shared_ptr<PackLibrary::Index>      Index;
        std::string                              Error; // why there's no list

        // What the player asks for. Only Settings is remembered.
        std::string           Query;
        bool                  OnMap = false, Mine = false, NotMine = false; // Mine and NotMine: never both
        PackLibrary::Settings Settings;
        uint32_t              MapId = 0; // the last known map: a loading screen has none

        // The packs in the library, walked again after a library change.
        PackLibrary::Owned         Owned;
        std::map<std::string, int> Versions;
        uint64_t                   OwnedGen = ~0ull;
        double                     OwnedAt = -1.0;
        std::set<std::string>      Newer; // those the list has a higher version of
        size_t                     NewerShown = 0; // of those, the ones among Rows

        // The map names the index was given: whose language, and which list of maps.
        const void* NamesLang = nullptr;
        int64_t     NamesListedAt = 0;
        double      NamesAt = -1.0;

        // What's shown, found again only when something above changed.
        bool                          FindAgain = true;
        std::vector<PackLibrary::Row> Rows;
        std::vector<std::string>      Gone; // the player's packs that aren't in the list, by id
        size_t                        OtherLanguages = 0; // found when nothing is in the chosen language
        bool                          HaveAll = false; // nothing is left only because NotMine leaves out the player's packs
        bool                          HasReasons = false; // a row says why it's there: every row gets that line
        bool                          ScrollToSelected = false;

        // Folders without a mark that look like a pack, found again after a change of the library or the list.
        struct PackFit { uint64_t Folder = 0; std::string Pack, Path; };
        std::shared_ptr<const PackConnect::NameIndex> Names;
        std::vector<PackFit>                          Fits;
        uint64_t                                      FitsGen = ~0ull;
        double                                        FitsAt = -1.0;
        std::string                                   AskedCopy; // the pack Get this pack was clicked for while such a folder is there

        // Get this pack, Update... or Yes to connecting: one at a time.
        uint64_t    Getting = 0; // PackFetch's number, 0: none
        bool        GettingUpdate = false;
        uint64_t    Connecting = 0; // the folder to connect, 0: it's one of the others
        std::string GettingId;
        std::string GetError, GetErrorId; // the last one that failed, shown in its details
        bool        ConnectFailed = false; // that one was connecting

        // The details of the selected pack, put together again only when Built is false.
        std::string                       Selected; // a pack id
        bool                              Built = false;
        size_t                            At = 0; // in List->Packs; its size when the pack isn't there
        std::string                       Maps, Tags;
        std::vector<char>                 OpenNames;
        std::vector<PackLibrary::NameRow> NameRows;
    };
    PacksWindow       s_Packs;
    UiFont::WindowFit s_PacksFit;

    void SelectPack(const std::string& aPackId)
    {
        if (s_Packs.Selected == aPackId) return;
        s_Packs.Selected = aPackId;
        s_Packs.Built    = false;
        s_Packs.AskedCopy.clear();
    }

    // Loads the list again: newer versions, and new packs.
    void CheckForPackUpdates()
    {
        s_Packs.Asked = true;
        s_Packs.Error.clear();
        PackFetch::LoadList(); // nothing while one is on its way
    }

    // Opens the window, or brings it to the front. With a pack, that one is selected, and the search
    // and the ticks, which could hide it, are cleared.
    void OpenPacks(const std::string& aPackId, bool aCheck)
    {
        s_Packs.Open = s_Packs.Focus = true;
        if (aCheck) CheckForPackUpdates();
        if (aPackId.empty()) return;
        s_Packs.Query.clear();
        s_Packs.OnMap = s_Packs.Mine = s_Packs.NotMine = false;
        s_Packs.FindAgain = s_Packs.ScrollToSelected = true;
        SelectPack(aPackId);
    }

    void CancelGetPack()
    {
        if (s_Packs.Getting == 0) return;
        PackFetch::Cancel();
        s_Packs.Getting = 0;
    }

    // Closing the window cancels a pack on its way, so no preview pops up later. The list still comes.
    void ClosePacks()
    {
        s_Packs.Open = false;
        CancelGetPack();
    }

    void SavePackSettings()
    {
        s_Packs.FindAgain = true;
        Storage::SaveSetting(PackLibrary::kSetting, PackLibrary::ToJson(s_Packs.Settings));
    }

    std::string PackLanguage() { return PackLibrary::LanguageFor(s_Packs.Settings.Language, Languages::ActiveId()); }

    // The maps' names in the addon's language, for the search and the details.
    void GivePackMapNames()
    {
        PackLibrary::LocalMaps maps;
        for (const PackLibrary::Pack& pack : s_Packs.List->Packs)
            for (const PackLibrary::MapRef& m : pack.Maps)
                if (const auto added = maps.try_emplace(m.Id); added.second && !MapNames::Lookup(m.Id, added.first->second))
                    added.first->second = m.Name;
        s_Packs.Index->SetLocal(*s_Packs.List, maps);
    }

    void FindPacks()
    {
        PacksWindow& w = s_Packs;
        w.FindAgain = false;
        w.Rows.clear();
        w.Gone.clear();
        w.NewerShown     = 0;
        w.OtherLanguages = 0;
        w.HaveAll        = false;
        w.HasReasons     = false;
        if (w.OnMap && w.MapId == 0) return; // the window says so
        PackLibrary::Filter f;
        f.Query    = w.Query;
        f.Type     = w.Settings.Type;
        f.Language = PackLanguage();
        f.MapId    = w.OnMap ? w.MapId : 0;
        f.Mine     = w.Mine ? &w.Versions : nullptr;
        f.NotMine  = w.NotMine ? &w.Versions : nullptr;
        f.Sort     = w.Settings.Sort;
        w.Rows = PackLibrary::Find(*w.List, *w.Index, f);
        for (const PackLibrary::Row& r : w.Rows)
        {
            w.HasReasons = w.HasReasons || !r.Reasons.empty();
            w.NewerShown += w.Newer.count(w.List->Packs[r.Pack].Id);
        }
        // Nothing but its mark is known of a pack that left the list, so only the search can hide it.
        if (w.Mine && f.Type.empty() && !w.OnMap) w.Gone = PackLibrary::NotListed(*w.List, w.Owned, w.Query);
        if (w.Rows.empty() && w.NotMine)
        {
            f.NotMine = nullptr;
            w.HaveAll = !PackLibrary::Find(*w.List, *w.Index, f).empty();
            f.NotMine = &w.Versions;
        }
        if (w.Rows.empty() && !f.Language.empty())
        {
            f.Language.clear();
            w.OtherLanguages = PackLibrary::Find(*w.List, *w.Index, f).size();
        }
    }

    // Puts the mark on the folder the player said Yes for, with the version it fits best, and nothing else. Not on one that
    // was deleted or got a mark meanwhile.
    void ConnectToPack(uint64_t aFolder, const PackLibrary::Pack& aPack, int aVersion)
    {
        Node* folder = s_Tree.Find(aFolder);
        if (!folder || !folder->IsFolder() || folder->IsChain() || folder->Pack || s_Tree.FromNewerVersion()) return;
        folder->Pack = std::make_shared<const PackMark::Mark>(PackMark::Mark{aPack.Id, aVersion, aPack.Name, aPack.Author});
        MarkDirty();
        SetInfo(Fmt(T("Connected \"%s\" to the pack %s, version %d."), FolderPath(*folder).c_str(), aPack.Name.c_str(), aVersion));
    }

    void OpenPackUpdate(PackFetch::PackAnswer aAnswer); // "Update a pack" (below)

    // The pack that was asked for: its import preview or its update, or why there's none.
    void TakePackAnswer()
    {
        PacksWindow& w = s_Packs;
        if (w.Getting == 0) return;
        auto answer = PackFetch::TakePack();
        if (!answer || answer->Ask != w.Getting) return;
        w.Getting = 0;
        w.ConnectFailed = w.Connecting != 0;
        if (const uint64_t folder = std::exchange(w.Connecting, uint64_t{0}); folder != 0 && answer->Best != 0)
        {
            ConnectToPack(folder, answer->Pack, answer->Best);
            return;
        }
        // Only the newest version was checked against the list, so nothing else is ever imported.
        const auto newest = answer->Versions.find(answer->Pack.Version);
        if (answer->Error.empty() && newest != answer->Versions.end())
        {
            if (w.GettingUpdate) OpenPackUpdate(std::move(*answer));
            else OpenPackImport(PackLibrary::ForImport(std::move(newest->second), answer->Pack));
            return;
        }
        w.GetErrorId = answer->Pack.Id;
        w.GetError   = answer->Error;
    }

    // Which of the player's packs the list has a higher version of. The list can be older than what they have.
    void FindNewerPacks()
    {
        PacksWindow& w = s_Packs;
        w.Newer.clear();
        if (!w.List || w.Versions.empty()) return;
        for (const PackLibrary::Pack& pack : w.List->Packs)
            if (const auto mine = w.Versions.find(pack.Id); mine != w.Versions.end() && pack.Version > mine->second) w.Newer.insert(pack.Id);
    }

    void FindPackFolders(double aNow)
    {
        PacksWindow& w = s_Packs;
        w.FitsGen = s_TreeGen;
        w.FitsAt  = aNow;
        w.Fits.clear();
        if (!w.Names || s_Tree.FromNewerVersion()) return; // read-only: nothing can be connected
        for (PackConnect::Fit& f : PackConnect::Find(s_Tree, *w.List, *w.Names))
            if (const Node* folder = s_Tree.Find(f.Folder)) w.Fits.push_back({f.Folder, std::move(f.Pack), FolderPath(*folder)});
    }

    // Before the window is drawn: takes a list that arrived, and works out again what changed.
    void UpdatePacks()
    {
        PacksWindow& w = s_Packs;
        TakePackAnswer();
        if (!w.Asked)
        {
            w.Asked = true;
            PackFetch::LoadList();
        }
        bool findNewer = false;
        if (auto answer = PackFetch::TakeList())
        {
            w.Error = answer->Error;
            if (w.Error.empty())
            {
                w.List    = std::move(answer->List);
                w.Index   = std::move(answer->Index);
                w.Names   = std::move(answer->Names);
                w.FitsAt  = -1.0;
                w.FitsGen = ~0ull;
                w.NamesAt = -1.0;
                findNewer = true;
            }
        }
        const double now = ImGui::GetTime();
        const auto due = [now](double aAt) { return aAt < 0.0 || now < aAt || now - aAt >= kCacheRefreshSec; };
        if (w.OwnedGen != s_TreeGen && due(w.OwnedAt))
        {
            w.OwnedGen  = s_TreeGen;
            w.OwnedAt   = now;
            w.Owned     = PackLibrary::OwnedIn(s_Tree);
            w.Versions  = PackLibrary::VersionsOf(w.Owned);
            w.FindAgain = w.FindAgain || w.Mine || w.NotMine;
            findNewer   = true;
        }
        if (findNewer)
        {
            const std::set<std::string> before = std::move(w.Newer);
            FindNewerPacks();
            w.FindAgain = w.FindAgain || w.Newer != before; // NewerShown
        }
        if (!w.List) return;
        if (w.FitsGen != s_TreeGen && due(w.FitsAt)) FindPackFolders(now);
        const void* lang = Localization::Active();
        if (w.NamesLang != lang || due(w.NamesAt))
        {
            const int64_t listedAt = MapNames::GetState().ListedAt;
            if (w.NamesAt < 0.0 || w.NamesLang != lang || w.NamesListedAt != listedAt)
            {
                GivePackMapNames();
                w.FindAgain = true;
                w.Built     = false;
            }
            w.NamesLang     = lang;
            w.NamesListedAt = listedAt;
            w.NamesAt       = now;
        }
        const uint32_t map = WhereAmI().MapId;
        if (map != 0 && map != w.MapId)
        {
            w.MapId     = map;
            w.FindAgain = w.FindAgain || w.OnMap;
        }
        if (w.FindAgain) FindPacks();
    }

    // --- A pack's marks ---

    struct PackMarkText
    {
        const char* Name; // both translated
        const char* Tip;
        ImVec4      Colour;
    };

    std::vector<PackMarkText> PackMarks(const PackLibrary::Pack& aPack)
    {
        std::vector<PackMarkText> out;
        if (s_Packs.Newer.count(aPack.Id) != 0)
            out.push_back({T("Newer version"), T("There's a newer version than the one in your library. Click the pack, then Update..."), kCountNearColor});
        if (s_Packs.Owned.count(aPack.Id) != 0)
            out.push_back({T("Added"), T("This pack is in your library."), kOkColor});
        if (PackLibrary::NeedsNewerAddon(aPack, kVersionText))
            out.push_back({T("Needs a newer addon"), T("This version of the addon can't read the pack. Update the addon to get it."), kErrorColor});
        if (aPack.Official)
            out.push_back({T("Official"), T("Made by the maker of this addon."), kChainsColor});
        if (PackLibrary::IsNew(aPack, std::time(nullptr)))
            out.push_back({T("New"), T("It came to the library in the last 30 days."), kOkColor});
        if (aPack.NeedsAdvanced)
            out.push_back({T("Uses Advanced options"),
                           T("Some of its macros use something behind Advanced options. They can't be sent while that box is off."), kWarnColor});
        if (aPack.MachineTranslated)
            out.push_back({T("Machine-translated"), T("Translated by a program, so read its messages before you use them."), kWarnColor});
        return out;
    }

    void PackMarkTooltip(const PackMarkText& aMark)
    {
        ImGui::TextColored(aMark.Colour, "%s", aMark.Name);
        ImGui::TextUnformatted(aMark.Tip);
    }

    // --- The list ---

    std::string PackReason(const PackLibrary::Why& aWhy)
    {
        using PackLibrary::EWhy;
        switch (aWhy.Kind)
        {
        case EWhy::Map:    return Fmt(T("Map: %s"), aWhy.Text.c_str());
        case EWhy::Chain:  return Fmt(T("Chain: %s"), aWhy.Text.c_str());
        case EWhy::Macro:  return Fmt(T("Macro: %s"), aWhy.Text.c_str());
        case EWhy::Folder: return Fmt(T("Folder: %s"), aWhy.Text.c_str());
        case EWhy::Tag:    return Fmt(T("Tag: %s"), aWhy.Text.c_str());
        case EWhy::Author: return Fmt(T("By: %s"), aWhy.Text.c_str());
        case EWhy::Type:   return Fmt(T("Type: %s"), aWhy.Text.c_str());
        default:           return T("In the description"); // too long for a row, and shown in the details
        }
    }

    // A star as a shape, so it looks the same in every font: ten points, every second one further in.
    void DrawStar(ImVec2 aCentre, float aRadius, bool aFilled, ImU32 aColour)
    {
        constexpr float kStep = 3.14159265f / 5.0f;
        ImVec2 p[10];
        for (int i = 0; i < 10; i++)
        {
            const float r = i % 2 == 0 ? aRadius : aRadius * 0.45f, angle = kStep * static_cast<float>(i);
            p[i] = ImVec2(aCentre.x + r * std::sin(angle), aCentre.y - r * std::cos(angle));
        }
        ImDrawList* draw = ImGui::GetWindowDrawList();
        if (!aFilled)
        {
            draw->AddPolyline(p, 10, aColour, true, std::max(1.0f, aRadius * 0.13f));
            return;
        }
        // It isn't convex, so in parts: the five points, and what's between them.
        const ImVec2 inner[5] = {p[1], p[3], p[5], p[7], p[9]};
        draw->AddConvexPolyFilled(inner, 5, aColour);
        for (int i = 0; i < 10; i += 2) draw->AddTriangleFilled(p[(i + 9) % 10], p[i], p[i + 1], aColour);
    }

    // "Rated 4.6 by 12 players"; only for a pack with votes.
    std::string PackRatingText(const PackLibrary::Pack& aPack)
    {
        return aPack.Votes == 1 ? Fmt(T("Rated %.1f by one player"), aPack.Average) : Fmt(T("Rated %.1f by %zu players"), aPack.Average, aPack.Votes);
    }

    // One pack: its name, its rating, downloads and marks, and why it was found. aHeight is every row's.
    void DrawPackRow(const PackLibrary::Row& aRow, float aHeight)
    {
        const PackLibrary::Pack& pack = s_Packs.List->Packs[aRow.Pack];
        const std::vector<PackMarkText> marks = PackMarks(pack);
        const ImVec2 at = ImGui::GetCursorPos();
        if (ImGui::Selectable("##pack", s_Packs.Selected == pack.Id, 0, ImVec2(0.0f, aHeight - ImGui::GetStyle().ItemSpacing.y)))
            SelectPack(pack.Id);
        if (ImGui::IsItemHovered())
        {
            ImGui::BeginTooltip();
            UiFont::PushTooltipWrap();
            ImGui::TextUnformatted(pack.Name.c_str());
            if (pack.Votes > 0) ImGui::TextUnformatted(PackRatingText(pack).c_str());
            for (const PackMarkText& m : marks) PackMarkTooltip(m);
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }
        ImGui::SetCursorPos(at);
        ImGui::TextUnformatted(pack.Name.c_str());
        if (pack.Votes > 0)
        {
            const float  size = ImGui::GetTextLineHeight();
            const ImVec2 from = ImGui::GetCursorScreenPos();
            DrawStar(ImVec2(from.x + size * 0.5f, from.y + size * 0.5f), size * 0.45f, true, ImGui::GetColorU32(kStarColor));
            ImGui::Dummy(ImVec2(size, size));
            ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
            ImGui::Text("%.1f (%zu)", pack.Average, pack.Votes);
            ImGui::SameLine();
        }
        ImGui::TextDisabled(T("Downloads: %zu"), pack.Downloads);
        for (const PackMarkText& m : marks)
        {
            ImGui::SameLine();
            ImGui::TextColored(m.Colour, "%s", m.Name);
        }
        for (size_t i = 0; i < aRow.Reasons.size(); i++)
        {
            if (i > 0) ImGui::SameLine();
            ImGui::TextDisabled("%s", PackReason(aRow.Reasons[i]).c_str());
        }
        ImGui::SetCursorPos(ImVec2(at.x, at.y + aHeight));
    }

    // A pack of the player's that isn't in the list: all that's known is its mark.
    void DrawGonePackRow(const std::string& aId, float aHeight)
    {
        const auto mine = s_Packs.Owned.find(aId);
        const ImVec2 at = ImGui::GetCursorPos();
        if (ImGui::Selectable("##pack", s_Packs.Selected == aId, 0, ImVec2(0.0f, aHeight - ImGui::GetStyle().ItemSpacing.y))) SelectPack(aId);
        ImGui::SetCursorPos(at);
        const std::string& name = mine != s_Packs.Owned.end() && !mine->second.Name.empty() ? mine->second.Name : aId;
        ImGui::TextUnformatted(name.c_str());
        ImGui::TextDisabled("%s", T("No longer in the library"));
        ImGui::SetCursorPos(ImVec2(at.x, at.y + aHeight));
    }

    // What the list says when it's empty, or has nothing in the chosen language.
    void DrawPacksEmpty()
    {
        PacksWindow& w = s_Packs;
        if (!w.Rows.empty()) return;
        ImGui::PushTextWrapPos(0.0f);
        if (w.OnMap && w.MapId == 0) ImGui::TextDisabled("%s", T("The game hasn't said yet which map you're on."));
        else if (w.Mine && w.Owned.empty()) ImGui::TextDisabled("%s", T("You have no pack from the library yet."));
        else if (w.HaveAll) ImGui::TextDisabled("%s", T("You already have every pack that fits."));
        else if (w.Gone.empty()) ImGui::TextDisabled("%s", T("No pack has all of that."));
        if (w.OtherLanguages > 0)
        {
            ImGui::TextWrapped(T("Found in other languages: %zu"), w.OtherLanguages);
            if (ImGui::Button(T("Show all languages")))
            {
                w.Settings.Language = std::string();
                SavePackSettings();
            }
        }
        ImGui::PopTextWrapPos();
    }

    void DrawPackList(const ImVec2& aSize)
    {
        PacksWindow& w = s_Packs;
        ImGui::BeginChild("##packs", aSize, true);
        ImGui::PushTextWrapPos(-1.0f); // one line per text: the clipper needs rows of one height
        const float height = ImGui::GetTextLineHeightWithSpacing() * (w.HasReasons ? 3.0f : 2.0f);
        const size_t count = w.Rows.size() + w.Gone.size();
        if (w.ScrollToSelected)
        {
            w.ScrollToSelected = false;
            for (size_t i = 0; i < w.Rows.size(); i++)
                if (w.List->Packs[w.Rows[i].Pack].Id == w.Selected) ImGui::SetScrollY(height * static_cast<float>(i));
        }
        ImGuiListClipper clip;
        clip.Begin(static_cast<int>(count), height);
        while (clip.Step())
            for (int i = clip.DisplayStart; i < clip.DisplayEnd; ++i)
            {
                const size_t row = static_cast<size_t>(i);
                ImGui::PushID(i);
                if (row < w.Rows.size()) DrawPackRow(w.Rows[row], height);
                else DrawGonePackRow(w.Gone[row - w.Rows.size()], height);
                ImGui::PopID();
            }
        ImGui::PopTextWrapPos();
        DrawPacksEmpty(); // last: its button changes what's shown
        ImGui::EndChild();
    }

    // --- The details ---

    void BuildPackDetails()
    {
        PacksWindow& w = s_Packs;
        const auto& packs = w.List->Packs;
        w.Built = true;
        w.At = static_cast<size_t>(std::find_if(packs.begin(), packs.end(), [&](const PackLibrary::Pack& p) { return p.Id == w.Selected; }) - packs.begin());
        w.Maps.clear();
        w.Tags.clear();
        w.OpenNames.clear();
        w.NameRows.clear();
        if (w.At == packs.size()) return;
        const PackLibrary::Pack& pack = packs[w.At];
        constexpr size_t kMapsShown = 30;
        for (size_t i = 0; i < pack.Maps.size() && i < kMapsShown; i++)
        {
            std::string name;
            if (!MapNames::Lookup(pack.Maps[i].Id, name)) name = pack.Maps[i].Name;
            if (name.empty()) name = Fmt(T("Map %u"), pack.Maps[i].Id);
            w.Maps += (i > 0 ? ", " : "") + name;
        }
        if (pack.Maps.size() > kMapsShown) w.Maps += " " + Fmt(T("...and %zu more"), pack.Maps.size() - kMapsShown);
        for (const std::string& t : pack.Tags) w.Tags += (w.Tags.empty() ? "" : ", ") + t;
        w.OpenNames = PackLibrary::OpenAtFirst(pack.Names);
        w.NameRows  = PackLibrary::NameRows(pack.Names, w.OpenNames);
    }

    // The folders, chains and macros in the pack. Only the rows in view are drawn.
    void DrawPackNames(const PackLibrary::Pack& aPack)
    {
        PacksWindow& w = s_Packs;
        ImGui::PushTextWrapPos(-1.0f);
        std::optional<size_t> toggled;
        ImGuiListClipper clip;
        clip.Begin(static_cast<int>(w.NameRows.size()));
        while (clip.Step())
            for (int i = clip.DisplayStart; i < clip.DisplayEnd; ++i)
            {
                const PackLibrary::NameRow& row  = w.NameRows[static_cast<size_t>(i)];
                const PackLibrary::Name&    name = aPack.Names[row.Name];
                if (row.Heading)
                {
                    const bool chains = name.Section == ESection::Chains;
                    ImGui::TextColored(chains ? kChainsColor : kScheduledColor, "%s", chains ? T("Chains") : T("Scheduled"));
                    continue;
                }
                const bool macro = name.Kind == PackLibrary::EKind::Macro;
                const float indent = Px(16.0f) * static_cast<float>(name.Level) + (macro ? ImGui::GetTreeNodeToLabelSpacing() : 0.0f);
                ImGui::PushID(static_cast<int>(row.Name));
                if (indent > 0.0f) ImGui::Indent(indent);
                if (macro) ImGui::TextUnformatted(name.Text.c_str());
                else
                {
                    const bool open = w.OpenNames[row.Name] != 0;
                    ImGui::PushStyleColor(ImGuiCol_Text, kFolderColor);
                    ImGui::SetNextItemOpen(open);
                    if (ImGui::TreeNodeEx("##name", ImGuiTreeNodeFlags_NoTreePushOnOpen, "%s", name.Text.c_str()) != open) toggled = row.Name;
                    ImGui::PopStyleColor();
                    if (name.Kind == PackLibrary::EKind::Chain)
                    {
                        ImGui::SameLine();
                        ImGui::TextDisabled("%s", T("(chain)"));
                    }
                }
                if (indent > 0.0f) ImGui::Unindent(indent);
                ImGui::PopID();
            }
        ImGui::PopTextWrapPos();
        if (toggled)
        {
            w.OpenNames[*toggled] = w.OpenNames[*toggled] ? 0 : 1;
            w.NameRows = PackLibrary::NameRows(aPack.Names, w.OpenNames);
        }
    }

    void DrawPackReportButton(const std::string& aId)
    {
        if (ImGui::Button(T("Report a problem")) && !Storage::OpenPackReport(aId))
            ShowError(Fmt(T("Clicked %s"), T("Report a problem")),
                      Fmt(T("Windows couldn't open the web page. Copy this address into your browser: %s"), PackLibrary::ReportUrl(aId).c_str()));
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", T("Opens the library's report form in your browser, with this pack filled in.\n"
                                      "You need a GitHub account to send it."));
    }

    // The pack's rating and, for a pack the player has, their own stars. A click only opens GitHub's form, so
    // nothing here says that it counted.
    void DrawPackRating(const PackLibrary::Pack& aPack, bool aHave)
    {
        const auto failed = [](const char* aWhat, const std::string& aUrl)
        {
            ShowError(Fmt(T("Clicked %s"), aWhat), Fmt(T("Windows couldn't open the web page. Copy this address into your browser: %s"), aUrl.c_str()));
        };
        if (aPack.Votes == 0) ImGui::TextDisabled("%s", T("Not rated yet"));
        else
        {
            UiFont::Row row;
            if (aPack.Comments > 0) ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(PackRatingText(aPack).c_str());
            if (aPack.Comments > 0)
            {
                const std::string label = Fmt(T("Read comments (%zu)"), aPack.Comments) + "###comments";
                row.Next(UiFont::ButtonWidth(label.c_str()));
                if (ImGui::Button(label.c_str()) && !Storage::OpenPackComments(aPack.Id))
                    failed(Fmt(T("Read comments (%zu)"), aPack.Comments).c_str(), PackLibrary::CommentsUrl(aPack.Id));
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Opens this pack's ratings with a comment on GitHub, in your web browser."));
            }
        }
        if (!aHave) return;

        const auto saved = s_Packs.Settings.MyRatings.find(aPack.Id);
        const int  mine  = saved != s_Packs.Settings.MyRatings.end() ? saved->second : 0;
        const float size = ImGui::GetFrameHeight();
        UiFont::Row row;
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(T("Your rating"));
        row.Next(size * 5.0f);
        const ImVec2 from = ImGui::GetCursorScreenPos();
        int pointed = 0, clicked = 0;
        for (int star = 1; star <= 5; star++)
        {
            if (star > 1) ImGui::SameLine(0.0f, 0.0f);
            ImGui::PushID(star);
            if (ImGui::InvisibleButton("##star", ImVec2(size, size))) clicked = star;
            if (ImGui::IsItemHovered()) pointed = star;
            ImGui::PopID();
        }
        const int filled = pointed > 0 ? pointed : mine; // up to the mouse
        for (int star = 1; star <= 5; star++)
            DrawStar(ImVec2(from.x + size * (static_cast<float>(star) - 0.5f), from.y + size * 0.5f), size * 0.4f, star <= filled,
                     star <= filled ? ImGui::GetColorU32(kStarColor) : ImGui::GetColorU32(ImGuiCol_TextDisabled));
        if (pointed > 0)
            ImGui::SetTooltip("%s", Fmt(T("Give it %d of 5. Opens GitHub's form in your web browser, with this pack and your stars filled in.\n"
                                          "It counts once you've sent the form. You need a (free) GitHub account, and everyone can read your rating."),
                                        pointed).c_str());
        if (clicked == 0) return;
        if (!Storage::OpenPackRating(aPack.Id, clicked)) failed(T("Your rating"), PackLibrary::RateUrl(aPack.Id, clicked));
        else if (clicked != mine && PackLibrary::SetMyRating(s_Packs.Settings, aPack.Id, clicked))
            Storage::SaveSetting(PackLibrary::kSetting, PackLibrary::ToJson(s_Packs.Settings)); // the list stays as it is
    }

    // Selects the pack's folder in the library.
    void DrawShowPackButton(const PackLibrary::OwnedPack& aMine)
    {
        if (ImGui::Button(T("Show in library"))) OpenInLibraryInFront(aMine.FolderId); // before the library draws next
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Selects this pack's folder in your library."));
    }

    // Loads the list again, or says that it's being loaded.
    void DrawCheckForUpdates()
    {
        if (PackFetch::ListBusy())
        {
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(T("Checking..."));
            return;
        }
        if (ImGui::Button(T("Check for updates"))) CheckForPackUpdates();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", T("Loads the macro pack library's list again: newer versions of your packs, and new packs.\n"
                                      "Nothing in your library changes by itself."));
    }

    // Update..., with the versions the player's folders have to compare with.
    void DrawUpdatePackButton(const PackLibrary::Pack& aPack, const char* aWhyNot)
    {
        PacksWindow& w = s_Packs;
        if (aWhyNot) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
        if (ImGui::Button(T("Update...")) && !aWhyNot)
        {
            w.GetErrorId.clear();
            w.GettingId     = aPack.Id;
            w.GettingUpdate = true;
            w.Connecting    = 0;
            w.Getting       = PackFetch::GetPack(aPack, PackUpdate::OldVersions(s_Tree, aPack.Id, aPack.Version));
        }
        if (aWhyNot) ImGui::PopStyleVar();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", aWhyNot ? aWhyNot
                                            : T("Downloads the new version, and yours again to see what you changed, and shows what would\n"
                                                "change. Nothing changes before you click Update there. GitHub counts the downloads,\n"
                                                "without your name."));
    }

    void GetPack(const PackLibrary::Pack& aPack)
    {
        PacksWindow& w = s_Packs;
        w.GetErrorId.clear();
        w.AskedCopy.clear();
        w.GettingId     = aPack.Id;
        w.GettingUpdate = false;
        w.Connecting    = 0;
        w.Getting       = PackFetch::GetPack(aPack); // in place of another one still on its way
    }

    // Whether the player is asked about this folder: it looks like the pack, and they haven't said No.
    bool IsOffered(const PacksWindow::PackFit& aFit, const PackLibrary::Pack& aPack)
    {
        return aFit.Pack == aPack.Id && !PackLibrary::IsNotConnected(s_Packs.Settings, aFit.Folder, aFit.Pack);
    }

    // Yes, or the small Connect after a No: asks which version the folder is (TakePackAnswer puts the mark on it).
    void AskPackVersion(const PackLibrary::Pack& aPack, uint64_t aFolder)
    {
        PacksWindow& w = s_Packs;
        const Node* folder = s_Tree.Find(aFolder);
        if (!folder || !folder->IsFolder() || folder->Pack) return; // it goes from the window with the next search
        if (PackLibrary::IsNotConnected(w.Settings, aFolder, aPack.Id))
        {
            PackLibrary::ConnectAgain(w.Settings, aFolder, aPack.Id);
            SavePackSettings();
        }
        w.GetErrorId.clear();
        w.AskedCopy.clear();
        w.GettingId     = aPack.Id;
        w.GettingUpdate = false;
        w.Connecting    = aFolder;
        w.Getting       = PackFetch::Connect(aPack, MacroTree::SectionOf(*folder), MacroTree::CopyOf(*folder));
    }

    // The player's folders that look like this pack but have no mark: Yes and No, or a small Connect after a No.
    void DrawPackConnect(const PackLibrary::Pack& aPack)
    {
        PacksWindow& w = s_Packs;
        if (w.Fits.empty() || (w.Getting != 0 && w.GettingId == aPack.Id) || PackLibrary::NeedsNewerAddon(aPack, kVersionText)) return;
        const char* yesTip = T("Downloads a few versions of the pack to find out which one your folder is, and notes that on the\n"
                               "folder. Your macros stay as they are. GitHub counts the downloads, without your name.");
        const bool asked = w.AskedCopy == aPack.Id;
        for (const PacksWindow::PackFit& f : w.Fits)
        {
            if (f.Pack != aPack.Id) continue;
            ImGui::PushID(static_cast<int>(f.Folder ^ (f.Folder >> 32)));
            const uint64_t folder = f.Folder;
            bool stop = false; // the list or the settings changed: the rest is drawn in the next frame
            if (!IsOffered(f, aPack))
            {
                ImGui::TextDisabled("%s", Fmt(T("Your folder \"%s\" isn't connected to this pack."), f.Path.c_str()).c_str());
                if (ImGui::SmallButton(T("Connect")))
                {
                    AskPackVersion(aPack, folder);
                    stop = true;
                }
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", yesTip);
            }
            else
            {
                ImGui::TextColored(asked ? kWarnColor : kCountNearColor, "%s",
                                   Fmt(T("Your folder \"%s\" looks like this pack. Connect it, so it can be updated?"), f.Path.c_str()).c_str());
                UiFont::Row row;
                if (ImGui::Button(T("Yes")))
                {
                    AskPackVersion(aPack, folder);
                    stop = true;
                }
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", yesTip);
                row.Next(UiFont::ButtonWidth(T("No")));
                if (ImGui::Button(T("No")))
                {
                    PackLibrary::ForgetGoneFolders(w.Settings, s_Tree);
                    PackLibrary::DontConnect(w.Settings, folder, aPack.Id);
                    SavePackSettings();
                    stop = true;
                }
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s", T("Your folder stays as it is, and you aren't asked about it again. A small Connect button stays here."));
                if (asked)
                {
                    row.Next(UiFont::ButtonWidth(T("Get a new copy")));
                    if (ImGui::Button(T("Get a new copy")))
                    {
                        GetPack(aPack);
                        stop = true;
                    }
                    if (ImGui::IsItemHovered())
                        ImGui::SetTooltip("%s", T("Downloads the pack and shows what's in it, to import it next to the folder you have."));
                }
            }
            ImGui::PopID();
            if (stop) return;
        }
    }

    // Get this pack, or what's in its place: Update..., Show in library and Check for updates for one the
    // player has, Cancel while it's on its way. Each on aRow, which the first button has started.
    void DrawGetPackButton(const PackLibrary::Pack& aPack, UiFont::Row& aRow)
    {
        PacksWindow& w = s_Packs;
        if (w.Getting != 0 && w.GettingId == aPack.Id)
        {
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(w.Connecting != 0 ? T("Finding out its version...") : T("Getting it..."));
            ImGui::SameLine();
            if (ImGui::Button(T("Cancel"))) CancelGetPack();
            return;
        }
        const char* why = nullptr;
        if (s_Tree.FromNewerVersion()) why = T("Your macros were saved by a newer version of the addon, so they're read-only here. Update the addon first.");
        else if (PackLibrary::NeedsNewerAddon(aPack, kVersionText))
            why = T("This version of the addon can't read the pack. Update the addon to get it.");
        if (const auto mine = w.Owned.find(aPack.Id); mine != w.Owned.end())
        {
            const bool newer = w.Newer.count(aPack.Id) != 0;
            if (newer)
            {
                DrawUpdatePackButton(aPack, why);
                aRow.Next(UiFont::ButtonWidth(T("Show in library")));
            }
            DrawShowPackButton(mine->second);
            if (newer) return;
            aRow.Next(UiFont::ButtonWidth(T("Check for updates")));
            DrawCheckForUpdates();
            return;
        }
        if (why) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
        if (ImGui::Button(T("Get this pack")) && !why)
        {
            // A folder that looks like this pack: Get a new copy is next to its Yes and No now.
            const bool ask = std::any_of(w.Fits.begin(), w.Fits.end(), [&](const PacksWindow::PackFit& f) { return IsOffered(f, aPack); });
            if (ask) w.AskedCopy = aPack.Id;
            else GetPack(aPack);
        }
        if (why) ImGui::PopStyleVar();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", why ? why : T("Downloads the pack and shows what's in it. Nothing is added before you click\n"
                                                  "Import selected there. GitHub counts the download, without your name."));
    }

    void DrawPackDetails(const ImVec2& aSize)
    {
        PacksWindow& w = s_Packs;
        ImGui::BeginChild("##details", aSize, true);
        ImGui::PushTextWrapPos(0.0f);
        if (!w.Selected.empty() && !w.Built) BuildPackDetails();
        const auto mine = w.Owned.find(w.Selected);
        if (w.Selected.empty()) ImGui::TextDisabled("%s", T("Click a pack to see what's in it."));
        else if (w.At == w.List->Packs.size())
        {
            const bool known = mine != w.Owned.end();
            ImGui::TextColored(kFolderColor, "%s", known && !mine->second.Name.empty() ? mine->second.Name.c_str() : w.Selected.c_str());
            if (known && !mine->second.Author.empty()) ImGui::TextDisabled(T("by %s"), mine->second.Author.c_str());
            if (known) DrawShowPackButton(mine->second);
            ImGui::TextUnformatted(known ? T("This pack is no longer in the library. Your folder stays as it is.") : T("This pack isn't in the library."));
        }
        else
        {
            const PackLibrary::Pack& pack = w.List->Packs[w.At];
            ImGui::TextColored(kFolderColor, "%s", pack.Name.c_str());
            if (!pack.Author.empty()) ImGui::TextDisabled(T("by %s"), pack.Author.c_str());
            const std::vector<PackMarkText> marks = PackMarks(pack);
            UiFont::Row markRow;
            for (size_t i = 0; i < marks.size(); i++)
            {
                if (i > 0) markRow.Next(UiFont::TextWidth(marks[i].Name));
                ImGui::TextColored(marks[i].Colour, "%s", marks[i].Name);
                if (ImGui::IsItemHovered())
                {
                    ImGui::BeginTooltip();
                    UiFont::PushTooltipWrap();
                    ImGui::TextUnformatted(marks[i].Tip);
                    ImGui::PopTextWrapPos();
                    ImGui::EndTooltip();
                }
            }
            UiFont::Row buttons;
            DrawGetPackButton(pack, buttons);
            buttons.Next(UiFont::ButtonWidth(T("Report a problem")));
            DrawPackReportButton(pack.Id);
            DrawPackRating(pack, mine != w.Owned.end());
            if (mine != w.Owned.end())
            {
                if (w.Newer.count(pack.Id) != 0)
                    ImGui::TextColored(kCountNearColor, T("You have version %d. Version %d is newer."), mine->second.Version, pack.Version);
                else if (w.Error.empty()) ImGui::TextColored(kOkColor, T("You have the newest version (%d)."), mine->second.Version);
            }
            if (w.GetErrorId == pack.Id)
            {
                ImGui::TextColored(kErrorColor, "%s", w.ConnectFailed ? T("The folder couldn't be connected.") : T("The pack couldn't be fetched."));
                ImGui::TextUnformatted(w.GetError.c_str());
            }
            DrawPackConnect(pack);
            if (!pack.Description.empty()) ImGui::TextUnformatted(pack.Description.c_str());
            ImGui::Spacing();
            ImGui::TextDisabled(T("Chains: %zu, folders: %zu, macros: %zu"), pack.Chains, pack.Folders, pack.Macros);
            const std::string type = Localization::Lookup(PackLibrary::TypeName(pack.Type));
            const std::string language = Localization::Lookup(PackLibrary::LanguageName(pack.Language));
            ImGui::TextDisabled(T("Type: %s. Language: %s."), type.c_str(), language.c_str());
            const std::string updated = LocalTimeText(pack.Updated != 0 ? pack.Updated : pack.Added, "%Y-%m-%d");
            if (updated.empty()) ImGui::TextDisabled(T("Version %d"), pack.Version);
            else ImGui::TextDisabled(T("Version %d, from %s"), pack.Version, updated.c_str());
            if (!w.Maps.empty()) ImGui::TextDisabled(T("Maps: %s"), w.Maps.c_str());
            if (!w.Tags.empty()) ImGui::TextDisabled(T("Tags: %s"), w.Tags.c_str());
            ImGui::Separator();
            DrawPackNames(pack);
        }
        ImGui::PopTextWrapPos();
        ImGui::EndChild();
    }

    // --- The controls and the window ---

    // Wide enough for its longest choice, in every language and text size.
    float PackComboWidth(const std::vector<const char*>& aChoices)
    {
        float widest = 0.0f;
        for (const char* c : aChoices) widest = std::max(widest, UiFont::TextWidth(c));
        return std::max(Px(120.0f), widest + ImGui::GetStyle().FramePadding.x * 2.0f + ImGui::GetFrameHeight());
    }

    // The library's keys, with aAll first for "" (no filter). True when the choice changed.
    bool PackKeyCombo(UiFont::Row& aRow, const char* aLabel, const char* aAll, std::string& aKey, const std::vector<std::string>& aKeys,
                      const char* (*aName)(const std::string&))
    {
        const auto shown = [&](const std::string& k) { return k.empty() ? aAll : Localization::Lookup(aName(k)); };
        std::vector<const char*> choices = {aAll};
        for (const std::string& k : aKeys) choices.push_back(shown(k));
        const float width = PackComboWidth(choices);
        aRow.Next(width + ImGui::GetStyle().ItemInnerSpacing.x + UiFont::TextWidth(aLabel));
        ImGui::SetNextItemWidth(width);
        if (!ImGui::BeginCombo(aLabel, shown(aKey))) return false;
        std::string picked = aKey;
        if (ImGui::Selectable(aAll, aKey.empty())) picked.clear();
        for (const std::string& k : aKeys)
            if (ImGui::Selectable(shown(k), k == aKey)) picked = k;
        ImGui::EndCombo();
        if (picked == aKey) return false;
        aKey = std::move(picked);
        return true;
    }

    void DrawPackControls()
    {
        PacksWindow& w = s_Packs;
        UiFont::Row first;
        const bool hadText = !w.Query.empty();
        // The x button takes its room from the box, so the rest of the row stays where it is.
        ImGui::SetNextItemWidth(Px(220.0f) - (hadText ? UiFont::ButtonWidth(T("x##search")) + ImGui::GetStyle().ItemSpacing.x : 0.0f));
        if (InputString("##pack_search", T("Search"), w.Query)) w.FindAgain = true;
        // Escape in the box clears it, as in the library's search box. ImGui puts back what the box
        // held when it was clicked on, so its text is noted first.
        if (ImGui::IsItemDeactivated() && ImGui::IsKeyPressed(ImGui::GetKeyIndex(ImGuiKey_Escape), false) && (hadText || !w.Query.empty()))
        {
            w.Query.clear();
            w.FindAgain = true;
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", T("Finds packs by name, description, author, tags, type and maps, and by the names of\n"
                                      "their folders, chains and macros. Every word has to be found, in any order.\n"
                                      "Case and accents don't matter."));
        if (hadText)
        {
            ImGui::SameLine();
            if (ImGui::Button(T("x##search")))
            {
                w.Query.clear();
                w.FindAgain = true;
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(T("Clear the search (or press Escape in the box)."));
        }
        if (PackKeyCombo(first, T("Type"), T("All types"), w.Settings.Type, PackLibrary::TypeKeys(), PackLibrary::TypeName)) SavePackSettings();
        std::string language = PackLanguage();
        if (PackKeyCombo(first, T("Language"), T("All languages"), language, PackLibrary::LanguageKeys(), PackLibrary::LanguageName))
        {
            w.Settings.Language = language;
            SavePackSettings();
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("The language the pack's messages are in."));

        UiFont::Row second;
        if (ImGui::Checkbox(T("Only for the map I'm on"), &w.OnMap)) w.FindAgain = true;
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", w.MapId != 0 ? Fmt(T("Shows packs made for %s."), MapNames::Label(w.MapId).c_str()).c_str()
                                                 : T("Shows packs made for the map you're on."));
        second.Next(UiFont::CheckboxWidth(T("Only my packs")));
        if (ImGui::Checkbox(T("Only my packs"), &w.Mine))
        {
            w.NotMine   = false; // its opposite: with both, nothing would be left
            w.FindAgain = true;
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Shows the packs that are in your library."));
        second.Next(UiFont::CheckboxWidth(T("Only packs I don't have")));
        if (ImGui::Checkbox(T("Only packs I don't have"), &w.NotMine))
        {
            w.Mine      = false;
            w.FindAgain = true;
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Leaves out the packs that are in your library."));
        constexpr std::pair<PackLibrary::ESort, const char*> kSorts[] = {{PackLibrary::ESort::Downloads, TX("Most downloaded")},
                                                                         {PackLibrary::ESort::Newest, TX("Newest")},
                                                                         {PackLibrary::ESort::Name, TX("A-Z")},
                                                                         {PackLibrary::ESort::Best, TX("Best rated")}};
        const char* sort = "";
        std::vector<const char*> sorts;
        for (const auto& s : kSorts)
        {
            sorts.push_back(Localization::Lookup(s.second));
            if (s.first == w.Settings.Sort) sort = sorts.back();
        }
        const float sortWidth = PackComboWidth(sorts);
        second.Next(sortWidth + ImGui::GetStyle().ItemInnerSpacing.x + UiFont::TextWidth(T("Sort")));
        ImGui::SetNextItemWidth(sortWidth);
        if (ImGui::BeginCombo(T("Sort"), sort))
        {
            for (const auto& s : kSorts)
                if (ImGui::Selectable(Localization::Lookup(s.second), s.first == w.Settings.Sort) && s.first != w.Settings.Sort)
                {
                    w.Settings.Sort = s.first;
                    SavePackSettings();
                }
            ImGui::EndCombo();
        }

        UiFont::Row third;
        DrawCheckForUpdates();
        if (!w.Error.empty()) // the list from before stays
        {
            ImGui::TextColored(kErrorColor, "%s", T("The macro pack library's list couldn't be loaded."));
            ImGui::TextUnformatted(w.Error.c_str());
        }
        else if (!w.Owned.empty())
        {
            const std::string newer = Fmt(T("%zu of your %zu packs have a newer version."), w.Newer.size(), w.Owned.size());
            third.Next(UiFont::TextWidth(newer.c_str()));
            if (w.Newer.empty()) ImGui::TextDisabled("%s", newer.c_str());
            else ImGui::TextColored(kCountNearColor, "%s", newer.c_str());
            // The search or a choice above hides one, such as an English pack while the list shows Spanish ones.
            if (w.NewerShown < w.Newer.size())
            {
                third.Next(UiFont::ButtonWidth(T("Show them")));
                if (ImGui::Button(T("Show them")))
                {
                    w.Query.clear();
                    w.OnMap   = false;
                    w.Mine    = true;
                    w.NotMine = false;
                    w.Settings.Type.clear();
                    w.Settings.Language = std::string();
                    SavePackSettings();
                }
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s", T("Shows your packs in every type and language, those with a newer version first."));
            }
        }
    }

    void DrawPacksWindow()
    {
        PacksWindow& w = s_Packs;
        if (!w.Open) return;
        UpdatePacks();
        UiFont::BeforeBegin(s_PacksFit, ImVec2(760.0f, 560.0f), ImVec2(520.0f, 360.0f));
        if (w.Focus)
        {
            ImGui::SetNextWindowFocus();
            w.Focus = false;
        }
        const bool shown = ImGui::Begin(T("Get packs###chatmsg_packs"), &w.Open, ImGuiWindowFlags_NoCollapse);
        UiFont::AfterBegin(s_PacksFit);
        if (!w.Open) ClosePacks();
        if (!shown)
        {
            ImGui::End();
            return;
        }
        ImGui::PushTextWrapPos(0.0f);
        if (!w.List)
        {
            if (w.Error.empty()) ImGui::TextDisabled("%s", T("Loading the macro pack library's list..."));
            else
            {
                ImGui::TextColored(kErrorColor, "%s", T("The macro pack library's list couldn't be loaded."));
                ImGui::TextUnformatted(w.Error.c_str());
                if (ImGui::Button(T("Try again")))
                {
                    w.Error.clear();
                    PackFetch::LoadList();
                }
            }
            ImGui::PopTextWrapPos();
            ImGui::End();
            return;
        }
        DrawPackControls();
        const ImVec2 room = ImGui::GetContentRegionAvail();
        const ImVec2 gap  = ImGui::GetStyle().ItemSpacing;
        const float height = std::max(room.y - ImGui::GetTextLineHeightWithSpacing(), Px(120.0f));
        if (room.x < Px(640.0f)) // too narrow for both: the details go below the list
        {
            const float list = std::floor((height - gap.y) * 0.45f);
            DrawPackList(ImVec2(0.0f, list));
            DrawPackDetails(ImVec2(0.0f, height - gap.y - list));
        }
        else
        {
            DrawPackList(ImVec2(std::floor(room.x * 0.42f), height));
            ImGui::SameLine();
            DrawPackDetails(ImVec2(0.0f, height));
        }
        const std::string from = LocalTimeText(w.List->Updated, "%Y-%m-%d %H:%M");
        if (from.empty()) ImGui::TextDisabled(T("%zu of %zu packs."), w.Rows.size(), w.List->Packs.size());
        else ImGui::TextDisabled(T("%zu of %zu packs. List from %s."), w.Rows.size(), w.List->Packs.size(), from.c_str());
        if (w.List->LeftOut > 0 && ImGui::IsItemHovered())
            ImGui::SetTooltip(T("Packs in the list that this version can't read: %zu"), w.List->LeftOut);
        ImGui::PopTextWrapPos();
        ImGui::End();
    }

    // --- Update a pack (docs/design.md, "Macro pack library", "Updates") ---------------------------
    // What an update would change, one row each: only what's ticked changes. The rules are PackUpdate's.

    struct PackUpdateWindow // NOLINT(clang-analyzer-optin.performance.Padding): there is one
    {
        bool Open = false, Focus = false;
        bool LooksOver = false; // Update was clicked, but the library had changed meanwhile

        PackLibrary::Pack                      Pack; // as in the list
        std::map<int, PackLibrary::PackagePtr> Versions;

        // Made again after a library change. Rows point into Versions, never into the library.
        PackUpdate::Plan Plan;
        uint64_t         Gen = ~0ull; // s_TreeGen it was made for
        double           At = -1.0;
        const void*      Lang = nullptr;
        struct Line
        {
            size_t                Top;
            std::optional<size_t> Row; // none: the folder's own line, or Text below it
            bool                  Heading;
            std::string           Text;
        };
        std::vector<Line> Lines;
    };
    PackUpdateWindow  s_PackUpdate;
    UiFont::WindowFit s_PackUpdateFit;

    constexpr char kUpdateLostPopup[] = TX("Your trash bin is off###chatmsg_updatelost");

    // Where a part of the pack goes or is, with the version it has.
    std::string PackTopText(const PackUpdate::Top& aTop)
    {
        const Node* folder = aTop.Folder ? s_Tree.Find(aTop.Folder) : nullptr;
        if (!folder)
        {
            const char* section = SectionName(aTop.Section);
            return Fmt(T("%s: a folder you don't have"), section ? section : T("Top level"));
        }
        const std::string path = FolderPath(*folder);
        return aTop.HadOld ? Fmt(T("%s (you have version %d)"), path.c_str(), aTop.From)
                           : Fmt(T("%s (you have version %d, which couldn't be fetched)"), path.c_str(), aTop.From);
    }

    void MakePackUpdateLines()
    {
        PackUpdateWindow& u = s_PackUpdate;
        u.Lang = Localization::Active();
        u.Lines.clear();
        for (size_t t = 0; t < u.Plan.Tops.size(); t++)
        {
            const PackUpdate::Top& top = u.Plan.Tops[t];
            u.Lines.push_back({t, {}, true, PackTopText(top)});
            for (size_t r = 0; r < top.Rows.size(); r++)
            {
                std::string path;
                for (const std::string& name : top.Rows[r].Path) path += (path.empty() ? "" : " > ") + name;
                if (path.empty()) path = T("The pack's folder itself");
                u.Lines.push_back({t, r, false, std::move(path)});
            }
            if (top.Rows.empty()) u.Lines.push_back({t, {}, false, T("Nothing to choose here: your macros stay as they are.")});
        }
    }

    // Walks the library, a few milliseconds for the biggest packs: only after a change, and at most every
    // kCacheRefreshSec while drawing.
    void MakePackUpdatePlan()
    {
        PackUpdateWindow& u = s_PackUpdate;
        PackUpdate::Plan plan = PackUpdate::Compare(s_Tree, u.Pack.Id, u.Pack.Version, u.Versions, s_TrashOn);
        if (u.Gen != ~0ull) PackUpdate::KeepTicks(u.Plan, plan);
        u.Plan = std::move(plan);
        u.Gen  = s_TreeGen;
        u.At   = ImGui::GetTime();
        MakePackUpdateLines();
    }

    void OpenPackUpdate(PackFetch::PackAnswer aAnswer)
    {
        s_PackUpdate          = PackUpdateWindow{};
        s_PackUpdate.Pack     = std::move(aAnswer.Pack);
        s_PackUpdate.Versions = std::move(aAnswer.Versions);
        s_PackUpdate.Open = s_PackUpdate.Focus = true;
    }

    // The library is still as the rows say. If not, the rows are made again, and only the very same ones go ahead.
    bool PackUpdateIsCurrent()
    {
        PackUpdateWindow& u = s_PackUpdate;
        if (u.Gen == s_TreeGen) return true;
        const PackUpdate::Plan shown = u.Plan;
        MakePackUpdatePlan();
        u.LooksOver = !PackUpdate::SameRows(shown, u.Plan);
        return !u.LooksOver;
    }

    // As an import does it: all or nothing, and Undo import puts the library back.
    void ApplyPackUpdate()
    {
        PackUpdateWindow& u = s_PackUpdate;
        if (s_Tree.FromNewerVersion() || !PackUpdateIsCurrent()) return;
        const std::time_t now = std::time(nullptr);
        s_UndoImport    = s_Tree.ToJson();
        s_UndoIsRestore = false;
        PackUpdate::Done done;
        try
        {
            done = PackUpdate::Apply(s_Tree, u.Plan, {u.Pack.Id, u.Pack.Version, u.Pack.Name, u.Pack.Author},
                                     Exchange::SourceNoteLine(Exchange::ESource::PackLibrary, now), MacroTree::UtcStamp(now), s_TrashOn);
        }
        catch (const std::exception&) { done.Ok = false; } // out of memory, say (SEC-025)
        if (!done.Ok)
        {
            std::vector<std::string> ignored;
            s_Tree.FromJson(*s_UndoImport, &ignored);
            ApplyHeadings();
            s_UndoImport.reset();
            s_SelectedId = 0;
            s_TrashSelId = 0;
            ShowError(Fmt(T("Clicked %s"), T("Update")), T("The pack couldn't be updated. Nothing in your library was changed."));
        }
        else
        {
            s_UndoText = Fmt(T("Updated \"%s\" to version %d. Items changed: %zu."), u.Pack.Name.c_str(), u.Pack.Version, done.Count);
            // An open box of a macro that says something else now starts again. Nothing is sent.
            for (const uint64_t id : done.Changed)
                if (const Node* n = s_Boxes.Find(id) ? s_Tree.Find(id) : nullptr) s_Boxes.Restart(id, n->Schedule, BoxNow());
        }
        s_RawForId = 0; // a replaced macro's raw text is stale
        CancelCapture();
        MarkDirty();
        s_Packs.OwnedAt  = -1.0; // its mark in the list, at once
        s_ShowMainWindow = true;
        u = PackUpdateWindow{};
    }

    struct PackRowText
    {
        const char* Text = nullptr; // translated
        ImVec4      Colour;
    };

    // What happens to a row as it's ticked now (the table in docs/design.md, "Updates").
    PackRowText WhatHappens(const PackUpdate::Row& aRow, bool aHadOld)
    {
        using PackUpdate::EKind;
        const ImVec4 grey = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
        const char* away = s_TrashOn ? T("taken out of the pack: goes to the trash bin") : T("taken out of the pack: is deleted");
        switch (aRow.Kind)
        {
        case EKind::Updated:
            return aRow.Ticked ? PackRowText{T("is updated"), kOkColor} : PackRowText{T("yours stays, without the pack's change"), grey};
        case EKind::YouChanged:
            if (aRow.Ticked) return {T("yours is replaced by the pack's"), kWarnColor};
            return {aHadOld ? T("you changed it: yours stays") : T("yours is different: it stays"), kCountNearColor};
        case EKind::New:
            return aRow.Ticked ? PackRowText{T("is added"), kOkColor}
                               : PackRowText{aHadOld ? T("new in the pack: isn't added") : T("you don't have it: isn't added"), grey};
        case EKind::YouDeleted:
            return aRow.Ticked ? PackRowText{T("is added again"), kOkColor} : PackRowText{T("you deleted it: stays gone"), grey};
        case EKind::TakenOut:
            return aRow.Ticked ? PackRowText{away, kWarnColor} : PackRowText{T("taken out of the pack: yours stays"), grey};
        case EKind::TakenOutChanged:
            return aRow.Ticked ? PackRowText{away, kWarnColor}
                               : PackRowText{T("taken out of the pack, but you changed it: yours stays"), kCountNearColor};
        case EKind::Order:
            return aRow.Ticked ? PackRowText{T("its macros get the pack's new order"), kOkColor} : PackRowText{T("its macros keep your order"), grey};
        }
        return {"", grey};
    }

    // One side of a row's tooltip: a macro's lines, a chain's note, or the order of a chain's macros.
    void PackRowSide(const char* aTitle, const Node& aNode, bool aOrder)
    {
        ImGui::TextColored(kFolderColor, "%s", aTitle);
        if (aOrder)
        {
            for (size_t i = 0; i < aNode.Children.size() && i < kPreviewLines; i++)
                ImGui::TextUnformatted((std::to_string(i + 1) + ". " + aNode.Children[i]->Name).c_str());
            if (aNode.Children.size() > kPreviewLines) ImGui::TextDisabled(T("...and %zu more"), aNode.Children.size() - kPreviewLines);
            return;
        }
        ImGui::TextDisabled(T("Where it's active: %s"), FilterSummary(aNode).c_str());
        if (aNode.IsMacro()) MacroPreviewBody(aNode);
        else if (!aNode.Note.empty()) ImGui::TextDisabled("%s", aNode.Note.c_str());
    }

    // The player's and the pack's, one below the other.
    void PackRowTooltip(const PackUpdate::Row& aRow)
    {
        const bool  order = aRow.Kind == PackUpdate::EKind::Order;
        const Node* mine  = aRow.Mine ? s_Tree.Find(aRow.Mine) : nullptr;
        ImGui::BeginTooltip();
        UiFont::PushTooltipWrap();
        if (mine) PackRowSide(T("Yours"), *mine, order);
        if (mine && aRow.Pack) ImGui::Separator();
        if (aRow.Pack) PackRowSide(T("The pack's"), *aRow.Pack, order);
        if (aRow.TakeCooldown && aRow.Pack) ImGui::TextDisabled(T("Its cooldown changes too, to %d s."), aRow.Pack->CooldownSec);
        if (aRow.TakeSchedule && aRow.Pack) ImGui::TextDisabled(T("Its schedule changes too: %s"), Schedule::Title(aRow.Pack->Schedule, s_12Hours).c_str());
        if (aRow.TakeSound && aRow.Pack)
        {
            const Sound::Choice& sound = aRow.Pack->Schedule.Sound;
            const std::string text = sound.Use == Sound::EUse::AsGeneral ? T("as in General") : Sound::PreviewText(sound, SoundList().get());
            ImGui::TextDisabled(T("Its sound changes too (%s)."), text.c_str());
        }
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }

    void DrawPackUpdateRow(PackUpdate::Top& aTop, size_t aIndex, const std::string& aText)
    {
        const PackUpdate::Row& row = aTop.Rows[aIndex];
        bool on = row.Ticked;
        if (row.TooDeep) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
        const bool clicked = ImGui::Checkbox("##on", &on) && !row.TooDeep;
        if (row.TooDeep) ImGui::PopStyleVar();
        bool hovered = ImGui::IsItemHovered();
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        if (row.Type == MacroTree::ENodeType::Folder) ImGui::TextColored(row.Chain ? kChainsColor : kFolderColor, "%s", aText.c_str());
        else ImGui::TextUnformatted(aText.c_str());
        hovered = hovered || ImGui::IsItemHovered();
        const PackRowText what = WhatHappens(row, aTop.HadOld);
        ImGui::SameLine();
        ImGui::TextColored(what.Colour, "(%s)", what.Text);
        hovered = hovered || ImGui::IsItemHovered();
        if (row.LinkFile)
            PlanFlag(T("[LINKED FILE]"), T("Yours is linked to a text file. Ticked, the update changes that file too."));
        if (row.TooDeep) PlanFlag(T("[TOO DEEP]"), T("It can't be added: folders would be nested more than 6 deep.\n"
                                                     "Move the pack's folder up to get it."));
        if (hovered) PackRowTooltip(row);
        if (clicked) PackUpdate::SetTick(aTop, aIndex, on); // last: it changes rows
    }

    // With the trash bin off, before anything of the player's is lost.
    void DrawUpdateLostPopup()
    {
        ImGui::SetNextWindowSize(ImVec2(Px(500.0f), 0.0f), ImGuiCond_Always);
        if (!ImGui::BeginPopupModal(T(kUpdateLostPopup), nullptr, ImGuiWindowFlags_NoResize)) return;
        const std::vector<std::string> lost = PackUpdate::Lost(s_PackUpdate.Plan);
        if (lost.empty() || s_TrashOn) // the library changed meanwhile
        {
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            return;
        }
        constexpr size_t kNamesShown = 10;
        std::string names;
        for (size_t i = 0; i < lost.size() && i < kNamesShown; i++) names += (names.empty() ? "" : ", ") + lost[i];
        if (lost.size() > kNamesShown) names += " " + Fmt(T("...and %zu more"), lost.size() - kNamesShown);
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextWrapped(T("Your trash bin is off. %zu item(s) will be replaced or deleted for good: %s."), lost.size(), names.c_str());
        UiFont::Row row;
        int act = 0;
        if (ImGui::Button(T("Turn on the trash bin and update"))) act = 1;
        row.Next(UiFont::ButtonWidth(T("Update without it")));
        if (ImGui::Button(T("Update without it"))) act = 2;
        row.Next(UiFont::ButtonWidth(T("Cancel")));
        if (ImGui::Button(T("Cancel"))) act = 3;
        ImGui::PopTextWrapPos();
        if (act != 0) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
        if (act == 1)
        {
            s_TrashOn = true;
            if (!Storage::SaveSetting(kTrashSetting, s_TrashOn)) LogF(LOGL_WARNING, "The trash bin setting couldn't be saved.");
        }
        if (act == 1 || act == 2) ApplyPackUpdate();
    }

    void DrawPackUpdateWindow()
    {
        PackUpdateWindow& u = s_PackUpdate;
        if (!u.Open) return;
        const double now = ImGui::GetTime();
        if (u.Gen == ~0ull || (u.Gen != s_TreeGen && (now < u.At || now - u.At >= kCacheRefreshSec))) MakePackUpdatePlan();
        else if (u.Lang != Localization::Active()) MakePackUpdateLines();
        UiFont::BeforeBegin(s_PackUpdateFit, ImVec2(660.0f, 480.0f), ImVec2(460.0f, 320.0f));
        if (u.Focus)
        {
            ImGui::SetNextWindowFocus();
            u.Focus = false;
        }
        const bool shown = ImGui::Begin(T("Update a pack###chatmsg_packupdate"), &u.Open, ImGuiWindowFlags_NoCollapse);
        UiFont::AfterBegin(s_PackUpdateFit);
        if (!u.Open) u = PackUpdateWindow{};
        if (!shown || !u.Open)
        {
            ImGui::End();
            return;
        }
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextUnformatted(Fmt(T("%s: update to version %d"), u.Pack.Name.c_str(), u.Pack.Version).c_str());
        if (u.Plan.Tops.empty()) // deleted, or updated in another way
        {
            ImGui::TextUnformatted(T("No folder in your library has an older version of this pack any more."));
            if (ImGui::Button(T("Close"))) u = PackUpdateWindow{};
            ImGui::PopTextWrapPos();
            ImGui::End();
            return;
        }
        ImGui::TextUnformatted(T("Only what's ticked changes. Your hotkeys, favourites, names, colours and places always stay as they are. "
                                 "Point at a row to compare yours with the pack's."));
        if (std::any_of(u.Plan.Tops.begin(), u.Plan.Tops.end(), [](const PackUpdate::Top& t) { return !t.HadOld; }))
            ImGui::TextColored(kWarnColor, "%s", T("A version you have couldn't be fetched again, so it isn't known what you changed there. "
                                                   "Nothing in it is ticked: tick what you want from the new version."));
        if (u.LooksOver)
            ImGui::TextColored(kWarnColor, "%s", T("Your library changed meanwhile, and so did this list. Check it, then click Update again."));

        const bool readOnly = s_Tree.FromNewerVersion();
        const float footer  = ImGui::GetFrameHeightWithSpacing() + ImGui::GetStyle().ItemSpacing.y;
        ImGui::BeginChild("##update", ImVec2(0.0f, std::max(ImGui::GetContentRegionAvail().y - footer, ImGui::GetFrameHeightWithSpacing() * 4.0f)), true,
                          ImGuiWindowFlags_HorizontalScrollbar);
        ImGui::PushTextWrapPos(-1.0f); // one line per text: the clipper needs rows of one height
        ImGuiListClipper clip;
        clip.Begin(static_cast<int>(u.Lines.size()), ImGui::GetFrameHeightWithSpacing());
        while (clip.Step())
            for (int i = clip.DisplayStart; i < clip.DisplayEnd; ++i)
            {
                const PackUpdateWindow::Line& line = u.Lines[static_cast<size_t>(i)];
                ImGui::PushID(i);
                if (line.Row) DrawPackUpdateRow(u.Plan.Tops[line.Top], *line.Row, line.Text);
                else
                {
                    ImGui::AlignTextToFramePadding();
                    if (line.Heading) ImGui::TextColored(kFolderColor, "%s", line.Text.c_str());
                    else ImGui::TextDisabled("%s", line.Text.c_str());
                }
                ImGui::PopID();
            }
        ImGui::PopTextWrapPos();
        ImGui::EndChild();

        if (readOnly) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
        const bool update = ImGui::Button(T("Update")) && !readOnly;
        if (readOnly) ImGui::PopStyleVar();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", readOnly ? T("Your macros were saved by a newer version of the addon, so they're read-only here. Update the addon first.")
                                             : T("Changes what's ticked. The folders then have the new version, also with nothing ticked,\n"
                                                 "so the same update isn't offered again."));
        ImGui::SameLine();
        const bool cancel = ImGui::Button(T("Cancel"));
        if (update && PackUpdateIsCurrent())
        {
            if (!s_TrashOn && !PackUpdate::Lost(u.Plan).empty()) ImGui::OpenPopup(kUpdateLostPopup);
            else ApplyPackUpdate();
        }
        DrawUpdateLostPopup();
        if (cancel) u = PackUpdateWindow{};
        ImGui::PopTextWrapPos();
        ImGui::End();
    }

    // The gear picture (IDB_GEAR, white), which Nexus loads in the background after AddonLoad.
    // Looked up at most twice a second and only until it's there (about 30 s at most), so the
    // render thread doesn't ask Nexus' texture list every frame (docs/performance.md).
    Texture_t* s_GearTexture  = nullptr;
    double     s_GearNextTry  = 0.0;
    int        s_GearTries    = 0;
    constexpr int kGearMaxTries = 60;

    const Texture_t* GearTexture()
    {
        if (!s_GearTexture && s_GearTries < kGearMaxTries && ImGui::GetTime() >= s_GearNextTry)
        {
            ++s_GearTries;
            s_GearNextTry = ImGui::GetTime() + 0.5;
            s_GearTexture = g_Api->Textures_Get(Ui::kGearTextureId);
        }
        return s_GearTexture && s_GearTexture->Resource ? s_GearTexture : nullptr;
    }

    // The settings gear, a button the height of a frame: the gear picture tinted with the text
    // colour. Until Nexus has loaded it (or if it couldn't), a gear drawn from shapes instead, so
    // the button is never missing (the drawn one looked like a sun in game, 2026-11-30).
    bool GearButton(const char* aId)
    {
        const float h = ImGui::GetFrameHeight();
        const bool clicked = ImGui::InvisibleButton(aId, ImVec2(h, h));
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImU32 bg = ImGui::GetColorU32(ImGui::IsItemActive() ? ImGuiCol_ButtonActive
                                            : ImGui::IsItemHovered() ? ImGuiCol_ButtonHovered : ImGuiCol_Button);
        const ImU32 fg = ImGui::GetColorU32(ImGuiCol_Text);
        dl->AddRectFilled(min, max, bg, ImGui::GetStyle().FrameRounding);
        if (const Texture_t* tex = GearTexture())
        {
            const float pad = std::floor(h * 0.12f);
            dl->AddImage(tex->Resource, ImVec2(min.x + pad, min.y + pad), ImVec2(max.x - pad, max.y - pad),
                         ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), fg);
            return clicked;
        }
        const ImVec2 c((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f);
        const float outer = h * 0.40f, body = h * 0.28f, hole = h * 0.12f;
        constexpr int   kTeeth = 8;
        constexpr float kPi    = 3.14159265f;
        for (int i = 0; i < kTeeth; ++i)
        {
            const float a = 2.0f * kPi * static_cast<float>(i) / kTeeth;
            const float w = kPi / kTeeth * 0.45f; // half the tooth's angle
            const ImVec2 p1(c.x + std::cos(a - w) * body, c.y + std::sin(a - w) * body);
            const ImVec2 p2(c.x + std::cos(a - w * 0.7f) * outer, c.y + std::sin(a - w * 0.7f) * outer);
            const ImVec2 p3(c.x + std::cos(a + w * 0.7f) * outer, c.y + std::sin(a + w * 0.7f) * outer);
            const ImVec2 p4(c.x + std::cos(a + w) * body, c.y + std::sin(a + w) * body);
            dl->AddQuadFilled(p1, p2, p3, p4, fg);
        }
        dl->AddCircleFilled(c, body, fg, 20);
        dl->AddCircleFilled(c, hole, bg, 12);
        return clicked;
    }

    // --- The New button (docs/design.md, "The New button") ---------------------------------------
    // One "New" button with a menu: Macro and Folder do what the old New macro and New folder
    // buttons did (the new item goes into the selected folder, the selected macro's folder, or the
    // top level); Button opens the picker below; Chained macro makes a chain, Scheduled macro a macro
    // in Scheduled. Not behind Advanced options.

    // The button: "New" and a down arrow, drawn (the fonts may not have a "v" arrow glyph).
    bool NewMenuButton()
    {
        const char* label = T("New");
        const ImGuiStyle& st = ImGui::GetStyle();
        const float textW = ImGui::CalcTextSize(label).x;
        const float arrow = ImGui::GetFontSize();
        const ImVec2 size(st.FramePadding.x * 2.0f + textW + st.ItemInnerSpacing.x + arrow, ImGui::GetFrameHeight());
        const bool clicked = ImGui::Button("##new_menu", size);
        const ImVec2 min = ImGui::GetItemRectMin();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImU32 col = ImGui::GetColorU32(ImGuiCol_Text);
        dl->AddText(ImVec2(min.x + st.FramePadding.x, min.y + st.FramePadding.y), col, label);
        ImGui::RenderArrow(dl, ImVec2(min.x + st.FramePadding.x + textW + st.ItemInnerSpacing.x, min.y + st.FramePadding.y),
                           col, ImGuiDir_Down, 1.0f);
        return clicked;
    }

    // New > Button: a search box above the library's folders and macros (every folder open, the
    // trash bin left out; ButtonPicker::Build). Its rows are built when it opens, when the search
    // text, the library or the language changes, and every kCacheRefreshSec: never a walk of the
    // library per frame. A pick does what its "Show a button on the screen" box does
    // (SetScreenButton), or shows the buttons again if it already has one, then selects it.
    constexpr const char* kButtonPickerPopup = "##button_picker";
    struct ButtonPickerState
    {
        int                            Focus = 0; // above 0: the search box gets the keyboard (FocusNextBox)
        std::string                    Query;
        bool                           Valid = false; // the rows below are for these:
        std::string                    BuiltFor;
        uint64_t                       Gen   = 0;
        const void*                    Lang  = nullptr;
        double                         At    = 0.0;
        Search::Result                 Found;
        std::vector<ButtonPicker::Row> Rows;
    };
    ButtonPickerState s_Picker;

    void OpenButtonPicker()
    {
        s_Picker       = ButtonPickerState{};
        s_Picker.Focus = kFocusTries;
        ImGui::OpenPopup(kButtonPickerPopup);
    }

    void UpdateButtonPickerRows()
    {
        ButtonPickerState& p = s_Picker;
        const double now = ImGui::GetTime();
        if (p.Valid && p.BuiltFor == p.Query && p.Gen == s_TreeGen && p.Lang == Localization::Active() && now >= p.At &&
            now - p.At < kCacheRefreshSec)
            return;
        p.Valid    = true;
        p.BuiltFor = p.Query;
        p.Gen      = s_TreeGen;
        p.Lang     = Localization::Active();
        p.At       = now;
        RunSearch(p.Query, Search::Where{}, p.Found, true); // the chains too
        ButtonPicker::Build(s_Tree.Root(), p.Found, p.Rows);
        ButtonPicker::AddChains(s_Tree.Chains(), p.Found, p.Rows);
        ButtonPicker::AddScheduled(s_Tree.Scheduled(), s_Tree.ScheduleChains(), p.Found, p.Rows);
    }

    // A pick in the picker (after the list is drawn: never while drawing it).
    void PickForButton(uint64_t aId)
    {
        const Node* n = s_Tree.Find(aId);
        if (!n) return;
        if (InScheduled(*n) || n->IsSeries()) // no button: its box is opened, which never sends
        {
            OpenBox(*n, n->IsSeries() ? T("Picked a schedule chain under New > Button") : T("Picked a scheduled macro under New > Button"));
            s_OpenInLibraryId = aId;
            return;
        }
        switch (ButtonPicker::Decide(s_Buttons.IsShown(aId), s_ButtonsAllShown))
        {
        case ButtonPicker::EPick::Tick:    SetScreenButton(*n, true, T("Picked a macro or folder under New > Button")); break;
        case ButtonPicker::EPick::ShowAll: SetScreenButtonsShown(true); break;
        case ButtonPicker::EPick::Nothing: break;
        }
        s_OpenInLibraryId = aId; // selected before the library draws next, its folders opened
    }

    void DrawButtonPicker()
    {
        if (!ImGui::BeginPopup(kButtonPickerPopup))
        {
            if (s_Picker.Valid) s_Picker = ButtonPickerState{}; // closed: let the list go
            return;
        }
        const ImGuiStyle& st = ImGui::GetStyle();
        const float width = Px(320.0f);
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
        ImGui::TextUnformatted(T("Put a button on the screen for:"));
        if (!s_ButtonsAllShown)
            ImGui::TextDisabled("%s", T("On-screen buttons are hidden now. Picking one shows them again."));
        FocusNextBox("##button_picker_search", s_Picker.Focus);
        ImGui::SetNextItemWidth(width);
        // Escape in the box clears it, as in the library's search box; Escape elsewhere closes. Its
        // text is noted first: ImGui puts back what the box held when it was clicked on Escape.
        const bool hadText = !s_Picker.Query.empty();
        InputString("##button_picker_search", T("Search"), s_Picker.Query);
        const bool escape  = ImGui::IsKeyPressed(ImGui::GetKeyIndex(ImGuiKey_Escape), false);
        bool       cleared = false;
        if (escape && ImGui::IsItemDeactivated() && (hadText || !s_Picker.Query.empty()))
        {
            s_Picker.Query.clear();
            cleared = true;
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", T("Finds folders and macros as the library's search box does: by name, the text of\n"
                                      "their lines, a whisper's recipient, their hotkey or note."));
        UpdateButtonPickerRows();
        const std::vector<ButtonPicker::Row>& rows = s_Picker.Rows;

        uint64_t picked = 0;
        ImGui::BeginChild("##button_picker_rows", ImVec2(width, Px(280.0f)), true, ImGuiWindowFlags_HorizontalScrollbar);
        ImGui::PushTextWrapPos(-1.0f); // one line per row: the clipper needs rows of one height
        if (rows.empty())
            ImGui::TextDisabled("%s", Search::Trim(s_Picker.Query).empty() ? T("Your library is empty. Make a macro or a folder first.")
                                                                           : T("Nothing matches."));
        const char* hasButton = T("has a button");
        ImGuiListClipper clip;
        clip.Begin(static_cast<int>(rows.size()));
        while (clip.Step())
            for (int i = clip.DisplayStart; i < clip.DisplayEnd; ++i)
            {
                const ButtonPicker::Row& r = rows[static_cast<size_t>(i)];
                if (r.Heading) // "Chains" or "Scheduled": not a pick
                {
                    ImGui::TextColored(r.Scheduled ? kScheduledColor : kChainsColor, "%s", r.Scheduled ? T("Scheduled") : T("Chains"));
                    continue;
                }
                if (!r.Pickable) // a folder of chains or scheduled macros: it only groups them
                {
                    const float in = Px(16.0f) * static_cast<float>(r.Depth);
                    if (in > 0.0f) ImGui::Indent(in);
                    const FolderColours::Entry* e = FolderColours::Find(r.Colour);
                    ImGui::TextColored(e ? ImVec4(e->R, e->G, e->B, kDimAlpha) : ImVec4(kFolderColor.x, kFolderColor.y, kFolderColor.z, kDimAlpha),
                                       "%s", r.Name.c_str());
                    if (in > 0.0f) ImGui::Unindent(in);
                    continue;
                }
                const bool has = r.Scheduled ? s_Boxes.Find(r.Id) != nullptr : s_Buttons.IsShown(r.Id);
                ImGui::PushID(i);
                const float indent = Px(16.0f) * static_cast<float>(r.Depth);
                if (indent > 0.0f) ImGui::Indent(indent);
                // The name is drawn as text, so a "##" in it shows as typed.
                const ImVec2 at = ImGui::GetCursorPos();
                if (ImGui::Selectable("##row", false)) picked = r.Id;
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s", r.Series    ? (has ? T("Its box is open. Picking it points the box out and selects the schedule chain.")
                                                               : T("Opens this schedule chain's box on the screen, as its Open box button\n"
                                                                   "does, and selects it. Nothing is sent."))
                                                : r.Scheduled ? (has ? T("Its box is open. Picking it points the box out and selects the macro.")
                                                               : T("Opens this macro's box on the screen, as its Open box button does,\n"
                                                                   "and selects it. Nothing is sent."))
                                                : has ? (s_ButtonsAllShown ? T("It has a button on the screen already. Picking it selects it in the library.")
                                                                     : T("It has a button already. Picking it shows the on-screen buttons again\n"
                                                                         "and selects it in the library."))
                                                : r.Chain ? T("Puts this chain's window on the screen, as its\n"
                                                              "\"Show a button on the screen\" box does, and selects it.")
                                                : r.Folder ? T("Puts a button for this folder on the screen, as its\n"
                                                               "\"Show a button on the screen\" box does, and selects it.")
                                                           : T("Puts a button for this macro on the screen, as its\n"
                                                               "\"Show a button on the screen\" box does, and selects it."));
                ImGui::SetCursorPos(at);
                if (r.Match)
                {
                    const ImVec2 min = ImGui::GetCursorScreenPos();
                    const ImVec2 size = ImGui::CalcTextSize(r.Name.c_str());
                    ImGui::GetWindowDrawList()->AddRectFilled(min, ImVec2(min.x + size.x, min.y + size.y), kSearchHighlight);
                }
                if (r.Folder || r.Chain || r.Series)
                {
                    const FolderColours::Entry* e = FolderColours::Find(r.Colour);
                    ImGui::TextColored(e ? ImVec4(e->R, e->G, e->B, 1.0f) : kFolderColor, "%s", r.Name.c_str());
                    if (r.Chain || r.Series)
                    {
                        ImGui::SameLine(0.0f, st.ItemSpacing.x * 2.0f);
                        ImGui::TextDisabled("%s", r.Series ? T("(schedule chain)") : T("(chain)"));
                    }
                }
                else ImGui::TextUnformatted(r.Name.c_str());
                if (has)
                {
                    ImGui::SameLine(0.0f, st.ItemSpacing.x * 2.0f);
                    ImGui::TextDisabled("(%s)", r.Scheduled ? T("box open") : hasButton);
                }
                if (indent > 0.0f) ImGui::Unindent(indent);
                ImGui::PopID();
            }
        ImGui::PopTextWrapPos();
        ImGui::EndChild();
        if (ImGui::Button(T("Cancel"))) ImGui::CloseCurrentPopup();
        if (escape && !cleared && ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows))
            ImGui::CloseCurrentPopup();
        if (picked) ImGui::CloseCurrentPopup();
        ImGui::PopTextWrapPos();
        ImGui::EndPopup();
        if (picked) PickForButton(picked);
    }

    void DrawToolbar()
    {
        Node& into = InsertParent(false);   // where New > Folder goes
        Node& intoMacro = InsertParent(true); // and New > Macro (a chain, when one or its macro is selected)
        const bool canNest = into.Parent == nullptr || Tree::FolderLevel(into) < kMaxFolderDepth;
        UiFont::Row row; // buttons that don't fit continue on the next line
        // New: its menu's picks are acted on after the menu ends, so the name pop-up and the
        // picker open at the library window's level (never from inside another pop-up).
        if (NewMenuButton()) ImGui::OpenPopup("##new_menu");
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", T("Make a macro or a folder (it goes into the folder that's selected),\n"
                                      "or put a button on the screen for one you have."));
        enum class ENew { None, Macro, Folder, Button, Chain, Scheduled, Series };
        ENew pick = ENew::None;
        if (ImGui::BeginPopup("##new_menu"))
        {
            if (ImGui::MenuItem(T("Macro"))) pick = ENew::Macro;
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", T("A new macro in the folder that's selected (or the selected macro's folder),\n"
                                          "else at the top level."));
            if (ImGui::MenuItem(T("Folder"))) pick = ENew::Folder;
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", T("A new folder in the folder that's selected (or the selected macro's folder),\n"
                                          "else at the top level."));
            if (ImGui::MenuItem(T("Button"))) pick = ENew::Button;
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", T("Puts a button on the screen for one of your macros or folders."));
            if (ImGui::MenuItem(T("Chained macro"))) pick = ENew::Chain;
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", T("A new chain: macros sent one at a time, in order, from one button.\n"
                                          "It goes into the folder of chains that's selected, else at the top of Chains."));
            if (ImGui::MenuItem(T("Scheduled macro"))) pick = ENew::Scheduled;
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", T("A new macro with times: a box on the screen reminds you, and your click sends it.\n"
                                          "It goes into the folder of Scheduled that's selected, else at the top of Scheduled."));
            if (ImGui::MenuItem(T("Schedule chain"))) pick = ENew::Series;
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", T("One event made of stages, each with a message, a timer and a count: one box follows them all.\n"
                                          "It goes into the folder of Schedule Chains that's selected, else at the top of Schedule Chains."));
            ImGui::EndPopup();
        }
        switch (pick)
        {
        case ENew::Macro: OpenNamePopup(ENameMode::NewMacro, intoMacro.Id); break;
        case ENew::Folder:
            if (canNest) OpenNamePopup(ENameMode::NewFolder, into.Id);
            else ShowError(Fmt(T("Clicked New > Folder with \"%s\" selected"), into.Name.c_str()),
                           Fmt(T("Folders can be nested at most %d levels deep."), static_cast<int>(kMaxFolderDepth)));
            break;
        case ENew::Button: OpenButtonPicker(); break;
        case ENew::Chain:
        {
            // The selected folder of chains (or the one holding the selected chain or its macro), else Chains' top.
            Node* sel = s_Tree.Find(s_SelectedId);
            Node& at = sel && InChains(*sel) ? into : s_Tree.Chains();
            if (&at == &s_Tree.Chains() || Tree::FolderLevel(at) < kMaxFolderDepth) OpenNamePopup(ENameMode::NewChain, at.Id);
            else ShowError(Fmt(T("Clicked New > Chained macro with \"%s\" selected"), at.Name.c_str()),
                           Fmt(T("Folders can be nested at most %d levels deep."), static_cast<int>(kMaxFolderDepth)));
            break;
        }
        case ENew::Scheduled:
        {
            const Node* sel = s_Tree.Find(s_SelectedId);
            OpenNamePopup(ENameMode::NewMacro, sel && InScheduled(*sel) ? intoMacro.Id : kScheduledNodeId);
            break;
        }
        case ENew::Series:
        {
            const Node* sel = s_Tree.Find(s_SelectedId);
            const Node& at  = sel && InScheduleChains(*sel) ? into : s_Tree.ScheduleChains();
            if (Tree::FolderLevel(at) < kMaxFolderDepth) OpenNamePopup(ENameMode::NewSeries, at.Id);
            else ShowError(Fmt(T("Clicked New > Schedule chain with \"%s\" selected"), at.Name.c_str()),
                           Fmt(T("Folders can be nested at most %d levels deep."), static_cast<int>(kMaxFolderDepth)));
            break;
        }
        case ENew::None:   break;
        }
        DrawButtonPicker();
        // A wider gap starts the next group (making, the view, sharing, settings), unless it wraps.
        const auto nextGroup = [&row](float aWidth)
        {
            const float gap = UiFont::Px(10.0f);
            row.Next(aWidth + gap);
            if (ImGui::GetCursorPosX() > ImGui::GetStyle().WindowPadding.x + 1.0f)
                ImGui::SameLine(0.0f, ImGui::GetStyle().ItemSpacing.x + gap);
        };
        nextGroup(UiFont::ButtonWidth(T("Expand all")));
        if (ImGui::Button(T("Expand all")))   s_Pending = {EAction::ExpandAll, 0, 0, EDrop::Into, 0, ENameMode::NewFolder, true};
        row.Next(UiFont::ButtonWidth(T("Collapse all")));
        if (ImGui::Button(T("Collapse all"))) s_Pending = {EAction::ExpandAll, 0, 0, EDrop::Into, 0, ENameMode::NewFolder, false};
        if (s_ManualSort) // sorted already otherwise: no button that does nothing
        {
            row.Next(UiFont::ButtonWidth(T("Sort A-Z")));
            if (ImGui::Button(T("Sort A-Z"))) s_SortAsk = ESortAsk::SortAll; // asks first (DrawSortAskWindow)
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(T("Sorts every folder: folders first, then macros, each A-Z."));
        }
        // Get packs: the same as the first item of the menu beside it.
        nextGroup(UiFont::ButtonWidth(T("Get packs")));
        if (ImGui::Button(T("Get packs"))) OpenPacks();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", T("Find ready-made macros and chains in the macro pack library.\n"
                                      "Opening it downloads the library's list."));
        // Import and export share one menu (the text size is in Settings > Text and language).
        row.Next(UiFont::ButtonWidth(T("Import and export")));
        if (ImGui::Button(T("Import and export"))) ImGui::OpenPopup("##import_export");
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(T("Share macros with other players, or bring theirs in."));
        if (ImGui::BeginPopup("##import_export"))
        {
            if (ImGui::MenuItem(T("Get packs..."))) OpenPacks();
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", T("Find ready-made macros and chains in the macro pack library.\n"
                                          "Opening it downloads the library's list."));
            if (ImGui::MenuItem(T("Import..."))) OpenImport(InsertFolder().Parent ? InsertFolder().Id : 0);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip(T("Import exported macros or .txt files,\nor a whole library (macros.json) someone sent you."));
            if (ImGui::MenuItem(T("Export all")))
            {
                if (LibraryEmpty())
                    ShowError(T("Clicked Export all"), T("There's nothing to export yet."));
                else ExportToFile(TopLevelNodes(), "Chat Messages library", false);
            }
            if (ImGui::IsItemHovered())
            {
                const std::string note = TrashNotExportedText();
                ImGui::SetTooltip(T("Saves your whole library to the exports folder.\nRight-click a folder or macro to export just that.%s%s"),
                                  note.empty() ? "" : "\n", note.c_str());
            }
            if (ImGui::MenuItem(T("Export some...")))
                OpenExport(s_SelectedId ? s_Tree.Find(s_SelectedId) : nullptr); // the selected item starts ticked
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip(T("Tick the folders and macros you want, and save them in one file."));
            if (ImGui::MenuItem(T("Exports folder"))) OpenFolderOrError(Storage::ExportsDir(), T("Exports folder"));
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip(T("Opens <GW2>\\addons\\GW2_Chat_Messages\\exports\\, where exports are saved."));
            ImGui::EndPopup();
        }
        nextGroup(UiFont::ButtonWidth(T("Send log")));
        if (ImGui::Button(T("Send log"))) OpenSendLog();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Your last sends and what happened to each: sent, or why not."));
        // Help (?): links to the forms, the wiki and the Discord post, for everyone (not behind Advanced options).
        row.Next(ImGui::GetFrameHeight());
        if (ImGui::Button("?##help_menu", ImVec2(ImGui::GetFrameHeight(), 0.0f))) ImGui::OpenPopup("##help_menu");
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Help: report a problem, suggest a feature, read the FAQ and the wiki, or open the Discord post."));
        if (ImGui::BeginPopup("##help_menu"))
        {
            const auto link = [](const char* aLabel, const char* aUrl, const char* aWhat)
            {
                if (ImGui::MenuItem(aLabel)) OpenWebPageOrError(aUrl, aLabel);
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s\n%s", aWhat, aUrl);
            };
            if (ImGui::MenuItem(T("Report a problem"))) OpenReportForm(ReportForm::EKind::Bug, false);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", T("Opens a form here in the game. The addon fills in what it knows,\nand you send it on GitHub in your browser."));
            if (ImGui::MenuItem(T("Suggest a feature"))) OpenReportForm(ReportForm::EKind::Idea, false);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", T("Opens a form here in the game for your idea.\nYou send it on GitHub in your browser."));
            link(T("FAQ"), kFaqUrl, T("Opens the wiki's FAQ in your browser:"));
            link(T("Wiki"), kWikiUrl, T("Opens the wiki's home page in your browser:"));
            link(T("Discord Post"), kDiscordPostUrl,
                 T("Opens this addon's Community Addons post on the Raidcore Discord\n"
                   "in your browser. You need to be signed in and in that server:"));
            ImGui::EndPopup();
        }
        row.Next(ImGui::GetFrameHeight());
        if (GearButton("##settings_gear")) OpenSettingsWindow(!s_ShowSettings);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(T("Settings: the same as this addon's page in Nexus > Options."));
        ImGui::TextDisabled(T("New items go into: %s"), FolderName(into).c_str());
    }

    void DrawMessages()
    {
        if (s_SaveFailed) // stays until a save works (the error window said why)
            ImGui::TextColored(kErrorColor, T("Your macros couldn't be saved. Check the Nexus log. Retrying..."));
        if (s_Tree.FromNewerVersion()) // stays: the file is never saved over (Storage::SaveMacros)
            ImGui::TextColored(kWarnColor, T("Read-only: your macros were saved by a newer version of the addon. "
                                             "You can send them, but changes aren't saved. Update the addon to edit them."));
        if (!s_Status.empty() && ImGui::GetTime() < s_StatusUntil)
        {
            ImGui::TextWrapped("%s", s_Status.c_str());
            if (s_StatusExport && ImGui::SmallButton(T("Open exports folder"))) OpenFolderOrError(Storage::ExportsDir(), T("Open exports folder"));
        }
        DrawUndoImport();
    }

    // The search box at the top of the tree pane, aWidth wide (with its x button).
    void DrawSearchBox(float aWidth)
    {
        const bool hasText = s_SearchBuf[0] != '\0';
        const float clearW = hasText ? UiFont::ButtonWidth(T("x##search")) + ImGui::GetStyle().ItemSpacing.x : 0.0f;
        if (s_SearchFocus)
        {
            ImGui::SetKeyboardFocusHere();
            s_SearchFocus = false;
        }
        ImGui::SetNextItemWidth(std::max(aWidth - clearW, Px(60.0f)));
        ForgetOldUndo("##search", s_SearchBuf);
        ImGui::InputTextWithHint("##search", T("Search (Ctrl+F)"), s_SearchBuf, sizeof(s_SearchBuf));
        // Escape leaves the box; it also clears it.
        if (ImGui::IsItemDeactivated() && ImGui::IsKeyPressed(ImGui::GetKeyIndex(ImGuiKey_Escape), false)) s_SearchBuf[0] = '\0';
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip(T("Finds folders and macros by name, by the text of their lines, a whisper's\n"
                              "recipient, their hotkey (e.g. ctrl+f1) or their note.\n"
                              "Case and accents don't matter.\n"
                              "While searching, dragging and Move up/down are off."));
        if (hasText)
        {
            ImGui::SameLine();
            if (ImGui::Button(T("x##search"))) s_SearchBuf[0] = '\0';
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(T("Clear the search (or press Escape in the box)."));
        }
    }

    // Works out the search when its text, the filter, where you are, the library or the language
    // changed (and twice a second anyway), not every frame: it folds every name and line. The
    // tree's row labels are built again with it. A selected item that's no longer shown is
    // unselected.
    void UpdateSearch()
    {
        const Here here = WhereAmI();
        const double now = ImGui::GetTime();
        SearchCache& c = s_SearchCache;
        const bool same = c.Valid && c.Query == s_SearchBuf && c.ActiveOnly == s_ActiveOnly && c.Mode == here.Mode &&
                          c.MapId == here.MapId && c.Gen == s_TreeGen && c.Lang == Localization::Active() &&
                          now >= c.At && now - c.At < kCacheRefreshSec;
        if (!same)
        {
            Search::Where where;
            where.ActiveOnly = s_ActiveOnly;
            where.Mode       = here.Mode;
            where.MapId      = here.MapId;
            RunSearch(s_SearchBuf, where, s_Search, true); // chains' and scheduled macros are found too, under Chains and Scheduled
            c.Valid      = true;
            c.Query      = s_SearchBuf;
            c.ActiveOnly = s_ActiveOnly;
            c.Mode       = here.Mode;
            c.MapId      = here.MapId;
            c.Gen        = s_TreeGen;
            c.Lang       = Localization::Active();
            c.At         = now;
            s_RowLabels.clear();
        }
        if (s_Search.Active && s_SelectedId && !s_Search.Shows(s_SelectedId)) s_SelectedId = 0;
    }

    // The filter checkbox says where "here" is: "Only active in WvW on Eternal Battlegrounds (38)".
    std::string ActiveOnlyLabel()
    {
        const Here h = WhereAmI();
        if (h.Mode == GM_None) return T("Only active here (no game mode right now: only macros active everywhere)");
        return Fmt(T("Only active in %s on %s"), ModeName(h.Mode), (h.MapId ? MapNames::Label(h.MapId) : std::string(T("this map"))).c_str());
    }

    // At the top of the tree pane: the filter checkbox and what the search and filter found.
    void DrawSearchSummary()
    {
        if (ImGui::Checkbox(ActiveOnlyLabel().c_str(), &s_ActiveOnly))
        {
            if (!Storage::SaveSetting(kActiveOnlySetting, s_ActiveOnly)) LogF(LOGL_WARNING, "The \"only active here\" setting couldn't be saved.");
            UpdateSearch(); // this frame's tree already uses the new choice
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip(T("Shows only the macros your hotkeys, the quick menu and on-screen buttons\n"
                              "would use where you are now (see \"Where it's active\" in the editor).\n"
                              "It follows you as you change maps.\n"
                              "While it's on, dragging and Move up/down are off."));
        if (LibraryEmpty() || !s_Search.Active) return;
        const std::string text = Search::Trim(s_SearchBuf);
        if (!text.empty())
        {
            if (s_Search.Visible.empty())
                ImGui::TextDisabled(s_ActiveOnly ? T("Nothing active here matches \"%s\".") : T("Nothing matches \"%s\"."), text.c_str());
            else if (s_ActiveOnly)
                ImGui::TextDisabled(T("Found: %zu folder(s), %zu macro(s), active here"), s_Search.FolderMatches, s_Search.MacroMatches);
            else
                ImGui::TextDisabled(T("Found: %zu folder(s), %zu macro(s)"), s_Search.FolderMatches, s_Search.MacroMatches);
        }
        else if (s_Search.Visible.empty()) ImGui::TextDisabled(T("No macros are active here."));
        else ImGui::TextDisabled(T("%zu macro(s) active here"), s_Search.ShownMacros);
    }

    void DrawMainWindow()
    {
        std::fill(std::begin(s_TourSeen), std::end(s_TourSeen), false); // marked again while drawing
        UiFont::BeforeBegin(s_MainFit, ImVec2(820.0f, 500.0f), ImVec2(560.0f, 300.0f));
        const bool shown = ImGui::Begin(Ui::kMainWindowName, &s_ShowMainWindow, ImGuiWindowFlags_NoCollapse);
        UiFont::AfterBegin(s_MainFit);
        if (!shown)
        {
            ImGui::End();
            return;
        }
        ImGui::PushTextWrapPos(0.0f); // long text wraps at the window's edge

        // Ctrl+F anywhere in the library window puts the cursor in the search box.
        const ImGuiIO& io = ImGui::GetIO();
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && io.KeyCtrl && !io.KeyAlt &&
            ImGui::IsKeyPressed('F', false))
            s_SearchFocus = true;

        DrawMessages();
        ImGui::BeginGroup();
        DrawToolbar();
        ImGui::EndGroup();
        TourMark(Welcome::ETarget::Toolbar);
        ImGui::Separator();

        // Both panes scroll sideways too, for long names and rows that can't wrap.
        // The search box sits above the tree; the group keeps the details pane level with it.
        const float treeWidth = ImGui::GetContentRegionAvail().x * 0.38f;
        UpdateSearch();
        ImGui::BeginGroup();
        ImGui::BeginGroup();
        DrawSearchBox(treeWidth);
        ImGui::EndGroup();
        TourMark(Welcome::ETarget::Search);
        ImGui::BeginChild("##tree", ImVec2(treeWidth, 0.0f), true, ImGuiWindowFlags_HorizontalScrollbar);
        ImGui::PushTextWrapPos(0.0f);
        DrawSearchSummary();
        if (LibraryEmpty())
        {
            ImGui::TextWrapped(T("No macros yet. Click New, then Macro, or add the example macros in Settings."));
        }
        DrawTree();
        ImGui::PopTextWrapPos();
        ImGui::EndChild();
        TourMark(Welcome::ETarget::Tree);
        ImGui::EndGroup();

        ImGui::SameLine();
        ImGui::BeginChild("##details", ImVec2(0.0f, 0.0f), true, ImGuiWindowFlags_HorizontalScrollbar);
        UiFont::PushPaneWrap();
        DrawDetails();
        ImGui::PopTextWrapPos();
        ImGui::EndChild();

        ApplyPending();
        DrawNamePopup();
        DrawSectionMovePopup();
        DrawSameMessagePopup();
        DrawDeletePopup();
        DrawRestorePopup();
        DrawPurgePopup();
        DrawCancelBoxesPopup();
        HandleExamplesRequest();
        DrawExamplesReplacePopup();
        DrawExamplesAgainPopup();
        DrawKeyClashPopup();
        DrawKeyStepsPopup(s_StepsOpen);

        ImGui::PopTextWrapPos();
        ImGui::End();
    }

    // --- First-run welcome (docs/design.md, "First-run welcome and tour") ---------------------

    NexusLinkData_t* s_NexusLink = nullptr;
    bool InGameplay() { return s_NexusLink && s_NexusLink->IsGameplay; } // not the loading screen or character select

    // --- Waiting for chat: the tick and the box (the rest is above SendMacro) ------------------

    // Once a frame, before the hotkeys: nothing while no macro waits; otherwise one ChatWait::Tick
    // (a few comparisons; the macro is looked up only when the library changed).
    void TickChatWait()
    {
        s_ChatWaitNow = {};
        if (!s_ChatWait.Waiting()) return;
        const double now = ImGui::GetTime();
        if (!s_WaitForChat)
        {
            ChatWaitDropped(s_ChatWait.Drop(ChatWait::EDrop::SettingOff, now), false);
            return;
        }
        if (s_ChatWaitGen != s_TreeGen)
        {
            s_ChatWaitGen    = s_TreeGen;
            s_ChatWaitExists = s_Tree.Find(s_ChatWait.MacroId()) != nullptr; // not the trash bin
        }
        // Clicked in a box, and that box was closed (Cancel all) or its schedule changed since: the
        // click was for a turn that's gone, so it doesn't go out.
        if (s_BoxSend.Box != 0 && s_ChatWaitExists)
        {
            const ScheduleBoxes::Box* b = s_Boxes.Find(s_BoxSend.Box);
            if (!b || !b->Busy)
            {
                ChatWaitDropped(s_ChatWait.Drop(ChatWait::EDrop::Cancelled, now), false);
                return;
            }
        }
        ChatWait::Facts f;
        f.ChatOpen    = ChatOpen();
        f.GameFocused = s_Mumble && s_Mumble->Context.IsGameFocused;
        f.InGameplay  = InGameplay();
        f.MapId       = s_Mumble ? s_Mumble->Context.MapID : 0;
        f.MacroExists = s_ChatWaitExists;
        const ChatWait::Result r = s_ChatWait.Tick(f, s_WaitForChatSec, now);
        switch (r.Action)
        {
        case ChatWait::EAction::Idle: break;
        case ChatWait::EAction::Wait: s_ChatWaitNow = r; break;
        case ChatWait::EAction::Drop: ChatWaitDropped(r, true); break;
        case ChatWait::EAction::Send:
            if (const Node* m = s_Tree.Find(r.MacroId))
                SendMacro(*m, WaitedFrom(r.Source), r.WaitedSec); // refused now: a box's turn stays (StepBoxes)
            else
            {
                ChatWait::Result gone = r;
                gone.Action = ChatWait::EAction::Drop;
                gone.Why    = ChatWait::EDrop::MacroGone;
                ChatWaitDropped(gone, true);
            }
            break;
        }
    }

    // The small box shown while a macro waits, wherever it was started from: what it waits for
    // (or the countdown) and Cancel. Top centre the first time; the player can move it, and ImGui
    // remembers where.
    void DrawChatWaitBox()
    {
        if (s_ChatWaitNow.Action != ChatWait::EAction::Wait || !s_ChatWait.Waiting()) return;
        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        ImGui::SetNextWindowPos(ImVec2(screen.x * 0.5f, screen.y * 0.12f), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.0f));
        const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse |
                                       ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoFocusOnAppearing |
                                       ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
        PushStandOut();
        const bool open = ImGui::Begin(T("Waiting for chat###chatmsg_chatwait"), nullptr, flags);
        PopStandOut();
        if (open)
        {
            ImGui::PushTextWrapPos(-1.0f); // one line, never wrapped: the box sizes itself to it
            const std::string name = "\"" + s_ChatWaitName + "\"";
            ImGui::AlignTextToFramePadding();
            if (s_ChatWaitNow.Counting)
                ImGui::TextUnformatted(Fmt(T("%s: sends in %d s"), name.c_str(), Cooldown::WholeSeconds(s_ChatWaitNow.SecondsLeft)).c_str());
            else
                ImGui::TextUnformatted(Fmt(T("%s: waiting for chat to close..."), name.c_str()).c_str());
            ImGui::SameLine();
            if (ImGui::Button(T("Cancel##chatwait")))
                ChatWaitDropped(s_ChatWait.Drop(ChatWait::EDrop::Cancelled, ImGui::GetTime()), false);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Doesn't send it."));
            ImGui::PopTextWrapPos();
        }
        ImGui::End();
    }

    bool s_WelcomeShown   = false; // settings.json "welcome_shown"
    bool s_WelcomePending = false; // a first run: open the library and the welcome once in gameplay
    bool s_WelcomeOpen    = false; // the welcome window is up (until it's answered)
    bool s_WelcomeExamples = false; // the Examples folder was there when it opened (not looked up per frame)

    // The welcome was answered (or wasn't needed): it never shows again. "welcome_pending" is
    // cleared with it.
    void NoteWelcomeShown()
    {
        if (s_WelcomeShown) return;
        s_WelcomeShown = true;
        if (!Storage::SaveSetting(Welcome::kShownSetting, true)) LogF(LOGL_WARNING, "The \"welcome shown\" setting couldn't be saved.");
        if (!Storage::SaveSetting(Welcome::kPendingSetting, false)) LogF(LOGL_WARNING, "The \"welcome pending\" setting couldn't be saved.");
    }

    // One page: the Examples folder (added by Ui::Init on a first run) and the tour offer (Take
    // the tour / Not now). "welcome_shown" is saved with the answer; closing the game before it
    // asks again ("welcome_pending"). A window of its own, not a pop-up: every addon shares
    // ImGui's pop-up stack, and another window taking focus closed the pop-up before anyone saw
    // it (in game, 2026-11-28). It has no close button, so it stays until it's answered.
    void DrawWelcomeWindow()
    {
        if (!s_WelcomeOpen || s_TourOn) return; // the tour (from the options page) goes first
        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        ImGui::SetNextWindowPos(ImVec2(screen.x * 0.5f, screen.y * 0.5f), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        const float width = std::min(Px(460.0f), screen.x);
        ImGui::SetNextWindowSizeConstraints(ImVec2(width, 0.0f), ImVec2(width, FLT_MAX));
        const ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize |
                                       ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize;
        // The tour's look, so it stands out from the library behind it (in game it blended in,
        // 2026-11-30).
        PushStandOut();
        const bool open = ImGui::Begin(T(kWelcomeWindow), nullptr, flags);
        PopStandOut();
        if (!open)
        {
            ImGui::End();
            return;
        }
        // In front of the library, as the error window and the tour's box are.
        if (OurWindowAboveError(ImGui::GetCurrentWindow())) ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextWrapped(T("Chat Messages keeps your chat macros: one or more lines, each typed into its own chat "
                           "channel, sorted into folders."));
        ImGui::Spacing();
        if (s_WelcomeExamples) // not if adding them failed, or they were deleted before this
        {
            ImGui::TextWrapped(T("Your library starts with an Examples folder: macros with several lines, channels, a whisper, "
                                 "placeholders and filters, and no hotkeys. Try them, change them or delete them. The "
                                 "addon's options page can add them again."));
            ImGui::Spacing();
        }
        ImGui::TextWrapped("%s", T("Want ready-made macros? Get packs, at the top of the library, has chains for meta events and world "
                                   "bosses, and packs from other players."));
        ImGui::Spacing();
        ImGui::TextWrapped(T("Take a short tour of the library window? It points at each part, one step at a time "
                           "(%zu steps). You can stop at any time, and take it again from the addon's options page."),
                           Welcome::Steps().size());
        ImGui::Spacing();
        ImGui::TextWrapped(T("Settings are under the gear at the end of the library's toolbar, or right-click the chat "
                             "bubble icon and pick Settings."));
        ImGui::Spacing();
        UiFont::Row row;
        if (ImGui::Button(T("Take the tour")))
        {
            NoteWelcomeShown();
            s_WelcomeOpen      = false;
            s_TourStartRequest = true; // opens the library if it was closed
        }
        row.Next(UiFont::ButtonWidth(T("Not now")));
        if (ImGui::Button(T("Not now")))
        {
            NoteWelcomeShown();
            s_WelcomeOpen = false;
        }
        ImGui::PopTextWrapPos();
        ImGui::End();
    }

    // The first macro in a folder (depth first) that the search box lets the tree show, for the
    // tour's editor steps (the library unselects a macro the search hides).
    Node* FirstMacroIn(Node& aFolder)
    {
        for (const auto& c : aFolder.Children)
        {
            if (c->IsMacro())
            {
                if (!s_Search.Active || s_Search.Shows(c->Id)) return c.get();
            }
            else if (Node* m = FirstMacroIn(*c)) return m;
        }
        return nullptr;
    }

    // The first macro in a folder (depth first) with more than one line, that the tree shows.
    Node* FirstMultiLineMacroIn(Node& aFolder)
    {
        for (const auto& c : aFolder.Children)
        {
            if (c->IsMacro())
            {
                if (c->Lines.size() > 1 && (!s_Search.Active || s_Search.Shows(c->Id))) return c.get();
            }
            else if (Node* m = FirstMultiLineMacroIn(*c)) return m;
        }
        return nullptr;
    }

    // The tree step opens the Examples folder, so the tour shows what's in it. A step about the
    // editor selects a macro when none is: an example with several lines ("Two channels"), else
    // the first example, else the first macro in the library. With none at all, the step
    // explains it in words.
    void EnterTourStep()
    {
        s_TourEntered = false;
        const Welcome::Step& st = Welcome::Steps()[s_TourStep];
        s_TourScrollTo = st.Target;
        Node* ex = Examples::Find(s_Tree);
        if (st.Target == Welcome::ETarget::Tree && ex)
        {
            bool expanded = false;
            for (Node* p = ex; p && p->Parent; p = p->Parent)
                if (!p->Expanded) { p->Expanded = true; expanded = true; }
            if (expanded) MarkDirty(); // folders' open state is saved
        }
        if (!Welcome::NeedsMacro(st.Target)) return;
        const Node* sel = s_Tree.Find(s_SelectedId);
        if (sel && sel->IsMacro()) return;
        Node* m = nullptr;
        if (ex) m = FirstMultiLineMacroIn(*ex);
        if (!m && ex) m = FirstMacroIn(*ex);
        if (!m) m = FirstMacroIn(s_Tree.Root());
        if (!m) return;
        s_SelectedId = m->Id;
        s_TrashSelId = 0;
        bool expanded = false;
        for (Node* p = m->Parent; p && p->Parent; p = p->Parent)
            if (!p->Expanded) { p->Expanded = true; expanded = true; }
        if (expanded) MarkDirty(); // folders' open state is saved
    }

    // The step's box, and an outline around the part it's about. Drawn after the library window
    // (so the marks are this frame's); hidden while a pop-up is open; closing the library ends it.
    void DrawTour()
    {
        if (!s_TourOn) return;
        const auto& steps = Welcome::Steps();
        if (!s_ShowMainWindow || s_TourStep >= steps.size())
        {
            s_TourOn = false;
            return;
        }
        if (s_TourEntered) EnterTourStep();
        const ImGuiWindow* main = ImGui::FindWindowByName(Ui::kMainWindowName);
        if (!main || !main->Active || ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopup)) return;

        const Welcome::Step& st = steps[s_TourStep];
        const size_t ti  = static_cast<size_t>(st.Target);
        const bool   has = ti > 0 && ti < kTourTargets && s_TourSeen[ti];
        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        const ImVec2 wMin = main->Pos;
        const ImVec2 wMax(main->Pos.x + main->Size.x, main->Pos.y + main->Size.y);
        ImVec2 tMin, tMax;
        if (has)
        {
            // Only the part inside the library window (a pane can scroll it out of view).
            tMin = ImVec2(std::clamp(s_TourMin[ti].x, wMin.x, wMax.x), std::clamp(s_TourMin[ti].y, wMin.y, wMax.y));
            tMax = ImVec2(std::clamp(s_TourMax[ti].x, wMin.x, wMax.x), std::clamp(s_TourMax[ti].y, wMin.y, wMax.y));
            const float pad = Px(4.0f);
            ImGui::GetForegroundDrawList()->AddRect(ImVec2(tMin.x - pad, tMin.y - pad), ImVec2(tMax.x + pad, tMax.y + pad),
                                                    kTourColor, Px(4.0f), ImDrawCornerFlags_All, Px(3.0f));
        }

        // Below the part, else above, right or left of it; else in the middle of the library.
        const float  boxW = std::min(Px(340.0f), screen.x);
        const ImVec2 size(boxW, s_TourBoxSize.y > 0.0f ? s_TourBoxSize.y : Px(160.0f));
        const float  gap = Px(12.0f);
        const float  maxX = std::max(0.0f, screen.x - size.x), maxY = std::max(0.0f, screen.y - size.y);
        ImVec2 pos(std::clamp((wMin.x + wMax.x - size.x) * 0.5f, 0.0f, maxX),
                   std::clamp((wMin.y + wMax.y - size.y) * 0.5f, 0.0f, maxY));
        if (has)
        {
            const ImVec2 tries[] = {
                ImVec2(std::clamp(tMin.x, 0.0f, maxX), tMax.y + gap),
                ImVec2(std::clamp(tMin.x, 0.0f, maxX), tMin.y - gap - size.y),
                ImVec2(tMax.x + gap, std::clamp(tMin.y, 0.0f, maxY)),
                ImVec2(tMin.x - gap - size.x, std::clamp(tMin.y, 0.0f, maxY)),
            };
            for (const ImVec2& c : tries)
                if (c.x >= 0.0f && c.y >= 0.0f && c.x <= maxX && c.y <= maxY)
                {
                    pos = c;
                    break;
                }
        }

        ImGui::SetNextWindowPos(pos, ImGuiCond_Always);
        ImGui::SetNextWindowSizeConstraints(ImVec2(boxW, 0.0f), ImVec2(boxW, FLT_MAX));
        ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                                 ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings |
                                 ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoFocusOnAppearing;
        // It fits its text, so it doesn't scroll: a scrollbar showed inside it in game (2026-11-30),
        // most likely from the padding below being a fraction of a pixel (now rounded). Only when
        // ImGui has cut it to the screen's height (a short screen, big text) can it scroll, so its
        // buttons stay reachable.
        const float screenLimit = screen.y - ImGui::GetStyle().DisplaySafeAreaPadding.y * 2.0f;
        if (s_TourBoxSize.y <= 0.0f || s_TourBoxSize.y + 1.0f < screenLimit)
            flags |= ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
        PushStandOut(); // stands out from the library under it
        const bool open = ImGui::Begin("###chatmsg_tour", nullptr, flags);
        PopStandOut();
        if (open)
        {
            // In front of the library, as the error window is, without taking the keyboard.
            if (OurWindowAboveError(ImGui::GetCurrentWindow())) ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
            ImGui::PushTextWrapPos(0.0f);
            ImGui::TextColored(kWarnColor, "%s", Localization::Lookup(st.Title));
            ImGui::TextWrapped("%s", Localization::Lookup(st.Text));
            if (Welcome::NeedsMacro(st.Target) && !has)
                ImGui::TextDisabled(T("Make a macro, or select one in the library, to see this part."));
            ImGui::TextDisabled(T("Step %zu of %zu"), s_TourStep + 1, steps.size());
            const bool  last = s_TourStep + 1 == steps.size();
            const char* next = last ? T("Finish") : T("Next");
            UiFont::Row row;
            size_t go = s_TourStep;
            bool   end = false;
            if (s_TourStep > 0)
            {
                if (ImGui::Button(T("Back"))) go = s_TourStep - 1;
                row.Next(UiFont::ButtonWidth(next));
            }
            if (ImGui::Button(next))
            {
                if (last) end = true;
                else go = s_TourStep + 1;
            }
            if (!last)
            {
                row.Next(UiFont::ButtonWidth(T("Skip the tour")));
                if (ImGui::Button(T("Skip the tour"))) end = true;
            }
            ImGui::PopTextWrapPos();
            s_TourBoxSize = ImGui::GetWindowSize();
            if (end) s_TourOn = false;
            else if (go != s_TourStep)
            {
                s_TourStep    = go;
                s_TourEntered = true;
            }
        }
        ImGui::End();
    }

    // --- What's new after an update (docs/design.md, "Update notes") ---------------------------

    bool s_ShowNotes    = true;  // settings.json "show_update_notes"
    bool s_NotesPending = false; // shown once in gameplay
    bool s_NotesOpen    = false;
    std::vector<ReleaseNotes::Section>              s_Notes;
    std::vector<std::vector<ReleaseNotes::Block>>   s_NoteBlocks;

    // A text file built into the DLL: its bytes in the loaded DLL itself (valid until it's
    // unloaded, not null-terminated, not copied). Empty when it isn't there.
    std::string_view BuiltInText(int aId, const wchar_t* aType)
    {
        HMODULE module = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&BuiltInText), &module);
        HRSRC res = module ? FindResourceW(module, MAKEINTRESOURCEW(aId), aType) : nullptr;
        HGLOBAL data = res ? LoadResource(module, res) : nullptr;
        const void* bytes = data ? LockResource(data) : nullptr;
        if (!bytes) return {};
        return {static_cast<const char*>(bytes), SizeofResource(module, res)};
    }

    // CHANGELOG.md, built into the DLL (resource type NOTES).
    std::string ReadChangelog()
    {
        return std::string(BuiltInText(IDR_CHANGELOG, L"NOTES"));
    }

    void RememberNotesSeen()
    {
        if (!Storage::SaveSetting(ReleaseNotes::kSeenSetting, std::string(kVersionTag)))
            LogF(LOGL_WARNING, "The \"notes seen\" setting couldn't be saved.");
    }

    void SaveShowNotes()
    {
        if (!Storage::SaveSetting(ReleaseNotes::kShowSetting, s_ShowNotes))
            LogF(LOGL_WARNING, "The \"show update notes\" setting couldn't be saved.");
    }

    void DrawNotesWindow()
    {
        if (!s_NotesOpen) return;
        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        ImGui::SetNextWindowPos(ImVec2(screen.x * 0.5f, screen.y * 0.45f), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(std::min(Px(540.0f), screen.x * 0.9f), std::min(Px(440.0f), screen.y * 0.8f)),
                                 ImGuiCond_Appearing);
        bool open = true;
        if (ImGui::Begin(T("What's new in Chat Messages###chatmsg_notes"), &open,
                         ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings))
        {
            ImGui::PushTextWrapPos(0.0f);
            const bool  english = Languages::ActiveId() == "en";
            const ImGuiStyle& style = ImGui::GetStyle();
            const float footer = ImGui::GetFrameHeightWithSpacing() * 2.0f + style.ItemSpacing.y +
                                 (english ? 0.0f : ImGui::GetTextLineHeightWithSpacing());
            ImGui::BeginChild("##notes", ImVec2(0.0f, -footer), true);
            ImGui::PushTextWrapPos(0.0f);
            if (s_SortNote) // this start kept the player's own order (Ui::Init)
            {
                ImGui::TextColored(kWarnColor, "%s", T("Your library keeps its order."));
                ImGui::TextWrapped("%s", T("The library is now sorted A-Z by default. Yours was arranged by hand, so "
                                           "\"Arrange the library by hand\" is ticked for you and nothing moved. To have "
                                           "it sorted A-Z from now on, untick it in the settings (Library tab)."));
                ImGui::Spacing();
                ImGui::Separator();
            }
            for (size_t i = 0; i < s_Notes.size() && i < s_NoteBlocks.size(); i++)
            {
                if (i > 0)
                {
                    ImGui::Spacing();
                    ImGui::Separator();
                }
                ImGui::TextColored(kWarnColor, T("Version %s"), s_Notes[i].Version.c_str());
                for (const ReleaseNotes::Block& b : s_NoteBlocks[i])
                {
                    if (b.Kind == ReleaseNotes::EKind::Heading)
                    {
                        ImGui::Spacing();
                        ImGui::TextColored(kFolderColor, "%s", b.Text.c_str());
                    }
                    else if (b.Kind == ReleaseNotes::EKind::Bullet)
                    {
                        const float in = Px(16.0f) * static_cast<float>(std::min(b.Indent, 4));
                        if (in > 0.0f) ImGui::Indent(in);
                        ImGui::Bullet();
                        ImGui::BeginGroup(); // wrapped lines line up after the bullet
                        ImGui::TextWrapped("%s", b.Text.c_str());
                        ImGui::EndGroup();
                        if (in > 0.0f) ImGui::Unindent(in);
                    }
                    else ImGui::TextWrapped("%s", b.Text.c_str());
                }
            }
            ImGui::PopTextWrapPos();
            ImGui::EndChild();
            if (!english) ImGui::TextDisabled(T("The notes are in English."));
            if (ImGui::Checkbox(T("Show what's new after each update"), &s_ShowNotes)) SaveShowNotes();
            if (ImGui::Button(T("Close"))) open = false;
            ImGui::PopTextWrapPos();
        }
        ImGui::End();
        if (!open)
        {
            s_NotesOpen = false;
            RememberNotesSeen();
            s_Notes.clear();
            s_NoteBlocks.clear();
        }
    }

    // --- Licences (docs/design.md, "Licence notices in the DLL") -------------------------------

    struct LicenceText
    {
        int              Id;
        const char*      Name; // the file's name, as in the repository (not translated)
        std::string_view Text; // points into the DLL; looked up when the window opens
    };
    LicenceText s_Licences[] = {{IDR_NOTICES, "THIRD-PARTY-NOTICES.txt", {}},
                                {IDR_OFL_JULIAMONO, "LICENSE-JuliaMono.txt", {}},
                                {IDR_OFL_MPLUS1P, "LICENSE-MPLUS1p.txt", {}}};
    bool              s_ShowLicences  = false;
    bool              s_LicencesFocus = false; // bring it to the front next frame (its link was clicked)
    UiFont::WindowFit s_LicencesFit;

    void OpenLicences()
    {
        for (LicenceText& l : s_Licences) l.Text = BuiltInText(l.Id, L"LICENCE");
        s_ShowLicences  = true;
        s_LicencesFocus = true;
    }

    // The texts as they are in the files, in English. Their lines are short, so they aren't wrapped
    // (a big text size scrolls sideways): ImGui then skips the lines out of view, and nothing is
    // copied or built per frame.
    void DrawLicencesWindow()
    {
        if (!s_ShowLicences) return;
        UiFont::BeforeBegin(s_LicencesFit, ImVec2(700.0f, 520.0f), ImVec2(380.0f, 240.0f));
        if (s_LicencesFocus)
        {
            ImGui::SetNextWindowFocus();
            s_LicencesFocus = false;
        }
        const bool shown = ImGui::Begin(T("Licences###chatmsg_licences"), &s_ShowLicences, ImGuiWindowFlags_NoCollapse);
        UiFont::AfterBegin(s_LicencesFit);
        if (!shown)
        {
            ImGui::End();
            return;
        }
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextUnformatted(T("Chat Messages is free software under the GNU LGPL v3. These are the notices and licences "
                                 "of the open source code and fonts built into it."));
        ImGui::PopTextWrapPos();
        ImGui::BeginChild("##licences", ImVec2(0.0f, 0.0f), true, ImGuiWindowFlags_HorizontalScrollbar);
        for (const LicenceText& l : s_Licences)
        {
            if (l.Text.empty()) continue;
            ImGui::TextColored(kFolderColor, "%s", l.Name);
            ImGui::TextUnformatted(l.Text.data(), l.Text.data() + l.Text.size());
            ImGui::Spacing();
            ImGui::Separator();
        }
        ImGui::EndChild();
        ImGui::End();
    }

    // --- Language (Nexus options page) -------------------------------------------------------
    // docs/design.md, "Languages". The list and the checks are in Languages.* / Localization.*.

    bool s_LangReloadClicked = false; // the next problems came from Reload, not from loading

    std::string LanguageLabel(const Languages::Entry& aEntry)
    {
        std::string label = aEntry.DisplayName;
        if (aEntry.Percent < 100) label += Fmt(" (%d%%)", aEntry.Percent);
        if (aEntry.FromFolder) label += std::string(" - ") + T("file from your localization folder");
        return label;
    }

    // A clickable link (ImGui 1.80 has none): underlined text in the link colour, the hand cursor
    // and a tooltip on hover. True when it's clicked.
    bool LinkText(const char* aLabel, const char* aTooltip)
    {
        const ImVec4 colour = ImGui::GetStyleColorVec4(ImGuiCol_ButtonHovered);
        ImGui::TextColored(colour, "%s", aLabel);
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();
        ImGui::GetWindowDrawList()->AddLine(ImVec2(min.x, max.y), max, ImGui::GetColorU32(colour));
        if (ImGui::IsItemHovered())
        {
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            ImGui::SetTooltip("%s", aTooltip);
        }
        return ImGui::IsItemClicked();
    }

    // A web link, its address in the tooltip. Only for the addon's built-in addresses.
    void DrawLink(const char* aLabel, const char* aUrl)
    {
        if (LinkText(aLabel, aUrl)) OpenWebPageOrError(aUrl, aLabel);
    }

    // The frame recorder (PerfRecorder.h): only in builds made on the owner's PC, and only with
    // Advanced options on. Not in any published release, so it's not in the wiki.
    int s_PerfMinutes = 10;

    // Start recording first asks about the sample library (PerfSample.h), and the recording only
    // starts once that's answered, so the file has none of the question's frames. With "Add it,
    // then start", it waits until the sample is added and saved, plus kPerfSettleSec, so the
    // save and the library's caches being rebuilt aren't in the recording either.
    enum class EPerfAsk : uint8_t { None, Asking, Starting };
    EPerfAsk s_PerfAsk = EPerfAsk::None;
#ifdef CHATMSG_PERF_RECORDER
    bool   s_PerfSampleRequest = false; // add the sample before the next library draw
    double s_PerfStartAt       = 0.0;   // EPerfAsk::Starting: not before this time
    constexpr double kPerfSettleSec = 2.0;
#endif

    void StartPerfRecording()
    {
        s_PerfAsk = EPerfAsk::None;
        std::string error;
        if (!PerfRec::Start(s_PerfMinutes, error)) ShowError(T("Clicked Start recording in the addon's options"), error);
    }

    const char* PerfStopText(PerfRec::EStop aWhy)
    {
        switch (aWhy)
        {
        case PerfRec::EStop::ByUser:      return T("stopped by you");
        case PerfRec::EStop::TimeLimit:   return T("stopped at the time limit");
        case PerfRec::EStop::SizeLimit:   return T("stopped at 50 MB");
        case PerfRec::EStop::Unload:      return T("stopped when the addon unloaded");
        case PerfRec::EStop::AdvancedOff: return T("stopped when Advanced options were turned off");
        case PerfRec::EStop::WriteFailed: return T("stopped: the file couldn't be written, see the Nexus log");
        default:                          return "";
        }
    }

    std::string MinutesText(double aSec)
    {
        const int s = static_cast<int>(aSec < 0.0 ? 0.0 : aSec);
        char buf[24];
        std::snprintf(buf, sizeof(buf), "%d:%02d", s / 60, s % 60);
        return buf;
    }

    // Below Start recording: the question about the sample library, or "starts in a moment".
    // Not a pop-up: every addon shares ImGui's pop-up stack, and a focus change closes one.
    void DrawPerfSampleQuestion()
    {
#ifdef CHATMSG_PERF_RECORDER
        ImGui::PushID("perf_sample"); // its buttons share labels with the ones above
        if (s_PerfAsk == EPerfAsk::Starting)
        {
            ImGui::TextColored(kWarnColor, T("Adding the sample library and saving it: the recording starts in a moment."));
            if (ImGui::Button(T("Cancel")))
            {
                s_PerfAsk = EPerfAsk::None;
                s_PerfSampleRequest = false;
            }
            ImGui::PopID();
            return;
        }
        UiFont::Row row;
        if (PerfSample::Find(s_Tree)) // a top-level lookup, not a library walk
        {
            ImGui::TextWrapped(T("The sample library (the \"%s\" folder) is in your library. Start recording?"), PerfSample::kFolderName);
            if (ImGui::Button(T("Start recording"))) StartPerfRecording();
        }
        else
        {
            ImGui::TextWrapped(T("Add the sample library first? %zu macros in %zu folders, made for this test, in a new top-level "
                               "folder \"%s\". A bigger library shows more of what the addon costs. Its lines only go to "
                               "party, squad (never a broadcast) or a whisper to a made-up name, and its hotkeys are "
                               "Ctrl+Alt+Shift with F1-F12 or Num 0-9. Delete the folder when you're done with it."),
                               PerfSample::MacroCount(), PerfSample::FolderCount(), PerfSample::kFolderName);
            if (ImGui::Button(T("Add it, then start")))
            {
                if (s_Tree.FromNewerVersion())
                    ShowError(T("Clicked \"Add it, then start\" in the addon's options"),
                              T("Your macros were saved by a newer version of the addon, so they're read-only: the sample "
                                "library can't be added. Start without it, or use the newer version."));
                else
                {
                    s_PerfSampleRequest = true;
                    s_PerfAsk           = EPerfAsk::Starting;
                }
            }
            row.Next(UiFont::ButtonWidth(T("Start without it")));
            if (ImGui::Button(T("Start without it"))) StartPerfRecording();
        }
        row.Next(UiFont::ButtonWidth(T("Cancel")));
        if (ImGui::Button(T("Cancel"))) s_PerfAsk = EPerfAsk::None;
        ImGui::PopID();
#else
        if (s_PerfAsk != EPerfAsk::None) StartPerfRecording(); // no sample without the recorder
#endif
    }

    // Once a frame, before the library is drawn: adds the sample library when asked, then starts
    // the recording once it's saved. Cheap while nothing's asked (one compare).
    void PerfSampleStep()
    {
#ifdef CHATMSG_PERF_RECORDER
        if (s_PerfAsk != EPerfAsk::Starting) return;
        if (!s_AdvancedOn || PerfRec::Recording()) // the recorder is behind Advanced options
        {
            s_PerfAsk = EPerfAsk::None;
            s_PerfSampleRequest = false;
            return;
        }
        const double now = ImGui::GetTime();
        if (s_PerfSampleRequest)
        {
            s_PerfSampleRequest = false;
            if (!PerfSample::Find(s_Tree) && !PerfSample::Add(s_Tree))
            {
                s_PerfAsk = EPerfAsk::None;
                ShowError(T("Clicked \"Add it, then start\" in the addon's options"), T("The sample library couldn't be added."));
                return;
            }
            LogF(LOGL_INFO, "Frame recorder: added the sample library (%zu macros).", PerfSample::MacroCount());
            MarkDirty();
            s_SaveAt     = now; // saved at the end of this frame, not after the usual delay
            s_PerfStartAt = now + kPerfSettleSec;
            return;
        }
        // Saved (its copy handed to the writer, and a save that failed is retrying: wait for it),
        // then a moment to settle.
        if (now >= s_PerfStartAt && !s_Dirty && !s_CopyForSave && s_SaveSeq == 0) StartPerfRecording();
#endif
    }

    void DrawFrameRecorder()
    {
        if (!PerfRec::Available() || !s_AdvancedOn) return;
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextUnformatted(T("Frame recorder (only in builds made on your own PC)"));
        ImGui::TextWrapped(T("Records how long each game frame takes and how much of it this addon uses, into a file in "
                           "<GW2>\\addons\\GW2_Chat_Messages\\perf\\. Play as usual while it runs. It stops by itself "
                           "at the time limit, at 50 MB, or when the addon unloads. tools\\perf_report.ps1 sums the file up."));
        const PerfRec::Live live = PerfRec::GetLive();
        UiFont::Row row;
        if (!live.Recording)
        {
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(T("Record for"));
            const std::string current = Fmt(T("%d minutes"), s_PerfMinutes);
            row.Next(ImGui::CalcTextSize(current.c_str()).x + ImGui::GetFrameHeight() * 2.0f);
            ImGui::SetNextItemWidth(ImGui::CalcTextSize(current.c_str()).x + ImGui::GetFrameHeight() * 2.0f);
            if (ImGui::BeginCombo("##perf_minutes", current.c_str()))
            {
                for (const int m : Perf::kMinutes)
                    if (ImGui::Selectable(Fmt(T("%d minutes"), m).c_str(), m == s_PerfMinutes)) s_PerfMinutes = m;
                ImGui::EndCombo();
            }
            if (s_PerfAsk == EPerfAsk::None)
            {
                row.Next(UiFont::ButtonWidth(T("Start recording")));
                if (ImGui::Button(T("Start recording"))) s_PerfAsk = EPerfAsk::Asking;
            }
            else DrawPerfSampleQuestion();
        }
        else
        {
            if (ImGui::Button(T("Stop recording"))) PerfRec::Stop(PerfRec::EStop::ByUser);
            row.Next(UiFont::ButtonWidth(T("Mark")));
            if (ImGui::Button(T("Mark"))) PerfRec::Mark();
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(T("Adds a numbered mark to the file, to find this moment later."));
            const double fps = live.GameAvgMs > 0.0 ? 1000.0 / live.GameAvgMs : 0.0;
            ImGui::TextColored(kWarnColor, T("Recording %s of %s: game %.1f ms a frame (%.0f fps); this addon %.2f ms on average, %.2f ms at most."),
                               MinutesText(live.ElapsedSec).c_str(), MinutesText(live.LimitSec).c_str(), live.GameAvgMs, fps,
                               live.AddonAvgMs, live.AddonMaxMs);
            ImGui::TextDisabled(T("Frames: %s, of which over 2 ms in this addon: %s. File: %s"), std::to_string(live.Frames).c_str(),
                                std::to_string(live.SlowFrames).c_str(), live.File.c_str());
        }
        if (!live.Recording && !live.File.empty())
            ImGui::TextDisabled(T("Last recording: %s (%s)."), live.File.c_str(), PerfStopText(live.LastStop));
        if (ImGui::Button(T("Open the perf folder"))) OpenFolderOrError(Storage::PerfDir(), T("Open the perf folder"));
    }

    // Once a frame, while recording: what the player is doing, for the file. Advanced options
    // turned off stops it (the recorder is behind them).
    void PerfContext()
    {
        if (!PerfRec::Recording()) return;
        if (!s_AdvancedOn)
        {
            PerfRec::Stop(PerfRec::EStop::AdvancedOff);
            return;
        }
        static uint64_t s_CountGen = ~0ull;
        static uint32_t s_Count    = 0;
        if (s_CountGen != s_TreeGen) // counted again only when the library changed
        {
            size_t macros = 0;
            Tree::CountDescendants(s_Tree.Root(), nullptr, &macros);
            s_Count    = static_cast<uint32_t>(std::min<size_t>(macros, UINT32_MAX));
            s_CountGen = s_TreeGen;
        }
        Perf::Context c;
        c.Gameplay    = InGameplay();
        c.MapId       = WhereAmI().MapId;
        c.LibraryOpen = s_ShowMainWindow;
        c.MenuOpen    = s_MenuWin.Open;
        c.Sending     = Sender::IsBusy();
        c.Macros      = s_Count;
        PerfRec::SetContext(c);
    }

    // --- Check my setup (docs/design.md, "Check my setup") ------------------------------------------

    std::vector<SetupCheck::Item> s_SetupItems;  // the last check's list (empty: not run yet)
    std::string s_SetupWhen;                     // when it ran (local time)
    uint64_t    s_SetupFolderSeq = 0;            // the folder test write it's waiting for (0: none)
    SetupCheck::EKnown s_SetupFolder = SetupCheck::EKnown::Unknown; // the newest test write's result
    std::string s_SetupFolderError;
    bool        s_SetupTabRequest = false;       // the Settings window opens at the General tab and the check
    bool        s_AdvancedTabRequest = false;    // the Settings window opens at the Advanced tab
    uint32_t    s_MumbleTick   = 0;              // MumbleLink's tick, and when it last moved
    double      s_MumbleTickAt = -1000.0;

    // Once a frame (cheap): whether MumbleLink's tick moves.
    void NoteMumbleTick()
    {
        if (!s_Mumble || s_Mumble->UITick == s_MumbleTick) return;
        s_MumbleTick   = s_Mumble->UITick;
        s_MumbleTickAt = ImGui::GetTime();
    }

    bool MumbleMoving(double aWithinSec) { return ImGui::GetTime() - s_MumbleTickAt <= aWithinSec; }

    // The facts, gathered on the render thread without touching the disk (the folder's test write
    // comes from the writer thread: the newest result, or "checking...").
    SetupCheck::Facts GatherSetupFacts()
    {
        SetupCheck::Facts f;
        f.ChatBound       = g_Api && g_Api->GameBinds_IsBound(GB_UiChatFocus);
        f.SquadBound      = g_Api && g_Api->GameBinds_IsBound(GB_UiSquadBroadcastChatFocus);
        f.BroadcastMacros = SetupCheck::CountBroadcastMacros(s_Tree);
        f.MumblePresent   = s_Mumble != nullptr;
        f.MumbleTicking   = s_Mumble && ImGui::GetTime() - s_MumbleTickAt < 3.0;
        f.InGameplay      = InGameplay();
        if (s_Mumble && s_Mumble->Context.MapID) f.MapName = MapNames::Label(s_Mumble->Context.MapID);
        f.FolderWritable  = s_SetupFolderSeq ? SetupCheck::EKnown::Unknown : s_SetupFolder;
        f.FolderError     = s_SetupFolderError;
        f.LibraryFromNewer = s_Tree.FromNewerVersion();
        f.LastSaveFailed  = s_SaveFailed;
        if (!s_AdvancedOn) f.LinkedBlocked = Advanced::Count(s_Tree).Linked;
        // Hotkeys held as another program's Windows shortcut (checked on the probe thread: Unknown
        // until the answer is back; PollSetupCheck rebuilds the list then).
        {
            const double now = ImGui::GetTime();
            std::vector<uint32_t> combos; // distinct ones, at most Hotkey::kShortcutListMax
            for (const Node* m : SetupCheck::KeyboardHotkeyMacros(s_Tree))
            {
                const uint32_t packed = m->Hotkey.Pack();
                if (std::find(combos.begin(), combos.end(), packed) == combos.end())
                {
                    if (combos.size() >= Hotkey::kShortcutListMax) continue;
                    combos.push_back(packed);
                }
                f.HotkeysChecked++;
                switch (Hotkeys::WindowsShortcut(m->Hotkey, now))
                {
                case Hotkey::EShortcut::Taken:   f.HotkeysTaken.push_back(Hotkey::Display(m->Hotkey) + " (" + m->Name + ")"); break;
                case Hotkey::EShortcut::Unknown: f.HotkeysUnknown++; break;
                case Hotkey::EShortcut::Free:    break;
                }
            }
        }
        // Every macro hotkey against the game keys, Nexus' keybinds and the other macros active in
        // the same place (only while a check is drawn: once, or again when an answer comes back).
        {
            const auto keys = KeyFiles::Current();
            f.GameKeysListed = true;
            f.GameKeysFrom   = keys->Source == GameBinds::ESource::Saved ? 2 : keys->Source == GameBinds::ESource::Nexus ? 1 : 0;
            f.GameKeysDate   = KeysDate(keys->SourceTime);
            f.GameKeysOld    = keys->Source != GameBinds::ESource::Defaults &&
                               GameBinds::Stale(*keys, static_cast<int64_t>(std::time(nullptr)));
            for (const GameBinds::Table::Problem& p : keys->Problems)
                f.GameKeysProblems.push_back(Fmt(T("%s can't be used: %s"), p.File.c_str(), Localization::Lookup(p.Error)));
            const std::string source = KeysSource(*keys);
            const std::vector<const Node*> withKeys = SetupCheck::KeyboardHotkeyMacros(s_Tree);
            std::unordered_map<uint32_t, std::vector<const Node*>> byKey; // one walk, not one per macro
            for (const Node* m : withKeys) byKey[m->Hotkey.Pack()].push_back(m);
            for (const Node* m : withKeys)
            {
                const std::string who = Hotkey::Display(m->Hotkey) + " (" + m->Name + ")";
                if (const GameBinds::AddonBind* a = GameBinds::FindAddon(*keys, m->Hotkey))
                {
                    if (a->Passthrough)
                        f.HotkeyClashes.push_back({Fmt(T("%s: Nexus keybind \"%s\" (it lets the key through)"), who.c_str(), a->Identifier.c_str()), false});
                    else
                        f.HotkeyClashes.push_back({Fmt(T("%s: Nexus keybind \"%s\", which keeps the key"), who.c_str(), a->Identifier.c_str()), true});
                }
                const std::string what = GameActions(*keys, m->Hotkey);
                if (!what.empty())
                    f.HotkeyClashes.push_back({Fmt(T("%s: game key %s (from %s)"), who.c_str(), what.c_str(), source.c_str()), false});
                std::string shared;
                for (const Node* n : byKey[m->Hotkey.Pack()])
                    if (n != m && FiltersOverlap(*m, *n)) shared += (shared.empty() ? "" : ", ") + n->Name;
                if (!shared.empty())
                    f.HotkeyClashes.push_back({Fmt(T("%s: also on %s, active in the same place"), who.c_str(), shared.c_str()), true});
            }
        }
        const MapNames::State maps = MapNames::GetState();
        f.MapsListed      = maps.Listed;
        f.MapListError    = maps.LastError;
        return f;
    }

    // The list from the facts as they are now. While a hotkey's Windows shortcut check is still
    // out, PollSetupCheck builds it again when an answer comes back.
    uint32_t s_SetupShortcutGen    = 0;
    uint32_t s_SetupKeysGen        = 0; // KeyFiles::Gen the list was built with
    uint32_t s_SetupListGen        = 0; // counts up with every list built (SetupListGen)
    bool     s_SetupHotkeysPending = false;
    double   s_SetupBuiltAt        = 0; // a skipped check (keys held) is asked again later: rebuild then too

    void BuildSetupItems()
    {
        s_SetupShortcutGen = Hotkeys::ShortcutGen(); // before the facts: an answer in between rebuilds
        s_SetupKeysGen     = KeyFiles::Gen();
        s_SetupBuiltAt     = ImGui::GetTime();
        const SetupCheck::Facts f = GatherSetupFacts();
        s_SetupHotkeysPending = f.HotkeysUnknown > 0;
        s_SetupItems = SetupCheck::Build(f);
        s_SetupListGen++;
    }

    void RunSetupCheck()
    {
        s_SetupFolderSeq = Storage::CheckFolderLater();
        KeyFiles::Refresh(ImGui::GetTime(), 0.0); // the list is built again when they're back
        BuildSetupItems();
        s_SetupWhen      = NowText();
        LogF(LOGL_INFO, "Check my setup: %s", SetupCheck::StateWord(SetupCheck::Worst(s_SetupItems)));
    }

    void ShowSetupCheck()
    {
        OpenSettingsWindow(true);
        s_SettingsFocus      = true; // in front, even when it was open already
        s_SetupTabRequest    = true;
        s_AdvancedTabRequest = false;
        RunSetupCheck();
    }

    void ShowAdvancedTab()
    {
        OpenSettingsWindow(true);
        s_SettingsFocus      = true;
        s_AdvancedTabRequest = true;
        s_SetupTabRequest    = false;
    }

    std::string SetupListText() { return SetupCheck::ToText(s_SetupItems); }
    uint32_t    SetupListGen() { return s_SetupListGen; }
    std::string SetupCheckText() { return SetupCheck::ToText(SetupCheck::Build(GatherSetupFacts())); }

    // The game doesn't tell addons its language: the report gives Nexus' and ours, and the tester adds the game's.
    std::string ReportLanguages() { return Languages::NexusLanguage() + ", addon " + Languages::ActiveId(); }

    // Once a frame: the folder's test write came back. The list is rebuilt with it.
    void PollSetupCheck()
    {
        // A Windows shortcut answer came back, or new key files arrived: the list again.
        const bool shortcutsBack = s_SetupHotkeysPending &&
            (Hotkeys::ShortcutGen() != s_SetupShortcutGen || ImGui::GetTime() - s_SetupBuiltAt >= 1.0);
        if (!s_SetupItems.empty() && (shortcutsBack || KeyFiles::Gen() != s_SetupKeysGen))
            BuildSetupItems();
        if (s_SetupFolderSeq == 0) return;
        const Storage::FolderCheck r = Storage::LastFolderCheck();
        if (r.Seq != s_SetupFolderSeq) return;
        s_SetupFolderSeq   = 0;
        s_SetupFolder      = r.Ok ? SetupCheck::EKnown::Yes : SetupCheck::EKnown::No;
        s_SetupFolderError = r.Error;
        if (!s_SetupItems.empty()) BuildSetupItems();
    }

    // --- The settings' look (docs/design.md, "Settings window") ------------------------------------

    // A group's title inside a settings tab: some space above (not for the tab's first group), the
    // title in the folder colour, and a line under it.
    void SettingsHeading(const char* aTitle, bool aFirst = false)
    {
        if (!aFirst)
        {
            ImGui::Spacing();
            ImGui::Spacing();
        }
        ImGui::TextColored(kFolderColor, "%s", aTitle);
        ImGui::Separator();
    }

    // A settings tab's Advanced section, last in the tab: its heading, only while Advanced options
    // are on. False: draw nothing. A tab the Advanced tab's note doesn't name gets no section.
    bool AdvancedHeading(Advanced::EPlace aPlace)
    {
        if (!s_AdvancedOn || !Advanced::Listed(aPlace)) return false;
        SettingsHeading(T("Advanced"));
        return true;
    }

    // "(?)" after the last item (under it when it doesn't fit): the longer explanation shows when
    // it's hovered.
    void HelpMarker(const char* aText)
    {
        const float right = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
        if (ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x + UiFont::TextWidth("(?)") <= right) ImGui::SameLine();
        ImGui::TextDisabled("(?)");
        if (ImGui::IsItemHovered())
        {
            ImGui::BeginTooltip();
            UiFont::PushTooltipWrap();
            ImGui::TextUnformatted(aText);
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }
    }

    // --- The test checklists (docs/design.md, "Test checklists") ------------------------------------
    // in-game-tests.md and screenshots.md from a folder the owner chooses (none is built in), with a
    // pass / fail / skip and a note per check and "taken" per picture, saved in checklist.json.
    // Only in builds made on the owner's PC (CHATMSG_PERF_RECORDER), and opened only with Advanced
    // options on, like the frame recorder; an open window stays when they're turned off, for the
    // checks and pictures that need them off. Not in any published release, so not in the wiki.

#ifdef CHATMSG_PERF_RECORDER
    bool s_TestsOpen = false; // the In-game tests window
    bool s_ShotsOpen = false; // the Screenshots needed window
    UiFont::WindowFit s_TestsFit;
    UiFont::WindowFit s_ShotsFit;

    Checklist::Lists   s_ChkLists;
    Checklist::Results s_ChkResults;
    size_t s_ChkTotal = 0, s_ChkMarked = 0, s_ChkPassed = 0, s_ShotTotal = 0, s_ShotTaken = 0; // counted when a mark changes

    // checklist.json is read on the writer thread; the job leaves its result here.
    enum class EChkLoad { NotLoaded, Loading, Ready, Failed };
    EChkLoad    s_ChkLoad = EChkLoad::NotLoaded;
    std::string s_ChkLoadError;
    struct ChkLoaded
    {
        bool               Done = false;
        bool               Ok   = false;
        Checklist::Results Results;
        std::string        Error;
    };
    std::mutex s_ChkLoadMutex; // held only to hand the result over, never during file work
    ChkLoaded  s_ChkLoaded;

    bool   s_ChkDirty   = false; // marks changed: saved a moment later (a note is typed letter by letter)
    double s_ChkSaveAt  = 0.0;
    bool   s_ChkHideDone = false;
    bool   s_ChkShowPassed = false; // passed checks are hidden unless this is ticked
    double s_ChkCopiedUntil   = 0.0;
    double s_ShotsCopiedUntil = 0.0;

    // The two lists are read and parsed on the writer thread, when a window opens, on Reload and
    // after a folder was chosen; the newest read's job leaves them here.
    bool        s_ChkFolderKnown = false; // the setting was looked up (once, on first open)
    std::string s_ChkFolder;              // where the lists are ("" until one is chosen)
    std::string s_ChkFolderError;         // the folder dialog failed
    bool        s_ListsWanted = false;    // read them (again)
    uint64_t    s_ListsAsked  = 0;        // the newest read asked for
    uint64_t    s_ListsUsed   = 0;        // the one whose lists are in use: the same when nothing's on its way
    std::mutex  s_ListsMutex;             // held only to hand the lists over, never during file work
    uint64_t    s_ListsDone = 0;          // the read s_ListsRead is from
    Checklist::Lists s_ListsRead;

    void CountChecklist()
    {
        s_ChkTotal = s_ChkMarked = s_ChkPassed = s_ShotTotal = s_ShotTaken = 0;
        for (const Checklist::Session& se : s_ChkLists.TestList.Sessions)
            for (const Checklist::Check& c : se.Checks)
            {
                s_ChkTotal++;
                if (Checklist::Done(s_ChkResults, c)) s_ChkMarked++;
                if (Checklist::Passed(s_ChkResults, c)) s_ChkPassed++;
            }
        for (const Checklist::ShotGroup& g : s_ChkLists.Shots)
            for (const Checklist::Shot& sh : g.Shots)
            {
                s_ShotTotal++;
                const auto m = s_ChkResults.Shots.find(sh.File);
                if (m != s_ChkResults.Shots.end() && m->second.Taken && !Checklist::Stale(m->second, sh)) s_ShotTaken++;
            }
    }

    void ReadChecklists()
    {
        const uint64_t seq = ++s_ListsAsked;
        Storage::Post([seq, folder = s_ChkFolder] {
            Checklist::Lists l;
            try { l = Checklist::ReadLists(folder); }
            catch (const std::exception&) // out of memory, say: still an answer, so "Reading" ends
            {
                l = {};
                l.TestsFile.State = l.ShotsFile.State = Checklist::EFile::Unreadable;
            }
            std::lock_guard<std::mutex> lock(s_ListsMutex);
            s_ListsDone = seq;
            s_ListsRead = std::move(l);
        }, "checklists");
    }

    // While a window is open: the lists, when they're wanted, and on first open the marks (both
    // from the writer thread).
    void EnsureChecklists()
    {
        if (!s_ChkFolderKnown)
        {
            s_ChkFolderKnown = true;
            s_ChkFolder      = Checklist::FolderFromSettings(Storage::LoadSettings());
            LogF(LOGL_INFO, "Test checklists: in this build (%s; %s).", Checklist::kMarker, FolderDialog::kMarker);
        }
        if (s_ListsWanted)
        {
            s_ListsWanted = false;
            if (!s_ChkFolder.empty()) ReadChecklists();
        }
        if (s_ChkLoad != EChkLoad::NotLoaded) return;
        s_ChkLoad = EChkLoad::Loading;
        s_ChkLoadError.clear();
        Storage::Post([] {
            ChkLoaded r;
            std::string text;
            bool missing = false;
            if (Storage::ReadHomeFile(Checklist::kResultsFile, Checklist::kMaxFile, text, missing))
                r.Ok = Checklist::ParseResults(text, r.Results, r.Error);
            else if (missing) r.Ok = true; // nothing marked yet
            else r.Error = TR("it couldn't be read, or it's bigger than 1 MB");
            r.Done = true;
            std::lock_guard<std::mutex> lock(s_ChkLoadMutex);
            s_ChkLoaded = std::move(r);
        });
    }

    // The file's marks in use; marks made while it loaded win over the file's.
    void UseLoadedMarks(Checklist::Results& aFile)
    {
        for (auto& [id, m] : s_ChkResults.Checks) aFile.Checks[id] = m;
        for (auto& [file, m] : s_ChkResults.Shots) aFile.Shots[file] = m;
        s_ChkResults = std::move(aFile);
        s_ChkLoad    = EChkLoad::Ready;
    }

    // A window opened from a button or the Quick Access menu: the lists are read again (they may
    // have changed), and so is a checklist.json that failed to load (the window told the player to
    // fix or delete it).
    void OpenChecklistWindow(bool& aOpen)
    {
        if (!aOpen) s_ListsWanted = true;
        aOpen = true;
        if (s_ChkLoad == EChkLoad::Failed) s_ChkLoad = EChkLoad::NotLoaded;
    }

    void SaveChecklistNow()
    {
        if (s_ChkLoad == EChkLoad::Loading) return; // still dirty: saved once the file is in
        s_ChkDirty = false;
        if (s_ChkLoad != EChkLoad::Ready && s_ChkLoad != EChkLoad::Failed) return;
        // checklist.json only when it was read: never over a file that wasn't (Failed).
        const bool json = s_ChkLoad == EChkLoad::Ready;
        auto text = std::make_shared<const std::string>(json ? Checklist::ResultsJson(s_ChkResults) : std::string());
        // And checklist_report.txt, the report as Copy report gives it plus the pictures taken:
        // a copy to read or paste if the game crashes (built here, once per save, not per frame).
        // Written even when checklist.json wasn't read: then it's the only copy of this session's marks.
        const std::time_t now = std::time(nullptr);
        std::tm utc{};
        gmtime_s(&utc, &now);
        char when[32];
        std::strftime(when, sizeof(when), "%Y-%m-%d %H:%M:%S UTC", &utc);
        std::string report = Checklist::ReportFile(s_ChkLists, s_ChkResults, BuildStamp::Text(), when,
                                                   HostInfo::NexusVersion(), ReportLanguages(), HostInfo::System());
        if (!json)
            report = "checklist.json wasn't read, so this has only the marks made since the game started, "
                     "not the ones in that file.\r\n" + report;
        auto reportText = std::make_shared<const std::string>(std::move(report));
        Storage::Post([text, reportText, json] {
            if (json && !Storage::WriteText(Storage::HomeDir() / Checklist::kResultsFile, *text))
                LogF(LOGL_WARNING, "Test checklists: %s couldn't be saved.", Checklist::kResultsFile);
            if (!Storage::WriteText(Storage::HomeDir() / Checklist::kReportFile, *reportText))
                LogF(LOGL_WARNING, "Test checklists: %s couldn't be saved.", Checklist::kReportFile);
        }, "checklist");
    }

    void MarkChecklistChanged()
    {
        CountChecklist();
        s_ChkDirty  = true;
        s_ChkSaveAt = ImGui::GetTime() + 1.0;
    }

    // The lists just read, in use from the next frame.
    void TakeReadLists()
    {
        Checklist::Lists l;
        {
            std::lock_guard<std::mutex> lock(s_ListsMutex);
            if (s_ListsDone != s_ListsAsked) return; // not there yet, or an older read's
            l = std::move(s_ListsRead);
            s_ListsRead = {};
        }
        s_ListsUsed = s_ListsAsked;
        Checklist::Use(s_ChkLists, std::move(l));
        const auto log = [](const char* aFile, const Checklist::ListFile& aInfo) {
            if (aInfo.State == Checklist::EFile::Ok)
                LogF(LOGL_INFO, "Test checklists: %s read (last changed %s).", aFile, aInfo.Date.c_str());
            else LogF(LOGL_WARNING, "Test checklists: %s wasn't read (reason %d).", aFile, static_cast<int>(aInfo.State));
        };
        log(Checklist::kTestsFile, s_ChkLists.TestsFile);
        log(Checklist::kShotsFile, s_ChkLists.ShotsFile);
        CountChecklist();
    }

    // The folder dialog has ended: a folder picked is saved and its lists are read.
    void TakePickedFolder()
    {
        std::string folder, error;
        switch (FolderDialog::Take(folder, error))
        {
        case FolderDialog::EResult::Picked:
            if (!Checklist::ValidFolder(folder))
            {
                s_ChkFolderError = T("That folder can't be used: choose one on a drive or a network share.");
                break;
            }
            s_ChkFolder = folder;
            if (!Storage::SaveSetting(Checklist::kFolderSetting, folder))
                LogF(LOGL_WARNING, "Test checklists: the folder couldn't be saved.");
            ReadChecklists();
            break;
        case FolderDialog::EResult::Failed:
            s_ChkFolderError = Fmt(T("Windows' folder window couldn't be opened (%s)."), error.c_str());
            break;
        default: break; // still open, or closed without a choice: nothing changes
        }
    }

    // Once a frame (a few compares while nothing's going on): the lists, a chosen folder and the
    // marks coming in, and saving.
    void ChecklistStep()
    {
        if (FolderDialog::IsOpen()) TakePickedFolder();
        if (s_ListsUsed != s_ListsAsked) TakeReadLists();
        if (s_ChkLoad == EChkLoad::Loading)
        {
            ChkLoaded r;
            {
                std::lock_guard<std::mutex> lock(s_ChkLoadMutex);
                if (!s_ChkLoaded.Done) return;
                r = std::move(s_ChkLoaded);
                s_ChkLoaded = {};
            }
            if (r.Ok)
            {
                UseLoadedMarks(r.Results);
                if (s_ChkDirty) s_ChkSaveAt = ImGui::GetTime(); // marks made while it loaded: saved now
            }
            else
            {
                s_ChkLoad      = EChkLoad::Failed;
                s_ChkLoadError = r.Error;
                LogF(LOGL_WARNING, "Test checklists: %s wasn't read (%s); marks aren't saved.", Checklist::kResultsFile, r.Error.c_str());
            }
            CountChecklist();
        }
        if (s_ChkDirty && ImGui::GetTime() >= s_ChkSaveAt) SaveChecklistNow();
    }

    void SetCheckResult(const Checklist::Check& aCheck, Checklist::EResult aResult)
    {
        Checklist::SetResult(s_ChkResults.Checks[aCheck.Id], aCheck, aResult, BuildStamp::Text());
        MarkChecklistChanged();
    }

    const char* ResultWord(Checklist::EResult aResult)
    {
        switch (aResult)
        {
        case Checklist::EResult::Pass: return T("Pass");
        case Checklist::EResult::Fail: return T("Fail");
        case Checklist::EResult::Skip: return T("Skip");
        default:                       return "";
        }
    }

    // Why aFile's last read failed, as a sentence.
    std::string ListProblem(const char* aFile, Checklist::EFile aState)
    {
        switch (aState)
        {
        case Checklist::EFile::Missing:  return Fmt(T("%s isn't in this folder."), aFile);
        case Checklist::EFile::TooBig:   return Fmt(T("%s is bigger than 1 MB, so it wasn't read."), aFile);
        case Checklist::EFile::NotAList: return Fmt(T("%s isn't a list this build can read (or it's only half saved)."), aFile);
        default:                         return Fmt(T("%s couldn't be read."), aFile);
        }
    }

    // The windows' top: the folder and its buttons, which list is shown, and the marks' state.
    // False: there's no list to show yet.
    bool DrawChecklistTop(const char* aFile, const Checklist::ListFile& aInfo)
    {
        const bool reading = s_ListsUsed != s_ListsAsked;
        if (s_ChkFolder.empty())
            ImGui::TextUnformatted(T("Choose the folder with in-game-tests.md and screenshots.md: the docs folder of "
                                     "the repository, or any other folder that has them."));
        else ImGui::TextDisabled(T("Folder: %s"), s_ChkFolder.c_str());
        UiFont::Row row;
        if (FolderDialog::IsOpen())
        {
            if (ImGui::Button(T("Show the folder window"))) FolderDialog::ToFront();
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Windows' folder window is open, perhaps behind the game."));
        }
        else if (ImGui::Button(T("Choose folder...")))
        {
            s_ChkFolderError.clear();
            if (!FolderDialog::Open(T("Choose the folder with in-game-tests.md and screenshots.md"), s_ChkFolder))
                s_ChkFolderError = T("Windows' folder window couldn't be opened.");
        }
        if (!s_ChkFolder.empty())
        {
            row.Next(UiFont::ButtonWidth(T("Reload")));
            if (ImGui::Button(T("Reload")) && !reading) s_ListsWanted = true;
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", T("Reads both lists again. They're also read each time you open one of these windows."));
        }
        if (!s_ChkFolderError.empty()) ImGui::TextColored(kErrorColor, "%s", s_ChkFolderError.c_str());
        if (aInfo.State != Checklist::EFile::NotRead && aInfo.State != Checklist::EFile::Ok)
        {
            ImGui::TextColored(kErrorColor, "%s", ListProblem(aFile, aInfo.State).c_str());
            if (aInfo.Shown) ImGui::TextColored(kErrorColor, "%s", T("The list below is the one read before."));
        }
        if (!aInfo.Shown)
        {
            if (reading) ImGui::TextDisabled("%s", T("Reading the lists..."));
            return false;
        }
        ImGui::TextDisabled(T("%s, last changed %s."), aFile, aInfo.Date.c_str());
        if (s_ChkLoad == EChkLoad::Loading) ImGui::TextDisabled(T("Loading your marks..."));
        else if (s_ChkLoad == EChkLoad::Failed)
            ImGui::TextColored(kErrorColor, T("checklist.json in the addon folder wasn't read (%s). Your marks aren't saved "
                                              "there until you fix or delete it; checklist_report.txt keeps a copy "
                                              "of the ones you make now."), s_ChkLoadError.c_str());
        return true;
    }

    // A collapsing header's text, cut with "..." to fit the window (the header doesn't wrap).
    // aCut is set when it was cut; the caller shows the full text in a tooltip.
    std::string FitHeaderText(const std::string& aFull, bool& aCut)
    {
        const ImGuiStyle& st = ImGui::GetStyle();
        const float room = ImGui::GetContentRegionAvail().x - ImGui::GetFontSize() - st.FramePadding.x * 3.0f;
        aCut = false;
        if (ImGui::CalcTextSize(aFull.c_str()).x <= room) return aFull;
        aCut = true;
        size_t lo = 0, hi = aFull.size(); // longest prefix (at a character boundary) that fits with "..."
        while (lo < hi)
        {
            size_t mid = (lo + hi + 1) / 2;
            while (mid > lo && (static_cast<unsigned char>(aFull[mid]) & 0xC0) == 0x80) mid--;
            if (mid == lo) break;
            if (ImGui::CalcTextSize((aFull.substr(0, mid) + "...").c_str()).x <= room) lo = mid;
            else hi = mid - 1;
        }
        return aFull.substr(0, lo) + "...";
    }

    // The commands a step of a check (or of an intro) asks you to run, each with a Copy button,
    // since the window's text can't be selected. The copy is ready to paste in PowerShell (a script
    // call in the repository folder, a line on the addon folder's files anywhere): "<addon>" is
    // filled in (built only on hover or click).
    void DrawCommands(const std::vector<std::string>& aCommands)
    {
        for (size_t i = 0; i < aCommands.size(); ++i)
        {
            ImGui::PushID(static_cast<int>(i));
            const bool copy = ImGui::SmallButton(T("Copy"));
            const bool hover = ImGui::IsItemHovered();
            ImGui::SameLine();
            ImGui::TextDisabled("%s", aCommands[i].c_str());
            if (copy || hover)
            {
                const std::string filled = Checklist::FillCommand(aCommands[i], PathText::Utf8(Storage::AddonDir()));
                if (copy) ImGui::SetClipboardText(filled.c_str());
                if (hover && Checklist::ScriptCall(aCommands[i]))
                    ImGui::SetTooltip(T("Copies this command, ready to paste in PowerShell in the repository folder:\n%s"),
                                      filled.c_str());
                else if (hover)
                    ImGui::SetTooltip(T("Copies this command, ready to paste in any PowerShell window:\n%s"), filled.c_str());
            }
            ImGui::PopID();
        }
    }

    // A check's text or a session's intro: each step with its commands right under it (owner, 2026-12-19).
    void DrawSteps(const std::vector<Checklist::Step>& aSteps, bool aIntro)
    {
        for (size_t i = 0; i < aSteps.size(); ++i)
        {
            if (aIntro) ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
            ImGui::TextUnformatted(aSteps[i].Text.c_str());
            if (aIntro) ImGui::PopStyleColor();
            if (aSteps[i].Commands.empty()) continue;
            ImGui::PushID(static_cast<int>(i));
            ImGui::Indent();
            DrawCommands(aSteps[i].Commands);
            ImGui::Unindent();
            ImGui::PopID();
        }
    }

    void DrawCheck(const Checklist::Check& aCheck)
    {
        const auto found = s_ChkResults.Checks.find(aCheck.Id);
        const Checklist::Mark* m = found == s_ChkResults.Checks.end() ? nullptr : &found->second;
        const bool old = m && Checklist::Old(*m, aCheck);
        // A passed check is hidden: it moves to Done in the docs with the next update. "Show
        // passed checks" brings it back (to clear a Pass made by mistake).
        if (!s_ChkShowPassed && Checklist::Passed(s_ChkResults, aCheck)) return;
        if (s_ChkHideDone && Checklist::Done(s_ChkResults, aCheck)) return;
        ImGui::PushID(aCheck.Id.c_str());
        ImGui::Separator();
        const std::string head = aCheck.Title.empty() ? aCheck.Id : aCheck.Id + ". " + aCheck.Title;
        if (aCheck.Retest) // it was run before, and a change (or a fix) means it's due again
        {
            ImGui::TextColored(kWarnColor, "%s", T("Re-test"));
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", T("This check was run before. A change since means it needs running again."));
            ImGui::SameLine();
        }
        ImGui::TextColored(kFolderColor, "%s", head.c_str());
        DrawSteps(aCheck.Steps, false);
        if (old) // gone once a result is picked or a note is typed (Checklist::SetResult, SetNote)
        {
            const char* result = m->Result == Checklist::EResult::None ? T("no result") : ResultWord(m->Result);
            const std::string commit = Checklist::Commit(m->Build);
            const std::string last = m->Note.empty()
                ? Fmt(T("Last time: %s (with %s)"), result, commit.c_str())
                : Fmt(T("Last time: %s (with %s): \"%s\""), result, commit.c_str(), m->Note.c_str());
            ImGui::TextDisabled("%s", last.c_str());
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", T("The check changed since then: run it again. This line goes once you pick a result or type a note."));
        }
        const Checklist::EResult cur = m && !old ? m->Result : Checklist::EResult::None;
        if (ImGui::RadioButton(T("Pass"), cur == Checklist::EResult::Pass)) SetCheckResult(aCheck, Checklist::EResult::Pass);
        ImGui::SameLine();
        if (ImGui::RadioButton(T("Fail"), cur == Checklist::EResult::Fail)) SetCheckResult(aCheck, Checklist::EResult::Fail);
        ImGui::SameLine();
        if (ImGui::RadioButton(T("Skip"), cur == Checklist::EResult::Skip)) SetCheckResult(aCheck, Checklist::EResult::Skip);
        if (m && m->Result != Checklist::EResult::None)
        {
            ImGui::SameLine();
            if (ImGui::SmallButton(T("Clear"))) SetCheckResult(aCheck, Checklist::EResult::None);
        }
        char note[Checklist::kMaxNote + 1] = {};
        if (m && !old) std::snprintf(note, sizeof(note), "%s", m->Note.c_str());
        ImGui::SetNextItemWidth(-FLT_MIN);
        ForgetOldUndo("##note", note);
        if (ImGui::InputTextWithHint("##note", T("Note (optional)"), note, sizeof(note)))
        {
            Checklist::SetNote(s_ChkResults.Checks[aCheck.Id], aCheck, note, BuildStamp::Text());
            MarkChecklistChanged();
        }
        ImGui::PopID();
    }

    void DrawTestsWindow()
    {
        if (!s_TestsOpen) return;
        EnsureChecklists();
        UiFont::BeforeBegin(s_TestsFit, ImVec2(620.0f, 700.0f), ImVec2(380.0f, 300.0f));
        const bool shown = ImGui::Begin(T("In-game tests###chatmsg_tests"), &s_TestsOpen, ImGuiWindowFlags_NoCollapse);
        UiFont::AfterBegin(s_TestsFit);
        if (!shown)
        {
            ImGui::End();
            return;
        }
        ImGui::PushTextWrapPos(0.0f);
        if (!DrawChecklistTop(Checklist::kTestsFile, s_ChkLists.TestsFile))
        {
            ImGui::PopTextWrapPos();
            ImGui::End();
            return;
        }
        ImGui::Text(T("%zu of %zu checks marked, %zu of them passed."), s_ChkMarked, s_ChkTotal, s_ChkPassed);
        UiFont::Row row;
        if (ImGui::Button(T("Copy report")))
        {
            ImGui::SetClipboardText(Checklist::Report(s_ChkLists.TestList, s_ChkResults, BuildStamp::Text(), HostInfo::NexusVersion(),
                                                     ReportLanguages(), HostInfo::System(), s_ChkLists.TestsFile.Date).c_str());
            s_ChkCopiedUntil = ImGui::GetTime() + 3.0;
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip(T("Copies the report template with your marks filled in:\nok, FAIL, skip, or changed, and your notes."));
        row.Next(ImGui::GetFrameHeight() + UiFont::TextWidth(T("Hide marked checks")));
        ImGui::Checkbox(T("Hide marked checks"), &s_ChkHideDone);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Also hides the checks marked Fail or Skip."));
        row.Next(ImGui::GetFrameHeight() + UiFont::TextWidth(T("Show passed checks")));
        ImGui::Checkbox(T("Show passed checks"), &s_ChkShowPassed);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", T("Passed checks are hidden: they move to the Done section of docs\\in-game-tests.md "
                                      "with the next update. Tick this to see them again, for example to clear a Pass "
                                      "made by mistake."));
        if (ImGui::GetTime() < s_ChkCopiedUntil)
        {
            ImGui::SameLine();
            ImGui::TextDisabled(T("Copied."));
        }
        for (const Checklist::Session& se : s_ChkLists.TestList.Sessions)
        {
            if (se.Checks.empty()) continue; // everything in it is done
            size_t marked = 0, passed = 0;
            for (const Checklist::Check& c : se.Checks)
            {
                if (Checklist::Done(s_ChkResults, c)) marked++;
                if (Checklist::Passed(s_ChkResults, c)) passed++;
            }
            if (!s_ChkShowPassed && passed == se.Checks.size()) continue; // all passed: nothing left to do here
            const std::string full = Fmt(T("%s. %s (priority %d): %zu of %zu marked"), se.Letter.c_str(), se.Title.c_str(),
                                         se.Priority, marked, se.Checks.size());
            bool cut = false;
            const std::string label = FitHeaderText(full, cut) + "###chk_session_" + se.Letter;
            const bool open = ImGui::CollapsingHeader(label.c_str());
            if (cut && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", full.c_str());
            if (!open) continue;
            ImGui::Indent();
            ImGui::PushID(se.Letter.c_str());
            DrawSteps(se.IntroSteps, true);
            ImGui::PopID();
            if (!se.Needs.empty()) ImGui::TextDisabled(T("Needs: %s"), se.Needs.c_str());
            for (const Checklist::Check& c : se.Checks) DrawCheck(c);
            ImGui::Unindent();
        }
        ImGui::PopTextWrapPos();
        ImGui::End();
    }

    // The screenshot mode (ScreenshotMode.h; docs/design.md, "Screenshot mode"): the window only asks;
    // ScreenshotStep (above Ui::Init) does it at the start of the next frame.
    bool s_DemoStartAsked = false;                          // Use the demo library
    const ScreenshotMode::GroupSetup* s_ShotSetup = nullptr; // Set up this group
    int  s_ShotSetupStep  = 0;                              // its next step (0: none going on)
    std::string s_ShotSetupDone;                            // the title of the group set up last

    // At the window's top, also while there's no list to show: the way back is always here.
    void DrawScreenshotMode()
    {
        using ScreenshotMode::EMode;
        using ScreenshotMode::ENote;
        const Storage::DemoState demo = Storage::DemoNow();
        if (Storage::DemoRun())
        {
            if (demo.Mode == EMode::Back)
                ImGui::TextColored(kWarnColor, "Reload the addon in Nexus (or restart the game) to get back to your own library, "
                                               "settings and window places.");
            else
            {
                ImGui::TextColored(kWarnColor, "Screenshot mode is on: this is the demo library. Your own library and settings "
                                               "aren't touched.");
                if (ImGui::Button("Back to my own library")) Storage::EndDemoLater();
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("From the next time the addon is loaded. Your windows go back where they were, too.");
            }
            ImGui::Separator();
            return;
        }
        if (demo.Note == ENote::NotEnded)
            ImGui::TextColored(kWarnColor, "The last screenshot run didn't end cleanly, so you're back in your own library.");
        else if (demo.Note == ENote::NoDemo)
            ImGui::TextColored(kWarnColor, "The demo folder was missing or couldn't be read, so this is your own library.");
        else if (demo.Note == ENote::NoSwitch)
            ImGui::TextColored(kWarnColor, "screenshot_mode.json couldn't be written, so this is your own library.");
        if (demo.Failed) ImGui::TextColored(kErrorColor, "The demo folder couldn't be made (see the Nexus log). Nothing changed.");
        if (demo.Working) ImGui::TextDisabled("Making the demo library...");
        else if (demo.Mode == EMode::On)
        {
            ImGui::TextColored(kWarnColor, "Reload the addon in Nexus to start with the demo library.");
            if (ImGui::Button("Stay in my own library")) Storage::ClearDemoLater();
        }
        else if (demo.Mode == EMode::Off)
        {
            if (ImGui::Button("Use the demo library")) s_DemoStartAsked = true;
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("Screenshot mode: after you reload the addon in Nexus, it uses a made-up library and settings of\n"
                                  "their own (the demo folder in the addon's folder) until you come back. Your own files aren't\n"
                                  "written meanwhile. Each group below then has a set-up button.");
        }
        ImGui::Separator();
    }

    // Under an open group's text.
    void DrawGroupSetup(const std::string& aTitle)
    {
        const ScreenshotMode::GroupSetup* setup = ScreenshotMode::FindGroup(aTitle);
        if (!setup)
        {
            ImGui::TextDisabled("%s", ScreenshotMode::ByHandGroup(aTitle)
                                          ? "No set-up button for this group: it's done by hand."
                                          : "This build has no set-up for this group (new, or its heading changed).");
            return;
        }
        if (!Storage::DemoRun()) return; // the player's own library is never set up
        if (ImGui::Button("Set up this group") && s_ShotSetupStep == 0)
        {
            s_ShotSetup     = setup;
            s_ShotSetupStep = 1;
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Puts a fresh demo library in, and sets the settings, windows and Advanced options box for this group.\n"
                              "What you changed in the demo library since is gone.");
        if (s_ShotSetupDone == aTitle)
        {
            ImGui::SameLine();
            ImGui::TextDisabled("Set up last.");
        }
        ImGui::TextUnformatted(setup->ByHand);
    }

    void DrawShotsWindow()
    {
        if (!s_ShotsOpen) return;
        EnsureChecklists();
        UiFont::BeforeBegin(s_ShotsFit, ImVec2(560.0f, 640.0f), ImVec2(360.0f, 300.0f));
        const bool shown = ImGui::Begin(T("Screenshots needed###chatmsg_shots"), &s_ShotsOpen, ImGuiWindowFlags_NoCollapse);
        UiFont::AfterBegin(s_ShotsFit);
        if (!shown)
        {
            ImGui::End();
            return;
        }
        ImGui::PushTextWrapPos(0.0f);
        DrawScreenshotMode();
        if (!DrawChecklistTop(Checklist::kShotsFile, s_ChkLists.ShotsFile))
        {
            ImGui::PopTextWrapPos();
            ImGui::End();
            return;
        }
        ImGui::Text(T("%zu of %zu pictures ticked as taken."), s_ShotTaken, s_ShotTotal);
        ImGui::TextDisabled(T("Save each picture in docs\\images\\ under its file name; tools\\update_screenshots.ps1 does the rest."));
        if (ImGui::Button(T("Copy the list of taken pictures")))
        {
            ImGui::SetClipboardText(Checklist::ShotsReport(s_ChkLists.Shots, s_ChkResults, BuildStamp::Text(),
                                                          s_ChkLists.ShotsFile.Date).c_str());
            s_ShotsCopiedUntil = ImGui::GetTime() + 3.0;
        }
        if (ImGui::GetTime() < s_ShotsCopiedUntil)
        {
            ImGui::SameLine();
            ImGui::TextDisabled(T("Copied."));
        }
        for (size_t gi = 0; gi < s_ChkLists.Shots.size(); gi++)
        {
            const Checklist::ShotGroup& g = s_ChkLists.Shots[gi];
            bool cut = false;
            const std::string label = FitHeaderText(g.Title, cut) + "###shot_group_" + std::to_string(gi);
            const bool open = ImGui::CollapsingHeader(label.c_str());
            if (cut && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", g.Title.c_str());
            if (!open) continue;
            ImGui::Indent();
            if (!g.Setup.empty()) ImGui::TextDisabled("%s", g.Setup.c_str());
            DrawGroupSetup(g.Title);
            for (const Checklist::Shot& sh : g.Shots)
            {
                ImGui::PushID(sh.File.c_str());
                ImGui::Separator();
                const auto found = s_ChkResults.Shots.find(sh.File);
                const bool stale = found != s_ChkResults.Shots.end() && Checklist::Stale(found->second, sh);
                bool taken = found != s_ChkResults.Shots.end() && found->second.Taken && !stale;
                if (ImGui::Checkbox("##taken", &taken))
                {
                    Checklist::ShotMark& w = s_ChkResults.Shots[sh.File];
                    w.Taken = taken;
                    w.Build = BuildStamp::Text();
                    w.Hash  = sh.Hash;
                    MarkChecklistChanged();
                }
                ImGui::SameLine();
                ImGui::TextColored(kFolderColor, "#%d %s", sh.Number, sh.File.c_str());
                if (stale) ImGui::TextColored(kWarnColor, T("Its row changed since you ticked it: check it again."));
                ImGui::TextUnformatted(sh.What.c_str());
                if (!sh.Retake.empty()) ImGui::TextColored(kWarnColor, T("Retake: %s"), sh.Retake.c_str());
                ImGui::TextDisabled(T("%s. Used in: %s."), sh.Status.c_str(), sh.UsedIn.c_str());
                ImGui::PopID();
            }
            ImGui::Unindent();
        }
        ImGui::PopTextWrapPos();
        ImGui::End();
    }
#endif

    // Settings > Advanced, after the frame recorder: the two windows' buttons.
    void DrawChecklistButtons()
    {
#ifdef CHATMSG_PERF_RECORDER
        if (!s_AdvancedOn) return;
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextUnformatted(T("Test checklists (only in builds made on your own PC)"));
        ImGui::TextWrapped(T("The in-game tests and the screenshots still needed, read from a folder you choose, so a "
                             "changed list needs no new DLL. Mark each check and tick each picture; your marks are kept in checklist.json in "
                             "the addon folder, with the build they were made with. checklist_report.txt next to it "
                             "has the report as Copy report gives it, updated with each mark, in case the game closes."));
        UiFont::Row row;
        if (ImGui::Button(T("In-game tests"))) OpenChecklistWindow(s_TestsOpen);
        row.Next(UiFont::ButtonWidth(T("Screenshots needed")));
        if (ImGui::Button(T("Screenshots needed"))) OpenChecklistWindow(s_ShotsOpen);
#endif
    }

    // "Sending": Wait until I've finished typing in chat (ChatWait.h), with its delay.
    void DrawChatWaitOption()
    {
        if (ImGui::Checkbox(T("Wait until I've finished typing in chat"), &s_WaitForChat))
        {
            if (!Storage::SaveSetting(ChatWait::kSetting, s_WaitForChat))
                LogF(LOGL_WARNING, "The wait for chat setting couldn't be saved.");
        }
        HelpMarker(T("On: a macro you send with Send now, the quick menu or an on-screen button while the game's chat "
                     "box is open waits "
                     "instead (so does a click in a scheduled macro's box), and goes out once you've closed chat and the delay below has passed. A small box shows "
                     "it, with Cancel. It isn't sent if you change map, or if chat stays open for 60 seconds. Hotkeys "
                     "never wait: while you type, their keys are letters. Off: such a macro isn't sent, and you're "
                     "told why. The game only tells addons that one of its text boxes is open, so typing in another "
                     "one (the Trading Post's search, for example) counts as chat too."));
        ImGui::AlignTextToFramePadding();
        if (!s_WaitForChat) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
        ImGui::TextUnformatted(T("Send it this long after chat closes:"));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(Px(90.0f));
        int sec = s_WaitForChatSec;
        if (!s_WaitForChat) ImGui::TextUnformatted(std::to_string(s_WaitForChatSec).c_str()); // greyed out, not editable
        else if (InputNumber("##chatwait_sec", &sec, 1, 1))
        {
            sec = ChatWait::ClampDelay(sec);
            if (sec != s_WaitForChatSec)
            {
                s_WaitForChatSec = sec;
                if (!Storage::SaveSetting(ChatWait::kDelaySetting, s_WaitForChatSec))
                    LogF(LOGL_WARNING, "The wait for chat delay couldn't be saved.");
            }
        }
        ImGui::SameLine();
        ImGui::TextUnformatted(T("seconds (2 to 10)"));
        if (!s_WaitForChat) ImGui::PopStyleVar();
    }

    // "Scheduled macros": the sound when a box becomes ready or due, for every macro without a choice of its own. The
    // sound and the volume are never greyed: a macro with its own tick uses them also while this one is off.
    void DrawScheduledSoundOption()
    {
        const auto save = [](const char* aKey, const auto& aValue) {
            if (!Storage::SaveSetting(aKey, aValue)) LogF(LOGL_WARNING, "The scheduled macros' sound settings couldn't be saved.");
        };
        if (ImGui::Checkbox(T("Play a sound when a scheduled macro is due"), &s_Sound.On)) save(Sound::kOnSetting, s_Sound.On);
        HelpMarker(T("Once, when a scheduled macro's box is ready to start or due. Its border pulses for a few seconds either way.\n\n"
                     "This is the default for every scheduled macro. Each one can have its own choice, in its Schedule section.\n\n"
                     "The volume counts for all of them: at 0 nothing plays. The game's own volume sliders don't change it, but the "
                     "game's volume in Windows' volume mixer does."));
        ImGui::PushID("scheduled_sound");
        ImGui::Indent();
        const float labels = std::max(UiFont::TextWidth(T("Default sound")), UiFont::TextWidth(T("Volume")));
        UiFont::Row row;
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(T("Default sound"));
        if (DrawSoundPicker(0, s_Sound.Name, false, true, row)) save(Sound::kNameSetting, s_Sound.Name);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(T("Volume"));
        ImGui::SameLine(0.0f, labels - UiFont::TextWidth(T("Volume")) + ImGui::GetStyle().ItemSpacing.x); // under the list
        ImGui::SetNextItemWidth(Px(200.0f));
        ImGui::SliderInt("##volume", &s_Sound.Volume, 0, 100, "%d%%", ImGuiSliderFlags_AlwaysClamp | ImGuiSliderFlags_NoInput);
        if (ImGui::IsItemDeactivatedAfterEdit()) save(Sound::kVolumeSetting, s_Sound.Volume); // once, when it's let go
        ImGui::Unindent();
        ImGui::PopID();
    }

    // The General tab's Advanced section: clearing a clipboard the paste can't put back
    // (docs/design.md, "Pasting characters the code page lacks").
    void DrawGeneralAdvanced()
    {
        if (!AdvancedHeading(Advanced::EPlace::GeneralTab)) return;
        if (ImGui::Checkbox(Localization::Lookup(Advanced::ClearLabel()), &s_ClearClipboard))
        {
            if (!Storage::SaveSetting(Advanced::kClearSetting, s_ClearClipboard))
                LogF(LOGL_WARNING, "The clear clipboard setting couldn't be saved.");
        }
        HelpMarker(T("A line with characters that can't be typed on this PC is pasted into chat, which needs your "
                     "clipboard for a moment. Text on it is always put back. Off (the default): while it holds a "
                     "picture, a file or anything else without text, such a line isn't sent. On: the clipboard is "
                     "cleared right before the paste, without asking, and the send log says so. Lines that are "
                     "typed never touch the clipboard."));
        ImGui::TextDisabled("%s", T("What's on the clipboard then is lost and can't be brought back."));
    }

    // The Advanced tab. "Advanced options": one box for the features most players never need
    // (Advanced.h). [?] opens the wiki page that explains it. Then where those features show
    // (Advanced::Places), and the local builds' tools.
    void DrawAdvancedOption()
    {
        if (ImGui::Checkbox(T("Advanced options"), &s_AdvancedOn))
        {
            if (!Storage::SaveSetting(Advanced::kSetting, s_AdvancedOn)) LogF(LOGL_WARNING, "The advanced options setting couldn't be saved.");
            if (s_AdvancedOn) SyncLinks(true);  // catch up with files changed while it was off
            if (!s_SetupItems.empty()) BuildSetupItems(); // its "Advanced options: off" line comes or goes
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("[?]##advanced_help")) OpenWebPageOrError(kAdvancedHelpUrl, T("[?] next to Advanced options"));
        if (ImGui::IsItemHovered())
        {
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            ImGui::SetTooltip(T("Opens the wiki page about advanced options:\n%s"), kAdvancedHelpUrl);
        }
        ImGui::TextWrapped(T("Shows extra features most players never need: text file links, hotkey cooldowns, editing "
                           "lines as Raw text, importing a whole library, Keep hotkeys on import, Refresh map list and "
                           "clearing the clipboard for a pasted line. Off: they're hidden and don't work, but "
                           "nothing you set is deleted."));
        if (!s_AdvancedOn)
        {
            const Advanced::InUse in = Advanced::Count(s_Tree);
            if (in.Linked > 0)
                ImGui::TextColored(kWarnColor, T("%zu macro(s) linked to a text file: they can't be sent while this is off."), in.Linked);
            if (in.Cooldowns > 0)
                ImGui::TextColored(kWarnColor, T("%zu macro(s) with a cooldown: it's ignored while this is off."), in.Cooldowns);
        }
        ImGui::Spacing();
        ImGui::TextUnformatted(s_AdvancedOn ? T("These places have advanced options now:")
                                            : T("Tick it and these places get advanced options:"));
        for (const Advanced::Place& p : Advanced::Places())
        {
            ImGui::Bullet();
            ImGui::TextWrapped("%s", Localization::Lookup(p.Text));
        }
        DrawFrameRecorder();
        DrawChecklistButtons();
#ifdef CHATMSG_CHAR_LAB
        CharLabUi::DrawButton(s_AdvancedOn); // the character lab (CharLab.h), only in builds made on the owner's PC
#endif
    }

    // The options page's map list: when the GW2 API's list was last fetched (on the first run,
    // weekly, and when the language changes; Refresh map list is in the tab's Advanced section).
    void DrawMapListOptions()
    {
        const MapNames::State st = MapNames::GetState();
        if (st.Refreshing) ImGui::TextUnformatted(T("Map list: loading from the GW2 API..."));
        else if (st.Listed == 0) ImGui::TextUnformatted(T("Map list: not loaded yet."));
        else
        {
            char when[32] = "?";
            const std::time_t t = static_cast<std::time_t>(st.ListedAt);
            std::tm local{};
            if (localtime_s(&local, &t) == 0) std::strftime(when, sizeof(when), "%Y-%m-%d %H:%M", &local);
            ImGui::Text(T("Map list: %zu maps, from %s."), st.Listed, when);
        }
        HelpMarker(T("Map names for the filters' map search and {map}, in your language where the GW2 API has "
                     "it. It's fetched on the first run, once a week, after a game update, and when you change "
                     "the language."));
        if (!st.LastError.empty()) ImGui::TextColored(kWarnColor, T("The last refresh failed: %s"), st.LastError.c_str());
    }

    // The Library tab's Advanced section: the list refreshes by itself anyway.
    void DrawLibraryAdvanced()
    {
        if (!AdvancedHeading(Advanced::EPlace::LibraryTab)) return;
        if (MapNames::GetState().Refreshing) ImGui::TextDisabled("%s", T("Map list: loading from the GW2 API..."));
        else if (ImGui::Button(T("Refresh map list"))) MapNames::RefreshNow();
    }

    void DrawLanguageOptions()
    {
        const std::vector<Languages::Entry>& list = Languages::List();
        const std::string& choice = Languages::Choice();
        const std::string nexusId = Languages::NexusLanguage();
        std::string nexusName = nexusId;
        for (const Languages::Entry& e : list)
            if (e.Id == nexusId) nexusName = e.DisplayName;
        const std::string follow = Fmt(T("Follow Nexus (%s)"), nexusName.c_str());
        std::string current = follow;
        if (choice != Languages::kFollowNexus)
        {
            current = choice; // a chosen language whose file is gone shows its id
            if (!Languages::UsesFolder()) current = Fmt(T("%s (a language file: turn on language files below)"), choice.c_str());
            for (const Languages::Entry& e : list)
                if (e.Id == choice) current = LanguageLabel(e);
        }
        ImGui::SetNextItemWidth(Px(320.0f));
        if (ImGui::BeginCombo(T("Language"), current.c_str()))
        {
            if (ImGui::Selectable(follow.c_str(), choice == Languages::kFollowNexus)) Languages::Choose(Languages::kFollowNexus);
            for (const Languages::Entry& e : list)
            {
                ImGui::PushID(e.Id.c_str());
                if (ImGui::Selectable(LanguageLabel(e).c_str(), choice == e.Id)) Languages::Choose(e.Id);
                if (ImGui::IsItemHovered() && e.FromFolder)
                    ImGui::SetTooltip(T("From %s in your localization folder, made for version %s.\n"
                                        "%zu text(s) were left out by the checks (English is shown for them)."),
                                      e.File.c_str(), e.AddonVersion.empty() ? "?" : e.AddonVersion.c_str(), e.Skipped);
                ImGui::PopID();
            }
            ImGui::EndCombo();
        }
        ImGui::TextDisabled("%s", T("The language of this addon's text. \"Follow Nexus\" uses the language set in Nexus' own options."));
        if (Languages::ActiveId() == "en" && nexusId != "en" && choice == Languages::kFollowNexus)
            ImGui::TextDisabled("%s", T("This addon has no translation for that language yet, so it's shown in English."));
        // Your own language files: their own small opt-in (not Advanced options), since they're an
        // untrusted input and the folder isn't read at all while it's off (docs/design.md, "Languages").
        SettingsHeading(T("Your own language files"));
        bool own = Languages::UsesFolder();
        if (ImGui::Checkbox(T("Use language files from the localization folder"), &own)) Languages::UseFolder(own);
        if (!own)
        {
            ImGui::TextDisabled("%s", T("For a language this addon doesn't include yet, from a file someone made for it."));
            return;
        }
        for (const Languages::Entry& e : list)
            if (e.Id == Languages::ActiveId() && e.FromFolder && e.FromNewer)
                ImGui::TextColored(kWarnColor, T("%s was made for a newer version of this addon. Everything this version understands is "
                                                 "used; the rest is shown in English."), e.File.c_str());
        UiFont::Row row;
        if (ImGui::SmallButton(T("Open localization folder"))) OpenFolderOrError(Languages::Folder(), T("Open localization folder"));
        row.Next(UiFont::ButtonWidth(T("Reload language files")));
        if (ImGui::SmallButton(T("Reload language files")))
        {
            Languages::RequestReload();
            s_LangReloadClicked = true;
        }
        ImGui::TextWrapped("%s", T("To add a language, put its .json file in <GW2>\\addons\\GW2_Chat_Messages\\localization\\ and click "
                                   "Reload. Every file is checked before it's used, but only use files from this addon's GitHub "
                                   "page (the localization folder there)."));
    }

    void ShowLanguageProblems()
    {
        const std::vector<std::string> problems = Languages::TakeProblems();
        if (problems.empty()) return;
        const char* action = s_LangReloadClicked ? T("Clicked Reload language files in the addon's options")
                                                 : T("Started the game (the addon read its language files)");
        for (const std::string& p : problems) ShowError(action, p);
        s_LangReloadClicked = false;
    }
}

// --- Backups (docs/design.md, "Backups") ---------------------------------------------------------

namespace
{
    constexpr const char* kBackupsSetting  = "backups";
    constexpr double      kBackupCheckSec  = 60.0;   // how often the schedule is looked at
    constexpr double      kBackupRetrySec  = 3600.0; // after a backup couldn't be written
    constexpr char kRestoreBackupPopup[] = TX("Restore this backup?###chatmsg_restore_backup");
    constexpr const char* kUnitLabels[] = {TX("hour(s)"), TX("day(s)"), TX("week(s)"), TX("month(s)")};

    Backups::Settings        s_Backup;
    std::vector<std::string> s_BackupNames;             // files in the backups folder
    double                   s_BackupCheckAt = 0.0;     // ImGui time of the next look at the schedule
    uint64_t                 s_BackupSkipGen = ~0ull;   // the library was unchanged (or empty) at this edit
    Backups::EKind           s_BackupSkipKind = Backups::EKind::Backup;
    std::string              s_BackupInfo;              // "Backed up as ..." under the button

    // What the Restore tab shows for one backup (read once per file name).
    struct BackupInfo
    {
        bool        Ok = false;
        size_t      Folders = 0, Macros = 0;
        std::string Error;
    };
    std::map<std::string, BackupInfo> s_BackupInfos;
    std::string s_RestoreName;          // the backup the Restore? popup is about
    bool        s_RestoreOpenRequest = false;
    // The settings are drawn in two places (Nexus' page and our Settings window): the Restore
    // confirmation opens in the one whose button was clicked, never in the other.
    bool        s_SettingsInOwnWindow = false; // which one is drawing now
    bool        s_RestoreRequestOwn   = false; // which one asked

    enum class EBackup { Made, Unchanged, Failed };

    // At the start and on Refresh (both a click or the game starting): the folder's file names.
    void RefreshBackupNames() { s_BackupNames = Storage::BackupNames(); }

    // Backups run on the writer thread (Storage::Post): the library becomes JSON here, on the
    // render thread that owns it; reading the last backup, writing, listing and deleting happen
    // there. One at a time; PollBackups picks up the result.
    struct BackupDone
    {
        EBackup                  Result = EBackup::Failed;
        bool                     Manual = false; // Back up now
        uint64_t                 Gen    = 0;     // s_TreeGen when it was started
        Backups::EKind           Kind   = Backups::EKind::Backup;
        std::string              Name;           // the file made (Made)
        std::vector<std::string> Names;          // the backups folder afterwards
    };
    std::mutex                              s_BackupDoneMutex; // guards the three results below
    std::optional<BackupDone>               s_BackupDone;      // a finished backup
    std::optional<std::vector<std::string>> s_BackupListed;    // the once-a-minute look at the folder
    std::map<std::string, BackupInfo>       s_BackupInfoDone;  // the Restore tab's reads
    bool                  s_BackupRunning = false; // a backup job is posted, its result not in yet
    bool                  s_BackupManualWanted = false; // Back up now was clicked while one was running
    std::atomic<bool>     s_StopBackupReads{false};     // Ui::Shutdown: skip the Restore tab's reads still waiting
    constexpr size_t      kBackupReadsInFlight = 2;     // Restore tab reads posted at a time
    bool                  s_BackupListing = false; // the same for the folder listing
    std::set<std::string> s_BackupInfoAsked;       // Restore tab: reads posted, results not in yet

    // On the writer thread: writes a backup of aJson (null: a newer version's library, whose
    // file is copied as it is, since this build would write it in its own way), then deletes the
    // oldest of that kind beyond aKeep. Without aForce, nothing is written when the newest one
    // of that kind is the same. Only Storage and Backups functions: nothing of the UI.
    EBackup WriteBackupFile(const std::shared_ptr<const nlohmann::json>& aJson, Backups::EKind aKind, int aKeep,
                            bool aForce, std::string& aName)
    {
        if (Storage::BackupsDir().empty()) return EBackup::Failed;
        std::string text;
        if (aJson) text = Storage::JsonText(*aJson);
        else if (!Storage::ReadLibraryText(text)) return EBackup::Failed;
        if (!aForce)
        {
            const std::time_t newest = Backups::Newest(Storage::BackupNames(), aKind);
            std::string old;
            if (newest != 0 && Storage::ReadBackupText(Backups::FileName(aKind, newest), old) && old == text)
                return EBackup::Unchanged;
        }
        const std::string name = Backups::FileName(aKind, std::time(nullptr));
        if (!Storage::WriteBackup(name, text))
        {
            LogF(LOGL_WARNING, "The backup %s couldn't be written.", name.c_str());
            return EBackup::Failed;
        }
        LogF(LOGL_INFO, "Backed up the macros as %s.", name.c_str());
        aName = name;
        for (const std::string& old : Backups::ToDelete(Storage::BackupNames(), aKind, aKeep))
        {
            if (old == name) continue; // never the one just made (a clock set back)
            Storage::DeleteBackup(old);
        }
        return EBackup::Made;
    }

    // Starts a backup of the library as it is now: the copy for it is made a slice a frame
    // (StepCopy), then PostBackup hands it to the writer thread. False while one is still running.
    bool StartBackup(Backups::EKind aKind, int aKeep, bool aForce, bool aManual)
    {
        if (s_BackupRunning) return false;
        s_BackupRunning = true;
        PerfRec::Event(aManual ? "backup now" : "backup");
        BackupAsk ask;
        ask.Kind   = aKind;
        ask.Keep   = aKeep;
        ask.Force  = aForce;
        ask.Manual = aManual;
        // A newer version's library is copied as the file it is (WriteBackupFile): no copy needed.
        if (s_Tree.FromNewerVersion()) PostBackup(nullptr, ask, s_TreeGen);
        else s_CopyForBackup = ask;
        return true;
    }

    // aCopy null: a newer version's library (its file is copied as it is).
    void PostBackup(const std::shared_ptr<const Tree>& aCopy, const BackupAsk& aAsk, uint64_t aGen)
    {
        Storage::Post([copy = aCopy, aAsk, aGen] {
            BackupDone d;
            d.Manual = aAsk.Manual;
            d.Gen    = aGen;
            d.Kind   = aAsk.Kind;
            try
            {
                std::shared_ptr<const nlohmann::json> json;
                if (copy) json = std::make_shared<const nlohmann::json>(copy->ToJson());
                d.Result = WriteBackupFile(json, aAsk.Kind, aAsk.Keep, aAsk.Force, d.Name);
                d.Names  = Storage::BackupNames();
            }
            catch (const std::exception& e)
            {
                LogF(LOGL_WARNING, "The backup failed: %s", e.what());
                d.Result = EBackup::Failed;
            }
            // Always handed back, or s_BackupRunning would never clear.
            std::lock_guard<std::mutex> lock(s_BackupDoneMutex);
            s_BackupDone = std::move(d);
        });
    }

    // --- Library order: the setting and the "Sort A-Z?" window ---------------------------------

    void SetManualSort(bool aOn)
    {
        s_ManualSort = aOn;
        s_SortedGen  = ~0ull; // turned off: sorted at the next frame
        if (!Storage::SaveSetting(LibraryOrder::kSetting, aOn))
            LogF(LOGL_WARNING, "The \"arrange the library by hand\" setting couldn't be saved.");
    }

    // Unticking "Arrange the library by hand" sorts the library: a backup of the order as it is
    // comes first. The copy is made at once (a click, not every frame), so it's the order before
    // the sort; the writer thread turns it into JSON and writes it, as a backup or a safety copy
    // (whichever is in effect), and it counts as one of the copies kept. The setting goes off
    // only once it's written (FinishSortBackup). False when it can't even start: then nothing
    // is sorted.
    bool BackUpBeforeSorting()
    {
        if (s_SortBackup.load() == static_cast<int>(ESortBackup::Waiting)) return true; // one is on its way already
        if (Storage::BackupsDir().empty()) return false;
        MacroTree::TreeCopier copier;
        copier.Start(s_Tree);
        while (!copier.Step(4096)) {}
        std::shared_ptr<const Tree> copy = copier.Take();
        if (!copy) return false;
        const Backups::EKind kind = Backups::Kind(s_Backup);
        const int            keep = Backups::KeepInEffect(s_Backup);
        s_SortBackup = static_cast<int>(ESortBackup::Waiting);
        Storage::Post([copy, kind, keep] {
            ESortBackup result = ESortBackup::Failed;
            try
            {
                std::string name;
                const auto json = std::make_shared<const nlohmann::json>(copy->ToJson());
                if (WriteBackupFile(json, kind, keep, true, name) == EBackup::Made) result = ESortBackup::Made;
                else LogF(LOGL_WARNING, "The backup before sorting the library couldn't be written.");
            }
            catch (const std::exception& e)
            {
                LogF(LOGL_WARNING, "The backup before sorting the library failed: %s", e.what());
            }
            s_SortBackup = static_cast<int>(result); // always handed back, or the setting would stay waiting
        });
        s_BackupCheckAt = 0.0; // the Restore tab lists it at the next look at the folder
        return true;
    }

    // Once a frame: the backup before unticking is in. Written: the setting goes off (and the
    // library is sorted at once, in KeepLibrarySorted). Not written: nothing is sorted, the
    // setting stays ticked, and the player is told.
    void FinishSortBackup()
    {
        const int state = s_SortBackup.load();
        if (state != static_cast<int>(ESortBackup::Made) && state != static_cast<int>(ESortBackup::Failed)) return;
        s_SortBackup = static_cast<int>(ESortBackup::None);
        if (state == static_cast<int>(ESortBackup::Made)) SetManualSort(false);
        else
            ShowError(T("Unticked \"Arrange the library by hand\""),
                      T("The backup of your library couldn't be written, so it wasn't sorted and \"Arrange the library "
                        "by hand\" stays ticked. Check the Nexus log, then try again."));
    }

    // The whole library, the folders of Chains, Scheduled and Schedule Chains, A-Z (never inside a chain).
    void SortWholeLibrary()
    {
        const bool a = LibraryOrder::Sort(s_Tree.Root(), true);
        const bool b = LibraryOrder::Sort(s_Tree.Chains(), true);
        const bool c = LibraryOrder::Sort(s_Tree.Scheduled(), true);
        const bool d = LibraryOrder::Sort(s_Tree.ScheduleChains(), true);
        if (a || b || c || d) MarkDirty();
    }

    // Asks before the library is sorted while it's arranged by hand: the toolbar's (or the empty
    // space's) Sort A-Z, or unticking "Arrange the library by hand". Drawn after the library
    // window, so the tree isn't being drawn when it changes.
    void DrawSortAskWindow()
    {
        if (s_SortAsk == ESortAsk::None) return;
        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        ImGui::SetNextWindowPos(ImVec2(screen.x * 0.5f, screen.y * 0.4f), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(std::min(Px(440.0f), screen.x * 0.9f), 0.0f), ImGuiCond_Always);
        static ESortAsk shown = ESortAsk::None; // in front when it opens (or its question changes), not every frame
        if (shown != s_SortAsk) ImGui::SetNextWindowFocus();
        shown = s_SortAsk;
        bool open = true;
        bool confirm = false;
        if (ImGui::Begin(T("Sort A-Z?###chatmsg_sortask"), &open,
                         ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoResize))
        {
            ImGui::PushTextWrapPos(0.0f);
            if (s_SortAsk == ESortAsk::SortAll)
            {
                ImGui::TextWrapped("%s", T("You have chosen to arrange the library by hand. Clicking this button could move "
                                           "folders and macros from where you set them. Is this what you want to do?"));
                ImGui::TextDisabled("%s", T("\"Arrange the library by hand\" stays ticked. A chain's macros keep their order."));
            }
            else
            {
                ImGui::TextWrapped("%s", T("Unticking \"Arrange the library by hand\" sorts the whole library A-Z now and keeps "
                                           "it sorted. Folders and macros could move from where you set them. Is this what "
                                           "you want to do?"));
                ImGui::TextDisabled("%s", T("A backup of the library as it is now is made first (Settings, Backups). "
                                            "A chain's macros keep their order."));
            }
            ImGui::Spacing();
            confirm = ImGui::Button(T("Confirm"), ImVec2(UiFont::ButtonWidth(T("Confirm")) + Px(24.0f), 0.0f));
            ImGui::SameLine();
            if (ImGui::Button(T("Cancel"), ImVec2(UiFont::ButtonWidth(T("Cancel")) + Px(24.0f), 0.0f))) open = false;
            ImGui::PopTextWrapPos();
        }
        ImGui::End();
        if (confirm)
        {
            if (s_SortAsk == ESortAsk::SortAll) SortWholeLibrary();
            else if (s_Tree.FromNewerVersion()) SetManualSort(false); // read-only: never sorted (KeepLibrarySorted)
            else if (BackUpBeforeSorting()) {} // unticked once the backup is written (FinishSortBackup)
            else
                ShowError(T("Unticked \"Arrange the library by hand\""),
                          T("The backup of your library couldn't be made (the backups folder is missing), so it wasn't "
                            "sorted and \"Arrange the library by hand\" stays ticked. Check the Nexus log."));
            s_SortAsk = ESortAsk::None;
        }
        if (!open || s_SortAsk == ESortAsk::None)
        {
            s_SortAsk = ESortAsk::None;
            shown     = ESortAsk::None;
        }
    }

    // Restore tab entries whose file is gone.
    void ForgetMissingBackupInfos()
    {
        for (auto it = s_BackupInfos.begin(); it != s_BackupInfos.end();)
        {
            const bool there = std::find(s_BackupNames.begin(), s_BackupNames.end(), it->first) != s_BackupNames.end();
            it = there ? std::next(it) : s_BackupInfos.erase(it);
        }
    }

    constexpr double kMapCheckSec = 60.0;
    double           s_MapCheckAt = 0.0;

    // Once a minute: the game's build, so a game update fetches the map list again (MapNames).
    void CheckMapList()
    {
        if (ImGui::GetTime() < s_MapCheckAt) return;
        s_MapCheckAt = ImGui::GetTime() + kMapCheckSec;
        MapNames::Check(s_Mumble ? s_Mumble->Context.BuildID : 0);
    }

    // With the folder's names fresh from the writer thread: is the schedule's backup due?
    void StartBackupIfDue()
    {
        if (s_BackupRunning) return;
        const Backups::EKind kind = Backups::Kind(s_Backup);
        if (!Backups::IsDue(Backups::Newest(s_BackupNames, kind), std::time(nullptr), Backups::UnitInEffect(s_Backup),
                            Backups::EveryInEffect(s_Backup)))
            return;
        if (s_Tree.Root().Children.empty() && !s_Tree.HasChains() && !s_Tree.HasScheduled() &&
            !s_Tree.HasScheduleChains() && s_Tree.Trash().empty())
        {
            s_BackupSkipGen = s_TreeGen; // an empty library isn't worth a copy
            s_BackupSkipKind = kind;
            return;
        }
        StartBackup(kind, Backups::KeepInEffect(s_Backup), false, false);
    }

    // Once a minute: the user's schedule, or the weekly safety copy while backups are off. The
    // folder is listed on the writer thread; StartBackupIfDue runs when its names are in.
    void CheckBackups()
    {
        if (ImGui::GetTime() < s_BackupCheckAt) return;
        s_BackupCheckAt = ImGui::GetTime() + kBackupCheckSec;
        if (Storage::AddonDir().empty()) return;
        const Backups::EKind kind = Backups::Kind(s_Backup);
        if (s_TreeGen == s_BackupSkipGen && kind == s_BackupSkipKind) return; // nothing new to back up
        if (s_BackupRunning || s_BackupListing) return;
        s_BackupListing = true;
        Storage::Post([] {
            std::vector<std::string> names;
            try { names = Storage::BackupNames(); }
            catch (const std::exception& e) { LogF(LOGL_WARNING, "The backups folder couldn't be listed: %s", e.what()); }
            std::lock_guard<std::mutex> lock(s_BackupDoneMutex);
            s_BackupListed = std::move(names);
        }, "backup-list");
    }

    void PollBackupResults();

    // Once a frame: results from the writer thread, then a Back up now that had to wait.
    void PollBackups()
    {
        PollBackupResults();
        if (s_BackupManualWanted && !s_BackupRunning)
        {
            s_BackupManualWanted = false;
            StartBackup(Backups::EKind::Backup, Backups::Clamped(s_Backup).Keep, true, true);
        }
    }

    void PollBackupResults()
    {
        std::optional<BackupDone> done;
        std::optional<std::vector<std::string>> listed;
        {
            std::lock_guard<std::mutex> lock(s_BackupDoneMutex);
            done.swap(s_BackupDone);
            listed.swap(s_BackupListed);
        }
        if (listed)
        {
            s_BackupListing = false;
            s_BackupNames = std::move(*listed);
            ForgetMissingBackupInfos();
            StartBackupIfDue();
        }
        if (!done) return;
        s_BackupRunning = false;
        if (done->Result != EBackup::Failed || !done->Names.empty()) s_BackupNames = std::move(done->Names);
        ForgetMissingBackupInfos();
        if (done->Manual)
        {
            if (done->Result == EBackup::Made) s_BackupInfo = Fmt(T("Backed up as %s."), done->Name.c_str());
            else
            {
                s_BackupInfo.clear();
                ShowError(T("Clicked Back up now in the addon's options"),
                          T("The backup couldn't be written (one may have been made this second already). Check the Nexus log."));
            }
            return;
        }
        switch (done->Result)
        {
        case EBackup::Made: break;
        case EBackup::Unchanged:
            s_BackupSkipGen  = done->Gen; // look again after the next change
            s_BackupSkipKind = done->Kind;
            break;
        case EBackup::Failed: s_BackupCheckAt = ImGui::GetTime() + kBackupRetrySec; break;
        }
    }

    void SaveBackupSettings()
    {
        s_Backup = Backups::Clamped(s_Backup);
        if (!Storage::SaveSetting(kBackupsSetting, Backups::ToJson(s_Backup)))
            LogF(LOGL_WARNING, "The backup settings couldn't be saved.");
        s_BackupCheckAt = 0.0; // look at the new schedule now
        s_BackupSkipGen = ~0ull;
    }

    std::string ExampleBackupName() { return Backups::FileName(Backups::EKind::Backup, std::time(nullptr)); }

    void DrawBackupOptions()
    {
        if (ImGui::Checkbox(T("Make backups of my macros"), &s_Backup.Enabled)) SaveBackupSettings();

        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(T("Back up every"));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(Px(90.0f));
        int every = s_Backup.Every;
        if (InputNumber("##backup_every", &every, 1, 1) && every != s_Backup.Every)
        {
            s_Backup.Every = every;
            SaveBackupSettings();
        }
        ImGui::SameLine();
        ImGui::SetNextItemWidth(Px(140.0f));
        const int unit = static_cast<int>(s_Backup.Unit);
        if (ImGui::BeginCombo("##backup_unit", Localization::Lookup(kUnitLabels[unit])))
        {
            for (int i = 0; i < static_cast<int>(Backups::EUnit::Count); ++i)
                if (ImGui::Selectable(Localization::Lookup(kUnitLabels[i]), i == unit) && i != unit)
                {
                    s_Backup.Unit = static_cast<Backups::EUnit>(i);
                    SaveBackupSettings(); // brings "every" into the new unit's range
                }
            ImGui::EndCombo();
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip(T("Up to 48 hours, 30 days, 8 weeks or 12 months."));

        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(T("Copies to keep"));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(Px(90.0f));
        int keep = s_Backup.Keep;
        if (InputNumber("##backup_keep", &keep, 1, 5) && keep != s_Backup.Keep)
        {
            s_Backup.Keep = keep;
            SaveBackupSettings();
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(T("1 to 50."));
        ImGui::Spacing();

        ImGui::TextWrapped(T("Backups go into <GW2>\\addons\\GW2_Chat_Messages\\backups\\. Each file is named with the "
                             "date and time of the backup in UTC, for example %s."), ExampleBackupName().c_str());
        ImGui::TextWrapped(T("A backup is only made when your macros changed since the last one. When there are more "
                             "copies than you keep, the oldest are deleted."));
        if (!s_Backup.Enabled)
            ImGui::TextColored(kWarnColor, "%s", T("Backups are off."));
        if (!s_Backup.Enabled)
            ImGui::TextWrapped(T("While backups are off, the addon still quietly makes a safety copy of your macros once "
                                 "a week, in case macros.json is ever damaged. It keeps the last 4 and deletes the oldest "
                                 "when it makes a new one. They're on the Restore tab too."));

        const Backups::EKind kind = Backups::Kind(s_Backup);
        const std::time_t newest = Backups::Newest(s_BackupNames, kind);
        if (newest == 0) ImGui::TextDisabled("%s", kind == Backups::EKind::Backup ? T("No backup yet.") : T("No safety copy yet."));
        else
            ImGui::TextDisabled(kind == Backups::EKind::Backup ? T("Last backup: %s at %s UTC.") : T("Last safety copy: %s at %s UTC."),
                                Backups::DateText(newest).c_str(), Backups::TimeText(newest).c_str());

        UiFont::Row row;
        // Written on the writer thread: PollBackups shows "Backed up as ..." or the error. A click
        // while one is still being written does nothing (that one's result shows soon).
        if (ImGui::Button(T("Back up now")) && !StartBackup(Backups::EKind::Backup, Backups::Clamped(s_Backup).Keep, true, true))
            s_BackupManualWanted = true; // made as soon as the running one is done (PollBackups)
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip(T("Makes a backup now, even if nothing changed. It counts as one of the copies you keep."));
        row.Next(UiFont::ButtonWidth(T("Open the backups folder")));
        if (ImGui::Button(T("Open the backups folder"))) OpenFolderOrError(Storage::BackupsDir(), T("Open the backups folder"));
        if (!s_BackupInfo.empty()) ImGui::TextWrapped("%s", s_BackupInfo.c_str());
    }

    void RestoreBackup(const std::string& aName)
    {
        const char* action = T("Clicked Restore on the Restore tab of the addon's options");
        // Read-only: a restore would be saved over the newer version's macros.json, and Undo
        // restore couldn't write it back (a read-only library is never saved).
        if (s_Tree.FromNewerVersion())
        {
            ShowError(action, T("Your macros were saved by a newer version of the addon, so they're read-only and a backup "
                                "can't be restored over them. Update the addon first."));
            return;
        }
        Backups::EKind kind;
        std::time_t when = 0;
        MacroTree::Tree tree;
        std::string error;
        if (!Backups::ParseFileName(aName, kind, when) || !Storage::ReadBackup(aName, tree, error))
        {
            ShowError(action, Fmt(T("The backup %s couldn't be restored: %s"), aName.c_str(), error.c_str()));
            return;
        }
        CloseImport();
        s_UndoImport    = s_Tree.ToJson();
        s_UndoIsRestore = true;
        s_UndoText      = Fmt(T("Restored the backup from %s at %s UTC."), Backups::DateText(when).c_str(), Backups::TimeText(when).c_str());
        s_Tree       = std::move(tree);
        ApplyHeadings();
        // Linked macros sync again as at a start: a link file that exists wins, so a restore never
        // writes old lines into the user's .txt files.
        s_LinkStates.clear();
        s_LinkProblems.clear();
        s_SelectedId = 0;
        s_TrashSelId = 0;
        s_RawForId   = 0;
        CancelCapture();
        MarkDirty();
        s_ShowMainWindow     = true;
        s_OpenInLibraryFront = true; // its message and Undo restore are there: not behind the settings
    }

    void DrawRestoreBackupPopup()
    {
        if (s_RestoreOpenRequest && s_RestoreRequestOwn == s_SettingsInOwnWindow)
        {
            ImGui::OpenPopup(Localization::Lookup(kRestoreBackupPopup));
            s_RestoreOpenRequest = false;
        }
        if (!ImGui::BeginPopupModal(Localization::Lookup(kRestoreBackupPopup), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return;
        ImGui::PushTextWrapPos(Px(420.0f));
        Backups::EKind kind;
        std::time_t when = 0;
        const auto info = s_BackupInfos.find(s_RestoreName);
        if (Backups::ParseFileName(s_RestoreName, kind, when) && info != s_BackupInfos.end() && info->second.Ok)
        {
            ImGui::TextWrapped(T("Replace your whole library with the backup from %s at %s UTC (%zu folder(s), %zu macro(s))?"),
                               Backups::DateText(when).c_str(), Backups::TimeText(when).c_str(), info->second.Folders, info->second.Macros);
            ImGui::TextWrapped(T("Every folder and macro you have now is replaced, and so is the trash bin. Until the game "
                                 "closes, Undo restore in the library window puts your library back as it is now."));
            if (ImGui::Button(T("Restore"))) { RestoreBackup(s_RestoreName); ImGui::CloseCurrentPopup(); }
            ImGui::SameLine();
        }
        if (ImGui::Button(T("Cancel"))) ImGui::CloseCurrentPopup();
        ImGui::PopTextWrapPos();
        ImGui::EndPopup();
    }

    void DrawRestoreOptions()
    {
        ImGui::TextWrapped(T("Your backups and safety copies, newest first. Restore replaces your whole library with the "
                             "one in the backup."));
        UiFont::Row row;
        if (ImGui::Button(T("Refresh")))
        {
            s_BackupInfos.clear();
            s_BackupInfoAsked.clear(); // read again (a read still waiting is replaced, not doubled)
            RefreshBackupNames();
        }
        row.Next(UiFont::ButtonWidth(T("Open the backups folder")));
        if (ImGui::Button(T("Open the backups folder"))) OpenFolderOrError(Storage::BackupsDir(), T("Open the backups folder"));

        struct Row { std::string Name; Backups::EKind Kind; std::time_t When; };
        std::vector<Row> rows;
        for (const std::string& n : s_BackupNames)
        {
            Row r{n, Backups::EKind::Backup, 0};
            if (Backups::ParseFileName(n, r.Kind, r.When)) rows.push_back(std::move(r));
        }
        std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.When != b.When ? a.When > b.When : a.Name > b.Name; });
        if (rows.empty())
        {
            ImGui::TextDisabled("%s", T("There are no backups yet."));
            return;
        }

        // Each backup is read and counted on the writer thread: parsing a big library takes a
        // while, and the game keeps drawing meanwhile ("..." until it's in).
        {
            std::lock_guard<std::mutex> lock(s_BackupDoneMutex);
            for (auto& kv : s_BackupInfoDone)
            {
                s_BackupInfoAsked.erase(kv.first);
                s_BackupInfos[kv.first] = std::move(kv.second);
            }
            s_BackupInfoDone.clear();
        }
        // A few at a time, so a save posted meanwhile doesn't wait behind every backup's read.
        for (const Row& r : rows)
        {
            if (s_BackupInfoAsked.size() >= kBackupReadsInFlight) break;
            if (s_BackupInfos.count(r.Name) || s_BackupInfoAsked.count(r.Name)) continue;
            s_BackupInfoAsked.insert(r.Name);
            const std::string name = r.Name;
            // NOLINTNEXTLINE(bugprone-exception-escape): a job's exception is caught and counted by WorkQueue::RunSafely
            Storage::Post([name] {
                if (s_StopBackupReads) return; // unloading
                BackupInfo bi;
                try
                {
                    MacroTree::Tree tree;
                    bi.Ok = Storage::ReadBackup(name, tree, bi.Error);
                    if (bi.Ok)
                        for (const ESection s : {ESection::Library, ESection::Chains, ESection::Scheduled, ESection::ScheduleChains})
                            Tree::CountDescendants(tree.Top(s), &bi.Folders, &bi.Macros);
                }
                catch (const std::exception&)
                {
                    bi.Ok    = false;
                    bi.Error = TR("The file isn't a macro library.");
                }
                std::lock_guard<std::mutex> lock(s_BackupDoneMutex);
                s_BackupInfoDone[name] = std::move(bi);
            }, "backup-info:" + name);
        }

        // Widths: the button column is as wide as its button. Spare width goes to Type first, up to
        // its widest text (no wrapping), and only then after the button. v1.80 can't cap a stretch
        // column, so Type and the button column swap which one stretches: Type stretches until its
        // cell fits the text, then it's fixed at that width and the button column takes the rest,
        // until that column gets narrower than the button. Both checks read last frame's cells.
        bool anyBackup = false, anySafety = false;
        for (const Row& r : rows) (r.Kind == Backups::EKind::Backup ? anyBackup : anySafety) = true;
        // Exact widths rounded up (UiFont::OneLineWidth): CalcTextSize can round 111.03 down to 111,
        // and "Safety copy" then wrapped at every window width (AC4, 05e35d1).
        float typeW = UiFont::OneLineWidth(T("Type"));
        if (anyBackup) typeW = std::max(typeW, UiFont::OneLineWidth(T("Backup")));
        if (anySafety) typeW = std::max(typeW, UiFont::OneLineWidth(T("Safety copy")));
        const float buttonW = std::ceil(ImGui::CalcTextSize(T("Restore...")).x + ImGui::GetStyle().FramePadding.x * 2.0f);
        float typeAvail = -1.0f, buttonAvail = -1.0f;
        // Kept per window: Nexus' page and our Settings window can both show this tab at once.
        const ImGuiID typeFullId = ImGui::GetID("##backups_typefull");
        bool typeFull = ImGui::GetStateStorage()->GetBool(typeFullId, false);

        const ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit;
        if (ImGui::BeginTable("##backups", 6, flags))
        {
            ImGui::TableSetupColumn(T("Date (UTC)"));
            ImGui::TableSetupColumn(T("Time (UTC)"));
            ImGui::TableSetupColumn(T("Folders"));
            ImGui::TableSetupColumn(T("Macros"));
            if (typeFull)
            {
                ImGui::TableSetupColumn(T("Type"), ImGuiTableColumnFlags_WidthFixed, typeW);
                ImGui::TableSetupColumn("##restore", ImGuiTableColumnFlags_WidthStretch);
            }
            else
            {
                ImGui::TableSetupColumn(T("Type"), ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableSetupColumn("##restore", ImGuiTableColumnFlags_WidthFixed, buttonW);
            }
            ImGui::TableHeadersRow();
            for (const Row& r : rows)
            {
                ImGui::PushID(r.Name.c_str());
                ImGui::TableNextRow();
                // No wrapping up to Type: a column that sizes to its cells never grows past its title
                // when they wrap, and a date is wider than "Date (UTC)" in some fonts.
                ImGui::PushTextWrapPos(-1.0f);
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(Backups::DateText(r.When).c_str());
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", r.Name.c_str());
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(Backups::TimeText(r.When).c_str());
                const auto it = s_BackupInfos.find(r.Name);
                ImGui::TableNextColumn();
                if (it == s_BackupInfos.end()) ImGui::TextDisabled("...");
                else if (it->second.Ok) ImGui::Text("%zu", it->second.Folders);
                else
                {
                    ImGui::TextColored(kWarnColor, "%s", T("Can't be read"));
                    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", it->second.Error.c_str());
                }
                ImGui::TableNextColumn();
                if (it != s_BackupInfos.end() && it->second.Ok) ImGui::Text("%zu", it->second.Macros);
                ImGui::PopTextWrapPos();
                ImGui::TableNextColumn();
                if (typeAvail < 0.0f) typeAvail = ImGui::GetContentRegionAvail().x;
                ImGui::TextUnformatted(r.Kind == Backups::EKind::Backup ? T("Backup") : T("Safety copy"));
                ImGui::TableNextColumn();
                if (buttonAvail < 0.0f) buttonAvail = ImGui::GetContentRegionAvail().x;
                if (it != s_BackupInfos.end() && it->second.Ok && ImGui::SmallButton(T("Restore...")))
                {
                    s_RestoreName = r.Name;
                    s_RestoreOpenRequest = true; // opened below, outside the table's ID level
                    s_RestoreRequestOwn  = s_SettingsInOwnWindow;
                }
                ImGui::PopID();
            }
            ImGui::EndTable();
            // One pixel of slack one way only, so the two layouts can't take turns frame after frame
            // (rounding slack: the table hands out whole pixels; not a layout size).
            if (!typeFull && typeAvail >= typeW + 1.0f) typeFull = true;
            else if (typeFull && buttonAvail >= 0.0f && buttonAvail < buttonW) typeFull = false;
            ImGui::GetStateStorage()->SetBool(typeFullId, typeFull);
        }
    }
}

namespace
{
    // The General tab's "Check my setup": a button and the last check's list.
    // Settings > General > Game keys: where the hotkey warnings' game keys come from.
    void DrawGameKeysOptions()
    {
        const auto t = KeyFiles::Current();
        ImGui::PushTextWrapPos(0.0f);
        switch (t->Source)
        {
        case GameBinds::ESource::Saved:
            ImGui::TextWrapped(T("From your saved bindings (%s, %s)."), t->SavedName.c_str(), KeysDate(t->SourceTime).c_str());
            break;
        case GameBinds::ESource::Nexus:
            ImGui::TextWrapped(T("From Nexus' copy of your game keys (%s)."), KeysDate(t->SourceTime).c_str());
            break;
        default:
            ImGui::TextWrapped(T("Only GW2's default keys are known: no saved bindings and no copy in Nexus were found."));
            break;
        }
        HelpMarker(T("The hotkey editor warns when a hotkey is also a game key or a Nexus keybind. It reads the game "
                     "keys from the newer of your saved bindings (Documents\\Guild Wars 2\\InputBinds) and Nexus' "
                     "copy (<GW2>\\addons\\Nexus\\GameBinds.xml), and the keybinds of Nexus and its addons from "
                     "<GW2>\\addons\\Nexus\\InputBinds.json. These files are only read, never changed."));
        if (t->Source != GameBinds::ESource::Defaults && GameBinds::Stale(*t, static_cast<int64_t>(std::time(nullptr))))
            ImGui::TextColored(kWarnColor, T("Over 30 days old: save your bindings again if you've changed keys since."));
        if (t->AddonsRead) ImGui::TextDisabled(T("Nexus keybinds: %zu read."), t->Addons.size());
        for (const GameBinds::Table::Problem& p : t->Problems)
            ImGui::TextColored(kWarnColor, T("%s can't be used: %s"), p.File.c_str(), Localization::Lookup(p.Error));
        static bool s_StepsFromSettings = false;
        UiFont::Row row;
        if (ImGui::Button(T("How to save them..."))) s_StepsFromSettings = true;
        row.Next(UiFont::ButtonWidth(T("Read them again")));
        if (ImGui::Button(T("Read them again"))) KeyFiles::Refresh(ImGui::GetTime(), 0.0);
        row.Next(UiFont::ButtonWidth(T("Open the folder")));
        // The saved bindings' folder once there's a file in it, else the game's Documents folder
        // (the InputBinds folder only exists after a first Save Bindings).
        const std::filesystem::path folder = t->SavedDirFound ? KeyFiles::SavedFolder() : KeyFiles::SavedFolder().parent_path();
        if (ImGui::Button(T("Open the folder"))) OpenFolderOrError(folder, T("Open the folder"));
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", PathText::Utf8(folder).c_str());
        if (KeyFiles::Reading())
        {
            ImGui::SameLine();
            ImGui::TextDisabled(T("Reading..."));
        }
        ImGui::PopTextWrapPos();
        DrawKeyStepsPopup(s_StepsFromSettings);
    }

    void DrawSetupCheck(bool aScrollHere)
    {
        if (aScrollHere) ImGui::SetScrollHereY(0.0f);
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextDisabled(T("Checks what the addon needs to send your macros and save them. It never presses a key."));
        if (ImGui::Button(T("Check now"))) RunSetupCheck();
        if (!s_SetupItems.empty())
        {
            ImGui::SameLine();
            ImGui::TextDisabled(T("Checked at %s."), s_SetupWhen.c_str());
            for (const SetupCheck::Item& i : s_SetupItems)
            {
                ImVec4 colour = kOkColor;
                if (i.State == SetupCheck::EState::Problem) colour = kErrorColor;
                else if (i.State == SetupCheck::EState::Warn) colour = kWarnColor;
                else if (i.State == SetupCheck::EState::Later) colour = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
                ImGui::TextColored(colour, "%s", SetupCheck::StateWord(i.State));
                ImGui::SameLine();
                ImGui::TextUnformatted(i.Title.c_str());
                if (!i.Detail.empty())
                {
                    ImGui::Indent();
                    ImGui::TextDisabled("%s", i.Detail.c_str());
                    ImGui::Unindent();
                }
                if (i.Advanced)
                {
                    ImGui::Indent();
                    if (ImGui::SmallButton(T("Open the Advanced tab"))) ShowAdvancedTab();
                    ImGui::Unindent();
                }
            }
        }
        ImGui::PopTextWrapPos();
    }

    // "Use Pie UI's colours": always shown (it can be ticked before Pie UI is there), with a grey
    // line saying whether Pie UI is loaded. Its own opt-in, not behind Advanced options.
    void DrawPieThemeOption()
    {
        if (ImGui::Checkbox(T("Use Pie UI's colours in this addon's windows"), &s_PieThemeOn))
        {
            if (!Storage::SaveSetting(PieTheme::kSetting, s_PieThemeOn))
                LogF(LOGL_WARNING, "The Pie UI colours setting couldn't be saved.");
        }
        HelpMarker(T("Pie UI is another Nexus addon, with themes of its own. On: this addon's windows (the library, "
                     "the quick menu, Settings and the others, but not its page in Nexus' options) take the colours "
                     "of the theme you picked in Pie UI, and follow it when you change it there. Channel colours, "
                     "folder colours and warnings stay as they are. Off: Nexus' look, like other addons."));
        if (!PieUi::Loaded())
            ImGui::TextDisabled("%s", T("Pie UI isn't loaded, so this addon's windows keep Nexus' look."));
        else if (s_PieThemeOn && s_PieTheme.Count == 0)
            ImGui::TextDisabled("%s", T("Pie UI is loaded, but hasn't sent its colours yet."));
    }

    // Pie UI's colours around our windows only (never into Nexus' shared style), while the box is
    // ticked and a theme has arrived. Per frame: one atomic read, and about 50 pushes and pops.
    void PushPieTheme()
    {
        s_PiePushed = 0;
        PieUi::Get(s_PieTheme, s_PieThemeGen); // copies only when a new theme arrived
        if (!s_PieThemeOn || s_PieTheme.Count == 0) return;
        for (uint32_t i = 0; i < s_PieTheme.Count && i < ImGuiCol_COUNT; i++)
            ImGui::PushStyleColor(static_cast<ImGuiCol>(i), s_PieTheme.Colors[i]);
        s_PiePushed = static_cast<int>(std::min<uint32_t>(s_PieTheme.Count, ImGuiCol_COUNT));
    }

    void PopPieTheme()
    {
        if (s_PiePushed > 0) ImGui::PopStyleColor(s_PiePushed);
        s_PiePushed = 0;
    }

    // The settings' tabs as framed tabs, so they read as tabs and not a line of text (docs/design.md,
    // "Settings window"): a box with a border around each, the selected one filled, and more
    // padding. The colours come from the style in use (Nexus' or Pie UI's buttons), made opaque
    // enough to show, and the border from its text colour. Only around the tab bar and each tab
    // (not the tabs' contents); everything is put back after. ImGui v1.80 has no style var for
    // TabBorderSize, so it's saved and restored by hand. Sizes follow the font in use, not Px():
    // Nexus' page draws with Nexus' font, our window with the chosen text size.
    class SettingsTabStyle
    {
    public:
        SettingsTabStyle()
        {
            ImGuiStyle& st = ImGui::GetStyle();
            const ImVec4 text = st.Colors[ImGuiCol_Text];
            ImVec4 idle   = st.Colors[ImGuiCol_Button];
            ImVec4 hover  = st.Colors[ImGuiCol_ButtonHovered];
            idle.w        = std::max(idle.w, 0.45f);
            hover.w       = std::max(hover.w, 0.8f);
            const ImVec4 selected = Selected();
            ImGui::PushStyleColor(ImGuiCol_Tab, idle);
            ImGui::PushStyleColor(ImGuiCol_TabUnfocused, idle);
            ImGui::PushStyleColor(ImGuiCol_TabHovered, hover);
            ImGui::PushStyleColor(ImGuiCol_TabActive, selected);
            ImGui::PushStyleColor(ImGuiCol_TabUnfocusedActive, selected);
            ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(text.x, text.y, text.z, 0.45f));
            const float font = ImGui::GetFontSize();
            ImGui::PushStyleVar(ImGuiStyleVar_TabRounding, std::floor(font * 0.25f));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(std::floor(font * 0.5f), std::floor(font * 0.25f)));
            m_BorderSize     = st.TabBorderSize;
            st.TabBorderSize = std::max(1.0f, std::floor(font * 0.05f));
        }
        ~SettingsTabStyle()
        {
            ImGui::GetStyle().TabBorderSize = m_BorderSize;
            ImGui::PopStyleVar(2);
            ImGui::PopStyleColor(6);
        }
        SettingsTabStyle(const SettingsTabStyle&) = delete;
        SettingsTabStyle& operator=(const SettingsTabStyle&) = delete;

        // The selected tab's colour, also the line under the tabs that it joins.
        static ImVec4 Selected()
        {
            ImVec4 c = ImGui::GetStyle().Colors[ImGuiCol_ButtonActive];
            c.w      = 1.0f;
            return c;
        }

    private:
        float m_BorderSize = 0.0f;
    };

    bool SettingsTab(const char* aLabel, ImGuiTabItemFlags aFlags = 0)
    {
        const SettingsTabStyle style;
        return ImGui::BeginTabItem(aLabel, nullptr, aFlags);
    }

    // The version, the build and the links: at the bottom, under a line (owner, 2026-12-04).
    void DrawSettingsFooter()
    {
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text(T("Chat Messages %s"), kVersionText);
        ImGui::TextDisabled(T("Build %s"), BuildStamp::Text());
        DrawLink(T("Chat Messages on GitHub"), kRepositoryUrl);
        DrawLink(T("ArenaNet's macro policy"), kMacroPolicyUrl);
        if (LinkText(T("Licences"), T("Shows the licences of the open source code and fonts in this addon, here in the game."))) OpenLicences();
        ImGui::TextDisabled(T("This addon only sends chat messages you start yourself. Don't use it to automate gameplay."));
    }

    // A tab's contents, in a child region that fills the rest of the window and has the scroll bar,
    // so the tabs stay at the top (owner, 2026-12-17). Each tab has its own child (inside its tab
    // item's ID), so it keeps its own scroll position. The footer ends every tab. A child starts
    // without the parent's wrap position, so it pushes its own. Nexus' page may give us little room:
    // the child is never shorter than a few rows (its page then scrolls a little, as before).
    void BeginSettingsPage()
    {
        const float least = ImGui::GetFrameHeightWithSpacing() * 6.0f;
        ImGui::BeginChild("##page", ImVec2(0.0f, std::max(ImGui::GetContentRegionAvail().y, least)), false);
        ImGui::PushTextWrapPos(0.0f);
    }

    void EndSettingsPage()
    {
        DrawSettingsFooter();
        ImGui::PopTextWrapPos();
        ImGui::EndChild();
    }

    // The options page's settings, drawn in Nexus' page (Ui::RenderOptions) and in our Settings
    // window (docs/design.md, "Settings window"). One function, so both always show the same
    // settings: they read and write the same values, and a change in one shows in the other at
    // once. Pop-ups opened here open and draw at the calling window's own ID level.
    // The pinned favourites in their order (the settings' Quick menu part): drag a row by its handle
    // onto another to take its place, or use the arrows; X unpins. The rows are worked out when the
    // library changes (never a walk over it every frame).
    struct PinnedRow
    {
        uint64_t    Id = 0;
        std::string Label;
    };
    std::vector<PinnedRow> s_PinnedRows;
    uint64_t               s_PinnedRowsGen = ~0ull;
    constexpr const char*  kPinPayload     = "chatmsg_pinned_row";

    void DrawPinnedSettings()
    {
        if (s_PinnedRowsGen != s_TreeGen)
        {
            s_PinnedRowsGen = s_TreeGen;
            s_PinnedRows.clear();
            const QuickLists::Lists ls = QuickLists::Build(s_Tree, QuickLists::Recent(), 0, nullptr);
            for (const QuickLists::Favourite& f : ls.Favourites)
            {
                if (!f.Pinned) continue;
                const std::string path = MenuPath(*f.Item);
                s_PinnedRows.push_back({f.Item->Id, path.empty() ? f.Item->Name : f.Item->Name + "  (" + path + ")"});
            }
        }
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(T("Pinned favourites, in the order they're listed:"));
        HelpMarker(T("Pinned favourites sit at the top of the quick menu's Favourites. Pin one by right-clicking it in "
                     "the quick menu, or tick \"Pin to Favourites\" in its editor. Drag a handle, or use the arrows, "
                     "to change the order."));
        if (s_PinnedRows.empty())
        {
            ImGui::TextDisabled("%s", T("None yet."));
            return;
        }

        const float frame = ImGui::GetFrameHeight();
        const int   count = static_cast<int>(s_PinnedRows.size());
        uint64_t    unpin = 0, moveId = 0, moveTo = 0;
        for (int i = 0; i < count; i++)
        {
            const PinnedRow& row = s_PinnedRows[static_cast<size_t>(i)];
            ImGui::PushID(i);
            const float left   = ImGui::GetCursorScreenPos().x;
            const float right  = left + ImGui::GetContentRegionAvail().x;
            const float rowTop = ImGui::GetCursorScreenPos().y;
            UiFont::Row line;
            ImGui::AlignTextToFramePadding();
            GripHandle("##grip", frame, count > 1);
            if (ImGui::IsItemHovered() && !ImGui::GetDragDropPayload() && count > 1) ImGui::SetTooltip("%s", T("Drag to move this favourite"));
            if (count > 1 && ImGui::BeginDragDropSource())
            {
                ImGui::SetDragDropPayload(kPinPayload, &row.Id, sizeof(row.Id));
                ImGui::TextUnformatted(row.Label.c_str());
                ImGui::EndDragDropSource();
            }
            line.Next(UiFont::TextWidth(row.Label.c_str()));
            ImGui::TextUnformatted(row.Label.c_str());
            line.Next(frame);
            if (ImGui::ArrowButton("##up", ImGuiDir_Up) && i > 0) { moveId = row.Id; moveTo = s_PinnedRows[static_cast<size_t>(i - 1)].Id; }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Move up"));
            line.Next(frame);
            if (ImGui::ArrowButton("##down", ImGuiDir_Down) && i + 1 < count) { moveId = row.Id; moveTo = s_PinnedRows[static_cast<size_t>(i) + 1].Id; }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Move down"));
            line.Next(frame);
            if (ImGui::Button("X##unpin", ImVec2(frame, frame))) unpin = row.Id;
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T("Unpin (it stays a favourite)"));

            // A row takes the place of the one dropped on it: the line shows which side it lands on.
            const float rowBottom = ImGui::GetCursorScreenPos().y;
            if (const ImGuiPayload* peek = ImGui::GetDragDropPayload();
                peek && peek->IsDataType(kPinPayload) && peek->DataSize == sizeof(uint64_t) &&
                ImGui::BeginDragDropTargetCustom(ImRect(left, rowTop, right, rowBottom), ImGui::GetID("##pindrop")))
            {
                uint64_t dragged = 0;
                std::memcpy(&dragged, peek->Data, sizeof(dragged));
                int from = -1;
                for (int k = 0; k < count; k++)
                    if (s_PinnedRows[static_cast<size_t>(k)].Id == dragged) from = k;
                if (from >= 0 && from != i)
                {
                    if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload(kPinPayload, ImGuiDragDropFlags_AcceptBeforeDelivery |
                                                                                       ImGuiDragDropFlags_AcceptNoDrawDefaultRect))
                    {
                        const float half = ImGui::GetStyle().ItemSpacing.y * 0.5f;
                        DrawDropLine(left, right, from < i ? rowBottom - half : rowTop - half);
                        if (p->IsDelivery()) { moveId = dragged; moveTo = row.Id; }
                    }
                }
                ImGui::EndDragDropTarget();
            }
            ImGui::PopID();
        }
        // After the loop, so the list isn't changed while it's drawn.
        if (unpin != 0) { s_Tree.Unpin(unpin); MarkDirty(); }
        else if (moveId != 0 && s_Tree.MovePinnedTo(moveId, moveTo)) MarkDirty();
    }

    void DrawSettings(bool aOwnWindow)
    {
        s_SettingsInOwnWindow = aOwnWindow;
        if (!aOwnWindow) ImGui::TextDisabled(T("These settings are also under the gear in the library's toolbar."));
        // Tabs by what they're about; the tab bar scrolls when they don't fit (big text, narrow window).
        const ImVec2 barStart = ImGui::GetCursorScreenPos();
        float barBottom = 0.0f;
        bool  barShown  = false;
        {
            const SettingsTabStyle style;
            barBottom = barStart.y + ImGui::GetFrameHeight(); // the tab bar's height with our padding
            barShown  = ImGui::BeginTabBar("##chatmsg_options", ImGuiTabBarFlags_FittingPolicyScroll);
        }
        if (!barShown) return;
        // "Check my setup" from the error window: our own window opens at the General tab, at the check.
        // ImGui switches tabs a frame after SetSelected, so the request stays until the tab is drawn.
        const bool setupHere = aOwnWindow && s_SetupTabRequest;
        if (SettingsTab(T("General###chatmsg_tab_general"), setupHere ? ImGuiTabItemFlags_SetSelected : 0))
        {
            BeginSettingsPage();
            SettingsHeading(T("Your library"), true);
            ImGui::TextDisabled(T("Your macros are saved in <GW2>\\addons\\GW2_Chat_Messages\\macros.json."));
            if (ImGui::Button(T("Open macro library"))) s_ShowMainWindow = true;
            ImGui::SameLine();
            if (ImGui::Button(T("Take the tour"))) s_TourStartRequest = true;
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(T("Opens the library and shows its parts, one step at a time."));

            SettingsHeading(T("Updates"));
            if (ImGui::Checkbox(T("Show what's new after each update"), &s_ShowNotes)) SaveShowNotes();
            HelpMarker(T("Once after each update, a window lists what changed (in English)."));

            SettingsHeading(T("Check my setup"));
            DrawSetupCheck(setupHere);
            if (setupHere) s_SetupTabRequest = false; // scrolled there: done

            SettingsHeading(T("Game keys"));
            DrawGameKeysOptions();

            SettingsHeading(T("Sending macros"));
            DrawChatWaitOption();

            SettingsHeading(T("Scheduled macros"));
            DrawScheduledSoundOption();
            DrawGeneralAdvanced();
            EndSettingsPage();
            ImGui::EndTabItem();
        }
        if (SettingsTab(T("Look and language###chatmsg_tab_text")))
        {
            BeginSettingsPage();
            SettingsHeading(T("Text size"), true);
            UiFont::DrawCombo(T("Text size"));
            if (aOwnWindow) ImGui::TextDisabled(T("The size of the text in this addon's windows, this one included."));
            else ImGui::TextDisabled(T("The size of the text in this addon's windows (not this page)."));

            SettingsHeading(T("Colours"));
            DrawPieThemeOption();

            SettingsHeading(T("Language"));
            DrawLanguageOptions();
            EndSettingsPage();
            ImGui::EndTabItem();
        }
        if (SettingsTab(T("Library###chatmsg_tab_library")))
        {
            BeginSettingsPage();
            SettingsHeading(T("How macros look"), true);
            if (ImGui::Checkbox(T("Show each macro's channels after its name"), &s_ChannelTags))
            {
                s_RowLabels.clear(); // the tree's rows are labelled again
                s_MenuTags.clear();  // and the quick menu's (a random macro has a tag either way)
                if (!Storage::SaveSetting(kChannelTagsSetting, s_ChannelTags))
                    LogF(LOGL_WARNING, "The channel names setting couldn't be saved.");
            }
            HelpMarker(T("In the library and the quick menu, a macro's channels follow its name in words, "
                         "for example \"[Party + Say]\" or \"[W: Name]\", not only in its colour."));
            bool manual = s_ManualSort;
            if (ImGui::Checkbox(T("Arrange the library by hand"), &manual))
            {
                if (manual) SetManualSort(true);
                else s_SortAsk = ESortAsk::TurnOff; // asks first: it sorts the library
            }
            HelpMarker(T("Off (the default): the library is always in A-Z order, folders first, then macros, at "
                         "every level. New, renamed and moved items go to their place, and dragging moves an item "
                         "into a folder. On: you set the order yourself by dragging and with Move up and Move down, "
                         "and Sort A-Z sorts it once when you ask. A chain's macros always keep their order."));

            SettingsHeading(T("Trash bin"));
            if (ImGui::Checkbox(T("Use a trash bin for deleted folders and macros"), &s_TrashOn))
            {
                if (!Storage::SaveSetting(kTrashSetting, s_TrashOn)) LogF(LOGL_WARNING, "The trash bin setting couldn't be saved.");
            }
            HelpMarker(T("On: Delete moves a folder or macro to the Trash bin at the bottom of the library, "
                         "with no question asked. From there you can restore it (back where it was, or at the top "
                         "level if its folder is gone) or delete it for good. Items in the bin can't be sent or "
                         "used by a hotkey. They stay until you empty the bin. "
                         "Off: Delete asks first and removes the item for good. Items already in the bin stay "
                         "there, and the bin stays visible, until you empty it."));
            if (s_TrashOn) ImGui::TextDisabled(T("Deleted items wait in a bin at the bottom of the library until you empty it."));
            if (!s_Tree.Trash().empty()) ImGui::TextDisabled(T("The trash bin holds %zu item(s)."), s_Tree.Trash().size());

            SettingsHeading(T("Example macros"));
            if (ImGui::Button(T("Add the example macros")))
            {
                s_ShowMainWindow  = true; // the library asks first (replace, or add again) and shows them
                s_ExamplesRequest = true;
            }
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip(T("Adds an \"Examples\" folder to the library, with macros that show several lines,\n"
                                  "channels, a whisper, placeholders and filters. If you already have it, the library\n"
                                  "asks whether to replace it with a fresh copy. Your own macros aren't changed.\n"
                                  "The examples have no hotkeys."));

            SettingsHeading(T("Quick menu"));
            ImGui::TextWrapped(T("Quick menu: right-click the chat bubble icon in the Nexus bar, or set a key for "
                               "\"Open Chat Messages quick menu\" in Nexus > Options > Keybinds."));
            ImGui::TextDisabled("%s", T("The key opens the quick menu as a window at the mouse pointer (while you turn the "
                                        "camera, where the game left the pointer). Drag it by the strip at its top, and "
                                        "tick \"Keep it here\" in it to open it at the same spot every time. The right-click "
                                        "menu works as before."));
            if (ImGui::Checkbox(T("Keep the quick menu open until I send a macro"), &s_MenuKeepOpen))
            {
                if (!Storage::SaveSetting(QuickWindow::kKeepOpenSetting, s_MenuKeepOpen))
                    LogF(LOGL_WARNING, "The quick menu's keep-open setting couldn't be saved.");
            }
            HelpMarker(T("For the quick menu opened by its key (not the right-click menu). On: it stays open while you "
                         "open folders, search or click elsewhere, and closes after you send one macro or press its key "
                         "again. Off: a click outside it closes it too. Either way, Escape closes it while it has focus, "
                         "and it closes when you change map or switch to another program."));
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(T("Close the quick menu after this many idle seconds:"));
            ImGui::SameLine();
            ImGui::SetNextItemWidth(Px(90.0f));
            int idle = s_MenuIdleSec;
            if (InputNumber("##menu_idle", &idle, 1, 10))
            {
                idle = QuickWindow::ClampIdle(idle);
                if (idle != s_MenuIdleSec)
                {
                    s_MenuIdleSec = idle;
                    if (!Storage::SaveSetting(QuickWindow::kIdleSetting, s_MenuIdleSec))
                        LogF(LOGL_WARNING, "The quick menu's idle setting couldn't be saved.");
                }
            }
            HelpMarker(T("Idle means no click, scroll or typing in the quick menu window. 0 = never (the default), "
                         "up to 120. It works with \"Keep the quick menu open\" on or off."));
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(T("Recently sent in the quick menu:"));
            ImGui::SameLine();
            ImGui::SetNextItemWidth(Px(90.0f));
            int count = s_RecentCount;
            if (InputNumber("##recent_count", &count, 1, 1))
            {
                count = std::clamp(count, 0, QuickLists::kMaxRecent);
                if (count != s_RecentCount)
                {
                    s_RecentCount = count;
                    if (!Storage::SaveSetting(kRecentCountSetting, s_RecentCount))
                        LogF(LOGL_WARNING, "The recently sent setting couldn't be saved.");
                }
            }
            HelpMarker(T("How many of the macros you sent last are listed at the top of the quick menu, under your "
                         "favourites (0 to 10; 0 = none). Mark a favourite in the macro's editor, or right-click it "
                         "in the library."));
            if (!s_Recent.Ids().empty())
            {
                ImGui::SameLine();
                if (ImGui::SmallButton(T("Clear the list")))
                {
                    s_Recent.Clear();
                    SaveRecent();
                }
            }
            DrawPinnedSettings();

            SettingsHeading(T("Map list"));
            DrawMapListOptions();
            DrawLibraryAdvanced();
            EndSettingsPage();
            ImGui::EndTabItem();
        }
        if (SettingsTab(T("Backups###chatmsg_tab_backups")))
        {
            BeginSettingsPage();
            DrawBackupOptions();
            EndSettingsPage();
            ImGui::EndTabItem();
        }
        if (SettingsTab(T("Restore###chatmsg_tab_restore")))
        {
            BeginSettingsPage();
            DrawRestoreOptions();
            EndSettingsPage();
            ImGui::EndTabItem();
        }
        // Last. The errors that need the box open our window here (ShowAdvancedTab).
        const bool advancedHere = aOwnWindow && s_AdvancedTabRequest;
        if (SettingsTab(T("Advanced###chatmsg_tab_advanced"), advancedHere ? ImGuiTabItemFlags_SetSelected : 0))
        {
            BeginSettingsPage();
            if (advancedHere)
            {
                ImGui::SetScrollY(0.0f); // the box is at the top
                s_AdvancedTabRequest = false;
            }
            SettingsHeading(T("Advanced options"), true);
            DrawAdvancedOption();
            EndSettingsPage();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
        // A line under the tabs in the selected tab's colour, drawn over their bottom edges, so the
        // selected tab joins it and the page under it, like a folder's tab.
        const float thick = std::max(2.0f, std::floor(ImGui::GetFontSize() * 0.1f));
        const float right = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(barStart.x, barBottom - thick), ImVec2(right, barBottom),
                                                  ImGui::ColorConvertFloat4ToU32(SettingsTabStyle::Selected()));
        DrawRestoreBackupPopup();
    }

    void DrawSettingsWindow()
    {
        if (!s_ShowSettings) return;
        UiFont::BeforeBegin(s_SettingsFit, ImVec2(620.0f, 640.0f), ImVec2(420.0f, 320.0f));
        if (s_SettingsFocus)
        {
            ImGui::SetNextWindowFocus(); // opened by the gear, the menu or the keybind: in front
            s_SettingsFocus = false;
        }
        const bool shown = ImGui::Begin(T("Chat Messages settings###chatmsg_settings"), &s_ShowSettings,
                                        ImGuiWindowFlags_NoCollapse);
        UiFont::AfterBegin(s_SettingsFit);
        if (!shown)
        {
            ImGui::End();
            return;
        }
        ImGui::PushTextWrapPos(0.0f);
        DrawSettings(true);
        ImGui::PopTextWrapPos();
        ImGui::End();
    }

    // The settings Init doesn't keep in a variable of ours.
    struct LoadedSettings
    {
        std::string           NotesSeen;              // settings.json "notes_seen"
        bool                  WelcomePending = false; // settings.json "welcome_pending"
        LibraryOrder::Setting Sort;                   // settings.json "manual_sorting"
    };

    // Our settings from settings.json's object, at load (and by the screenshot mode's set-ups).
    LoadedSettings ReadUiSettings(const nlohmann::json& aSettings)
    {
        LoadedSettings out;
        const auto it = aSettings.find(kTrashSetting);
        s_TrashOn = it == aSettings.end() || !it->is_boolean() || it->get<bool>(); // on by default
        const auto active = aSettings.find(kActiveOnlySetting);
        s_ActiveOnly = active != aSettings.end() && active->is_boolean() && active->get<bool>(); // off by default
        const auto examples = aSettings.find(kExamplesSetting);
        s_ExamplesAdded = examples != aSettings.end() && examples->is_boolean() && examples->get<bool>();
        const auto welcome = aSettings.find(Welcome::kShownSetting);
        s_WelcomeShown = welcome != aSettings.end() && welcome->is_boolean() && welcome->get<bool>();
        const auto pending = aSettings.find(Welcome::kPendingSetting);
        out.WelcomePending = pending != aSettings.end() && pending->is_boolean() && pending->get<bool>();
        s_ShowNotes = ReleaseNotes::ShowFromSettings(aSettings);
        const auto seen = aSettings.find(ReleaseNotes::kSeenSetting);
        out.NotesSeen = seen != aSettings.end() && seen->is_string() ? seen->get<std::string>() : std::string();
        const auto recent = aSettings.find(kRecentSetting);
        if (recent != aSettings.end()) s_Recent.FromJson(*recent);
        else s_Recent.Clear();
        const auto recentChars = aSettings.find(CharPicker::kRecentSetting); // untrusted: only characters of the table are taken
        s_CharRecent.FromJson(recentChars != aSettings.end() ? *recentChars : nlohmann::json());
        const auto recentCount = aSettings.find(kRecentCountSetting);
        s_RecentCount = recentCount != aSettings.end() ? QuickLists::CountFromJson(*recentCount) : QuickLists::kDefaultRecent;
        const auto backups = aSettings.find(kBackupsSetting);
        s_Backup = backups != aSettings.end() ? Backups::FromJson(*backups) : Backups::Settings{};
        s_AdvancedOn = Advanced::FromSettings(aSettings); // off unless the user turned it on
        s_ClearClipboard = Advanced::ClearFromSettings(aSettings); // off by default; kept while Advanced options are off
        s_WaitForChat    = ChatWait::OnFromSettings(aSettings);    // off by default
        s_Packs.Settings  = PackLibrary::SettingsFromJson(aSettings);
        const auto credit = aSettings.find(PackShare::kCreditSetting);
        s_PackCredit = credit != aSettings.end() && credit->is_string()
                           ? PackShare::CutTo(PackShare::Clean(credit->get<std::string>()), PackShare::kMaxAuthor) : std::string();
        s_Packs.FindAgain = true;
        s_WaitForChatSec = ChatWait::DelayFromSettings(aSettings); // 2-10 s, 2 by default
        s_MenuKeepOpen   = QuickWindow::KeepOpenFromSettings(aSettings); // on by default
        s_MenuIdleSec    = QuickWindow::IdleFromSettings(aSettings);     // 0-120 s, 0 (never) by default
        s_MenuLock       = QuickWindow::LockFromSettings(aSettings);     // off by default
        s_MenuSpot       = QuickWindow::SpotFromSettings(aSettings);
        s_ButtonsAllShown = OnScreenButtons::ShownFromSettings(aSettings); // on by default
        if (const auto b = aSettings.find(OnScreenButtons::kSetting); b != aSettings.end()) s_Buttons.FromJson(*b);
        s_Sound           = Sound::FromSettings(aSettings); // off by default; the open boxes: LoadBoxes
        s_ChainPos = ChainSteps::Positions{};
        if (const auto c = aSettings.find(ChainSteps::kSetting); c != aSettings.end()) s_ChainPos.FromJson(*c);
        s_ChainSyncGen = ~0ull; // checked against the library at the next frame
        s_ChainSyncSeen.clear();
        const auto tags = aSettings.find(kChannelTagsSetting);
        s_ChannelTags = tags != aSettings.end() && tags->is_boolean() && tags->get<bool>(); // off by default
        s_PieThemeOn  = PieTheme::FromSettings(aSettings); // off by default
        out.Sort      = LibraryOrder::FromSettings(aSettings);
        const auto asked = aSettings.find(kKeysAskedSetting);
        s_KeysAsked = asked != aSettings.end() && asked->is_boolean() && asked->get<bool>();
        const auto sections = aSettings.find(EditorLayout::kSetting);
        s_Sections = sections != aSettings.end() ? EditorLayout::FromJson(*sections) : EditorLayout::Sections{};
        const auto headings = aSettings.find(EditorLayout::kHeadingsSetting);
        s_Headings = headings != aSettings.end() ? EditorLayout::HeadingsFromJson(*headings) : EditorLayout::Headings{};
        return out;
    }

#ifdef CHATMSG_PERF_RECORDER
    // --- The screenshot mode (docs/design.md, "Screenshot mode") -------------------------------------
    // Only in builds made on the owner's PC. The rules and the demo library are in ScreenshotMode.*,
    // the files in Storage; here are the windows' places and the set-ups. Nothing of it runs on the
    // player's own library except reading the places and putting them back.

    enum class EPlacesBack { Look, Saving, Done };
    EPlacesBack s_PlacesBack    = EPlacesBack::Look; // putting the player's window places back
    bool        s_DemoShotsOpened = false;           // the Screenshots needed window, once per demo run
    bool        s_ShotNotesWait = false;             // What's new opens once the welcome is answered

    void ResetScreenshotMode()
    {
        s_PlacesBack      = EPlacesBack::Look;
        s_DemoShotsOpened = false;
        s_ShotNotesWait   = false;
        s_DemoStartAsked  = false;
        s_ShotSetup       = nullptr;
        s_ShotSetupStep   = 0;
        s_ShotSetupDone.clear();
    }

    // Where ImGui has our windows now: the window itself, or what it read from its ini file for one
    // that wasn't open yet.
    std::vector<ScreenshotMode::Place> WindowPlaces()
    {
        std::vector<ScreenshotMode::Place> out;
        for (const ScreenshotMode::Window& known : ScreenshotMode::Windows())
        {
            ScreenshotMode::Place p;
            p.Window = known.Name;
            if (const ImGuiWindow* w = ImGui::FindWindowByName(known.Name))
            {
                p.X = static_cast<int>(w->Pos.x);
                p.Y = static_cast<int>(w->Pos.y);
                p.W = static_cast<int>(w->SizeFull.x);
                p.H = static_cast<int>(w->SizeFull.y);
            }
            else if (const ImGuiWindowSettings* s = ImGui::FindWindowSettings(ImHashStr(known.Name)))
            {
                p.X = s->Pos.x;
                p.Y = s->Pos.y;
                p.W = s->Size.x;
                p.H = s->Size.y;
            }
            p.Known = p.W > 0 && p.H > 0;
            out.push_back(std::move(p));
        }
        return out;
    }

    // Puts a window somewhere, open or not. ImGui saves it in Nexus' ini file itself, a few seconds
    // later; we never write that file.
    void PutWindow(const char* aName, float aX, float aY, float aW, float aH)
    {
        if (ImGuiWindow* w = ImGui::FindWindowByName(aName))
        {
            ImGui::SetWindowPos(w, ImVec2(aX, aY), 0);
            ImGui::SetWindowSize(w, ImVec2(aW, aH), 0);
        }
        else
        {
            ImGuiWindowSettings* s = ImGui::FindWindowSettings(ImHashStr(aName));
            if (!s) s = ImGui::CreateNewWindowSettings(aName);
            s->Pos  = ImVec2ih(static_cast<short>(aX), static_cast<short>(aY));
            s->Size = ImVec2ih(static_cast<short>(aW), static_cast<short>(aH));
        }
        ImGui::MarkIniSettingsDirty();
    }

    // The window sizes were set on purpose: a text size change since the last frame doesn't rescale them.
    void ForgetWindowFits()
    {
        for (UiFont::WindowFit* f : {&s_MainFit, &s_ImportFit, &s_MoveToFit, &s_ExportFit, &s_SettingsFit, &s_SendLogFit, &s_PacksFit, &s_PackUpdateFit})
            *f = UiFont::WindowFit{};
    }

    void PutWindowsBack(const std::vector<ScreenshotMode::Place>& aPlaces)
    {
        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        for (const ScreenshotMode::Place& p : aPlaces)
        {
            if (p.Known)
            {
                PutWindow(p.Window.c_str(), static_cast<float>(p.X), static_cast<float>(p.Y), static_cast<float>(p.W),
                          static_cast<float>(p.H));
                continue;
            }
            // It had no place before (never opened): its first size again, if a demo run opened it.
            if (!ImGui::FindWindowByName(p.Window.c_str()) && !ImGui::FindWindowSettings(ImHashStr(p.Window.c_str()))) continue;
            for (const ScreenshotMode::Window& known : ScreenshotMode::Windows())
                if (p.Window == known.Name && known.W > 0.0f)
                {
                    const ScreenshotMode::Box b = ScreenshotMode::Fit({60.0f, 60.0f, known.W, known.H}, Px(1.0f), screen.x, screen.y);
                    PutWindow(known.Name, b.X, b.Y, b.W, b.H);
                }
        }
    }

    // "Use the demo library": the demo folder is made with the library window's group, and used
    // from the next load on. The player's own library and settings are only read (from memory).
    void StartDemo()
    {
        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        const ScreenshotMode::Demo demo =
            ScreenshotMode::Build(ScreenshotMode::Groups()[1], screen.x, screen.y, std::time(nullptr));
        nlohmann::json settings{{"format", Storage::kSettingsFormat}, {ReleaseNotes::kSeenSetting, std::string(kVersionTag)}};
        if (!s_ChkFolder.empty()) settings[Checklist::kFolderSetting] = s_ChkFolder; // the same lists
        Storage::StartDemoLater(WindowPlaces(), Storage::LibraryText(demo.Library),
                                Storage::JsonText(ScreenshotMode::SettingsOver(std::move(settings), demo.Settings)));
    }

    // A set-up's library and settings, in place of the demo run's.
    void ApplySetup(const ScreenshotMode::GroupSetup& aGroup)
    {
        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        const std::time_t now = std::time(nullptr);
        ScreenshotMode::Demo demo = ScreenshotMode::Build(aGroup, screen.x, screen.y, now);

        // As RestoreBackup does, and everything else that was about the library before.
        CloseImport();
        s_PackUpdate  = PackUpdateWindow{};
        s_PackShare   = PackShareWindow{};
        CancelCapture();
        s_UndoImport.reset();
        s_ShowExport  = false;
        s_ExportPick  = {};
        s_ShowMoveTo  = false;
        s_Tree        = std::move(demo.Library);
        s_LinkStates.clear();
        s_LinkProblems.clear();
        s_SelectedId  = demo.Selected;
        s_TrashSelId  = 0;
        s_RawForId    = 0;
        s_LinkPathFor = 0;
        s_Preview     = {};
        s_SearchBuf[0] = '\0';
        s_ChatWait    = {}; // a held macro is known by its id only, which is another macro's now
        s_ChatWaitNow = {};
        s_Cooldowns.Clear();
        s_ButtonRefs.clear();
        s_ButtonRefsTree = ~0ull;
        s_ButtonWins.clear();
        s_ChainStepIds.clear();
        s_ChainStepIdsGen = ~0ull;
        s_ChainKeyLast = 0;
        s_FolderWin = FolderWin{};
        s_MenuWin   = MenuWindow{};
        s_Picker    = ButtonPickerState{};

        const nlohmann::json settings = ScreenshotMode::SettingsOver(Storage::LoadSettings(), demo.Settings);
        Storage::SaveSettings(settings);
        const LoadedSettings loaded = ReadUiSettings(settings);
        ApplyHeadings();
        LoadBoxes(settings);
        UiFont::Init();
        s_ManualSort = loaded.Sort.Manual;
        s_SortKeeper.Clear();
        s_SortedGen  = ~0ull;
        s_SortAsk    = ESortAsk::None;
        s_WelcomePending = loaded.WelcomePending;
        s_WelcomeOpen    = false;
        s_TourOn         = false;
        s_NotesPending   = false;
        s_NotesOpen      = false;
        s_ShotNotesWait  = ScreenshotMode::WantsNotes(aGroup);
        MarkDirty();

        // The files that go with it, all in the demo folder.
        if (!demo.LinkFile.empty())
            Storage::Post([file = LinkSync::Resolve(Storage::AddonDir(), demo.LinkFile), text = demo.LinkText] {
                Storage::WriteText(file, text);
            });
        if (ScreenshotMode::WantsBackups(aGroup))
        {
            Storage::Post([names = ScreenshotMode::BackupNames(now), text = Storage::LibraryText(s_Tree)] {
                const std::vector<std::string> there = Storage::BackupNames();
                for (const std::string& name : names)
                {
                    Backups::EKind kind;
                    std::time_t when = 0;
                    if (Backups::ParseFileName(name, kind, when) && Backups::Newest(there, kind) == 0) Storage::WriteBackup(name, text);
                }
            });
            s_BackupCheckAt = 0.0; // the Restore tab lists them
        }
    }

    // What's new as after an update: the newest release's notes (docs/screenshots.md, group 1).
    void OpenNewestNotes()
    {
        const std::vector<ReleaseNotes::Section> all = ReleaseNotes::Parse(ReadChangelog());
        if (all.empty()) return;
        s_Notes.assign(1, all.front());
        s_NoteBlocks.assign(1, ReleaseNotes::ToBlocks(all.front().Body));
        s_NotesPending = true;
    }

    // Once a frame, before our windows are drawn: a few compares unless something was clicked.
    void ScreenshotStep()
    {
        if (!Storage::DemoRun())
        {
            if (s_PlacesBack == EPlacesBack::Look)
            {
                s_PlacesBack = EPlacesBack::Done;
                if (Storage::DemoNow().Mode == ScreenshotMode::EMode::Back)
                {
                    PutWindowsBack(Storage::DemoPlaces());
                    ImGui::MarkIniSettingsDirty(); // also when there was nothing to put back
                    s_PlacesBack = EPlacesBack::Saving;
                }
            }
            else if (s_PlacesBack == EPlacesBack::Saving && GImGui->SettingsDirtyTimer <= 0.0f)
            {
                // ImGui has saved them: the switch can go. Until then a crash puts them back again.
                s_PlacesBack = EPlacesBack::Done;
                Storage::ClearDemoLater();
            }
            if (s_DemoStartAsked)
            {
                s_DemoStartAsked = false;
                StartDemo();
            }
            return;
        }

        if (!s_DemoShotsOpened && InGameplay()) // its set-up buttons and the way back
        {
            s_DemoShotsOpened = true;
            OpenChecklistWindow(s_ShotsOpen);
        }
        if (s_ShotNotesWait && !s_WelcomePending && !s_WelcomeOpen && !s_TourOn)
        {
            s_ShotNotesWait = false;
            OpenNewestNotes();
        }
        if (s_ShotSetupStep == 0 || !s_ShotSetup) return;
        const ScreenshotMode::GroupSetup& group = *s_ShotSetup;
        switch (s_ShotSetupStep)
        {
        case 1: // the language first: it's in use from the next frame, and the Examples follow it
            Languages::UseFolder(false);
            if (Languages::Choice() != group.Language) Languages::Choose(group.Language);
            s_ShotSetupStep = 2;
            break;
        case 2:
            ApplySetup(group);
            s_ShotSetupStep = 3;
            break;
        default: // the windows, now that the text size is the set-up's
        {
            const ImVec2 screen = ImGui::GetIO().DisplaySize;
            ForgetWindowFits();
            s_ShowMainWindow = false;
            bool settingsOpen = false;
            for (const ScreenshotMode::WindowSetup& w : group.Windows)
            {
                const ScreenshotMode::Box b = ScreenshotMode::Fit(w.At, Px(1.0f), screen.x, screen.y);
                PutWindow(w.Name, b.X, b.Y, b.W, b.H);
                if (!w.Open) continue;
                if (std::strcmp(w.Name, ScreenshotMode::kLibraryWindow) == 0) s_ShowMainWindow = true;
                else if (std::strcmp(w.Name, ScreenshotMode::kSettingsWindow) == 0) settingsOpen = true;
            }
            OpenSettingsWindow(settingsOpen);
            s_ShotSetupDone = group.Title;
            s_ShotSetupStep = 0;
            LogF(LOGL_INFO, "Screenshot mode: set up \"%s\" (%s).", group.Title, ScreenshotMode::kMarker);
            break;
        }
        }
    }
#endif
}

void Ui::Init()
{
    UiFont::Init();
    const nlohmann::json settings = Storage::LoadSettings();
    const LoadedSettings loaded = ReadUiSettings(settings);
    const std::string&          notesSeen      = loaded.NotesSeen;
    const bool                  welcomePending = loaded.WelcomePending;
    const LibraryOrder::Setting sortSetting    = loaded.Sort;
    s_TrashSelId = 0;
    // The imports and exports folders exist from the start, so there's never one to make by hand.
    if (Storage::ImportsDir().empty() || Storage::ExportsDir().empty() || Storage::BackupsDir().empty())
        LogF(LOGL_WARNING, "The imports, exports and backups folders couldn't be created.");
    RefreshBackupNames();
    s_BackupCheckAt = 0.0;
    s_BackupSkipGen = ~0ull;
    s_BackupInfos.clear();
    s_BackupInfo.clear();
    ReadClockForm();
    s_Mumble = static_cast<Mumble::Data*>(g_Api->DataLink_Get(DL_MUMBLE_LINK));
    s_NexusLink = static_cast<NexusLinkData_t*>(g_Api->DataLink_Get(DL_NEXUS_LINK));
    s_LoadMessages.clear();
    const bool noLibrary = Storage::LoadMacros(s_Tree, s_LoadMessages);
    // The library's order: the first start of a version with the setting looks at the library
    // once. One already A-Z (or empty, or only the Examples) is kept sorted; any other order was
    // made by hand and is kept, with "Arrange the library by hand" ticked (docs/design.md,
    // "Library order"). Saved at once, so it's decided once.
    s_SortKeeper.Clear();
    s_SortedGen = ~0ull;
    s_SortAsk   = ESortAsk::None;
    s_SortNote  = false;
    ApplyHeadings();
    LoadBoxes(settings); // the scheduled macros' boxes open last time, now that the library is there
    s_ManualSort = sortSetting.Manual;
    s_SortBackup = static_cast<int>(ESortBackup::None);
    // A library that couldn't be read as it is (renamed aside, the .bak used, or empty) isn't
    // looked at: it's kept as it is, by hand, for this start, and decided at the next one.
    if (!sortSetting.Known && !s_LoadMessages.empty())
    {
        s_ManualSort = true;
        LogF(LOGL_INFO, "Library order: not decided this start (macros.json couldn't be read as it is).");
    }
    else if (!sortSetting.Known && !Storage::AddonDir().empty())
    {
        s_ManualSort = LibraryOrder::FirstStartManual(s_Tree);
        s_SortNote   = s_ManualSort;
        if (!Storage::SaveSetting(LibraryOrder::kSetting, s_ManualSort))
            LogF(LOGL_WARNING, "The \"arrange the library by hand\" setting couldn't be saved.");
        LogF(LOGL_INFO, "Library order: %s.", s_ManualSort ? "kept as arranged by hand" : "A-Z");
    }
    // A first run (no macros.json yet) gets the Examples folder, unasked, and the welcome, which
    // offers the tour. A library that already exists counts as seen, so removing macros.json
    // later starts empty, as before (docs/design.md, "First-run welcome and tour").
    s_ExamplesRequest = false;
    s_WelcomePending  = false;
    s_WelcomeOpen     = false;
    s_ShowSettings    = false;
    s_SetupItems.clear();
    s_SetupFolderSeq  = 0;
    s_SetupFolder     = SetupCheck::EKnown::Unknown;
    s_SetupTabRequest = false;
    s_AdvancedTabRequest = false;
    s_SettingsFocus   = false;
    s_SendLog.Clear(); // memory only: a new start begins empty
    s_ShowSendLog     = false;
    s_ChatWait        = {}; // nothing waits for chat after a load
    s_ChatWaitNow     = {};
    s_SendWaitedSec   = -1.0;
    s_TourOn          = false;
    s_TourStartRequest = false;
    s_PerfAsk          = EPerfAsk::None; // the frame recorder's question (and a sample add waiting)
#ifdef CHATMSG_PERF_RECORDER
    s_PerfSampleRequest = false;
    ResetScreenshotMode();
#endif
    Welcome::Start start;
    bool examplesNow = false; // added below: saved soon after load (s_Dirty is set again at the end)
    if (!Storage::AddonDir().empty())
    {
        start = Welcome::Decide(s_ExamplesAdded, s_WelcomeShown, welcomePending, noLibrary, s_Tree.Root().Children.empty());
        s_WelcomePending = start.ShowWelcome;
        if (start.AddExamples)
        {
            // Selected and its folder open, as the options page's button leaves it. No status
            // line: it would be gone before the library opens in gameplay.
            if (Node* ex = Examples::Add(s_Tree))
            {
                s_SelectedId = ex->Id;
                ex->Expanded = true;
                examplesNow  = true;
                NoteExamplesAdded();
                LogF(LOGL_INFO, "First run: added the example macros.");
            }
            else LogF(LOGL_WARNING, "First run: the example macros couldn't be added.");
        }
        if (start.MarkPending && !Storage::SaveSetting(Welcome::kPendingSetting, true))
            LogF(LOGL_WARNING, "The \"welcome pending\" setting couldn't be saved.");
        if (start.ShowWelcome) LogF(LOGL_INFO, "First run: the welcome will offer the tour.");
        if (start.MarkExamplesAdded)
        {
            s_ExamplesAdded = true;
            if (!Storage::SaveSetting(kExamplesSetting, true)) LogF(LOGL_WARNING, "The \"examples added\" setting couldn't be saved.");
        }
        if (start.MarkShown) NoteWelcomeShown();

        // What's new: once after an update, from the changelog built into the DLL.
        const std::vector<ReleaseNotes::Section> notes =
            ReleaseNotes::Since(ReleaseNotes::Parse(ReadChangelog()), notesSeen, kVersionTag, kVersionChannel);
        const ReleaseNotes::Start show =
            ReleaseNotes::Decide(s_ShowNotes, start.ShowWelcome, notesSeen, kVersionTag, !notes.empty());
        s_Notes.clear();
        s_NoteBlocks.clear();
        s_NotesOpen    = false;
        s_NotesPending = show.Show;
        if (show.Remember) RememberNotesSeen();
        if (show.Show)
        {
            s_Notes = notes;
            for (const ReleaseNotes::Section& s : s_Notes) s_NoteBlocks.push_back(ReleaseNotes::ToBlocks(s.Body));
        }
    }
    for (const std::string& m : s_LoadMessages)
    {
        LogF(LOGL_WARNING, "%s", m.c_str());
        ShowError(T("Started the game (the addon loaded macros.json)"), m);
    }
    s_LoadMessages.clear();
    // settings.json couldn't be read (Storage renamed it aside and used the .bak or the defaults).
    const Storage::SettingsLoadNote settingsNote = Storage::TakeSettingsLoadNote();
    if (settingsNote.Unreadable)
    {
        std::string m = settingsNote.FromBackup
                            ? std::string(T("Your settings file couldn't be read, so your settings were restored from "
                                            "its backup (settings.json.bak). Changes from the last save may be missing."))
                            : std::string(T("Your settings file couldn't be read, and neither could its backup, so the "
                                            "addon started with the default settings. Your macros aren't affected."));
        if (!settingsNote.KeptAs.empty())
            m += " " + Fmt(T("The unreadable file was kept as \"%s\"."), settingsNote.KeptAs.c_str());
        else
            m += " " + std::string(T("The unreadable file couldn't be kept aside, so it's replaced with the settings "
                                     "in use now."));
        ShowError(T("Started the game (the addon loaded settings.json)"), m);
    }
    ShowLanguageProblems();
    s_Dirty  = examplesNow; // the examples just added are saved on the first frame
    s_SaveAt = 0.0;
}

void Ui::Shutdown()
{
    s_GearTexture = nullptr; // looked up again after a reload
    s_GearTries   = 0;
    s_GearNextTry = 0.0;
    s_Unloading   = true; // a file loaded into its macro here marks it dirty without the clock
    SyncLinks(true); // last edits to linked macros reach their files
    s_Unloading   = false;
    s_StopBackupReads = true; // Restore tab reads still waiting are skipped: the unload doesn't wait for them
    // A copy still being made: its save is done below, at once; its backup is dropped (the next
    // load's schedule makes it).
    if (s_CopyForSave) s_Dirty = true;
    s_CopyForSave = false;
    s_CopyForBackup.reset();
    s_Copier.Cancel();
#ifdef CHATMSG_PERF_RECORDER
    FolderDialog::Shutdown(); // an open folder window closes
    if (s_ChkDirty && s_ChkLoad == EChkLoad::Loading)
    {
        Storage::Flush(); // the load job (it's ahead in the queue) finishes first
        std::lock_guard<std::mutex> lock(s_ChkLoadMutex);
        if (s_ChkLoaded.Done && s_ChkLoaded.Ok) UseLoadedMarks(s_ChkLoaded.Results);
    }
    if (s_ChkDirty) SaveChecklistNow(); // the test checklists' last marks
#endif
    Storage::Flush();         // every job of ours (saves, backups) has finished
    // A save handed to the writer that failed (or whose result wasn't looked at yet) is tried
    // once more here, as a failed save always was.
    if (s_SaveSeq != 0)
    {
        const Storage::SaveResult r = Storage::LastMacrosSave();
        if (r.Seq != s_SaveSeq || !r.Ok) s_Dirty = true;
    }
    if (s_Dirty && !s_Tree.FromNewerVersion() && !Storage::SaveMacros(s_Tree))
        LogF(LOGL_WARNING, "Unsaved macro changes could not be written on unload.");
    s_StopBackupReads = false;
    s_Dirty   = false;
    s_SaveSeq = 0;
    s_SaveFailed = false;
    // The caches hold ids (and the link round pointers) of the tree that's about to go.
    s_ActiveHere.Valid  = false;
    s_SearchCache.Valid = false;
    s_MenuCache.Valid   = false;
    s_FoldCache = Search::FoldCache();
    s_WarmList.clear();
    s_WarmPos = 0;
    s_WarmGen = ~0ull;
    s_RowLabels.clear();
    s_LinkRound.clear();
    s_LinkRoundAt = 0;
    s_BackupManualWanted = false;
    {
        std::lock_guard<std::mutex> lock(s_BackupDoneMutex);
        s_BackupDone.reset();
        s_BackupListed.reset();
        s_BackupInfoDone.clear();
    }
    s_BackupRunning = false;
    s_BackupListing = false;
    s_BackupInfoAsked.clear();
    KeepHeadings(); // one clicked in the last frame; Storage writes the settings after this
    s_Tree  = Tree();
    s_SelectedId = 0;
    CloseImport();
    s_UndoImport.reset();
    s_LinkStates.clear();
    s_LinkProblems.clear();
    s_Preview = {};
    s_Cooldowns.Clear();
    s_Recent.Clear();
    s_ExamplesRequest = false;
    s_WelcomePending  = false;
    s_WelcomeOpen     = false;
    s_ShowMoveTo      = false;
    s_ReportAsk       = false;
    s_ReportFocus     = false;
    s_ReportError     = {};
    s_ReportErrorSends.clear();
    s_BugForm         = ReportDraft{};
    s_IdeaForm        = ReportDraft{};
    s_ShowReportForm  = false;
    s_ReportFormFocus = false;
    s_MoveToId        = 0;
    s_MoveToCache     = {};
    s_ShowSettings    = false;
    s_SetupItems.clear();
    s_SetupFolderSeq  = 0;
    s_SetupFolder     = SetupCheck::EKnown::Unknown;
    s_SetupTabRequest = false;
    s_AdvancedTabRequest = false;
    s_SettingsFocus   = false;
    s_SendLog.Clear(); // memory only: a new start begins empty
    s_ShowSendLog     = false;
    s_ChatWait        = {}; // a held macro is dropped silently on unload
    s_ChatWaitNow     = {};
    s_SendWaitedSec   = -1.0;
    s_TourOn          = false;
    s_TourStartRequest = false;
    s_PerfAsk          = EPerfAsk::None;
#ifdef CHATMSG_PERF_RECORDER
    s_PerfSampleRequest = false;
#endif
    s_NotesPending    = false;
    s_NotesOpen       = false;
    s_ShowLicences    = false;
    s_Notes.clear();
    s_NoteBlocks.clear();
    s_NexusLink       = nullptr;
    s_BackupNames.clear();
    s_BackupInfos.clear();
    s_RestoreName.clear();
    s_RestoreOpenRequest = false;
    s_UndoIsRestore = false;
    s_MenuWin = MenuWindow{};
    s_Buttons = OnScreenButtons::List{};
    s_ButtonsAllShown = true;
    s_ButtonsToggleRequest = false;
    s_ChainKeyRequest = 0;
    s_ChainKeyLast    = 0;
    s_ChainKeyTarget  = 0;
    s_ChainWinsShown  = {};
    s_OpenInLibraryId = 0;
    s_OpenInLibraryFront = false;
    s_Packs  = PacksWindow{};
    s_PackUpdate = PackUpdateWindow{};
    s_PackShare  = PackShareWindow{};
    s_PackCredit.clear();
    s_Picker = ButtonPickerState{};
    s_CharPickOpen = false;
    s_CharPick     = CharPickState{};
    s_Caret.Forget();
    s_CharRecent   = CharPicker::Recent{};
    s_CharView     = CharPicker::View{};
    s_CharViewGen  = ~0u;
    s_CharTab      = 0;
    s_ButtonRefs.clear();
    s_ButtonRefsTree = ~0ull;
    s_ButtonWins.clear();
    s_ChainPos = ChainSteps::Positions{};
    s_ChainStepIds.clear();
    s_ChainStepIdsGen = ~0ull;
    s_ChainSyncGen = ~0ull;
    s_ChainSyncSeen.clear();
    s_MenuChainSearch = ChainSearch{};
    s_MenuScheduledSearch = ScheduledSearch{};
    s_MenuScheduleTitles  = ScheduleTitles{};
    FlushBoxes(); // a click in the last frame is saved; Storage writes the settings after this
    ResetBoxes();
    s_Sound        = Sound::General{};
    s_SoundSpacing = Sound::Spacing{};
    s_TestSound = s_TestSoundFor = 0;
    s_SoundsLooked = false;
    s_SoundRows    = {};
    s_FolderWin = FolderWin{};
    s_QuickMenuToggleRequest = false;
    s_MenuSent = false;
}

void Ui::Render()
{
    Sender::FrameRendered(); // first: the sender's whisper pauses count frames
    {
        const PerfRec::Scope perf(Perf::Section::Poll); // the frame recorder (only while recording)
        ShowLanguageProblems(); // after a reload (Languages::Update ran before this)
        PollSender();
        TickChatWait(); // a held macro may be due (before the hotkeys: a press then sees it gone)
        NoteMumbleTick();
        PollSetupCheck();
        WatchMap();
        SyncLinks(false);
        HandleHotkeys();
        if (s_ShowMainWindow || s_MenuWin.Open) WarmSearch(); // the first search finds the cache ready
    }
#ifdef CHATMSG_PERF_RECORDER
    ScreenshotStep(); // the screenshot mode (local builds only): before anything of ours is drawn
#endif
    UiFont::NewFrame();
    bool newCursor = false;
    {
        const PerfRec::Scope perf(Perf::Section::Cursor);
        newCursor = GameCursor::NewFrame();
    }
    if (newCursor) PerfRec::Event("new cursor"); // outside the cursor's time: the row is the recorder's work
    UiFont::Push(); // the chosen text size, for our windows only
    PushPieTheme(); // Pie UI's colours, for our windows only, when that's ticked
    GameCursor::Push(); // tooltips open clear of the game's cursor
    if (s_WelcomePending && InGameplay()) // a first run: the library opens, with the welcome in front
    {
        s_WelcomePending = false;
        s_ShowMainWindow = true;
        s_WelcomeOpen    = true;
        s_WelcomeExamples = Examples::Find(s_Tree) != nullptr; // once, not every frame
    }
    if (s_NotesPending && InGameplay())
    {
        s_NotesPending = false;
        s_NotesOpen    = true;
    }
    PerfSampleStep(); // the frame recorder's sample library (only in builds made on the owner's PC)
    if (s_TourStartRequest)
    {
        s_TourStartRequest = false;
        s_ShowMainWindow   = true;
        StartTour();
    }
    {
        // First, so they start behind our other windows (and never come in front of them).
        const PerfRec::Scope perf(Perf::Section::Windows);
        KeepLibrarySorted();  // after a library change, before anything is drawn (unless arranged by hand)
        SyncChainPositions(); // after a library change: a chain whose current macro left it moves on
        SoundsStep();         // the sounds folder, once it's made
        StepBoxes();          // the scheduled macros' boxes: their turns, the send log, what's saved
        DrawScreenButtons();
        DrawBoxes();
        ApplyOpenInLibrary(); // a button's "Open in the library", before the tree is drawn
    }
    if (s_ShowMainWindow)
    {
        const PerfRec::Scope perf(Perf::Section::Library);
        DrawMainWindow();
    }
    KeepHeadings();
    if (s_CharPickOpen)
    {
        const PerfRec::Scope perf(Perf::Section::Windows);
        DrawCharPicker(); // after the library, whose message box it belongs to
    }
    {
        const PerfRec::Scope perf(Perf::Section::Windows);
        DrawWelcomeWindow();
        DrawTour();
        DrawNotesWindow();
        DrawPacksWindow();
        DrawPackUpdateWindow();
        DrawImportWindow();
        DrawMoveToWindow();
        DrawExportWindow();
        DrawSettingsWindow();
        DrawLicencesWindow(); // opened from the settings: after them
        DrawSortAskWindow();
        DrawSendLogWindow();
        DrawReportForm();
        DrawPackShare();
        DrawChatWaitBox();
    }
#ifdef CHATMSG_PERF_RECORDER
    {
        // Timed on their own and not counted as the addon's time (Perf::Counted): they're open
        // while testing, and no player's game has them.
        const PerfRec::Scope perf(Perf::Section::Tests);
        DrawTestsWindow();
        DrawShotsWindow();
    }
#endif
#ifdef CHATMSG_CHAR_LAB
    {
        // The character lab (CharLab.h): local builds only, timed with the test windows.
        const PerfRec::Scope perf(Perf::Section::Tests);
        CharLabUi::Draw(s_AdvancedOn, [](const std::string& aAction, const std::string& aMessage) { ShowError(aAction, aMessage); });
    }
#endif
    {
        const PerfRec::Scope perf(Perf::Section::QuickMenu);
        DrawQuickMenuWindow();
    }
    {
        const PerfRec::Scope perf(Perf::Section::Windows);
        DrawErrorWindow();
        DrawReportWindow(); // after the error window, so it's in front of it
    }
    GameCursor::Pop();
    PopPieTheme();
    UiFont::Pop();
    {
        const PerfRec::Scope perf(Perf::Section::Saves);
        if (s_Dirty && ImGui::GetTime() >= s_SaveAt) SaveNow();
        StepCopy();
        PollSave();
        PollBackups();
        CheckBackups();
        CheckMapList();
#ifdef CHATMSG_PERF_RECORDER
        ChecklistStep();
#endif
    }
    PerfContext();
}

void Ui::RenderOptions()
{
    GameCursor::Push();
    DrawSettings(false);
    GameCursor::Pop();
}

void Ui::ToggleMainWindow() { s_ShowMainWindow = !s_ShowMainWindow; }

void Ui::ToggleSettingsWindow() { OpenSettingsWindow(!s_ShowSettings); }

void Ui::RenderQuickAccessMenu()
{
    UiFont::Push();
    GameCursor::Push();
    WarmSearch(); // the first search in this menu finds the cache ready
    DrawQuickMenu(s_QaSearch); // no keyboard focus here: click the box to type
    ImGui::Separator();
    if (ImGui::MenuItem(T("Settings"))) OpenSettingsWindow(true); // our Settings window, in front
    if (ImGui::MenuItem(T("Send log"))) OpenSendLog();
    if ((s_Buttons.CountShown() > 0 || !s_Boxes.Empty()) && ImGui::MenuItem(s_ButtonsAllShown ? T("Hide on-screen buttons") : T("Show on-screen buttons")))
        s_ButtonsToggleRequest = true; // the same as its keybind, on the next frame
#ifdef CHATMSG_PERF_RECORDER
    if (s_AdvancedOn) // the test checklists: local builds only, behind Advanced options
    {
        if (ImGui::MenuItem(T("In-game tests"))) OpenChecklistWindow(s_TestsOpen);
        if (ImGui::MenuItem(T("Screenshots needed"))) OpenChecklistWindow(s_ShotsOpen);
    }
#endif
    GameCursor::Pop();
    UiFont::Pop();
}

void Ui::ToggleScreenButtons()
{
    s_ButtonsToggleRequest = true; // DrawScreenButtons shows or hides them
}

void Ui::ChainKey(int aDir)
{
    s_ChainKeyRequest = aDir < 0 ? -1 : 1; // DrawScreenButtons moves the chain (ChainSteps::KeyTarget)
}

void Ui::ToggleQuickMenu()
{
    s_QuickMenuToggleRequest = true; // DrawQuickMenuWindow opens or closes it
}
bool* Ui::MainWindowOpenFlag() { return &s_ShowMainWindow; }
bool* Ui::CharPickerOpenFlag() { return &s_CharPickOpen; }
