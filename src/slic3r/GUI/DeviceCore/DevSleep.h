/**
 * @file DevSleep.h
 * @brief Which printer has to be disconnected before the computer sleeps.
 */

#pragma once

namespace Slic3r
{

class MachineObject;

// Only Bambu's network plug-in crashes when a LAN connection drops during sleep. A printer that still
// connects is left alone, as disconnecting it then is no safer.
bool should_disconnect_before_sleep(MachineObject& machine);

} // namespace Slic3r
