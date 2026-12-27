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

#include <nw/internal/protocol_stack.h>
#include <nw/internal/stubs.h>

@implementation _NW_CONCRETE_IMPL(nw_protocol_stack)

DARLING_NW_CLASS_STUB;

- (instancetype)init {
	self = [super init];
	application = [NSMutableArray new];
	return self;
}

- (void)dealloc {
	[(id)transport release];
	[application release];
	[super dealloc];
}

@end

DARLING_NW_STUB(nw_protocol_stack_append_application_protocol);
DARLING_NW_STUB(nw_protocol_stack_copy_application_protocols);
DARLING_NW_STUB_FUNCTION(nw_protocol_options_t NW_NULLABLE, nw_protocol_stack_copy_internet_protocol, (nw_protocol_stack_t NW_NON_NULL stack));
DARLING_NW_STUB(nw_protocol_stack_create_empty);
DARLING_NW_STUB(nw_protocol_stack_includes_protocol);
DARLING_NW_STUB(nw_protocol_stack_remove_protocol);
DARLING_NW_STUB(nw_protocol_stack_set_application_protocols);
DARLING_NW_STUB(nw_protocol_stack_set_internet_protocol);

static NWConcrete_nw_protocol_stack *concrete(nw_protocol_stack_t stack) { return (NWConcrete_nw_protocol_stack *)stack; }

void nw_protocol_stack_clear_application_protocols(nw_protocol_stack_t stack) {
	[concrete(stack)->application removeAllObjects];
}

void nw_protocol_stack_prepend_application_protocol(nw_protocol_stack_t stack, nw_protocol_options_t protocol) {
	[concrete(stack)->application insertObject:(id)protocol atIndex:0];
}

void nw_protocol_stack_iterate_application_protocols(nw_protocol_stack_t stack, nw_protocol_stack_iterate_protocols_block_t iterate_block) {
	for (id protocol in concrete(stack)->application)
		iterate_block((nw_protocol_options_t)protocol);
}

nw_protocol_options_t nw_protocol_stack_copy_transport_protocol(nw_protocol_stack_t stack) {
	return (nw_protocol_options_t)[(id)concrete(stack)->transport retain];
}

void nw_protocol_stack_set_transport_protocol(nw_protocol_stack_t stack, nw_protocol_options_t protocol) {
	[(id)protocol retain];
	[(id)concrete(stack)->transport release];
	concrete(stack)->transport = protocol;
}
