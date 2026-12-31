#ifndef SC_PAD_STATE_H
#define SC_PAD_STATE_H
/* Signed axes centered at zero. Only lite_poll reads the physical pad. */
typedef struct {
 int lx,ly,rx,ry;
 unsigned char cross,circle,square,triangle,up,right,down,left;
 unsigned char l1,r1,l2,r2,l3,r3,start,select;
} SCPad;
extern SCPad sc_pad;
#endif
