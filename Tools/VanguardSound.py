"""Mortar descent and tidal reflection, two synthetic stereo transients."""
import numpy as np
from ConvoySound import make

def dive(t,s,noise,chirp):
    whine=chirp(1100+13*s,116,.288)*.18+noise(17,.68)*.18
    return whine*np.minimum(1,t*13)*np.exp(-1.74*t)+noise(55,.42)*.35*np.exp(-6*t)

def ward(t,s,noise,chirp):
    impact=(.51*noise(3,.64)+.7*chirp(180,74,.04))*np.exp(-16*t)
    return impact+np.exp(-3.3*t)*(.18*chirp(487,1801+s*7,.12)+.11*noise(9,.64)+.11*chirp(363,610+s*5,.05))

if __name__=='__main__':
    make('siegeDive',1.24,dive)
    make('siegeWard',1.36,ward)
