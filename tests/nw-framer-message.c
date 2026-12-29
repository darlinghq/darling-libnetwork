/*
 This file is part of Darling.

 Copyright (C) 2026 Darling contributors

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

// The objects of custom protocols: definitions, options and messages, and the content contexts that carry messages. Plain C
// with blocks; the same source runs on macOS and on Darling.

#include <Network/Network.h>
#include <stdio.h>

static int failures;
#define CHECK(c, msg) do { if (!(c)) { printf("FAIL: %s\n", msg); failures++; } else printf("ok: %s\n", msg); } while (0)

static nw_protocol_definition_t create_definition(const char *name) {
	return nw_framer_create_definition(name, NW_FRAMER_CREATE_FLAGS_DEFAULT, ^nw_framer_start_result_t(nw_framer_t framer) {
		return nw_framer_start_result_ready;
	});
}

int main(void) {
	nw_protocol_definition_t a = create_definition("a"), b = create_definition("a");
	CHECK(nw_protocol_definition_is_equal(a, a) && !nw_protocol_definition_is_equal(a, b), "each definition is its own");
	CHECK(nw_protocol_definition_is_equal(nw_protocol_options_copy_definition(nw_framer_create_options(a)), a), "definition of the options");
	nw_framer_message_t message = nw_framer_protocol_create_message(a);
	CHECK(nw_protocol_metadata_is_framer_message(message), "a message is framer metadata");
	CHECK(nw_protocol_definition_is_equal(nw_protocol_metadata_copy_definition(message), a), "definition of a message");
	__block int disposed = 0;
	nw_framer_message_set_value(message, "key", (void *)1, ^(void *value) { disposed += (int)(intptr_t)value; });
	CHECK(nw_framer_message_access_value(message, "key", ^bool(const void *value) { return value == (void *)1; }), "a value");
	CHECK(!nw_framer_message_access_value(message, "key", ^bool(const void *value) { return false; }), "the result is that of the block");
	nw_framer_message_set_value(message, "key", (void *)10, ^(void *value) { disposed += (int)(intptr_t)value; });
	CHECK(disposed == 1, "a value is disposed of when it is replaced");
	nw_content_context_t context = nw_content_context_create("context");
	nw_content_context_set_metadata_for_protocol(context, message);
	nw_content_context_set_metadata_for_protocol(context, nw_framer_protocol_create_message(b));
	CHECK(nw_content_context_copy_protocol_metadata(context, a) == message, "a context keeps one message per protocol");
	__block int count = 0;
	nw_content_context_foreach_protocol_metadata(context, ^(nw_protocol_definition_t definition, nw_protocol_metadata_t metadata) { count++; });
	CHECK(count == 2, "all metadata of a context");
	count = 0;
	nw_content_context_foreach_protocol_metadata(context, ^(nw_protocol_definition_t definition, nw_protocol_metadata_t metadata) {
		if (count++ < 10)
			nw_content_context_set_metadata_for_protocol(context, nw_framer_protocol_create_message(create_definition("c")));
	});
	CHECK(count == 2, "metadata set by the block is not visited");
	nw_content_context_set_metadata_for_protocol(context, nw_ip_create_metadata());
	__block bool missing = false;
	nw_content_context_foreach_protocol_metadata(context, ^(nw_protocol_definition_t definition, nw_protocol_metadata_t metadata) {
		missing |= metadata == NULL;
	});
	CHECK(!missing, "all metadata of a context are objects");
	message = nw_framer_protocol_create_message(a);
	nw_framer_message_set_value(message, "key", (void *)100, ^(void *value) { disposed += (int)(intptr_t)value; });
	nw_release(message);
	CHECK(disposed == 101, "a value is disposed of with its message");
	nw_content_context_set_metadata_for_protocol(NW_CONNECTION_DEFAULT_MESSAGE_CONTEXT, nw_framer_protocol_create_message(a));
	CHECK(nw_content_context_copy_protocol_metadata(NW_CONNECTION_DEFAULT_MESSAGE_CONTEXT, a) == NULL, "the default context takes no metadata");

	printf(failures ? "FAILED (%d)\n" : "PASSED\n", failures);
	return failures != 0;
}
