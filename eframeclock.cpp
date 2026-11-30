#include "eframeclock.h"

#include <chrono>
#include <cmath>
#include <algorithm>

bool eFrameClock::sSmooth = true;
bool eFrameClock::sStarted = false;
double eFrameClock::sLastMs = 0.;
double eFrameClock::sAccMs = 0.;
int eFrameClock::sLogicSteps = 1;
double eFrameClock::sAlpha = 1.;
double eFrameClock::sFrameDtMs = eFrameClock::sStepMs;

static double nowMs() {
    using namespace std::chrono;
    const auto t = steady_clock::now().time_since_epoch();
    return duration<double, std::milli>(t).count();
}

void eFrameClock::setSmooth(const bool s) {
    if(sSmooth == s) return;
    sSmooth = s;
    reset();
}

void eFrameClock::reset() {
    sStarted = false;
    sAccMs = 0.;
}

void eFrameClock::beginFrame() {
    const double now = nowMs();
    if(!sStarted) {
        sStarted = true;
        sLastMs = now - sStepMs;
        // first frame after a reset runs exactly one step
        sAccMs = sStepMs;
    }
    const double dt = std::clamp(now - sLastMs, 0., 250.);
    sLastMs = now;

    if(!sSmooth) {
        sLogicSteps = 1;
        sAlpha = 1.;
        sFrameDtMs = sStepMs;
        sAccMs = 0.;
        return;
    }

    sFrameDtMs = std::min(dt, sMaxFrameDtMs);
    sAccMs += dt;
    int steps = static_cast<int>(std::floor(sAccMs/sStepMs));
    if(steps > sMaxSteps) {
        // Logic can't keep up; drop the backlog so the game slows down
        // instead of spiralling (same as the original loop did).
        steps = sMaxSteps;
        sAccMs = std::fmod(sAccMs, sStepMs);
    } else {
        sAccMs -= steps*sStepMs;
    }
    sLogicSteps = steps;
    sAlpha = std::clamp(sAccMs/sStepMs, 0., 1.);
}
