# Our changes to Veyon, and how to move them to a new official version

This is the edition of Yadiel Lorenzo Chaparro (school computer room, FBLA chapter 3281). Read this file first when the author of Veyon
(https://github.com/veyon/veyon) publishes a new version. It tells what we have added, where it is, why, and how to update.

Current base: **Veyon 4.11.7** (see `project.yml`). Our versions are called 4.11.7.N, N is the number of the build.

## Where everything is

| Branch | Content |
|---|---|
| `internet-access-control` | The Windows program. Every push builds the installer (`.github/workflows/build-windows.yml`) |
| `updates` | `publish.txt`: number of the build which is published, and its news. Creates the release and `latest.json`, which the update check reads |
| `android-app` | Veyon Teacher for Android: `android-app.zip` plus `teacher-app/NNN.patch`, applied in order. Every push publishes it |
| `windows-test` | `test/probe.ps1` runs on a real Windows with the newest build at every push |

In `internet-access-control` there are two kinds of changes:

1. **New files**: complete plugins in `plugins/`. They rarely need work after an official update.
2. **`patches/*.patch`**: changes to official files, and to our own ones later on. They are applied in alphabetical order. **These are what can break.** A file may be changed by several patches.

## What we have added

| Function | Where |
|---|---|
| Block Internet, camera, printing, sound | `plugins/internetaccess` |
| Approved and blocked websites, page with the approved ones | `plugins/webcontrol` (`BrowserPolicy` writes the policies of Edge and Chrome, `WebsiteGuard` watches the address bar) |
| Exam with a secure browser | `plugins/exam` (`ExamLockdown` closes the taskbar and blocks keys) |
| Chat | `plugins/classchat` |
| Student register, turn in files, help requests | `plugins/studentregister`, `plugins/handin`, `plugins/helprequest` |
| Student toolbar | `plugins/studenttoolbar`, `core/src/StudentToolbar`, `core/src/ComputerStatus`, `core/src/TeacherInfo`, shown by `core/src/SystemTrayIcon` |
| Restrictions end when no teacher is connected | `plugins/teacherwatch` |
| Close programs, update Veyon and Windows on the computers | `plugins/closeprograms`, `plugins/clientupdate` |
| Buttons and tabs at the top, groups, full screen, slideshow, right-click menu | `master/src/Ribbon`, `RibbonPage`, `MainWindow`, `SlideshowModel`, `SlideshowPanel`, `ComputerMonitoringWidget`, `ComputerItemDelegate` |
| Commands are sent again to computers which connect later | `core/src/AppliedCommands`, `core/src/ComputerControlInterface` |
| Who sees a demo | `master/src/DemoAudienceDialog`, `master/src/VeyonMaster` |
| Lock picture, also above the sign-in screen, and faster unlocking | `core/src/LockWidget`, `core/src/LockArt`, `plugins/screenlock` |
| Clipboard buttons, sharp pictures, no black pictures | `plugins/remoteaccess`, `core/src/VncConnection`, `plugins/vncserver` |
| Connections stay open from the sign-in screen to the desktop | `plugins/platform/windows/WindowsServiceCore` |
| Programs which are started in advance, so that commands are fast | `core/src/FeatureWorkerManager` |
| Update check, news | `core/src/SoftwareUpdate`, `core/resources/changes.md` |
| Simple settings, setup of a room | `configurator/` |

`core/resources/changes.md` has the complete list in the words of the user.

## Rules which must stay true

They are the result of problems in real classes. Check them after every update.

- **The last command counts**, no matter if it comes from Veyon Master or the app. Blocking the Internet replaces the website lists and the other way round.
- **Lock and full screen demo** can be active together. The newest one is in front (`LockWidget::bringToFront`, window property `VeyonFrontWindowStartTime`), the other one comes back. Starting or stopping a demo does not unlock. Unlocking does not stop a demo of the app.
- A demo in a window takes part in this as well (`LockWidget::addWindowDemo`).
- **Exams are not interrupted.** `core/src/ExamRules.h` has the list of what a computer refuses during an exam; the app has the same list in `Features.interruptsExam`. The teacher can include these computers on purpose (argument 99 of the message). Lock is always accepted.
- An exam goes on when all teachers are disconnected. Only the teacher (End exam) or the student (Ctrl+Alt+Del) ends it.
- Nothing is opened if only computers which are off are selected (`VeyonMaster::checkSelection`).
- A new demo replaces the current one. A computer can show its screen to two teachers (`DemoServer::addAccessToken`).
- There is only one student toolbar. Programs open below it, and it never covers a lock or a demo.
- Without a teacher there is no toolbar, and help, chat and turn in are disabled. All restrictions end, except an exam.
- No programs which run all the time. Timers only run while they are needed.
- Never lock or control the computer of the teacher.
- Private keys, passwords and the signing key of the app never go into this repository or to computers of students.

## The app depends on these numbers

The app talks to the computers with the official protocol and the UIDs in `Features.java`. If one of these changes, the app has to change too:
the UIDs and command numbers of all plugins above, `ScreenLock`, `Demo`, `RemoteAccess` (clipboard), `UserInfo`, `SessionInfo`, active features (`FeatureControl`), port 11100, and the login with Windows account or key (key size `LogonKeySize` 3072).
Never change a UID, and only add new command numbers at the end.

## How to move to a new official version

1. Read the official release notes. If there is nothing that is needed, do not hurry: skip versions.
2. Create a branch from the official tag. Do not work on `internet-access-control`, so the current version keeps working.
3. Copy our new files (plugins, `OUR-CHANGES.md`, `patches/`, workflows) into it.
4. Apply the patches in order with `git apply --3way`. Before that it is worth to **combine all patches into one per topic** (core, master, configurator, demo, platform ...), since later ones change earlier ones.
5. For every conflict: find out what the official change does. **If the author has solved the same problem, drop ours** and use the official one. This keeps our part small.
6. New Veyon plugins or features show up in the group "Other" of the tab "Administer" by themselves. Give them a place in `Ribbon::pages()`.
7. Update the version in `project.yml` and the base in this file.
8. Build, then run `windows-test`. Test with one student computer first: sign in, lock, demo, both together, Internet, websites, exam, files, chat, register, toolbar, app, update from the previous version.
9. Publish with `publish.txt` only after that. Keep the previous release, so it can be installed again.

Official files we change most, look at them first: `core/src/FeatureWorkerManager`, `core/src/ComputerControlInterface`, `core/src/SystemTrayIcon`, `core/src/VncConnection`, `core/src/LockWidget`, `master/src/MainWindow`, `master/src/VeyonMaster`, `master/src/ComputerMonitoringWidget`, `master/src/ComputerControlListModel`, `plugins/demo`, `plugins/screenlock`, `plugins/filetransfer`, `plugins/desktopservices`, `plugins/platform/windows/WindowsServiceCore`, `nsis/veyon.nsi.in`.
