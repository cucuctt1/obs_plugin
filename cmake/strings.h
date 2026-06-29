/* Windows compatibility shim for gumbo-parser.
 * gumbo includes <strings.h> which is POSIX-only.
 * On MSVC we map the missing functions to their underscored equivalents. */
#ifndef GUMBO_STRINGS_COMPAT_H
#define GUMBO_STRINGS_COMPAT_H

#include <string.h>

#define strcasecmp  _stricmp
#define strncasecmp _strnicmp

#endif
