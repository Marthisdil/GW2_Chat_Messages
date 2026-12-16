// SPDX-License-Identifier: LGPL-3.0-only
// Runs every standalone test. Build and run: tools\run_tests.ps1 (CI runs it too).

#include "TestCheck.h"

void RunMacroTreeTests();
void RunChatLineTests();
void RunSendPlanTests();
void RunHotkeyTests();
void RunFilterTests();
void RunPlaceholderTests();
void RunExchangeTests();
void RunLinkSyncTests();
void RunTextSizeTests();
void RunErrorReportTests();
void RunSetupCheckTests();
void RunSettingsFileTests();
void RunChecklistTests();
void RunSendLogTests();
void RunPieThemeTests();
void RunLabelTextTests();
void RunTrashTests();
void RunSearchTests();
void RunLocalizationTests();
void RunPathTextTests();
void RunGameKeysTests();
void RunGameBindsTests();
void RunMapCatalogTests();
void RunCooldownTests();
void RunQuickWindowTests();
void RunRandomLineTests();
void RunCodePageTests();
void RunPasteRulesTests();
void RunCharLabTests();
void RunCursorSizeTests();
void RunChatWaitTests();
void RunExamplesTests();
void RunBackupsTests();
void RunQuickListsTests();
void RunAdvancedTests();
void RunFormatTests();
void RunEditorLayoutTests();
void RunWelcomeTests();
void RunWorkQueueTests();
void RunPerfTests();
void RunLiteDbTests();
void RunChatShortsTests();
void RunPerfSampleTests();
void RunTextQueueTests();

int main()
{
    RunMacroTreeTests();
    RunChatLineTests();
    RunSendPlanTests();
    RunHotkeyTests();
    RunFilterTests();
    RunPlaceholderTests();
    RunExchangeTests();
    RunLinkSyncTests();
    RunTextSizeTests();
    RunErrorReportTests();
    RunSetupCheckTests();
    RunSettingsFileTests();
    RunChecklistTests();
    RunSendLogTests();
    RunPieThemeTests();
    RunLabelTextTests();
    RunTrashTests();
    RunSearchTests();
    RunLocalizationTests();
    RunPathTextTests();
    RunGameKeysTests();
    RunGameBindsTests();
    RunMapCatalogTests();
    RunCooldownTests();
    RunQuickWindowTests();
    RunRandomLineTests();
    RunCodePageTests();
    RunPasteRulesTests();
    RunCharLabTests();
    RunCursorSizeTests();
    RunChatWaitTests();
    RunExamplesTests();
    RunBackupsTests();
    RunQuickListsTests();
    RunAdvancedTests();
    RunFormatTests();
    RunEditorLayoutTests();
    RunWelcomeTests();
    RunWorkQueueTests();
    RunPerfTests();
    RunLiteDbTests();
    RunChatShortsTests();
    RunPerfSampleTests();
    RunTextQueueTests();
    std::printf("%d checks, %d failures\n", g_TestChecks, g_TestFailures);
    return g_TestFailures == 0 ? 0 : 1;
}
