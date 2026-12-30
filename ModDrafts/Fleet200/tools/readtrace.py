from pathlib import Path
import ctypes as C,sys,struct,pefile,hashlib
out=Path(__file__).resolve().parents[1]/'out'
exe=out/'stage/scripts/NativeModBase.asi'
pe=pefile.PE(str(exe))
rva,=[s.address for s in pe.DIRECTORY_ENTRY_EXPORT.symbols if s.name==b'FleetTrace']
k=C.WinDLL('kernel32')
k.OpenProcess.restype=C.c_void_p
h=C.c_void_p(k.OpenProcess(16,0,int(sys.argv[1])))
assert h
def read(n):
 buf=C.create_string_buffer(n)
 assert k.ReadProcessMemory(h,C.c_void_p(int(sys.argv[2])+rva),buf,n,None)
 return buf.raw
n,=struct.unpack('<I',read(4))
assert n<=262144
blob=read(8+40*n)
assert blob==read(len(blob))
hz=C.c_int64()
assert k.QueryPerformanceFrequency(C.byref(hz))
print(n,hz.value,hashlib.sha256(exe.read_bytes()).hexdigest())
(out/(sys.argv[3]+'.trace')).write_bytes(struct.pack('<Q',hz.value)+blob)
