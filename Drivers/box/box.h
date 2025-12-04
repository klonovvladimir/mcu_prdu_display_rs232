#ifndef BOX_H
#define BOX_H

#include "stdbool.h"

void
box_Init( void );
void 
box_UpdateState( void );

void
boxOpenedCallback( void );

void 
boxClosedCallback( void );

bool
box_IsOpened( void );


#endif
