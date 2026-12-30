from compare_pair import *
blob=bytearray(header.size+limit*row.size)
header.pack_into(blob,0,b'LOS2',1,2,42)
row.pack_into(blob,16,1,11,1,10,1,0)
row.pack_into(blob,48,2,11,1,10,4,1)
a=decode(blob)
assert compare(a,a) is None
assert compare(a,a[:1]).startswith('common prefix')
for i in range(5):
 other=list(a)
 changed=list(a[1]);changed[i]+=1;other[1]=tuple(changed)
 assert compare(a,other).startswith('first mismatch at 1')
for index,value in [(48,0),(20,12),(8,limit+1),(8,0)]:
 new=bytearray(blob)
 struct.pack_into('<I',new,index,value)
 try:decode(new)
 except ValueError:pass
 else:raise AssertionError(index)
print("paired comparison fixture passed")
