#!/usr/bin/env python3
# Pack raw RGB565 frames -> RLE (.rle): records of [count u16le][value u16le].
import sys, glob, os, struct
indir, outdir = sys.argv[1], sys.argv[2]
os.makedirs(outdir, exist_ok=True)
total_in=total_out=0
files=sorted(glob.glob(os.path.join(indir,"frame*.raw")))
for fn in files:
    d=open(fn,"rb").read(); total_in+=len(d)
    import array; a=array.array('H'); a.frombytes(d)
    out=bytearray(); i=0; N=len(a)
    while i<N:
        v=a[i]; j=i+1
        while j<N and a[j]==v and (j-i)<65535: j+=1
        out+=struct.pack("<HH", j-i, v); i=j
    base=os.path.basename(fn).replace(".raw",".rle")
    open(os.path.join(outdir,base),"wb").write(out); total_out+=len(out)
print("packed %d frames: %d -> %d bytes (%.1f%%)"%(len(files),total_in,total_out,100*total_out/total_in))
