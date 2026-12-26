// SPDX-License-Identifier: LGPL-3.0-only
// Tests for src/Http.*: against a small web server of our own on this PC (127.0.0.1), so nothing
// here uses the internet.

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <stdexcept>
#include <string>
#include <thread>

#include "Http.h"
#include "TestCheck.h"

#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "ws2_32.lib")

namespace
{
    using Clock = std::chrono::steady_clock;

    // One thread, one connection at a time; the path says how it answers.
    class Server
    {
    public:
        Server()
        {
            WSADATA data{};
            WSAStartup(MAKEWORD(2, 2), &data);
            m_Listen = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
            sockaddr_in at{};
            at.sin_family = AF_INET;
            at.sin_port = 0; // any free one
            inet_pton(AF_INET, "127.0.0.1", &at.sin_addr);
            CHECK(bind(m_Listen, reinterpret_cast<sockaddr*>(&at), sizeof(at)) == 0);
            int len = sizeof(at);
            getsockname(m_Listen, reinterpret_cast<sockaddr*>(&at), &len);
            m_Port = ntohs(at.sin_port);
            listen(m_Listen, 16);
            m_Thread = std::thread([this] { Run(); });
        }

        ~Server()
        {
            m_Stop = true;
            closesocket(m_Listen); // ends accept
            m_Thread.join();
            WSACleanup();
        }

        Server(const Server&) = delete;
        Server& operator=(const Server&) = delete;

        std::string Url(const char* aPath) const { return "http://127.0.0.1:" + std::to_string(m_Port) + aPath; }
        int Seen() const { return m_Seen; }

    private:
        // In pieces, as real servers do: one send of more than the receiver's window (about 256 KB) now
        // and then never arrives in full on this PC's own network, whatever the client does.
        static bool Send(SOCKET aTo, const std::string& aText)
        {
            for (size_t at = 0; at < aText.size();)
            {
                const int n = send(aTo, aText.data() + at, static_cast<int>(std::min<size_t>(16384, aText.size() - at)), 0);
                if (n <= 0) return false;
                at += static_cast<size_t>(n);
            }
            return true;
        }

        static std::string Answer(const char* aStatus, const std::string& aBody, const std::string& aHeader = {})
        {
            return std::string("HTTP/1.1 ") + aStatus + "\r\nConnection: close\r\nContent-Length: " +
                   std::to_string(aBody.size()) + "\r\n" + aHeader + "\r\n" + aBody;
        }

        void Handle(SOCKET aClient)
        {
            std::string request;
            char buf[2048];
            while (request.find("\r\n\r\n") == std::string::npos)
            {
                const int n = recv(aClient, buf, sizeof(buf), 0);
                if (n <= 0) return;
                request.append(buf, static_cast<size_t>(n));
            }
            const size_t from = request.find(' ') + 1;
            const std::string path = request.substr(from, request.find(' ', from) - from);
            if (path == "/ok") Send(aClient, Answer("200 OK", "hello"));
            else if (path == "/ten") Send(aClient, Answer("200 OK", "0123456789"));
            else if (path == "/big") Send(aClient, Answer("200 OK", std::string(300000, 'x')));
            else if (path == "/empty") Send(aClient, Answer("200 OK", ""));
            else if (path == "/moved") Send(aClient, Answer("302 Found", "", "Location: " + Url("/ok") + "\r\n"));
            else if (path == "/loop") Send(aClient, Answer("302 Found", "", "Location: " + Url("/loop") + "\r\n"));
            else if (path == "/drip") // a byte every 100 ms: no single step ever takes long
            {
                if (!Send(aClient, "HTTP/1.1 200 OK\r\nConnection: close\r\nContent-Length: 100000\r\n\r\n")) return;
                for (int i = 0; i < 600 && !m_Stop && Send(aClient, "x"); i++)
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
            else if (path == "/hang") recv(aClient, buf, sizeof(buf), 0); // never answers; ends when they hang up
            else Send(aClient, Answer("404 Not Found", "nothing here"));
        }

        void Run()
        {
            while (!m_Stop)
            {
                const SOCKET client = accept(m_Listen, nullptr, nullptr);
                if (client == INVALID_SOCKET) return;
                m_Seen++;
                Handle(client);
                shutdown(client, SD_SEND);
                closesocket(client);
            }
        }

        SOCKET            m_Listen = INVALID_SOCKET;
        int               m_Port = 0;
        std::atomic<bool> m_Stop{false};
        std::atomic<int>  m_Seen{0};
        std::thread       m_Thread;
    };

    long long MsSince(Clock::time_point aStart)
    {
        return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - aStart).count();
    }

    Http::Options Max(size_t aBytes)
    {
        Http::Options o;
        o.MaxBytes = aBytes;
        return o;
    }
}

static void TestAnswers()
{
    const Server server;
    const Http::Response ok = Http::Get(server.Url("/ok"));
    CHECK(ok.Ok() && ok.Status == 200 && ok.Body == "hello" && !ok.Cancelled);
    const Http::Response missing = Http::Get(server.Url("/missing"));
    CHECK(!missing.Ok() && missing.Status == 404 && !missing.Error.empty());
    const Http::Response empty = Http::Get(server.Url("/empty"));
    CHECK(empty.Ok() && empty.Body.empty());
    CHECK(Http::Get(server.Url("/moved")).Body == "hello");
    CHECK(!Http::Get(server.Url("/loop")).Ok());

    const Http::Response tooBig = Http::Get(server.Url("/ten"), Max(9));
    CHECK(!tooBig.Ok() && tooBig.Body.size() <= 9);
    CHECK(Http::Get(server.Url("/ten"), Max(10)).Ok());
    // More than one read's worth.
    const Http::Response big = Http::Get(server.Url("/big"));
    CHECK(big.Ok() && big.Body == std::string(300000, 'x'));
}

static void TestAddresses()
{
    const Server server;
    Http::Options https;
    https.HttpsOnly = true;
    CHECK(!Http::Get(server.Url("/ok"), https).Ok());
    CHECK(server.Seen() == 0); // refused before connecting
    CHECK(!Http::Get("ftp://x/").Ok());
    CHECK(!Http::Get("").Ok());
    CHECK(!Http::Get("not an address").Ok());
}

static void TestTotalTime()
{
    const Server server;
    Http::Options o;
    o.TotalMs = 500;
    const auto start = Clock::now();
    const Http::Response drip = Http::Get(server.Url("/drip"), o);
    CHECK(!drip.Ok() && !drip.Cancelled && !drip.Error.empty());
    CHECK(MsSince(start) >= 400 && MsSince(start) < 3000);
}

static void TestStepTime()
{
    const Server server;
    Http::Options o;
    o.StepMs = 300;
    o.TotalMs = 60000;
    const auto start = Clock::now();
    const Http::Response hang = Http::Get(server.Url("/hang"), o);
    CHECK(!hang.Ok() && !hang.Cancelled);
    CHECK(MsSince(start) < 10000);
}

static void TestStopped()
{
    const Server server;
    Http::Options o;
    o.StepMs = 60000;
    o.TotalMs = 60000;
    const auto start = Clock::now();
    o.Stopped = [&] { return MsSince(start) >= 200; };
    const Http::Response hang = Http::Get(server.Url("/hang"), o);
    CHECK(hang.Cancelled && !hang.Ok() && !hang.Error.empty());
    CHECK(MsSince(start) < 2000);

    // Stopped before it began: nothing is asked for.
    const int seen = server.Seen();
    o.Stopped = [] { return true; };
    CHECK(Http::Get(server.Url("/ok"), o).Cancelled);
    CHECK(server.Seen() == seen);

    // Stopped at any moment of a download, again and again: nothing is left behind that a late
    // answer could still reach.
    for (int i = 0; i < 40; i++)
    {
        int asked = 0;
        o.Stopped = [&] { return ++asked > i % 8; };
        const Http::Response r = Http::Get(server.Url(i % 2 ? "/big" : "/moved"), o);
        CHECK(r.Cancelled != r.Ok());
    }

    // An exception from Stopped goes through, with the request closed behind it.
    bool thrown = false;
    int asks = 0;
    o.Stopped = [&]() -> bool
    {
        if (++asks < 4) return false; // so it's under way by then
        throw std::runtime_error("stop");
    };
    try { Http::Get(server.Url("/hang"), o); }
    catch (const std::runtime_error&) { thrown = true; }
    CHECK(thrown);
}

void RunHttpTests()
{
    TestAnswers();
    TestAddresses();
    TestTotalTime();
    TestStepTime();
    TestStopped();
}
