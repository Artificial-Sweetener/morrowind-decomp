// The repeating timers.
#include <game/periodic_timers.h>
#include <game/world_controller.h>

// Passing the AI timer by value leaves the third list insertion out of line.
static inline void SetThreeSecondTimer(PeriodicTimers* pTimers, PeriodicTimer kTimer) {
    pTimers->m_kThreeSeconds = kTimer;
}

PeriodicTimers::PeriodicTimers() {
    m_kFiveSeconds = PeriodicTimer(5.0f);
    SetThreeSecondTimer(this, PeriodicTimer(3.0f));
    m_kOneSecond = PeriodicTimer(1.0f);
    m_kTimers.push_back(m_kFiveSeconds);
    m_kTimers.push_back(m_kThreeSeconds);
    m_kTimers.push_back(m_kOneSecond);
}

PeriodicTimers::~PeriodicTimers() {
    if (m_kTimers.size()) {
        for (std::list<PeriodicTimer>::iterator it = m_kTimers.begin(); it != m_kTimers.end(); ++it) (*it).Reset();
    }
    m_kTimers.clear();
}

bool PeriodicTimers::Advance(const PeriodicTimer& kTimer) {
    PeriodicTimer* pTimer = 0;
    if (m_kTimers.size()) {
        std::list<PeriodicTimer>::iterator it = m_kTimers.begin();
        if (it != m_kTimers.end()) {
            while (true) {
                if (it->m_fInterval == kTimer.m_fInterval) {
                    pTimer = &*it;
                    break;
                }
                ++it;
                if (it == m_kTimers.end()) break;
            }
        }
    }
    if (pTimer) {
        pTimer->m_fElapsed += g_pWorldController->m_fDeltaTime;
        if (pTimer->m_fElapsed >= pTimer->m_fInterval) {
            pTimer->m_fElapsed = 0.0f;
            return true;
        }
    }
    return false;
}
