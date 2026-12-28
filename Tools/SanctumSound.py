"""Original synthesized combat warnings and impact in stereo."""
from ConvoySound import make
import numpy as np

def call(t,side,noise,chirp):
    return (.34*chirp(66,43,.66)+.23*chirp(206+side*4,86,.51)+.22*noise(54,.6))*np.minimum(1,t*18)*np.exp(-2.4*t)

def shatter(t,side,noise,chirp):
    front=.48*noise(2,.7)+.41*chirp(283,64,.057)
    glass=sum(chirp(freq*1.04,freq+side*7,.028)*.095 for freq in (744,1572,2737,4410))
    return front*np.exp(-19*t)+glass*np.exp(-4.8*t)+noise(17,.44)*np.exp(-6*t)*.21

if __name__=="__main__":
    make("riftCall",1.52,call)
    make("riftBreak",1.09,shatter)
