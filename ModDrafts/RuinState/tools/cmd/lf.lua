for _, o in ipairs(X.objects.list{ SessionGUID = 'all', AreaID = T.area, GUID = 1010265 }) do LOOK = o.OID end LOG(LOOK, pcall(function() ts.MetaObjects.CheatLookAtObject(LOOK) end))
