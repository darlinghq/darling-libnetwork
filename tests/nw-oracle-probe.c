/*
 Oracle behaviour test for the Network path / interface / error C API.

 One probe source is run twice: once against the patched Darling libnetwork
 units (compiled for this host by nw-oracle-test.sh) and once against the
 system macOS Network.framework.  The driver (nw-oracle-compare.py) runs one
 process per case so that a case which terminates (a NULL argument to a
 nonnull parameter, for example) is reported as a result instead of killing
 the run, and compares the two sets of observed values.

 The probe declares the API itself, so both sides see exactly the same
 declarations, and resolves every function through dlsym() with RTLD_FIRST so
 that a handle can only ever resolve symbols from the library named on the
 command line.  That matters on the Darling side, where linking Foundation
 pulls the system Network.framework into the process.

 Output, one line per case:

   CASE|<case-id>|<key>=<value>[;<key>=<value>...]
   CASE|<case-id>|MISSING|<symbol>

 Usage:
   nw-oracle-probe <library-path>            # list the case ids
   nw-oracle-probe <library-path> <case-id>  # run one case
*/
#include <dlfcn.h>
#include <dispatch/dispatch.h>
#include <errno.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifndef RTLD_FIRST
#define RTLD_FIRST 0
#endif

typedef void* nw_obj;

/* Interface types (SDK: nw_interface_type_t). */
enum {
	if_other = 0,
	if_wifi = 1,
	if_cellular = 2,
	if_wired = 3,
	if_loopback = 4,
};

/* Error domains (SDK: nw_error_domain_t). */
enum { err_domain_posix = 1 };

typedef void (^update_block)(nw_obj path);
typedef void (^cancel_block)(void);
typedef bool (^interface_block)(nw_obj interface);
typedef bool (^gateway_block)(nw_obj gateway);

typedef struct {
	void* handle;
	const char* path;

	nw_obj (*interface_create_with_name)(const char*);
	nw_obj (*interface_create_with_index)(uint32_t);
	const char* (*interface_get_name)(nw_obj);
	int (*interface_get_type)(nw_obj);
	uint32_t (*interface_get_index)(nw_obj);
	int (*interface_get_radio_type)(nw_obj);

	int (*path_get_status)(nw_obj);
	bool (*path_has_ipv4)(nw_obj);
	bool (*path_has_ipv6)(nw_obj);
	bool (*path_has_dns)(nw_obj);
	bool (*path_is_constrained)(nw_obj);
	int (*path_get_unsatisfied_reason)(nw_obj);
	bool (*path_is_ultra_constrained)(nw_obj);
	int (*path_get_link_quality)(nw_obj);
	bool (*path_uses_interface_type)(nw_obj, int);
	void (*path_enumerate_interfaces)(nw_obj, interface_block);
	void (*path_enumerate_gateways)(nw_obj, gateway_block);
	bool (*path_is_equal)(nw_obj, nw_obj);

	nw_obj (*path_monitor_create)(void);
	nw_obj (*path_monitor_create_with_type)(int);
	nw_obj (*path_monitor_create_for_ethernet_channel)(void);
	void (*path_monitor_prohibit_interface_type)(nw_obj, int);
	void (*path_monitor_set_update_handler)(nw_obj, update_block);
	void (*path_monitor_set_cancel_handler)(nw_obj, cancel_block);
	void (*path_monitor_set_queue)(nw_obj, dispatch_queue_t);
	void (*path_monitor_start)(nw_obj);
	void (*path_monitor_cancel)(nw_obj);

	nw_obj (*error_create_posix_error)(int);
	int (*error_get_error_domain)(nw_obj);
	int (*error_get_error_code)(nw_obj);
	nw_obj (*darling_error_create)(int, int);

	void* (*object_retain)(void*);
	void (*object_release)(void*);
} api;

static void pr(const char* id, const char* fmt, ...) {
	va_list ap;
	printf("CASE|%s|", id);
	va_start(ap, fmt);
	vprintf(fmt, ap);
	va_end(ap);
	printf("\n");
	fflush(stdout);
}

static void missing(const char* id, const char* symbol) {
	printf("CASE|%s|MISSING|%s\n", id, symbol);
	fflush(stdout);
}

static void* sym(void* handle, const char* name) {
	return dlsym(handle, name);
}

#define BIND(field, symbol) A->field = (void*)sym(A->handle, symbol)

static void api_load(api* A) {
	BIND(interface_create_with_name, "nw_interface_create_with_name");
	BIND(interface_create_with_index, "nw_interface_create_with_index");
	BIND(interface_get_name, "nw_interface_get_name");
	BIND(interface_get_type, "nw_interface_get_type");
	BIND(interface_get_index, "nw_interface_get_index");
	BIND(interface_get_radio_type, "nw_interface_get_radio_type");

	BIND(path_get_status, "nw_path_get_status");
	BIND(path_has_ipv4, "nw_path_has_ipv4");
	BIND(path_has_ipv6, "nw_path_has_ipv6");
	BIND(path_has_dns, "nw_path_has_dns");
	BIND(path_is_constrained, "nw_path_is_constrained");
	BIND(path_get_unsatisfied_reason, "nw_path_get_unsatisfied_reason");
	BIND(path_is_ultra_constrained, "nw_path_is_ultra_constrained");
	BIND(path_get_link_quality, "nw_path_get_link_quality");
	BIND(path_uses_interface_type, "nw_path_uses_interface_type");
	BIND(path_enumerate_interfaces, "nw_path_enumerate_interfaces");
	BIND(path_enumerate_gateways, "nw_path_enumerate_gateways");
	BIND(path_is_equal, "nw_path_is_equal");

	BIND(path_monitor_create, "nw_path_monitor_create");
	BIND(path_monitor_create_with_type, "nw_path_monitor_create_with_type");
	BIND(path_monitor_create_for_ethernet_channel, "nw_path_monitor_create_for_ethernet_channel");
	BIND(path_monitor_prohibit_interface_type, "nw_path_monitor_prohibit_interface_type");
	BIND(path_monitor_set_update_handler, "nw_path_monitor_set_update_handler");
	BIND(path_monitor_set_cancel_handler, "nw_path_monitor_set_cancel_handler");
	BIND(path_monitor_set_queue, "nw_path_monitor_set_queue");
	BIND(path_monitor_start, "nw_path_monitor_start");
	BIND(path_monitor_cancel, "nw_path_monitor_cancel");

	BIND(error_create_posix_error, "nw_error_create_posix_error");
	BIND(error_get_error_domain, "nw_error_get_error_domain");
	BIND(error_get_error_code, "nw_error_get_error_code");
	BIND(darling_error_create, "darling_nw_error_create");

	BIND(object_retain, "nw_retain");
	BIND(object_release, "nw_release");
}

#undef BIND

static const void* kQueueKey = &kQueueKey;

typedef struct {
	api* A;
	nw_obj monitor;
	dispatch_queue_t queue;
	dispatch_semaphore_t got_update;
	dispatch_semaphore_t got_cancel;
	nw_obj path;          /* retained by the first update, released by the caller */
	int updates;
	int cancels;
	int on_queue;
} capture;

typedef enum { use_default = -1 } monitor_kind;

/*
 Starts a monitor, waits for its first path and returns it retained in
 cap->path (NULL when no update arrived).  prohibit_mask is applied before
 the start; required_type < 0 creates a default monitor.
*/
static nw_obj capture_path(api* A, int required_type, uint32_t prohibit_mask,
		capture* cap, bool cancel_at_end, int wait_ms) {
	nw_obj monitor;
	cap->A = A;
	cap->updates = 0;
	cap->cancels = 0;
	cap->on_queue = 0;
	cap->path = NULL;
	cap->queue = dispatch_queue_create("nw-oracle-probe", DISPATCH_QUEUE_SERIAL);
	cap->got_update = dispatch_semaphore_create(0);
	cap->got_cancel = dispatch_semaphore_create(0);

	if (required_type == use_default)
		monitor = A->path_monitor_create ? A->path_monitor_create() : NULL;
	else
		monitor = A->path_monitor_create_with_type ? A->path_monitor_create_with_type(required_type) : NULL;
	if (!monitor)
		return NULL;

	dispatch_queue_set_specific(cap->queue, kQueueKey, (void*)kQueueKey, NULL);
	if (prohibit_mask && A->path_monitor_prohibit_interface_type) {
		for (int type = 0; type < 5; type++) {
			if (prohibit_mask & (1u << type))
				A->path_monitor_prohibit_interface_type(monitor, type);
		}
	}
	A->path_monitor_set_queue(monitor, cap->queue);
	A->path_monitor_set_update_handler(monitor, ^(nw_obj path) {
		cap->updates++;
		if (cap->updates == 1) {
			cap->on_queue = dispatch_get_specific(kQueueKey) == kQueueKey;
			if (path && cap->A->object_retain)
				cap->path = cap->A->object_retain(path);
			dispatch_semaphore_signal(cap->got_update);
		}
	});
	A->path_monitor_set_cancel_handler(monitor, ^{
		cap->cancels++;
		dispatch_semaphore_signal(cap->got_cancel);
	});
	A->path_monitor_start(monitor);
	dispatch_semaphore_wait(cap->got_update,
		dispatch_time(DISPATCH_TIME_NOW, (int64_t)wait_ms * NSEC_PER_MSEC));

	if (cancel_at_end) {
		A->path_monitor_cancel(monitor);
		/* run everything already queued, including the cancel handler */
		dispatch_sync(cap->queue, ^{});
	}
	cap->monitor = monitor;
	return cap->path;
}

static nw_obj capture_monitor(capture* cap) {
	return cap ? cap->monitor : NULL;
}

/* First up, non-loopback, AF_INET interface name on this host, or "" . */
static void first_host_interface(char* out, size_t out_size) {
	struct ifaddrs* interfaces = NULL;
	out[0] = '\0';
	if (getifaddrs(&interfaces) != 0)
		return;
	/* prefer en0: it is the interface a Mac normally uses and it exists on
	   every machine with a built-in network adapter */
	for (int pass = 0; pass < 2; pass++) {
		for (struct ifaddrs* ifa = interfaces; ifa; ifa = ifa->ifa_next) {
			if (!ifa->ifa_addr || !(ifa->ifa_flags & IFF_UP))
				continue;
			if (ifa->ifa_flags & IFF_LOOPBACK)
				continue;
			if (ifa->ifa_addr->sa_family != AF_INET)
				continue;
			if (pass == 0 && strcmp(ifa->ifa_name, "en0") != 0)
				continue;
			snprintf(out, out_size, "%s", ifa->ifa_name);
			freeifaddrs(interfaces);
			return;
		}
	}
	freeifaddrs(interfaces);
}

static void print_interface(const char* id, api* A, nw_obj interface) {
	if (!interface) {
		pr(id, "null=1");
		return;
	}
	const char* name = A->interface_get_name ? A->interface_get_name(interface) : NULL;
	pr(id, "null=0;name=%s;type=%d;index=%u;radio=%d",
		name ? name : "(null)",
		A->interface_get_type ? A->interface_get_type(interface) : -1,
		A->interface_get_index ? A->interface_get_index(interface) : 0,
		A->interface_get_radio_type ? A->interface_get_radio_type(interface) : -1);
}

/* ------------------------------------------------------------------ cases */

static int case_iface_create_name_lo0(api* A) {
	const char* id = "iface_create_name_lo0";
	if (!A->interface_create_with_name)
		return missing(id, "nw_interface_create_with_name"), 0;
	nw_obj i = A->interface_create_with_name("lo0");
	print_interface(id, A, i);
	if (i && A->object_release)
		A->object_release(i);
	return 0;
}

static int case_iface_create_name_host(api* A) {
	const char* id = "iface_create_name_host";
	if (!A->interface_create_with_name)
		return missing(id, "nw_interface_create_with_name"), 0;
	char name[IF_NAMESIZE];
	first_host_interface(name, sizeof(name));
	if (name[0] == '\0') {
		pr(id, "no-host-interface");
		return 0;
	}
	nw_obj i = A->interface_create_with_name(name);
	print_interface(id, A, i);
	if (i && A->object_release)
		A->object_release(i);
	return 0;
}

static int case_iface_create_name_missing(api* A) {
	const char* id = "iface_create_name_missing";
	if (!A->interface_create_with_name)
		return missing(id, "nw_interface_create_with_name"), 0;
	nw_obj i = A->interface_create_with_name("nw-nonexistent0");
	pr(id, "null=%d", i ? 0 : 1);
	if (i && A->object_release)
		A->object_release(i);
	return 0;
}

static int case_iface_create_name_empty(api* A) {
	const char* id = "iface_create_name_empty";
	if (!A->interface_create_with_name)
		return missing(id, "nw_interface_create_with_name"), 0;
	nw_obj i = A->interface_create_with_name("");
	pr(id, "null=%d", i ? 0 : 1);
	if (i && A->object_release)
		A->object_release(i);
	return 0;
}

static int case_iface_create_name_null(api* A) {
	const char* id = "iface_create_name_null";
	if (!A->interface_create_with_name)
		return missing(id, "nw_interface_create_with_name"), 0;
	nw_obj i = A->interface_create_with_name(NULL);
	pr(id, "null=%d", i ? 0 : 1);
	if (i && A->object_release)
		A->object_release(i);
	return 0;
}

static int case_iface_create_index_1(api* A) {
	const char* id = "iface_create_index_1";
	if (!A->interface_create_with_index)
		return missing(id, "nw_interface_create_with_index"), 0;
	nw_obj i = A->interface_create_with_index(1);
	print_interface(id, A, i);
	if (i && A->object_release)
		A->object_release(i);
	return 0;
}

static int case_iface_create_index_0(api* A) {
	const char* id = "iface_create_index_0";
	if (!A->interface_create_with_index)
		return missing(id, "nw_interface_create_with_index"), 0;
	nw_obj i = A->interface_create_with_index(0);
	pr(id, "null=%d", i ? 0 : 1);
	if (i && A->object_release)
		A->object_release(i);
	return 0;
}

static int case_iface_create_index_bogus(api* A) {
	const char* id = "iface_create_index_bogus";
	if (!A->interface_create_with_index)
		return missing(id, "nw_interface_create_with_index"), 0;
	nw_obj i = A->interface_create_with_index(999999);
	pr(id, "null=%d", i ? 0 : 1);
	if (i && A->object_release)
		A->object_release(i);
	return 0;
}

static int case_iface_getters_null(api* A) {
	const char* id = "iface_getters_null";
	if (!A->interface_get_name || !A->interface_get_type ||
		!A->interface_get_index || !A->interface_get_radio_type)
		return missing(id, "nw_interface_get_*"), 0;
	const char* name = A->interface_get_name(NULL);
	pr(id, "name=%s;type=%d;index=%u;radio=%d",
		name ? name : "(null)", A->interface_get_type(NULL),
		A->interface_get_index(NULL), A->interface_get_radio_type(NULL));
	return 0;
}

static int case_path_status(api* A) {
	const char* id = "path_status";
	if (!A->path_get_status || !A->path_monitor_create)
		return missing(id, "nw_path_get_status"), 0;
	capture cap;
	if (!capture_path(A, use_default, 0, &cap, true, 5000)) {
		pr(id, "no-path");
		return 0;
	}
	pr(id, "status=%d", A->path_get_status(cap.path));
	return 0;
}

static int case_path_ip_families(api* A) {
	const char* id = "path_ip_families";
	if (!A->path_has_ipv4 || !A->path_has_ipv6 || !A->path_monitor_create)
		return missing(id, "nw_path_has_ipv4"), 0;
	capture cap;
	if (!capture_path(A, use_default, 0, &cap, true, 5000)) {
		pr(id, "no-path");
		return 0;
	}
	pr(id, "ipv4=%d;ipv6=%d", A->path_has_ipv4(cap.path) ? 1 : 0,
		A->path_has_ipv6(cap.path) ? 1 : 0);
	return 0;
}

static int case_path_has_dns(api* A) {
	const char* id = "path_has_dns";
	if (!A->path_has_dns || !A->path_monitor_create)
		return missing(id, "nw_path_has_dns"), 0;
	capture cap;
	if (!capture_path(A, use_default, 0, &cap, true, 5000)) {
		pr(id, "no-path");
		return 0;
	}
	pr(id, "dns=%d", A->path_has_dns(cap.path) ? 1 : 0);
	return 0;
}

static int case_path_constraints(api* A) {
	const char* id = "path_constraints";
	if (!A->path_is_constrained || !A->path_is_ultra_constrained || !A->path_monitor_create)
		return missing(id, "nw_path_is_constrained"), 0;
	capture cap;
	if (!capture_path(A, use_default, 0, &cap, true, 5000)) {
		pr(id, "no-path");
		return 0;
	}
	pr(id, "constrained=%d;ultra_constrained=%d",
		A->path_is_constrained(cap.path) ? 1 : 0,
		A->path_is_ultra_constrained(cap.path) ? 1 : 0);
	return 0;
}

static int case_path_unsatisfied_reason(api* A) {
	const char* id = "path_unsatisfied_reason";
	if (!A->path_get_unsatisfied_reason || !A->path_monitor_create)
		return missing(id, "nw_path_get_unsatisfied_reason"), 0;
	capture cap;
	if (!capture_path(A, use_default, 0, &cap, true, 5000)) {
		pr(id, "no-path");
		return 0;
	}
	pr(id, "reason=%d", A->path_get_unsatisfied_reason(cap.path));
	return 0;
}

static int case_path_link_quality(api* A) {
	const char* id = "path_link_quality";
	if (!A->path_get_link_quality)
		return missing(id, "nw_path_get_link_quality"), 0;
	if (!A->path_monitor_create)
		return missing(id, "nw_path_monitor_create"), 0;
	capture cap;
	if (!capture_path(A, use_default, 0, &cap, true, 5000)) {
		pr(id, "no-path");
		return 0;
	}
	pr(id, "quality=%d", A->path_get_link_quality(cap.path));
	return 0;
}

static int case_path_uses_interface_type(api* A) {
	const char* id = "path_uses_interface_type";
	if (!A->path_uses_interface_type || !A->path_monitor_create)
		return missing(id, "nw_path_uses_interface_type"), 0;
	capture cap;
	if (!capture_path(A, use_default, 0, &cap, true, 5000)) {
		pr(id, "no-path");
		return 0;
	}
	pr(id, "other=%d;wifi=%d;cellular=%d;wired=%d;loopback=%d;invalid=%d",
		A->path_uses_interface_type(cap.path, if_other) ? 1 : 0,
		A->path_uses_interface_type(cap.path, if_wifi) ? 1 : 0,
		A->path_uses_interface_type(cap.path, if_cellular) ? 1 : 0,
		A->path_uses_interface_type(cap.path, if_wired) ? 1 : 0,
		A->path_uses_interface_type(cap.path, if_loopback) ? 1 : 0,
		A->path_uses_interface_type(cap.path, 99) ? 1 : 0);
	return 0;
}

static int case_path_enumerate_interfaces(api* A) {
	const char* id = "path_enumerate_interfaces";
	if (!A->path_enumerate_interfaces || !A->path_monitor_create)
		return missing(id, "nw_path_enumerate_interfaces"), 0;
	capture cap;
	if (!capture_path(A, use_default, 0, &cap, true, 5000)) {
		pr(id, "no-path");
		return 0;
	}
	__block int count = 0;
	static char names[1024];
	static char first[IF_NAMESIZE + 48];
	char* names_out = names;
	char* first_out = first;
	names[0] = '\0';
	first[0] = '\0';
	A->path_enumerate_interfaces(cap.path, ^bool(nw_obj interface) {
		const char* name = A->interface_get_name ? A->interface_get_name(interface) : "(?)";
		int type = A->interface_get_type ? A->interface_get_type(interface) : -1;
		uint32_t index = A->interface_get_index ? A->interface_get_index(interface) : 0;
		int radio = A->interface_get_radio_type ? A->interface_get_radio_type(interface) : -1;
		size_t used = strlen(names_out);
		if (count < 12)
			snprintf(names_out + used, sizeof(names) - used, "%s%s:%d:%u:%d",
				count ? "," : "", name ? name : "(null)", type, index, radio);
		if (count == 0)
			snprintf(first_out, sizeof(first), "%s:%d:%u:%d",
				name ? name : "(null)", type, index, radio);
		count++;
		return true;
	});
	__block int early_calls = 0;
	A->path_enumerate_interfaces(cap.path, ^bool(nw_obj interface) {
		(void)interface;
		early_calls++;
		return false;   /* stop after the first interface */
	});
	pr(id, "count=%d;first=%s;names=%s%s;early_calls=%d", count,
		first[0] ? first : "(none)", names[0] ? names : "(none)",
		count > 12 ? ",..." : "", early_calls);
	return 0;
}

static int case_path_enumerate_gateways(api* A) {
	const char* id = "path_enumerate_gateways";
	if (!A->path_enumerate_gateways || !A->path_monitor_create)
		return missing(id, "nw_path_enumerate_gateways"), 0;
	capture cap;
	if (!capture_path(A, use_default, 0, &cap, true, 5000)) {
		pr(id, "no-path");
		return 0;
	}
	__block int count = 0;
	A->path_enumerate_gateways(cap.path, ^bool(nw_obj gateway) {
		(void)gateway;
		count++;
		return true;
	});
	pr(id, "count=%d", count);
	return 0;
}

static int case_path_is_equal(api* A) {
	const char* id = "path_is_equal";
	if (!A->path_is_equal || !A->path_monitor_create)
		return missing(id, "nw_path_is_equal"), 0;
	capture cap;
	if (!capture_path(A, use_default, 0, &cap, true, 5000)) {
		pr(id, "no-path");
		return 0;
	}
	pr(id, "self=%d;null=%d",
		A->path_is_equal(cap.path, cap.path) ? 1 : 0,
		A->path_is_equal(cap.path, NULL) ? 1 : 0);
	return 0;
}

static int case_path_null_getters(api* A) {
	const char* id = "path_null_getters";
	if (!A->path_get_status || !A->path_has_ipv4 || !A->path_has_ipv6 ||
		!A->path_has_dns || !A->path_is_constrained ||
		!A->path_get_unsatisfied_reason || !A->path_is_ultra_constrained ||
		!A->path_uses_interface_type || !A->path_is_equal)
		return missing(id, "nw_path_get_status"), 0;
	pr(id, "status=%d;ipv4=%d;ipv6=%d;dns=%d;constrained=%d;reason=%d;"
		"ultra=%d;uses_loopback=%d;equal_null_null=%d",
		A->path_get_status(NULL), A->path_has_ipv4(NULL) ? 1 : 0,
		A->path_has_ipv6(NULL) ? 1 : 0, A->path_has_dns(NULL) ? 1 : 0,
		A->path_is_constrained(NULL) ? 1 : 0,
		A->path_get_unsatisfied_reason(NULL),
		A->path_is_ultra_constrained(NULL) ? 1 : 0,
		A->path_uses_interface_type(NULL, if_loopback) ? 1 : 0,
		A->path_is_equal(NULL, NULL) ? 1 : 0);
	return 0;
}

static int case_path_null_enumerate(api* A) {
	const char* id = "path_null_enumerate";
	if (!A->path_enumerate_interfaces || !A->path_enumerate_gateways)
		return missing(id, "nw_path_enumerate_interfaces"), 0;
	__block int interface_calls = 0;
	__block int gateway_calls = 0;
	A->path_enumerate_interfaces(NULL, ^bool(nw_obj interface) {
		(void)interface;
		interface_calls++;
		return true;
	});
	A->path_enumerate_gateways(NULL, ^bool(nw_obj gateway) {
		(void)gateway;
		gateway_calls++;
		return true;
	});
	pr(id, "interface_calls=%d;gateway_calls=%d", interface_calls, gateway_calls);
	return 0;
}

static int case_path_null_block(api* A) {
	const char* id = "path_null_block";
	if (!A->path_enumerate_interfaces || !A->path_enumerate_gateways ||
		!A->path_monitor_create)
		return missing(id, "nw_path_enumerate_interfaces"), 0;
	capture cap;
	if (!capture_path(A, use_default, 0, &cap, true, 5000)) {
		pr(id, "no-path");
		return 0;
	}
	A->path_enumerate_interfaces(cap.path, NULL);
	A->path_enumerate_gateways(cap.path, NULL);
	pr(id, "survived=1");
	return 0;
}

static int case_monitor_create(api* A) {
	const char* id = "monitor_create";
	if (!A->path_monitor_create)
		return missing(id, "nw_path_monitor_create"), 0;
	nw_obj monitor = A->path_monitor_create();
	pr(id, "null=%d", monitor ? 0 : 1);
	if (monitor) {
		if (A->path_monitor_cancel)
			A->path_monitor_cancel(monitor);
		if (A->object_release)
			A->object_release(monitor);
	}
	return 0;
}

static int case_monitor_create_with_type_loopback(api* A) {
	const char* id = "monitor_create_with_type_loopback";
	if (!A->path_monitor_create_with_type || !A->path_get_status)
		return missing(id, "nw_path_monitor_create_with_type"), 0;
	capture cap;
	if (!capture_path(A, if_loopback, 0, &cap, true, 5000)) {
		pr(id, "no-path");
		return 0;
	}
	__block int count = 0;
	A->path_enumerate_interfaces(cap.path, ^bool(nw_obj interface) {
		(void)interface;
		count++;
		return true;
	});
	pr(id, "status=%d;uses_loopback=%d;interfaces=%d", A->path_get_status(cap.path),
		A->path_uses_interface_type(cap.path, if_loopback) ? 1 : 0, count);
	return 0;
}

static int case_monitor_create_with_type_cellular(api* A) {
	const char* id = "monitor_create_with_type_cellular";
	if (!A->path_monitor_create_with_type || !A->path_get_status)
		return missing(id, "nw_path_monitor_create_with_type"), 0;
	capture cap;
	if (!capture_path(A, if_cellular, 0, &cap, true, 5000)) {
		pr(id, "no-path");
		return 0;
	}
	pr(id, "status=%d;ipv4=%d;ipv6=%d", A->path_get_status(cap.path),
		A->path_has_ipv4 ? (A->path_has_ipv4(cap.path) ? 1 : 0) : -1,
		A->path_has_ipv6 ? (A->path_has_ipv6(cap.path) ? 1 : 0) : -1);
	return 0;
}

static int case_monitor_create_with_type_invalid(api* A) {
	const char* id = "monitor_create_with_type_invalid";
	if (!A->path_monitor_create_with_type)
		return missing(id, "nw_path_monitor_create_with_type"), 0;
	nw_obj monitor = A->path_monitor_create_with_type(99);
	pr(id, "null=%d", monitor ? 0 : 1);
	if (monitor && A->object_release)
		A->object_release(monitor);
	return 0;
}

static int case_monitor_delivers_on_queue(api* A) {
	const char* id = "monitor_delivers_on_queue";
	if (!A->path_monitor_create || !A->path_get_status)
		return missing(id, "nw_path_monitor_create"), 0;
	capture cap;
	if (!capture_path(A, use_default, 0, &cap, true, 5000)) {
		pr(id, "updates=0");
		return 0;
	}
	pr(id, "updates=%d;on_queue=%d;status=%d", cap.updates, cap.on_queue,
		A->path_get_status(cap.path));
	return 0;
}

static int case_monitor_start_without_queue(api* A) {
	const char* id = "monitor_start_without_queue";
	if (!A->path_monitor_create || !A->path_monitor_set_update_handler ||
		!A->path_monitor_start)
		return missing(id, "nw_path_monitor_create"), 0;
	__block int updates = 0;
	nw_obj monitor = A->path_monitor_create();
	A->path_monitor_set_update_handler(monitor, ^(nw_obj path) {
		(void)path;
		updates++;
	});
	A->path_monitor_start(monitor);
	/* give the monitor a moment: a path delivered on an internal queue would
	   arrive here */
	usleep(1500000);
	pr(id, "updates=%d", updates);
	if (A->path_monitor_cancel)
		A->path_monitor_cancel(monitor);
	if (A->object_release)
		A->object_release(monitor);
	return 0;
}

static int case_monitor_prohibit_all_types(api* A) {
	const char* id = "monitor_prohibit_all_types";
	if (!A->path_monitor_create || !A->path_monitor_prohibit_interface_type ||
		!A->path_get_status)
		return missing(id, "nw_path_monitor_prohibit_interface_type"), 0;
	capture cap;
	if (!capture_path(A, use_default, 0x1f, &cap, true, 5000)) {
		pr(id, "no-path");
		return 0;
	}
	__block int count = 0;
	__block char names[512];
	char* names_out = names;
	names[0] = '\0';
	A->path_enumerate_interfaces(cap.path, ^bool(nw_obj interface) {
		const char* name = A->interface_get_name ? A->interface_get_name(interface) : "(?)";
		size_t used = strlen(names_out);
		if (count < 12)
			snprintf(names_out + used, sizeof(names) - used, "%s%s", count ? "," : "",
				name ? name : "(null)");
		count++;
		return true;
	});
	pr(id, "status=%d;ipv4=%d;ipv6=%d;interfaces=%d;names=%s", A->path_get_status(cap.path),
		A->path_has_ipv4 && A->path_has_ipv4(cap.path) ? 1 : 0,
		A->path_has_ipv6 && A->path_has_ipv6(cap.path) ? 1 : 0, count,
		names[0] ? names : "(none)");
	return 0;
}

static int case_monitor_prohibit_real_types(api* A) {
	const char* id = "monitor_prohibit_real_types";
	if (!A->path_monitor_create || !A->path_monitor_prohibit_interface_type ||
		!A->path_get_status)
		return missing(id, "nw_path_monitor_prohibit_interface_type"), 0;
	capture cap;
	if (!capture_path(A, use_default, (1u << if_wifi) | (1u << if_cellular) | (1u << if_wired),
			&cap, true, 5000)) {
		pr(id, "no-path");
		return 0;
	}
	__block int count = 0;
	__block char names[512];
	char* names_out = names;
	names[0] = '\0';
	A->path_enumerate_interfaces(cap.path, ^bool(nw_obj interface) {
		const char* name = A->interface_get_name ? A->interface_get_name(interface) : "(?)";
		size_t used = strlen(names_out);
		if (count < 12)
			snprintf(names_out + used, sizeof(names) - used, "%s%s", count ? "," : "",
				name ? name : "(null)");
		count++;
		return true;
	});
	pr(id, "status=%d;ipv4=%d;interfaces=%d;names=%s", A->path_get_status(cap.path),
		A->path_has_ipv4 && A->path_has_ipv4(cap.path) ? 1 : 0, count,
		names[0] ? names : "(none)");
	return 0;
}

static int case_monitor_prohibit_wifi_only(api* A) {
	const char* id = "monitor_prohibit_wifi_only";
	if (!A->path_monitor_create || !A->path_monitor_prohibit_interface_type ||
		!A->path_get_status)
		return missing(id, "nw_path_monitor_prohibit_interface_type"), 0;
	capture cap;
	if (!capture_path(A, use_default, 1u << if_wifi, &cap, true, 5000)) {
		pr(id, "no-path");
		return 0;
	}
	__block int count = 0;
	__block char names[512];
	char* names_out = names;
	names[0] = '\0';
	A->path_enumerate_interfaces(cap.path, ^bool(nw_obj interface) {
		const char* name = A->interface_get_name ? A->interface_get_name(interface) : "(?)";
		size_t used = strlen(names_out);
		if (count < 12)
			snprintf(names_out + used, sizeof(names) - used, "%s%s", count ? "," : "",
				name ? name : "(null)");
		count++;
		return true;
	});
	pr(id, "status=%d;ipv4=%d;ipv6=%d;wifi=%d;wired=%d;interfaces=%d;names=%s",
		A->path_get_status(cap.path),
		A->path_has_ipv4 && A->path_has_ipv4(cap.path) ? 1 : 0,
		A->path_has_ipv6 && A->path_has_ipv6(cap.path) ? 1 : 0,
		A->path_uses_interface_type ? (A->path_uses_interface_type(cap.path, if_wifi) ? 1 : 0) : -1,
		A->path_uses_interface_type ? (A->path_uses_interface_type(cap.path, if_wired) ? 1 : 0) : -1,
		count, names[0] ? names : "(none)");
	return 0;
}

static int case_monitor_create_with_type_wifi(api* A) {
	const char* id = "monitor_create_with_type_wifi";
	if (!A->path_monitor_create_with_type || !A->path_get_status)
		return missing(id, "nw_path_monitor_create_with_type"), 0;
	capture cap;
	if (!capture_path(A, if_wifi, 0, &cap, true, 5000)) {
		pr(id, "no-path");
		return 0;
	}
	pr(id, "status=%d;ipv4=%d", A->path_get_status(cap.path),
		A->path_has_ipv4 && A->path_has_ipv4(cap.path) ? 1 : 0);
	return 0;
}

static int case_monitor_update_handler_null(api* A) {
	const char* id = "monitor_update_handler_null";
	if (!A->path_monitor_create || !A->path_monitor_set_update_handler ||
		!A->path_monitor_start)
		return missing(id, "nw_path_monitor_set_update_handler"), 0;
	__block int updates = 0;
	nw_obj monitor = A->path_monitor_create();
	dispatch_queue_t queue = dispatch_queue_create("nw-oracle-probe-null2", DISPATCH_QUEUE_SERIAL);
	A->path_monitor_set_queue(monitor, queue);
	A->path_monitor_set_update_handler(monitor, ^(nw_obj path) {
		(void)path;
		updates++;
	});
	/* SDK note on the cancel handler says a NULL handler removes it; the
	   update handler's documentation does not say that */
	A->path_monitor_set_update_handler(monitor, NULL);
	A->path_monitor_start(monitor);
	usleep(1500000);
	pr(id, "updates=%d", updates);
	A->path_monitor_cancel(monitor);
	dispatch_sync(queue, ^{});
	if (A->object_release)
		A->object_release(monitor);
	return 0;
}

static int case_monitor_cancel_handler_once(api* A) {
	const char* id = "monitor_cancel_handler_once";
	if (!A->path_monitor_create || !A->path_monitor_set_cancel_handler ||
		!A->path_monitor_cancel)
		return missing(id, "nw_path_monitor_set_cancel_handler"), 0;
	capture cap;
	if (!capture_path(A, use_default, 0, &cap, true, 5000)) {
		pr(id, "no-path");
		return 0;
	}
	int after_first_cancel = cap.cancels;
	nw_obj monitor = capture_monitor(&cap);
	A->path_monitor_cancel(monitor);          /* second cancel must be harmless */
	dispatch_sync(cap.queue, ^{});
	pr(id, "cancels_after_first=%d;cancels_after_second=%d",
		after_first_cancel, cap.cancels);
	return 0;
}

static int case_monitor_null_handlers(api* A) {
	const char* id = "monitor_null_handlers";
	if (!A->path_monitor_create || !A->path_monitor_set_update_handler ||
		!A->path_monitor_set_cancel_handler || !A->path_monitor_start)
		return missing(id, "nw_path_monitor_set_update_handler"), 0;
	__block int updates = 0;
	__block int cancels = 0;
	nw_obj monitor = A->path_monitor_create();
	dispatch_queue_t queue = dispatch_queue_create("nw-oracle-probe-null", DISPATCH_QUEUE_SERIAL);
	A->path_monitor_set_queue(monitor, queue);
	A->path_monitor_set_update_handler(monitor, ^(nw_obj path) {
		(void)path;
		updates++;
	});
	A->path_monitor_set_cancel_handler(monitor, ^{
		cancels++;
	});
	/* documented: a NULL handler removes the handler */
	A->path_monitor_set_update_handler(monitor, NULL);
	A->path_monitor_set_cancel_handler(monitor, NULL);
	A->path_monitor_start(monitor);
	A->path_monitor_cancel(monitor);
	dispatch_sync(queue, ^{});
	pr(id, "updates=%d;cancels=%d", updates, cancels);
	if (A->object_release)
		A->object_release(monitor);
	return 0;
}

static int case_monitor_null_api(api* A) {
	const char* id = "monitor_null_api";
	if (!A->path_monitor_set_queue || !A->path_monitor_set_update_handler ||
		!A->path_monitor_set_cancel_handler || !A->path_monitor_prohibit_interface_type ||
		!A->path_monitor_start || !A->path_monitor_cancel)
		return missing(id, "nw_path_monitor_*"), 0;
	A->path_monitor_set_queue(NULL, dispatch_get_main_queue());
	A->path_monitor_set_queue(NULL, NULL);
	A->path_monitor_set_update_handler(NULL, NULL);
	A->path_monitor_set_cancel_handler(NULL, NULL);
	A->path_monitor_prohibit_interface_type(NULL, if_cellular);
	A->path_monitor_start(NULL);
	A->path_monitor_cancel(NULL);
	pr(id, "survived=1");
	return 0;
}

static int case_monitor_ethernet_channel(api* A) {
	const char* id = "monitor_ethernet_channel";
	if (!A->path_monitor_create_for_ethernet_channel)
		return missing(id, "nw_path_monitor_create_for_ethernet_channel"), 0;
	nw_obj monitor = A->path_monitor_create_for_ethernet_channel();
	if (!monitor) {
		pr(id, "null=1");
		return 0;
	}
	/* the documented restriction: this monitor enumerates the interfaces
	   that support an Ethernet channel, so it needs a queue and a handler
	   like any other monitor */
	__block capture cap;
	cap.A = A;
	cap.monitor = monitor;
	cap.updates = 0;
	cap.cancels = 0;
	cap.path = NULL;
	cap.queue = dispatch_queue_create("nw-oracle-probe-eth", DISPATCH_QUEUE_SERIAL);
	cap.got_update = dispatch_semaphore_create(0);
	cap.got_cancel = dispatch_semaphore_create(0);
	A->path_monitor_set_queue(monitor, cap.queue);
	A->path_monitor_set_update_handler(monitor, ^(nw_obj path) {
		cap.updates++;
		if (cap.updates == 1) {
			if (path && cap.A->object_retain)
				cap.path = cap.A->object_retain(path);
			dispatch_semaphore_signal(cap.got_update);
		}
	});
	A->path_monitor_start(monitor);
	dispatch_semaphore_wait(cap.got_update,
		dispatch_time(DISPATCH_TIME_NOW, (int64_t)5000 * NSEC_PER_MSEC));
	A->path_monitor_cancel(monitor);
	dispatch_sync(cap.queue, ^{});
	__block int count = -1;
	if (cap.path) {
		count = 0;
		A->path_enumerate_interfaces(cap.path, ^bool(nw_obj interface) {
			(void)interface;
			count++;
			return true;
		});
	}
	pr(id, "null=0;updates=%d;status=%d;interfaces=%d", cap.updates,
		cap.path && A->path_get_status ? A->path_get_status(cap.path) : -1, count);
	return 0;
}

static int case_error_create_posix(api* A) {
	const char* id = "error_create_posix";
	if (!A->error_create_posix_error)
		return missing(id, "nw_error_create_posix_error"), 0;
	nw_obj error = A->error_create_posix_error(EINVAL);
	pr(id, "null=%d", error ? 0 : 1);
	if (error && A->object_release)
		A->object_release(error);
	return 0;
}

static int case_error_posix_domain_code(api* A) {
	const char* id = "error_posix_domain_code";
	if (!A->error_get_error_domain || !A->error_get_error_code)
		return missing(id, "nw_error_get_error_domain"), 0;
	nw_obj error = NULL;
	const char* how = "none";
	if (A->error_create_posix_error) {
		error = A->error_create_posix_error(EINVAL);
		how = "create_posix";
	}
	if (!error && A->darling_error_create) {
		/* Darling keeps the public posix creator as a stub; the patched unit
		   provides this internal constructor for the same object */
		error = A->darling_error_create(err_domain_posix, EINVAL);
		how = "darling_create";
	}
	if (!error) {
		pr(id, "null=1;via=%s", how);
		return 0;
	}
	pr(id, "domain=%d;code=%d;via=%s", A->error_get_error_domain(error),
		A->error_get_error_code(error), how);
	if (A->object_release)
		A->object_release(error);
	return 0;
}

static int case_error_getters_null(api* A) {
	const char* id = "error_getters_null";
	if (!A->error_get_error_domain || !A->error_get_error_code)
		return missing(id, "nw_error_get_error_domain"), 0;
	pr(id, "domain=%d;code=%d", A->error_get_error_domain(NULL),
		A->error_get_error_code(NULL));
	return 0;
}

/* ----------------------------------------------------------------- driver */

typedef struct {
	const char* id;
	int (*run)(api*);
} case_entry;

static const case_entry cases[] = {
	{ "iface_create_name_lo0", case_iface_create_name_lo0 },
	{ "iface_create_name_host", case_iface_create_name_host },
	{ "iface_create_name_missing", case_iface_create_name_missing },
	{ "iface_create_name_empty", case_iface_create_name_empty },
	{ "iface_create_name_null", case_iface_create_name_null },
	{ "iface_create_index_1", case_iface_create_index_1 },
	{ "iface_create_index_0", case_iface_create_index_0 },
	{ "iface_create_index_bogus", case_iface_create_index_bogus },
	{ "iface_getters_null", case_iface_getters_null },
	{ "path_status", case_path_status },
	{ "path_ip_families", case_path_ip_families },
	{ "path_has_dns", case_path_has_dns },
	{ "path_constraints", case_path_constraints },
	{ "path_unsatisfied_reason", case_path_unsatisfied_reason },
	{ "path_link_quality", case_path_link_quality },
	{ "path_uses_interface_type", case_path_uses_interface_type },
	{ "path_enumerate_interfaces", case_path_enumerate_interfaces },
	{ "path_enumerate_gateways", case_path_enumerate_gateways },
	{ "path_is_equal", case_path_is_equal },
	{ "path_null_getters", case_path_null_getters },
	{ "path_null_enumerate", case_path_null_enumerate },
	{ "path_null_block", case_path_null_block },
	{ "monitor_create", case_monitor_create },
	{ "monitor_create_with_type_loopback", case_monitor_create_with_type_loopback },
	{ "monitor_create_with_type_cellular", case_monitor_create_with_type_cellular },
	{ "monitor_create_with_type_invalid", case_monitor_create_with_type_invalid },
	{ "monitor_delivers_on_queue", case_monitor_delivers_on_queue },
	{ "monitor_start_without_queue", case_monitor_start_without_queue },
	{ "monitor_prohibit_all_types", case_monitor_prohibit_all_types },
	{ "monitor_prohibit_real_types", case_monitor_prohibit_real_types },
	{ "monitor_prohibit_wifi_only", case_monitor_prohibit_wifi_only },
	{ "monitor_create_with_type_wifi", case_monitor_create_with_type_wifi },
	{ "monitor_update_handler_null", case_monitor_update_handler_null },
	{ "monitor_cancel_handler_once", case_monitor_cancel_handler_once },
	{ "monitor_null_handlers", case_monitor_null_handlers },
	{ "monitor_null_api", case_monitor_null_api },
	{ "monitor_ethernet_channel", case_monitor_ethernet_channel },
	{ "error_create_posix", case_error_create_posix },
	{ "error_posix_domain_code", case_error_posix_domain_code },
	{ "error_getters_null", case_error_getters_null },
};

int main(int argc, char** argv) {
	if (argc < 2) {
		fprintf(stderr, "usage: %s <library-path> [case-id]\n", argv[0]);
		return 2;
	}
	if (argc < 3) {
		for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
			printf("%s\n", cases[i].id);
		return 0;
	}
	void* handle = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL | RTLD_FIRST);
	if (!handle) {
		fprintf(stderr, "dlopen(%s) failed: %s\n", argv[1], dlerror());
		return 3;
	}
	api A;
	memset(&A, 0, sizeof(A));
	A.handle = handle;
	A.path = argv[1];
	api_load(&A);
	for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
		if (strcmp(cases[i].id, argv[2]) == 0)
			return cases[i].run(&A);
	}
	fprintf(stderr, "unknown case: %s\n", argv[2]);
	return 2;
}
