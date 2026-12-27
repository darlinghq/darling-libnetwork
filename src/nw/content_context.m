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

#include <nw/internal/content_context.h>
#include <nw/internal/stubs.h>
#include <string.h>
#include "darling_internal.h"

@implementation _NW_CONCRETE_IMPL(nw_content_context)

DARLING_NW_CLASS_STUB;

- (void)dealloc {
	free(identifier);
	[metadata release];
	[super dealloc];
}

@end

DARLING_NW_STUB(nw_content_context_copy_antecedent);
DARLING_NW_STUB(nw_content_context_get_expiration_milliseconds);
DARLING_NW_STUB(nw_content_context_get_relative_priority);
DARLING_NW_STUB_VOID_FUNCTION(nw_content_context_set_antecedent, (nw_content_context_t NW_NON_NULL context, nw_content_context_t NW_NULLABLE antecedent_context));
DARLING_NW_STUB_VOID_FUNCTION(nw_content_context_set_expiration_milliseconds, (nw_content_context_t NW_NON_NULL context, uint64_t expiration_milliseconds));
DARLING_NW_STUB(nw_content_context_set_packet_id);
DARLING_NW_STUB_VOID_FUNCTION(nw_content_context_set_relative_priority, (nw_content_context_t NW_NON_NULL context, double relative_priority));

nw_content_context_t darling_nw_content_context_create(const char *identifier, bool is_final) {
	NWConcrete_nw_content_context *context = [NWConcrete_nw_content_context new];
	context->identifier = strdup(identifier);
	context->is_final = is_final;
	return (nw_content_context_t)context;
}

nw_content_context_t nw_content_context_create(const char *context_identifier) {
	return darling_nw_content_context_create(context_identifier, false);
}

nw_protocol_metadata_t nw_content_context_copy_protocol_metadata(nw_content_context_t context, nw_protocol_definition_t protocol) {
	for (id metadata in ((NWConcrete_nw_content_context *)context)->metadata) {
		nw_protocol_definition_t definition = nw_protocol_metadata_copy_definition((nw_protocol_metadata_t)metadata);
		bool found = nw_protocol_definition_is_equal(definition, protocol);
		[(id)definition release];
		if (found)
			return (nw_protocol_metadata_t)[metadata retain];
	}
	return NULL;
}

void nw_content_context_foreach_protocol_metadata(nw_content_context_t context, void (^foreach_block)(nw_protocol_definition_t definition, nw_protocol_metadata_t metadata)) {
	NSArray *all = [((NWConcrete_nw_content_context *)context)->metadata copy]; // the block may set metadata
	for (id metadata in all) {
		nw_protocol_definition_t definition = nw_protocol_metadata_copy_definition((nw_protocol_metadata_t)metadata);
		foreach_block(definition, (nw_protocol_metadata_t)metadata);
		[(id)definition release];
	}
	[all release];
}

void nw_content_context_set_metadata_for_protocol(nw_content_context_t context, nw_protocol_metadata_t protocol_metadata) {
	NWConcrete_nw_content_context *concrete = (NWConcrete_nw_content_context *)context;
	// The functions that create metadata for IP and UDP are stubs and return NULL.
	if (concrete->is_shared || protocol_metadata == NULL)
		return;
	if (concrete->metadata == nil)
		concrete->metadata = [NSMutableArray new];
	nw_protocol_definition_t definition = nw_protocol_metadata_copy_definition(protocol_metadata);
	nw_protocol_metadata_t old = nw_content_context_copy_protocol_metadata(context, definition);
	if (old != NULL)
		[concrete->metadata removeObjectIdenticalTo:(id)old];
	[concrete->metadata addObject:(id)protocol_metadata];
	[(id)old release];
	[(id)definition release];
}

const char *nw_content_context_get_identifier(nw_content_context_t context) {
	return ((NWConcrete_nw_content_context *)context)->identifier;
}

bool nw_content_context_get_is_final(nw_content_context_t context) {
	return ((NWConcrete_nw_content_context *)context)->is_final;
}

void nw_content_context_set_is_final(nw_content_context_t context, bool is_final) {
	((NWConcrete_nw_content_context *)context)->is_final = is_final;
}
