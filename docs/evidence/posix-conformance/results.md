# ReUnix Conformance Test Results

Engineering test-suite measurement only; not an official Open Group certification result.

| Field | Value |
| --- | --- |
| commit | 0cba1c3ca8bab76a345c75415a0af1f6f6ffd78d |
| image | build-x86/reunix-0.0.4-x86.img |
| image_sha256 | fe1094acd5fdfa74bfe1fee38bdab9417f9a1a9fa4fbff153b890630d82e0ece |
| qemu | QEMU emulator version 11.2.0 |
| target | ReUnix IA-32 V7 guest (QEMU pc, 1024 MiB, headless serial) |
| suite | tests/conformance (reunix-conformance-1) |

## Summary

| Status | Count |
| --- | --- |
| PASS | 85 |
| FAIL | 18 |
| UNSUPPORTED | 24 |
| NOT_RUN | 0 |
| Total | 127 |

Pass rate: 85/127 (66.93%) of executed and build-classified checks.

## By category

| Category | PASS | FAIL | UNSUPPORTED | NOT_RUN |
| --- | --- | --- | --- | --- |
| applications | 1 | 0 | 0 | 0 |
| filesystem | 3 | 3 | 5 | 0 |
| historical | 10 | 0 | 0 | 0 |
| ipc | 3 | 1 | 2 | 0 |
| memory | 4 | 0 | 1 | 0 |
| networking | 3 | 0 | 1 | 0 |
| process | 5 | 0 | 3 | 0 |
| shell | 17 | 11 | 0 | 0 |
| sus | 3 | 1 | 2 | 0 |
| terminal | 1 | 0 | 3 | 0 |
| threads | 3 | 0 | 2 | 0 |
| utilities | 32 | 2 | 4 | 0 |
| xsi | 0 | 0 | 1 | 0 |

## Results

| Test | Category | Status | Detail |
| --- | --- | --- | --- |
| filesystem.fcntl_lock | filesystem | UNSUPPORTED | tests/conformance/cases/filesystem/fcntl_lock.c:8:18: error: variable has incomplete type 'struct flock' |
| filesystem.fifo | filesystem | UNSUPPORTED | tests/conformance/cases/filesystem/fifo.c:10:16: error: call to undeclared function 'mkfifo'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-d |
| filesystem.hardlink | filesystem | UNSUPPORTED | tests/conformance/cases/filesystem/hardlink.c:19:16: error: call to undeclared function 'link'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function |
| filesystem.rmdir_getcwd | filesystem | UNSUPPORTED | tests/conformance/cases/filesystem/rmdir_getcwd.c:11:16: error: call to undeclared function 'getcwd'; ISO C99 and later do not support implicit function declarations [-Wimplicit-fu |
| filesystem.symlink | filesystem | UNSUPPORTED | tests/conformance/cases/filesystem/symlink.c:12:16: error: call to undeclared function 'symlink'; ISO C99 and later do not support implicit function declarations [-Wimplicit-functi |
| ipc.select_compat | ipc | UNSUPPORTED | tests/conformance/cases/ipc/select_compat.c:3:10: fatal error: 'sys/select.h' file not found |
| ipc.sysv_ipc | ipc | UNSUPPORTED | tests/conformance/cases/ipc/sysv_ipc.c:3:10: fatal error: 'sys/ipc.h' file not found |
| memory.sysv_shm | memory | UNSUPPORTED | tests/conformance/cases/memory/sysv_shm.c:3:10: fatal error: 'sys/ipc.h' file not found |
| networking.getaddrinfo | networking | UNSUPPORTED | tests/conformance/cases/networking/getaddrinfo.c:5:10: fatal error: 'netdb.h' file not found |
| process.env_mutation | process | UNSUPPORTED | tests/conformance/cases/process/env_mutation.c:7:16: error: call to undeclared function 'setenv'; ISO C99 and later do not support implicit function declarations [-Wimplicit-functi |
| process.pgroups_sessions | process | UNSUPPORTED | tests/conformance/cases/process/pgroups_sessions.c:7:15: error: call to undeclared function 'getpgrp'; ISO C99 and later do not support implicit function declarations [-Wimplicit-f |
| process.signal_api | process | UNSUPPORTED | tests/conformance/cases/process/signal_api.c:10:22: error: variable has incomplete type 'struct sigaction' |
| sus.realtime | sus | UNSUPPORTED | tests/conformance/cases/sus/realtime.c:8:16: error: call to undeclared function 'clock_gettime'; ISO C99 and later do not support implicit function declarations [-Wimplicit-functio |
| sus.wide_char | sus | UNSUPPORTED | tests/conformance/cases/sus/wide_char.c:3:10: fatal error: 'wchar.h' file not found |
| terminal.job_control | terminal | UNSUPPORTED | tests/conformance/cases/terminal/job_control.c:3:10: fatal error: 'termios.h' file not found |
| terminal.posix_openpt | terminal | UNSUPPORTED | tests/conformance/cases/terminal/posix_openpt.c:8:13: error: call to undeclared function 'posix_openpt'; ISO C99 and later do not support implicit function declarations [-Wimplicit |
| terminal.termios_api | terminal | UNSUPPORTED | tests/conformance/cases/terminal/termios_api.c:3:10: fatal error: 'termios.h' file not found |
| threads.pthread_create | threads | UNSUPPORTED | tests/conformance/cases/threads/pthread_create.c:12:5: error: use of undeclared identifier 'pthread_t' |
| threads.rwlock | threads | UNSUPPORTED | tests/conformance/cases/threads/rwlock.c:7:5: error: unknown type name 'pthread_rwlock_t'; did you mean 'pthread_cond_t'? |
| xsi.xsi_headers | xsi | UNSUPPORTED | tests/conformance/cases/xsi/xsi_headers.c:3:10: fatal error: 'sys/ipc.h' file not found |
| applications.conf_wc | applications | PASS | binary exit 0 |
| filesystem.chmod_stat | filesystem | PASS | binary exit 0 |
| filesystem.dir_ops | filesystem | FAIL | FAIL opendir . (errno=2) |
| filesystem.dup2 | filesystem | FAIL | FAIL dup2 to fd 9 (errno=9) |
| filesystem.file_io | filesystem | PASS | binary exit 0 |
| filesystem.path_semantics | filesystem | FAIL | FAIL path with /./ resolves (errno=2) |
| filesystem.stat_fstat | filesystem | PASS | binary exit 0 |
| ipc.pipe_io | ipc | PASS | binary exit 0 |
| ipc.poll_semantics | ipc | FAIL | FAIL poll zero timeout with no data -> 0 (errno=0) |
| ipc.unix_bind_connect | ipc | PASS | binary exit 0 |
| ipc.unix_socketpair | ipc | PASS | binary exit 0 |
| memory.malloc_basic | memory | PASS | binary exit 0 |
| memory.mmap_anon | memory | PASS | binary exit 0 |
| memory.mprotect | memory | PASS | binary exit 0 |
| memory.shared_mmap | memory | PASS | binary exit 0 |
| networking.inet_addr | networking | PASS | binary exit 0 |
| networking.tcp_loopback | networking | PASS | binary exit 0 |
| networking.udp_loopback | networking | PASS | binary exit 0 |
| process.env_getenv | process | PASS | binary exit 0 |
| process.execve | process | PASS | binary exit 0 |
| process.fd_inherit | process | PASS | binary exit 0 |
| process.fork_wait | process | PASS | binary exit 0 |
| process.kill_signal | process | PASS | binary exit 0 |
| sus.c99_stdint | sus | PASS | binary exit 0 |
| sus.dlopen | sus | PASS | binary exit 0 |
| sus.locale | sus | FAIL | FAIL unsupported locale returns NULL (errno=0) |
| sus.unistd_access | sus | PASS | binary exit 0 |
| terminal.pty_devices | terminal | PASS | binary exit 0 |
| threads.condvar | threads | PASS | binary exit 0 |
| threads.mutex | threads | PASS | binary exit 0 |
| threads.tls | threads | PASS | binary exit 0 |
| shell.backtick_substitution | shell | PASS |  |
| shell.dollar_paren_substitution | shell | FAIL |  |
| shell.arithmetic_expansion | shell | FAIL |  |
| shell.parameter_default | shell | FAIL |  |
| shell.parameter_length | shell | FAIL |  |
| shell.parameter_strip_prefix | shell | FAIL |  |
| shell.parameter_strip_suffix | shell | FAIL |  |
| shell.positional_params | shell | FAIL |  |
| shell.functions | shell | FAIL |  |
| shell.case_statement | shell | PASS |  |
| shell.while_loop | shell | PASS |  |
| shell.set_e | shell | PASS |  |
| shell.read_builtin | shell | PASS |  |
| shell.redirection | shell | PASS |  |
| shell.trap_exit | shell | PASS |  |
| shell.export_env | shell | PASS |  |
| shell.command_builtin | shell | FAIL |  |
| shell.dot_source | shell | PASS |  |
| shell.exit_status | shell | PASS |  |
| shell.false_exit | shell | PASS |  |
| shell.quoting | shell | PASS |  |
| shell.printf_builtin | shell | PASS |  |
| shell.test_builtin | shell | PASS |  |
| shell.heredoc | shell | PASS |  |
| shell.pipeline_status | shell | FAIL |  |
| shell.umask_builtin | shell | PASS |  |
| shell.special_params | shell | PASS |  |
| shell.noclobber | shell | FAIL |  |
| utilities.cat | utilities | PASS |  |
| utilities.cp | utilities | PASS |  |
| utilities.mv | utilities | PASS |  |
| utilities.rm | utilities | PASS |  |
| utilities.mkdir_rmdir | utilities | PASS |  |
| utilities.ln | utilities | PASS |  |
| utilities.chmod | utilities | PASS |  |
| utilities.expr | utilities | PASS |  |
| utilities.wc | utilities | PASS |  |
| utilities.head | utilities | PASS |  |
| utilities.tail | utilities | PASS |  |
| utilities.sort | utilities | PASS |  |
| utilities.uniq | utilities | PASS |  |
| utilities.tr | utilities | PASS |  |
| utilities.cut | utilities | PASS |  |
| utilities.paste | utilities | PASS |  |
| utilities.sed | utilities | PASS |  |
| utilities.grep_basic | utilities | PASS |  |
| utilities.grep_extended | utilities | FAIL |  |
| utilities.find | utilities | PASS |  |
| utilities.xargs | utilities | PASS |  |
| utilities.basename | utilities | PASS |  |
| utilities.dirname | utilities | PASS |  |
| utilities.date | utilities | PASS |  |
| utilities.pwd | utilities | PASS |  |
| utilities.id | utilities | PASS |  |
| utilities.getconf | utilities | UNSUPPORTED |  |
| utilities.locale | utilities | UNSUPPORTED |  |
| utilities.mkfifo | utilities | UNSUPPORTED |  |
| utilities.tee | utilities | PASS |  |
| utilities.touch | utilities | PASS |  |
| utilities.printf | utilities | PASS |  |
| utilities.awk | utilities | PASS |  |
| utilities.cmp | utilities | PASS |  |
| utilities.diff | utilities | PASS |  |
| utilities.od | utilities | FAIL |  |
| utilities.sleep | utilities | PASS |  |
| utilities.env | utilities | UNSUPPORTED |  |
| historical.v7_sh | historical | PASS |  |
| historical.v7_ed | historical | PASS |  |
| historical.v7_sort | historical | PASS |  |
| historical.v7_grep | historical | PASS |  |
| historical.v7_sed | historical | PASS |  |
| historical.v7_awk | historical | PASS |  |
| historical.v7_cc | historical | PASS |  |
| historical.v7_make | historical | PASS |  |
| historical.v7_ar | historical | PASS |  |
| historical.v7_csh | historical | PASS |  |
