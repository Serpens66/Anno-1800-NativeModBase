# Trigger lifecycle native context

<a id="savegames-removal-and-extension-points"></a>
A registration request, creator result, evaluated condition and completed action are different states. Saved trigger definitions and active runtime instances can outlive changed source assets. Trace the owning native manager, context routing and serializer before proposing restart, deletion or a new extension point.

The [trigger registration audit](../reverse-engineering/trigger-registration.md) and [state-chain register](../reverse-engineering/baseline/state-chains.md) retain actual argument widths, branches and unresolved active-result/save frontiers. Ordinary author-reported tests remain qualified; they are not silently promoted to native proof.
