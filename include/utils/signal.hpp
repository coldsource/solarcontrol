/*
 * This file is part of SolarControl
 *
 * SolarControl is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * SolarControl is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with SolarControl. If not, see <http://www.gnu.org/licenses/>.
 *
 * Author: Thibault Kummer <bob@coldsource.net>
 */

#ifndef __TOOLS_SIGNAL_HPP__
#define __TOOLS_SIGNAL_HPP__

namespace utils {

// Block termination signals. Must be called before any thread is created :
// threads inherit the signal mask, so no thread will ever be interrupted
// by these signals. Signals are then consumed synchronously in main thread
// by wait_termination_signal()
void block_termination_signals(void);

// Synchronously wait for SIGINT or SIGTERM and return the signal received.
// No signal handler is involved, the signal is consumed by sigwait()
int wait_termination_signal(void);

}

#endif
