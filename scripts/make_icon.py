"""Build the two original community battery icons from geometric primitives.
Uses the Python 3 standard library only. Prebuilt icons are in res/.
SPDX-License-Identifier: GPL-3.0-or-later
"""
from pathlib import Path
from struct import pack
import zlib

def chunk(tag, b):
    return pack('>I',len(b))+tag+b+pack('>I',zlib.crc32(tag+b))

def rect(x,y,l,t,r,b,corner):
    dx=max(l+corner-x,0,x-r+corner)
    dy=max(t+corner-y,0,y-b+corner)
    return dx**2+dy**2 <= corner**2

def color(x,y,light):
    navy,white=(15,35,57),(247,253,255)
    border=navy if light else white
    if not rect(x,y,1,1,31,31,8):return None
    if not rect(x,y,2,2,30,30,7):return border
    if rect(x,y,24,13.2,27.7,18.8,1.3):return white
    if rect(x,y,5.3,9,24.3,23,3.8):
        if not rect(x,y,7.6,11.3,22,20.7,1.65):return white
        if rect(x,y,9.2,12.85,17.4,19.15,1.05):return (76,239,197)
    return (16,int(40+y*.68),int(69+y*.94))

def png(size,light):
    scan=bytearray()
    ss=4 if size<=64 else 2
    step=32/(ss*size)
    for y in range(size):
        scan.append(0)
        for x in range(size):
            c=[color((ss*x+i+.5)*step,(ss*y+j+.5)*step,light)
               for i in range(ss) for j in range(ss)]
            c=[p for p in c if p is not None]
            scan.extend([round(sum(p[k] for p in c)/len(c)) if c else 0 for k in range(3)])
            scan.append(round(255*len(c)/ss**2))
    h=pack('>IIBBBBB',size,size,8,6,0,0,0)
    return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',h)+chunk(b'IDAT',zlib.compress(scan,9))+chunk(b'IEND',b'')

def icon(light):
    sizes=[16,20,24,32,40,48,64,128,256]
    header=pack('<HHH',0,1,len(sizes))
    payload=bytearray()
    for n in sizes:
        image=png(n,light)
        header+=pack('<BBBBHHII',n%256,n%256,0,0,1,32,len(image),6+16*len(sizes)+len(payload))
        payload.extend(image)
    return header+payload

if __name__=='__main__':
    dest=Path(__file__).resolve().parents[1]/'res'
    for light,k in enumerate(['app.ico','app_light.ico']):
        (dest/k).write_bytes(icon(bool(light)))
