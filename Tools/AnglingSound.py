"""Cast splash and winding a brass reel. Reuse the seeded stereo exporter."""
from ConvoySound import make
import numpy as np


def splash(t, side, noise, chirp):
    scatter = .27 * (noise(8, .5) - noise(19, .65) * .48)
    drop = chirp(680, 122, .024) * np.exp(-31*t)
    wash = .34 * noise(67, .29) * np.exp(-8*t)
    bubbles = np.zeros_like(t)
    for k in range(12):
        d = t - .041 - .027*k - side*.004
        bubbles += np.where(d>=0, np.exp(-54*d) * np.sin(6.28*d*(430 + 127*(k*7 % 9) + 7700*d)), 0)
    return .38 * drop + wash + (scatter+.23*bubbles) * np.exp(-5.2*t)


def winding(t, side, noise, chirp):
    tick = np.mod(t, .064)
    clack = (noise(4, .16)*.17 + np.sin(tick*8750)*.31 + np.sin(tick*16720)*.16)
    return (clack*np.exp(-tick*192) + .034*noise(23, .46)) * np.exp(-3.5*t)


if __name__ == "__main__":
    make("lakeSplash", .84, splash)
    make("lakeReel", .31, winding)
