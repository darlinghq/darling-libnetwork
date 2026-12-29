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

// A connection whose stack has a custom protocol does not become ready, and sends nothing, before that protocol is ready.
// This one never is. Plain C with blocks; the same source runs on macOS and on Darling.
//
// "nw-framer-not-ready refused" is for Darling only: it adds TLS above the custom protocol, and checks that the connection
// fails without connecting to the peer, as long as Darling cannot run that.

#include <Network/Network.h>
#include <arpa/inet.h>
#include <dispatch/dispatch.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

static int failures;
#define CHECK(c, msg) do { if (!(c)) { printf("FAIL: %s\n", msg); failures++; } else printf("ok: %s\n", msg); } while (0)

int main(int argc, char **argv) {
	struct sockaddr_in address = { .sin_len = sizeof(address), .sin_family = AF_INET, .sin_addr.s_addr = htonl(INADDR_LOOPBACK) };
	socklen_t length = sizeof(address);
	int listener = socket(AF_INET, SOCK_STREAM, 0);
	if (bind(listener, (struct sockaddr *)&address, length) != 0 || listen(listener, 1) != 0 ||
	    getsockname(listener, (struct sockaddr *)&address, &length) != 0 || fcntl(listener, F_SETFL, O_NONBLOCK) != 0) {
		perror("listener");
		return 2;
	}

	nw_protocol_definition_t definition = nw_framer_create_definition("test", NW_FRAMER_CREATE_FLAGS_DEFAULT, ^nw_framer_start_result_t(nw_framer_t framer) {
		return nw_framer_start_result_will_mark_ready;
	});
	nw_parameters_t parameters = nw_parameters_create_secure_tcp(NW_PARAMETERS_DISABLE_PROTOCOL, NW_PARAMETERS_DEFAULT_CONFIGURATION);
	nw_protocol_stack_t stack = nw_parameters_copy_default_protocol_stack(parameters);
	nw_protocol_stack_prepend_application_protocol(stack, nw_framer_create_options(definition));
	if (argc > 1)
		nw_protocol_stack_prepend_application_protocol(stack, nw_tls_create_options());

	nw_connection_t connection = nw_connection_create(nw_endpoint_create_address((struct sockaddr *)&address), parameters);
	__block bool ready = false, sent = false;
	__block int error = 0;
	nw_connection_set_queue(connection, dispatch_queue_create("test", NULL));
	nw_connection_set_state_changed_handler(connection, ^(nw_connection_state_t state, nw_error_t state_error) {
		ready |= state == nw_connection_state_ready;
		if (state == nw_connection_state_failed)
			error = nw_error_get_error_code(state_error);
	});
	dispatch_data_t content = dispatch_data_create("content", 7, NULL, DISPATCH_DATA_DESTRUCTOR_DEFAULT);
	nw_connection_send(connection, content, NW_CONNECTION_DEFAULT_MESSAGE_CONTEXT, true, ^(nw_error_t send_error) { sent |= send_error == NULL; });
	nw_connection_start(connection);
	sleep(1);

	char buffer[16];
	int peer = accept(listener, NULL, NULL);
	bool received = peer >= 0 && fcntl(peer, F_SETFL, O_NONBLOCK) == 0 && recv(peer, buffer, sizeof(buffer), 0) > 0;
	CHECK(!ready, "the connection is not ready");
	CHECK(!sent, "the content is not reported as sent");
	CHECK(!received, "the peer gets no content");
	if (argc > 1) {
		CHECK(error == EPROTONOSUPPORT, "the connection fails");
		CHECK(peer < 0, "it does not connect to the peer");
	}

	printf(failures ? "FAILED (%d)\n" : "PASSED\n", failures);
	return failures != 0;
}
