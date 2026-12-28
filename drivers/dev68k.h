/*
 * dev68k.h - the 68k jump table of a native device (CLT_Vector68K).
 *
 * Included by each driver's glue file after its devOpen, devClose,
 * devBeginIO and devAbortIO. It defines devVectors68K.
 *
 * exec builds the 68k entries of a library from this table (offsets -6,
 * -12, ... -36; -1 ends it). Each entry has to be a struct EmuTrap
 * (exec/emulation.h): the emulator then calls a native function with the
 * 68k register array. A plain native function there is called with that
 * array as its "Interface *" and crashes; so does a 68k jsr -30(a6) when
 * the device gives no table at all. The SDK's reference is
 * Documentation/Tools/FDTrans/devStdVec.c.
 *
 * 68k programs that call OpenDevice, DoIO, SendIO and AbortIO never get
 * here: exec calls the native interface for them. The table is for code
 * that jumps through the device base itself, as amiga.lib's BeginIO() and
 * 68k filesystems and network stacks do (Open -6: D0 unit, D1 flags,
 * A1 request; Close -12, BeginIO -30 and AbortIO -36: A1 request; A6 is
 * the device base in each).
 *
 * testprogs: m68kdev (kept outside this repository) runs these entries from real 68k
 * code.
 */

#ifndef DEV68K_H
#define DEV68K_H

#include <exec/emulation.h>
#include <exec/interfaces.h>
#include <exec/libraries.h>

static struct Interface *dev68k_iface(uint32 *regs)
{
    struct Library *base = (struct Library *)regs[REG68K_A6 / 4];
    struct ExtendedLibrary *ext =
        (struct ExtendedLibrary *)((uint32)base + base->lib_PosSize);

    return ext->IDevice ? (struct Interface *)ext->IDevice
                        : (struct Interface *)ext->ILibrary;
}

static uint32 dev68k_Open(uint32 *regs)
{
    return (uint32)devOpen(dev68k_iface(regs),
                           (struct IORequest *)regs[REG68K_A1 / 4],
                           regs[REG68K_D0 / 4], regs[REG68K_D1 / 4]);
}

static uint32 dev68k_Close(uint32 *regs)
{
    return (uint32)devClose(dev68k_iface(regs),
                            (struct IORequest *)regs[REG68K_A1 / 4]);
}

/* Expunge and the reserved entry: nothing for 68k code to call. */
static uint32 dev68k_Null(uint32 *regs __attribute__((unused)))
{
    return 0;
}

static uint32 dev68k_BeginIO(uint32 *regs)
{
    devBeginIO(dev68k_iface(regs), (struct IORequest *)regs[REG68K_A1 / 4]);
    return 0;
}

static uint32 dev68k_AbortIO(uint32 *regs)
{
    devAbortIO(dev68k_iface(regs), (struct IORequest *)regs[REG68K_A1 / 4]);
    return 0;
}

static struct EmuTrap dev68k_trapOpen    = { TRAPINST, TRAPTYPE, dev68k_Open };
static struct EmuTrap dev68k_trapClose   = { TRAPINST, TRAPTYPE, dev68k_Close };
static struct EmuTrap dev68k_trapNull    = { TRAPINST, TRAPTYPE, dev68k_Null };
static struct EmuTrap dev68k_trapBeginIO = { TRAPINST, TRAPTYPE, dev68k_BeginIO };
static struct EmuTrap dev68k_trapAbortIO = { TRAPINST, TRAPTYPE, dev68k_AbortIO };

static APTR devVectors68K[] = {
    (APTR)&dev68k_trapOpen,     /* -6  */
    (APTR)&dev68k_trapClose,    /* -12 */
    (APTR)&dev68k_trapNull,     /* -18 Expunge */
    (APTR)&dev68k_trapNull,     /* -24 reserved */
    (APTR)&dev68k_trapBeginIO,  /* -30 */
    (APTR)&dev68k_trapAbortIO,  /* -36 */
    (APTR)-1,
};

#endif /* DEV68K_H */
