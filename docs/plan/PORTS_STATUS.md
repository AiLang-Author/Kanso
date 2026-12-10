# RenkuPorts status

Living list for the easy Haiku-native ports: a recipe whose
`REQUIRES` is only `haiku`, that builds with `makefile_engine`,
and that ships with no patches. 150 ports. The VFS work is
handed off and is not tracked here.

Checked 2026-12-09 against the kit headers with host g++.
Green means every translation unit compiles. The application
programs are not linked into an image. Input-server add-ons
from these ports are modules. Image staging copies them to
`/usr/lib/renku/add-ons/input_server/`.

| Status | Meaning |
|---|---|
| green | Sources are in `src/renku/apps` and the translation units compile. |
| yellow | In the tree, with a gap that is not a compile error of the app itself. |
| red | Compile failed. The breakage cell is the first error. |
| not started | Not attempted. |

Counts: 77 green, 5 yellow, 23 red, 45 not started.

Triage of the 23 red rows. Leave a group alone until the missing piece exists.

- Game kit, parked: babybe, bemines, bespider, bshisen, lightsoff, minesweeper, organizer, scoundrel, timebomb, wakeup.
- Decorators, parked: hakidecors. The decorator add-on uses private app_server types.
- Device publisher still to do: drive_encryption is the disk locker (TrueCrypt), not the CD player. It stays skipped. Linux already opens those volumes with `cryptsetup --type tcrypt`.
- Tried again and still red: batchrename, catkeyseditor, eventual, fontboy, mrpeeps, peek, querywatcher, stylededitplus, takenotes, taskmanager, thememanager. The note on the row is the first error.

The not-started rows are media and network clients, screensavers, and the large applications, plus LnLauncher, which stays unported.

Depot: the green and yellow apps are the catalog. No package is published yet. The `package` tool that writes an hpkg is not ported.


| Port | Status | Category | Prominence | What it is | Notes |
|---|---|---|---:|---|---|
| 2048 | green | haiku-games | 100 | The tile-matching game 2048 | High-score path uses `find_directory` instead of `/boot`. The old `sprintf` wrote a buffer over itself. Sources are in `src/renku/apps/haiku2048`. |
| 2dphysicsdemo | green | sci-physics | 1000 | 2D Physics demo | No source change. Sources are in `src/renku/apps/2dphysicsdemo`, output name `2dPhysicsDemo`. |
| 2pow | green | haiku-games | 300 | 2048 game clone for Haiku | `private/interface/AboutWindow.h` is the public `<AboutWindow.h>`. Sources are in `src/renku/apps/2pow`. |
| 8dock | green | haiku-apps | 100 | App and file launcher | Same `dev_t` / `ino_t` widening as Remember, in `EntryMoved`. Sources are in `src/renku/apps/8dock`, output name `8Dock`. |
| a_book | green | haiku-apps | 100 | A small calendar application with reminders | `KernelKit.h` in this directory includes `OS.h` and `image.h`. The output name is `A-Book`. Sources are in `src/renku/apps/a_book`. |
| aesaddon | green | haiku-apps | 1000 | Tracker add-on to encrypt files using AES cipher | No source change. The makefile names the binary `AESAddOn-D`. Sources are in `src/renku/apps/aesaddon`. |
| animator | green | haiku-apps | 1000 | A small stop-motion tool | `list` and its iterator are `std::list`. Sources are in `src/renku/apps/animator`. |
| app2png | green | dev-util | 1000 | Turn legacy BeOS application icons into PNGs | No source change. Sources are in `src/renku/apps/app2png`, output name `app2png`. |
| backup | green | haiku-apps | 1000 | A backup application for Haiku | No source change. Sources are in `src/renku/apps/backup`. |
| bafx | green | haiku-apps | 1000 | A file manager for Haiku | `kernel/fs_attr.h` is the flat `<fs_attr.h>`. `struct tm` needs `<ctime>`. A missing file reports `B_ENTRY_NOT_FOUND`. Sources are in `src/renku/apps/bafx`. |
| bamkeys | green | haiku-apps | 1000 | Spatially map your display to navigate windows with the keyboard | The preflet and the input-server filter compile. `add-ons/input_server/InputServerFilter.h` is `<InputServerFilter.h>`. `shared/Prefs.cpp` replaces the gcc2 `libPrefs.a`. Also provides an add-on. Sources are in `src/renku/apps/bamkeys`. |
| bebattle | green | haiku-games | 1000 | A fun strategy board game | No source change. Sources are in `src/renku/apps/bebattle`. |
| belife | green | haiku-apps | 1000 | Conway's Game of Life | `map.h` is `<map>`. The debug print uses `std::cout`. Sources are in `src/renku/apps/belife`. |
| beohms | green | haiku-apps | 1000 | Ohm's Law calculator | `main()` had no return type. It is `int main` now. Sources are in `src/renku/apps/beohms`. |
| beostilink | green | haiku-apps | 1000 | A port of GTKTILink for BeOS | Default arguments stay on the `MsgBox` declaration. Sources are in `src/renku/apps/beostilink`. |
| bephonebook | green | haiku-apps | 1000 | A phone book manager | `be/kernel/fs_attr.h` is `<fs_attr.h>`. Column types stored in a `BList` are read back through `intptr_t`. Sources are in `src/renku/apps/bephonebook`. |
| betex | green | haiku-apps | 1000 | A TeX source text graphical editor | The old `be/` includes are the public headers. The window runs `latex` and `pdflatex`. Sources are in `src/renku/apps/betex`. |
| bevexed | green | haiku-games | 300 | A maddeningly-addictive puzzle game | `BObjectList` takes ownership as a template argument, `BObjectList<BString, true>`, not as a second constructor argument. Sources are in `src/renku/apps/bevexed`. |
| bong | green | haiku-games | 1000 | BeOS version of Pong | `KernelKit.h` in this directory includes `OS.h` and `image.h`. The old `device/` and `media/` prefixes are the public headers. `BJoystick` reads evdev. Sources are in `src/renku/apps/bong`. |
| bookmarkconverter | green | haiku-apps | 1000 | A tool to convert browser bookmarks | No source change. Sources are in `src/renku/apps/bookmarkconverter`, output name `bookmarkconverter`. |
| bsnow | green | haiku-apps | 1000 | An app to make it snow | No source change. Sources are in `src/renku/apps/bsnow`. |
| butterfly | green | haiku-apps | 1000 | A picture browser based on the translators | `B_BACKGROUND_ERASE_TEXT` is `B_BACKGROUND_TEXT_OUTLINE`. `oldPrefsView.cpp` is not in the makefile. Sources are in `src/renku/apps/butterfly`. |
| cdplayer | green | haiku-apps | 1000 | A 'remote control' for the CD-ROM drive | Plays `/dev/sr*` through the Linux CDROM ioctls. Sources are in `src/renku/apps/cdplayer`. |
| clipup | green | haiku-apps | 1000 | A tool to manage multiple clipboards | The application, both filters, and the device compile. `string` and `vector` are `std::string` and `std::vector`. The watcher thread returns `int32`. Sources are in `src/renku/apps/clipup`. |
| colors | green | haiku-apps | 1000 | A color picker like that in Adobe Photoshop | The cursor hotspot is `0xFF`. An `unsigned char` cannot hold `-1`. Sources are in `src/renku/apps/colors`. |
| commandtimer | green | haiku-apps | 1000 | Execute or repeat commands after a countdown | No source change. Sources are in `src/renku/apps/commandtimer`. |
| connect4 | green | haiku-games | 1000 | The well known board game Connect Four | No source change. Sources are in `src/renku/apps/connect4`. |
| conway | green | haiku-apps | 1000 | A simple implementation of Conway's Game of Life | `time()` needs `<ctime>`, and `nothrow` is `std::nothrow`. Sources are in `src/renku/apps/conway`. |
| copynametoclipboard | green | haiku-apps | 1000 | A Tracker add-on to get the path to a file quick and easy | No source change. Sources are in `src/renku/apps/copynametoclipboard`. |
| debugmonitor | green | haiku-apps | 1000 | A tiny but useful software for debugging | Scribble is a separate sample and DebugClient is a static library. Neither is in the build. Sources are in `src/renku/apps/debugmonitor`. |
| deeperpeople | green | haiku-apps | 1000 | A contacts application | Default arguments stay on the declarations. Node-monitor `device`, `node`, and `directory` are read as `int32` and `int64`. Sources are in `src/renku/apps/deeperpeople`. |
| desknotes | green | haiku-apps | 1000 | A tool to put simple sticky notes on the Desktop | No source change. Sources are in `src/renku/apps/desknotes`. |
| filwip | green | haiku-apps | 1000 | A tool to clean temporary and unwanted files | Node-monitor `device`, `node`, and directory ids are read as `int32` and `int64`. `RLIMIT_NOVMON` has no Linux equivalent, so that call returns without setting a limit. Sources are in `src/renku/apps/filwip`. |
| flyingtroll | green | haiku-apps | 300 | A simple app for browsing local documentation | No source change. Sources are in `src/renku/apps/flyingtroll`. |
| foldershaper | green | haiku-apps | 1000 | A tool to retro-fit looks and layout of existing folders | No source change. Sources are in `src/renku/apps/foldershaper`. |
| functionplotter | green | haiku-apps | 1000 | Plots an abitrary number of functions in parameter form | `be/support/List.h` is `<List.h>`. `cout` is `std::cout`. Sources are in `src/renku/apps/functionplotter`. |
| getconf | green | sys-apps | 1000 | Prints out values of POSIX configuration variables | No source change. Sources are in `src/renku/apps/getconf`, output name `getconf`. |
| hdialog | green | haiku-apps | 1000 | Create GUI dialogs from shell scripts | No source change. Sources are in `src/renku/apps/hdialog`, output name `hdialog`. |
| hexvexed | green | haiku-games | 1000 | A tile puzzle game for Haiku | No source change. Sources are in `src/renku/apps/hexvexed`. |
| jammin | green | haiku-apps | 1000 | The Jamfile Administrator | `iostream.h` is `<iostream>`. Default arguments stay on the declarations. Sources are in `src/renku/apps/jammin`. |
| joystickutilizer | green | haiku-apps | 1000 | Converts joystick signals to keyboard events | The application and the input device compile. `BJoystick` reads evdev and names the sticks `joystick1` onward. Also provides an add-on. Sources are in `src/renku/apps/joystickutilizer`. |
| keycursor | green | haiku-apps | 1000 | Control your mouse with the keyboard | The preflet and the add-on compile. The preflet is built with `I_AM_THE_PREFLET`. The old `add-ons/input_server` headers are the public input-server headers. Also provides an add-on. Sources are in `src/renku/apps/keycursor`. |
| keymapswitcher | green | haiku-apps | 1000 | An easy to use Keymap Switcher | The preference and the filter compile. Sources are in `src/renku/apps/keymapswitcher`. |
| lockworkstation | green | haiku-apps | 1000 | Lock your Haiku workstation | The application and the preflet compile. `KernelKit.h` in this directory includes `OS.h` and `image.h`. The preflet output name is `LockWorkstationPreflet`. Sources are in `src/renku/apps/lockworkstation`. |
| matching-columns | green | haiku-games | 1000 | A matching game | High-score names are copied with `memcpy`, because a `char` array cannot be assigned. The `Display` default argument stays on the declaration. Sources are in `src/renku/apps/matching-columns`, output name `matching-columns`. |
| memochip | green | haiku-apps | 1000 | A simple desktop memo tool | `__declspec(dllexport)` was removed from `MCMiniIcon`. Sources are in `src/renku/apps/memochip`. |
| netpulse | green | haiku-apps | 1000 | A replicant showing the network status | No source change. Sources are in `src/renku/apps/netpulse`. |
| openoriginpackage | green | haiku-apps | 1000 | A Tracker add-on to find the package a file originates from | No source change. The binary name is `Open Origin Package`. Sources are in `src/renku/apps/openoriginpackage`. |
| pad | green | app-text | 1000 | A freeware notepad program, similar to Apple's Notepad app | The headers lived beside `code/`, so both directories are flattened into the app directory. Sources are in `src/renku/apps/pad`. |
| ponpokodiff | green | haiku-apps | 1000 | A tool to compare text files | Node-monitor `device` and `node` are read as `int32` and `int64`. `DiffData.h` includes `Path.h`. `TextFileFilter.cpp` includes `string.h`. `DirectoryData.cpp` is not in the upstream Makefile and is excluded. Sources are in `src/renku/apps/ponpokodiff`. |
| ppviewer | green | haiku-apps | 1000 | Decrypts your PowerPacker encrypted files | `ppcrack.c` is a separate program and is not in the build. Sources are in `src/renku/apps/ppviewer`, output name `ppviewer`. |
| quicklaunch | green | haiku-apps | 100 | A tool to quickly start any installed application | No source change. The Deskbar replicant is compiled into the executable, which is what the upstream Makefile does. Sources are in `src/renku/apps/quicklaunch`. |
| randomizer | green | haiku-apps | 1000 | A random character sequence generator | No source change. Sources are in `src/renku/apps/randomizer`. |
| rawaes | green | haiku-apps | 1000 | Command-line encryption utility | The `be/` include prefix is dropped. `using namespace std` made Gladman's `byte` collide with `std::byte`, so the file names `std::cout` and `std::endl`. Sources are in `src/renku/apps/rawaes`, output name `rawaes`. |
| remember | green | haiku-apps | 300 | A small app to remember scheduled events | The column blob is `unsigned char` so values over 127 are not a narrowing conversion. Node-monitor `device` and `directory` are read as `int32` and `int64`, then stored in `dev_t` and `ino_t`. Sources are in `src/renku/apps/remember`. |
| rename | green | haiku-apps | 1000 | A Tracker add-on to rename multiple files at once | The `be/` include prefix is dropped. The binary name is `ReName`. Sources are in `src/renku/apps/rename`. |
| resourceedit | green | haiku-apps | 1000 | Graphical RSRC resource editor | The separator row uses `~0u` so the size is a `uint32`. `AboutWindow.cpp` is a vendored copy of the kit class and is not in the build. Sources are in `src/renku/apps/resourceedit`. |
| runprogram | green | haiku-apps | 1000 | A simple program for running a quick terminal command | `BObjectList` takes ownership as a template argument, `BObjectList<entry_ref, true>`. Sources are in `src/renku/apps/runprogram`. |
| screenkeyboard | green | haiku-misc | 1000 | An onscreen virtual keyboard | The input device add-on compiles. The makefile output name is `screen_keyboard`. Sources are in `src/renku/apps/screenkeyboard`. |
| serviceswatcher | green | haiku-apps | 1000 | Monitor the status of the system servers, Deskbar and Tracker | The `DrawItem` default argument stays on the declaration. Sources are in `src/renku/apps/serviceswatcher`. |
| simplebackup | green | haiku-apps | 1000 | Graphical interface to run the zip command | `time()` needs `<ctime>`. Default arguments stay on the declarations. `CURRENT_S` is the select-directory message. `BackupQueue.cpp` is a second program, `SimpleBackupQueue`. Sources are in `src/renku/apps/simplebackup`. |
| slayer | green | haiku-apps | 1000 | A tool to manage teams and threads | `private/shared/StringForSize.h` is `<StringForSize.h>`. `KernelKit.h` in this directory includes `OS.h` and `image.h`. Sources are in `src/renku/apps/slayer`. |
| snapshot | green | haiku-apps | 1000 | Tracker add-on to take snapshots of files or folders | No source change. Sources are in `src/renku/apps/snapshot`. |
| superprefs | green | haiku-apps | 1000 | Control Panel with Categorization and Search for Haiku | `private/interface/AboutWindow.h` is the public `<AboutWindow.h>`. Sources are in `src/renku/apps/superprefs`. |
| taresizer | green | haiku-apps | 1000 | A tool to quickly manipulate images | No source change. Sources are in `src/renku/apps/taresizer`. |
| timetracker | green | haiku-apps | 1000 | Keeps track of the time you spend on your various projects | `KernelKit.h` in this directory includes `OS.h` and `image.h`. Sources are in `src/renku/apps/timetracker`. |
| tipster | green | haiku-apps | 100 | An application to display Haiku usage tips | Same AboutWindow include as 2Pow. Sources are in `src/renku/apps/tipster`. |
| tolmach | green | haiku-apps | 1000 | A dictionary for Haiku | The unused `KernelExport.h` include is gone. Encode tables are in `tables.h`. Sources are in `src/renku/apps/tolmach`. |
| transplus | green | haiku-apps | 1000 | Extension to the data-stream translation kit | `__declspec(dllexport)` was removed from `TranslatorWP`. `TransWP.cp` is built as `TransWP.cpp`. The output name is `libtransplus`. Sources are in `src/renku/apps/transplus`. |
| unicode_input_method | green | haiku-misc | 1000 | Unicode input method for Haiku | The input method compiles. Sources are in `src/renku/apps/unicode_input_method`. |
| universalscroller | green | haiku-misc | 1000 | Enhanced input methods for BeOS and Haiku | The preferences application and the filter compile. `be/support/TypeConstants.h` is `<TypeConstants.h>`. Sources are in `src/renku/apps/universalscroller`. |
| vcardpeople | green | haiku-misc | 1000 | Utilities to convert between VCard and BeOS 'Person' files | Two programs, `people2vcard` and `vcard2people`. Sources are in `src/renku/apps/vcardpeople`. |
| webwatch | green | haiku-apps | 1000 | A time utility that runs inside the Deskbar | No source change. Sources are in `src/renku/apps/webwatch`. |
| whereismymouse | green | haiku-apps | 1000 | Find your mouse pointer with animated concentric circles | No source change. Sources are in `src/renku/apps/whereismymouse`. |
| wordclock | green | haiku-apps | 1000 | An imprecise clock | No source change. Sources are in `src/renku/apps/wordclock`. |
| workspacenumber | green | haiku-apps | 1000 | A Deskbar replicant to display the current workspace number | `BPrivate::perceptual_brightness` is not in the headers, so the view keeps a local helper. Sources are in `src/renku/apps/workspacenumber`. |
| zookeeper | green | haiku-apps | 1000 | Execute commands on multiple files | No source change. Sources are in `src/renku/apps/zookeeper`. |
| bdhcalc | yellow | haiku-apps | 1000 | Fully functional 64bit calculator | Translates. The icon is a binary `Ressources/bdh.rsrc`, not an rdef, so nothing attaches it. Sources are in `src/renku/apps/bdhcalc`. |
| binaryclock | yellow | haiku-apps | 1000 | A binary clock application and screensaver | The application compiles. The `SetTwentyFour` default argument stays on the declaration. The screensaver includes `ScreenSaver.h` and is not in the build. Also provides an add-on. Sources are in `src/renku/apps/binaryclock`. |
| lingua | yellow | haiku-apps | 1000 | A multiple language translation utility | The application compiles. `NetworkKit.h` is `NetEndpoint.h` and `NetBuffer.h`. The resources are a binary `Lingua.rsrc`, not an rdef. Sources are in `src/renku/apps/lingua`. |
| pecorename | yellow | haiku-apps | 1000 | A powerful renaming utility | The application compiles. The Tracker add-on is not in the build. Also provides an add-on. Sources are in `src/renku/apps/pecorename`. |
| shredder | yellow | haiku-apps | 300 | Safely delete files | The application compiles. The Tracker add-on in `Shredder-S` is not in the build. Sources are in `src/renku/apps/shredder`. |
| babybe | red | haiku-apps | 1000 | Simple game for small children | `SimpleGameSound.h`. The game kit is not ported. |
| batchrename | red | haiku-apps | 1000 | An application and Tracker add-on to rename multiple files at once | `BObjectList` is still constructed with the old `(count, owning)` arguments. One list is owning and another of the same type is not, and both are passed to `Rename()`, so a single template-argument edit would change the wrong list. |
| bemines | red | haiku-games | 1000 | More than a near-exact clone of the classic Windows game | `FileGameSound.h`. The game kit is not ported. `BObjectList` is also still constructed with the old `(count, owning)` arguments. |
| bespider | red | haiku-games | 300 | A spider solitaire clone for Haiku | `FileGameSound.h`. The game kit is not ported. |
| bshisen | red | haiku-apps | 1000 | BeOS tile matching game | `SimpleGameSound.h` and `FileGameSound.h`. The game kit is not ported. `map` does not name a type. |
| catkeyseditor | red | haiku-apps | 300 | A tool to translate catkeys used to localize Haiku apps | `CatKeyStore.h` and the translation widgets live in a sibling `shared/` directory. The Pootle client is a second program. Not built. |

| drive_encryption | red | haiku-apps | 1000 | A tool to encrypt devices and file images | `DriveEncryption.cpp` includes `KernelExport.h`, which is not in the tree. Also provides an add-on. |
| eventual | red | haiku-apps | 1000 | A time management system | `ostream.h` is not in the tree. The archive builds four programs. |
| fontboy | red | haiku-apps | 1000 | A small application to show your installed fonts | `ColorPreview` does not name a type. `alien/FFont` includes `os/support/ByteOrder.h`. A SplitPane demo is a second program. |
| hakidecors | red | haiku-misc | 1000 | Haki Decorators Pack for Haiku | `HakiDecorator.h` includes `DecorManager.h`, which is not in the tree. |
| lightsoff | red | haiku-games | 1000 | A puzzle game based on the original handheld game Lights Out | `FileGameSound.h`. The game kit is not ported. |
| minesweeper | red | haiku-games | 1000 | A Windows Minesweeper clone | `SimpleGameSound.h`. The game kit is not ported. |
| mrpeeps | red | haiku-apps | 1000 | A simple, powerful contact manager | `Locale` does not name a type. |
| organizer | red | haiku-apps | 1000 | An organizer to keep track on your appointments, notes and stuff | `main.cpp` pulls in `game/DirectWindow.h`, which is not in the tree. |
| peek | red | haiku-apps | 1000 | Free image browser and viewer | `time` is used without `<ctime>`. `ViewImage` does not name a type. |
| querywatcher | red | haiku-apps | 1000 | An application that monitors Tracker queries | `be/kernel/fs_info.h` is not on the include path. `Preference.h` and `CLVListItem.h` are missing too. |
| scoundrel | red | games-board | 1000 | A rogue-like card game | `FileGameSound.h` and `SimpleGameSound.h`. The game kit is not ported. `BObjectList` is also still constructed with the old `(count, owning)` arguments. |
| stylededitplus | red | haiku-apps | 1000 | An improved version of StyledEdit | `main.cpp` includes `App.h`, which is not in the archive. |
| takenotes | red | haiku-apps | 1000 | A note taking application | `kernel/fs_index.h` is missing, and `SettingsWindow.h` is not in the source archive. |
| taskmanager | red | haiku-apps | 1000 | Cool NT-like system and process monitor | `NetPositive.h` is not in the tree. |
| thememanager | red | haiku-apps | 1000 | A tool to manage Haiku themes | `make_color` is redefined in `UITheme.h`. The kit already has that function. |
| timebomb | red | haiku-apps | 1000 | A loud digital alarm clock | `SimpleGameSound.h`. The game kit is not ported. `cd.h` also includes `scsi.h`, which is not in the tree. |
| wakeup | red | haiku-apps | 1000 | An application that plays a sound after a given time | `FileGameSound.h`. The game kit is not ported. |
| alivejournal | not started | haiku-apps | 100 | A client for the LiveJournal online journalling community |  |
| amc | not started | media-sound | 1000 | A'dam Music Composer |  |
| auralillusion | not started | media-sound | 1000 | An audio sample editor |  |
| bdirectconnect | not started | haiku-apps | 1000 | A P2P file sharing client for the Direct Connect Protocol |  |
| beae | not started | haiku-apps | 300 | A well featured audio editor |  |
| bebuilder | not started | haiku-apps | 1000 | GUI designer for BeOS |  |
| befar | not started | haiku-apps | 1000 | A two-panel filemanager |  |
| benettris | not started | haiku-games | 1000 | Tetris client and server |  |
| benormal | not started | haiku-apps | 1000 | An application that normalizes WAV files |  |
| bic | not started | haiku-apps | 1000 | WYSIWYG GUI designer |  |
| brie | not started | haiku-apps | 1000 | An IDE for rapid development of apps |  |
| digiclock | not started | haiku-misc | 1000 | A screensaver showing a binary clock |  |
| ducksaver | not started | haiku-misc | 300 | A screensaver with ducks |  |
| ftppositive | not started | haiku-apps | 1000 | A simple graphical FTP client |  |
| globe | not started | haiku-apps | 100 | A web editor |  |
| gloom3d | not started | haiku-games | 1000 | Port of the Boom3D Quake-like engine to Haiku |  |
| haikuwebsearch | not started | haiku-apps | 1000 | A search application |  |
| internalmidi | not started | haiku-apps | 1000 | A MIDI node creator |  |
| konfetti | not started | haiku-misc | 1000 | A little screensaver which draws confetti on your desktop |  |
| lnlauncher | not started | haiku-apps | 1000 | A tool to launch applications | Left unported. Mikael Eiman's Haiku edge dock. 8Dock, QuickLaunch, and LaunchBox already launch apps. |
| melt | not started | haiku-apps | 1000 | A CD burning application |  |
| mev | not started | haiku-apps | 1000 | A MIDI/music sequencer |  |
| microbe | not started | haiku-apps | 1000 | Source code editor |  |
| midikeyboard | not started | haiku-apps | 1000 | An on-screen MIDI Keyboard |  |
| nanodot | not started | haiku-apps | 1000 | A minimal pattern-based MIDI sequencer |  |
| neonlights | not started | haiku-misc | 1000 | Screensaver drawing neon lines |  |
| niue | not started | haiku-apps | 1000 | An easy to use but powerful development environment |  |
| q | not started | haiku-apps | 1000 | An interactive 'analogue' synth sequencer |  |
| qscope | not started | haiku-apps | 1000 | A triggered oscilloscope application |  |
| remotecontrol | not started | haiku-apps | 1000 | Remote control your Haiku machines with ease! |  |
| replicat | not started | haiku-misc | 1000 | Neko the Replicat |  |
| samedi | not started | haiku-apps | 1000 | Play back audio samples via MIDI |  |
| sidplayer | not started | haiku-apps | 1000 | A replayer program for C64 music (SID tunes) for Haiku and Unix |  |
| sortsave | not started | haiku-misc | 1000 | A screensaver that sorts randomly generated bars |  |
| space | not started | haiku-misc | 1000 | A space screensaver |  |
| substrate | not started | haiku-misc | 1000 | Screensaver drawing interesting city-like structures |  |
| textsaver | not started | haiku-misc | 1000 | A screensaver displaying some text |  |
| toner | not started | haiku-apps | 1000 | A tone generator |  |
| virtualbelive | not started | haiku-apps | 1000 | A basic video editing software |  |
| vision | not started | haiku-apps | 1000 | A fast and full-featured native IRC client |  |
| vmware-addons | not started | app-emulation | 1000 | Tools for using Haiku in a VMware virtual machine |  |
| vncviewer | not started | haiku-apps | 1000 | VNC Viewer for BeOS and Haiku |  |
| vwget | not started | haiku-apps | 300 | A visual version for GNU's wget |  |
| weather | not started | haiku-apps | 1000 | A simple weather application |  |
| wolle | not started | haiku-misc | 1000 | A screensaver displaying woollen string |  |
