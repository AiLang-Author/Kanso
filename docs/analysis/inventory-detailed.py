#!/usr/bin/env python3
"""Kanso kernel dependency inventory for Kanso transformation feasibility."""

import os
import re
import sys
import json
from collections import defaultdict, Counter
from pathlib import Path

KANSO_SRC = "/home/bob/Kanso-Linux-bridge/downloads/kanso_sources"

# Directories to scan (userland only - skip kernel/boot internals)
SCAN_DIRS = [
    "src/kits",       # BeOS/Kanso API kits (app, interface, storage, etc.)
    "src/servers",     # app_server, registrar, media_server, etc.
    "src/apps",        # native applications
    "src/preferences", # preference panels
    "src/add-ons",     # add-ons (translators, media codecs, etc.)
    "src/bin",         # command-line utilities
    "src/libs",        # shared libraries
    "src/tests",       # test code
    "src/tools",       # build/dev tools
]

# Also scan as a separate category: system-level but not pure kernel
SYSTEM_SCAN_DIRS = [
    "src/system/libroot",          # C library / runtime
    "src/system/runtime_loader",   # ELF loader
    "src/system/boot",             # boot loader
    "src/system/kernel",           # kernel itself (for reference)
]

# Source file extensions
SRC_EXTS = {'.cpp', '.cc', '.c', '.cxx', '.h', '.hpp', '.hxx'}

# ---- Kernel dependency patterns ----

# Category: Direct kernel syscalls (_kern_*)
KERN_SYSCALL = re.compile(r'\b_kern_(\w+)\b')

# Category: Public kernel API functions
AREA_FUNCS = [
    'create_area', 'clone_area', 'find_area', 'area_for', 'delete_area',
    'resize_area', 'set_area_protection', '_get_area_info', '_get_next_area_info',
    'get_area_info', 'get_next_area_info',
]
PORT_FUNCS = [
    'create_port', 'find_port', 'read_port', 'read_port_etc', 'write_port',
    'write_port_etc', 'close_port', 'delete_port', 'port_buffer_size',
    'port_buffer_size_etc', 'port_count', 'set_port_owner',
    '_get_port_info', '_get_next_port_info', 'get_port_info', 'get_next_port_info',
    '_get_port_message_info_etc', 'get_port_message_info_etc',
]
SEM_FUNCS = [
    'create_sem', 'delete_sem', 'acquire_sem', 'acquire_sem_etc',
    'release_sem', 'release_sem_etc', 'switch_sem', 'switch_sem_etc',
    'get_sem_count', 'set_sem_owner',
    '_get_sem_info', '_get_next_sem_info', 'get_sem_info', 'get_next_sem_info',
]
TEAM_FUNCS = [
    'kill_team', '_get_team_info', '_get_next_team_info',
    'get_team_info', 'get_next_team_info',
    '_get_team_usage_info', 'get_team_usage_info',
]
THREAD_FUNCS = [
    'spawn_thread', 'kill_thread', 'resume_thread', 'suspend_thread',
    'rename_thread', 'set_thread_priority', 'exit_thread',
    'wait_for_thread', 'wait_for_thread_etc', 'on_exit_thread',
    'find_thread', 'send_data', 'receive_data', 'has_data',
    'snooze', 'snooze_etc', 'snooze_until',
    '_get_thread_info', '_get_next_thread_info',
    'get_thread_info', 'get_next_thread_info',
    'get_pthread_thread_id',
]
TIME_FUNCS = [
    'real_time_clock', 'set_real_time_clock', 'real_time_clock_usecs',
    'system_time', 'system_time_nsecs',
]
SYSINFO_FUNCS = [
    'get_system_info', '_get_cpu_info_etc', 'get_cpu_info',
    'get_cpu_topology_info', 'get_cpuid',
    'is_computer_on', 'is_computer_on_fire',
]
SIGNAL_FUNCS = ['send_signal', 'set_signal_stack']
ALARM_FUNCS = ['set_alarm']
DEBUG_FUNCS = ['debugger', 'disable_debugger', 'debug_printf', 'debug_vprintf',
               'ktrace_printf', 'ktrace_vprintf']
WAIT_FUNCS = ['wait_for_objects', 'wait_for_objects_etc']
IMAGE_FUNCS = ['load_image', 'load_add_on', 'unload_add_on', 'get_image_info',
               'get_next_image_info', '_get_image_info', '_get_next_image_info',
               'get_image_symbol', 'get_nth_image_symbol']

ALL_PUBLIC_API = {
    'area': AREA_FUNCS,
    'port': PORT_FUNCS,
    'semaphore': SEM_FUNCS,
    'team': TEAM_FUNCS,
    'thread': THREAD_FUNCS,
    'time': TIME_FUNCS,
    'sysinfo': SYSINFO_FUNCS,
    'signal': SIGNAL_FUNCS,
    'alarm': ALARM_FUNCS,
    'debugger': DEBUG_FUNCS,
    'wait_objects': WAIT_FUNCS,
    'image': IMAGE_FUNCS,
}

# Category: Kernel-specific types
KERNEL_TYPES = [
    'area_id', 'port_id', 'sem_id', 'team_id', 'thread_id', 'image_id',
    'area_info', 'port_info', 'sem_info', 'team_info', 'thread_info',
    'team_usage_info', 'port_message_info', 'system_info', 'image_info',
    'object_wait_info', 'thread_state', 'thread_func',
    'bigtime_t', 'nanotime_t', 'status_t',
]

# Category: Higher-level C++ kernel wrappers
CPP_WRAPPERS = [
    'BLocker', 'BAutolock',
    'BPortLink', 'PortLink',
    'BPrivate::PortLink', 'BPrivate::AppServerLink',
]

# Category: Kanso-specific constants
KERNEL_CONSTANTS = re.compile(
    r'\b(B_INFINITE_TIMEOUT|B_RELATIVE_TIMEOUT|B_ABSOLUTE_TIMEOUT|'
    r'B_NO_LOCK|B_LAZY_LOCK|B_FULL_LOCK|B_CONTIGUOUS|B_LOMEM|'
    r'B_ANY_ADDRESS|B_EXACT_ADDRESS|B_BASE_ADDRESS|B_CLONE_ADDRESS|B_ANY_KERNEL_ADDRESS|'
    r'B_READ_AREA|B_WRITE_AREA|B_EXECUTE_AREA|B_STACK_AREA|B_CLONEABLE_AREA|'
    r'B_CAN_INTERRUPT|B_CHECK_PERMISSION|B_DO_NOT_RESCHEDULE|B_RELEASE_ALL|'
    r'B_IDLE_PRIORITY|B_LOW_PRIORITY|B_NORMAL_PRIORITY|B_DISPLAY_PRIORITY|'
    r'B_URGENT_DISPLAY_PRIORITY|B_REAL_TIME_DISPLAY_PRIORITY|B_URGENT_PRIORITY|B_REAL_TIME_PRIORITY|'
    r'B_CURRENT_TEAM|B_SYSTEM_TEAM|'
    r'B_THREAD_RUNNING|B_THREAD_READY|B_THREAD_RECEIVING|B_THREAD_ASLEEP|B_THREAD_SUSPENDED|B_THREAD_WAITING|'
    r'B_ONE_SHOT_ABSOLUTE_ALARM|B_ONE_SHOT_RELATIVE_ALARM|B_PERIODIC_ALARM|'
    r'B_OBJECT_TYPE_FD|B_OBJECT_TYPE_SEMAPHORE|B_OBJECT_TYPE_PORT|B_OBJECT_TYPE_THREAD|'
    r'B_EVENT_READ|B_EVENT_WRITE|B_EVENT_ERROR|B_EVENT_ACQUIRE_SEMAPHORE|B_EVENT_INVALID|'
    r'B_TIMEOUT_REAL_TIME_BASE|B_SYSTEM_TIMEBASE|'
    r'B_PAGE_SIZE)\b'
)

# Category: Kernel header includes
KERNEL_INCLUDES = re.compile(
    r'#\s*include\s+[<"]('
    r'OS\.h|KernelKit\.h|'
    r'kernel/OS\.h|kernel/image\.h|kernel/scheduler\.h|'
    r'private/system/syscalls\.h|'
    r'syscalls\.h'
    r')[>"]'
)


def classify_dir(relpath):
    """Return 'userland', 'system', or 'kernel' based on directory."""
    if relpath.startswith('src/system/kernel'):
        return 'kernel'
    if relpath.startswith('src/system/boot'):
        return 'boot'
    if relpath.startswith('src/system/libroot'):
        return 'libroot'
    if relpath.startswith('src/system/runtime_loader'):
        return 'runtime_loader'
    return 'userland'


def scan_file(filepath, root):
    """Scan a single source file for kernel dependencies."""
    relpath = os.path.relpath(filepath, root)
    hits = []

    try:
        with open(filepath, 'r', errors='replace') as f:
            lines = f.readlines()
    except (IOError, OSError):
        return relpath, hits

    for lineno, line in enumerate(lines, 1):
        stripped = line.strip()
        if not stripped or stripped.startswith('//'):
            continue

        # Check _kern_ syscalls
        for m in KERN_SYSCALL.finditer(line):
            hits.append({
                'line': lineno,
                'category': 'kern_syscall',
                'subcategory': '_kern_' + m.group(1),
                'match': m.group(0),
            })

        # Check public API functions
        for cat, funcs in ALL_PUBLIC_API.items():
            for func in funcs:
                # Match as word boundary (function call or declaration)
                pattern = r'\b' + re.escape(func) + r'\b'
                if re.search(pattern, line):
                    # Avoid false positives in comments
                    code = line.split('//')[0] if '//' in line else line
                    if re.search(pattern, code):
                        hits.append({
                            'line': lineno,
                            'category': 'public_api',
                            'subcategory': cat,
                            'match': func,
                        })

        # Check kernel types (but not in typedef lines - those are declarations)
        for typ in KERNEL_TYPES:
            pattern = r'\b' + re.escape(typ) + r'\b'
            if re.search(pattern, line):
                code = line.split('//')[0] if '//' in line else line
                if re.search(pattern, code):
                    hits.append({
                        'line': lineno,
                        'category': 'kernel_type',
                        'subcategory': typ,
                        'match': typ,
                    })

        # Check C++ wrappers
        for wrapper in CPP_WRAPPERS:
            if wrapper in line:
                code = line.split('//')[0] if '//' in line else line
                if wrapper in code:
                    hits.append({
                        'line': lineno,
                        'category': 'cpp_wrapper',
                        'subcategory': wrapper,
                        'match': wrapper,
                    })

        # Check kernel constants
        for m in KERNEL_CONSTANTS.finditer(line):
            code = line.split('//')[0] if '//' in line else line
            if m.group(1) in code:
                hits.append({
                    'line': lineno,
                    'category': 'kernel_constant',
                    'subcategory': m.group(1),
                    'match': m.group(0),
                })

        # Check kernel includes
        m = KERNEL_INCLUDES.search(line)
        if m:
            hits.append({
                'line': lineno,
                'category': 'kernel_include',
                'subcategory': m.group(1),
                'match': m.group(0),
            })

    return relpath, hits


def main():
    root = KANSO_SRC

    # Collect all source files
    all_dirs = SCAN_DIRS + SYSTEM_SCAN_DIRS

    files_by_zone = defaultdict(list)

    for scan_dir in all_dirs:
        full = os.path.join(root, scan_dir)
        if not os.path.isdir(full):
            print(f"SKIP (not found): {scan_dir}", file=sys.stderr)
            continue
        for dirpath, _, filenames in os.walk(full):
            for fn in filenames:
                if os.path.splitext(fn)[1].lower() in SRC_EXTS:
                    filepath = os.path.join(dirpath, fn)
                    relpath = os.path.relpath(filepath, root)
                    zone = classify_dir(relpath)
                    files_by_zone[zone].append(filepath)

    # Scan all files
    results = {}  # relpath -> {'zone': ..., 'hits': [...]}

    total_files = sum(len(v) for v in files_by_zone.values())
    scanned = 0

    for zone, filepaths in files_by_zone.items():
        for filepath in filepaths:
            relpath, hits = scan_file(filepath, root)
            if hits:
                results[relpath] = {'zone': zone, 'hits': hits}
            scanned += 1
            if scanned % 500 == 0:
                print(f"  Scanned {scanned}/{total_files}...", file=sys.stderr)

    # ========================================
    # ANALYSIS
    # ========================================

    print("=" * 78)
    print("KANSO KERNEL DEPENDENCY INVENTORY")
    print("=" * 78)
    print()

    # Zone summary
    print("SOURCE FILE COUNTS BY ZONE:")
    for zone in ['userland', 'libroot', 'runtime_loader', 'boot', 'kernel']:
        total = len(files_by_zone.get(zone, []))
        affected = sum(1 for r in results.values() if r['zone'] == zone)
        print(f"  {zone:20s}: {total:5d} files, {affected:5d} with kernel deps ({100*affected/max(total,1):.1f}%)")
    print()

    # ---- USERLAND FOCUS ----
    # This is what matters for the transformation

    userland_results = {k: v for k, v in results.items() if v['zone'] == 'userland'}

    print("=" * 78)
    print("USERLAND KERNEL DEPENDENCY ANALYSIS")
    print(f"(Files with kernel dependencies: {len(userland_results)} / {len(files_by_zone.get('userland', []))})")
    print("=" * 78)
    print()

    # Count by category
    cat_counts = Counter()
    subcat_counts = defaultdict(Counter)
    func_file_map = defaultdict(set)  # func -> set of files
    dir_counts = Counter()            # top-level src dir -> total hits

    for relpath, data in userland_results.items():
        topdir = '/'.join(relpath.split('/')[:2])  # e.g. "src/kits"
        for hit in data['hits']:
            cat_counts[hit['category']] += 1
            subcat_counts[hit['category']][hit['subcategory']] += 1
            func_file_map[hit['match']].add(relpath)
            dir_counts[topdir] += 1

    total_hits = sum(cat_counts.values())
    print(f"TOTAL KERNEL DEPENDENCY HITS IN USERLAND: {total_hits}")
    print()

    print("BY CATEGORY:")
    for cat, count in cat_counts.most_common():
        print(f"  {cat:25s}: {count:6d} hits")
    print()

    print("BY SOURCE DIRECTORY:")
    for d, count in dir_counts.most_common():
        print(f"  {d:30s}: {count:6d} hits")
    print()

    # Detailed breakdown: public API
    print("-" * 78)
    print("PUBLIC API USAGE BREAKDOWN (userland only):")
    print("-" * 78)
    for subcat in ['semaphore', 'thread', 'port', 'area', 'team', 'time', 'image',
                   'sysinfo', 'signal', 'debugger', 'alarm', 'wait_objects']:
        funcs = subcat_counts['public_api']
        relevant = {k: v for k, v in funcs.items() if k == subcat}
        count = relevant.get(subcat, 0)
        if count > 0:
            print(f"\n  [{subcat.upper()}] - {count} hits")
            # Show individual functions
            for cat_name, cat_funcs in ALL_PUBLIC_API.items():
                if cat_name == subcat:
                    for func in cat_funcs:
                        fc = sum(1 for r in userland_results.values()
                                 for h in r['hits']
                                 if h['match'] == func)
                        nfiles = len(func_file_map.get(func, set()))
                        if fc > 0:
                            print(f"    {func:35s}: {fc:5d} hits in {nfiles:4d} files")
    print()

    # _kern_ syscall breakdown
    print("-" * 78)
    print("PRIVATE KERNEL SYSCALL USAGE (_kern_*) IN USERLAND:")
    print("-" * 78)
    kern_funcs = subcat_counts.get('kern_syscall', Counter())
    for func, count in kern_funcs.most_common(40):
        nfiles = len(func_file_map.get(func, set()))
        print(f"  {func:40s}: {count:5d} hits in {nfiles:4d} files")
    if len(kern_funcs) > 40:
        print(f"  ... and {len(kern_funcs) - 40} more distinct _kern_ calls")
    print()

    # Kernel types
    print("-" * 78)
    print("KERNEL TYPE USAGE IN USERLAND:")
    print("-" * 78)
    for typ, count in subcat_counts['kernel_type'].most_common():
        nfiles = len(func_file_map.get(typ, set()))
        print(f"  {typ:30s}: {count:6d} hits in {nfiles:4d} files")
    print()

    # C++ wrappers
    print("-" * 78)
    print("C++ WRAPPER USAGE IN USERLAND:")
    print("-" * 78)
    for wrapper, count in subcat_counts['cpp_wrapper'].most_common():
        nfiles = len(func_file_map.get(wrapper, set()))
        print(f"  {wrapper:30s}: {count:6d} hits in {nfiles:4d} files")
    print()

    # Kernel constants
    print("-" * 78)
    print("KERNEL CONSTANTS IN USERLAND (top 30):")
    print("-" * 78)
    for const, count in subcat_counts['kernel_constant'].most_common(30):
        nfiles = len(func_file_map.get(const, set()))
        print(f"  {const:40s}: {count:5d} hits in {nfiles:4d} files")
    print()

    # Most-affected files
    print("-" * 78)
    print("TOP 30 MOST KERNEL-DEPENDENT USERLAND FILES:")
    print("-" * 78)
    file_hit_counts = [(relpath, len(data['hits'])) for relpath, data in userland_results.items()]
    file_hit_counts.sort(key=lambda x: -x[1])
    for relpath, count in file_hit_counts[:30]:
        print(f"  {count:5d} hits  {relpath}")
    print()

    # Automation estimate by sub-directory
    print("-" * 78)
    print("TRANSFORMATION COMPLEXITY ESTIMATE BY DIRECTORY:")
    print("-" * 78)

    dir_stats = defaultdict(lambda: {'files': 0, 'affected': 0, 'hits': 0,
                                       'direct_api': 0, 'kern_syscall': 0,
                                       'types_only': 0})

    for zone, filepaths in files_by_zone.items():
        if zone != 'userland':
            continue
        for fp in filepaths:
            rp = os.path.relpath(fp, root)
            topdir = '/'.join(rp.split('/')[:3])  # e.g. src/kits/app
            dir_stats[topdir]['files'] += 1

    for relpath, data in userland_results.items():
        topdir = '/'.join(relpath.split('/')[:3])
        dir_stats[topdir]['affected'] += 1
        dir_stats[topdir]['hits'] += len(data['hits'])

        has_api = False
        has_kern = False
        types_only = True
        for hit in data['hits']:
            if hit['category'] == 'public_api':
                has_api = True
                types_only = False
            elif hit['category'] == 'kern_syscall':
                has_kern = True
                types_only = False
            elif hit['category'] not in ('kernel_type', 'kernel_constant', 'kernel_include'):
                types_only = False

        if has_api:
            dir_stats[topdir]['direct_api'] += 1
        if has_kern:
            dir_stats[topdir]['kern_syscall'] += 1
        if types_only:
            dir_stats[topdir]['types_only'] += 1

    sorted_dirs = sorted(dir_stats.items(), key=lambda x: -x[1]['hits'])

    print(f"  {'Directory':40s} {'Files':>6s} {'Affected':>8s} {'Hits':>6s} {'API':>5s} {'_kern':>6s} {'TypesOnly':>9s}")
    for d, s in sorted_dirs[:40]:
        if s['affected'] > 0:
            print(f"  {d:40s} {s['files']:6d} {s['affected']:8d} {s['hits']:6d} {s['direct_api']:5d} {s['kern_syscall']:6d} {s['types_only']:9d}")
    print()

    # Automation feasibility summary
    print("=" * 78)
    print("TRANSFORMATION FEASIBILITY SUMMARY")
    print("=" * 78)

    # Count by transformation difficulty
    pass1_hits = 0  # Token replacement: types, constants, includes
    pass2_hits = 0  # Direct API replacement: straightforward function swaps
    pass3_hits = 0  # Semantic: _kern_ syscalls, complex patterns
    pass4_hits = 0  # Architecture: C++ wrappers, deep integration

    for relpath, data in userland_results.items():
        for hit in data['hits']:
            if hit['category'] in ('kernel_type', 'kernel_constant', 'kernel_include'):
                pass1_hits += 1
            elif hit['category'] == 'public_api':
                pass1_hits += 1  # Many are direct replacements
            elif hit['category'] == 'kern_syscall':
                pass3_hits += 1
            elif hit['category'] == 'cpp_wrapper':
                pass4_hits += 1

    print()
    print(f"  Pass 1 (token/type replacement):     {pass1_hits:6d} hits  - HIGHLY AUTOMATABLE")
    print(f"  Pass 2 (structural/API replacement):  {pass2_hits:6d} hits  - AUTOMATABLE WITH RULES")
    print(f"  Pass 3 (semantic/_kern_ replacement): {pass3_hits:6d} hits  - REQUIRES ANALYSIS")
    print(f"  Pass 4 (architecture/C++ wrappers):   {pass4_hits:6d} hits  - REQUIRES ENGINEERING")
    print(f"  TOTAL:                                {total_hits:6d} hits")
    print()

    auto_pct = (pass1_hits + pass2_hits) / max(total_hits, 1) * 100
    print(f"  Estimated automatable: {auto_pct:.1f}% of hits (passes 1-2)")
    print(f"  Files affected:        {len(userland_results)} / {len(files_by_zone.get('userland', []))} userland source files")
    print(f"  Distinct _kern_ calls: {len(kern_funcs)} unique syscalls used in userland")
    print(f"  Distinct API funcs:    {sum(len(v) for v in subcat_counts.values())} unique identifiers")


if __name__ == '__main__':
    main()
