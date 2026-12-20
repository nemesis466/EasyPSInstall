#!/usr/bin/env python3
"""Generate a 512x512 PS4 icon0.png using only Python's standard library."""
import math
import os
import struct
import sys
import zlib

SIZE = 512
OUT = sys.argv[1] if len(sys.argv) > 1 else "sce_sys/icon0.png"
FONT = {
    'E':("11111","10000","11110","10000","10000","10000","11111"),
    'A':("01110","10001","10001","11111","10001","10001","10001"),
    'S':("01111","10000","10000","01110","00001","00001","11110"),
    'Y':("10001","10001","01010","00100","00100","00100","00100"),
    'P':("11110","10001","10001","11110","10000","10000","10000"),
}
pixels = bytearray(SIZE * SIZE * 4)

def put(x, y, color):
    if 0 <= x < SIZE and 0 <= y < SIZE:
        i = (y * SIZE + x) * 4
        pixels[i:i+4] = bytes((*color, 255))

def blend_put(x, y, color, alpha=1.0):
    if 0 <= x < SIZE and 0 <= y < SIZE:
        i = (y * SIZE + x) * 4
        for k in range(3):
            pixels[i+k] = int(pixels[i+k] * (1-alpha) + color[k] * alpha)

def inside_round_rect(x, y, x0, y0, x1, y1, r):
    cx = min(max(x, x0+r), x1-r)
    cy = min(max(y, y0+r), y1-r)
    return (x-cx)**2 + (y-cy)**2 <= r*r

for y in range(SIZE):
    for x in range(SIZE):
        d = math.sqrt((x-255)**2 + (y-230)**2)
        glow = max(0.0, 1.0-d/420.0)
        wave = max(0.0, math.sin((x+y*0.42)/35.0)) * 0.10
        put(x, y, (int(4+7*glow+3*wave), int(10+25*glow+14*wave), int(27+75*glow+45*wave)))

for y in range(12, 500):
    for x in range(12, 500):
        outer = inside_round_rect(x,y,12,12,499,499,68)
        inner = inside_round_rect(x,y,19,19,492,492,62)
        if outer and not inner:
            blend_put(x,y,(20,145,255),0.95)
        if inside_round_rect(x,y,31,31,481,481,52) and not inside_round_rect(x,y,34,34,478,478,49):
            blend_put(x,y,(0,95,255),0.55)

for y in range(105, 390):
    for x in range(90, 425):
        d = math.sqrt((x-252)**2 + (y-235)**2)
        if d < 145:
            blend_put(x,y,(0,112,255),max(0,0.12*(1-d/145)))

def polygon(points, color):
    miny=max(0,min(p[1] for p in points))
    maxy=min(SIZE-1,max(p[1] for p in points))
    for y in range(miny,maxy+1):
        xs=[]
        for i,(x1,y1) in enumerate(points):
            x2,y2=points[(i+1)%len(points)]
            if y1==y2:
                continue
            if min(y1,y2) <= y < max(y1,y2):
                xs.append(x1+(y-y1)*(x2-x1)/(y2-y1))
        xs.sort()
        for j in range(0,len(xs)-1,2):
            for x in range(max(0,int(xs[j])),min(SIZE,int(xs[j+1])+1)):
                put(x,y,color)

def line(x0,y0,x1,y1,color,width=2):
    steps=max(abs(x1-x0),abs(y1-y0),1)
    for n in range(steps+1):
        x=round(x0+(x1-x0)*n/steps)
        y=round(y0+(y1-y0)*n/steps)
        for oy in range(-width//2,width//2+1):
            for ox in range(-width//2,width//2+1):
                put(x+ox,y+oy,color)

# Package illustration.
polygon([(151,169),(252,118),(362,170),(258,224)],(224,241,255))
polygon([(151,169),(258,224),(258,351),(151,296)],(104,165,235))
polygon([(258,224),(362,170),(362,296),(258,351)],(34,91,177))
polygon([(221,134),(259,115),(296,133),(258,153)],(0,119,255))
polygon([(221,134),(258,153),(258,224),(221,205)],(0,83,205))
line(151,169,258,224,(244,250,255),3)
line(258,224,362,170,(150,210,255),3)
line(258,224,258,351,(196,225,255),3)

# Download arrow and tray.
polygon([(385,245),(420,245),(420,302),(450,302),(402,355),(355,302),(385,302)],(0,204,255))
polygon([(393,253),(412,253),(412,310),(432,310),(402,344),(373,310),(393,310)],(12,111,255))
line(354,371,450,371,(70,205,255),8)
line(354,371,354,355,(70,205,255),8)
line(450,371,450,355,(70,205,255),8)

# EASYPS wordmark.
word="EASYPS"
scale=5
spacing=7
width=len(word)*(5*scale)+(len(word)-1)*spacing
start=(SIZE-width)//2
top=404
for n,ch in enumerate(word):
    for gy,row in enumerate(FONT[ch]):
        for gx,v in enumerate(row):
            if v=='1':
                for yy in range(scale):
                    for xx in range(scale):
                        put(start+n*(5*scale+spacing)+gx*scale+xx, top+gy*scale+yy,
                            (0,174,255) if ch=='P' else (235,246,255))

def chunk(kind, data):
    return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data)&0xffffffff)

raw=b''.join(b'\x00'+bytes(pixels[y*SIZE*4:(y+1)*SIZE*4]) for y in range(SIZE))
png=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',SIZE,SIZE,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b'')
# Critical: create the sce_sys directory before opening icon0.png.
os.makedirs(os.path.dirname(OUT) or '.', exist_ok=True)
with open(OUT,'wb') as f:
    f.write(png)
print(f'Generated {OUT} ({SIZE}x{SIZE}, {len(png)} bytes)')
