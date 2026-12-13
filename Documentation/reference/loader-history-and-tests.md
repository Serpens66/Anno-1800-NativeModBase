# Historical loader and script bootstrap context

<a id="historical-python-startup-versus-development-python"></a>
Historical external Python-wrapper loaders differ from the integrated data-mod loader and from the current native ASI host. A README claim about old DLL modules is not an implemented entry point in a newer EXE. Verify module import/export identity, initialization timing and actual loading separately.

Current native bootstrap evidence and its game-test limitations live in the [host workflow](../reverse-engineering/README.md); integrated startup policy is in the [startup audit](../reverse-engineering/modloader-startup.md). Historical Python startup and development-time Python processing must not be conflated.
