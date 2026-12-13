// Drive-into-fixed-threshold compressor. Log-domain gain computer, ballistics
// applied to gain reduction in dB, ~30 % feedback detection, 70/30 max/mean
// stereo link, program-dependent AUTO release, parallel MIX.
#pragma once
#include "Svf.h"

namespace chano1 {

class Compressor {
public:
    void prepare(double sr) {
        sr_ = sr; dt_ = 1.0 / sr;
        drive_.prepare(sr, 30.0);
        mix_.prepare(sr, 30.0);
        reset();
    }
    void reset() {
        env_ = env2_ = mem_ = 0.0; gPrev_ = 1.0;
        for (auto& s : sc_) s.reset();
        minGr_ = 0.0;
    }
    void setDriveDb(double db) { drive_.set(db); }
    void setKnee(double widthDb, double slope) { knee_ = widthDb; slope_ = slope; } // slope = 1/ratio
    void setTimes(double attackMs, double releaseMs, bool autoRelease) {
        tAtt_ = 0.001 * attackMs; tRel_ = 0.001 * releaseMs; auto_ = autoRelease;
        tSmooth_ = std::max(0.0002, 0.3 * tAtt_);
    }
    void setScFilter(double hz) {
        scOn_ = hz > 0.0;
        if (scOn_) for (auto& s : sc_) s.set(hz, sr_);
    }
    void setMix(double m) { mix_.set(m); }

    void process(double& l, double& r) {
        if (drive_.active() || dirtyDrive_) cacheDrive(drive_.next());
        double xl = l * driveGain_, xr = r * driveGain_;

        double sl = xl, sr = xr;
        if (scOn_) { sl -= sc_[0].lp(sl); sr -= sc_[1].lp(sr); }

        // Feedback blend: the detector sees part of the already-compressed signal.
        double fb = (1.0 - kFeedback) + kFeedback * gPrev_;
        double al = std::abs(sl) * fb, ar = std::abs(sr) * fb;
        double level = 0.7 * std::max(al, ar) + 0.15 * (al + ar);
        double target = gainComputer(gainToDb(level));

        double t;
        if (target < env_) t = tAtt_;
        else if (auto_) {
            double fast = 0.480 / (3.0 - env_);            // opto: deeper GR moves faster
            t = fast + mem_ * (1.5 - fast);                // long compression releases slowly
        } else t = tRel_;
        env_ += dt_ / (t + dt_) * (target - env_);
        env2_ += dt_ / (tSmooth_ + dt_) * (env_ - env2_);  // second pole: no kinks in the GR trace
        mem_ += dt_ / (1.0 + dt_) * (std::clamp(-env2_ / 12.0, 0.0, 1.0) - mem_);

        gPrev_ = dbToGain(env2_);
        minGr_ = std::min(minGr_, env2_);
        double g = gPrev_ * driveGain_ * makeup_;
        double m = mix_.next();
        l += m * (l * g - l);
        r += m * (r * g - r);
    }

    // Deepest gain reduction (dB, <= 0) since the last call.
    double takeGainReductionDb() { double v = minGr_; minGr_ = 0.0; return v; }

private:
    static constexpr double kThresholdDb = -18.0;
    static constexpr double kFeedback = 0.3;

    void cacheDrive(double db) {
        driveGain_ = dbToGain(db);
        makeup_ = dbToGain(-0.5 * db); // level-compensate the drive (voicing: Milestone 7)
        dirtyDrive_ = false;
    }
    double gainComputer(double xDb) const {
        double over = xDb - kThresholdDb;
        if (2.0 * over < -knee_) return 0.0;
        if (knee_ > 0.0 && 2.0 * std::abs(over) <= knee_) {
            double a = over + 0.5 * knee_;
            return (slope_ - 1.0) * a * a / (2.0 * knee_);
        }
        return (slope_ - 1.0) * over;
    }

    double sr_ = 48000, dt_ = 1.0 / 48000;
    Smoothed drive_, mix_;
    double driveGain_ = 1, makeup_ = 1;
    bool dirtyDrive_ = true;
    double knee_ = 15, slope_ = 0.25;
    double tAtt_ = 0.003, tRel_ = 0.15, tSmooth_ = 0.001;
    bool auto_ = true, scOn_ = false;
    OnePole sc_[2];
    double env_ = 0, env2_ = 0, mem_ = 0, gPrev_ = 1, minGr_ = 0;
};

} // namespace chano1
