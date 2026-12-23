#ifndef SC_SMACHINE_H
#define SC_SMACHINE_H

#define set_imask(mask) _builtin_set_imask(mask)
#define get_imask()     _builtin_get_imask()
#define set_cr(cr)      _builtin_set_cr(cr)
#define get_cr()        _builtin_get_cr()
#define set_vbr(base)   _builtin_set_vbr(base)
#define get_vbr()       _builtin_get_vbr()
#define sleep()         _builtin_sleep()

#endif
