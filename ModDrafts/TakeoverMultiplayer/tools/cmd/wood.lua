local r for _, g in ipairs{ 1010196, 1010218 } do X.inContext({ Participant = ME }, function() r = X.text.get("Area Area(" .. TGT.area .. ") Economy AddAmount(" .. g .. ", 100)") end) W(5)
    X.inContext({ Participant = ME }, function() r = X.text.get("Area Area(" .. TGT.area .. ") Economy StorageAmount(" .. g .. ")") end) LOG("stock", g, r) end
