#ifndef EFRAMECLOCK_H
#define EFRAMECLOCK_H

// Decouples the render rate from the game logic rate.
//
// Game logic (simulation ticks, sprite animation clocks, tips lifetime, ...)
// always advances at a fixed 20 Hz, exactly like the original 20 FPS loop.
// Rendering happens as often as the display allows; between two logic steps
// positions are interpolated using alpha().
//
// In classic mode (smooth == false) every rendered frame is exactly one logic
// step and alpha() is always 1.0, which reproduces the original behaviour.
class eFrameClock {
public:
    static constexpr double sStepMs = 50.0; // 20 Hz
    static constexpr int sMaxSteps = 3;
    static constexpr double sMaxFrameDtMs = 100.0;

    static void setSmooth(const bool s);
    static bool smooth() { return sSmooth; }

    // Forget accumulated time, e.g. after the window was minimized.
    static void reset();
    // Call exactly once per rendered frame, before any widget paints.
    static void beginFrame();

    // Number of logic steps that should be executed during this frame.
    static int logicSteps() { return sLogicSteps; }
    // Progress [0, 1] between the last executed logic step and the next one.
    static double alpha() { return sAlpha; }
    // Real time elapsed since the previous frame (clamped), in milliseconds.
    static double frameDtMs() { return sFrameDtMs; }
private:
    static bool sSmooth;
    static bool sStarted;
    static double sLastMs;
    static double sAccMs;
    static int sLogicSteps;
    static double sAlpha;
    static double sFrameDtMs;
};

#endif // EFRAMECLOCK_H
