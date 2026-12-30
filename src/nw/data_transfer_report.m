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

#include <nw/internal/connection.h>
#include <nw/internal/data_transfer_report.h>
#include <nw/internal/interface.h>
#include <nw/internal/stubs.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <string.h>
#include <time.h>

@implementation _NW_CONCRETE_IMPL(nw_data_transfer_report)

DARLING_NW_CLASS_STUB;

- (void)dealloc {
    [(id)connection release];
    [(id)interface release];
    [super dealloc];
}

@end

static uint64_t transferTimeMilliseconds(void) {
    struct timespec now = {0};
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (uint64_t)now.tv_sec * 1000 + (uint64_t)now.tv_nsec / 1000000;
}

static bool sameAddress(const struct sockaddr *left, const struct sockaddr *right) {
    if (left->sa_family != right->sa_family)
        return false;
    switch (left->sa_family) {
    case AF_INET:
        return ((const struct sockaddr_in *)left)->sin_addr.s_addr ==
            ((const struct sockaddr_in *)right)->sin_addr.s_addr;
    case AF_INET6: {
        const struct sockaddr_in6 *a = (const struct sockaddr_in6 *)left;
        const struct sockaddr_in6 *b = (const struct sockaddr_in6 *)right;
        return IN6_ARE_ADDR_EQUAL(&a->sin6_addr, &b->sin6_addr) &&
            (!a->sin6_scope_id || a->sin6_scope_id == b->sin6_scope_id);
    }
    default:
        return false;
    }
}

static nw_interface_t NW_RETURNS_RETAINED localInterface(const struct sockaddr *address) {
    if (address->sa_family != AF_INET && address->sa_family != AF_INET6)
        return NULL;
    struct ifaddrs *interfaces = NULL;
    if (getifaddrs(&interfaces) != 0)
        return NULL;
    nw_interface_t result = NULL;
    for (struct ifaddrs *entry = interfaces; entry; entry = entry->ifa_next) {
        if (entry->ifa_addr && sameAddress(address, entry->ifa_addr)) {
            result = nw_interface_create_with_name(entry->ifa_name);
            if (result)
                break;
        }
    }
    freeifaddrs(interfaces);
    return result;
}

nw_data_transfer_report_t nw_connection_create_new_data_transfer_report(nw_connection_t connection) {
    NWConcrete_nw_data_transfer_report *report = [NWConcrete_nw_data_transfer_report new];
    NWConcrete_nw_connection *owner = (NWConcrete_nw_connection *)connection;
    report->connection = (nw_connection_t)[owner retain];
    atomic_init(&report->collected, false);
    dispatch_async(owner->io, ^{
        report->counts = owner->transferCounts;
        report->duration_ms = transferTimeMilliseconds();
    });
    return (nw_data_transfer_report_t)report;
}

void nw_data_transfer_report_collect(nw_data_transfer_report_t value, dispatch_queue_t queue,
    nw_data_transfer_report_collect_block_t block) {
    NWConcrete_nw_data_transfer_report *report = (NWConcrete_nw_data_transfer_report *)value;
    NWConcrete_nw_connection *owner = (NWConcrete_nw_connection *)report->connection;
    dispatch_retain(queue);
    dispatch_async(owner->io, ^{
        if (!atomic_load_explicit(&report->collected, memory_order_relaxed)) {
            struct darling_nw_transfer_counts final = owner->transferCounts;
            report->counts.received_application = final.received_application - report->counts.received_application;
            report->counts.sent_application = final.sent_application - report->counts.sent_application;
            report->counts.received_transport = final.received_transport - report->counts.received_transport;
            report->counts.sent_transport = final.sent_transport - report->counts.sent_transport;
            report->duration_ms = transferTimeMilliseconds() - report->duration_ms;
            report->interface = localInterface((const struct sockaddr *)&owner->transferLocalAddress);
            atomic_store_explicit(&report->collected, true, memory_order_release);
        }
        dispatch_async(queue, ^{ block((nw_data_transfer_report_t)report); });
        dispatch_release(queue);
    });
}

static bool isCollected(NWConcrete_nw_data_transfer_report *report) {
    return atomic_load_explicit(&report->collected, memory_order_acquire);
}

__attribute__((visibility("default")))
const uint32_t _nw_data_transfer_report_all_paths = UINT32_MAX;

static bool includesPath(NWConcrete_nw_data_transfer_report *report, uint32_t index) {
    return isCollected(report) && (index == _nw_data_transfer_report_all_paths || (index == 0 && report->interface));
}

nw_data_transfer_report_state_t nw_data_transfer_report_get_state(nw_data_transfer_report_t value) {
    return isCollected((NWConcrete_nw_data_transfer_report *)value) ?
        nw_data_transfer_report_state_collected : nw_data_transfer_report_state_collecting;
}

uint64_t nw_data_transfer_report_get_duration_milliseconds(nw_data_transfer_report_t value) {
    NWConcrete_nw_data_transfer_report *report = (NWConcrete_nw_data_transfer_report *)value;
    return isCollected(report) ? report->duration_ms : 0;
}

uint32_t nw_data_transfer_report_get_path_count(nw_data_transfer_report_t value) {
    NWConcrete_nw_data_transfer_report *report = (NWConcrete_nw_data_transfer_report *)value;
    return isCollected(report) && report->interface ? 1 : 0;
}

nw_interface_t nw_data_transfer_report_copy_path_interface(nw_data_transfer_report_t value, uint32_t index) {
    NWConcrete_nw_data_transfer_report *report = (NWConcrete_nw_data_transfer_report *)value;
    if (includesPath(report, index) && report->interface)
        return (nw_interface_t)[(id)report->interface retain];

    // The aggregate still has an interface object when no route was selected.
    // Observed on macOS 26.7.3. Test: network_data_transfer_report.swift.
    NWConcrete_nw_interface *unknown = [NWConcrete_nw_interface new];
    strlcpy(unknown->_name, "unknown", sizeof(unknown->_name));
    return (nw_interface_t)unknown;
}

nw_interface_radio_type_t nw_data_transfer_report_get_path_radio_type(nw_data_transfer_report_t value,
    uint32_t index) {
    NWConcrete_nw_data_transfer_report *report = (NWConcrete_nw_data_transfer_report *)value;
    if (includesPath(report, index) && report->interface)
        return nw_interface_get_radio_type(report->interface);
    return nw_interface_radio_type_unknown;
}

#define BYTE_COUNT(name, member) \
    uint64_t nw_data_transfer_report_get_##name(nw_data_transfer_report_t value, uint32_t index) { \
        NWConcrete_nw_data_transfer_report *report = (NWConcrete_nw_data_transfer_report *)value; \
        return includesPath(report, index) ? report->counts.member : 0; \
    }

BYTE_COUNT(received_application_byte_count, received_application)
BYTE_COUNT(sent_application_byte_count, sent_application)
BYTE_COUNT(received_transport_byte_count, received_transport)
BYTE_COUNT(sent_transport_byte_count, sent_transport)

#undef BYTE_COUNT

// BSD socket I/O provides byte counts. It does not expose per-path IP packet
// counts, retransmissions, or RTT statistics through the current Darling backend.
#define UNAVAILABLE_COUNTER(name) \
    uint64_t nw_data_transfer_report_get_##name(nw_data_transfer_report_t value, uint32_t index) { return 0; }

UNAVAILABLE_COUNTER(received_ip_packet_count)
UNAVAILABLE_COUNTER(sent_ip_packet_count)
UNAVAILABLE_COUNTER(received_transport_duplicate_byte_count)
UNAVAILABLE_COUNTER(received_transport_out_of_order_byte_count)
UNAVAILABLE_COUNTER(sent_transport_retransmitted_byte_count)
UNAVAILABLE_COUNTER(transport_minimum_rtt_milliseconds)
UNAVAILABLE_COUNTER(transport_rtt_variance)
UNAVAILABLE_COUNTER(transport_smoothed_rtt_milliseconds)

#undef UNAVAILABLE_COUNTER

DARLING_NW_STUB(nw_data_transfer_report_copy_dictionary);
DARLING_NW_STUB(nw_data_transfer_report_create_from_dictionary);
