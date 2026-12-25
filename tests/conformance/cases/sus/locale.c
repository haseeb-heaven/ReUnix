/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <locale.h>
#include <langinfo.h>

int main(void)
{
    char *loc = setlocale(LC_ALL, "C");
    CONF_CHECK(loc != NULL && strcmp(loc, "C") == 0, "setlocale(LC_ALL, C)");
    CONF_CHECK(setlocale(LC_ALL, "en_US.UTF-8") == NULL, "unsupported locale returns NULL");
    CONF_CHECK(nl_langinfo(CODESET) != NULL, "nl_langinfo(CODESET)");
    return conf_finish();
}
