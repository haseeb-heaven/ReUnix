/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_GDK_KEYSYMS_H
#define _TRUEUNIX_GDK_KEYSYMS_H

/* Common keysyms (values match X11 keysym definitions). */
#define GDK_KEY_VoidSymbol 0xffffff
#define GDK_KEY_BackSpace 0xff08
#define GDK_KEY_Tab 0xff09
#define GDK_KEY_Return 0xff0d
#define GDK_KEY_Escape 0xff1b
#define GDK_KEY_Delete 0xffff
#define GDK_KEY_Home 0xff50
#define GDK_KEY_Left 0xff51
#define GDK_KEY_Up 0xff52
#define GDK_KEY_Right 0xff53
#define GDK_KEY_Down 0xff54
#define GDK_KEY_Page_Up 0xff55
#define GDK_KEY_Page_Down 0xff56
#define GDK_KEY_End 0xff57
#define GDK_KEY_KP_Home 0xff95
#define GDK_KEY_KP_Left 0xff96
#define GDK_KEY_KP_Up 0xff97
#define GDK_KEY_KP_Right 0xff98
#define GDK_KEY_KP_Down 0xff99
#define GDK_KEY_F1 0xffbe
#define GDK_KEY_space 0x0020
#define GDK_KEY_plus 0x002b
#define GDK_KEY_minus 0x002d
#define GDK_KEY_0 0x0030
#define GDK_KEY_1 0x0031
#define GDK_KEY_2 0x0032
#define GDK_KEY_3 0x0033
#define GDK_KEY_4 0x0034
#define GDK_KEY_5 0x0035
#define GDK_KEY_6 0x0036
#define GDK_KEY_7 0x0037
#define GDK_KEY_8 0x0038
#define GDK_KEY_9 0x0039
#define GDK_KEY_a 0x0061
#define GDK_KEY_c 0x0063
#define GDK_KEY_v 0x0076
#define GDK_KEY_x 0x0078

#define GDK_ShiftMask   (1 << 0)
#define GDK_LockMask    (1 << 1)
#define GDK_ControlMask (1 << 2)
#define GDK_Mod1Mask    (1 << 3)
#define GDK_Mod2Mask    (1 << 4)
#define GDK_Button1Mask (1 << 8)
#define GDK_Button2Mask (1 << 9)
#define GDK_Button3Mask (1 << 10)

#endif
