#!/usr/bin/env python3
# Render the Nova Craft logo (gradient rounded square + white cube) into a
# multi-size Windows .ico using only the Python standard library.
import struct, zlib, math, os

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "logo.ico")

# gradient stops (RGB)
C0 = (91, 140, 255)    # #5b8cff
CM = (123, 91, 255)    # #7b5bff
C1 = (255, 110, 199)   # #ff6ec7

MARGIN = 0.0625        # rounded-rect inset
RADIUS = 0.215         # corner radius (normalized)
LINE_T = 0.024         # cube stroke half-thickness (normalized)

# cube polylines in normalized [0,1] coords (matching logo.svg)
DIAMOND = [(0.5,0.293),(0.703,0.406),(0.5,0.723),(0.297,0.406)]
TOPSEG  = [(0.297,0.406),(0.5,0.520),(0.703,0.406)]
VSEG    = [(0.5,0.520),(0.5,0.723)]
SEGMENTS = []
for poly in (DIAMOND+[DIAMOND[0]], TOPSEG, VSEG):
    for i in range(len(poly)-1):
        SEGMENTS.append((poly[i], poly[i+1]))

def dist_seg(px, py, a, b):
    ax,ay=a; bx,by=b
    dx,dy=bx-ax,by-ay
    L2=dx*dx+dy*dy
    if L2==0:
        return math.hypot(px-ax,py-ay)
    t=((px-ax)*dx+(py-ay)*dy)/L2
    t=max(0,min(1,t))
    return math.hypot(px-(ax+t*dx), py-(ay+t*dy))

def grad(u,v):
    t=max(0,min(1,(u+v)/2))
    if t<0.5:
        k=t/0.5
        return tuple(int(round(C0[i]+(CM[i]-C0[i])*k)) for i in range(3))
    k=(t-0.5)/0.5
    return tuple(int(round(CM[i]+(C1[i]-CM[i])*k)) for i in range(3))

def inside_rr(u,v):
    if u<MARGIN or u>1-MARGIN or v<MARGIN or v>1-MARGIN:
        return False
    # corner rounding
    cx = min(u, 1-u); cy = min(v, 1-v)
    if cx < RADIUS and cy < RADIUS:
        d = math.hypot(cx-RADIUS, cy-RADIUS)
        if d > RADIUS:
            return False
    return True

def render(N):
    SS=4; M=N*SS
    buf=[0]*(N*N*4)
    for Y in range(M):
        v=(Y+0.5)/M
        for X in range(M):
            u=(X+0.5)/M
            if not inside_rr(u,v):
                continue
            r,g,b=grad(u,v)
            on_line=False
            for sa,sb in SEGMENTS:
                if dist_seg(u,v,sa,sb)<=LINE_T:
                    on_line=True; break
            if on_line:
                r,g,b=255,255,255
            # map supersample -> output pixel
            ox=X//SS; oy=Y//SS
            idx=(oy*N+ox)*4
            # accumulate (average later)
            buf[idx]+=r; buf[idx+1]+=g; buf[idx+2]+=b; buf[idx+3]+=1
    # average
    out=bytearray(N*N*4)
    for i in range(N*N):
        n=buf[i*4+3]
        if n==0: continue
        out[i*4]  = buf[i*4]//n
        out[i*4+1]= buf[i*4+1]//n
        out[i*4+2]= buf[i*4+2]//n
        out[i*4+3]= 255
    return out

def png_bytes(rgba, N):
    raw=bytearray()
    for y in range(N):
        raw.append(0)  # filter type 0
        for x in range(N):
            i=(y*N+x)*4
            raw += bytes((rgba[i],rgba[i+1],rgba[i+2],rgba[i+3]))
    comp=zlib.compress(bytes(raw),9)
    def chunk(typ,data):
        c=struct.pack(">I",len(data))+typ+data
        return c+struct.pack(">I",zlib.crc32(typ+data)&0xffffffff)
    sig=b"\x89PNG\r\n\x1a\n"
    ihdr=struct.pack(">IIBBBBB",N,N,8,6,0,0,0)
    return sig+chunk(b"IHDR",ihdr)+chunk(b"IDAT",comp)+chunk(b"IEND",b"")

def ico_bytes(images):
    # images: list of (N, png_bytes)
    hdr=struct.pack("<HHH",0,1,len(images))
    offset=6+16*len(images)
    entries=bytearray(); data=bytearray()
    for N,png in images:
        entries += struct.pack("<BBBBHHII",
            N if N<256 else 0, N if N<256 else 0, 0,0,1,32, len(png), offset+len(data))
        data += png
    return bytes(hdr)+bytes(entries)+bytes(data)

imgs=[]
for N in (256,128,64,48,32,16):
    imgs.append((N, png_bytes(render(N), N)))
with open(OUT,"wb") as f:
    f.write(ico_bytes(imgs))
print("wrote", OUT, os.path.getsize(OUT), "bytes")
