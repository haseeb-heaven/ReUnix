/* ReUnix project code; not part of original Research Unix V7. */

#include <assert.h>
#include <stdio.h>

#include "network.h"

int main(void)
{
    umon_network_state net;

    umon_network_init(&net);
    assert(umon_network_update(&net, 1000U));
    assert(net.history.count == 1);
    if (!net.available) {
        assert(net.status_note[0] != '\0');
    }

    printf("umonitor test_network passed (available=%d, ifaces=%d)\n",
           net.available ? 1 : 0, net.count);
    return 0;
}
