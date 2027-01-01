# Scratch code for a CI experiment; not for merging.

probe_print() {
    echo "# probe $(date -u +%H:%M:%S) $*" >&3
}

# Time a fixed amount of hashing, in ms: one process, then one per CPU.
host_probe() {
    local start end cpu1 cpun i
    start=${EPOCHREALTIME/./}
    dd if=/dev/zero bs=1048576 count=512 2>/dev/null | /usr/bin/shasum -a 256 >/dev/null
    end=${EPOCHREALTIME/./}
    cpu1=$(((end - start) / 1000))
    start=${EPOCHREALTIME/./}
    local pids=()
    for i in 1 2 3 4; do
        dd if=/dev/zero bs=1048576 count=256 2>/dev/null 3>&- | /usr/bin/shasum -a 256 >/dev/null 3>&- &
        pids+=($!)
    done
    wait "${pids[@]}"
    end=${EPOCHREALTIME/./}
    cpun=$(((end - start) / 1000))
    probe_print "host label=$1 cpu1=$cpu1 cpuN=$cpun load=$(sysctl -n vm.loadavg | tr -d '{}' | xargs | tr ' ' ,) procs=$(ps ax | wc -l | xargs)"
}

top_probe() {
    local line
    top -l 2 -n 8 -o cpu -stats command,cpu,time 2>/dev/null |
        awk '/^Processes:/ {n++} n == 2 && /CPU usage|^[A-Za-z].* [0-9.]+ +[0-9:.]+/' |
        while read -r line; do
            probe_print "top label=$1 $line"
        done
}

# Seconds between two kernel messages in the guest's serial log.
boot_phases() {
    tr -d '\r' <"$LIMA_HOME/0/serialv.log" 2>/dev/null | sed -E 's/\x1b\[[0-9;]*[A-Za-z]//g' | awk '
        function t(s) {sub(/^\[ */, "", s); sub(/\].*/, "", s); return s + 0}
        /Mounting boot media\.\.\./ {k = t($0)}
        /Loading user settings from .*\.\.\.$/ {a = t($0)}
        /Loading user settings from .*: ok/ {b = t($0)}
        /Installing packages to root filesystem\.\.\./ {c = t($0)}
        /Installing packages to root filesystem: ok/ {d = t($0)}
        END {printf "kernel=%.1f apkovl=%.1f packages=%.1f", k, b - a, d - c}'
}

# Start the VM, report how long it took, and stop it again.  Never fails, so
# that one bad boot does not end the experiment.
timed_boot() {
    local label=$1 start=$SECONDS boot=timeout
    host_probe "$label"
    start=$SECONDS
    start_container_engine >/dev/null 2>&1 3>&- || probe_print "start failed label=$label"
    while ((SECONDS - start < 900)); do
        if (cd / && RD_TIMEOUT=20s rdctl shell test -f /var/run/lima-boot-done) >/dev/null 2>&1 3>&-; then
            boot=$((SECONDS - start))
            break
        fi
        sleep 2
    done
    probe_print "boot label=$label seconds=$boot $(boot_phases)"
    try --no-scale --max 60 --delay 5 assert_backend_available >/dev/null 2>&1 || :
    probe_print "backend label=$label seconds=$((SECONDS - start))"
    top_probe "$label"
    RD_TIMEOUT=180s rdctl shutdown >/dev/null 2>&1 3>&- || probe_print "shutdown failed label=$label"
    sleep 5
}
