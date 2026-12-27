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

#include <dispatch/dispatch.h>
#include <nw/protocol.h>
#include <nw/internal/protocol_definition.h>
#include <nw/internal/stubs.h>
DARLING_NW_STUB(nw_protocol_can_join_existing);
DARLING_NW_STUB_FUNCTION(nw_protocol_definition_t NW_NON_NULL, nw_protocol_copy_ip_definition, (void));
DARLING_NW_STUB(nw_protocol_copy_quic_connection_definition);
DARLING_NW_STUB(nw_protocol_copy_quic_stream_definition);
DARLING_NW_STUB(nw_protocol_copy_subdata);
DARLING_NW_STUB(nw_protocol_copy_superdata);
nw_protocol_definition_t nw_protocol_copy_tcp_definition(void) {
	static dispatch_once_t once;
	static NWConcrete_nw_protocol_definition *definition;
	dispatch_once(&once, ^{ definition = [NWConcrete_nw_protocol_definition new]; });
	return (nw_protocol_definition_t)[definition retain];
}

nw_protocol_definition_t nw_protocol_copy_tls_definition(void) {
	static dispatch_once_t once;
	static NWConcrete_nw_protocol_definition *definition;
	dispatch_once(&once, ^{ definition = [NWConcrete_nw_protocol_definition new]; });
	return (nw_protocol_definition_t)[definition retain];
}

nw_protocol_definition_t nw_protocol_copy_udp_definition(void) {
	static dispatch_once_t once;
	static NWConcrete_nw_protocol_definition *definition;
	dispatch_once(&once, ^{ definition = [NWConcrete_nw_protocol_definition new]; });
	return (nw_protocol_definition_t)[definition retain];
}

DARLING_NW_STUB(nw_protocol_copy_ws_definition);
DARLING_NW_STUB(nw_protocol_create);
DARLING_NW_STUB(nw_protocol_create_inbound_data);
DARLING_NW_STUB(nw_protocol_create_options);
DARLING_NW_STUB(nw_protocol_data_access_buffer);
DARLING_NW_STUB(nw_protocol_data_get_size);
DARLING_NW_STUB(nw_protocol_data_is_in_array);
DARLING_NW_STUB(nw_protocol_data_trim);
DARLING_NW_STUB(nw_protocol_find_instance_to_join);
DARLING_NW_STUB(nw_protocol_get_quic_connection_protocol_identifier);
DARLING_NW_STUB(nw_protocol_get_quic_stream_protocol_identifier);
DARLING_NW_STUB(nw_protocol_get_tcp_identifier);
DARLING_NW_STUB(nw_protocol_hash_table_create);
DARLING_NW_STUB(nw_protocol_http2_transport_identifier);
DARLING_NW_STUB(nw_protocol_http2_transport_parameters_set_connection_receive_window_size);
DARLING_NW_STUB(nw_protocol_http2_transport_parameters_set_stream_receive_window_size);
DARLING_NW_STUB(nw_protocol_http2_transport_parameters_set_tunnel_teardown_delay);
DARLING_NW_STUB(nw_protocol_input_handler_is_connection_flow);
DARLING_NW_STUB(nw_protocol_is_registered);
DARLING_NW_STUB(nw_protocol_modify_parameters);
DARLING_NW_STUB(nw_protocol_notification_type_to_string);
DARLING_NW_STUB(nw_protocol_option_is_equal);
DARLING_NW_STUB(nw_protocol_parameters_copy_value);
DARLING_NW_STUB(nw_protocol_parameters_get_identifier);
DARLING_NW_STUB(nw_protocol_parameters_iterate_stack);
DARLING_NW_STUB(nw_protocol_recorder_identifier);
DARLING_NW_STUB(nw_protocol_register);
DARLING_NW_STUB(nw_protocol_register_extended);
DARLING_NW_STUB(nw_protocol_register_handle);
DARLING_NW_STUB(nw_protocol_register_many_to_one);
DARLING_NW_STUB(nw_protocol_register_parameter_modifier);
DARLING_NW_STUB(nw_protocol_remove_instance);
DARLING_NW_STUB(nw_protocol_request_outbound_data);
DARLING_NW_STUB(nw_protocol_set_default_one_to_one_callbacks);
DARLING_NW_STUB(nw_protocol_tcp_not_available);
DARLING_NW_STUB(nw_protocol_trainer_bottom_check_output);
DARLING_NW_STUB(nw_protocol_trainer_bottom_identifier);
DARLING_NW_STUB(nw_protocol_trainer_bottom_inject_input);
DARLING_NW_STUB(nw_protocol_trainer_bottom_notify_input);
DARLING_NW_STUB(nw_protocol_trainer_bottom_set_output_style);
DARLING_NW_STUB(nw_protocol_trainer_expect_frames_consumed);
DARLING_NW_STUB(nw_protocol_trainer_set_local);
DARLING_NW_STUB(nw_protocol_trainer_top_check_input);
DARLING_NW_STUB(nw_protocol_trainer_top_connect);
DARLING_NW_STUB(nw_protocol_trainer_top_disconnect);
DARLING_NW_STUB(nw_protocol_trainer_top_expect_connected);
DARLING_NW_STUB(nw_protocol_trainer_top_expect_disconnected);
DARLING_NW_STUB(nw_protocol_trainer_top_flush_output);
DARLING_NW_STUB(nw_protocol_trainer_top_identifier);
DARLING_NW_STUB(nw_protocol_trainer_top_inject_output);
DARLING_NW_STUB(nw_protocol_udp_identifier);
DARLING_NW_STUB(nw_protocol_unregister);
DARLING_NW_STUB(nw_protocols_are_equal);
