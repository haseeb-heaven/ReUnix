/* ReUnix project code; not part of original Research Unix V7. */

#include "monitor.h"

void umon_system_info_update(umon_sys_info *info)
{
    umon_backend_read_sys_info(info);
}
