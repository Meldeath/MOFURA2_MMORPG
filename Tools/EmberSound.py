"""Mechanical field boss. Two one-shot stereo effects with original noise envelopes."""
import numpy as np
from ConvoySound import make

def windup(t, side, noise, chirp):
    swell=(1-np.exp(-t*17))*np.exp(-t*1.96)
    turbine=chirp(59,352+side*6,.52)*.36+chirp(153,771+side*8,.4)*.077
    clack=np.maximum(0,np.cos(2*np.pi*(3*t+11*t*t)))**12
    ratchet=clack*(.37*noise(3,.36)+.12*chirp(1890,900,.25))
    return (turbine+ratchet+.18*noise(38,.71))*swell

def fracture(t, side, noise, chirp):
    ring=sum(chirp(f*1.21,f+side*3.7,.018)*.119 for f in [596,977,1631,2519,3328])
    snap=.79*noise(2,.64)*np.exp(-35*t)+.81*chirp(189,46,.067)*np.exp(-7.1*t)
    grit=noise(19,.86)*(.39+.27*np.sin(t*139))*np.exp(-5*t)
    return snap+grit+ring*np.exp(-3.14*t)

if __name__=="__main__":
    make('emberWind',1.44,windup)
    make('emberCrack',1.64,fracture)
