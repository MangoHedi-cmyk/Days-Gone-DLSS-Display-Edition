#pragma once

#include "handoff.hpp"
#include <Windows.h>
#include <d3d12.h>
#include <wrl/client.h>
#include <atomic>
#include <memory>
#include <thread>

namespace days_gone_dlss::handoff
{
struct Counters
{
    std::atomic_uint64_t samples{}, scheduled{}, held{}, heldUs{}, missed{}, bypassed{};
    std::atomic_bool available{};
};

// Only the separate presentation queue may wait on this private fence. The
// copy fence still orders all texture use, even on cancellation or failure.
class QueueGate
{
public:
    explicit QueueGate(Counters& counters) : stats(counters) {}
    ~QueueGate() { stop(); }
    QueueGate(const QueueGate&) = delete;
    QueueGate& operator=(const QueueGate&) = delete;

    bool start(ID3D12Device* device) noexcept
    {
        LARGE_INTEGER frequency{};
        if (worker.joinable() || release || !QueryPerformanceFrequency(&frequency) || frequency.QuadPart <= 0) return false;
        toMicros = 1000000.0 / static_cast<double>(frequency.QuadPart);
        if (FAILED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&release)))) return false;
        stopEvent.reset(CreateEventW(nullptr, TRUE, FALSE, nullptr));
        submitEvent.reset(CreateEventW(nullptr, FALSE, FALSE, nullptr));
        copyEvent.reset(CreateEventW(nullptr, FALSE, FALSE, nullptr));
        timer.reset(CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
            TIMER_MODIFY_STATE | SYNCHRONIZE));
        if (!stopEvent || !submitEvent || !copyEvent || !timer) return false;
        try { worker = std::thread([this] { run(); }); }
        catch (...) { return false; }
        stats.available = true;
        return true;
    }

    void stop() noexcept
    {
        if (!worker.joinable()) return;
        SetEvent(stopEvent.get());
        worker.join();
        stats.available = false;
    }

    void reset() noexcept { cadence.reset(); }

    // Called by the presenter just after the real copy dependency is enqueued.
    // At most one ticket exists. A busy worker never blocks the calling thread.
    void submit(ID3D12CommandQueue* present, ID3D12Fence* copy, UINT64 value, unsigned multiplier) noexcept
    {
        if (!multiplier || !stats.available)
        {
            reset();
            return;
        }
        if (pending.load(std::memory_order_acquire))
        {
            ++stats.bypassed;
            reset();
            return;
        }
        const Time now = clock();
        const Time deadline = cadence.submit(now, lastCost, multiplier);
        if (FAILED(copy->SetEventOnCompletion(value, copyEvent.get())))
        {
            stats.available = false;
            return;
        }
        ticket = {now, deadline, ++serial};
        pending.store(true, std::memory_order_release);
        if (!SetEvent(submitEvent.get()))
        {
            stats.available = false;
            return;
        }
        // The worker has everything it needs to release this wait, independent
        // of any Direct3D or DXGI calls still to be made by the game.
        if (deadline)
        {
            if (FAILED(present->Wait(release.Get(), serial))) stats.available = false;
            else ++stats.scheduled;
        }
    }

private:
    struct Close { void operator()(HANDLE h) const noexcept { CloseHandle(h); } };
    using Handle = std::unique_ptr<void, Close>;
    struct Ticket { Time submitted, deadline; UINT64 value; };

    Time clock() const noexcept
    {
        LARGE_INTEGER stamp{};
        QueryPerformanceCounter(&stamp);
        return static_cast<Time>(static_cast<double>(stamp.QuadPart) * toMicros);
    }

    // Both events race the timer. If the timer wins the GPU is free to present
    // as soon as the copy completes. Never spin on a core or wait on DXGI.
    bool waitUntil(Time deadline, bool watchCopy) noexcept
    {
        // Prefer releasing a little early over overshooting the copy's normal
        // completion. Timer delivery and the queue signal both take time.
        constexpr Time wakeAllowance = 300;
        const Time remaining = deadline - clock() - wakeAllowance;
        if (remaining < 60) return false;
        LARGE_INTEGER relative{};
        relative.QuadPart = -10 * remaining;
        if (!SetWaitableTimer(timer.get(), &relative, 0, nullptr, nullptr, FALSE)) return false;
        const HANDLE events[]{stopEvent.get(), timer.get(), copyEvent.get()};
        const auto timeout = static_cast<DWORD>((remaining + 999) / 1000 + 1);
        return WaitForMultipleObjects(watchCopy ? 3u : 2u, events, FALSE, timeout) == WAIT_OBJECT_0 + 2;
    }

    void run() noexcept
    {
        const HANDLE jobs[]{stopEvent.get(), submitEvent.get()};
        const HANDLE copies[]{stopEvent.get(), copyEvent.get()};
        while (WaitForMultipleObjects(2, jobs, FALSE, INFINITE) == WAIT_OBJECT_0 + 1)
        {
            if (!pending.load(std::memory_order_acquire)) continue;
            const auto job = ticket;
            Time ready{};
            bool lostTiming{};
            if (job.deadline)
            {
                if (waitUntil(job.deadline, true))
                {
                    ready = clock();
                    waitUntil(std::min(job.deadline, ready + Cadence::MaxHold), false);
                }
                if (FAILED(release->Signal(job.value))) break;
                const Time sent = clock();
                if (sent > job.deadline + 350) ++stats.missed;
                lostTiming = sent > job.deadline + 700;
                if (ready && sent - ready >= 100)
                {
                    ++stats.held;
                    stats.heldUs += static_cast<std::uint64_t>(sent - ready);
                }
            }
            if (!ready)
            {
                if (WaitForMultipleObjects(2, copies, FALSE, INFINITE) != WAIT_OBJECT_0 + 1) break;
                ready = clock();
            }
            // If Windows starved the worker, requalify the cadence before
            // attempting another timed wait.
            lastCost = lostTiming ? -1 : ready - job.submitted;
            ++stats.samples;
            pending.store(false, std::memory_order_release);
        }
        // Release a pending ticket before the swap chain drains. This is a
        // private time fence. It cannot mark unfinished game copies as ready.
        stats.available = false;
        release->Signal(UINT64_MAX - 1);
    }

    Counters& stats;
    Cadence cadence;
    double toMicros{};
    Handle stopEvent, submitEvent, copyEvent, timer;
    Microsoft::WRL::ComPtr<ID3D12Fence> release;
    std::thread worker;
    std::atomic_bool pending{};
    Ticket ticket{};
    Time lastCost{};
    UINT64 serial{};
};
}
