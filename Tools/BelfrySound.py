"""Seeded stereo effects for an ice storm and a deflected lance."""
from ConvoySound import make
import numpy as np

def gale(t, side, noise, chirp):
    rush=noise(47,.42)*.46+noise(14,.64)*.13
    pressure=chirp(135+side*2,49,.47)*.19+chirp(613,281+side*6,.62)*.056
    return (rush+pressure)*np.minimum(1,t*8)*np.exp(-1.85*t)

def parry(t, side, noise, chirp):
    hit=(noise(2,.43)*.51+chirp(444,62,.062)*.5)*np.exp(-18*t)
    edge=sum(chirp(v*1.03,v+side*4,.017)*.084 for v in (875,1811,2887,4609))
    return hit+edge*np.exp(-4.8*t)+.11*chirp(255,111,.1)*np.exp(-5*t)

if __name__=="__main__":
    make("frostGale",1.85,gale)
    make("frostParry",1.25,parry)
