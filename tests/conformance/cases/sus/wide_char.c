/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <wchar.h>
#include <wctype.h>

int main(void)
{
    wchar_t w[8];
    CONF_CHECK(wcscpy(w, L"abc") == w, "wcscpy");
    CONF_CHECK(wcslen(w) == 3, "wcslen");
    CONF_CHECK(iswalpha(L'a') != 0, "iswalpha");
    return conf_finish();
}
