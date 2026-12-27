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

#include <nw/internal/framer.h>
#include <nw/internal/protocol_definition.h>
#include <nw/internal/protocol_metadata.h>
#include <nw/internal/protocol_options.h>
#include <nw/internal/stubs.h>
#include "darling_internal.h"

@implementation _NW_CONCRETE_IMPL(nw_framer)

DARLING_NW_CLASS_STUB;

@end

DARLING_NW_STUB(nw_framer_async);
DARLING_NW_STUB(nw_framer_copy_local_endpoint);
DARLING_NW_STUB(nw_framer_copy_options);
DARLING_NW_STUB(nw_framer_copy_parameters);
DARLING_NW_STUB(nw_framer_copy_remote_endpoint);
DARLING_NW_STUB(nw_framer_deliver_input);
DARLING_NW_STUB(nw_framer_deliver_input_no_copy);
DARLING_NW_STUB(nw_framer_mark_failed_with_error);
DARLING_NW_STUB(nw_framer_mark_ready);
DARLING_NW_STUB(nw_framer_message_copy_original_message);
DARLING_NW_STUB(nw_framer_message_create);
DARLING_NW_STUB(nw_framer_message_create_reply);
DARLING_NW_STUB(nw_framer_parse_input);
DARLING_NW_STUB(nw_framer_parse_output);
DARLING_NW_STUB(nw_framer_pass_through_input);
DARLING_NW_STUB(nw_framer_pass_through_output);
DARLING_NW_STUB(nw_framer_prepend_application_protocol);
DARLING_NW_STUB(nw_framer_schedule_wakeup);
DARLING_NW_STUB(nw_framer_set_cleanup_handler);
DARLING_NW_STUB(nw_framer_set_input_handler);
DARLING_NW_STUB(nw_framer_set_output_handler);
DARLING_NW_STUB(nw_framer_set_stop_handler);
DARLING_NW_STUB(nw_framer_set_wakeup_handler);
DARLING_NW_STUB(nw_framer_write_output);
DARLING_NW_STUB(nw_framer_write_output_data);
DARLING_NW_STUB(nw_framer_write_output_no_copy);

// A value of a message or of an options object: a pointer with an optional block that disposes of it, or an object.
@interface DarlingNWValue : NSObject {
@public
	void *value;
	nw_framer_message_dispose_value_t dispose;
	id object;
}
@end
@implementation DarlingNWValue
- (void)dealloc {
	if (dispose != nil)
		dispose(value);
	[dispose release];
	[object release];
	[super dealloc];
}
@end

static void set_value(NSMutableDictionary **values, const char *key, DarlingNWValue *value) {
	if (*values == nil)
		*values = [NSMutableDictionary new];
	if (value != nil)
		[*values setObject:value forKey:@(key)];
	else
		[*values removeObjectForKey:@(key)];
	[value release];
}

static void set_object(NSMutableDictionary **values, const char *key, id object) {
	DarlingNWValue *value = object != nil ? [DarlingNWValue new] : nil;
	if (value != nil)
		value->object = [object retain];
	set_value(values, key, value);
}

static id copy_object(NSDictionary *values, const char *key) {
	DarlingNWValue *value = [values objectForKey:@(key)];
	return value != nil ? [value->object retain] : nil;
}

// --- definition, options and messages ---

nw_protocol_definition_t nw_framer_create_definition(const char *identifier, uint32_t flags, nw_framer_start_handler_t start_handler) {
	NWConcrete_nw_protocol_definition *definition = [NWConcrete_nw_protocol_definition new];
	definition->identifier = strdup(identifier);
	definition->start_handler = [start_handler copy];
	return (nw_protocol_definition_t)definition;
}

nw_protocol_options_t nw_framer_create_options(nw_protocol_definition_t framer_definition) {
	nw_protocol_options_t options = darling_nw_protocol_options_create(DARLING_NW_PROTOCOL_FRAMER);
	((NWConcrete_nw_protocol_options *)options)->definition = (nw_protocol_definition_t)[(id)framer_definition retain];
	return options;
}

void nw_framer_options_set_object_value(nw_protocol_options_t options, const char *key, id value) {
	if (darling_nw_protocol_options_protocol(options) == DARLING_NW_PROTOCOL_FRAMER)
		set_object(&((NWConcrete_nw_protocol_options *)options)->values, key, value);
}

id nw_framer_options_copy_object_value(nw_protocol_options_t options, const char *key) {
	if (darling_nw_protocol_options_protocol(options) != DARLING_NW_PROTOCOL_FRAMER)
		return nil;
	return copy_object(((NWConcrete_nw_protocol_options *)options)->values, key);
}

nw_framer_message_t nw_framer_protocol_create_message(nw_protocol_definition_t definition) {
	NWConcrete_nw_protocol_metadata *message = [NWConcrete_nw_protocol_metadata new];
	message->definition = (nw_protocol_definition_t)[(id)definition retain];
	return (nw_framer_message_t)message;
}

void nw_framer_message_set_value(nw_framer_message_t message, const char *key, void *value, nw_framer_message_dispose_value_t dispose_value) {
	DarlingNWValue *holder = value != NULL ? [DarlingNWValue new] : nil;
	if (holder != nil) {
		holder->value = value;
		holder->dispose = [dispose_value copy];
	}
	set_value(&((NWConcrete_nw_protocol_metadata *)message)->values, key, holder);
}

bool nw_framer_message_access_value(nw_framer_message_t message, const char *key, bool (^access_value)(const void *value)) {
	DarlingNWValue *holder = [((NWConcrete_nw_protocol_metadata *)message)->values objectForKey:@(key)];
	return holder != nil && access_value(holder->value);
}

void nw_framer_message_set_object_value(nw_framer_message_t message, const char *key, id value) {
	set_object(&((NWConcrete_nw_protocol_metadata *)message)->values, key, value);
}

id nw_framer_message_copy_object_value(nw_framer_message_t message, const char *key) {
	return copy_object(((NWConcrete_nw_protocol_metadata *)message)->values, key);
}
