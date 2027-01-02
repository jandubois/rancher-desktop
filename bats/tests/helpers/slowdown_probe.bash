# Scratch code for a CI experiment; not for merging.

probe_print() {
    echo "# probe $(date -u +%H:%M:%S) $*" >&3
}

# pgrep fails when there is no VM, and pipefail would pass that failure on.
count_vms() {
    { pgrep -f com.apple.Virtualization.VirtualMachine || :; } | wc -l | xargs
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

# Run a command, report how long the VM takes to finish booting, and stop it
# again.  Never fails, so that one bad boot does not end the experiment.
timed_boot() {
    local label=$1
    local start_vm=$2
    local stop_vm=$3
    local boot=timeout
    local stale
    stale=$(count_vms)
    host_probe "$label"
    local start=$SECONDS
    local top_pid=
    if [[ -z ${PROBE_NO_TOP:-} ]]; then
        (
            sleep "${PROBE_TOP_DELAY:-25}"
            top_probe "$label-booting"
        ) &
        top_pid=$!
    fi
    local dump_pid=
    if [[ -n ${PROBE_DEEP:-} ]]; then
        spindump_boot "$label" >/dev/null 2>&1 3>&- 4>&- &
        dump_pid=$!
    fi
    "$start_vm" >/dev/null 2>&1 3>&- || probe_print "start failed label=$label"
    while ((SECONDS - start < 900)); do
        if (cd / && timeout 20 "$PROBE_LIMACTL" shell 0 test -f /var/run/lima-boot-done) >/dev/null 2>&1 3>&-; then
            boot=$((SECONDS - start))
            break
        fi
        sleep 2
    done
    [[ -z $top_pid ]] || wait "$top_pid" || :
    probe_print "boot label=$label seconds=$boot stale=$stale $(boot_phases) free=$(vm_stat | awk '/Pages free/ {print int($3 / 256)}')MB"
    if [[ -n $dump_pid ]]; then
        wait "$dump_pid" || probe_print "spindump failed label=$label"
        guest_top "$label"
    fi
    if [[ -n ${PROBE_BENCH_UP:-} && $boot != timeout ]]; then
        top_probe "$label-up"
        host_bench "$label-up"
        guest_bench "$label"
    fi
    "$stop_vm" >/dev/null 2>&1 3>&- || probe_print "stop failed label=$label"
    sleep 5
}

start_rd() {
    start_container_engine
    try --no-scale --max 60 --delay 5 assert_backend_available
}

stop_rd() {
    RD_TIMEOUT=180s rdctl shutdown
}

# `limactl start` blocks until the VM is ready.
start_lima() {
    (cd / && timeout 900 "$PROBE_LIMACTL" start --tty=false 0)
}

stop_lima() {
    timeout 180 "$PROBE_LIMACTL" stop 0 || "$PROBE_LIMACTL" stop --force 0
}

# Stop RD and the VM, whatever state they are in.
stop_everything() {
    stop_rd || probe_print "rdctl shutdown failed"
    if (($(count_vms) > 0)); then
        stop_lima || probe_print "limactl stop failed"
    fi
}

# Record host activity in the logs directory until killed.
start_sampler() {
    "$PATH_BATS_HELPERS/sample.sh" "$PATH_BATS_LOGS/_samples" >/dev/null 2>&1 3>&- 4>&- &
}

# repeat_boots NAME START STOP: start and stop the VM for PROBE_MINUTES, but at
# most PROBE_BOOTS times.
repeat_boots() {
    local begin=$SECONDS
    local n
    start_sampler
    local sampler=$!
    for ((n = 1; n <= ${PROBE_BOOTS:-12}; n++)); do
        ((SECONDS - begin < ${PROBE_MINUTES:-45} * 60)) || break
        timed_boot "$1-$n-at-$(((SECONDS - begin) / 60))min" "$2" "$3"
    done
    kill "$sampler" || :
}

export LIMA_HOME
PROBE_LIMACTL="$PATH_RESOURCES/$PLATFORM/lima/bin/limactl"

# Run the host benchmarks.  Only a run with vms=0 measures the runner alone.
host_bench() {
    local bench="$BATS_SUITE_TMPDIR/hostbench"
    if [[ ! -x $bench ]]; then
        cc -O1 -o "$bench" "$PATH_BATS_HELPERS/hostbench.c"
    fi
    probe_print "bench label=$1 vms=$(count_vms)" \
        "$("$bench")" "$(vm_stat | awk -F'[:.]' '
            /^Pages (free|active|inactive|speculative|wired down|purgeable)|^File-backed|^Anonymous|^Pages occupied/ {
                gsub(/[ "]+/, "_", $1); printf "%s=%dMB ", $1, $2 / 256}')"
}

# Run the same benchmarks inside the guest.  Rebuild guestbench with
# uvx --from ziglang python-zig cc -target x86_64-linux-musl -O1 -s -static -o guestbench hostbench.c
guest_bench() {
    local result
    result=$(cd / && timeout 300 "$PROBE_LIMACTL" shell 0 sh -c \
        'cat >/tmp/guestbench && chmod +x /tmp/guestbench && /tmp/guestbench' \
        <"$PATH_BATS_HELPERS/guestbench" 2>/dev/null 3>&-) || result="failed $result"
    probe_print "guest label=$1 $result"
}

# Run a command as root, and kill it after SECONDS.  The time limit runs as root
# too, because our user can't signal a root process.
sudo_timeout() {
    local seconds=$1
    shift
    sudo "$(type -P timeout)" --kill-after=10 "$seconds" "$@"
}

# Run the VM without an operating system, and save the kernel's memory zones
# and the full process list.  Call it only when no other VM runs.
deep_probe() {
    local tinyvm="$BATS_SUITE_TMPDIR/tinyvm"
    local dir="$PATH_BATS_LOGS/_probe"
    local result
    mkdir -p "$dir"
    if [[ ! -x $tinyvm ]]; then
        cc -O1 -arch x86_64 -framework Hypervisor -o "$tinyvm" "$PATH_BATS_HELPERS/tinyvm.c"
        codesign --sign - --entitlements "$PATH_BATS_HELPERS/tinyvm.entitlements" "$tinyvm" 2>/dev/null
    fi
    result=$(timeout 180 "$tinyvm" 2>&1) || result="failed $result"
    probe_print "tinyvm label=$1 vms=$(count_vms) $result"
    sudo_timeout 60 zprint >"$dir/zprint-$1.txt" 2>&1 || probe_print "zprint failed label=$1"
    ps -axo pid,ppid,etime,time,rss,command >"$dir/ps-$1.txt"
}

# Sample the VM process's user and kernel stacks for 10 s, starting 5 s after
# the process shows up, while the guest's kernel and init run.
spindump_boot() {
    local dir="$PATH_BATS_LOGS/_probe"
    local pid=
    local i
    mkdir -p "$dir"
    for ((i = 0; i < 120; i++)); do
        pid=$(pgrep -f com.apple.Virtualization.VirtualMachine) && break
        sleep 1
    done
    [[ -n $pid ]] || return 1
    sleep 5
    sudo_timeout 180 spindump "$pid" 10 10 -onlyTarget -noBinary -o "$dir/spindump-$1.txt"
}

# The second round of top shows current CPU use.
guest_top() {
    local file="$PATH_BATS_LOGS/_probe/guest-top-$1.txt"
    if (cd / && timeout 60 "$PROBE_LIMACTL" shell 0 sh -c \
        'cat /proc/uptime /proc/loadavg; top -b -n 2 -d 5') >"$file" 2>&1 3>&-; then
        local line
        awk '/^Mem:/ {n++} n == 2' "$file" | sed -n '2p;5,9p' | while read -r line; do
            probe_print "guesttop label=$1 $line"
        done
    else
        probe_print "guesttop failed label=$1"
    fi
}

# The directory name says which treatment to apply, as in slow-rest-a.
apply_treatment() {
    case "$(basename "$BATS_TEST_DIRNAME")" in
    slow-control) ;;
    slow-rest-*) sleep 900 ;;
    slow-purge-*) sudo purge ;;
    *) fail "unknown treatment" ;;
    esac
}
