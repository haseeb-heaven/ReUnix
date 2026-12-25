# Lock screen, logout and user-switching workflow (issue #25)

ReUnix separates locking the current session from ending it. All new code is
C11; authentication and session state live in the UDE core and the platform
account layer.

## Lock / unlock (native C11 UDE, V7 track)

- **Lock entry points:** desktop Settings → Session → *Lock Session*,
  right-click menu → *Lock Screen*, taskbar/Start menu → *Lock Screen*,
  Kickoff Leave → *Lock*, KRunner action *Lock Session*, and the global
  shortcut `Ctrl+Alt+L` (global shortcuts now run even while a window has
  focus).
- **Session preservation:** locking does not close windows, terminals or the
  session file. Only transient popups are dismissed.
- **Input blocking:** while locked, `ude_desktop_handle_event` routes every
  mouse/key event to the lock screen handler. Windows, launchers, the
  taskbar, workspace switching, the global shortcuts and the `Ctrl+Q`
  console exit are all blocked. Mouse movement still moves the visible
  pointer over the lock card; mouse buttons drive the Unlock button only.
- **Authentication:** unlocking calls `ude_platform_authenticate` for the
  active account. On V7 this is `v7_auth`'s `/etc/passwd` + `/etc/shadow`
  check (`reunix_check_login`, the same account mechanism login(1) and
  passwd(1) use; salted PBKDF2 `$r1$` shadow hashes). On the host build the
  same path supports classic `crypt(3)` hashes (`reunix_verify_crypt_password`)
  against a passwd/shadow pair, so the host tests verify both. The desktop no
  longer stores or compares plaintext passwords; the old in-memory
  `users[].password` table and the plaintext `/etc/reunix_users` database are
  gone.
- **Failure handling:** a wrong password clears the field, prints
  "Incorrect password - session stays locked", keeps the session locked and
  leaves the running applications untouched. `Escape` and the old *Cancel*
  button are gone; there is no unauthenticated way to dismiss the lock
  screen.
- **Auto-lock:** Settings → Session → *Auto-lock* cycles `Never / 1 min /
  5 min / 10 min / 15 min` (stored as `autolock=` in the per-user prefs,
  default 5 minutes). Any input refreshes the idle clock; when the idle
  timeout expires `ude_desktop_tick` locks the session.

## Logout

- **Entry points:** Settings → Session → *Log Out*, right-click menu → *Log
  Out*, Start menu → *Log Out*, Kickoff Leave → *Log Out*, KRunner action
  *Log Out*.
- **Policy:** logout saves the user's preferences, closes and
  `ude_apps_reset`/terminal cleanup runs as the desktop exits, clears the
  saved window list and lock state, and terminates the UDE desktop session
  (`REUNIX_SESSION_LOGOUT user=…`). The caller — the V7 console login shell
  or getty — regains control so the next user authenticates through login(1)
  against `/etc/shadow`.
- **First-run setup:** the setup overlay now provisions real accounts through
  `ude_platform_create_account` (`/etc/passwd` with `x`, salted hash in
  `/etc/shadow`); subsequent sign-ins verify through the same account
  database.

## User switching

User switching is **not exposed**. Research Unix V7 has no multi-user
session isolation (no per-session process containment, no session bus, no
concurrent virtual terminals with independent `/dev/console` ownership), so
running two graphical sessions at once would share the same UID-0 desktop
process and filesystem. Rather than fake isolation, the desktop offers Log
Out as the boundary between users; Settings → Session states this in the UI
and this document records why.

## System V track (AT&T UnixWare 1.0 + KDE 1.1.2 / Xfce 3.8)

The guest images have the original UnixWare hooks:

- `/usr/X/bin/xlock` — X11R5 screen locker, setuid root, unlocks with the
  account password from `/etc/shadow` (ORIGINAL hook).
- `/usr/X/bin/xdm` — AT&T System V display manager (ORIGINAL hook); the rc2
  autostart disables `S69xdm` so the desktop starts directly, and Log Out
  hands `:0` back to `/usr/X/bin/xdm` for the next login.

`tools/sysv/stage8-kde-session.sh` creates labelled KDE desktop entries
`ORIGINAL Lock Screen (xlock)` and `ORIGINAL Log Out (xdm login)`.
`tools/sysv/stage8-xfce-session.sh` installs the corresponding labelled
helpers `/usr/local/bin/reunix-lock` and `/usr/local/bin/reunix-logout`.
KDE 1.1.2 has no `klock` binary in this build, so xlock is the real lock
hook. Evidence: `docs/evidence/sysv-lock-logout-launchers.txt`.

## Tests

- `tests/ude/test_lock_session.c` (`ude-lock-session`, CTest): platform
  authentication (correct/wrong/missing/locked accounts, salted hashes, classic
  crypt(3) verification, account listing), lock state and session
  preservation, input blocking (shortcuts, launcher clicks, window clicks,
  Escape, typing), wrong-password rejection, correct unlock, auto-lock
  timeout and disable, logout closing windows and ending the session, and the
  global `Ctrl+Alt+L` shortcut while a window is focused.
- `tests/ude/test_kde_style.c`, `test_plasma_desktop.c`, `test_desktop.c`,
  `test_system_experience.c` updated to require platform-backed unlock/login
  and to assert Escape/Cancel no longer unlock.
- `tests/auth/test_auth.c` covers `reunix_add_account`,
  `reunix_set_password`, `reunix_list_accounts` and shadow verification.

## QEMU evidence

- `docs/evidence/ude-lock-session-e2e.txt` and
  `docs/evidence/ude-lock-session-serial.txt`: booted V7 IA-32 image with the
  new UDE, locked the session, rejected a wrong password, unlocked with the
  correct `/etc/shadow` password, and logged out back to the session shell.
- `docs/screenshots/ude-lock-screen.png` (locked screen after a rejected
  password) and `docs/evidence/ude-desktop-unlocked.png` (preserved session
  after unlock).
