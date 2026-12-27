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

#include <nw/internal/protocol_definition.h>
#include <nw/internal/stubs.h>

@implementation _NW_CONCRETE_IMPL(nw_protocol_definition)

DARLING_NW_CLASS_STUB;

- (void)dealloc {
	free(identifier);
	[start_handler release];
	[super dealloc];
}

@end

DARLING_NW_STUB(nw_protocol_definition_create);
DARLING_NW_STUB(nw_protocol_definition_create_named);
DARLING_NW_STUB(nw_protocol_definition_create_with_identifier);
DARLING_NW_STUB(nw_protocol_definition_get_identifier);
DARLING_NW_STUB(nw_protocol_definition_get_variant);
bool nw_protocol_definition_is_equal(nw_protocol_definition_t definition1, nw_protocol_definition_t definition2) {
	return definition1 != NULL && definition1 == definition2;
}
DARLING_NW_STUB(nw_protocol_definition_register);
DARLING_NW_STUB(nw_protocol_definition_set_cache_entry_deallocator);
DARLING_NW_STUB(nw_protocol_definition_set_copy_establishment_report);
DARLING_NW_STUB(nw_protocol_definition_set_copy_metadata);
DARLING_NW_STUB(nw_protocol_definition_set_custom_flow_map_key_size);
DARLING_NW_STUB(nw_protocol_definition_set_destroy);
DARLING_NW_STUB(nw_protocol_definition_set_flow_state_allocator);
DARLING_NW_STUB(nw_protocol_definition_set_globals_allocator);
DARLING_NW_STUB(nw_protocol_definition_set_handle_error);
DARLING_NW_STUB(nw_protocol_definition_set_handle_inbound);
DARLING_NW_STUB(nw_protocol_definition_set_handle_outbound);
DARLING_NW_STUB(nw_protocol_definition_set_inbound_events);
DARLING_NW_STUB(nw_protocol_definition_set_initialize);
DARLING_NW_STUB(nw_protocol_definition_set_instance_state_allocator);
DARLING_NW_STUB(nw_protocol_definition_set_link_state_update);
DARLING_NW_STUB(nw_protocol_definition_set_metadata_allocator);
DARLING_NW_STUB(nw_protocol_definition_set_metadata_copy_message_options);
DARLING_NW_STUB(nw_protocol_definition_set_metadata_copy_reply);
DARLING_NW_STUB(nw_protocol_definition_set_options_allocator);
DARLING_NW_STUB(nw_protocol_definition_set_options_equality_check);
DARLING_NW_STUB(nw_protocol_definition_set_outbound_events);
DARLING_NW_STUB(nw_protocol_definition_set_should_flush_cache_entry);
DARLING_NW_STUB(nw_protocol_definition_set_start);
DARLING_NW_STUB(nw_protocol_definition_set_stop);
DARLING_NW_STUB(nw_protocol_definition_unregister);
