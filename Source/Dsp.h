#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>
#include <vector>
#include "Presets.h"

struct Line {
    std::vector<float> b; int w = 0;
    void prepare(int n) { b.assign((size_t) n, 0.0f); w = 0; }
    void push(float x) { b[(size_t) w] = x; if (++w >= (int) b.size()) w = 0; }
    float read(float d) const {                       // interpolacion lineal
        const int n = (int) b.size();
        float p = (float) w - d; while (p < 0) p += (float) n;
        int i = (int) p; const float f = p - (float) i; i %= n;
        return b[(size_t) i] + f * (b[(size_t) ((i + 1) % n)] - b[(size_t) i]);
    }
};

class Chain {
    using F = juce::IIRFilter; using C = juce::IIRCoefficients;
    using S = juce::SmoothedValue<float>;
    enum { odHp, odLp, aLow, aMid, aHigh, tBass, tMid, tTreb, tPres, cabHp, cabLp, cabLp2,
           gBass, gMid, gTreb, gPres, fbLp, NumF };
    std::array<std::array<F, NumF>, 2> f;
    Line chL[2], dl[2];
    juce::Reverb reverb;
    S in, out, wet, byp, time; std::array<S, 6> on;   // comp, od, chorus, delay, reverb, amp
    float env = 0, gateEnv = 0, gateGain = 1, phase = 0, sr = 44100;

    static float db(float d) { return std::pow(10.0f, d / 20.0f); }
    float coef(float ms) const { return std::exp(-1.0f / (0.001f * ms * sr)); }
    void set(int i, const C& c) { f[0][(size_t) i].setCoefficients(c); f[1][(size_t) i].setCoefficients(c); }
    float run(int c, int i, float x) { return f[(size_t) c][(size_t) i].processSingleSampleRaw(x); }

public:
    void prepare(double rateHz) {
        sr = (float) rateHz;
        for (int c = 0; c < 2; ++c) {
            chL[c].prepare((int) (sr * 0.05f) + 4); dl[c].prepare((int) (sr * 2.1f) + 4);
            for (auto& x : f[(size_t) c]) x.reset();
        }
        reverb.setSampleRate(rateHz); reverb.reset();
        for (auto* s : { &in, &out, &wet, &byp }) s->reset(rateHz, 0.03);
        for (auto& s : on) s.reset(rateHz, 0.03);
        time.reset(rateHz, 0.25); time.setCurrentAndTargetValue(0.3f * sr);
        env = gateEnv = phase = 0; gateGain = 1;
    }

    void process(float* L, float* R, int num, double bpm, const std::array<float, NumParams>& p) {
        in.setTargetValue(db(p[input])); out.setTargetValue(db(p[output]));
        wet.setTargetValue(p[dryWet] * 0.01f); byp.setTargetValue(p[bypass]);
        const int ids[6] { compOn, odOn, chOn, dlOn, rvOn, ampOn };
        for (int i = 0; i < 6; ++i) on[(size_t) i].setTargetValue(p[(size_t) ids[i]]);

        // Compresor
        const float thr = -10.0f - 3.0f * p[sustain];
        const float att = coef(1.0f + 5.0f * p[attack]), rel = coef(40.0f + 56.0f * p[release]);
        const float makeup = db(1.2f * p[sustain] + p[compOut]);
        // Puerta de ruido
        const float gThr = p[gate] > 0.01f ? db(-80.0f + 4.0f * p[gate]) : 0.0f;
        const float gRel = coef(80.0f), gSmooth = coef(5.0f);

        // Amplificador: ganancia, graves dB, frec. medios, medios dB, agudos dB, corte gabinete
        static const float m[5][6] = { {1.0f, 2,  450,-4, 2, 6500}, {1.0f, 0, 500,-4, 5, 7500},
                                       {1.0f, 1,  800, 1, 2, 6800}, {2.5f, 2, 750, 3, 1, 5500},
                                       {1.6f,-1, 1100, 4, 1, 4800} };
        const int mi = juce::jlimit(0, 4, (int) p[model]);
        auto knob = [&p](Id i) { return db((p[(size_t) i] - 5.0f) * 2.4f); };
        const double r = sr;
        const float top = 0.45f * sr;
        set(odHp, C::makeHighPass(r, 160.0));
        set(odLp, C::makeLowPass(r, juce::jmin(top, 1200.0f + 500.0f * p[tone])));
        set(aLow,  C::makeLowShelf(r, 150, 0.7, db(m[mi][1])));
        set(aMid,  C::makePeakFilter(r, m[mi][2], 0.8, db(m[mi][3])));
        set(aHigh, C::makeHighShelf(r, 3000, 0.7, db(m[mi][4])));
        set(tBass, C::makeLowShelf(r, 200, 0.7, knob(bass)));
        set(tMid,  C::makePeakFilter(r, 700, 0.8, knob(mid)));
        set(tTreb, C::makeHighShelf(r, 2500, 0.7, knob(treble)));
        set(tPres, C::makePeakFilter(r, 4500, 0.9, knob(presence)));
        set(cabHp, C::makeHighPass(r, 75.0));
        set(cabLp,  C::makeLowPass(r, juce::jmin(top, m[mi][5]), 0.8));
        set(cabLp2, C::makeLowPass(r, juce::jmin(top, m[mi][5] * 1.25f), 0.6));
        set(gBass, C::makeLowShelf(r, 120, 0.7, db(p[eqBass])));
        set(gMid,  C::makePeakFilter(r, 800, 0.8, db(p[eqMid])));
        set(gTreb, C::makeHighShelf(r, 3500, 0.7, db(p[eqTreble])));
        set(gPres, C::makePeakFilter(r, 5000, 1.0, db(p[eqPres])));
        set(fbLp,  C::makeLowPass(r, juce::jmin(top, 4200.0f)));

        const float aGain = (1.0f + p[gain] * p[gain] * 0.08f) * m[mi][0];
        const float aOut = p[master] * 0.2f / std::sqrt(aGain);
        const float dGain = 1.0f + p[drive] * 3.0f;

        float seconds = p[dlTime] * 0.001f;
        const int sy = (int) p[sync];                 // 1 negra, 2 corchea con puntillo, 3 corchea
        if (sy > 0 && bpm > 20) seconds = (float) (60.0 / bpm) * (sy == 1 ? 1.0f : sy == 2 ? 0.75f : 0.5f);
        time.setTargetValue(juce::jlimit(0.02f, 2.0f, seconds) * sr);
        const float fb = p[feedback] * 0.085f;
        const float lfoStep = (0.1f + 0.4f * p[rate]) * juce::MathConstants<float>::twoPi / sr;

        juce::Reverb::Parameters rp;
        rp.roomSize = 0.03f * p[room] + 0.065f * p[decay]; rp.damping = p[damp] * 0.1f;
        rp.wetLevel = 1.0f / 3.0f; rp.dryLevel = 0; rp.width = 1; rp.freezeMode = 0;
        reverb.setParameters(rp);

        for (int n = 0; n < num; ++n) {
            const float raw[2] { L[n], R[n] };
            const float ig = in.getNextValue();
            float x[2] { raw[0] * ig, raw[1] * ig };
            std::array<float, 6> g; for (size_t i = 0; i < 6; ++i) g[i] = on[i].getNextValue();

            const float level = juce::jmax(std::abs(x[0]), std::abs(x[1]));
            gateEnv = juce::jmax(level, gateEnv * gRel);
            gateGain = gSmooth * gateGain + (1 - gSmooth) * (gateEnv >= gThr ? 1.0f : 0.0f);
            x[0] *= gateGain; x[1] *= gateGain;
            const float dry[2] { x[0], x[1] };

            const float det = level * gateGain;       // detector enlazado L/R
            const float k = det > env ? att : rel;
            env = k * env + (1 - k) * det;
            const float over = juce::jmax(0.0f, 20.0f * std::log10(env + 1.0e-6f) - thr);
            const float cg = db(-0.75f * over) * makeup, cm = g[0] * p[compMix] * 0.1f;

            for (int c = 0; c < 2; ++c) {
                x[c] += cm * (x[c] * cg - x[c]);

                const float d = std::tanh(run(c, odHp, x[c]) * dGain) / (1.0f + p[drive] * 0.12f);
                const float od = run(c, odLp, d) * p[odLevel] * 0.2f;
                x[c] += g[1] * p[odMix] * 0.1f * (od - x[c]);

                float a = run(c, aMid, run(c, aLow, x[c]));
                a = std::tanh(run(c, aHigh, a) * aGain) * aOut;
                for (int i = tBass; i <= cabLp2; ++i) a = run(c, i, a);
                x[c] += g[5] * (a - x[c]);

                for (int i = gBass; i <= gPres; ++i) x[c] = run(c, i, x[c]);
            }

            // Chorus: fase distinta por canal segun Width
            phase += lfoStep; if (phase > juce::MathConstants<float>::twoPi) phase -= juce::MathConstants<float>::twoPi;
            for (int c = 0; c < 2; ++c) {
                const float lfo = std::sin(phase + (float) c * p[width] * 0.1f * 2.0f);
                chL[c].push(x[c]);
                const float voice = chL[c].read(sr * 0.001f * (12.0f + 0.5f * p[depth] * lfo));
                x[c] += g[2] * p[chMix] * 0.06f * (voice - x[c]);
            }

            // Delay (ping-pong si Stereo)
            const float t = time.getNextValue();
            const float e[2] { dl[0].read(t), dl[1].read(t) };
            const bool ping = p[stereo] > 0.5f;
            const float monoIn = 0.5f * (x[0] + x[1]);
            dl[0].push(g[3] * (ping ? monoIn : x[0]) + fb * run(0, fbLp, ping ? e[1] : e[0]));
            dl[1].push(g[3] * (ping ? 0.0f : x[1])   + fb * run(1, fbLp, ping ? e[0] : e[1]));
            for (int c = 0; c < 2; ++c) x[c] += g[3] * p[dlMix] * 0.08f * e[c];

            float wl = x[0] * g[4], wr = x[1] * g[4];
            reverb.processStereo(&wl, &wr, 1);
            x[0] += g[4] * p[rvMix] * 0.1f * wl; x[1] += g[4] * p[rvMix] * 0.1f * wr;

            const float w = wet.getNextValue(), og = out.getNextValue(), b = byp.getNextValue();
            for (int c = 0; c < 2; ++c) {
                const float y = (dry[c] + w * (x[c] - dry[c])) * og;
                (c == 0 ? L : R)[n] = y + b * (raw[c] - y);
            }
        }
    }
};
