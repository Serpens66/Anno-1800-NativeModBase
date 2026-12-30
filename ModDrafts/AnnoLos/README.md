# Anno LOS test

## Isolated Connect invitations


Verified on 24 December 2026. Prefer this route for authorized private invitations, including when Anno lists the intended friend as offline. Never interact with the work desktop. Host Connect started from a fully closed state using the existing signed-in profile. The Lenovo kept its own Connect and protocol 4 watcher. Neither account changed presence. No desktop switch, system cursor positioning or global input was used in this run.

1. Check for running tests and processes first. An existing host upc, UbisoftConnect, UplayWebCore or Anno process blocks this method. Do not take over a launcher on the work desktop. Prepare the vanilla test mods backup, audio and watcher window profiles as usual. Coordinate exclusive use. The normal host watcher is idle for this launch and cannot manage a game started by this separate controller.
2. Use AnnoTestWatcher/Desktop.cs InGameTestDesktopHost.CreateDesktopW with a fresh AnnoConnectLab plus GUID name. Validate ObjectName and exclude InputDesktop before every operation. Start UbisoftConnect.exe from the Ubisoft Game Launcher directory via InGameTestDesktopHost.Start on this desktop. The initial PID exits. Find the actual upc.exe by full path, desktop membership, window title Ubisoft Connect and class Chrome_WidgetWin_1. Reject ambiguous identities and any involved process with HasInputWindow true. Never automate login.
3. Start the verified host Anno1800.exe via the same Start helper on the SAME hidden desktop. Verify the replacement game PID and Anno 1800 window there. Start the Lenovo via Send.ps1. Open a private host lobby, leave the client at its main menu. The host game showed seven offline friends and no online friends.
4. Launching the game hid Connect. Showing its existing window on the hidden desktop with ShowWindowAsync alone produced a stale page. Starting UbisoftConnect.exe again on that same desktop restored responsive controls in the original upc process. Revalidate the PID, window and desktop. No additional launcher login. If the launcher stops reacting after game exit the same reactivation worked again.
5. For Connect only, use a test copy of Window.cs with SetThreadDpiAwarenessContext(new IntPtr(-4)) on the dedicated worker after SetThreadDesktop and before action(). PrintWindow client pixels measured 3840 by 2052 on this host. Game captures used the standard helper at 1584 by 861. Recalculate from current captures. Use window-targeted messages only. The right-click variant of Click keeps WM_MOUSEMOVE, replacing the left down/up pair with Post(w,0x204,2,pos) and Post(w,0x205,0,pos). Never expose a general launcher input channel on the network share.
6. In the Connect right friend sidebar use the context menu and Profil anzeigen to verify the exact authorized account and current Anno 1800 game. Reopen the same friend's menu and select Ins Spiel einladen once. Connect confirmed Einladung versendet. Verify the correct sender and game on Lenovo before accepting. Local evidence in out/paired/uc-invite-menu.png, uc-sent.png, uc-received.png, uc-joined-H.png, uc-joined-C.png, uc-play-H.png and uc-play-C.png. Treat these as private.
7. In a new lobby the invited player joined Team 2. Host-side dragging to the Team 1 plus did not move the player. Both clicked ready/start and Segel setzen, then reached different starting islands in the same game. No desync or FATAL matches on either side at the check. Each had one matchmaking warning. This is a short vanilla connectivity test only. Same-team co-op and save reload were confirmed on 25 December 2026. To join Team 1, the guest hovers the host portrait in the lobby and clicks the small right arrow below it (client 519,386 at 1578 by 844). The plus only opens the friends list. For a reload, the host loads the save and invites again. The in-game list can show the intended friend as offline and another friend as online, so always verify the account name in Connect.
8. Close both games normally and verify exit, restore profiles and original mods. In isolated Connect open the account menu and use Verlassen, never Abmelden. Wait for the actual launcher process to exit before discarding the desktop. The host launcher was closed at entry and exit. This is a validated manual controller procedure, not a new watcher command.

Start order, 30 December 2026: start Anno on the Lenovo first, then Connect on the host. In the LuaExtension run the host friend list otherwise showed the intended friend as offline and Ins Spiel einladen was missing; restarting the isolated host Connect while Anno was running on the Lenovo fixed it. The SessionBuildMenu chat then reported the same order working in its own run, and that a later restart of Anno on the Lenovo did no harm. This takes precedence over the order in step 3.

### Cropped Lenovo picture, 30 December 2026

With the windowed profile the capture was 1052 x 562 and showed only the upper left part of a 1578 x 844 window, unchanged over several game starts. The cause is unknown. In earlier runs the picture was complete. Always check the size of window.bmp first.

The game can still be operated completely. Send window coordinates divided by 1.5, also for places that are not in the picture:

| Place | In the window | Sent |
| --- | --- | --- |
| Start screen | 1200, 300 | 800, 200 |
| Accept the invitation (Annehmen) | 702, 496 | 468, 331 |
| Lobby ready, then Segel setzen | 787, 797 | 525, 531 |
| Main menu, Laden | 204, 422 | 136, 281 |
| Quit dialog, Ja | 702, 497 | 468, 331 |

These positions belong to this window size. The ready button lies outside the picture, so confirm it in the host lobby. ../_shared/c.ps1 divides automatically when the capture is 1052 wide. Send.ps1 itself never divides: the same quit dialog ignored 702, 497 sent through it and closed after c.ps1 had divided.

More places in the same window, all used in a match on 30 December 2026: game menu 1556, 18. Its entry Titelbildschirm 789, 568 and then Ja 702, 492. Main menu, Spiel verlassen 203, 806. Profile list, first card: bin 358, 184, Bestätigen 702, 492, Zurück 64, 25. Selected ship: first item 1411, 738. Conquest dialog, Insel erobern 635, 803. Ruin, renovate button 1438, 785.

In full screen the capture was 1138 x 711, also cropped. **Do not divide there, as far as known.** One click on Ja in the quit dialog was sent as read from the picture, 755, 601, and the game ended within seconds. This is a single observation, and a second close request may have followed the click. Check the effect of the first click. The windowed profile avoids the question: Send.ps1 windowed while idle, Send.ps1 restore after the exit.

If the game start hangs because Connect on the Lenovo had closed together with the game, Send.ps1 retry worked. It is allowed after two minutes.

**Load a match again with both computers (30 December 2026, separate teams):** the host opens the game menu, Laden, picks the save and gets a lobby with the old seats. The client leaves the match to the title screen. Invite through Connect as before, accept, ready, start. This worked once, and both computers were identical afterwards.

If Connect shows "Deine Inhalte sind derzeit nicht verfügbar" after it is reopened, close the notice and open the friend's menu again. Then Ins Spiel einladen worked.

## Standard watcher controls

Local only. Start AnnoTestWatcher/Start-Anno-ClientWatcher.cmd from the local client game folder on the second computer. Send.ps1 finds its share through client.channel in [ModDrafts/local.json](../README.md#local-paths) or -Channel. Read README.txt first. No remote service. For a second local watcher run Watch.ps1 -GameRoot with the local Anno installation root. Use one controller per channel. From this directory use PowerShell commands

    ./Send.ps1 status
    ./Send.ps1 start
    ./Send.ps1 capture
    ./Send.ps1 click -X 100 -Y 200
    ./Send.ps1 escape
    ./Send.ps1 stop
    ./Send.ps1 quit

Wait for window state. Inspect channel/window.bmp after capture before every click, using actual client pixels. Example coordinates have no assigned meaning. Use -Channel with an absolute path for the host. Acknowledgement means dispatch only. Use separate watcher and run IDs for each PC. The two clocks must agree within ten seconds. Status runs independently of the game simulation.

## Free text in the isolated game (protocol 5)

Restart the local watcher once after updating Watch.ps1 and Window.cs. Use the matching Send.ps1. From Native/ModDrafts/AnnoLos, the local host uses the following commands. Start the watcher in a separate ordinary PowerShell process only after the previous instance has exited.

    $gameRoot = (Get-Content ../../Documentation/local.json -Raw | ConvertFrom-Json).gamePath
    ./AnnoTestWatcher/Watch.ps1 -GameRoot $gameRoot

In the controller, focus an editable field with the existing click action. Capture and check the field before typing. Supply the returned capture ID to bind the request to the image you inspected.

    $ch = (Resolve-Path ./AnnoTestWatcher/channel).Path
    $shot = ./Send.ps1 capture -Channel $ch
    ./Send.ps1 type -Channel $ch -CaptureId $shot.captureId -Text 'Example 42!'
    ./Send.ps1 capture -Channel $ch

The default chars mode posts UTF-16 WM_CHAR messages. For menus that ignore these, use a fresh capture followed by the keys variant. Backspaces are optional and delete to the left of the current caret. No select-all, confirmation or game start is implied.

    ./Send.ps1 type -Channel $ch -CaptureId $shot.captureId -TextMode keys -Backspaces 18 -Text 'example42'

Keys uses key down/up messages with the target keyboard layout. Characters requiring Ctrl/Alt or lacking a key mapping use WM_CHAR. Games can ignore individual messages, especially Shift, or change case and punctuation. The name menu previously produced lowercase and a hyphen for an underscore. Check the actual result in a new capture before continuing. Use a copy of an existing test save when possible. For new games check name availability and backups again after synchronization.

A capture is single-use, valid for 180 seconds and bound to the same watcher, run, PID and window. The watcher checks the window between chunks. The game controls field focus. Keep it stable. Acknowledgement confirms posting only. Check status and capture after interruption, since a prefix may already have arrived. Requests can contain up to 64 KiB of JSON, including framing, and up to 128 backspaces. Split long text across verified captures. The trusted channel keeps recent requests and captures in plain text or images. Never enter secrets, launcher credentials or chat messages. No system clipboard or global input is used.

Run tools/test-typing.ps1 in a fresh PowerShell process for the offline sender, receiver and message translation checks. The test substitutes a recorder for the desktop and game.

Based on RON N24 hidden-live Watch-RoNClient and ProbePatched. Adapted local InGameTest.DesktopHost.cs and scenario-test-live/ScenarioTestWindow.cs. The launcher can replace its initial PID. Require the exact executable on the new desktop. Never adopt a foreground instance. No automatic invitations or network messages.

## Qualification

Use separate licensed accounts and matched game, DLC, mod files, settings and a disposable shared test save. Verify both lobby states visually. Compare vanilla, mod disabled and enabled on both machines. Test 1000 fleet members against shared and scattered defenders, moving targets, terrain changes, manual orders and AI pursuit. Compare simulation-step counts, OIDs and targets, order retention, game sync diagnostics and rejoin. Wall clocks, clicks and screenshots cannot synchronize combat ticks. Never send commands from instrumentation or change ranking based on timings.

## Offline reproduction

From the workspace root use tools/ReadTables.py with PID and decimal image base of the verified local Ubisoft scenario process only, after loading. The binary input is pinned in the C++ tests. Run tools/build.cmd Sight and tools/build.cmd Fleet, then from out Sight.exe and Fleet.exe each with the absolute Ubisoft EXE path. See Native/Documentation/reverse-engineering/projectile-terrain-visibility-20261215.md. No live mod installation. Preserve the local table input and small receipts. Never distribute game data.

## Watcher protocol 2 and private test status, 24 December 2026

Start the local CMD as an ordinary user. It requests RemoteSigned only for that process. The watcher still accepts only fixed actions. Check current status time, watcher ID and protocol before interpreting state. A stale window status cannot confirm a running game. On a local restart the watcher can recover only the exact prior AnnoTest + runId desktop, matching pinned EXE and one owned game window off the input desktop. Do not start a second game. Never use an untrusted share.

- Send.ps1 diagnose verifies window ownership then produces channel/game-check.json. Match run and PID against the acknowledgement. It reports process age and resources, four window fields, current log age and token counts, and the number of user mod directories. A mainmenue string is a loading clue. Raw ERROR matches include benign entries. The absence of desync text proves no synchronization guarantee. Ubisoft presence and login are outside this interface.
- Send.ps1 windowed requires idle and no running game. It backs up the user config next to engine.ini as engine.ini.AnnoTestWatcher.original, then sets the four known fields to the host window profile (1600 x 900). Use restore after exit. A normal idle quit also attempts restoration. If interrupted check restorePending on restart. Preserve the backup if a conflicting setting is detected. Compare the four window fields against the backup before manual recovery, retaining other user changes.
- Send.ps1 allows file replacement while reading status. It retries only the read on IO contention. After a lost acknowledgement inspect request ID and sequence before further actions.

The initial vanilla host reached a private lobby. Client protocol 1 found a window after roughly 145 seconds. PrintWindow returned black images. The host displayed the invited account as offline despite a user-reported online launcher. No invitation dispatched, shared simulation or desync assessment in this attempt. Host mods restored. No ASI installed during this attempt. Local Windows PowerShell 5 tests verified a BOM-preserving round trip on a dummy config, read-only isolated window recovery, protocol 2 startup and quit.

### Experimental measurement build, local only

Run tools/paired.py from the workspace root with a clean Native/Documentation/out/fleet200-measure and the pinned offline inputs, then Native/ModDrafts/Fleet200/tools/build-measure.ps1. Build the matching NativeFixes Release and enable only LineOfSight. Keep diagnostics out of distribution. This host uses the original policy hooks, no extra interception. The trace uses a new file NativeModBase/paired-<PID>.bin per process. Preserve the old trace outside the game before each new test. Before joining check that filenames and header PIDs match the watcher testPid on each peer. Compare rows only after clean game exit. Never use stale traces or a truncated capture.

The header contains LOS2, version 1, record count and PID. Each committed row has a one-based sequence, native scheduling index, full owner and target OIDs, kind and value. Kinds 1 to 3 record primary, idle winner and alternative sight results. Kinds 4 to 6 record release, local and distant replacement votes. The index comes from the audited 720EA0 scheduling leaf in the Ubisoft build. It may depend on TLS context. It is not independently proven to be a global lockstep tick. See Native/Documentation/reverse-engineering/los-command-and-fire-20261223.md. Use compare_pair.py with two matched files. test_pair.py checks matching, mismatched and partial sequences, invalid publication and scheduling, empty and overflowing captures. No timing gates. The first mismatch is a diagnostic lead only. Confirm matching session, participant, simulation phase, saves and native sync or recovery observations. No attribution of actual projectile impacts, network delivery or rejoin safety from the trace alone.

## Watcher protocol 3 (24 December 2026)

Use only on a trusted share. Anyone who can write watcher requests can now force exit even a foreground Anno game. Unsaved progress can be lost. Prefer stop and a visible confirmation for normal isolated shutdown. No process is automatically ended on startup or quit.

    $snapshot = ./Send.ps1 instances
    $snapshot.instances | Format-Table
    ./Send.ps1 terminate -Instance <one-instance-token>

Specify the same -Channel for both calls when testing locally. Select one row after checking the game, PID, launch time and isolated flag. Each listing replaces the prior tokens. They expire after 60 seconds and a termination attempt clears them. The watcher checks the original process start time, its own Windows session, exact installed executable and the matching SHA-256 before ending that process alone. A token is an identity check, not an access control mechanism. Separate listings are required for additional instances. No remote arbitrary PID, path, process tree, shell commands or desktop input for non-test games. Both PCs had the same Anno1800_plus.exe hash B37ECD0A61408A4C28A06DD7F88CCF26B515EBFF250323F664B02833012BF94F. Launch and game input support remain limited to the verified regular executable.

Host smoke test with original Anno1800.exe on an isolated desktop. A refreshed listing invalidated the previous selection, the controller rejected the stale token and the current selection terminated the requested instance. Confirmed idle with an empty listing. The host's 13 original mod folders were restored. No foreground or Plus process was terminated in this check. A stale status must be treated as unknown even when it still says window.

## Interrupted launch and recovery (protocol 4)

The Lenovo watcher recovered the original isolated full-screen game, accepted a normal close request and still returned black frames. Protocol 3 ended exactly the selected test instance and confirmed idle. The windowed profile was applied with a backup. A new launcher started immediately afterwards, but repeated remote inventories showed no Anno process. Do not equate launch acknowledgement, window existence or an online launcher with a synchronized match. No MP measurement in this attempt.

Protocol 4 adds launchExited, retry and abandon. Check status and instances first, including any outstanding local Ubisoft dialogs. Retry is explicit, limited to a failed launch after at least two minutes, with no Anno process, an exited launcher and the same isolated desktop. Abandon clears a failed launch with no game or active launcher so that idle restore and quit can run. Neither action ends a process. Local Windows PowerShell fixture tools/test-retry.ps1 exercises the guards with simulated desktop operations. Use restorePending on the client to check that the original profile has been restored.

## Private lobby check (24 December 2026)

Both peers ran the same pinned Ubisoft image without native test modules and with zero user mod folders reported. The Lenovo windowed client used DX11, 1600 x 900, with unfocused input enabled. Three PrintWindow flag combinations returned black client interiors before its isolated desktop first became active. With user approval a five-second switch to the exact test desktop showed the game and returned to Default automatically. Background frames could remain stale. Short, separately authorized activations confirmed menu input. No permanent desktop-switch action was added to the watcher.

Both games reached separate private lobbies. In each, the other test account appeared offline. No confirmed invitation, no nearby entry, same problem after returning the client to its main menu. Both logs contained the same NAT-type warning, also present in all 59 nonempty host logs inspected. Presence of an upc or UbisoftConnect process is not proof of friend visibility. The local out/paired/lobby-diagnostics.json observations belong to different runs with no shared simulation. Zero desync tokens here is not a desync test. The next qualification gate remains joining a single private lobby and verifying the same simulation before testing combat.

## Private invitations after restarting Connect

When Connect restarted, the previous game was still showing a lost-connection dialog. Acknowledging closed that game. The replacement game was recognized by Connect as product 4553 with a connected API. The host can reach the private lobby and sees another online friend. The intended Lenovo account still appeared offline to Anno. The account name in the game and the friend row matched. A refreshed game is insufficient to fix this case. No in-game acceptance or game invitation delivery was observed. Do not equate Connect presence with the game's friends list, or treat invisible status or a NAT warning alone as causal.

Keep the private lobby open for the direct invitation on the host. The next route is the friend's context menu in Ubisoft Connect PC. The launcher may show the last library page, so check that the invitation is for Anno 1800. See the [reported direct invitation](https://steamcommunity.com/app/916440/discussions/1/6039921111958081929/) and [similar in-game visibility issue](https://steamcommunity.com/app/916440/discussions/0/680734492841886236/). These are player reports, not a local success. [Game update 13.1](https://www.anno-union.com/updates/anno-1800-game-update-13-1/?mobile-app=true&theme=false) fixed one historical invisible-status issue. Neither an account change nor opening a public lobby is warranted from the warning alone.

The host launcher uses a separate Windows desktop from the hidden test. It exposed only a rendered surface in UI Automation and MSAA. The local 225% scaling requires DPI-aware window capture. Background messages produced no observable menu response. Keep user input isolated. No global click, presence change, or opening the session to strangers is part of the watcher. Test the direct invite first before further gameplay instrumentation. Preserve a new multiplayer baseline once both participants have actually joined.

## Follow-up, direct private invitation succeeded on the host

After the user changed the client presence several times and the host game was restarted, the intended account appeared under Online with a green indicator. The host retained its reported invisible setting. In a private vanilla lobby, the plus below the host opens the co-op list. Select the online row, verify the exact account name, then click Invite in that row. The list closed and the selected name appeared with a pending indicator under the host in Team 1. No overlay or foreground launcher interaction was needed. This is host-side invitation evidence only. Client receipt, acceptance, common simulation and desync checks require separate observations. The client watcher was offline at dispatch. The order of events does not isolate a cause for the earlier stale presence.

## Watcher error history

Always check `./Send.ps1 log` when startup, a heartbeat or an acknowledgement fails. Works without status.json, including before the first heartbeat. The starter saves PowerShell stderr as watcher-error-*.log next to the CMD and prints the failure before pause. The command displays the newest nonempty stderr file with its timestamp, which can refer to an earlier run. The UTF-8 watcher.log records lifecycle events, requests, errors and warnings with local time, PID, sequence and state. No background notification service. The controller must read the share. Keep these logs private because errors can contain local paths. A missing write permission or a forced process exit can prevent logging.

On 24 December the old Lenovo watcher recorded restore 48 and instances 49 followed by idle and offline with the same sequence, no quit. A short lock reproduced that pattern offline with the old publisher. No historical exception was recorded to establish causality. The updated publisher retries the same snapshot on transient replacement conflicts without replaying the game command. Local tools/probe-lock.ps1 reproduced a 240 ms conflict. The fixed version remained idle. Isolated starter tests also recorded missing game path and syntax failures with a nonzero exit code.

## Private co-op baseline, 24 December 2026

Ubisoft 34203 on two PCs, private team 1, seed 9086, starting war fleet. A client presence change while both games were open refreshed the host friend list. The client received an in-game invitation and joined. Use Load > MP-Die Kricketspieler-237E > saved games > Serpens66 LOS MP Angriff. The earlier LOS MP Start precedes the movement order. The attack save already has Admiral Kaunitz targeting Anne Harlow's cannon tower in Calamity Cove. Vanilla showed the same movement and subsequent loss of this gunboat on both PCs. Both game diagnostics reported zero desync and fatal matches before intentional disconnect. Prior connection warnings persisted. Evidence in out/paired/base[HC].png and vanilla[HC].{png,json}. This is a small co-op scenario, independent of the SP stress fleet.

Each launch here initialized the ASI twice per machine in distinct processes. The short-lived first process won CREATE_NEW for the former shared filename, leaving zero records and a PID different from the game window. Discard that attempt. The private generator now separates files by PID while preserving exclusive creation. Archive or remove only known test outputs after exit to avoid stale PID collisions. Validate watcher PID, header and the corresponding log section independently. Avoid capturing a closing window after confirming exit. The watcher logged an invalid handle from that capture and successfully retried a separate transient request read conflict.

## Paired LineOfSight replay and presence check, 24 December 2026

Reloaded the private attack save on the same pair with only LineOfSight enabled. The client joined via invitation after switching Invisible and back to Online in Connect. Both desktops returned to idle after the run. Both games were closed normally, temporary modules and loader removed, 13 host mod entries restored and both watchers reported restorePending false. The saved MP scenario and local evidence remain available.

Local out/paired/host.bin (PID 48004) and client.bin (6400) matched their respective game windows. Both matching host.log sections (host.log and client.log in out/paired) reported two hooks and zero shared faults. Private ASI SHA256 10AB4DF554AAF9F943FFE4EBEB623343982AD21F6D5E5C40F8D8DC2467FE9636. Run ../../tools/compare_pair.py host.bin client.bin there. All 70 committed rows matched in order including scheduling index (first 3000, last 3120), attacker, target, type and result across eight attacker-target pairs. 37 primary checks included four visible and 33 blocked. Each blocked check was immediately followed by a positive release vote for that same index and pair. This measures permission to try a fallback, not a fired shot. No kinds 2, 3, 5 or 6 were observed. Idle replacement, distant island search, larger fleets and other builds remain untested in this MP replay. The gunboat was lost as in vanilla. Pre-disconnect modH.json and modC.json showed zero desync and fatal matches. Other log entries included connection warnings and client BigDataFractionMessage entries. No full simulation checksum comparison.

Watcher protocol 4 reports Connect process presence only. During the live run a read-only probe on the Lenovo found two UI Automation panes (Chrome_RenderWidgetHostHWND and Intermediate D3D Window) and no matching profile/status elements, also after a legacy accessibility query. MSAA traversal found six objects, no button roles or exact profile/status matches. The initial PowerShell COM cast failed and was logged. Typed COM access succeeded. The probe did not change account status. Check-Anno.ps1 was restored and hash verified. No reliable unattended toggle established. The earlier manual status workaround is superseded by [isolated Connect invitations](#isolated-connect-invitations). Verify the actual account and invite action. Do not send blind clicks to Connect.

## Combined seven-option co-op run, 24 December 2026

Replayed the same private Ubisoft attack save with every shipped option set to 1 together on both PCs. Local evidence under out/paired/all-seven. SHA256 NativeFixes.dll 623E00C7BD37810FBE388AE544D66443DEC56D92F2FAF64C4E83CF9B35137A35, NativeFixes.ini 8E97FD0D6B163FE4BBFE78C437023B8453EE16EB7804F22DD85962D8CD5DF2BE. Same PID-specific diagnostic ASI as above. Both active games reported 8 groups, 10 registrations, 24 enabled hooks, matching active capabilities and zero shared startup faults. All 14 standalone CTest cases passed using the staged DLL for the module tests (ctest.txt). The case-specific offline configurations do not substitute for the live run.

The paired games (48620 and 17308) reported ore read value=0 mode=mp. No changed ore rows or nonempty digest were available. The host received an attack warning and the gunboat was lost. A warehouse blueprint placed by the host appeared on both PCs in Raspbury (planH.png and planC.png). The host saved Serpens66 MP Alle Sieben under the test profile and verified the original attack file against the backup. Both game diagnostics before the requested reload had zero desync and FATAL matches (host.json and client.json). Loading from Esc closed the multiplayer region and required a fresh invitation.

After re-inviting the client in the same processes, both PCs read request 3 with zero ore rows in MP mode. Both showed the plan and the completed warehouse after the host built it (40 to 30 timber). See reload[HC].png, built[HC].png and reload-{host,client}.json. No desync or fatal matches. The client BigDataFractionMessage count went from four to eight over two lobby joins. Both processes exited normally. Compared after exit using ../../../tools/compare_pair.py from all-seven. All 70 rows matched between peers and against the original LOS-only trace for each peer. 33 blocked of 37 primary checks, each blocked check followed by a positive release vote. No idle alternatives recorded. Both temporary installations removed and verified, 13 original host entries restored, both watchers idle with restorePending false. Scope and remaining cases in Native/NativeFixes/docs/review.md under Combined private co-op test.

## Private lobby presence checks after the FixLab reload

During the LabKoopErz reload, the user reported toggling Lenovo presence. The still-open host list showed the intended account under Offline. Closing only the friends panel and reopening it from the co-op plus showed the account under Online. The same game processes completed invitation, acceptance and reload. The status toggle preceded the refresh, so this does not prove a refresh alone is sufficient.

For the next private test, keep Connect signed in. Verify the client main menu and private host lobby, then capture the host list. If the intended account is missing, close and reopen just that panel, then take a fresh capture. Check the actual online name, not a row number, an old frame or the process flag. Record whether the transition occurred without a launcher change. When an invitation is authorized, verify sender, recipient and team on both ends. Never fall back to random matchmaking or a public lobby. A saved game reload can recreate the lobby even without a process restart.

If still stale, the host Connect friends menu is another candidate when the friend is visible there. Check for an invitation to Anno 1800 specifically. [Player report](https://steamcommunity.com/app/916440/discussions/1/6039921111958081929/). The later [isolated Connect test](#isolated-connect-invitations) confirmed delivery and game entry. A reverse invitation depends on visibility of the host, which was deliberately invisible during the previous test. The nearby list was empty in an earlier test. Avoid changing either account's visibility without permission.

Protocol 4 limits window actions to the isolated game desktop. Its Connect process check cannot read presence. Previous UI Automation and MSAA inspection found no status controls. The installed Connect German locale contains FriendsPanel.ActivityInvisible, FriendsPanel.InviteToGame and FriendsPanel.JoinGame. These labels do not establish which controls are available for this game. No supported command-line switch for presence was identified. Keep launcher operations separate from arbitrary remote desktop input.

## Background-only invitation checks, 24 December 2026

The user's work desktop must remain untouched. Do not raise, resize or focus Connect, move the cursor, send global input or switch desktops. The attempted foreground method interrupted work and is rejected. This restriction supersedes any earlier suggestion to use the ordinary launcher window. Test only on isolated game desktops.

With no test mods, simultaneous start left the host game showing all seven friends offline despite Connect displaying the intended friend online and playing Anno 1800. No launcher invitation confirmed. Targeted background input did not reveal the profile menu or in-game overlay. In a separate attempt the host opened its private lobby first. Starting the client afterwards, proceeding to its main menu, refreshing the host list and selecting the offline row did not produce an invitation. With two separate private lobbies both accounts appeared offline to each other, and both nearby lists were empty. No status change or shared simulation in these attempts. The host NAT warning also occurs on successful runs.
