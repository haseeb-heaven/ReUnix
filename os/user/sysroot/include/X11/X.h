/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_X11_X_H
#define _TRUEUNIX_X11_X_H

#include <stdint.h>

typedef uint32_t XID;
typedef XID Window;
typedef XID Drawable;
typedef XID Font;
typedef XID Pixmap;
typedef XID Cursor;
typedef XID Colormap;
typedef XID Atom;
typedef uint32_t Time;
typedef int Bool;

#ifndef True
#define True 1
#endif
#ifndef False
#define False 0
#endif
#ifndef None
#define None 0L
#endif

#define NoEventMask            0L
#define KeyPressMask           (1L << 0)
#define KeyReleaseMask         (1L << 1)
#define ButtonPressMask        (1L << 2)
#define ButtonReleaseMask      (1L << 3)
#define EnterWindowMask        (1L << 4)
#define LeaveWindowMask        (1L << 5)
#define PointerMotionMask      (1L << 6)
#define ExposureMask           (1L << 15)
#define StructureNotifyMask    (1L << 17)

#define KeyPress         2
#define KeyRelease       3
#define ButtonPress      4
#define ButtonRelease    5
#define MotionNotify     6
#define Expose           12
#define ConfigureNotify  22
#define ClientMessage    33

#define Button1 1
#define Button2 2
#define Button3 3

#define InputOutput 1
#define InputOnly   2

#define CopyFromParent 0L

#define PropModeReplace 0
#define PropModePrepend 1
#define PropModeAppend  2

#define AnyPropertyType 0L
#define Success 0
#define BadRequest 1

#define RetainPermanent 1
#define RetainTemporary 2

#define PointerRoot 1L

#endif
