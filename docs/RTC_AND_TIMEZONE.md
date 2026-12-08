# ReUnix CMOS RTC and Timezone Handling

## Boot-Time RTC Initialization
- `clkstart()` in `os/kernel/sys/machdep.c` programs the 8253 PIT and immediately invokes `readrtc()`.
- `readrtc()` checks CMOS status register D (`0x0d`, bit 7) for valid battery/oscillator state, waits for Update-In-Progress (`0x0a`, bit 7) to clear, performs a double-read consistency check across all time/date registers (`0x00`, `0x02`, `0x04`, `0x07`, `0x08`, `0x09`, `0x32`), and decodes both BCD and binary modes as well as 12-hour and 24-hour formats via `include/reunix/rtc_math.h`.
- On success, the kernel stores canonical **UTC** seconds in `time`, sets `reunix_rtc_valid = 1`, and logs `REUNIX_RTC_OK utc=<epoch>`.
- If the CMOS RTC is absent or returns invalid registers, `reunix_rtc_valid` remains `0` and the kernel logs `REUNIX_RTC_INVALID`; UDE displays `RTC N/A` / `CMOS RTC Unavailable` instead of fabricating a clock value.

## Timezone Configuration
- Kernel `time` is stored in canonical UTC without baking a local timezone offset into `time`.
- UDE reads the user-configurable timezone offset in minutes from `/etc/reunix_tz` (default `+330` for `UTC+05:30` IST in the India test environment), and `Unix - Calendar` allows toggling between `UTC+05:30` and `UTC` (`0`).
