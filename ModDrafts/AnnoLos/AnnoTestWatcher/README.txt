Anno 1800 test watcher (Ubisoft B02B7B98...)
Start Start-Anno-ClientWatcher.cmd locally on the test PC as your normal
Windows user with Ubisoft Connect signed in and Anno closed. Do not use
an elevated prompt or run over UNC. No automatic startup.
Only use on a trusted share. Anyone with write access to channel can start
the verified game, see captures and click in the test window while active.
Ensure only trusted users can edit the watcher itself before launching.
Keep the console open. Do not launch another game instance during a test.
The controller uses Send.ps1 on the host. Window means a window exists,
not that the menu or simulation is ready. Stop posts a close request.
Check for confirmation prompts by capture before clicking. Finish with
quit after the game exits. Ctrl+C stops the watcher, not the game.
No account login, cloud prompt handling, global input, installation of
mods or arbitrary commands. A launcher may show its own UI.
Channel contains local status and the latest game captures. Remove it only
after the watcher is offline. Uninstall by removing this folder when idle.

Protocol 3 adds instances and terminate. Only run with trusted channel writers.
They can force exit of a selected Anno1800 or Anno1800_plus process in this
installation and Windows session, including a foreground game. Unsaved
progress can be lost. No automatic exit when starting or stopping the watcher.
Normal stop still only requests closing the isolated test window.

Protocol 5 adds type for free text inside the verified isolated game.
Trusted channel writers can now send text to the active game field.
Requests and images can retain text. Never send secrets. Check the focused
field by capture first, then verify the result with another capture.
Use matching Send.ps1 and see the controller README for chars and keys.
No input to the working desktop or launcher, no clipboard or global keys.
