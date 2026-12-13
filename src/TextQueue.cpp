// SPDX-License-Identifier: LGPL-3.0-only
#include "TextQueue.h"

static_assert((TextQueue::kCapacity & (TextQueue::kCapacity - 1)) == 0, "kCapacity must be a power of two");

TextQueue::EAction TextQueue::Decide(bool aTaking, uint32_t aMsg, uint64_t aWParam)
{
    switch (aMsg)
    {
    case kMsgChar:
        return aTaking && aWParam > 0 && aWParam < 0x10000 ? EAction::Take : EAction::PassOn;
    case kMsgLButtonDown:
    case kMsgLButtonDbl:
    case kMsgRButtonDown:
    case kMsgRButtonDbl:
    case kMsgMButtonDown:
    case kMsgMButtonDbl:
    case kMsgXButtonDown:
    case kMsgXButtonDbl:
    case kMsgKillFocus:
    case kMsgActivateApp:
        return EAction::Stop;
    default:
        return EAction::PassOn;
    }
}

bool TextQueue::Taking(bool aGateOpen, bool aQueued, uint64_t aNowMs, uint64_t aLastFrameMs)
{
    const bool fresh = aLastFrameMs != 0 && aNowMs >= aLastFrameMs && aNowMs - aLastFrameMs < kFreshMs;
    return fresh && (aGateOpen || aQueued);
}

bool TextQueue::OursDuringDraw(uint32_t aActiveId, uint32_t aAliveBefore, uint32_t aAliveAfter, uint32_t aTextStateId)
{
    return aActiveId != 0 && aAliveAfter == aActiveId && aAliveBefore != aActiveId && aTextStateId == aActiveId;
}

bool TextQueue::Gate::Taking() const
{
    return (m_State.load(std::memory_order_acquire) & 1u) != 0;
}

void TextQueue::Gate::Stop()
{
    uint32_t old = m_State.load(std::memory_order_relaxed);
    while (!m_State.compare_exchange_weak(old, ((old >> 1) + 1u) << 1, std::memory_order_acq_rel)) {}
}

uint32_t TextQueue::Gate::Mark() const
{
    return m_State.load(std::memory_order_acquire) >> 1;
}

void TextQueue::Gate::Publish(uint32_t aMark, bool aOurs)
{
    uint32_t old = m_State.load(std::memory_order_relaxed);
    for (;;)
    {
        // A stop since the mark: the frame's look is out of date, so the gate stays closed.
        const bool open = aOurs && (old >> 1) == aMark;
        const uint32_t desired = (old & ~1u) | (open ? 1u : 0u);
        if (desired == old || m_State.compare_exchange_weak(old, desired, std::memory_order_acq_rel)) return;
    }
}

bool TextQueue::Ring::Push(uint16_t aUnit)
{
    const uint32_t write = m_Write.load(std::memory_order_relaxed);
    if (write - m_Read.load(std::memory_order_acquire) >= kCapacity) return false;
    m_Units[write & (kCapacity - 1)] = aUnit;
    m_Write.store(write + 1u, std::memory_order_release);
    return true;
}

bool TextQueue::Ring::Queued() const
{
    return m_Read.load(std::memory_order_acquire) != m_Write.load(std::memory_order_acquire);
}

bool TextQueue::Ring::Pop(uint16_t& aUnit)
{
    const uint32_t read = m_Read.load(std::memory_order_relaxed);
    if (read == m_Write.load(std::memory_order_acquire)) return false;
    aUnit = m_Units[read & (kCapacity - 1)];
    m_Read.store(read + 1u, std::memory_order_release);
    return true;
}
