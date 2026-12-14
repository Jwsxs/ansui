#ifndef ANSUI_INTERNALS_H
#define ANSUI_INTERNALS_H

#include "../ansui_init.h"

#include <stdint.h>
#include <time.h>

/*
llibrary-wide internal only: applications must not rely on these symbols.
agrupar em um struct de contexto para multiplos terminais/backend independente
*/
extern struct winsize _iws;
extern int _ifd;
extern int8_t _idebugMode;
extern int8_t _iinitialized;
extern int8_t _iinputMode;
extern int8_t _ialtScreen;
extern struct timespec _ilastTick;
extern ANSUI_BACKEND_TYPE _ibackend_type;

// escreve os bytes pro terminal. 0 ou -1
int _iwriteAll(const void *buf, size_t len);

// reseta _iws do terminal, se for inicializado
void _irefreshTermSize(void);

#endif /* ANSUI_INTERNALS_H */
