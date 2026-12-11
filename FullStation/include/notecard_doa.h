/*
 * ======================================================================================================================
 *  notecard_doa.h - Notecard DO Action Definations
 * ======================================================================================================================
 */
#include "features.h"
#if ENABLE_NOTECARD

/*
    At Notehub web interface
        |
        | Add a JSON Note to doaction.qi for a specific device, for example {"DO":"INFO"}
        v
    Notehub
        |
        | Synchronizes over the Notecard's network connection
        v
    Notecard — stores the incoming Note locally
        |
        | Your firmware reads it over I²C or serial
        v
    Your microcontroller — validates the command and performs the action
*/

#include <Notecard.h>

// Extern variables
void notecard_doa_check();

#endif // ENABLE_NOTECARD