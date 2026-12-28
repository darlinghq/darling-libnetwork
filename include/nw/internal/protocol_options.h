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

#ifndef _NW_INTERNAL_PROTOCOL_OPTIONS_H_
#define _NW_INTERNAL_PROTOCOL_OPTIONS_H_

#include <nw/base.h>
#include <nw/protocol_options.h>

@interface _NW_CONCRETE(nw_protocol_options) {
@public
	int protocol;
	bool no_delay;
	// Set for framers only.
	nw_protocol_definition_t definition;
	NSMutableDictionary *values;
}

@end

#endif // _NW_INTERNAL_PROTOCOL_OPTIONS_H_
