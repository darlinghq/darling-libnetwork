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

#ifndef _NW_DATA_TRANSFER_REPORT_H_
#define _NW_DATA_TRANSFER_REPORT_H_

#include <nw/base.h>
#include <nw/interface.h>
#include <dispatch/dispatch.h>
#include <stdint.h>

_NW_OPAQUE(nw_data_transfer_report);

typedef _NW_ENUM(uint32_t, nw_data_transfer_report_state_t) {
    nw_data_transfer_report_state_collecting = 1,
    nw_data_transfer_report_state_collected = 2,
};

extern const uint32_t _nw_data_transfer_report_all_paths;
#define nw_data_transfer_report_all_paths _nw_data_transfer_report_all_paths
#define NW_ALL_PATHS _nw_data_transfer_report_all_paths

#if _NW_BLOCKS
typedef void (^nw_data_transfer_report_collect_block_t)(nw_data_transfer_report_t NW_NON_NULL report);
void nw_data_transfer_report_collect(nw_data_transfer_report_t NW_NON_NULL report,
    dispatch_queue_t NW_NON_NULL queue, nw_data_transfer_report_collect_block_t NW_NON_NULL block);
#endif

nw_data_transfer_report_state_t nw_data_transfer_report_get_state(nw_data_transfer_report_t NW_NON_NULL report);
uint64_t nw_data_transfer_report_get_duration_milliseconds(nw_data_transfer_report_t NW_NON_NULL report);
uint32_t nw_data_transfer_report_get_path_count(nw_data_transfer_report_t NW_NON_NULL report);
NW_RETURNS_RETAINED nw_interface_t NW_NON_NULL nw_data_transfer_report_copy_path_interface(
    nw_data_transfer_report_t NW_NON_NULL report, uint32_t path_index);
nw_interface_radio_type_t nw_data_transfer_report_get_path_radio_type(
    nw_data_transfer_report_t NW_NON_NULL report, uint32_t path_index);

uint64_t nw_data_transfer_report_get_received_application_byte_count(nw_data_transfer_report_t NW_NON_NULL report, uint32_t path_index);
uint64_t nw_data_transfer_report_get_sent_application_byte_count(nw_data_transfer_report_t NW_NON_NULL report, uint32_t path_index);
uint64_t nw_data_transfer_report_get_received_transport_byte_count(nw_data_transfer_report_t NW_NON_NULL report, uint32_t path_index);
uint64_t nw_data_transfer_report_get_sent_transport_byte_count(nw_data_transfer_report_t NW_NON_NULL report, uint32_t path_index);
uint64_t nw_data_transfer_report_get_received_ip_packet_count(nw_data_transfer_report_t NW_NON_NULL report, uint32_t path_index);
uint64_t nw_data_transfer_report_get_sent_ip_packet_count(nw_data_transfer_report_t NW_NON_NULL report, uint32_t path_index);
uint64_t nw_data_transfer_report_get_received_transport_duplicate_byte_count(nw_data_transfer_report_t NW_NON_NULL report, uint32_t path_index);
uint64_t nw_data_transfer_report_get_received_transport_out_of_order_byte_count(nw_data_transfer_report_t NW_NON_NULL report, uint32_t path_index);
uint64_t nw_data_transfer_report_get_sent_transport_retransmitted_byte_count(nw_data_transfer_report_t NW_NON_NULL report, uint32_t path_index);
uint64_t nw_data_transfer_report_get_transport_minimum_rtt_milliseconds(nw_data_transfer_report_t NW_NON_NULL report, uint32_t path_index);
uint64_t nw_data_transfer_report_get_transport_rtt_variance(nw_data_transfer_report_t NW_NON_NULL report, uint32_t path_index);
uint64_t nw_data_transfer_report_get_transport_smoothed_rtt_milliseconds(nw_data_transfer_report_t NW_NON_NULL report, uint32_t path_index);

#ifdef DARLING
void* nw_data_transfer_report_copy_dictionary(void);
void* nw_data_transfer_report_create_from_dictionary(void);
#endif

#endif // _NW_DATA_TRANSFER_REPORT_H_
