-- the replay: every building of the AI on island B which its model does not list
local sent, skipped, failed = 0, 0, {}
for _, o in ipairs(X.objects.list{ SessionGUID = S0, AreaID = B.area, Owner = B.new }) do
    if KNOWN(B.new, o.OID).listed then skipped = skipped + 1 else
        LOG("report", o.GUID, o.OID, "remove", TP.report(o.OID, 1), "add", TP.report(o.OID, 0)) sent = sent + 1
    end
end
LOG("sent", sent, "already listed", skipped, "drained", DRAIN(B.new, B.area))
