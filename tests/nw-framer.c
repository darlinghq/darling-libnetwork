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

// Custom protocols (nw_framer) in connections to sockets on 127.0.0.1 that the test creates itself. Plain C with blocks;
// the same source runs on macOS and on Darling. The expectations follow the documentation, and what macOS 26.7.3 does
// where it is silent (the QUIRK notes in the library). Usage: nw-framer [test], a name from the table at the end.

#include <Block.h>
#include <Network/Network.h>
#include <arpa/inet.h>
#include <dispatch/dispatch.h>
#include <errno.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

static int failures;
#define CHECK(c, msg) do { if (!(c)) { printf("FAIL: %s\n", msg); failures++; } else printf("ok: %s\n", msg); } while (0)
#define SECONDS(n) dispatch_time(DISPATCH_TIME_NOW, (int64_t)((n) * NSEC_PER_SEC))

static dispatch_queue_t cq;
static nw_connection_t connection;
static nw_connection_state_t lastState;
static int stateDomain, stateCode;
static int peer;

// What the framers did, in order.
static char events[512];
static void event(const char *text) { strlcat(events, text, sizeof(events)); strlcat(events, " ", sizeof(events)); }

static bool wait_until(bool (^condition)(void)) {
	for (int i = 0; i < 500; i++) {
		if (condition())
			return true;
		usleep(10000);
	}
	return false;
}
static bool state_is(nw_connection_state_t state) { return wait_until(^bool { return lastState == state; }); }

static int bound_socket(int type, struct sockaddr_in *address) {
	int s = socket(AF_INET, type, 0);
	socklen_t length = sizeof(*address);
	memset(address, 0, sizeof(*address));
	address->sin_len = sizeof(*address);
	address->sin_family = AF_INET;
	address->sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	bind(s, (struct sockaddr *)address, sizeof(*address));
	getsockname(s, (struct sockaddr *)address, &length);
	return s;
}

// Connects through the framers (the first is the one next to the transport) and, over TCP, accepts the connection.
static void begin(bool udp, int count, const nw_protocol_definition_t *definitions) {
	struct sockaddr_in address;
	int s = bound_socket(udp ? SOCK_DGRAM : SOCK_STREAM, &address);
	struct timeval timeout = { .tv_sec = 5 };
	nw_parameters_t parameters = udp ? nw_parameters_create_secure_udp(NW_PARAMETERS_DISABLE_PROTOCOL, NW_PARAMETERS_DEFAULT_CONFIGURATION)
		: nw_parameters_create_secure_tcp(NW_PARAMETERS_DISABLE_PROTOCOL, NW_PARAMETERS_DEFAULT_CONFIGURATION);
	nw_protocol_stack_t stack = nw_parameters_copy_default_protocol_stack(parameters);
	for (int i = 0; i < count; i++)
		nw_protocol_stack_prepend_application_protocol(stack, nw_framer_create_options(definitions[i]));
	events[0] = '\0';
	lastState = nw_connection_state_invalid;
	connection = nw_connection_create(nw_endpoint_create_address((struct sockaddr *)&address), parameters);
	nw_connection_set_queue(connection, cq);
	nw_connection_set_state_changed_handler(connection, ^(nw_connection_state_t state, nw_error_t error) {
		stateDomain = error != NULL ? (int)nw_error_get_error_domain(error) : 0;
		stateCode = error != NULL ? nw_error_get_error_code(error) : 0;
		lastState = state;
	});
	if (udp) {
		peer = s;
		nw_connection_start(connection);
	} else {
		listen(s, 1);
		nw_connection_start(connection);
		struct pollfd incoming = { .fd = s, .events = POLLIN };
		peer = poll(&incoming, 1, 5000) == 1 ? accept(s, NULL, NULL) : -1;
		close(s);
	}
	setsockopt(peer, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
}

static void end(void) {
	nw_connection_cancel(connection);
	CHECK(state_is(nw_connection_state_cancelled), "cancelled");
	close(peer);
}

// Reads exactly the text from the peer's side of the connection.
static bool peer_gets(const char *text, size_t length) {
	char buffer[256];
	size_t got = 0;
	while (got < length) {
		ssize_t n = read(peer, buffer + got, length - got);
		if (n <= 0)
			return false;
		got += n;
	}
	return memcmp(buffer, text, length) == 0;
}
static bool peer_gets_nothing(void) {
	char c;
	usleep(200000);
	return recv(peer, &c, 1, MSG_DONTWAIT) < 0 && errno == EAGAIN;
}

typedef struct { bool done, null, complete, final, framed; char text[128]; size_t length; int code, value; } received_t;

static nw_connection_receive_completion_t completion(received_t *r, nw_protocol_definition_t definition) {
	memset(r, 0, sizeof(*r));
	r->value = -1;
	return Block_copy(^(dispatch_data_t content, nw_content_context_t context, bool complete, nw_error_t error) {
		r->null = content == NULL;
		if (content != NULL) {
			const void *bytes;
			dispatch_data_t map = dispatch_data_create_map(content, &bytes, &r->length);
			memcpy(r->text, bytes, r->length < sizeof(r->text) ? r->length : sizeof(r->text) - 1);
			dispatch_release(map);
		}
		if (context != NULL) {
			r->final = nw_content_context_get_is_final(context);
			nw_protocol_metadata_t message = nw_content_context_copy_protocol_metadata(context, definition);
			r->framed = message != NULL && nw_protocol_metadata_is_framer_message(message);
			if (r->framed)
				nw_framer_message_access_value(message, "length", ^bool(const void *value) { r->value = (int)(intptr_t)value; return true; });
		}
		r->complete = complete;
		r->code = error != NULL ? nw_error_get_error_code(error) : 0;
		__sync_synchronize();
		r->done = true;
	});
}
static bool finished(received_t *r) { return wait_until(^bool { return r->done; }); }
static bool receive_is(received_t *r, const char *text, bool complete) {
	return finished(r) && r->code == 0 && r->complete == complete
		&& (text == NULL ? r->null : !r->null && r->length == strlen(text) && strcmp(r->text, text) == 0);
}

static void send_text(const char *text, nw_content_context_t context, bool complete) {
	dispatch_data_t content = text != NULL ? dispatch_data_create(text, strlen(text), NULL, DISPATCH_DATA_DESTRUCTOR_DEFAULT) : NULL;
	nw_connection_send(connection, content, context, complete, ^(nw_error_t error) {});
}
#define MESSAGE NW_CONNECTION_DEFAULT_MESSAGE_CONTEXT

// One byte of length, then the content. The message carries the length as a value.
static void length_framing(nw_framer_t framer) {
	nw_framer_set_input_handler(framer, ^size_t(nw_framer_t framer) {
		for (;;) {
			__block size_t length = 0;
			if (!nw_framer_parse_input(framer, 1, 1, NULL, ^size_t(uint8_t *buffer, size_t count, bool complete) {
				if (count == 0)
					return 0;
				length = buffer[0];
				return 1;
			}))
				return 1;
			nw_framer_message_t message = nw_framer_message_create(framer);
			nw_framer_message_set_value(message, "length", (void *)(intptr_t)length, NULL);
			if (!nw_framer_deliver_input_no_copy(framer, length, message, true))
				return 0;
		}
	});
	nw_framer_set_output_handler(framer, ^(nw_framer_t framer, nw_framer_message_t message, size_t length, bool complete) {
		uint8_t header = (uint8_t)length;
		if (message != NULL)
			nw_framer_message_access_value(message, "length", ^bool(const void *value) { event((const char *)value); return true; });
		event(complete ? "complete" : "partial");
		nw_framer_write_output(framer, &header, 1);
		nw_framer_write_output_no_copy(framer, length);
	});
}
static nw_protocol_definition_t length_definition(const char *name) {
	return nw_framer_create_definition(name, NW_FRAMER_CREATE_FLAGS_DEFAULT, ^nw_framer_start_result_t(nw_framer_t framer) {
		event(name);
		length_framing(framer);
		return nw_framer_start_result_ready;
	});
}

static void test_input(void) {
	nw_protocol_definition_t definition = length_definition("length");
	received_t r, s;
	begin(false, 1, &definition);
	CHECK(state_is(nw_connection_state_ready), "ready");
	nw_connection_receive_message(connection, completion(&r, definition));
	write(peer, "\x05he", 3);
	usleep(100000);
	CHECK(!r.done, "a message that is not all there is not received");
	write(peer, "llo", 3);
	CHECK(receive_is(&r, "hello", true) && !r.final, "input in pieces makes one message without its header");
	CHECK(r.framed && r.value == 5, "the context has the message of the framer");
	write(peer, "\x03" "abc\x04" "defg", 9);
	nw_connection_receive(connection, 1, 2, completion(&r, definition));
	CHECK(receive_is(&r, "ab", false), "a receive gets no more than its maximum");
	nw_connection_receive(connection, 3, 100, completion(&r, definition));
	CHECK(receive_is(&r, "c", true), "a receive does not go beyond the message");
	nw_connection_receive_message(connection, completion(&r, definition));
	CHECK(receive_is(&r, "defg", true), "the next message of the same input");
	write(peer, "\x04xy", 3);
	nw_connection_receive(connection, 1, 100, completion(&r, definition));
	CHECK(receive_is(&r, "xy", false), "a receive gets the part of a message that is there");
	write(peer, "z!\0", 3);
	nw_connection_receive(connection, 1, 100, completion(&r, definition));
	nw_connection_receive_message(connection, completion(&s, definition));
	CHECK(receive_is(&r, "z!", true), "the rest of the message");
	CHECK(receive_is(&s, NULL, true) && s.framed, "a message without content");
	end();
}

static void test_output(void) {
	nw_protocol_definition_t definition = length_definition("start");
	char byte;
	begin(false, 1, &definition);
	send_text("hello", MESSAGE, true);
	CHECK(peer_gets("\x05hello", 6), "a message goes out with its header");
	nw_content_context_t context = nw_content_context_create("mine");
	nw_framer_message_t message = nw_framer_protocol_create_message(definition);
	nw_framer_message_set_value(message, "length", (void *)"value", NULL);
	nw_content_context_set_metadata_for_protocol(context, message);
	send_text("ab", context, false);
	send_text("c", context, true);
	CHECK(peer_gets("\x02" "ab\x01" "c", 5), "the parts of a message in order");
	send_text(NULL, NW_CONNECTION_FINAL_MESSAGE_CONTEXT, true);
	CHECK(read(peer, &byte, 1) == 0, "the final send closes the stream and is not a message");
	CHECK(strcmp(events, "start complete value partial value complete ") == 0, "the output handler gets the message and whether it is complete");
	end();
}

static void test_parse(void) {
	static bool good[9];
	__block int calls = 0;
	nw_protocol_definition_t definition = nw_framer_create_definition("parse", 0, ^nw_framer_start_result_t(nw_framer_t framer) {
		nw_framer_set_input_handler(framer, ^size_t(nw_framer_t framer) {
			uint8_t copy[4] = { 0 };
			good[0] = !nw_framer_parse_input(framer, 7, 100, NULL, ^size_t(uint8_t *buffer, size_t count, bool complete) {
				good[1] = buffer == NULL && count == 0 && !complete;
				return 0;
			});
			good[2] = nw_framer_parse_input(framer, 1, 2, NULL, ^size_t(uint8_t *buffer, size_t count, bool complete) {
				calls++;
				good[3] = count == 2 && memcmp(buffer, "ab", 2) == 0;
				return 1;
			});
			uint8_t *temp = copy;
			nw_framer_parse_input(framer, 3, 3, temp, ^size_t(uint8_t *buffer, size_t count, bool complete) {
				good[4] = buffer == temp && count == 3 && memcmp(buffer, "bcd", 3) == 0;
				return 100;
			});
			nw_framer_parse_input(framer, 1, 100, NULL, ^size_t(uint8_t *buffer, size_t count, bool complete) {
				good[5] = count == 2 && memcmp(buffer, "ef", 2) == 0;
				return count;
			});
			good[8] = nw_framer_parse_input(framer, 0, 100, NULL, ^size_t(uint8_t *buffer, size_t count, bool complete) {
				calls++;
				return 0;
			});
			event("input");
			return 0;
		});
		nw_framer_set_output_handler(framer, ^(nw_framer_t framer, nw_framer_message_t message, size_t length, bool complete) {
			nw_framer_parse_output(framer, 2, 2, NULL, ^size_t(uint8_t *buffer, size_t count, bool complete) {
				good[6] = count == 2 && memcmp(buffer, "12", 2) == 0;
				return 1;
			});
			good[7] = !nw_framer_write_output_no_copy(framer, 100) && nw_framer_write_output_no_copy(framer, 2);
			nw_framer_write_output_data(framer, dispatch_data_create("!", 1, NULL, DISPATCH_DATA_DESTRUCTOR_DEFAULT));
		});
		return nw_framer_start_result_ready;
	});
	begin(false, 1, &definition);
	write(peer, "abcdef", 6);
	CHECK(wait_until(^bool { return events[0] != '\0'; }), "the input handler is called without a receive");
	CHECK(good[0] && good[1], "less than the minimum: false, and the completion gets no buffer");
	CHECK(good[2] && good[3], "at most the maximum");
	CHECK(good[4], "the temporary buffer");
	CHECK(good[5], "the cursor moves by the result, but not beyond the buffer");
	CHECK(good[8] && calls == 1, "with nothing left, a minimum of 0 is available, but the completion is not called");
	send_text("1234", MESSAGE, true);
	CHECK(peer_gets("23!", 3), "output from the cursor on, then own data; the rest is discarded");
	CHECK(good[6] && good[7], "parsing output, and no output beyond the message");
	end();
}

static void test_end_of_stream(void) {
	nw_protocol_definition_t definition = length_definition("length");
	received_t r;
	begin(false, 1, &definition);
	write(peer, "\x02hi\x05zz", 6);
	shutdown(peer, SHUT_WR);
	nw_connection_receive_message(connection, completion(&r, definition));
	CHECK(receive_is(&r, "hi", true), "the message before the end");
	nw_connection_receive_message(connection, completion(&r, definition));
	CHECK(receive_is(&r, "zz", true), "test_quirk_truncated_message_is_complete");
	nw_connection_receive_message(connection, completion(&r, definition));
	CHECK(receive_is(&r, NULL, true) && r.final, "the end of the stream");
	nw_connection_receive_message(connection, completion(&r, definition));
	CHECK(finished(&r) && r.code == ENODATA, "nothing after the end: ENODATA");
	send_text("out", MESSAGE, true);
	CHECK(peer_gets("\x03out", 4), "the other direction still works");
	end();

	definition = nw_framer_create_definition("rest", 0, ^nw_framer_start_result_t(nw_framer_t framer) {
		nw_framer_set_input_handler(framer, ^size_t(nw_framer_t framer) {
			nw_framer_parse_input(framer, 1, 100, NULL, ^size_t(uint8_t *buffer, size_t count, bool complete) {
				event(complete ? "complete" : "incomplete");
				return 0;
			});
			return 0;
		});
		return nw_framer_start_result_ready;
	});
	begin(false, 1, &definition);
	write(peer, "ab", 2);
	CHECK(wait_until(^bool { return events[0] != '\0'; }), "input");
	shutdown(peer, SHUT_WR);
	nw_connection_receive_message(connection, completion(&r, definition));
	CHECK(receive_is(&r, NULL, true), "the end of the stream after input that was not parsed");
	CHECK(strcmp(events, "incomplete incomplete ") == 0, "test_quirk_input_handler_is_called_again_at_the_end");
	end();
}

static void test_pass_through(void) {
	nw_protocol_definition_t definition = nw_framer_create_definition("pass", 0, ^nw_framer_start_result_t(nw_framer_t framer) {
		nw_framer_pass_through_input(framer);
		nw_framer_pass_through_output(framer);
		return nw_framer_start_result_ready;
	});
	received_t r;
	begin(false, 1, &definition);
	CHECK(state_is(nw_connection_state_ready), "ready");
	usleep(100000);
	write(peer, "stream", 6);
	nw_connection_receive(connection, 6, 100, completion(&r, definition));
	CHECK(receive_is(&r, "stream", false) && !r.framed, "input passes through as a stream");
	send_text("out", MESSAGE, true);
	CHECK(peer_gets("out", 3), "output passes through");
	end();
}

static void test_handshake(void) {
	// macOS 26.7.3 ignores handlers that are set after the start, so the input handler tells the phases apart.
	__block bool greeted = false;
	nw_protocol_definition_t definition = nw_framer_create_definition("handshake", 0, ^nw_framer_start_result_t(nw_framer_t framer) {
		nw_framer_set_output_handler(framer, ^(nw_framer_t framer, nw_framer_message_t message, size_t length, bool complete) {
			nw_framer_write_output(framer, (const uint8_t *)">", 1);
			nw_framer_write_output_no_copy(framer, length);
		});
		nw_framer_set_input_handler(framer, ^size_t(nw_framer_t framer) {
			if (greeted) {
				nw_framer_deliver_input_no_copy(framer, 4, nw_framer_message_create(framer), true);
				return 0;
			}
			if (!nw_framer_parse_input(framer, 2, 2, NULL, ^size_t(uint8_t *buffer, size_t count, bool complete) { return count; }))
				return 2;
			greeted = true;
			nw_framer_mark_ready(framer);
			return 0;
		});
		nw_framer_write_output(framer, (const uint8_t *)"HELO", 4);
		return nw_framer_start_result_will_mark_ready;
	});
	received_t r;
	begin(false, 1, &definition);
	send_text("early", MESSAGE, true);
	CHECK(peer_gets("HELO", 4), "the framer writes while it is not ready");
	CHECK(peer_gets_nothing(), "content waits for the handshake");
	CHECK(lastState == nw_connection_state_preparing, "the connection is preparing until the framer is ready");
	write(peer, "O", 1);
	usleep(100000);
	write(peer, "K", 1);
	CHECK(state_is(nw_connection_state_ready), "ready when the framer is");
	CHECK(peer_gets(">early", 6), "the content follows");
	write(peer, "more", 4);
	nw_connection_receive_message(connection, completion(&r, definition));
	CHECK(receive_is(&r, "more", true), "input after the handshake");
	end();
}

static void test_wakeup(void) {
	__block nw_framer_t running;
	__block struct timeval scheduled, woken;
	nw_protocol_definition_t definition = nw_framer_create_definition("wakeup", 0, ^nw_framer_start_result_t(nw_framer_t framer) {
		running = framer;
		nw_retain(framer);
		nw_framer_set_wakeup_handler(framer, ^(nw_framer_t framer) { gettimeofday(&woken, NULL); event("wakeup"); });
		nw_framer_schedule_wakeup(framer, 50);
		return nw_framer_start_result_ready;
	});
	begin(false, 1, &definition);
	CHECK(wait_until(^bool { return strcmp(events, "wakeup ") == 0; }), "a wakeup");
	nw_framer_async(running, ^{
		gettimeofday(&scheduled, NULL);
		nw_framer_schedule_wakeup(running, 50);
		nw_framer_schedule_wakeup(running, 300);
	});
	CHECK(wait_until(^bool { return strcmp(events, "wakeup wakeup ") == 0; }), "a second wakeup");
	long elapsed = (woken.tv_sec - scheduled.tv_sec) * 1000 + (woken.tv_usec - scheduled.tv_usec) / 1000;
	CHECK(elapsed >= 299 && elapsed < 2000, "scheduling again replaces the time");
	nw_framer_async(running, ^{
		nw_framer_schedule_wakeup(running, 50);
		nw_framer_schedule_wakeup(running, NW_FRAMER_WAKEUP_TIME_FOREVER);
	});
	usleep(200000);
	CHECK(strcmp(events, "wakeup wakeup ") == 0, "forever cancels the wakeup");
	nw_framer_async(running, ^{
		nw_framer_schedule_wakeup(running, 50);
		usleep(100000);
		nw_framer_schedule_wakeup(running, NW_FRAMER_WAKEUP_TIME_FOREVER);
	});
	usleep(300000);
	CHECK(strcmp(events, "wakeup wakeup ") == 0, "also when its time has passed, but the handler has not run");
	nw_framer_async(running, ^{ nw_framer_schedule_wakeup(running, 100); });
	end();
	usleep(300000);
	CHECK(strcmp(events, "wakeup wakeup ") == 0, "no wakeup after the connection is gone");
	nw_framer_async(running, ^{
		nw_framer_write_output(running, (const uint8_t *)"x", 1);
		nw_framer_schedule_wakeup(running, 10);
		event("async");
	});
	usleep(200000);
	CHECK(strcmp(events, "wakeup wakeup async ") == 0, "a block still runs then, but the framer does nothing any more");
	nw_release(running);
}

static void fail_case(bool handshake, int code, nw_connection_state_t state, int domain, int expected, const char *text) {
	nw_protocol_definition_t definition = nw_framer_create_definition("fail", 0, ^nw_framer_start_result_t(nw_framer_t framer) {
		nw_framer_set_input_handler(framer, ^size_t(nw_framer_t framer) {
			nw_framer_mark_failed_with_error(framer, code);
			return 0;
		});
		nw_framer_set_stop_handler(framer, ^bool(nw_framer_t framer) { event("stop"); return true; });
		nw_framer_set_cleanup_handler(framer, ^(nw_framer_t framer) { event("cleanup"); });
		return handshake ? nw_framer_start_result_will_mark_ready : nw_framer_start_result_ready;
	});
	received_t r;
	begin(false, 1, &definition);
	nw_connection_receive_message(connection, completion(&r, definition));
	usleep(100000); // the receive has to be there when the input is
	write(peer, "x", 1);
	CHECK(state_is(state) && stateDomain == domain && stateCode == expected, text);
	CHECK(finished(&r) && r.null && r.code == code, "the receive ends with the error of the framer");
	CHECK(strcmp(events, "cleanup ") == 0, "a framer that has failed is not asked to stop, only to clean up");
	end();
}
static void test_fail(void) {
	fail_case(false, EPROTO, nw_connection_state_failed, nw_error_domain_posix, EPROTO, "a ready connection fails");
	fail_case(true, EPROTO, nw_connection_state_waiting, nw_error_domain_posix, EPROTO, "a connection that is not ready waits");
	fail_case(false, -9807, nw_connection_state_failed, nw_error_domain_tls, -9807, "test_quirk_tls_error_code");
	fail_case(false, -65554, nw_connection_state_failed, nw_error_domain_dns, -65554, "test_quirk_dns_error_code");
	fail_case(false, 0, nw_connection_state_failed, nw_error_domain_posix, ENETDOWN, "test_quirk_failure_without_an_error");
}

// A framer that answers any input with two messages and some output, and then fails.
static void test_last_words(void) {
	for (int early = 0; early < 2; early++) {
		nw_protocol_definition_t definition = nw_framer_create_definition("last", 0, ^nw_framer_start_result_t(nw_framer_t framer) {
			nw_framer_set_input_handler(framer, ^size_t(nw_framer_t framer) {
				nw_framer_deliver_input(framer, (const uint8_t *)"one", 3, nw_framer_message_create(framer), true);
				nw_framer_deliver_input(framer, (const uint8_t *)"two", 3, nw_framer_message_create(framer), true);
				nw_framer_write_output(framer, (const uint8_t *)"BYE", 3);
				nw_framer_mark_failed_with_error(framer, EPROTO);
				return 0;
			});
			return nw_framer_start_result_ready;
		});
		received_t r, s;
		begin(false, 1, &definition);
		if (early) {
			nw_connection_receive_message(connection, completion(&r, definition));
			usleep(100000);
		}
		write(peer, "x", 1);
		CHECK(state_is(nw_connection_state_failed), "failed");
		CHECK(peer_gets("BYE", 3), "the peer gets what was written before the failure");
		if (!early)
			nw_connection_receive_message(connection, completion(&r, definition));
		nw_connection_receive_message(connection, completion(&s, definition));
		// macOS 26.7.3 also gives the error along with the content.
		CHECK(finished(&r) && r.complete && strcmp(r.text, "one") == 0, early ? "a waiting receive gets its message" : "so does a later receive");
		CHECK(finished(&s) && s.complete && strcmp(s.text, "two") == 0, "and the next one");
		end();
	}
}

static void test_messages(void) {
	nw_protocol_definition_t definition = nw_framer_create_definition("messages", 0, ^nw_framer_start_result_t(nw_framer_t framer) {
		__block nw_framer_message_t first = NULL;
		nw_framer_set_input_handler(framer, ^size_t(nw_framer_t framer) {
			nw_framer_parse_input(framer, 1, 1, NULL, ^size_t(uint8_t *buffer, size_t count, bool complete) { return count; });
			if (first == NULL) {
				first = nw_framer_message_create(framer);
				nw_framer_deliver_input(framer, (const uint8_t *)"first", 5, first, false);
				nw_framer_deliver_input(framer, (const uint8_t *)"second", 6, nw_framer_message_create(framer), true);
			} else
				nw_framer_deliver_input(framer, (const uint8_t *)"end", 3, first, true);
			return 0;
		});
		return nw_framer_start_result_ready;
	});
	received_t r, s, t;
	begin(false, 1, &definition);
	nw_connection_receive(connection, 1, 100, completion(&r, definition));
	nw_connection_receive(connection, 1, 100, completion(&s, definition));
	nw_connection_receive(connection, 1, 100, completion(&t, definition));
	usleep(100000);
	write(peer, "x", 1);
	CHECK(receive_is(&r, "first", false) && r.framed, "a part of a message");
	CHECK(receive_is(&s, "second", true) && s.framed, "another message in between is not mixed with it");
	write(peer, "x", 1);
	CHECK(receive_is(&t, "end", true) && t.framed, "the rest of the first message");
	end();
}

static void test_cancel(void) {
	__block int calls = 0;
	nw_protocol_definition_t definition = nw_framer_create_definition("cancel", 0, ^nw_framer_start_result_t(nw_framer_t framer) {
		nw_framer_set_input_handler(framer, ^size_t(nw_framer_t framer) {
			calls++;
			usleep(300000);
			nw_framer_write_output(framer, (const uint8_t *)"w", 1);
			nw_framer_deliver_input_no_copy(framer, 1, nw_framer_message_create(framer), true);
			event("returned");
			return 0;
		});
		return nw_framer_start_result_ready;
	});
	received_t r;
	begin(false, 1, &definition);
	CHECK(state_is(nw_connection_state_ready), "ready");
	nw_connection_receive_message(connection, completion(&r, definition));
	usleep(100000);
	write(peer, "ab", 2);
	CHECK(wait_until(^bool { return calls == 1; }), "the input handler runs");
	nw_connection_cancel(connection);
	CHECK(state_is(nw_connection_state_cancelled) && strcmp(events, "returned ") == 0, "cancelled only when the handler has returned");
	CHECK(finished(&r), "the receive ends");
	usleep(400000);
	CHECK(calls == 1, "no more calls after that");
	close(peer);
}

static void test_stop(void) {
	char byte;
	nw_protocol_definition_t definition = nw_framer_create_definition("stop", 0, ^nw_framer_start_result_t(nw_framer_t framer) {
		nw_framer_set_stop_handler(framer, ^bool(nw_framer_t framer) {
			event("stop");
			nw_framer_write_output(framer, (const uint8_t *)"BYE", 3);
			nw_framer_schedule_wakeup(framer, 200);
			return false;
		});
		nw_framer_set_wakeup_handler(framer, ^(nw_framer_t framer) {
			nw_framer_write_output(framer, (const uint8_t *)"END", 3);
			nw_framer_mark_failed_with_error(framer, 0);
		});
		nw_framer_set_cleanup_handler(framer, ^(nw_framer_t framer) { event("cleanup"); });
		return nw_framer_start_result_ready;
	});
	begin(false, 1, &definition);
	CHECK(state_is(nw_connection_state_ready), "ready");
	nw_connection_cancel(connection);
	CHECK(peer_gets("BYE", 3) && peer_gets("END", 3) && read(peer, &byte, 1) == 0, "a framer finishes the connection after it is cancelled");
	CHECK(wait_until(^bool { return strcmp(events, "stop cleanup ") == 0; }), "stop, then cleanup");
	CHECK(state_is(nw_connection_state_cancelled), "cancelled");
	close(peer);
	begin(false, 1, &definition);
	CHECK(state_is(nw_connection_state_ready), "ready");
	nw_connection_force_cancel(connection);
	CHECK(state_is(nw_connection_state_cancelled), "cancelled by force");
	CHECK(wait_until(^bool { return strcmp(events, "cleanup ") == 0; }), "without asking the framer to stop");
	close(peer);
}

static nw_protocol_definition_t goodbye_definition(const char *name, bool fails) {
	return nw_framer_create_definition(name, 0, ^nw_framer_start_result_t(nw_framer_t framer) {
		nw_framer_pass_through_output(framer);
		nw_framer_set_input_handler(framer, ^size_t(nw_framer_t framer) { nw_framer_mark_failed_with_error(framer, EPROTO); return 0; });
		if (!fails)
			nw_framer_pass_through_input(framer);
		nw_framer_set_stop_handler(framer, ^bool(nw_framer_t framer) {
			event(name);
			nw_framer_write_output(framer, (const uint8_t *)name, strlen(name));
			return true;
		});
		nw_framer_set_cleanup_handler(framer, ^(nw_framer_t framer) { event("cleanup"); });
		return nw_framer_start_result_ready;
	});
}

static void test_goodbye(void) {
	static char big[20000000];
	nw_protocol_definition_t definitions[2] = { goodbye_definition("low", false), goodbye_definition("top", true) };
	begin(false, 2, definitions);
	CHECK(state_is(nw_connection_state_ready), "ready");
	write(peer, "x", 1);
	CHECK(state_is(nw_connection_state_failed), "failed");
	CHECK(peer_gets("low", 3), "when one framer fails, the peer gets the last output of the other");
	CHECK(strcmp(events, "low cleanup cleanup ") == 0, "only the other one is asked to stop, and both clean up once");
	end();
	CHECK(strcmp(events, "low cleanup cleanup ") == 0, "nothing more when the failed connection is cancelled");

	begin(false, 1, definitions);
	CHECK(state_is(nw_connection_state_ready), "ready");
	nw_connection_send(connection, dispatch_data_create(big, sizeof(big), NULL, DISPATCH_DATA_DESTRUCTOR_DEFAULT), MESSAGE, true, ^(nw_error_t error) {});
	usleep(100000);
	nw_connection_cancel(connection);
	CHECK(wait_until(^bool { return strcmp(events, "low cleanup ") == 0; }), "a peer that does not read cannot hold a cancelled connection");
	CHECK(state_is(nw_connection_state_cancelled), "cancelled");
	close(peer);
}

// For Darling only, when it is named: on macOS 26.7.3 the second cancel does nothing.
static void test_force_after_stop(void) {
	char byte;
	nw_protocol_definition_t definition = nw_framer_create_definition("unfinished", 0, ^nw_framer_start_result_t(nw_framer_t framer) {
		nw_framer_set_stop_handler(framer, ^bool(nw_framer_t framer) { event("stop"); return false; });
		nw_framer_set_cleanup_handler(framer, ^(nw_framer_t framer) { event("cleanup"); });
		return nw_framer_start_result_ready;
	});
	begin(false, 1, &definition);
	CHECK(state_is(nw_connection_state_ready), "ready");
	nw_connection_cancel(connection);
	CHECK(state_is(nw_connection_state_cancelled) && peer_gets_nothing() && strcmp(events, "stop ") == 0, "the framer has not finished");
	nw_connection_force_cancel(connection);
	CHECK(read(peer, &byte, 1) == 0, "force_cancel does not wait for it");
	CHECK(wait_until(^bool { return strcmp(events, "stop cleanup ") == 0; }), "and cleans up");
	close(peer);
}

static void test_accessors(void) {
	__block nw_endpoint_t remote, local;
	__block nw_parameters_t parameters;
	__block nw_protocol_options_t options;
	__block int protocols = 0;
	nw_protocol_definition_t definition = nw_framer_create_definition("accessors", 0, ^nw_framer_start_result_t(nw_framer_t framer) {
		remote = nw_framer_copy_remote_endpoint(framer);
		local = nw_framer_copy_local_endpoint(framer);
		parameters = nw_framer_copy_parameters(framer);
		options = nw_framer_copy_options(framer);
		return nw_framer_start_result_ready;
	});
	struct sockaddr_in here, there;
	socklen_t length = sizeof(here);
	begin(false, 1, &definition);
	CHECK(state_is(nw_connection_state_ready), "ready");
	getsockname(peer, (struct sockaddr *)&here, &length);
	getpeername(peer, (struct sockaddr *)&there, &length);
	CHECK(nw_endpoint_get_type(remote) == nw_endpoint_type_address && nw_endpoint_get_port(remote) == ntohs(here.sin_port), "the remote endpoint");
	CHECK(nw_endpoint_get_type(local) == nw_endpoint_type_address && nw_endpoint_get_port(local) == ntohs(there.sin_port), "the local endpoint");
	nw_protocol_stack_iterate_application_protocols(nw_parameters_copy_default_protocol_stack(parameters), ^(nw_protocol_options_t protocol) { protocols++; });
	CHECK(protocols == 1, "the parameters of the connection");
	CHECK(nw_protocol_definition_is_equal(nw_protocol_options_copy_definition(options), definition), "the options of the framer");
	end();
}

static void test_two(void) {
	nw_protocol_definition_t definitions[2] = { length_definition("low"), length_definition("top") };
	received_t r;
	begin(false, 2, definitions);
	CHECK(state_is(nw_connection_state_ready), "ready");
	CHECK(strcmp(events, "low top ") == 0, "framers start from the transport up");
	send_text("hey", MESSAGE, true);
	CHECK(peer_gets("\x04\x03hey", 5), "output goes through both");
	write(peer, "\x02\x04" "a\x03" "bcd", 7);
	nw_connection_receive_message(connection, completion(&r, definitions[1]));
	CHECK(receive_is(&r, "abcd", true) && r.value == 4, "input goes through both, whatever the lower messages are");
	end();
}

static void test_prepend(void) {
	nw_protocol_definition_t upper = length_definition("upper");
	__block bool added = false, late = true;
	nw_protocol_definition_t definition = nw_framer_create_definition("lower", 0, ^nw_framer_start_result_t(nw_framer_t framer) {
		event("lower");
		nw_framer_pass_through_output(framer);
		nw_framer_set_input_handler(framer, ^size_t(nw_framer_t framer) {
			nw_framer_parse_input(framer, 1, 1, NULL, ^size_t(uint8_t *buffer, size_t count, bool complete) { return count; });
			added = nw_framer_prepend_application_protocol(framer, nw_framer_create_options(upper));
			nw_framer_pass_through_input(framer);
			nw_framer_mark_ready(framer);
			late = nw_framer_prepend_application_protocol(framer, nw_framer_create_options(upper));
			return 0;
		});
		return nw_framer_start_result_will_mark_ready;
	});
	received_t r;
	begin(false, 1, &definition);
	send_text("up", MESSAGE, true);
	CHECK(peer_gets_nothing() && strcmp(events, "lower ") == 0, "only the lower protocol runs at first");
	write(peer, "!", 1);
	CHECK(state_is(nw_connection_state_ready), "ready");
	CHECK(added && !late, "a protocol can be added until the framer is ready");
	CHECK(peer_gets("\x02up", 3), "output goes through the added protocol");
	write(peer, "\x02hi", 3);
	nw_connection_receive_message(connection, completion(&r, upper));
	CHECK(receive_is(&r, "hi", true) && r.value == 2, "input goes through the added protocol");
	end();
}

static void test_udp(void) {
	nw_protocol_definition_t definition = length_definition("length");
	struct sockaddr_in from;
	socklen_t length = sizeof(from);
	char buffer[16];
	received_t r;
	begin(true, 1, &definition);
	send_text("hello", MESSAGE, true);
	CHECK(recvfrom(peer, buffer, sizeof(buffer), 0, (struct sockaddr *)&from, &length) == 6 && memcmp(buffer, "\x05hello", 6) == 0,
		"the output for a message is one datagram");
	sendto(peer, "\x02hi", 3, 0, (struct sockaddr *)&from, length);
	nw_connection_receive_message(connection, completion(&r, definition));
	CHECK(receive_is(&r, "hi", true), "input from a datagram");
	end();

	definition = nw_framer_create_definition("datagrams", 0, ^nw_framer_start_result_t(nw_framer_t framer) {
		nw_framer_set_input_handler(framer, ^size_t(nw_framer_t framer) {
			for (int i = 0; i < 2; i++) {
				nw_framer_parse_input(framer, 1, 100, NULL, ^size_t(uint8_t *buffer, size_t count, bool complete) {
					char text[] = { '0' + count, complete ? '!' : '?', '\0' };
					event(text);
					return 1;
				});
			}
			return 0;
		});
		nw_framer_pass_through_output(framer);
		return nw_framer_start_result_ready;
	});
	begin(true, 1, &definition);
	nw_content_context_t context = nw_content_context_create("parts");
	send_text("pa", context, false);
	send_text("rts", context, true);
	CHECK(recvfrom(peer, buffer, sizeof(buffer), 0, (struct sockaddr *)&from, &length) == 2 && recv(peer, buffer, sizeof(buffer), 0) == 3,
		"each part of a message is output of its own");
	sendto(peer, "abc", 3, 0, (struct sockaddr *)&from, length);
	usleep(100000);
	sendto(peer, "defg", 4, 0, (struct sockaddr *)&from, length);
	CHECK(wait_until(^bool { return strlen(events) == 12; }) && strcmp(events, "3! 2! 1! 4! ") == 0, "parsing stops at the end of a datagram");
	end();
}

// For Darling only, when it is named: macOS 26.7.3 reports success for this.
static void test_datagram_error(void) {
	static char big[70000];
	nw_protocol_definition_t definition = nw_framer_create_definition("big", 0, ^nw_framer_start_result_t(nw_framer_t framer) {
		nw_framer_pass_through_output(framer);
		return nw_framer_start_result_ready;
	});
	__block int code = -1, next = -1;
	begin(true, 1, &definition);
	nw_connection_send(connection, dispatch_data_create(big, sizeof(big), NULL, DISPATCH_DATA_DESTRUCTOR_DEFAULT), MESSAGE, true,
		^(nw_error_t error) { code = error != NULL ? nw_error_get_error_code(error) : 0; });
	nw_connection_send(connection, dispatch_data_create("x", 1, NULL, DISPATCH_DATA_DESTRUCTOR_DEFAULT), MESSAGE, true,
		^(nw_error_t error) { next = error != NULL ? nw_error_get_error_code(error) : 0; });
	CHECK(wait_until(^bool { return code == EMSGSIZE; }), "the send fails if the datagram that a framer made of it does");
	CHECK(wait_until(^bool { return next == 0; }), "the next send does not");
	end();
}

static struct { const char *name; void (*run)(void); bool onlyByName; } tests[] = {
	{ "input", test_input }, { "output", test_output }, { "parse", test_parse },
	{ "end-of-stream", test_end_of_stream }, { "pass-through", test_pass_through }, { "handshake", test_handshake },
	{ "wakeup", test_wakeup }, { "fail", test_fail }, { "last-words", test_last_words }, { "messages", test_messages },
	{ "stop", test_stop }, { "goodbye", test_goodbye }, { "accessors", test_accessors }, { "cancel", test_cancel },
	{ "two", test_two }, { "prepend", test_prepend }, { "udp", test_udp },
	{ "datagram-error", test_datagram_error, true }, { "force-after-stop", test_force_after_stop, true },
};

int main(int argc, char **argv) {
	setvbuf(stdout, NULL, _IOLBF, 0);
	cq = dispatch_queue_create("nw-framer-test", NULL);
	for (size_t i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
		if (argc > 1 ? strcmp(argv[1], tests[i].name) != 0 : tests[i].onlyByName)
			continue;
		printf("== %s\n", tests[i].name);
		tests[i].run();
	}
	printf(failures ? "FAILED (%d)\n" : "PASSED\n", failures);
	return failures != 0;
}
