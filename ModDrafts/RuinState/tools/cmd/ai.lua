KEEP = T T = { area = 8514, owner = 27 } OTHER = 26
T.links, T.n, T.bare, T.oids = LINKS(T.area, T.owner) T.count = 0 for _ in pairs(T.oids) do T.count = T.count + 1 end
NEW = OTHER LOG('takeover by', NEW, TP.takeover(T.area, NEW)) W(20)
