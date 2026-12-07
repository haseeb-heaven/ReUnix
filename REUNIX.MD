ReUnix V7 — MASTER BUILD SPECIFICATION
1. Project identity
Project: ReUnix
Operating system: ReUnix V7
Kernel identity: Thompson-Ritchie Kernel
Desktop environment: ReUnixUI
Architecture: 32-bit IA-32 (i386)
Primary foundation: Robert Nordier's V7/x86
Boot targets: QEMU, BIOS (SeaBIOS), and UEFI only where the selected bootloader supports the IA-32 target
Compiler: Clang/LLVM
Linker: LLD
C standard for modernized and new code: C11
Assembly: IA-32 assembly
New code license: MIT, subject to third-party and historical licensing
Historical source: Preserve original copyright and licensing notices verbatim
Initial CPU configuration: Single processor; no SMP requirement
Initial target: A fully working graphical desktop in QEMU
The objective is to build a modern graphical operating system based on the actual Unix Version 7 implementation by Dennis M. Ritchie and Ken Thompson.
This must remain a genuine V7 descendant. Do not turn it into a newly written Unix-like kernel.

2. Project vision
Build a graphical desktop environment for Unix V7.
The system must retain the original V7 kernel architecture, filesystem, process model, system calls, shell, utilities, and programming philosophy wherever feasible.
The new graphical environment must sit above the existing V7 userland.
The central rule is: preserve the original Unix functionality and add a graphical way to use it. Do not replace existing Unix programs with unnecessary new implementations.
The finished system should provide:
A graphical desktop.
Wallpaper and desktop icons.
Mouse and keyboard support.
A window manager.
A graphical file manager.
A graphical terminal.
A graphical application launcher.
Menus, buttons, panels and taskbar.
Text editing through existing V7 programs.
Independent application processes.
Access to existing V7 commands and utilities.
A usable graphical interface without removing the command-line environment.
Target 30 FPS in the initial QEMU configuration. Treat this as a performance target, not a substitute for functional correctness.

3. Historical attribution
The project is based on the work of Dennis M. Ritchie and Ken Thompson.
Their contribution must be acknowledged in:
Kernel boot banner:
Thompson-Ritchie Kernel — ReUnix V7
First paragraph of README.md.
/etc/motd.
Historical source attribution documentation.
Release notes.
THIRD_PARTY.md.
The operating system's documentation.
ISO label where supported.
Suggested /etc/motd:
ReUnix V7 — Thompson-Ritchie Kernel
Based on Unix V7 by Dennis M. Ritchie and Ken Thompson
Bell Labs, 1979
The shell prompt may be:
dmr@ReUnix:~$
Do not imply that Ritchie or Thompson authored ReUnixUI, its drivers, modernized code, or any new components.
Clearly identify original historical code, port-maintained code, and newly written ReUnix code.

4. Source foundation
Use Robert Nordier's V7/x86 as the primary implementation foundation.
Primary source:
https://www.nordier.com/v7x86/
Source archive:
https://www.nordier.com/v7x86/v7x86-0.8a-all.tar.xz
Reference virtual machine:
https://www.nordier.com/v7x86/releases/v7x86-0.8a-vm.zip
Original Unix V7 reference:
https://www.tuhs.org/cgi-bin/utree.pl?file=V7
Use the original V7 source to understand historical behavior and verify that the port retains the intended implementation.
Initial source procedure
Inspect the complete Nordier V7/x86 source tree.
Identify its boot process, kernel entry points, architecture-specific code, build system and userland.
Build the original project without modifications.
Boot it in QEMU.
Record the baseline behavior and build results.
Create a clean ReUnix repository.
Import the required historical source.
Preserve upstream source revisions and notices.
Document all subsequent changes.
Do not begin the GUI implementation before the original V7/x86 baseline builds and boots.
Do not assume that the original Nordier build system, compiler flags, bootloader, or binary formats can be used unchanged. Verify each component.

5. Architecture decision: IA-32
Use 32-bit IA-32.
Do not attempt an x86-64 port in this project.
The existing V7/x86 foundation is already an IA-32 port. Retaining that architecture avoids a large and unnecessary porting effort.
The system must use:
32-bit pointers and native data layouts.
IA-32 calling conventions.
Correct interrupt and exception handling.
Correct context switching.
Correct system-call transitions.
Appropriate linker and executable formats.
Compatible bootloader entry and memory-map interfaces.
Do not assume that an x86-64 bootloader configuration also supports IA-32. Verify the exact boot protocol and architecture.
The desktop environment must work within the actual memory and process constraints of the V7 implementation.

6. Historical preservation policy
The historical V7 implementation is the foundation of this project.
Preserve these components wherever possible:
V7 process model.
fork(), exec(), wait() and exit().
File descriptor model.
Filesystem and inode architecture.
Directory representation and semantics.
Buffer cache.
Memory management.
TTY and terminal architecture.
System-call behavior.
Scheduler and process organization.
Original shell.
Original command-line utilities.
Original userland programming model.
Do not replace these subsystems with modern Linux or BSD equivalents.
Permitted modifications
Changes are allowed when required for hardware support, compiler compatibility, or GUI integration.
Preferred order:
Add a new driver.
Add a new source file.
Add an adapter.
Add a compatibility layer.
Add a small, isolated modification to an existing subsystem.
Modify an original implementation only when the previous options are insufficient.
Every significant modification to historical kernel or userland behavior must be documented.
Historical change record
Create HISTORICAL_CHANGES.md.
For every changed historical file, record:
Original file and upstream revision.
Changed functions.
Exact reason for the change.
Whether the change is mechanical or behavioral.
Original behavior.
New behavior.
Why a separate adapter was insufficient.
Tests performed.
Regression results.
Keep original source snapshots or a clean upstream Git reference so that changes can be reviewed and reversed.
Never silently replace historical code.

7. Modern C compatibility and source modernization
Important: Modernize the C syntax so Clang and modern toolchains can compile the project reliably. Preserve the original algorithms and behavior.
Historical V7 code uses old C conventions. Some functions use K&R-style definitions, implicit int, old declarations, or other syntax that modern C compilers may reject.
Do not leave the entire project dependent on obsolete compiler extensions.
The target for modernized code is C11.
7.1 Required modernization
Convert old-style function definitions to ANSI C function definitions.
Example:
Historical style:
main()
{
    ...
}
Modern style for a normal hosted-style user program:
int main(void)
{
    ...
    return 0;
}
For a program that receives command-line arguments:
int main(int argc, char **argv)
{
    ...
    return 0;
}
Use the correct signature for the actual program. Do not force every main function to have identical arguments.
Convert old-style parameter declarations.
Historical style:
copy(a, b)
char *a;
char *b;
{
    ...
}
Modern style:
int copy(const char *a, const char *b)
{
    ...
}
Only add const when the function does not modify the referenced data.
7.2 Modernization rules
Add explicit return types.
Add correct parameter types.
Add function prototypes.
Use void for functions with no parameters.
Replace implicit declarations with proper declarations.
Correct missing return statements.
Correct incompatible pointer declarations.
Make integer conversions explicit where required.
Resolve modern compiler errors.
Resolve undefined behavior where a change is necessary for correctness.
Preserve original algorithms, data structures, control flow and system-call semantics.
Do not perform unrelated refactoring.
Do not change the behavior of utilities simply to make them look modern.
Do not introduce unnecessary C++ features or dependencies.
7.3 Special rule for main()
Do not blindly change every function named main to int main(void).
For ordinary user programs, use:
int main(void)
or:
int main(int argc, char **argv)
according to the program's actual interface.
For the kernel, boot code, standalone programs, or freestanding entry points, inspect the actual entry mechanism first.
A freestanding kernel entry point is not automatically a hosted C main() function. Keep the architecture-specific entry point and C startup contract correct.
7.4 Preserve the original source
Maintain two clearly distinguishable layers:
vendor/ or an equivalent pristine upstream source snapshot.
kernel/ and user/ containing the buildable, modernized ReUnix source.
Use version-controlled patches or a clearly documented downstream source tree.
Every modernization change must be reviewable against the original.
Do not overwrite the only copy of historical source.
7.5 Compiler policy
Use C11 for modernized code and all new code.
Use appropriate freestanding compiler options for the kernel. Use the correct target triple for IA-32.
Do not apply hosted-library assumptions to freestanding kernel code.
Use strict warnings for new ReUnix code. Aim for warning-free modernized code.
For historical code, establish a baseline warning report, fix warnings systematically, and use narrowly scoped compatibility flags only when a warning cannot be resolved without changing historical behavior.
Do not hide large warning classes globally.
Use -Werror for new code and for source groups that have reached a clean warning baseline.
The build must fail on new compiler errors and unintended warnings.
7.6 Modernization verification
For each modernized source group:
Compare the changed source with upstream.
Confirm that the changes are mechanical or technically justified.
Compile it using the selected Clang version.
Run its original tests or behavioral checks.
Compare command-line behavior with the baseline.
Record the result.
The goal is modern C compatibility, not a rewrite of Unix V7.

8. Core architecture
Use this general architecture:
+----------------------------------------------+
|                 ReUnixUI                      |
|                                              |
| Desktop | Panels | Menus | Icons | Windows   |
+----------------------------------------------+
|                                              |
| Graphical File Manager | Terminal | Launcher |
|                                              |
+----------------------------------------------+
|                                              |
| Existing V7 Userland                         |
|                                              |
| sh | ls | cp | mv | rm | mkdir | vi | ed     |
| Other original V7 programs and utilities     |
+----------------------------------------------+
|                                              |
| V7 Kernel                                    |
|                                              |
| Processes | Filesystem | TTY | Memory | I/O  |
+----------------------------------------------+
|                                              |
| IA-32 Hardware and New Drivers               |
+----------------------------------------------+
The graphical environment must use the original V7 facilities wherever possible.
Do not create replacements for existing utilities unless there is a demonstrated technical requirement.

9. GUI over existing V7 userland
This is a core project requirement.
ReUnixUI is a graphical frontend for the existing Unix environment. It is not a replacement userland.
Existing commands and programs must remain usable from the terminal and through GUI workflows.
Existing programs to preserve
At minimum, inspect and preserve the available original programs, including:
sh
ls
cat
cp
mv
rm
mkdir
rmdir
vi
ed
grep
find, if present
Other available V7 utilities
Do not assume every listed command exists in the selected source tree. Inspect the actual userland and document the available programs.
Reuse policy
Use original sh for command interpretation.
Use original ls as the command-line directory listing tool.
Use original cp, mv, rm and mkdir for file operations where practical.
Use original vi or ed for text editing.
Use original cat, grep and other tools where appropriate.
Keep all original commands accessible through the terminal.
Do not write a new shell simply to support a graphical terminal.
Do not write a new command-line file manager.
Do not create replacement implementations of standard V7 utilities merely because the GUI needs buttons.
Important distinction
ls is a directory-listing utility, not a graphical file manager.
sh is a command interpreter, not a graphical desktop shell.
ReUnixUI must provide graphical interfaces for these existing facilities.

10. Graphical file manager
Create a graphical file manager as part of ReUnixUI.
Suggested source:
gui/fileman.c
gui/fileman.h
It must provide:
Directory browsing.
File and directory icons.
List and icon views.
Current path display.
Parent directory navigation.
Home directory navigation where supported.
Refresh.
File selection.
Multiple selection if practical.
File properties.
Rename.
Copy.
Move.
Delete.
Create directory.
Open file.
Open directory.
Basic sorting.
File permissions display where practical.
File manager implementation policy
The file manager must use the actual V7 filesystem and userland interfaces.
First inspect which directory APIs are available.
Do not assume opendir() and readdir() exist.
Do not assume modern POSIX APIs are available.
If a directory-reading interface is unavailable, implement a small compatibility layer using the real V7 directory and filesystem interfaces.
The file manager must not parse formatted ls output as its primary filesystem API.
It may launch existing V7 utilities for operations such as copy, move, removal and directory creation when that is the most reliable way to preserve original semantics.
Where practical, invoke the existing programs using the real V7 process model.
Preserve:
File ownership semantics where supported.
File permissions.
Directory semantics.
Existing filesystem behavior.
Error reporting.
Double-clicking a text file may launch the existing V7 editor, such as vi, in a graphical terminal window.
Do not build a new text editor unless a separate requirement justifies it.

11. Graphical terminal
Create a graphical terminal emulator.
Suggested source:
gui/terminal.c
gui/terminal.h
The terminal must display an interactive session using the existing V7 shell.
Expected behavior:
User opens a terminal window.
ReUnixUI creates or allocates a terminal session using supported V7 facilities.
The existing /bin/sh is started.
Shell output is displayed in the terminal window.
Keyboard input is delivered to the shell.
The shell executes original V7 commands.
Output is displayed correctly.
The user can open multiple independent terminal sessions where supported.
Example:
dmr@ReUnix:~$ ls
dmr@ReUnix:~$ vi notes.txt
dmr@ReUnix:~$ cp notes.txt backup.txt
The shell itself must remain the original V7 sh.
Terminal compatibility
Do not assume that V7 provides modern pseudoterminals or a forkpty() implementation.
Inspect the actual TTY implementation.
Use an existing terminal or TTY mechanism if possible.
If the original implementation cannot support multiple graphical terminal sessions, design the smallest justified extension.
Do not introduce a complete modern PTY subsystem without proving it is necessary.
Keep terminal input, output, process lifetime and window lifetime correctly synchronized.

12. Desktop environment
Create ReUnixUI as a new graphical desktop environment.
Suggested source files:
gui/main.c
gui/server.c
gui/compositor.c
gui/wm.c
gui/de.c
gui/fileman.c
gui/terminal.c
gui/launcher.c
gui/fb_backend.c
gui/input.c
gui/font.c
gui/wallpaper.c
gui/events.c
The exact architecture may be simplified if the V7 process and memory model requires it.
Desktop features
Wallpaper.
Desktop background.
Draggable icons.
Top panel.
Application menu.
Window management.
Taskbar or window list.
Clock, if a usable time source exists.
File manager.
Terminal launcher.
Settings window.
Exit and reboot actions where supported.
Desktop icons
Provide icons for:
File Manager.
Terminal.
Text Editor.
System Information.
Applications.
Settings.
Icons must launch actual programs or graphical frontends.
Do not create decorative icons that do not work.
Menus
Provide:
File.
Edit.
View.
Applications.
Settings.
Help.
Exit.
Only show actions that have working implementations.

13. Window manager
Create a lightweight window manager.
Suggested source:
gui/wm.c
gui/wm.h
Support:
Window creation.
Window closing.
Window movement.
Window resizing where practical.
Minimize.
Maximize.
Focus.
Window stacking.
Title bars.
Window borders.
Keyboard focus.
Taskbar integration.
Start with a fixed, bounded number of windows if dynamic allocation is too risky.
Ensure that closing a window correctly handles its associated process.
Do not leave orphaned child processes.
Do not assume modern shared-memory APIs exist.

14. Graphics and display driver
Add the minimum hardware support required by ReUnixUI.
Suggested files:
kernel/fb.c
kernel/fb.h
kernel/dev_fb.c
Use a framebuffer interface supported by the selected bootloader or graphics hardware.
Do not hardcode an assumed physical framebuffer address.
Obtain and validate the actual framebuffer address, dimensions, pitch and pixel format.
Support a practical initial resolution, such as 1024x768 at 32 bits per pixel, when the emulated hardware and boot environment provide it.
The driver must validate all drawing operations.
Keep serial output available for diagnostics.
Device interface
A device interface such as /dev/fb0 may be introduced if it fits the actual V7 device framework.
Do not assume modern ioctl, mmap or device APIs exist.
Inspect the existing device-driver architecture first.
Prefer a simple, documented interface.

15. Keyboard and mouse
Add keyboard and mouse support.
Suggested files:
kernel/keyboard.c
kernel/keyboard.h
kernel/mouse.c
kernel/mouse.h
gui/input.c
Requirements:
Keyboard input.
Mouse movement.
Left and right buttons.
Cursor rendering.
Window interaction.
Menu interaction.
Text input.
Focus-aware keyboard routing.
Use the existing V7 input and TTY mechanisms where possible.
For new drivers, integrate through the real device framework.
Do not assume that /dev/kbd or /dev/mouse already exists.
Do not assume that PS/2 hardware is available on every future target. The initial requirement is to work in the documented QEMU configuration.

16. GUI toolkit and libraries
Prefer lightweight C libraries.
Potential components:
Nuklear: https://github.com/Immediate-Mode-UI/Nuklear
stb_truetype: https://github.com/nothings/stb
stb_image: https://github.com/nothings/stb
uthash: https://github.com/troydhanson/uthash
klib: https://github.com/WangYicheng/klib
Use only libraries that are compatible with the selected compiler, architecture, runtime and licensing requirements.
Do not assume that a library works on V7 merely because it is written in C.
Check its dependencies on:
Standard library functions.
Memory allocation.
File operations.
Math functions.
System calls.
Compiler extensions.
Integer and pointer sizes.
Port only the necessary compatibility layer.
Do not import large frameworks unnecessarily.
Pin exact upstream revisions and record license texts in THIRD_PARTY.md.
Do not silently modify third-party library code.

17. Memory and process management
The initial GUI can use one main desktop process if this is the most practical design for V7.
However, applications launched from the desktop should retain the original V7 process model wherever possible.
Use:
fork()
exec()
wait()
exit()
Use V7 memory allocation mechanisms.
Do not assume:
mmap()
shmget()
shmat()
Modern shared-memory facilities.
Modern dynamic linking.

