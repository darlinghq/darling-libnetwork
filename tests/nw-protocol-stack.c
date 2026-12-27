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

// The protocol stack of nw_parameters: what the create functions put in it, how it is changed, and that a
// connection uses it. Plain C with blocks; the same source runs on macOS and on Darling.
//
// "nw-protocol-stack dtls" is for Darling only: it checks that a connection with TLS over UDP is refused, as long as
// Darling has no DTLS.

#include <Network/Network.h>
#include <arpa/inet.h>
#include <dispatch/dispatch.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

static int failures;
#define CHECK(c, msg) do { if (!(c)) { printf("FAIL: %s\n", msg); failures++; } else printf("ok: %s\n", msg); } while (0)

static bool is_definition(nw_protocol_options_t options, nw_protocol_definition_t definition) {
	nw_protocol_definition_t own = nw_protocol_options_copy_definition(options);
	return own != NULL && nw_protocol_definition_is_equal(own, definition);
}

// "tls", "tcp" and "udp" for each application protocol from the top, then the transport.
static const char *describe(nw_parameters_t parameters) {
	static char text[64];
	nw_protocol_stack_t stack = nw_parameters_copy_default_protocol_stack(parameters);
	text[0] = '\0';
	if (stack == NULL)
		return "no stack";
	nw_protocol_stack_iterate_application_protocols(stack, ^(nw_protocol_options_t options) {
		strlcat(text, is_definition(options, nw_protocol_copy_tls_definition()) ? "tls " : "? ", sizeof(text));
	});
	nw_protocol_options_t transport = nw_protocol_stack_copy_transport_protocol(stack);
	strlcat(text, transport == NULL ? "none" : is_definition(transport, nw_protocol_copy_tcp_definition()) ? "tcp"
		: is_definition(transport, nw_protocol_copy_udp_definition()) ? "udp" : "?", sizeof(text));
	return text;
}

static int receiver(struct sockaddr_in *address, int seconds) {
	int s = socket(AF_INET, SOCK_DGRAM, 0);
	socklen_t length = sizeof(*address);
	struct timeval timeout = { .tv_sec = seconds };
	*address = (struct sockaddr_in){ .sin_len = sizeof(*address), .sin_family = AF_INET, .sin_addr.s_addr = htonl(INADDR_LOOPBACK) };
	bind(s, (struct sockaddr *)address, sizeof(*address));
	getsockname(s, (struct sockaddr *)address, &length);
	setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
	return s;
}

static void send_hi(nw_connection_t connection, int *result) {
	nw_connection_send(connection, dispatch_data_create("hi", 2, NULL, DISPATCH_DATA_DESTRUCTOR_DEFAULT),
		NW_CONNECTION_DEFAULT_MESSAGE_CONTEXT, true, ^(nw_error_t error) {
			if (result != NULL)
				*result = error != NULL ? nw_error_get_error_code(error) : 0;
		});
}

static void refused(nw_parameters_t parameters, const char *how) {
	struct sockaddr_in address;
	int s = receiver(&address, 1);
	static int state, code, before, after;
	state = code = 0;
	before = after = -1;
	printf("== %s: %s\n", how, describe(parameters));
	nw_connection_t connection = nw_connection_create(nw_endpoint_create_address((struct sockaddr *)&address), parameters);
	nw_connection_set_queue(connection, dispatch_queue_create("nw-protocol-stack", NULL));
	nw_connection_set_state_changed_handler(connection, ^(nw_connection_state_t new_state, nw_error_t error) {
		if (error != NULL && nw_error_get_error_domain(error) == nw_error_domain_posix)
			code = nw_error_get_error_code(error);
		state = new_state;
	});
	send_hi(connection, &before);
	nw_connection_start(connection);
	usleep(200000);
	send_hi(connection, &after);
	char buffer[2048];
	CHECK(recv(s, buffer, sizeof(buffer), 0) < 0 && errno == EAGAIN, "nothing is sent");
	CHECK(state == nw_connection_state_failed && code == EPROTONOSUPPORT, "the connection fails with EPROTONOSUPPORT");
	CHECK(before > 0 && after > 0, "and so do the sends");
	nw_connection_cancel(connection);
	for (int i = 0; i < 500 && state != nw_connection_state_cancelled; i++)
		usleep(10000);
	close(s);
}

static void test_dtls(void) {
	nw_parameters_configure_protocol_block_t off = NW_PARAMETERS_DISABLE_PROTOCOL, on = NW_PARAMETERS_DEFAULT_CONFIGURATION;
	refused(nw_parameters_create_secure_udp(on, on), "nw_parameters_create_secure_udp with TLS");
	nw_parameters_t parameters = nw_parameters_create();
	nw_protocol_stack_t stack = nw_parameters_copy_default_protocol_stack(parameters);
	nw_protocol_stack_set_transport_protocol(stack, nw_udp_create_options());
	nw_protocol_stack_prepend_application_protocol(stack, nw_tls_create_options());
	refused(parameters, "a stack built from nothing");
	parameters = nw_parameters_create_secure_udp(off, on);
	nw_protocol_stack_prepend_application_protocol(nw_parameters_copy_default_protocol_stack(parameters), nw_tls_create_options());
	refused(parameters, "TLS added to UDP");
	parameters = nw_parameters_create_secure_tcp(on, on);
	nw_protocol_stack_set_transport_protocol(nw_parameters_copy_default_protocol_stack(parameters), nw_udp_create_options());
	refused(parameters, "TLS over TCP changed to UDP");
}

int main(int argc, char **argv) {
	if (argc > 1 && strcmp(argv[1], "dtls") == 0) {
		test_dtls();
		printf(failures ? "FAILED (%d)\n" : "PASSED\n", failures);
		return failures != 0;
	}
	nw_parameters_configure_protocol_block_t off = NW_PARAMETERS_DISABLE_PROTOCOL, on = NW_PARAMETERS_DEFAULT_CONFIGURATION;
	CHECK(strcmp(describe(nw_parameters_create()), "none") == 0, "new parameters have an empty stack");
	CHECK(strcmp(describe(nw_parameters_create_secure_tcp(off, on)), "tcp") == 0, "TCP");
	CHECK(strcmp(describe(nw_parameters_create_secure_tcp(on, on)), "tls tcp") == 0, "TLS over TCP");
	CHECK(strcmp(describe(nw_parameters_create_secure_udp(off, on)), "udp") == 0, "UDP");

	nw_parameters_t parameters = nw_parameters_create_secure_tcp(on, on);
	nw_protocol_stack_t stack = nw_parameters_copy_default_protocol_stack(parameters);
	nw_protocol_stack_clear_application_protocols(stack);
	CHECK(strcmp(describe(parameters), "tcp") == 0, "clearing the application protocols");
	nw_protocol_options_t first = nw_tls_create_options(), second = nw_tls_create_options();
	nw_protocol_stack_prepend_application_protocol(stack, first);
	nw_protocol_stack_prepend_application_protocol(stack, second);
	__block int count = 0, ordered = 0;
	nw_protocol_stack_iterate_application_protocols(stack, ^(nw_protocol_options_t options) {
		ordered += options == (count == 0 ? second : first);
		count++;
	});
	CHECK(count == 2 && ordered == 2, "the last prepended protocol is iterated first, as the same object");

	// A stack changed to UDP makes a UDP connection.
	nw_protocol_stack_clear_application_protocols(stack);
	nw_protocol_stack_set_transport_protocol(stack, nw_udp_create_options());
	CHECK(strcmp(describe(parameters), "udp") == 0, "replacing the transport");
	struct sockaddr_in address;
	int s = receiver(&address, 5);
	nw_connection_t connection = nw_connection_create(nw_endpoint_create_address((struct sockaddr *)&address), parameters);
	nw_connection_set_queue(connection, dispatch_get_global_queue(QOS_CLASS_DEFAULT, 0));
	nw_connection_start(connection);
	send_hi(connection, NULL);
	char buffer[8];
	CHECK(recv(s, buffer, sizeof(buffer), 0) == 2, "a connection uses the changed transport");
	nw_connection_cancel(connection);

	printf(failures ? "FAILED (%d)\n" : "PASSED\n", failures);
	return failures != 0;
}
