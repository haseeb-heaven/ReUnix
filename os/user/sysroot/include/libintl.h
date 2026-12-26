/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_LIBINTL_H
#define _TRUEUNIX_LIBINTL_H

#define gettext(String) (String)
#define dgettext(Domain, String) (String)
#define dcgettext(Domain, String, Category) (String)
#define ngettext(Singular, Plural, N) ((N) == 1 ? (Singular) : (Plural))
#define textdomain(Domain) (Domain)
#define bindtextdomain(Domain, Dir) (Dir)
#define bind_textdomain_codeset(Domain, Codeset) (Codeset)

#define dngettext(Domain, Singular, Plural, N) ((N) == 1 ? (Singular) : (Plural))
#endif
