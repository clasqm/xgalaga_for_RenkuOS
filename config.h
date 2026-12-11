/* config.h.  Generated from config.h.in by configure.  */
/* config.h.in.  Generated automatically from configure.in by autoheader.  */
/* NOSCOREHOGS limits each user to one high score in the global list */
/* #undef NOSCOREHOGS */

/* USE_REAL_NAMES enters user names from the system's user list instead of asking */
/* #undef USE_REAL_NAMES */

/* Whether to compile with sound support or not */
/* #undef SOUND */

/* Use NAS instead of a native sound driver */
/* #undef NAS_SOUND */

/* The sound device to use (E.G. /dev/dsp) */
/* #undef SOUNDDEV */

/* The directory where sound server is located */
/* #undef SOUNDSRVDIR */

//* Where to put the global high scores */
#define SCOREFILE "/usr/local/lib/xgalaga/scores"

/* The CREDITS file */
#define CREDITSFILE "/usr/local/lib/xgalaga/CREDITS"

/* Where to put the sound files */
#define SOUNDDIR "/usr/local/lib/xgalaga/sounds/"

/* Where to put the level files */
#define LEVELDIR "/usr/local/lib/xgalaga/levels/"

/* ----------------------------------------------------
 * You shouldn't have to touch anything below this line
 * ----------------------------------------------------
 */
#define IMAGEDIR "images"

/* Define to empty if the keyword does not work.  */
/* #undef const */

/* Define as the return type of signal handlers (int or void).  */
#define RETSIGTYPE void

/* Define if you have the ANSI C header files.  */
#define STDC_HEADERS 1

/* Define if you can safely include both <sys/time.h> and <time.h>.  */
#define TIME_WITH_SYS_TIME 1

/* Define if the X Window System is missing or not being used.  */
/* #undef X_DISPLAY_MISSING */

/* Define if you have the gettimeofday function.  */
#define HAVE_GETTIMEOFDAY 1

/* Define if you have the lrand48 function.  */
#define HAVE_LRAND48 1

/* Define if you have the random function.  */
#define HAVE_RANDOM 1

/* Define if you have the select function.  */
#define HAVE_SELECT 1

/* Define if you have the <fcntl.h> header file.  */
#define HAVE_FCNTL_H 1

/* Define if you have the <malloc.h> header file.  */
#define HAVE_MALLOC_H 1

/* Define if you have the <strings.h> header file.  */
#define HAVE_STRINGS_H 1

/* Define if you have the <sys/ioctl.h> header file.  */
#define HAVE_SYS_IOCTL_H 1

/* Define if you have the <sys/time.h> header file.  */
#define HAVE_SYS_TIME_H 1

/* Define if you have the <unistd.h> header file.  */
#define HAVE_UNISTD_H 1
