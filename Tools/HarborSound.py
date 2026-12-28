"""Bow spray and gate-chime effects. The shared exporter uses seeded stereo noise."""
from ConvoySound import make
import numpy as np


def spray(t, side, noise, chirp):
    crest = (noise(7, .57) - .44 * noise(26, .45)) * .23
    swell = noise(98, .33) * .35 + chirp(58, 137, .18) * .16
    return (swell + crest) * np.minimum(1, 8*t) * np.exp(-3.1*t)


def gate(t, side, noise, chirp):
    attack = .31 * chirp(180, 690, .048) + .14 * noise(4, .36)
    shine = sum(chirp(v*1.043, v+side*2.4, .012) / (1+.42*k)
                for k, v in enumerate((724, 1155, 1907, 2540)))
    return attack * np.exp(-16*t) + shine*.25*np.exp(-5.8*t)


if __name__ == "__main__":
    make("harborGate", .93, gate)
    make("harborFoam", 1.14, spray)
