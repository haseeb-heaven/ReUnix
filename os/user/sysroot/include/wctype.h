/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_WCTYPE_H
#define _TRUEUNIX_WCTYPE_H

#include <wchar.h>

int iswalpha(wint_t wc);
int iswdigit(wint_t wc);
int iswalnum(wint_t wc);
int iswspace(wint_t wc);
int iswupper(wint_t wc);
int iswlower(wint_t wc);

#endif
