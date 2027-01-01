// Hill Climb Adventure - original procedural audio and icon generator.
// Usage: node tools/generate_assets.js
// Produces 16-bit PCM WAV files in assets/sounds and a 256x256 PNG icon.
// All sounds and artwork are synthesized from scratch (no third-party samples).
'use strict';

const fs = require('fs');
const path = require('path');
const zlib = require('zlib');

const ROOT = path.resolve(__dirname, '..');
const SOUND_DIR = path.join(ROOT, 'assets', 'sounds');
const IMAGE_DIR = path.join(ROOT, 'assets', 'images');
fs.mkdirSync(SOUND_DIR, { recursive: true });
fs.mkdirSync(IMAGE_DIR, { recursive: true });

const SR = 44100;
const TAU = Math.PI * 2;

function clamp(x, a = -1, b = 1) { return Math.max(a, Math.min(b, x)); }
function lerp(a, b, t) { return a + (b - a) * t; }
function smooth(t) { t = clamp(t, 0, 1); return t * t * (3 - 2 * t); }

class Track {
    constructor(seconds, channels = 1) {
        this.n = Math.ceil(seconds * SR);
        this.ch = channels;
        this.data = new Float32Array(this.n * channels);
    }
    add(t, value, pan = 0, gain = 1) {
        const i = Math.floor(t * SR);
        if (i < 0 || i >= this.n) return;
        if (this.ch === 1) { this.data[i] += value * gain; return; }
        const p = clamp(pan, -1, 1) * 0.5 + 0.5;
        this.data[i * 2] += value * gain * Math.cos(p * Math.PI * 0.5);
        this.data[i * 2 + 1] += value * gain * Math.sin(p * Math.PI * 0.5);
    }
    write(name, peak = 0.86) {
        let maxAbs = 0;
        for (let i = 0; i < this.data.length; i++) maxAbs = Math.max(maxAbs, Math.abs(this.data[i]));
        const norm = maxAbs > 0 ? peak / maxAbs : 1;
        const bytes = Buffer.alloc(44 + this.data.length * 2);
        bytes.write('RIFF', 0); bytes.writeUInt32LE(36 + this.data.length * 2, 4); bytes.write('WAVE', 8);
        bytes.write('fmt ', 12); bytes.writeUInt32LE(16, 16); bytes.writeUInt16LE(1, 20);
        bytes.writeUInt16LE(this.ch, 22); bytes.writeUInt32LE(SR, 24);
        bytes.writeUInt32LE(SR * this.ch * 2, 28); bytes.writeUInt16LE(this.ch * 2, 32);
        bytes.writeUInt16LE(16, 34); bytes.write('data', 36); bytes.writeUInt32LE(this.data.length * 2, 40);
        for (let i = 0; i < this.data.length; i++) {
            let s = Math.tanh(this.data[i] * norm * 1.15) / 1.15;
            bytes.writeInt16LE(Math.round(clamp(s, -1, 1) * 32767), 44 + i * 2);
        }
        const file = path.join(SOUND_DIR, name + '.wav');
        fs.writeFileSync(file, bytes);
        console.log('  wrote', path.relative(ROOT, file), (bytes.length / 1024).toFixed(1) + ' KB');
    }
}

// Simple deterministic noise for texture and percussion.
function makeNoise(seed = 12345) {
    let s = seed >>> 0;
    return () => {
        s = (Math.imul(s, 1664525) + 1013904223) >>> 0;
        return (s / 0xffffffff) * 2 - 1;
    };
}

function addTone(tr, start, dur, freq, amp, opts = {}) {
    const { wave = 'sine', attack = 0.005, release = dur, pan = 0, detune = 0, vibrato = 0, vibratoRate = 5.5, sweepTo = null } = opts;
    const n = Math.floor(dur * SR);
    const i0 = Math.floor(start * SR);
    let phase = 0;
    for (let i = 0; i < n; i++) {
        const t = i / SR;
        const u = i / Math.max(1, n - 1);
        const env = Math.min(1, t / attack) * Math.pow(1 - u, release <= 0 ? 0 : 1) * (release < dur ? Math.max(0, 1 - (t - release) / Math.max(0.001, dur - release)) : 1);
        let f = freq;
        if (sweepTo !== null) f = freq * Math.pow(sweepTo / freq, u);
        if (vibrato) f *= 1 + Math.sin(TAU * vibratoRate * t) * vibrato;
        phase += TAU * f / SR;
        let s;
        if (wave === 'sine') s = Math.sin(phase);
        else if (wave === 'triangle') s = (2 / Math.PI) * Math.asin(Math.sin(phase));
        else if (wave === 'saw') s = 2 * ((phase / TAU) % 1) - 1;
        else if (wave === 'square') s = Math.sin(phase) >= 0 ? 1 : -1;
        else s = Math.sin(phase + detune);
        const idx = i0 + i;
        if (idx >= 0 && idx < tr.n) {
            if (tr.ch === 2) {
                const p = pan * 0.5 + 0.5;
                tr.data[idx * 2] += s * env * amp * Math.cos(p * Math.PI * 0.5);
                tr.data[idx * 2 + 1] += s * env * amp * Math.sin(p * Math.PI * 0.5);
            } else tr.data[idx] += s * env * amp;
        }
    }
}

// ---------------------------------------------------------------------------
// Sound effects
// ---------------------------------------------------------------------------
function makeEngineLoop() {
    const tr = new Track(1.0, 1);
    const noise = makeNoise(77);
    let lp = 0;
    for (let i = 0; i < tr.n; i++) {
        const t = i / SR;
        const chug = 0.62 + 0.38 * Math.pow(Math.abs(Math.sin(TAU * 27 * t)), 0.6);
        let s = 0.48 * Math.sin(TAU * 55 * t) + 0.24 * Math.sin(TAU * 110 * t + 0.35 * Math.sin(TAU * 55 * t));
        s += 0.14 * Math.sin(TAU * 165 * t) + 0.10 * Math.sin(TAU * 220 * t + 0.6);
        lp = lp * 0.82 + noise() * 0.18;
        s += lp * 0.5 * (0.4 + 0.6 * Math.abs(Math.sin(TAU * 55 * t)));
        tr.data[i] = Math.tanh(s * chug * 1.3) * 0.7;
    }
    tr.write('engine_loop', 0.82);
}

function makeCoin() {
    const tr = new Track(0.42, 2);
    addTone(tr, 0.0, 0.085, 1318.5, 0.7, { wave: 'triangle', pan: -0.12 });
    addTone(tr, 0.0, 0.085, 2637, 0.18, { wave: 'sine', pan: -0.12 });
    addTone(tr, 0.075, 0.36, 1760, 0.7, { wave: 'triangle', pan: 0.12 });
    addTone(tr, 0.075, 0.36, 3520, 0.2, { wave: 'sine', pan: 0.12 });
    addTone(tr, 0.11, 0.3, 2637, 0.1, { wave: 'sine', pan: 0.2 });
    tr.write('coin', 0.8);
}

function makeFuel() {
    const tr = new Track(0.55, 1);
    const notes = [330, 440, 550, 660, 780];
    notes.forEach((f, k) => {
        addTone(tr, k * 0.065, 0.15, f, 0.45, { wave: 'sine', attack: 0.01, sweepTo: f * 1.35 });
        addTone(tr, k * 0.065, 0.11, f * 2, 0.12, { wave: 'triangle' });
    });
    addTone(tr, 0.34, 0.2, 1046, 0.25, { wave: 'triangle', release: 0.08 });
    tr.write('fuel', 0.8);
}

function makeCrash() {
    const tr = new Track(0.7, 2);
    const noise = makeNoise(999);
    let lp = 0, hp = 0, prev = 0;
    for (let i = 0; i < tr.n; i++) {
        const t = i / SR;
        const env = Math.exp(-t * 7.5);
        const w = noise();
        lp = lp * 0.86 + w * 0.14;
        hp = w - prev; prev = w;
        const crunch = (lp * 0.9 + hp * 0.35) * env;
        const thump = Math.sin(TAU * (60 * t + 45 * (1 - Math.exp(-t * 18)) / 18 * 6)) * Math.exp(-t * 10) * 0.8;
        const metal = Math.sin(TAU * 287 * t + Math.sin(TAU * 13 * t) * 2) * Math.exp(-t * 9) * 0.16;
        tr.add(t, (crunch + thump + metal) * 0.9, Math.sin(t * 21) * 0.6);
    }
    tr.write('crash', 0.9);
}

function makeClick() {
    const tr = new Track(0.09, 1);
    addTone(tr, 0.0, 0.07, 760, 0.5, { wave: 'triangle', sweepTo: 1180, release: 0.03 });
    addTone(tr, 0.0, 0.035, 2200, 0.15, { wave: 'sine', release: 0.01 });
    tr.write('click', 0.6);
}

function makeFlip() {
    const tr = new Track(0.72, 2);
    const noise = makeNoise(4321);
    let lp = 0;
    for (let i = 0; i < tr.n; i++) {
        const t = i / SR;
        const u = t / 0.72;
        const env = Math.sin(Math.PI * u) ** 1.6;
        lp = lp * 0.74 + noise() * 0.26;
        const whoosh = lp * env * 0.55 * (0.5 + 0.5 * Math.sin(TAU * (2 + 7 * u) * t));
        tr.add(t, whoosh, Math.sin(TAU * 0.8 * t) * 0.8);
    }
    const notes = [523.25, 659.25, 783.99, 1046.5, 1318.5];
    notes.forEach((f, k) => {
        addTone(tr, 0.06 + k * 0.075, 0.34, f, 0.28, { wave: 'triangle', pan: -0.3 + k * 0.15, release: 0.12 });
        addTone(tr, 0.06 + k * 0.075, 0.25, f * 2, 0.07, { wave: 'sine', pan: -0.3 + k * 0.15 });
    });
    tr.write('flip', 0.82);
}

function makeLand() {
    const tr = new Track(0.3, 1);
    const noise = makeNoise(222);
    let lp = 0;
    for (let i = 0; i < tr.n; i++) {
        const t = i / SR;
        lp = lp * 0.94 + noise() * 0.06;
        const s = Math.sin(TAU * (95 * t - 70 * t * t)) * Math.exp(-t * 20) * 0.9 + lp * Math.exp(-t * 28) * 0.7;
        tr.data[i] += s;
    }
    tr.write('land', 0.75);
}

function makeJump() {
    const tr = new Track(0.24, 1);
    addTone(tr, 0.0, 0.22, 260, 0.55, { wave: 'triangle', sweepTo: 720, release: 0.05 });
    tr.write('jump', 0.55);
}

function makeLowFuel() {
    const tr = new Track(0.55, 1);
    for (let k = 0; k < 2; k++) {
        addTone(tr, k * 0.22, 0.14, 880, 0.5, { wave: 'square', attack: 0.01, release: 0.04 });
        addTone(tr, k * 0.22, 0.14, 440, 0.22, { wave: 'sine' });
    }
    tr.write('lowfuel', 0.5);
}

function makeFanfare(name, notes, step, tail = 0.7) {
    const total = notes.length * step + tail + 0.1;
    const tr = new Track(total, 2);
    notes.forEach((m, k) => {
        const f = 440 * Math.pow(2, (m - 69) / 12);
        const t = k * step;
        addTone(tr, t, step + tail, f, 0.34, { wave: 'triangle', pan: -0.25 });
        addTone(tr, t, step + tail, f, 0.3, { wave: 'saw', pan: 0.25, detune: 0.09 });
        addTone(tr, t, step + tail, f * 2, 0.1, { wave: 'sine' });
    });
    tr.write(name, 0.8);
}

function makeUpgrade() {
    const tr = new Track(1.1, 2);
    for (let k = 0; k < 4; k++) {
        addTone(tr, k * 0.04, 0.12, 520 + k * 170, 0.45, { wave: 'triangle', sweepTo: 900 + k * 190, pan: -0.3 + k * 0.2 });
    }
    addTone(tr, 0.24, 0.55, 1046.5, 0.4, { wave: 'triangle', pan: -0.2, release: 0.2 });
    addTone(tr, 0.3, 0.55, 1318.5, 0.32, { wave: 'sine', pan: 0.2, release: 0.2 });
    addTone(tr, 0.38, 0.5, 1568, 0.28, { wave: 'triangle', pan: 0.1, release: 0.2 });
    tr.write('upgrade', 0.75);
}

function makePurchase() {
    const tr = new Track(0.6, 2);
    addTone(tr, 0.0, 0.12, 1800, 0.35, { wave: 'square', release: 0.03, pan: -0.15 });
    addTone(tr, 0.08, 0.11, 2400, 0.25, { wave: 'square', release: 0.03, pan: 0.15 });
    addTone(tr, 0.2, 0.36, 1318.5, 0.4, { wave: 'triangle', release: 0.12 });
    addTone(tr, 0.28, 0.36, 1760, 0.32, { wave: 'triangle', release: 0.12 });
    tr.write('purchase', 0.7);
}

function makeUiBack() {
    const tr = new Track(0.14, 1);
    addTone(tr, 0, 0.12, 520, 0.4, { wave: 'triangle', sweepTo: 330, release: 0.04 });
    tr.write('back', 0.5);
}

// ---------------------------------------------------------------------------
// Music: two original looping tracks (menu + race)
// ---------------------------------------------------------------------------
function midi(n) { return 440 * Math.pow(2, (n - 69) / 12); }

function softPluck(tr, t, freq, amp, pan, dur = 0.5, bright = 0) {
    addTone(tr, t, dur, freq, amp, { wave: 'triangle', attack: 0.008, release: 0.12, pan });
    addTone(tr, t, dur * 0.7, freq * 2, amp * (0.14 + bright * 0.2), { wave: 'sine', attack: 0.006, release: 0.1, pan });
    addTone(tr, t, 0.12, freq * 4, amp * 0.05, { wave: 'sine', attack: 0.003, release: 0.04, pan });
}

function makeMenuMusic() {
    const bpm = 92, beat = 60 / bpm, bars = 12, seconds = bars * 4 * beat;
    const tr = new Track(seconds, 2);
    // Chord progression: Cmaj7 | Am7 | Fmaj7 | G6 (3 bars each)
    const chords = [
        { root: 36, notes: [60, 64, 67, 71] }, // Cmaj7
        { root: 33, notes: [57, 60, 64, 67] }, // Am7
        { root: 29, notes: [53, 57, 60, 64] }, // Fmaj7
        { root: 31, notes: [55, 59, 62, 64] }, // G6
    ];
    const melody = [
        [76, 0, 79, 0, 83, 0, 79, 76], [74, 0, 72, 0, 69, 0, 72, 74], [76, 0, 72, 0, 69, 0, 72, 76],
        [79, 0, 74, 0, 71, 0, 74, 79], [76, 0, 79, 0, 84, 0, 83, 79], [76, 0, 72, 0, 69, 0, 67, 69],
        [72, 0, 76, 0, 72, 0, 69, 72], [71, 0, 74, 0, 79, 0, 76, 74], [72, 0, 76, 0, 79, 0, 83, 81],
        [76, 0, 72, 0, 69, 0, 64, 69], [67, 0, 71, 0, 74, 0, 79, 78], [74, 0, 71, 0, 67, 0, 71, 74],
    ];
    const noise = makeNoise(555);
    for (let bar = 0; bar < bars; bar++) {
        const ch = chords[Math.floor(bar / 3) % 4];
        const barStart = bar * 4 * beat;
        // Warm pad chord
        ch.notes.forEach((n, k) => {
            addTone(tr, barStart, 4 * beat * 1.03, midi(n), 0.05, { wave: 'sine', attack: 0.4, release: 1.0, pan: -0.45 + k * 0.3, vibrato: 0.003, vibratoRate: 4.2 + k * 0.2 });
            addTone(tr, barStart, 4 * beat * 1.02, midi(n - 12), 0.035, { wave: 'triangle', attack: 0.35, release: 0.8, pan: 0.35 - k * 0.2 });
        });
        // Bass: root on 1 and dotted rhythm
        [0, 1.5, 2.5, 3.5].forEach((b, k) => {
            const root = ch.root + (k === 2 ? 7 : 0);
            addTone(tr, barStart + b * beat, beat * 0.95, midi(root), 0.22, { wave: 'triangle', attack: 0.02, release: 0.3 });
            addTone(tr, barStart + b * beat, beat * 0.6, midi(root + 12), 0.06, { wave: 'sine', attack: 0.015, release: 0.15 });
        });
        // Gentle kick / shaker / clap
        for (let b = 0; b < 8; b++) {
            const t = barStart + b * beat * 0.5;
            if (b % 4 === 0) {
                // soft kick
                for (let i = 0; i < 0.16 * SR; i++) {
                    const tt = i / SR;
                    const f = 120 * Math.exp(-tt * 22) + 42;
                    tr.add(t + tt, Math.sin(TAU * f * tt) * Math.exp(-tt * 28) * 0.32);
                }
            }
            if (b % 2 === 1) {
                // shaker
                for (let i = 0; i < 0.055 * SR; i++) {
                    const tt = i / SR;
                    tr.add(t + tt, noise() * Math.exp(-tt * 75) * 0.055, 0.35);
                }
            }
        }
        // Plucked arpeggio on off-beats
        const arp = [0, 2, 1, 3, 2, 1, 3, 2];
        arp.forEach((idx, k) => {
            if (k % 2 === 1 || k === 4) softPluck(tr, barStart + k * beat * 0.5, midi(ch.notes[idx] + 12), 0.105, (k % 2 ? 0.35 : -0.35), 0.42, 0.4);
        });
        // Melody, two notes per beat
        const mel = melody[bar];
        mel.forEach((n, k) => {
            if (!n) return;
            const t = barStart + k * beat * 0.5;
            softPluck(tr, t, midi(n), 0.19, -0.1, beat * 1.1, 0.8);
            softPluck(tr, t, midi(n - 12), 0.08, 0.15, beat * 0.9, 0.1);
            // simple echo
            if (t + beat * 0.75 < seconds) softPluck(tr, t + beat * 0.75, midi(n), 0.055, 0.45, beat * 0.8, 0.2);
        });
    }
    tr.write('music_menu', 0.72);
}

function makeRaceMusic() {
    const bpm = 132, beat = 60 / bpm, bars = 12, seconds = bars * 4 * beat;
    const tr = new Track(seconds, 2);
    const noise = makeNoise(8088);
    const prog = [
        { root: 40, chord: [64, 67, 71] }, // Em
        { root: 36, chord: [60, 64, 67] }, // C
        { root: 43, chord: [62, 67, 71] }, // G
        { root: 38, chord: [62, 66, 69] }, // D
    ];
    const lead = [
        [76, 0, 79, 0, 83, 81, 79, 76], [79, 0, 76, 0, 72, 0, 74, 76], [74, 0, 79, 0, 83, 0, 86, 83],
        [81, 0, 78, 0, 74, 0, 78, 81], [76, 0, 79, 0, 83, 84, 83, 79], [76, 0, 72, 0, 76, 0, 79, 76],
        [74, 0, 79, 0, 83, 0, 86, 88], [86, 0, 83, 0, 81, 0, 78, 74], [88, 86, 83, 79, 83, 86, 83, 79],
        [76, 79, 84, 79, 76, 72, 76, 79], [83, 86, 91, 86, 83, 79, 83, 86], [86, 83, 81, 78, 81, 83, 86, 90],
    ];
    for (let bar = 0; bar < bars; bar++) {
        const p = prog[Math.floor(bar / 3) % 4];
        const t0 = bar * 4 * beat;
        // Four-on-floor kick + offbeat hat + clap
        for (let b = 0; b < 4; b++) {
            const t = t0 + b * beat;
            for (let i = 0; i < 0.22 * SR; i++) {
                const tt = i / SR;
                const f = 48 + 115 * Math.exp(-tt * 45);
                tr.add(t + tt, Math.sin(TAU * f * tt) * Math.exp(-tt * 17) * 0.55);
                if (i < 0.02 * SR) tr.add(t + tt, noise() * Math.exp(-tt * 180) * 0.14);
            }
            // snare on 2 and 4
            if (b % 2 === 1) {
                for (let i = 0; i < 0.2 * SR; i++) {
                    const tt = i / SR;
                    tr.add(t + tt, noise() * Math.exp(-tt * 24) * 0.22, 0.15);
                    tr.add(t + tt, Math.sin(TAU * 190 * tt) * Math.exp(-tt * 30) * 0.16);
                }
            }
            for (let h = 0; h < 2; h++) {
                const th = t + (h + 0.5) * beat * 0.5;
                for (let i = 0; i < 0.06 * SR; i++) {
                    const tt = i / SR;
                    tr.add(th + tt, noise() * Math.exp(-tt * 85) * (h ? 0.075 : 0.045), -0.3);
                }
            }
        }
        // Driving eighth-note bass
        for (let k = 0; k < 8; k++) {
            const t = t0 + k * beat * 0.5;
            const n = p.root + ((k === 3 || k === 7) ? 12 : (k === 5 ? 7 : 0));
            addTone(tr, t, beat * 0.46, midi(n), 0.26, { wave: 'saw', attack: 0.005, release: 0.07 });
            addTone(tr, t, beat * 0.4, midi(n), 0.16, { wave: 'square', attack: 0.005, release: 0.05 });
            addTone(tr, t, beat * 0.46, midi(n - 12), 0.18, { wave: 'sine', attack: 0.005, release: 0.06 });
        }
        // Pulsing chord stabs
        for (let k = 0; k < 8; k++) {
            const t = t0 + k * beat * 0.5 + beat * 0.25;
            const n = p.chord[k % 3] + (k % 4 === 3 ? 12 : 0);
            addTone(tr, t, beat * 0.3, midi(n), 0.075, { wave: 'saw', attack: 0.004, release: 0.09, pan: 0.4 });
            addTone(tr, t, beat * 0.3, midi(n + 12), 0.035, { wave: 'triangle', attack: 0.004, release: 0.07, pan: -0.4 });
        }
        // Lead arpeggio / melody
        const barLead = lead[bar];
        barLead.forEach((n, k) => {
            if (!n) return;
            const t = t0 + k * beat * 0.5;
            const f = midi(n);
            addTone(tr, t, beat * 0.75, f, 0.14, { wave: 'square', attack: 0.006, release: 0.16, pan: -0.15, vibrato: 0.004, vibratoRate: 5.8 });
            addTone(tr, t, beat * 0.7, f * 2, 0.04, { wave: 'sine', attack: 0.004, release: 0.12, pan: 0.25 });
            if (t + beat * 0.5 < seconds) addTone(tr, t + beat * 0.5, beat * 0.35, f, 0.04, { wave: 'triangle', release: 0.09, pan: 0.35 });
        });
    }
    tr.write('music_race', 0.74);
}

// ---------------------------------------------------------------------------
// App icon (PNG encoder written with Node's built-in zlib)
// ---------------------------------------------------------------------------
function crc32(buf) {
    let c, crc = 0xffffffff;
    for (let n = 0; n < buf.length; n++) {
        c = (crc ^ buf[n]) & 0xff;
        for (let k = 0; k < 8; k++) c = (c & 1) ? (0xedb88320 ^ (c >>> 1)) : (c >>> 1);
        crc = (crc >>> 8) ^ c;
    }
    return (crc ^ 0xffffffff) >>> 0;
}
function pngChunk(type, data) {
    const len = Buffer.alloc(4); len.writeUInt32BE(data.length);
    const td = Buffer.concat([Buffer.from(type, 'ascii'), data]);
    const crc = Buffer.alloc(4); crc.writeUInt32BE(crc32(td));
    return Buffer.concat([len, td, crc]);
}
function encodePng(w, h, rgba) {
    const raw = Buffer.alloc((w * 4 + 1) * h);
    for (let y = 0; y < h; y++) {
        raw[y * (w * 4 + 1)] = 0;
        rgba.copy(raw, y * (w * 4 + 1) + 1, y * w * 4, (y + 1) * w * 4);
    }
    const ihdr = Buffer.alloc(13);
    ihdr.writeUInt32BE(w, 0); ihdr.writeUInt32BE(h, 4); ihdr[8] = 8; ihdr[9] = 6;
    return Buffer.concat([
        Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]),
        pngChunk('IHDR', ihdr), pngChunk('IDAT', zlib.deflateSync(raw, { level: 9 })), pngChunk('IEND', Buffer.alloc(0)),
    ]);
}
function makeIcon() {
    const W = 256, H = 256, buf = Buffer.alloc(W * H * 4);
    function blend(x, y, r, g, b, a = 1) {
        if (x < 0 || y < 0 || x >= W || y >= H || a <= 0) return;
        const i = (y * W + x) * 4;
        const da = buf[i + 3] / 255;
        const oa = a + da * (1 - a);
        if (oa <= 0) return;
        buf[i] = Math.round((r * a + buf[i] * da * (1 - a)) / oa);
        buf[i + 1] = Math.round((g * a + buf[i + 1] * da * (1 - a)) / oa);
        buf[i + 2] = Math.round((b * a + buf[i + 2] * da * (1 - a)) / oa);
        buf[i + 3] = Math.round(oa * 255);
    }
    const rr = (v) => { const t = clamp(v, 0, 1); return Math.round(t * 255); };
    function sdCircle(px, py, cx, cy, r) { return Math.hypot(px - cx, py - cy) - r; }
    function sdRoundRect(px, py, cx, cy, hw, hh, r) {
        const qx = Math.abs(px - cx) - hw + r, qy = Math.abs(py - cy) - hh + r;
        return Math.min(Math.max(qx, qy), 0) + Math.hypot(Math.max(qx, 0), Math.max(qy, 0)) - r;
    }
    function fillSD(sd, col) { for (let k = 0; k < 1; k++) { const a = clamp(0.5 - sd); if (a > 0) blend(k === 0 ? 0 : 0, 0, 0, 0, 0, 0); } }
    for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
        // Sky gradient
        const t = y / H;
        let r = lerp(38, 255, smooth(t * 1.15)), g = lerp(156, 183, t), b = lerp(238, 104, t * t);
        // rounded mask handled by writing rgb and alpha at the end
        let cr = r, cg = g, cb = b;
        const put = (sd, R, G, B) => { const a = clamp(0.5 - sd); if (a > 0) { cr = lerp(cr, R, a); cg = lerp(cg, G, a); cb = lerp(cb, B, a); } };
        // Sun
        put(sdCircle(x, y, 190, 72, 38), 255, 228, 120);
        put(sdCircle(x, y, 190, 72, 29), 255, 244, 178);
        // Clouds
        put(Math.min(sdCircle(x, y, 58, 74, 22), sdCircle(x, y, 82, 64, 27), sdCircle(x, y, 110, 78, 20)), 255, 255, 255);
        // Far hills
        const hy1 = 166 + Math.sin(x * 0.028) * 24 + Math.sin(x * 0.061 + 1) * 10;
        if (y > hy1) { cr = lerp(cr, 86, 1); cg = lerp(cg, 173, 1); cb = lerp(cb, 116, 1); }
        const hy2 = 196 + Math.sin(x * 0.023 + 2.2) * 18;
        if (y > hy2) { cr = 52; cg = 138; cb = 72; }
        // Ground
        if (y > 216 + Math.sin(x * 0.03) * 4) { cr = 70; cg = 45; cb = 35; }
        if (y > 213 + Math.sin(x * 0.03) * 4 && y <= 223 + Math.sin(x * 0.03) * 4) { cr = 79; cg = 178; cb = 84; }
        // Jeep body
        put(sdRoundRect(x, y, 120, 174, 70, 24, 14), 245, 186, 45);
        put(sdRoundRect(x, y, 134, 151, 37, 21, 10), 250, 200, 66);
        put(sdRoundRect(x, y, 137, 153, 25, 11, 6), 124, 218, 246);
        put(sdRoundRect(x, y, 148, 142, 29, 5, 3), 62, 45, 42);
        // Bumpers and lights
        put(sdRoundRect(x, y, 53, 186, 10, 8, 4), 69, 78, 94);
        put(sdCircle(x, y, 184, 176, 8), 255, 246, 180);
        // Wheels
        for (const wx of [78, 170]) {
            put(sdCircle(x, y, wx, 202, 27), 38, 34, 42);
            put(sdCircle(x, y, wx, 202, 20), 60, 57, 66);
            put(sdCircle(x, y, wx, 202, 10), 225, 228, 236);
        }
        // rounded-square alpha mask
        const edge = sdRoundRect(x + 0.5, y + 0.5, 128, 128, 120, 120, 44);
        const a = clamp(0.5 - edge);
        const i = (y * W + x) * 4;
        buf[i] = Math.round(cr); buf[i + 1] = Math.round(cg); buf[i + 2] = Math.round(cb); buf[i + 3] = Math.round(a * 255);
    }
    const png = encodePng(W, H, buf);
    fs.writeFileSync(path.join(IMAGE_DIR, 'icon.png'), png);
    console.log('  wrote assets/images/icon.png', (png.length / 1024).toFixed(1) + ' KB');
}

console.log('Synthesizing original Hill Climb Adventure audio...');
makeEngineLoop();
makeCoin(); makeFuel(); makeCrash(); makeClick(); makeFlip(); makeLand(); makeJump();
makeLowFuel(); makeUiBack(); makeUpgrade(); makePurchase();
makeFanfare('win', [72, 76, 79, 84, 88], 0.13, 0.65);
makeFanfare('unlock', [67, 71, 74, 79], 0.11, 0.55);
makeMenuMusic();
makeRaceMusic();
makeIcon();
console.log('Done.');
