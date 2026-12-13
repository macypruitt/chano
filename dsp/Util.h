// chano 1 DSP core: framework-free helpers. No JUCE includes anywhere in /dsp.
#pragma once
#include <algorithm>
#include <cmath>

namespace chano1 {

constexpr double kPi = 3.14159265358979323846;

inline double dbToGain(double db) { return std::pow(10.0, db * 0.05); }
inline double gainToDb(double g) { return 20.0 * std::log10(std::max(g, 1e-12)); }

// One-pole parameter smoother. The first set() after prepare() snaps, so a
// freshly prepared processor starts on its target instead of gliding to it.
class Smoothed {
public:
    void prepare(double sampleRate, double ms) {
        a_ = 1.0 - std::exp(-1.0 / (0.001 * ms * sampleRate));
        first_ = true;
    }
    void set(double v) {
        if (first_) { y_ = target_ = v; first_ = false; }
        else target_ = v;
    }
    void snap(double v) { y_ = target_ = v; first_ = false; }
    bool active() const { return std::abs(target_ - y_) > 1e-6; }
    double next() {
        y_ += a_ * (target_ - y_);
        if (!active()) y_ = target_;
        return y_;
    }
    double value() const { return y_; }
    double target() const { return target_; }

private:
    double a_ = 1.0, y_ = 0.0, target_ = 0.0;
    bool first_ = true;
};

// Two one-poles in series, for controls that are turned by hand while audio
// plays (cut frequency, EQ gain). Unlike a single pole, both the value and its
// slope are continuous when the target jumps, so a block-rate stream of knob
// values leaves no corner in the gain curve for the ear to pick up as a tick.
class Glide {
public:
    void prepare(double sampleRate, double ms) {
        a_ = 1.0 - std::exp(-1.0 / (0.001 * 0.5 * ms * sampleRate));
        first_ = true;
    }
    void set(double v) {
        if (first_) snap(v);
        else target_ = v;
    }
    void snap(double v) { y1_ = y2_ = target_ = v; first_ = false; }
    bool active() const { return std::abs(target_ - y2_) > 1e-7 || std::abs(target_ - y1_) > 1e-7; }
    double next() {
        y1_ += a_ * (target_ - y1_);
        y2_ += a_ * (y1_ - y2_);
        if (!active()) y1_ = y2_ = target_;
        return y2_;
    }
    double value() const { return y2_; }

private:
    double a_ = 1.0, y1_ = 0.0, y2_ = 0.0, target_ = 0.0;
    bool first_ = true;
};

} // namespace chano1
