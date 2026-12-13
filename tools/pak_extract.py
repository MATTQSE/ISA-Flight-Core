# Extracts the scripts and the input config of the game from its .pak files, to look up APIs.
# usage: python -I tools/pak_extract.py "<game>/addons" <empty output folder outside the mod>
import struct,sys,zlib,os,glob
def entries(path):
    f=open(path,'rb'); f.read(12)
    while True:
        h=f.read(8)
        if len(h)<8: return
        n=struct.unpack('>I',h[4:])[0]
        if h[:4]==b'FILE': break
        f.seek(n,1)
    d=f.read(n); p=0
    def node(prefix):
        nonlocal p
        t=d[p]; l=d[p+1]; name=d[p+2:p+2+l].decode('utf8','replace'); p+=2+l
        full=prefix+name
        if t==0:
            c=struct.unpack_from('<I',d,p)[0]; p+=4
            for _ in range(c):
                yield from node(full+'/' if full else '')
        else:
            off,cs,sz=struct.unpack_from('<III',d,p); comp=d[p+18]; p+=24
            yield full,off,cs,sz,comp
    yield from node('')
root=sys.argv[1]; out=sys.argv[2]
count=0
for pak in glob.glob(root+'/*/*.pak'):
    f=open(pak,'rb')
    for name,off,cs,sz,comp in entries(pak):
        if name.endswith('.c') or name.endswith('chimeraInputCommon.conf'):
            f.seek(off); b=f.read(cs)
            if comp:
                try: b=zlib.decompress(b)
                except Exception as e:
                    print("bad",name,off,cs,sz,comp,b[:8]); continue
            q=os.path.normpath(os.path.join(out,name))
            if not q.startswith(os.path.normpath(out)): continue
            os.makedirs(os.path.dirname(q),exist_ok=True); open(q,'wb').write(b); count+=1
print(count)
