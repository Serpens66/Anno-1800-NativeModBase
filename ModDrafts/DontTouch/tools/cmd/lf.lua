for _, o in ipairs(T.list) do if o.GUID == 1010265 then LOOK = o.OID end end LOG(LOOK, pcall(function() ts.MetaObjects.CheatLookAtObject(LOOK) end))
