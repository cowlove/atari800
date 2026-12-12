#ifndef CSIM_BUS_H_
#define CSIM_BUS_H_
/* csim bus-cycle mode (csim/a800: make BUS_CYCLE=1): the board's memory map
   (the board's core 1 loop body, main/core1.cpp) for atari800's two bus
   masters, the CPU (cpu.c) and ANTIC (antic.c).

   CSIM_BusGetByte()/CSIM_BusPutByte(): the CPU. Each access runs one bus
   cycle through the loop body (csim_board_bus_cycle()). If the board
   asserted extSel_ it handled the access from its map (base RAM, cartridge,
   extended banks, PBI ROM); otherwise atari800's own memory answers (its
   RAM, ROMs and I/O chips). The board sees every write either way, which is
   how it follows PORTB, $D1FF and $D5xx bank switches.

   CSIM_BusPeekByte(): ANTIC. The same map, the byte the next bus cycle would
   drive (csim_board_bus_peek()), with no bus cycle: ANTIC's DMA cycles
   already run as idle bus cycles at the instruction boundary (cpu.c's
   CPU_CSIM_Tick(), which keeps the board's clock), while atari800 fetches
   a line's data at once; so the board's state (bmon's rings, bank latches,
   halt_) is left alone. Else atari800's memory, without an I/O chip's read
   side effects, and the 130XE's ANTIC bank (ANTIC_xe_ptr) as atari800 does. */
#ifdef CSIM_BUS_CYCLE
#include "atari.h"
#include "antic.h"   /* ANTIC_xe_ptr */
#include "memory.h"
#include "csim_atari800.h"

static inline UBYTE CSIM_AtariGetByte(UWORD addr, int safe)
{
	return MEMORY_attrib[addr] == MEMORY_HARDWARE ? MEMORY_HwGetByte(addr, safe) : MEMORY_mem[addr];
}

static inline UBYTE CSIM_BusGetByte(UWORD addr)
{
	UBYTE data;
	if (csim_board_bus_cycle(addr, TRUE, &data))
		return data;
	return CSIM_AtariGetByte(addr, FALSE);
}

static inline void CSIM_BusPutByte(UWORD addr, UBYTE byte)
{
	if (csim_board_bus_cycle(addr, FALSE, &byte))
		return;
	if (MEMORY_attrib[addr] == MEMORY_RAM)
		MEMORY_mem[addr] = byte;
	else if (MEMORY_attrib[addr] == MEMORY_HARDWARE)
		MEMORY_HwPutByte(addr, byte);
}

static inline UBYTE CSIM_BusPeekByte(UWORD addr)
{
	UBYTE data;
	if (csim_board_bus_peek(addr, &data))
		return data;
	if (ANTIC_xe_ptr != NULL && addr < 0x8000 && addr >= 0x4000)
		return ANTIC_xe_ptr[addr - 0x4000];
	return CSIM_AtariGetByte(addr, TRUE);
}
#endif /* CSIM_BUS_CYCLE */
#endif /* CSIM_BUS_H_ */
