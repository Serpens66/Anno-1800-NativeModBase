-- long run: does the AI use, double or lose the buildings?
B = C
local a = AREA(C.area) local g, n = BYGUID(C.area, C.new)
LOG("watch", "owner", a and a.Owner, "world", n, "ai", AI(C.new, C.area), g)