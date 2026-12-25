/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <signal.h>

static volatile int got = 0;
static void handler(int sig) { (void)sig; got = 1; }

int main(void)
{
    struct sigaction sa;
    sigset_t set;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handler;
    sigemptyset(&set);
    CONF_CHECK(sigaction(SIGUSR1, &sa, NULL) == 0, "sigaction");
    CONF_CHECK(raise(SIGUSR1) == 0 && got == 1, "raise invokes handler");
    CONF_CHECK(sigprocmask(SIG_BLOCK, &set, NULL) == 0, "sigprocmask");
    return conf_finish();
}
