/* Configurazione di Giac per la PicoCalc (dai define della porta KhiCAS di B. Parisse, GPL3+).
 * FXAI: SIZEOF_LONG segue il compilatore, cosi' lo stesso codice vale sul Cortex-M33 e sul PC. */
#define DEBUG_SUPPORT
#define PACKAGE "giac"
#define PACKAGE_BUGREPORT ""
#define PACKAGE_NAME "giac"
#define PACKAGE_STRING "giac 2.1.0"
#define PACKAGE_TARNAME "giac"
#define PACKAGE_VERSION "2.1.0"
#define VERSION "2.1.0"
#define SIZEOF_INT 4
#define SIZEOF_LONG __SIZEOF_LONG__
#define SIZEOF_LONG_LONG 8
#define GIAC_NO_OPTIMIZATIONS
#define HAVE_NO_HOME_DIRECTORY
#define HAVE_NO_SIGNAL_H
#define HAVE_NO_SYS_RESOURCE_WAIT_H
#define HAVE_NO_PWD_H
#define HAVE_NO_CWD
#define HAVE_SYSCONF
#ifndef HAVE_UNISTD_H
#define HAVE_UNISTD_H
#endif
#define HAVE_NO_SYS_TIMES_H
#define HAVE_LIBTOMMATH
#define USE_GMP_REPLACEMENTS
#ifndef HAVE_CONFIG_H
#define HAVE_CONFIG_H
#endif
#define NO_UNARY_FUNCTION_COMPOSE
#define STATIC_BUILTIN_LEXER_FUNCTIONS
#define IN_GIAC
#define NO_PHYSICAL_CONSTANTS
#define NO_STDEXCEPT
#define NO_TEMPLATE_MULTGCD
#define HAVE_SSTREAM
