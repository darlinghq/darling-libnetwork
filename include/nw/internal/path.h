/*
 This file is part of Darling.

 Copyright (C) 2020 Lubos Dolezel

 Darling is free software: you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation, either version 3 of the License, or
 (at your option) any later version.

 Darling is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

 You should have received a copy of the GNU General Public License
 along with Darling.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef _NW_INTERNAL_PATH_H_
#define _NW_INTERNAL_PATH_H_

#include <nw/base.h>
#include <nw/path.h>

// The interfaces a snapshot reports, in getifaddrs() order. The monitor creates
// at most this many; a machine with more network interfaces reports the first
// ones.
#define NW_PATH_MAX_INTERFACES 32

@interface _NW_CONCRETE(nw_path) {
	@public
	nw_path_status_t _status;
	bool _has_ipv4;
	bool _has_ipv6;
	nw_interface_t _interfaces[NW_PATH_MAX_INTERFACES];
	int _interface_count;
}

@end

#endif // _NW_INTERNAL_PATH_H_
