// SPDX-License-Identifier: LGPL-3.0-only
#include "Sha256.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <bcrypt.h>

#include <cstddef>
#include <limits>

#pragma comment(lib, "bcrypt.lib")

std::string Sha256::Hex(const std::string& aData)
{
    if (aData.size() > std::numeric_limits<ULONG>::max()) return {};
    unsigned char hash[32] = {};
    // It only reads the data, though its parameter isn't const.
    unsigned char* data = reinterpret_cast<unsigned char*>(const_cast<char*>(aData.data()));
    const NTSTATUS status = BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, data, static_cast<ULONG>(aData.size()),
                                       hash, static_cast<ULONG>(sizeof(hash)));
    if (!BCRYPT_SUCCESS(status)) return {};
    std::string out;
    out.reserve(sizeof(hash) * 2);
    for (const unsigned char b : hash)
    {
        constexpr char kDigits[] = "0123456789abcdef";
        out += kDigits[b >> 4];
        out += kDigits[b & 0x0F];
    }
    return out;
}
