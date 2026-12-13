#pragma once

#include <cstdint>
#include <stdexcept>

namespace ai
{
    inline thread_local bool g_inParallelBotSense = false;
    inline thread_local void const* g_parallelSenseOwner = nullptr;
    inline thread_local uint32_t g_parallelSenseGroupId = 0;

    inline bool IsInParallelBotSense() noexcept { return g_inParallelBotSense; }

    struct SenseDeferredException : public std::exception
    {
        const char* what() const noexcept override { return "Deferred cross-bot sense"; }
    };

    struct ScopedParallelBotSense
    {
        bool prevActive;
        void const* prevOwner;
        uint32_t prevGroup;

        explicit ScopedParallelBotSense(void const* owner, uint32_t groupId = 0) noexcept
            : prevActive(g_inParallelBotSense), prevOwner(g_parallelSenseOwner), prevGroup(g_parallelSenseGroupId)
        {
            g_inParallelBotSense = true;
            g_parallelSenseOwner = owner;
            g_parallelSenseGroupId = groupId;
        }

        ~ScopedParallelBotSense() noexcept
        {
            g_inParallelBotSense = prevActive;
            g_parallelSenseOwner = prevOwner;
            g_parallelSenseGroupId = prevGroup;
        }

        ScopedParallelBotSense(ScopedParallelBotSense const&) = delete;
        ScopedParallelBotSense& operator=(ScopedParallelBotSense const&) = delete;
    };
}
