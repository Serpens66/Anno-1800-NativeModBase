import ctypes as C,struct,sys,pathlib
k=C.WinDLL('kernel32')
k.OpenProcess.restype=C.c_void_p
h=C.c_void_p(k.OpenProcess(16,0,int(sys.argv[1])))
base=int(sys.argv[2])
def read(addr,n):
 b=C.create_string_buffer(n)
 assert k.ReadProcessMemory(h,C.c_void_p(addr),b,n,None)
 return b.raw
r,=struct.unpack('<i',read(base+0x62d1b64,4))
a,b,_,d,e=struct.unpack('<5Q',read(base+0x62bc3a8,40))
print(r,b-a,e-d)
assert 0<r<512 and 0<b-a<1000000 and 0<e-d<10000 and (b-a)%20==0 and (e-d)%8==0
rec=read(a,b-a);idx=read(d,e-d)
print(struct.unpack('<10i',rec[:40]),struct.unpack('<8Q',idx[:64]))
assert rec==read(a,b-a) and idx==read(d,e-d)
(pathlib.Path(__file__).resolve().parents[1]/'out/los.bin').write_bytes(struct.pack('<III',r,len(rec),len(idx))+rec+idx)
