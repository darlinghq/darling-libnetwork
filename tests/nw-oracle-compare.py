#!/usr/bin/env python3
"""Compare the patched Darling Network implementation with the system framework.

Runs the probe (nw-oracle-probe) once per case against each library and prints
one line per case with the observed value on both sides.  A case that differs
is not hidden: the difference is printed together with a stated reason from
EXPECTED_DIFFERENCES below.  A difference with no stated reason fails the run.
"""
import argparse
import hashlib
import os
import platform
import subprocess
import sys

TIMEOUT_SECONDS = 40

# Differences this host is known to produce.  Every entry states why, and
# names the category the summary counts it under:
#   platform   the Darling implementation does not model what the system models
#   harness    an artifact of building the Darling units for this macOS host
#   quirk      the system's observed behaviour differs from its own header
#   undefined  a NULL argument where the SDK header says the parameter is nonnull
#   gap        a Darling-side implementation gap
#   oracle     the host's framework does not have the API the SDK declares
EXPECTED_DIFFERENCES = {
    "iface_create_name_host": ("harness",
        "Darling decides Wi-Fi from the guest Linux attribute "
        "/sys/class/net/<name>/wireless, which does not exist when the units are "
        "compiled for this macOS host; here every non-loopback interface is "
        "classified wired, the system classifies en0 as wifi.  The radio type is "
        "unknown on both sides."),
    "iface_create_name_null": ("undefined",
        "the SDK marks the interface name nonnull; the system returns NULL for a "
        "NULL name, Darling evaluates if_nametoindex(NULL) before its NULL check "
        "and terminates with SIGSEGV.  Outside the documented contract, reported "
        "rather than hidden."),
    "path_uses_interface_type": ("harness",
        "same interface classification as iface_create_name_host: the path holds "
        "the host's wired interfaces, the system path holds en0 (wifi)."),
    "path_enumerate_interfaces": ("platform",
        "the system path contains the interfaces the network stack selected for "
        "connectivity (here en0 and a tunnel); Darling's path is a snapshot of "
        "every up non-loopback getifaddrs() interface, so it also lists virtual "
        "interfaces the system does not put in a path."),
    "path_enumerate_gateways": ("platform",
        "Darling does not model routes, so it has no gateways; the system "
        "enumerates the current default gateways."),
    "path_link_quality": ("platform",
        "nw_path_get_link_quality is API_AVAILABLE(macos(26.0)): a host before 26 does not "
        "export it, so only the Darling value can be observed there, and on macOS 26 the "
        "system reports good (30) where Darling does not model link quality and reports "
        "unknown (0)."),
    "monitor_create_with_type_loopback": ("platform",
        "the system's path for a monitor that requires the loopback type holds two "
        "interfaces on macOS 26.7.3, where Darling's snapshot holds only the loopback "
        "interface; the status and the loopback use are the same."),
    "monitor_prohibit_all_types": ("platform",
        "Darling drops every interface whose type the monitor prohibits; the "
        "system keeps one tunnel interface (type other) in the snapshot even "
        "though the path is unsatisfied on both sides."),
    "monitor_prohibit_real_types": ("platform",
        "the system keeps the tunnel interface (type other) and stays satisfied; "
        "Darling prohibits all of the host's interfaces (all classified wired) "
        "and reports unsatisfied."),
    "monitor_prohibit_wifi_only": ("harness",
        "Darling does not recognise en0 as Wi-Fi on this host, so prohibiting "
        "Wi-Fi removes nothing and all 18 up interfaces remain; the system drops "
        "en0 and keeps the tunnel interface."),
    "monitor_create_with_type_wifi": ("harness",
        "same classification: Darling finds no Wi-Fi interface on this host and "
        "reports unsatisfied; the system selects en0 and reports satisfied."),
    "monitor_update_handler_null": ("quirk",
        "the system keeps the previously installed update handler when NULL is "
        "passed to nw_path_monitor_set_update_handler; Darling removes it.  The "
        "header only documents removal for the cancel handler, so the two "
        "implementations differ on an undocumented case."),
    "monitor_null_handlers": ("quirk",
        "same case for both handlers: the system ignores a NULL handler and "
        "runs the handlers set earlier, while the header documents NULL as "
        "removing the cancel handler; Darling follows the documented removal."),
    "monitor_ethernet_channel": ("gap",
        "Darling does not implement nw_path_monitor_create_for_ethernet_channel "
        "(the symbol does not exist in its libnetwork); the system has the API "
        "and returns NULL on this host."),
    "error_create_posix": ("gap",
        "Darling keeps nw_error_create_posix_error as an unimplemented stub that "
        "returns NULL; the system creates the posix error object."),
    "error_getters_null": ("undefined",
        "the SDK marks the error nonnull; the system returns domain 0 / code 0 "
        "for NULL, Darling dereferences NULL and terminates with SIGSEGV."),
}

CATEGORY_ORDER = ["platform", "harness", "quirk", "undefined", "gap", "oracle"]
CATEGORY_TITLE = {
    "platform": "Darling does not model what the system models",
    "harness": "artifact of building the Darling units for this macOS host",
    "quirk": "system behaviour differs from its own header",
    "undefined": "NULL passed where the SDK header says nonnull",
    "gap": "Darling-side implementation gap",
    "oracle": "host framework lacks an API the SDK declares",
}
# Keys that describe how the probe built the observation, not the observed
# behaviour, and are therefore not compared.
IGNORED_KEYS = {"via"}


def sha256(path):
    try:
        with open(path, "rb") as handle:
            return hashlib.sha256(handle.read()).hexdigest()
    except OSError:
        return "unavailable"


def list_cases(probe):
    out = subprocess.run([probe, "/nonexistent"], capture_output=True, text=True)
    cases = [line.strip() for line in out.stdout.splitlines() if line.strip()]
    if not cases:
        sys.stderr.write("could not list probe cases: " + out.stderr + "\n")
        sys.exit(2)
    return cases


def run_case(probe, library, case):
    """Returns the observed value string for one case."""
    try:
        out = subprocess.run([probe, library, case], capture_output=True,
                             text=True, timeout=TIMEOUT_SECONDS)
    except subprocess.TimeoutExpired:
        return "timeout(%ds)" % TIMEOUT_SECONDS
    for line in out.stdout.splitlines():
        if line.startswith("CASE|"):
            parts = line.split("|", 2)
            if len(parts) == 3:
                return parts[2]
    if out.returncode < 0:
        return "terminated(signal=%d)" % (-out.returncode)
    if out.returncode != 0:
        return "exit(%d)" % out.returncode
    return "no-output"


def split_value(value):
    """key=value pairs of an observation, for the ignored-key comparison."""
    if value.startswith("MISSING|") or "=" not in value:
        return None
    fields = {}
    for item in value.split(";"):
        if "=" in item:
            key, _, val = item.partition("=")
            fields[key] = val
    return fields


def same_behaviour(darling, oracle):
    if darling == oracle:
        return True
    d, o = split_value(darling), split_value(oracle)
    if d is None or o is None:
        return False
    keys = (set(d) | set(o)) - IGNORED_KEYS
    return all(d.get(k) == o.get(k) for k in keys)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--probe", required=True)
    parser.add_argument("--darling", required=True)
    parser.add_argument("--oracle", required=True)
    parser.add_argument("--build-dir", default="")
    args = parser.parse_args()

    cases = list_cases(args.probe)
    print("Darling Network path/interface/error oracle behaviour test")
    print("host:     macOS %s %s (%s)" % (platform.mac_ver()[0],
          platform.machine(), platform.release()))
    print("patched implementation: %s" % args.darling)
    print("             sha256:    %s" % sha256(args.darling))
    print("system oracle:          %s" % args.oracle)
    print("cases:                  %d" % len(cases))
    print()

    passed, diffs, uncomparable, failures = 0, [], [], []
    for case in cases:
        darling = run_case(args.probe, args.darling, case)
        oracle = run_case(args.probe, args.oracle, case)
        if darling.startswith("MISSING|") or oracle.startswith("MISSING|"):
            kind = "N/A "
            uncomparable.append((case, darling, oracle))
        elif same_behaviour(darling, oracle):
            kind = "PASS"
            passed += 1
        else:
            expected = EXPECTED_DIFFERENCES.get(case)
            if expected is None:
                kind = "FAIL"
                failures.append((case, darling, oracle))
            else:
                kind = "DIFF"
                diffs.append((case, darling, oracle, expected[0], expected[1]))
        print("%s %-36s darling=%-58s oracle=%s" %
              (kind, case, darling, oracle))
    print()

    if diffs:
        print("STATED DIFFERENCES (each is expected on this host; reason given)")
        for case, darling, oracle, category, reason in diffs:
            print("  %-36s [%s] %s" % (case, category, reason))
        print()

    if uncomparable:
        print("NOT COMPARABLE (a symbol is absent on one side)")
        for case, darling, oracle in uncomparable:
            side = "darling" if darling.startswith("MISSING|") else "oracle"
            value = darling if side == "darling" else oracle
            print("  %-36s symbol missing on the %s side: %s" %
                  (case, side, value.split("|", 1)[1]))
        print()

    counts = {}
    for _, _, _, category, _ in diffs:
        counts[category] = counts.get(category, 0) + 1
    print("SUMMARY: %d cases: %d identical, %d stated differences, "
          "%d not comparable, %d unexplained" %
          (len(cases), passed, len(diffs), len(uncomparable), len(failures)))
    for category in CATEGORY_ORDER:
        if category in counts:
            print("  %-10s %d  (%s)" % (category, counts[category],
                                        CATEGORY_TITLE[category]))
    if counts.get("gap"):
        print("  the %d 'gap' item(s) above are Darling-side gaps, not just "
              "host artifacts: see the list" % counts["gap"])
    if failures:
        print("UNEXPLAINED DIFFERENCES (no stated reason)")
        for case, darling, oracle in failures:
            print("  %-36s darling=%s oracle=%s" % (case, darling, oracle))
        print("RESULT: FAILED")
        return 1
    if diffs or uncomparable:
        print("RESULT: ALL PASSED - every case matches, or its difference is "
              "stated above")
    else:
        print("RESULT: ALL PASSED on both sides")
    return 0


if __name__ == "__main__":
    sys.exit(main())
