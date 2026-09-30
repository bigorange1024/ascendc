#!/usr/bin/env python3
"""C-DSA65-SAMPLE-KEYGEN：ML-DSA-65 ExpandS η=4 · (6,5)。"""
from __future__ import annotations
import hashlib, struct, sys
N,ETA,K,L,CRHBYTES=256,4,6,5,64
SHAKE256_RATE=136
POLY_UNIFORM_ETA_NBLOCKS=2

def rej_eta4(buf: bytes) -> list[int]:
    out=[]; pos=0
    while pos < len(buf):
        t0=buf[pos]&0x0F; t1=buf[pos]>>4; pos+=1
        if t0<9: out.append(4-t0)
        if t1<9: out.append(4-t1)
    return out

def shake256_prefix(seed, nonce, nbytes):
    h=hashlib.shake_256(); h.update(seed); h.update(struct.pack('<H',nonce)); return h.digest(nbytes)

def poly_uniform_eta4(seed, nonce):
    coeffs=[]; offset=0
    need=POLY_UNIFORM_ETA_NBLOCKS*SHAKE256_RATE
    stream=shake256_prefix(seed,nonce,need); offset=need
    coeffs.extend(rej_eta4(stream))
    while len(coeffs)<N:
        stream=shake256_prefix(seed,nonce,offset+SHAKE256_RATE)
        coeffs.extend(rej_eta4(stream[offset:offset+SHAKE256_RATE])); offset+=SHAKE256_RATE
    return coeffs[:N]

def expand_s1(r): return [poly_uniform_eta4(r,i) for i in range(L)]
def expand_s2(r): return [poly_uniform_eta4(r,L+i) for i in range(K)]

def check_bounds(polys):
    for p in polys:
        assert len(p)==N
        for c in p:
            if c<-ETA or c>ETA: raise AssertionError(c)

def main():
    rhoprime=bytes((i*17+3)&0xFF for i in range(CRHBYTES))
    s1,s2=expand_s1(rhoprime),expand_s2(rhoprime)
    check_bounds(s1); check_bounds(s2)
    assert len(s1)==L and len(s2)==K and L+K==11
    for t in range(5):
        seed=bytes((t*31+j)&0xFF for j in range(CRHBYTES))
        check_bounds(expand_s1(seed)); check_bounds(expand_s2(seed))
    print(f"golden_sample_keygen_65: PASS (η=4 (6,5); s1[0][:8]={','.join(map(str,s1[0][:8]))})")
    return 0
if __name__=='__main__': sys.exit(main())
