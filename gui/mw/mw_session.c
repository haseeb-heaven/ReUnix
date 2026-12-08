/* ReUnix project code; not part of original Research Unix V7.
 *
 * Microwindows session entry point.  The upstream mwin demo provides
 * WinMain(); this file only wires the V7 framebuffer and input devices
 * into the Microwindows message loop before the demo starts.
 */

#include <windows.h>

#include "mw/mw_v7host.h"

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    if (!mw_v7host_start())
        return 1;
    return WinMain(NULL, NULL, NULL, SW_SHOWNORMAL);
}
