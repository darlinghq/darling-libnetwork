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

#ifndef _NW_FRAMER_H_
#define _NW_FRAMER_H_

#include <stdbool.h>
#include <stdint.h>

#include <dispatch/dispatch.h>

#include <nw/base.h>
#include <nw/endpoint.h>
#include <nw/parameters.h>
#include <nw/protocol_definition.h>
#include <nw/protocol_metadata.h>
#include <nw/protocol_options.h>

// A framer is one instance of a custom protocol running in a connection. Except for nw_framer_async, the functions
// that take a framer may only be called from its handlers or from a block passed to nw_framer_async.
_NW_OPAQUE(nw_framer);

// A message is the per-message metadata of a custom protocol.
typedef nw_protocol_metadata_t nw_framer_message_t;

typedef enum {
	// The protocol can send and receive at once.
	nw_framer_start_result_ready = 1,
	// The protocol does a handshake first and calls nw_framer_mark_ready when it is done.
	nw_framer_start_result_will_mark_ready = 2,
} nw_framer_start_result_t;

#define NW_FRAMER_CREATE_FLAGS_DEFAULT 0x00
#define NW_FRAMER_WAKEUP_TIME_FOREVER (~0ull)

#if _NW_BLOCKS
	typedef nw_framer_start_result_t (^nw_framer_start_handler_t)(nw_framer_t NW_NON_NULL framer);
	typedef size_t (^nw_framer_input_handler_t)(nw_framer_t NW_NON_NULL framer);
	typedef void (^nw_framer_output_handler_t)(nw_framer_t NW_NON_NULL framer, nw_framer_message_t NW_NULLABLE message, size_t message_length, bool is_complete);
	typedef void (^nw_framer_wakeup_handler_t)(nw_framer_t NW_NON_NULL framer);
	typedef bool (^nw_framer_stop_handler_t)(nw_framer_t NW_NON_NULL framer);
	typedef void (^nw_framer_cleanup_handler_t)(nw_framer_t NW_NON_NULL framer);
	typedef size_t (^nw_framer_parse_completion_t)(uint8_t * NW_NULLABLE buffer, size_t buffer_length, bool is_complete);
	typedef void (^nw_framer_block_t)(void);
	typedef void (^nw_framer_message_dispose_value_t)(void * NW_NON_NULL value);

	NW_RETURNS_RETAINED nw_protocol_definition_t NW_NON_NULL nw_framer_create_definition(const char * NW_NON_NULL identifier, uint32_t flags, nw_framer_start_handler_t NW_NON_NULL start_handler) NW_AVAILABLE_2019;
	void nw_framer_set_input_handler(nw_framer_t NW_NON_NULL framer, nw_framer_input_handler_t NW_NON_NULL input_handler) NW_AVAILABLE_2019;
	void nw_framer_set_output_handler(nw_framer_t NW_NON_NULL framer, nw_framer_output_handler_t NW_NON_NULL output_handler) NW_AVAILABLE_2019;
	void nw_framer_set_wakeup_handler(nw_framer_t NW_NON_NULL framer, nw_framer_wakeup_handler_t NW_NON_NULL wakeup_handler) NW_AVAILABLE_2019;
	void nw_framer_set_stop_handler(nw_framer_t NW_NON_NULL framer, nw_framer_stop_handler_t NW_NON_NULL stop_handler) NW_AVAILABLE_2019;
	void nw_framer_set_cleanup_handler(nw_framer_t NW_NON_NULL framer, nw_framer_cleanup_handler_t NW_NON_NULL cleanup_handler) NW_AVAILABLE_2019;
	bool nw_framer_parse_input(nw_framer_t NW_NON_NULL framer, size_t minimum_incomplete_length, size_t maximum_length, uint8_t * NW_NULLABLE temp_buffer, NW_NOESCAPE nw_framer_parse_completion_t NW_NON_NULL parse) NW_AVAILABLE_2019;
	bool nw_framer_parse_output(nw_framer_t NW_NON_NULL framer, size_t minimum_incomplete_length, size_t maximum_length, uint8_t * NW_NULLABLE temp_buffer, NW_NOESCAPE nw_framer_parse_completion_t NW_NON_NULL parse) NW_AVAILABLE_2019;
	void nw_framer_async(nw_framer_t NW_NON_NULL framer, nw_framer_block_t NW_NON_NULL async_block) NW_AVAILABLE_2019;
	void nw_framer_message_set_value(nw_framer_message_t NW_NON_NULL message, const char * NW_NON_NULL key, void * NW_NULLABLE value, nw_framer_message_dispose_value_t NW_NULLABLE dispose_value) NW_AVAILABLE_2019;
	bool nw_framer_message_access_value(nw_framer_message_t NW_NON_NULL message, const char * NW_NON_NULL key, NW_NOESCAPE bool (^ NW_NON_NULL access_value)(const void * NW_NULLABLE value)) NW_AVAILABLE_2019;
#endif

NW_RETURNS_RETAINED nw_protocol_options_t NW_NON_NULL nw_framer_create_options(nw_protocol_definition_t NW_NON_NULL framer_definition) NW_AVAILABLE_2019;
#ifdef __OBJC__
void nw_framer_options_set_object_value(nw_protocol_options_t NW_NON_NULL options, const char * NW_NON_NULL key, id NW_NULLABLE value) NW_AVAILABLE_2022;
NW_RETURNS_RETAINED id NW_NULLABLE nw_framer_options_copy_object_value(nw_protocol_options_t NW_NON_NULL options, const char * NW_NON_NULL key) NW_AVAILABLE_2022;
#endif

void nw_framer_mark_ready(nw_framer_t NW_NON_NULL framer) NW_AVAILABLE_2019;
bool nw_framer_prepend_application_protocol(nw_framer_t NW_NON_NULL framer, nw_protocol_options_t NW_NON_NULL protocol_options) NW_AVAILABLE_2019;
void nw_framer_mark_failed_with_error(nw_framer_t NW_NON_NULL framer, int error_code) NW_AVAILABLE_2019;
void nw_framer_deliver_input(nw_framer_t NW_NON_NULL framer, const uint8_t * NW_NON_NULL input_buffer, size_t input_length, nw_framer_message_t NW_NON_NULL message, bool is_complete) NW_AVAILABLE_2019;
bool nw_framer_deliver_input_no_copy(nw_framer_t NW_NON_NULL framer, size_t input_length, nw_framer_message_t NW_NON_NULL message, bool is_complete) NW_AVAILABLE_2019;
void nw_framer_pass_through_input(nw_framer_t NW_NON_NULL framer) NW_AVAILABLE_2019;
void nw_framer_write_output(nw_framer_t NW_NON_NULL framer, const uint8_t * NW_NON_NULL output_buffer, size_t output_length) NW_AVAILABLE_2019;
void nw_framer_write_output_data(nw_framer_t NW_NON_NULL framer, dispatch_data_t NW_NON_NULL output_data) NW_AVAILABLE_2019;
bool nw_framer_write_output_no_copy(nw_framer_t NW_NON_NULL framer, size_t output_length) NW_AVAILABLE_2019;
void nw_framer_pass_through_output(nw_framer_t NW_NON_NULL framer) NW_AVAILABLE_2019;
void nw_framer_schedule_wakeup(nw_framer_t NW_NON_NULL framer, uint64_t milliseconds) NW_AVAILABLE_2019;
NW_RETURNS_RETAINED nw_endpoint_t NW_NULLABLE nw_framer_copy_remote_endpoint(nw_framer_t NW_NON_NULL framer) NW_AVAILABLE_2019;
NW_RETURNS_RETAINED nw_endpoint_t NW_NULLABLE nw_framer_copy_local_endpoint(nw_framer_t NW_NON_NULL framer) NW_AVAILABLE_2019;
NW_RETURNS_RETAINED nw_parameters_t NW_NULLABLE nw_framer_copy_parameters(nw_framer_t NW_NON_NULL framer) NW_AVAILABLE_2019;
NW_RETURNS_RETAINED nw_protocol_options_t NW_NON_NULL nw_framer_copy_options(nw_framer_t NW_NON_NULL framer) NW_AVAILABLE_2022;

NW_RETURNS_RETAINED nw_framer_message_t NW_NON_NULL nw_framer_message_create(nw_framer_t NW_NON_NULL framer) NW_AVAILABLE_2019;
NW_RETURNS_RETAINED nw_framer_message_t NW_NON_NULL nw_framer_protocol_create_message(nw_protocol_definition_t NW_NON_NULL definition) NW_AVAILABLE_2019;
bool nw_protocol_metadata_is_framer_message(nw_protocol_metadata_t NW_NON_NULL metadata) NW_AVAILABLE_2019;
#ifdef __OBJC__
void nw_framer_message_set_object_value(nw_framer_message_t NW_NON_NULL message, const char * NW_NON_NULL key, id NW_NULLABLE value) NW_AVAILABLE_2019;
NW_RETURNS_RETAINED id NW_NULLABLE nw_framer_message_copy_object_value(nw_framer_message_t NW_NON_NULL message, const char * NW_NON_NULL key) NW_AVAILABLE_2019;
#endif

// generated stubs, for building Darling only: SDK consumers declare the
// libnetwork functions they use themselves
#ifdef DARLING
void* nw_framer_message_copy_original_message(void);
void* nw_framer_message_create_reply(void);
#endif // DARLING

#endif // _NW_FRAMER_H_
