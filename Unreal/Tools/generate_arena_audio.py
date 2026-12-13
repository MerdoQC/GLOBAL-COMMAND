"""Generate original synthetic game audio, using only Python standard library."""
import math
import random
import wave
import struct
import argparse
from pathlib import Path

p=argparse.ArgumentParser()
p.add_argument("--output",default="GeneratedAudio")
out=Path(p.parse_args().output)
out.mkdir(parents=True,exist_ok=True)
RATE=22050

def write(name,duration,fn):
    n=round(duration*RATE)
    data=bytearray()
    for i in range(n):
        v=max(-1,min(1,fn(i/RATE,i,n)))
        data.extend(struct.pack("<h",round(v*32767)))
    with wave.open(str(out/(name+".wav")),"wb") as f:
        f.setnchannels(1);f.setsampwidth(2);f.setframerate(RATE);f.writeframes(data)

def loop(name,freq,seed):
    rng=random.Random(seed)
    phases=[rng.uniform(0,2*math.pi) for _ in range(16)]
    def sample(t,i,n):
        noise=sum(math.sin(2*math.pi*(j+1)*13*t+phases[j])/(j+1) for j in range(16))
        return .15*math.sin(2*math.pi*freq*t)+.07*math.sin(4*math.pi*freq*t)+.025*noise
    write(name,4,sample)

loop("FlightLoop",97,11)
loop("SeaLoop",43,22)
loop("GroundLoop",61,33)

def chime(name,notes):
    def sample(t,i,n):
        index=min(len(notes)-1,int(t/.16))
        local=t-index*.16
        envelope=min(1,local/.015)*max(0,1-local/.16)**2
        return .3*envelope*math.sin(2*math.pi*notes[index]*local)
    write(name,len(notes)*.16,sample)
chime("Checkpoint",[660,880])
chime("Success",[523,659,784,1047])
chime("Failure",[392,330,262])
rng=random.Random(99)
write("Impact",.28,lambda t,i,n:.3*(1-t/.28)**3*(.7*math.sin(2*math.pi*70*t)+.3*rng.uniform(-1,1)))
print("Generated seven original synthetic audio files:",out)
