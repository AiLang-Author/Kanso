#!/bin/bash
# Fast kernel dependency inventory using grep
set -e

ROOT="/home/bob/Haiku-Linux-bridge/downloads/haiku_sources"

# Userland dirs (what we'd transform)
USERLAND="src/kits src/servers src/apps src/preferences src/add-ons src/bin src/libs src/tools"
# System dirs (reference/context)
SYSTEM="src/system/libroot src/system/runtime_loader src/system/boot src/system/kernel"

SCRATCH="/tmp/claude-1000/-home-bob/8b65f8e1-269d-49c1-ad5d-8eca51fef0e5/scratchpad"

cd "$ROOT"

echo "============================================================================"
echo "HAIKU KERNEL DEPENDENCY INVENTORY — FAST GREP"
echo "============================================================================"
echo

# Total file counts
echo "SOURCE FILE COUNTS:"
for d in $USERLAND; do
    if [ -d "$d" ]; then
        c=$(find "$d" -type f \( -name "*.cpp" -o -name "*.cc" -o -name "*.c" -o -name "*.h" -o -name "*.hpp" \) | wc -l)
        printf "  %-35s %5d files\n" "$d" "$c"
    fi
done
echo
TOTAL_UL=$(find $USERLAND -type f \( -name "*.cpp" -o -name "*.cc" -o -name "*.c" -o -name "*.h" -o -name "*.hpp" \) | wc -l)
echo "  TOTAL USERLAND: $TOTAL_UL files"
echo

# ---- Run grep passes and save results ----

# Build file list
find $USERLAND -type f \( -name "*.cpp" -o -name "*.cc" -o -name "*.c" -o -name "*.h" -o -name "*.hpp" \) > "$SCRATCH/ul_files.txt"

echo "============================================================================"
echo "1. PRIVATE KERNEL SYSCALLS (_kern_*)"
echo "============================================================================"
echo
grep -rn '\b_kern_[a-z_]*\b' $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null > "$SCRATCH/kern_hits.txt" || true
KERN_HITS=$(wc -l < "$SCRATCH/kern_hits.txt")
KERN_FILES=$(cut -d: -f1 "$SCRATCH/kern_hits.txt" | sort -u | wc -l)
echo "  Total _kern_* hits: $KERN_HITS across $KERN_FILES files"
echo
echo "  Top 30 _kern_ calls by frequency:"
grep -oh '\b_kern_[a-z_]*\b' "$SCRATCH/kern_hits.txt" | sort | uniq -c | sort -rn | head -30 | while read cnt name; do
    files=$(grep -l "\b${name}\b" $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' -r 2>/dev/null | wc -l)
    printf "    %-40s %5d hits  %4d files\n" "$name" "$cnt" "$files"
done
KERN_DISTINCT=$(grep -oh '\b_kern_[a-z_]*\b' "$SCRATCH/kern_hits.txt" | sort -u | wc -l)
echo
echo "  Distinct _kern_ syscalls used: $KERN_DISTINCT"
echo

echo "============================================================================"
echo "2. SEMAPHORE API"
echo "============================================================================"
echo
for func in create_sem delete_sem acquire_sem acquire_sem_etc release_sem release_sem_etc switch_sem switch_sem_etc get_sem_count set_sem_owner get_sem_info get_next_sem_info; do
    hits=$(grep -rn "\b${func}\b" $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null | wc -l)
    files=$(grep -rl "\b${func}\b" $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null | wc -l)
    if [ "$hits" -gt 0 ]; then
        printf "  %-35s %5d hits  %4d files\n" "$func" "$hits" "$files"
    fi
done
echo

echo "============================================================================"
echo "3. PORT API"
echo "============================================================================"
echo
for func in create_port find_port read_port read_port_etc write_port write_port_etc close_port delete_port port_buffer_size port_buffer_size_etc port_count set_port_owner get_port_info get_next_port_info get_port_message_info_etc; do
    hits=$(grep -rn "\b${func}\b" $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null | wc -l)
    files=$(grep -rl "\b${func}\b" $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null | wc -l)
    if [ "$hits" -gt 0 ]; then
        printf "  %-35s %5d hits  %4d files\n" "$func" "$hits" "$files"
    fi
done
echo

echo "============================================================================"
echo "4. AREA (SHARED MEMORY) API"
echo "============================================================================"
echo
for func in create_area clone_area find_area area_for delete_area resize_area set_area_protection get_area_info get_next_area_info; do
    hits=$(grep -rn "\b${func}\b" $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null | wc -l)
    files=$(grep -rl "\b${func}\b" $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null | wc -l)
    if [ "$hits" -gt 0 ]; then
        printf "  %-35s %5d hits  %4d files\n" "$func" "$hits" "$files"
    fi
done
echo

echo "============================================================================"
echo "5. THREAD API"
echo "============================================================================"
echo
for func in spawn_thread kill_thread resume_thread suspend_thread rename_thread set_thread_priority exit_thread wait_for_thread wait_for_thread_etc on_exit_thread find_thread send_data receive_data has_data snooze snooze_etc snooze_until get_thread_info get_next_thread_info get_pthread_thread_id; do
    hits=$(grep -rn "\b${func}\b" $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null | wc -l)
    files=$(grep -rl "\b${func}\b" $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null | wc -l)
    if [ "$hits" -gt 0 ]; then
        printf "  %-35s %5d hits  %4d files\n" "$func" "$hits" "$files"
    fi
done
echo

echo "============================================================================"
echo "6. TEAM (PROCESS) API"
echo "============================================================================"
echo
for func in kill_team get_team_info get_next_team_info get_team_usage_info; do
    hits=$(grep -rn "\b${func}\b" $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null | wc -l)
    files=$(grep -rl "\b${func}\b" $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null | wc -l)
    if [ "$hits" -gt 0 ]; then
        printf "  %-35s %5d hits  %4d files\n" "$func" "$hits" "$files"
    fi
done
echo

echo "============================================================================"
echo "7. IMAGE (SHARED LIBRARY / ADD-ON) API"
echo "============================================================================"
echo
for func in load_image load_add_on unload_add_on get_image_info get_next_image_info get_image_symbol get_nth_image_symbol; do
    hits=$(grep -rn "\b${func}\b" $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null | wc -l)
    files=$(grep -rl "\b${func}\b" $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null | wc -l)
    if [ "$hits" -gt 0 ]; then
        printf "  %-35s %5d hits  %4d files\n" "$func" "$hits" "$files"
    fi
done
echo

echo "============================================================================"
echo "8. TIME / ALARM / SYSINFO / SIGNAL / DEBUG"
echo "============================================================================"
echo
for func in real_time_clock set_real_time_clock real_time_clock_usecs system_time system_time_nsecs set_alarm get_system_info get_cpu_info get_cpuid send_signal set_signal_stack debugger disable_debugger wait_for_objects wait_for_objects_etc; do
    hits=$(grep -rn "\b${func}\b" $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null | wc -l)
    files=$(grep -rl "\b${func}\b" $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null | wc -l)
    if [ "$hits" -gt 0 ]; then
        printf "  %-35s %5d hits  %4d files\n" "$func" "$hits" "$files"
    fi
done
echo

echo "============================================================================"
echo "9. KERNEL TYPES"
echo "============================================================================"
echo
for typ in area_id port_id sem_id team_id thread_id image_id bigtime_t nanotime_t status_t; do
    hits=$(grep -rn "\b${typ}\b" $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null | wc -l)
    files=$(grep -rl "\b${typ}\b" $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null | wc -l)
    printf "  %-30s %6d hits  %5d files\n" "$typ" "$hits" "$files"
done
echo

echo "============================================================================"
echo "10. C++ WRAPPERS & INTERNAL MESSAGING"
echo "============================================================================"
echo
for pat in BLocker BAutolock "BPrivate::PortLink" "BPrivate::AppServerLink" "ServerLink" "BPortLink"; do
    hits=$(grep -rn "\b${pat}\b" $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null | wc -l)
    files=$(grep -rl "\b${pat}\b" $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null | wc -l)
    if [ "$hits" -gt 0 ]; then
        printf "  %-35s %5d hits  %4d files\n" "$pat" "$hits" "$files"
    fi
done
echo

echo "============================================================================"
echo "11. KERNEL HEADER INCLUDES"
echo "============================================================================"
echo
for hdr in 'OS\.h' 'KernelKit\.h' 'kernel/image\.h' 'kernel/scheduler\.h' 'private/system/syscalls\.h'; do
    hits=$(grep -rn "#include.*${hdr}" $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null | wc -l)
    files=$(grep -rl "#include.*${hdr}" $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null | wc -l)
    if [ "$hits" -gt 0 ]; then
        printf "  %-35s %5d hits  %4d files\n" "$hdr" "$hits" "$files"
    fi
done
echo

echo "============================================================================"
echo "12. AFFECTED FILES BY DIRECTORY (top-level)"
echo "============================================================================"
echo
# Files with ANY kernel dependency
grep -rl '\b_kern_[a-z_]*\b\|create_sem\b\|acquire_sem\b\|release_sem\b\|create_port\b\|read_port\b\|write_port\b\|create_area\b\|clone_area\b\|delete_area\b\|spawn_thread\b\|find_thread\b\|wait_for_thread\b\|kill_team\b\|load_image\b\|load_add_on\b\|BLocker\b\|BAutolock\b' $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null | sort > "$SCRATCH/affected_files.txt" || true

for d in $USERLAND; do
    if [ -d "$d" ]; then
        total=$(find "$d" -type f \( -name "*.cpp" -o -name "*.cc" -o -name "*.c" -o -name "*.h" -o -name "*.hpp" \) | wc -l)
        affected=$(grep "^${d}/" "$SCRATCH/affected_files.txt" 2>/dev/null | wc -l)
        pct=0
        if [ "$total" -gt 0 ]; then
            pct=$((affected * 100 / total))
        fi
        printf "  %-25s %5d total  %5d affected (%3d%%)\n" "$d" "$total" "$affected" "$pct"
    fi
done
TOTAL_AFFECTED=$(wc -l < "$SCRATCH/affected_files.txt")
echo
echo "  TOTAL AFFECTED: $TOTAL_AFFECTED / $TOTAL_UL files"
echo

echo "============================================================================"
echo "13. MOST KERNEL-DEPENDENT FILES (top 30)"
echo "============================================================================"
echo
# Count hits per file
grep -rn '\b_kern_[a-z_]*\b\|create_sem\b\|delete_sem\b\|acquire_sem\b\|release_sem\b\|create_port\b\|find_port\b\|read_port\b\|write_port\b\|close_port\b\|delete_port\b\|create_area\b\|clone_area\b\|delete_area\b\|find_area\b\|area_for\b\|spawn_thread\b\|kill_thread\b\|resume_thread\b\|suspend_thread\b\|wait_for_thread\b\|find_thread\b\|exit_thread\b\|snooze\b\|kill_team\b\|get_team_info\b\|load_image\b\|load_add_on\b\|unload_add_on\b\|BLocker\b\|BAutolock\b\|system_time\b\|set_alarm\b\|wait_for_objects\b\|send_data\b\|receive_data\b' $USERLAND --include='*.cpp' --include='*.cc' --include='*.c' --include='*.h' --include='*.hpp' 2>/dev/null | cut -d: -f1 | sort | uniq -c | sort -rn | head -30
echo

echo "============================================================================"
echo "SUMMARY"
echo "============================================================================"
echo
echo "Total userland source files:  $TOTAL_UL"
echo "Files with kernel deps:       $TOTAL_AFFECTED"
echo "Private _kern_ syscall hits:  $KERN_HITS (across $KERN_FILES files, $KERN_DISTINCT distinct calls)"
echo
echo "The kernel dependency surface has three layers:"
echo "  Layer 1 (types/constants/includes): typedef aliases and #includes"
echo "           → Mechanical sed/awk replacement"
echo "  Layer 2 (public API calls): sem/port/area/thread/team functions"
echo "           → Rule-based transformation (replacement table)"
echo "  Layer 3 (_kern_ private syscalls): direct kernel interface"
echo "           → Requires per-call analysis and Linux equivalent"
