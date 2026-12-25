// SPDX-License-Identifier: LGPL-3.0-only
// PackCheck.exe: the pack check as a program, for the macro pack library's workflows
// (docs/design.md, "Macro pack library"). Built by tools/pack_check/build.ps1, which also tests it.
//
//   PackCheck.exe check <request.json> <out folder>
//       The request: {"pack": "<path>", "name": "<the pack's name>", "max_format": 2}. The name comes
//       in a file, not on the command line, so any language works whatever the PC's code page is.
//       Writes result.json ({"ok", "errors", "cleaned", "points"}) and, when it passes, pack.json.
//
// Exit code: 0 = passed, 1 = refused, 2 = it couldn't run (then there's no result to trust).

#include <cstdio>
#include <exception>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>

#include "MacroTree.h"
#include "PackCheck.h"
#include "PathText.h"

namespace fs = std::filesystem;
using nlohmann::json;

namespace
{
    constexpr int kPassed = 0, kRefused = 1, kFailed = 2;
    constexpr size_t kMaxRequestBytes = 64 * 1024;

    // At most aMax + 1 bytes: one more than allowed is enough to refuse it.
    std::string Read(const fs::path& aFile, size_t aMax)
    {
        std::ifstream in(aFile, std::ios::binary);
        if (!in) throw std::runtime_error("can't open " + PathText::Utf8(aFile));
        std::string text(aMax + 1, '\0');
        in.read(text.data(), static_cast<std::streamsize>(text.size()));
        if (in.bad()) throw std::runtime_error("can't read " + PathText::Utf8(aFile));
        text.resize(static_cast<size_t>(in.gcount()));
        return text;
    }

    void Write(const fs::path& aFile, const std::string& aText)
    {
        std::ofstream out(aFile, std::ios::binary | std::ios::trunc);
        out.write(aText.data(), static_cast<std::streamsize>(aText.size()));
        out.close();
        if (!out) throw std::runtime_error("can't write " + PathText::Utf8(aFile));
    }

    json ToJson(const PackCheck::Result& aResult)
    {
        json points = json::array();
        for (const PackCheck::Point& p : aResult.Points)
            points.push_back({{"kind", p.Kind}, {"where", p.Where}, {"text", p.Text}});
        return {{"ok", aResult.Ok()}, {"errors", aResult.Errors}, {"cleaned", aResult.Cleaned}, {"points", std::move(points)}};
    }

    int Check(const fs::path& aRequest, const fs::path& aOut)
    {
        const std::string text = Read(aRequest, kMaxRequestBytes);
        if (text.size() > kMaxRequestBytes) throw std::runtime_error("the request is too big");
        const json request = json::parse(text); // ours: anything wrong with it is an error (2)
        const std::string name = request.at("name").get<std::string>();
        const int format = request.at("max_format").get<int>();
        if (format < 1 || format > MacroTree::kFormatVersion) throw std::runtime_error("max_format isn't a format this build knows");

        fs::create_directories(aOut);
        const fs::path packFile = aOut / "pack.json", resultFile = aOut / "result.json";
        fs::remove(packFile); // nothing of an earlier run may look like this one's
        fs::remove(resultFile);

        const PackCheck::Result result =
            PackCheck::Run(Read(PathText::FromUtf8(request.at("pack").get<std::string>()), PackCheck::kMaxFileBytes), name, format);
        if (result.Ok()) Write(packFile, result.PackJson);
        Write(resultFile, ToJson(result).dump(2, ' ', false, json::error_handler_t::replace) + "\n");
        return result.Ok() ? kPassed : kRefused;
    }
}

int main(int aCount, char** aArgs)
{
    try
    {
        const std::string command = aCount > 1 ? aArgs[1] : "";
        if (command == "check" && aCount == 4) return Check(aArgs[2], aArgs[3]);
        std::fputs("Usage: PackCheck.exe check <request.json> <out folder>\n", stderr);
    }
    catch (const std::exception& e)
    {
        std::fprintf(stderr, "PackCheck couldn't run: %s\n", e.what());
    }
    return kFailed;
}
