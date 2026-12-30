for _, p in ipairs{ 25, 26 } do LOG("war", p, pcall(ts.Participants.SetDeclareWar, ME, p)) end W(5)
LOG("select", pcall(ts.MetaObjects.CheatLookAtObject, SHIP.OID))
