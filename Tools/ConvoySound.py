"""Generate the escort battle's two original effects using seeded noise and resonators."""
from pathlib import Path
import wave
import numpy as np

RATE = 32000
DEST = Path(__file__).resolve().parents[1] / "Content" / "Sound"


def make(name, seconds, oscillator):
    t = np.arange(int(RATE * seconds)) / RATE
    rng = np.random.default_rng(319247)
    white = rng.normal(size=len(t))

    def noise(width, weight):
        samples = white * (1 - weight) + weight * rng.normal(size=len(t))
        return np.convolve(samples, np.ones(width) / np.sqrt(width), mode="same")

    def chirp(initial, end, decay):
        return np.sin(2 * np.pi * (end * t + (initial - end) * decay * (1 - np.exp(-t / decay))))

    channels = []
    for side in (-1, 1):
        raw = oscillator(t, side, noise, chirp)
        for seconds_late, amount in ((.074 + side * .003, .15), (.151 - side * .012, .11), (.235, .07)):
            offset = round(RATE * seconds_late)
            raw[offset:] += amount * raw[:-offset].copy()
        channels.append(np.tanh(raw) * np.clip((seconds - t) / .11, 0, 1) * np.clip(t * 900, 0, 1))
    pcm = np.stack(channels, axis=1)
    pcm *= 26500 / np.max(np.abs(pcm))
    with wave.open(str(DEST / f"{name}.wav"), "wb") as out:
        out.setparams((2, 2, RATE, 0, "NONE", "not compressed"))
        out.writeframes(pcm.astype("<i2").tobytes())


def cannon(t, side, noise, chirp):
    snap = (.51 * noise(2, .21) + .56 * noise(8, .2)) * np.exp(-t * 55)
    body = (1.45 * chirp(198, 52, .038) + .63 * chirp(263, 85, .048)) * np.exp(-t * 12)
    wash = (.41 * noise(64, .37) + .18 * noise(115, .44)) * np.exp(-t * 5)
    return snap + body + wash


def ward(t, side, noise, chirp):
    lift = (1 - np.exp(-t * 20)) * np.exp(-t * 4.2)
    spray = (noise(10, .58) - noise(23, .41) * .63) * .27
    gleam = sum(chirp(f, f * 2.67 + side * 2.5, .12) for f in (285, 450, 708, 1030))
    return (spray + .26 * gleam) * lift + .48 * chirp(107, 333, .073) * np.exp(-t * 8)


if __name__ == "__main__":
    make("convoyGun", .96, cannon)
    make("convoyWard", 1.28, ward)
