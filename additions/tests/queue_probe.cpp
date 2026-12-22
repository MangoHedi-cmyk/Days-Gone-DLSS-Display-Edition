// Headless Direct3D 12 exercise. No game, swap chain, window or display mode.
#include "handoff_queue.hpp"
#include <cstdio>
#include <stdexcept>
#include <vector>

using namespace days_gone_dlss::handoff;
using Microsoft::WRL::ComPtr;

namespace
{
void require(bool ok, const char* message)
{
    if (!ok) throw std::runtime_error(message);
}
void check(HRESULT result) { require(SUCCEEDED(result), "Direct3D call failed"); }
Time now()
{
    LARGE_INTEGER qpc{}, hz{};
    QueryPerformanceCounter(&qpc);
    QueryPerformanceFrequency(&hz);
    return static_cast<Time>(static_cast<double>(qpc.QuadPart) * 1000000.0 / static_cast<double>(hz.QuadPart));
}
void until(HANDLE timer, Time target)
{
    LARGE_INTEGER due{};
    due.QuadPart = -10 * (target - now());
    if (due.QuadPart >= 0) return;
    require(SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE) != 0, "arming clock");
    require(WaitForSingleObject(timer, 1000) == WAIT_OBJECT_0, "timer timeout");
}
}

int main()
try
{
    ComPtr<ID3D12Device> device;
    check(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&device)));
    ComPtr<ID3D12CommandQueue> render, display;
    D3D12_COMMAND_QUEUE_DESC desc{};
    check(device->CreateCommandQueue(&desc, IID_PPV_ARGS(&render)));
    check(device->CreateCommandQueue(&desc, IID_PPV_ARGS(&display)));
    ComPtr<ID3D12Fence> input, copy, done;
    check(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&input)));
    check(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&copy)));
    check(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&done)));
    const auto timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    const auto event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    require(timer && event, "event initialization");
    UINT64 id{};
    for (const auto multiplier : {1u, 2u})
    {
        Counters stats;
        QueueGate gate(stats);
        require(gate.start(device.Get()), "starting handoff");
        Time next = now();
        std::vector<Time> early, late;
        for (unsigned i = 0; i != 141; ++i)
        {
            until(timer, next);
            next += 6370 * multiplier;
            const auto start = now();
            ++id;
            check(render->Wait(input.Get(), id));
            check(render->Signal(copy.Get(), id));
            check(display->Wait(copy.Get(), id));
            gate.submit(display.Get(), copy.Get(), id, multiplier);
            check(display->Signal(done.Get(), id));
            const bool quick = i >= 35 && i % 11 == 2;
            const bool slow = i >= 35 && i % 11 == 3;
            if (i == 140) gate.stop(); // Must release the time fence without satisfying the copy.
            until(timer, start + (quick ? 1200 : slow ? 4600 : 3000));
            const bool premature = done->GetCompletedValue() >= id;
            const Time ready = now();
            check(input->Signal(id));
            require(!premature, "display completed before the copy");
            check(done->SetEventOnCompletion(id, event));
            require(WaitForSingleObject(event, 1000) == WAIT_OBJECT_0, "GPU queue hung");
            const Time cost = now() - ready;
            if (quick) early.push_back(cost);
            if (slow) late.push_back(cost);
        }
        std::sort(early.begin(), early.end());
        std::sort(late.begin(), late.end());
        std::printf("%ux schedules %llu, holds %llu, missed %llu, busy %llu, early/late median delay %lld/%lld us\n",
            multiplier, stats.scheduled.load(), stats.held.load(), stats.missed.load(), stats.bypassed.load(),
            early[early.size()/2], late[late.size()/2]);
        require(stats.scheduled && stats.held && !stats.available, "inactive timing path");
        require(early[early.size()/2] > late[late.size()/2] + 500, "early copy was not held");
        require(late[late.size()/2] < 1000, "late copy was blocked");
    }
    CloseHandle(event);
    CloseHandle(timer);
    return 0;
}
catch (const std::exception& e)
{
    std::fprintf(stderr, "%s\n", e.what());
    return 1;
}
