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

#ifndef _NW_INTERNAL_CONTENT_CONTEXT_H_
#define _NW_INTERNAL_CONTENT_CONTEXT_H_

#include <nw/base.h>
#include <nw/content_context.h>

@interface _NW_CONCRETE(nw_content_context) {
@public
	char *identifier;
	bool is_final;
	bool is_shared; // one of the default contexts, which do not take metadata
	NSMutableArray *metadata; // one object per protocol
}

@end

#endif // _NW_INTERNAL_CONTENT_CONTEXT_H_
